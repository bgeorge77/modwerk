# SPDX-License-Identifier: MIT
"""PICKUP TEMPO -- adds TMPO (GRAB/OFF) and TSTR OFF on stock PICKUP SRC SETUP."""
from remix.stock_guard import stock_guard
from remix.schema import Category, Proof, Detour, Kind, Linked, Module, Poke, SymbolRef

H = bytes.fromhex
SWITCH2 = 0x40046F10  # stock simple 2-position selector (MODWERK_PAGE_SWITCH, as FLEX SLIC/LEN/RATE)

MODULE = Module(
    name="pickup-tempo",
    key="PICKUP_TEMPO",
    kind=Kind.CF_PATCH,
    category=Category.MACHINES,
    author="bgeorge77",
    author_url="https://github.com/bgeorge77",
    proof=Proof.UNTESTED,
    proof_note="draft; awaiting hardware trial on Octatrack MKII",
    doc="Adds TMPO (GRAB / OFF) on PICKUP SRC SETUP slot A and unlocks TSTR = OFF on slot E.",
    linked=(Linked("pickup_tempo", "modules/pickup-tempo/pickup_tempo.s", dram=True),),
    detours=(
        Detour(
            0x40095F6E,
            stock_guard(0x40095F6E, 10, "0bdfcb746dcbca86da79673df0b426ed9f52a048b28efc463c0189d06d3218e8"),
            "pickup_tempo",
            "pt_rec_tempo",
            "skip Pickup recorder tempo hijack when TMPO = OFF",
            pad_to=10,
        ),
        Detour(
            0x4000527A,
            stock_guard(0x4000527A, 10, "aba0171a891360d4562ce62a8c39b7ed9b16a765ee5f1a9317065926e4f6638d"),
            "pickup_tempo",
            "pt_sync_tempo",
            "skip Pickup sync tempo hijack when TMPO = OFF",
            pad_to=10,
        ),
        Detour(
            0x40006C92,
            stock_guard(0x40006C92, 10, "c7eeb667b12fdedef19baa9b75a1b234cc7bdacfd8f068dc7e61061c0fe6d5d1"),
            "pickup_tempo",
            "pt_dub_check",
            "skip tempo/nudge overdub abort when Pickup TSTR = OFF (keep PTCH check)",
            pad_to=10,
        ),
    ),
    symbol_refs=(
        SymbolRef(
            0x400D3746,
            0x00000000,
            "pickup_tempo",
            "tmpo_fmt",
            "PICKUP Page 2 slot A formatter (GRAB / OFF)",
        ),
    ),
    pokes=(
        Poke(
            0x400D369E,
            stock_guard(0x400D369E, 6, "4f75f404caaa58887ea49f275e1ea9f465aa7e4552093539ee878ec5377343c0"),
            b"TMPO\x00\x00",
            "PICKUP Page 2 slot A label '---' -> 'TMPO'",
        ),
        Poke(
            0x400D3716,
            stock_guard(0x400D3716, 4, "6d58692645c9d1cfaf13541cbd258f86193ef63c2f1d38f6bbca9617372d7bd6"),
            H("00000002"),
            "PICKUP Page 2 slot A count 128 -> 2 (GRAB / OFF)",
        ),
        Poke(
            0x400D3776,
            stock_guard(0x400D3776, 4, "df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119"),
            SWITCH2.to_bytes(4, "big"),
            "PICKUP Page 2 slot A widget -> stock simple 2-position selector (MODWERK_PAGE_SWITCH)",
        ),
        Poke(
            0x400D37F2,
            stock_guard(0x400D37F2, 4, "7ed331cb36cc9eba05e77875f524a67e5a24e3fe567f91d79302eb94957f680b"),
            H("01110111"),
            "PICKUP Page 2 visibility mask: enable slot A",
        ),
        Poke(
            0x400D36F6,
            stock_guard(0x400D36F6, 4, "b40711a88c7039756fb8a73827eabe2c0fe5a0346ca7e0a104adc0fc764f528d"),
            H("00000000"),
            "PICKUP Page 2 slot E (TSTR) min 1 -> 0 (unlock OFF)",
        ),
        Poke(
            0x400D3726,
            stock_guard(0x400D3726, 4, "88185d128d9922e0e6bcd32b07b6c7f20f27968eab447a1d8d1cdf250f79f7d3"),
            H("00000004"),
            "PICKUP Page 2 slot E (TSTR) count 3 -> 4 (OFF / AUTO / NORM / BEAT)",
        ),
        Poke(
            0x40007D9C,
            stock_guard(0x40007D9C, 12, "0f3d65c1e01a9ca475f3f80136688ca16ca6f9c3b131fa4a3e225cf9fa6e2dc1"),
            H("4e714e714e714e714e714e71"),
            "Allow TSTR = OFF (0) on PICKUP tracks instead of forcing NORM (2)",
        ),
    ),
)
