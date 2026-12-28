# Test Page

For test versions of other modules, on the Analog Rytm MKII with OS 1.74. The SONG MODE key opens a page where knobs A to H turn values of the module under test while it is played, and a second page with the CPU load. Again, or NO, closes it; the values stay until power-off. Hold the key and press UP or DOWN for the other page. FUNC + PLAY brings the starting values back, again undoes that. FUNC + SONG MODE stays Edit Song.

The other module defines `test_page_title` and `test_page_rows` (see `struct test_row`). Without one this module does not link, and it belongs in no finished build.
