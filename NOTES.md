# Notes

## Status, 2026-12-25

| | Functions | Bytes |
|---|---|---|
| in the game | 1,268 | 882,524 |
| the American source, untouched, matched | 1,171 | 679,264 |
| machine drafts, untouched, match | 1,013 | 576,884 |
| **finished, in `src/`** | **1,263** | **876,108 (99.3%)** |
| don't match | 5 | 6,416 |

- With the American source 89 functions didn't match, and 8 weren't there: the 7 that are open there, and SaveProgress (options.c), which only this release has. The constants of 8 files differed. All of these files are settled now.
- SaveProgress matches; it is LoadSaveProgress of memcard.c, drawn over the options screen.
- The drafts by size: under 256 bytes 498 of 509, up to 1,023 bytes 367 of 405, above that 148 of 214. The three optimised files have none.
- Mistakes planted in the finished `src/`, in two rounds. Every one that wasn't noticed was read, and none is a hole:

| `mutate` | Tried | Noticed | Didn't compile | Not noticed |
|---|---|---|---|---|
| `-s src -n 1 -r 50182` | 1,081 | 1,005 | 68 | 8 |
| without options | 3,258 | 2,780 | 468 | 10 |

Of these 18, 15 give the same code: `while (2)` for `while (1)`, a change inside a `sizeof` that keeps the type, and exchanged labels with the same statements or the same number. The other 3 make a local buffer one byte longer, on
the same stack; `rules` reports that (R6, advisory).

## Two forms that only the bytes show

Each for one place, here and in the American release. `rules` enforces it.

**1. An empty loop in Kalidescope (render.c).** With `do { } while (0);` in front of the packet's first call, all 309 instructions match; without it 9 differ. It was tried at all 92 places between two statements, and only this one
matches. `while (0) { }` gives the same, a loop around the packet doesn't. It is probably what is left of a macro that did something in the studio's own builds. Music 3000 has such a macro, too. Here it is `DEBUG_ONLY()` of
`include/library.h`, which is our name.

**2. The trace of a removed message in FileReadAlloc (file.c).** With `if (FileRead(f, m, len) <= 0) { message_gone(); }`, where message_gone is an empty inline function, all 38 instructions match; without it 11 differ. Music 3000, the
studio's later game with the same function, prints "failed to read from file %s\n" there. What the original had isn't known, only what it does: see the next section. The other three functions of file.c wait until they match.

## The trace of the removed messages

file.c is one file in three of the studio's games. [Music 3000](https://github.com/lemiur/music-3000-europe-decomp) prints messages with scePrintf where this release has none, and [Funkmaster Flex](https://github.com/lemiur/funkmaster-flex-usa-decomp) has a trace of them that gives no code. All four open
functions of file.c have such places, and in all four the original shows something that the compiler removed only after it had given out the registers:

| Function | What the original shows | Music 3000 prints there |
|---|---|---|
| FileSystemInit | ten comparisons with nothing under them; `i` holds a value during the switch | "Disk Type= ..." in each case |
| FileOpen | s1 is saved and never used | "opening file %s\n" and "sceCdSearchFile cmd fail:%d\n" |
| FileReadAlloc | `m` belongs to more than one block of code | "failed to read from file %s\n" |
| FileCDSector | s2 isn't free in the third loop, and nothing uses it | "SHOULD NEVER GET HERE" and "cache nr %d\n" |

Instructions that differ with each candidate in all of these places. FileCDSector has the best shape of its loop in every row:

| In the place of the message | FileSystemInit | FileOpen | FileReadAlloc | FileCDSector |
|---|---|---|---|---|
| nothing | 30 | 6 | 11 | 26 |
| an empty inline function | 30 (11 without `default`) | 6 | **0** | 26 |
| a call the compiler may drop, `__attribute__((const))` | 11 | 6 | **0** | 26 |
| `__asm__("")`, as in Funkmaster Flex | 52 | 12 | 2 | 29 |
| a test of a variable without a value | 20 | 4 | 7 | 23 |

- None fits all four, so what stood there isn't known. 60 forms were tried by hand and 1,024 at random, over all four functions at once.
- The texts aren't in this release's constants, so it wasn't a call with the text as its argument.

## What differs from the American release

Of the American project's 1,260 functions 89 have other code here, and 31 of these another size.

- **The picture:** PAL, so 240 lines in place of 200 and 50 fields a second in place of 60. sceGsResetGraph gets 3 in place of 2. The limits of time follow: the memory card is looked at
  every 50 frames, and the pictures of the demo stay for 750 fields, not 900.
- **Languages:** the game starts with a choice of five. Texts that the American release has only in English come from the language files here, or stand in five languages in the code: the memory card screens, the advertisement, the tutorial
  and the request to plug the controller in.
- **Files:** the skins load `screen.alp` and `bpm1.alp`, the American release `screen2.alp` and `bpm21.alp`. The movies come from `MG2DATA\PAL`, and the saves are called `BESLES-50182`.
- **Saving the configuration** goes through SaveProgress, and what the memory card functions return isn't looked at.
- **Mistakes that the American release no longer has:** exit_mediapl frees the menu whose pad handling called it, and Check_Pad goes on reading it. Here only end_recording keeps an empty track. Both are marked in the source or described there.
- **A mistake that only the American release has:** its legal screen never shows the last of the 13 texts.
- **check_dongle** is another version. Nothing calls it in either release.
- init_media_player still prints the free memory with printf.

## The compiler

All settings are those of the American release. Each was tested again here, on 2026-12-25, with the finished source of 1,261 functions and with the untouched drafts:

| | Source | Drafts |
|---|---|---|
| **as in `config/toolchain.json`** | **1,261** | **1,013** |
| without `"ints": "call"` | 1,208 | 978 |
| without "nosmall" (`-G8` for all files) | 1,208 | 1,011 |
| the optimised files with 2.9-991111 and `"ints": "call"` | 1,205 | |
| the optimised files with `-O3` | 1,245 | |
| the optimised files with `-O0` | 1,128 | |
| all files with 2.9-990721 | 1,127 | 907 |
| all files with 2.9-991111-01, its assembler and `"ints": "call"` | 1,129 | 933 |

- **`"ints": "call"`:** the original converts a float to an int by calling `fptosi`, in all 166 places, and never with `cvt.w.s` or `trunc.w.s`. 2.9-990721 does that, too, and 2.9-991111 doesn't. So the original's release for these files is
  probably one from between July and November 1999. The setting changes one test in a private copy of the compiler (tools/cc.sh, `hh_ints`).
- **"optcc" and "optimised":** `render.c` (86 functions), `rendfunc.c` (38) and `file.c` (16) have no frame pointer: 140 functions, 54,516 bytes. All the others have one. By file, with 990721 and with 991111: file.c 12 and 10,
  rendfunc.c 38 and 15, render.c 83 and 52. The next section has the open functions.
- **"nosmall":** none of the 154 functions of main.c, file.c, rendfunc.c and render.c uses `$gp`; 672 of the other 1,114 do. All 80 variables of up to 8 bytes of these four files stand at 0x4834A0 or below, and all 823 of the others from
  0x4A7200 on, in small data. By file, with and without the setting: main.c 14 and 6, rendfunc.c 38 and 27, render.c 83 and 49, file.c 12 and 12.
- The game was linked with SN's linker (`__sbss_org` and the like), on Windows. That doesn't change the code.

### The open functions with other compilers

Instructions that differ, for the versions in `notes/open/` and, for FileReadAlloc and Kalidescope, in `src/`. In brackets: without the statements for a removed message, and without the empty loop.

| | FileReadAlloc | FileSystemInit | FileCDSector | FileOpen | Kalidescope | render_init | draw_video_menu |
|---|---|---|---|---|---|---|---|
| **2.9-990721 `-O2`, as in the project** | 0 (11) | 11 (30) | 26 | 6 | 0 (9) | 2 | 104 |
| 2.9-990721 `-O3` | 45 (49) | 11 (30) | 248 | 30 | 0 (9) | 2 | 1,129 |
| 2.9-990721 `-O1` | 9 (15) | 77 | 224 | 26 | 284 | 260 | 1,022 |
| 2.9-991111, with or without `ints` | 0 (11) | 21 (40) | 196 | 6 | 50 | 49 | 265 or 274 |
| 2.9-991111a | 0 (11) | 21 (40) | 196 | 6 | 50 | 49 | 274 |
| 2.9-991111-01 | 0 (11) | 21 (40) | 196 | 6 | 50 | 49 | 287 |

No release that we have finishes one of them or comes closer. 2.9-991111a can't be tested for the other files: the change behind `ints` is only for 2.9-991111 and 991111-01.

## The headers' judgements

Each was taken out alone and everything compiled again. The debug info records none of them.

| In `tools/extract.py` | Without it |
|---|---|
| `ALIGNED`: the sceVu0 types are aligned to 16 bytes, as in Sony's libvu0.h | 7 functions of render.c and rendfunc.c are lost |
| "aligned" in `config/game.json`: sceMcTblGetDir to 64, as in libmc.h | view_icon (memcard.c) is lost |
| `VOLATILE_GLOBALS`: oddeven | vblankHandler (disp.c) is lost |
| `NARROW`: FeedBackRect takes r, g and b as `unsigned char`; the debug info has `int` | render.c doesn't compile |
| `OLD_STYLE`: five functions have a declaration with empty brackets, because a call passes something else than the definition takes | the calls don't compile, or Do_USB_Function is lost |

- The American headers also have `volatile` for VoBuf.write, because voBufCreate and voBufReset read it back. That is true for Hard Hitter's version of the file, not for this game, and no function needs it. It is taken out here.
- memcard.c had `(filesize + i)->FileSizeByte` in four places. With the aligned type `filesize[i].FileSizeByte` matches as well, so that is what stands there now.

## What is odd in the debug info

- **Statics:** 41 of the 51 static variables have an offset into their file's data in place of an address. The symbol table has them as `NAME` or `NAME.123`; `tools/statics.h` and `tools/stabs.py` put the two together.
- **`_gp`** is a local symbol.
- **Narrow parameters behind the eighth** are recorded twice: as the int that arrives, and with their own type. The headers have their own type (DrawRectCol).
- **In the optimised files** they are recorded only once, as `int` (FeedBackRect, `NARROW` in tools/extract.py). Locals have their registers there, which `show.py` doesn't print. A local that
  the compiler got rid of has no record at all. So a few locals have names of ours (`frame`, `nr`, `size`, `w`, `h`, `i`): our compiler leaves them out of its debug info, too.
- **`TZOOM`** is two types, in notepara.c and in sampedit.c.

## Open

**5 functions**, the same as in the American release. Each file in `notes/open/` says at its top what differs and what was tried.

| Function | File | Instructions that differ | |
|---|---|---|---|
| render_init | render.c | 2 of 252 | two instructions in the other order |
| FileOpen | file.c | 6 of 35 | an address is computed earlier |
| FileSystemInit | file.c | 11 of 83 | one register; with statements for the removed messages |
| FileCDSector | file.c | 26 of 198 | addresses in the third loop |
| draw_video_menu | render.c | 104 of 1036 | one missing copy of an address, which swaps two registers |

- 59 advisory findings of `rules` are left, all in code that is the American release's, too.
- Five places are marked `guess:`, in legal.c, memcard.c, render.c, sampedit.c and vibuf.c.
- An expression that repeats six times in demomode.c, `x / 16 * 10 + x % 16` for the clock's digits, is Sony's macro `btoi`. It could go to `library.h`.

## For the American project

Its source: https://github.com/lemiur/mtv-music-generator-2-decomp

Kalidescope and FileReadAlloc are finished there, too, since 2026-12-25. The rest was only compiled in a copy and compared with the American executable:

- FileCDSector: the version in `notes/open/` here, with the shape of Music 3000, brings it from 57 to 26 instructions. FileSystemInit goes from 30 to 11.
- `volatile` for VoBuf.write has no evidence in this game: all functions match without it. `filesize[i].FileSizeByte` could replace the pointer arithmetic there; that was compiled only here.
- Two comments could be corrected: get_message_position gives the middle of the screen, not of its top, and in memcard_loop `case 1:` is indented too far.

## Not checked

- Nothing was run. What the game does on screen comes from reading the code.
- The prototypes in `library.h` were written from knowledge of the libraries. A match confirms the number of parameters and their kind, not more.
- The texts behind the numbers of Translate() are in files on the disc, which weren't looked at.
