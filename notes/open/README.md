# Open functions

The best version of each function that isn't in `src/`, one file each. The top of each file says what differs and what was tried. To check one, put it behind the other functions in a copy of its
source file, and compare that folder: `build/bin/match -s DIR NAME`.

| Function | File | Instructions that differ |
|---|---|---|
| render_init | render.c | 2 of 252 |
| FileOpen | file.c | 6 of 35 |
| FileSystemInit | file.c | 11 of 83, with statements for the removed messages, which need a decision |
| FileCDSector | file.c | 26 of 198 |
| draw_video_menu | render.c | 104 of 1036 |
