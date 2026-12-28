#!/usr/bin/env python3
"""Host and ColdFire-ISA verification for PICKUP FREE LOOP."""

from __future__ import annotations

import importlib.util
import json
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile
import unittest

HERE = pathlib.Path(__file__).resolve().parent
REPO = next(p for p in HERE.parents if (p / "sdk" / "octabam" / "tools").is_dir())
OCTABAM_TOOLS = REPO / "sdk" / "octabam" / "tools"
ASM_FILE = HERE / "pickup_free_loop.s"
MANIFEST_FILE = HERE / "manifest.py"
MODULE_JSON = HERE / "octamod.module.json"
ISA_SCRIPT = REPO / "sdk" / "runtime" / "coldfire_isa.py"


def load_manifest():
    if str(OCTABAM_TOOLS) not in sys.path:
        sys.path.insert(0, str(OCTABAM_TOOLS))
    spec = importlib.util.spec_from_file_location("pickup_free_loop_manifest", MANIFEST_FILE)
    mod = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    spec.loader.exec_module(mod)
    return mod


SAMPLE_RATE = 44100
TEMPO_UNITS = 2540160  # 44100 Hz * 60 s * 24 / 25: BPMx24 = TEMPO_UNITS * bars_x100 / samples
BPM24_MIN, BPM24_MAX = 30 * 24, 300 * 24


def asm_equ(name: str) -> int:
    found = re.search(rf"^\s*\.equ\s+{name},\s*(0x[0-9a-fA-F]+|\d+)", ASM_FILE.read_text(encoding="utf-8"), re.MULTILINE)
    assert found is not None, f"missing .equ {name}"
    return int(found.group(1), 0)


def tempo24_of(samples: int, bars_x100: int) -> int:
    """BPMx24 of a loop of that many samples holding that many bars (100 = four beats), kept in 30..300 BPM."""
    return max(BPM24_MIN, min(BPM24_MAX, (2 * TEMPO_UNITS * bars_x100 + samples) // (2 * samples)))


def stock_bars_x100(samples: int) -> int:
    """The bar count a 4/4 grab gives a length: 2 beats below 65536 samples, doubling with each doubling."""
    return 50 << max(0, samples.bit_length() - 16)


def module_bars_x100(tmpo: str, samples: int) -> int:
    """pt_rec_tempo's .rec_fit loop: double the bar count until its length limit is above the loop."""
    prefix = {"3/4": "TMPO34", "2/4": "TMPO24", "3/8": "TMPO38"}[tmpo]
    bars, limit = asm_equ(f"{prefix}_Q0"), asm_equ(f"{prefix}_LEN")
    while limit <= samples:
        bars, limit = 2 * bars, 2 * limit
    return bars


def grab24(tmpo: str, samples: int) -> int | None:
    """BPMx24 the loop and the project get; None where the module leaves the tempo as stock set it."""
    if tmpo == "4/4":
        return tempo24_of(samples, stock_bars_x100(samples)) if samples > asm_equ("GRAB_MIN_LEN") else None
    if samples <= asm_equ("GRAB_MIN_LEN"):
        return None
    return tempo24_of(samples, module_bars_x100(tmpo, samples))


def loop_samples(beats: float, bpm: float) -> int:
    return round(beats * 60 * SAMPLE_RATE / bpm)


class PickupFreeLoopTests(unittest.TestCase):
    def test_manifest_structure_and_sites(self):
        mod = load_manifest()
        module = mod.MODULE

        self.assertEqual(module.name, "pickup-free-loop")
        self.assertEqual(module.key, "PICKUP FREE LOOP")
        self.assertEqual(module.author, "bgeorge77")
        self.assertEqual(len(module.linked), 1)
        self.assertEqual(len(module.detours), 4)
        self.assertEqual(len(module.symbol_refs), 1)
        self.assertEqual(len(module.pokes), 6)

        spans: list[tuple[int, int, str]] = []
        for d in module.detours:
            self.assertEqual(d.site % 2, 0, f"unaligned detour {d.site:#x}")
            self.assertEqual(d.pad_to, len(d.expect), f"unexpected pad_to at {d.site:#x}")
            spans.append((d.site, d.site + len(d.expect), f"detour:{d.symbol}"))

        for s in module.symbol_refs:
            self.assertEqual(s.addr % 2, 0, f"unaligned symbol_ref {s.addr:#x}")
            spans.append((s.addr, s.addr + 4, f"symref:{s.symbol}"))

        for p in module.pokes:
            self.assertEqual(p.addr % 2, 0, f"unaligned poke {p.addr:#x}")
            self.assertEqual(len(p.write) % 2, 0, f"odd poke length at {p.addr:#x}")
            spans.append((p.addr, p.addr + len(p.write), f"poke:{p.addr:#x}"))

        spans.sort()
        for (a_start, a_end, a_name), (b_start, b_end, b_name) in zip(spans, spans[1:]):
            self.assertLessEqual(
                a_end,
                b_start,
                f"overlapping patch sites: {a_name} ({a_start:#x}..{a_end:#x}) and {b_name} ({b_start:#x}..{b_end:#x})",
            )

    def test_assembly_exports_all_manifest_symbols(self):
        mod = load_manifest()
        module = mod.MODULE
        asm = ASM_FILE.read_text(encoding="utf-8")
        globals_found = set(re.findall(r"^\s*\.global\s+([A-Za-z_][A-Za-z0-9_]*)", asm, re.MULTILINE))
        expected = {d.symbol for d in module.detours} | {s.symbol for s in module.symbol_refs}
        self.assertTrue(expected.issubset(globals_found), f"missing .global symbols: {expected - globals_found}")

    def test_tmpo_has_five_positions_matching_the_formatter(self):
        module = load_manifest().MODULE
        pokes = {p.addr: p.write for p in module.pokes}
        self.assertEqual(pokes[0x400D3716], bytes.fromhex("00000005"), "slot A count")
        self.assertEqual(pokes[0x400D3776], (0x40046AB4).to_bytes(4, "big"), "slot A widget: 5-position select")
        self.assertEqual(pokes[0x400D37F2][0] >> 4, 0, "slot A default: 4/4 (stock)")

        doc = json.loads(MODULE_JSON.read_text(encoding="utf-8"))
        tmpo = next(c for c in doc["controls"] if c["name"] == "TMPO")
        self.assertEqual(tmpo["count"], 5)
        self.assertEqual(tmpo["default"], 0)

        asm = ASM_FILE.read_text(encoding="utf-8")
        words_block = asm[asm.index(".l_words:"):]
        words = re.findall(r'\.asciz\s+"([^"]*)"', words_block)
        self.assertEqual(words, ["4/4", "3/4", "2/4", "3/8", "OFF"])
        self.assertEqual(words, tmpo["labels"], "tmpo_fmt words must match the TMPO labels, in stored order")
        for word in words:
            self.assertEqual(len(word) + 1, 4, f"tmpo_fmt indexes 4-byte words: {word!r}")
        off = re.search(r"\.equ\s+TMPO_OFF,\s*(\d+)", asm)
        self.assertIsNotNone(off)
        self.assertEqual(tmpo["labels"][int(off.group(1))], "OFF")
        for name, word in (("TMPO_34", "3/4"), ("TMPO_24", "2/4"), ("TMPO_38", "3/8")):
            self.assertEqual(words[asm_equ(name)], word)

    def test_three_four_reads_the_loop_as_bars_of_three(self):
        one_bar, two_bars = loop_samples(3, 120), loop_samples(6, 120)
        self.assertEqual(grab24("3/4", one_bar), 120 * 24)
        self.assertEqual(grab24("3/4", two_bars), 120 * 24)
        # The fault on the unit: a bar of three played 2 % short is under 65536 samples, where a
        # 4/4 grab counts two beats; three quarters of that was about 60 BPM.
        short_bar = loop_samples(3, 122.4)
        self.assertLess(short_bar, 65536)
        self.assertEqual(round(grab24("4/4", short_bar) * 3 / 4 / 24), 61)
        self.assertEqual(round(grab24("3/4", short_bar) / 24, 1), 122.4)
        # 10 % early or late still reads as the tempo played, not half or double.
        for bpm in (108, 120, 132):
            for beats in (3, 6, 12, 24):
                self.assertAlmostEqual(grab24("3/4", loop_samples(beats, bpm)) / 24, bpm, delta=0.05)

    def test_two_four_is_half_time_of_the_four_four_grab(self):
        stock_156 = loop_samples(4, 156)
        self.assertEqual(grab24("4/4", stock_156), 156 * 24)
        self.assertEqual(grab24("2/4", stock_156), 78 * 24)
        felt_63 = loop_samples(4, 63)
        self.assertEqual(grab24("2/4", felt_63), 63 * 24)
        self.assertEqual(grab24("2/4", loop_samples(2, 63)), 63 * 24)

    def test_grab_depends_on_the_length_alone(self):
        # The developer's order: a loop in 3/4, then TMPO back to 2/4 and a 63 BPM loop.
        felt_63 = loop_samples(4, 63)
        alone = grab24("2/4", felt_63)
        for earlier in (("3/4", loop_samples(3, 120)), ("3/4", loop_samples(6, 88)), ("2/4", loop_samples(4, 156))):
            grab24(*earlier)
            self.assertEqual(grab24("2/4", felt_63), alone)
        self.assertEqual(alone, 63 * 24)
        # The code between the mode test and stock's tail takes no tempo from memory: not the
        # one stock just grabbed (0x114) and not the project's.
        asm = ASM_FILE.read_text(encoding="utf-8")
        path = asm[asm.index("3/4, 2/4 or 3/8:"):asm.index(".rec_off:")]
        code = "\n".join(line.split("|")[0] for line in path.splitlines())
        self.assertNotIn("0x114", code)
        self.assertNotIn("TEMPO24", code)
        self.assertIn("SET_SAMPLE_BARS", code)
        # A loop too short for stock to grab keeps what stock did with it.
        self.assertIsNone(grab24("3/4", asm_equ("GRAB_MIN_LEN")))
        self.assertIsNone(grab24("2/4", 20000))
        self.assertIsNone(grab24("3/8", asm_equ("GRAB_MIN_LEN")))

    def test_three_eight_is_three_four_at_half_time(self):
        # Reported on the unit: a slow loop in three grabs at double speed with 3/4.
        for beats in (3, 6, 12):
            slow = loop_samples(beats, 60)
            self.assertEqual(grab24("3/4", slow), 120 * 24)
            self.assertEqual(grab24("3/8", slow), 60 * 24)
        first = asm_equ("TMPO34_LEN")  # from here 3/4 counts two bars or more
        low, high = TEMPO_UNITS * 50 // 65536, TEMPO_UNITS * 50 // 32768 + 1
        for samples in list(range(first, 8 * first, 997)) + [first << k for k in range(1, 15)] + [2**31 - 1]:
            self.assertEqual(module_bars_x100("3/4", samples), 2 * module_bars_x100("3/8", samples), samples)
            self.assertLessEqual(abs(2 * grab24("3/8", samples) - grab24("3/4", samples)), 1, samples)
            self.assertTrue(low // 2 <= grab24("3/8", samples) <= high // 2 + 1, samples)
        # Below the length where 3/4 first doubles there is one bar of three for both.
        self.assertEqual(grab24("3/8", loop_samples(3, 120)), 120 * 24)

    def test_grab_stays_in_range_and_clamps_at_30(self):
        low, high = TEMPO_UNITS * 50 // 65536, TEMPO_UNITS * 50 // 32768 + 1  # stock's 80.75..161.5 BPM
        first = asm_equ("TMPO34_LEN") // 2
        for samples in list(range(first, 4 * first, 997)) + [first << k for k in range(1, 15)] + [2**31 - 1]:
            self.assertTrue(low <= grab24("3/4", samples) <= high, samples)
        for samples in list(range(32768, 4 * 65536, 997)) + [65536 << k for k in range(1, 15)] + [2**31 - 1]:
            self.assertLessEqual(abs(2 * grab24("2/4", samples) - grab24("4/4", samples)), 2, samples)
        for tmpo in ("3/4", "2/4", "3/8"):
            for samples in range(asm_equ("GRAB_MIN_LEN") + 1, 2**20, 4099):
                self.assertTrue(BPM24_MIN <= grab24(tmpo, samples) <= BPM24_MAX)
        # The bar count doubles with the length, so a grab never reaches the floor; the floor is
        # stock's own, in the routine the module calls: a slow loop held to one bar reads 30 BPM.
        slow = loop_samples(3, 20)
        self.assertEqual(tempo24_of(slow, asm_equ("TMPO34_Q0")), 30 * 24)
        self.assertEqual(tempo24_of(loop_samples(1, 12), asm_equ("TMPO24_Q0")), 30 * 24)

    @unittest.skipUnless(shutil.which("m68k-elf-as"), "m68k-elf-as not on PATH")
    def test_coldfire_isa_and_assembly(self):
        with tempfile.TemporaryDirectory() as tmp:
            obj = pathlib.Path(tmp) / "pickup_free_loop.o"
            assembled = subprocess.run(
                ["m68k-elf-as", "-mcpu=54455", str(ASM_FILE), "-o", str(obj)],
                capture_output=True,
                text=True,
            )
            self.assertEqual(assembled.returncode, 0, assembled.stderr)

        isa = subprocess.run(
            [sys.executable, "-B", str(ISA_SCRIPT), "--strict", str(ASM_FILE)],
            capture_output=True,
            text=True,
        )
        self.assertEqual(isa.returncode, 0, isa.stdout + isa.stderr)


if __name__ == "__main__":
    unittest.main(verbosity=2)
