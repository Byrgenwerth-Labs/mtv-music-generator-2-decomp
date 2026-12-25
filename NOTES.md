# Notes

## Status, 2026-12-25

| | Functions | Bytes |
|---|---|---|
| in the game | 1,268 | 882,524 |
| the American source, untouched, matched | 1,171 | 679,264 |
| machine drafts, untouched, match | 1,013 | 576,884 |
| **finished, in `src/`** | **1,268** | **882,524 (100%)** |

- All 50 files are complete, constants included. `rules` has no [match] finding and 66 advisory ones, the same as for the American release: 35 of names that the debug info doesn't have, or has and we don't (R7), 12 of inline assembly (R18),
  10 of R17 (5 for `MESSAGE()`, one for `DEBUG_ONLY()`, one `volatile`, and three values that the original assigns to themselves, too), 8 of prototypes (R25) and one of a function's file (R15).
- With the American source 89 functions didn't match, and 8 weren't there: the 7 that were open there at the time, and SaveProgress (options.c), which only this release has. The constants of 8 files differed.
- SaveProgress matches; it is LoadSaveProgress of memcard.c, drawn over the options screen.
- The drafts by size: under 256 bytes 498 of 509, up to 1,023 bytes 367 of 405, above that 148 of 214. The three optimised files have none.
- Mistakes planted in the finished `src/`. Every one that wasn't noticed was read:

| `mutate` | Functions | Tried | Noticed | Didn't compile | Not noticed |
|---|---|---|---|---|---|
| `-s src -n 1 -r 50182` | 1,263 | 1,081 | 1,005 | 68 | 8 |
| without options | 1,263 | 3,258 | 2,780 | 468 | 10 |
| `-s src -n 1 -r 1225` | all | 1,094 | 944 | 144 | 6 |
| `-s src -n 5 -r 77` | all | 5,420 | 4,533 | 860 | 27 |

12 of the last 33 are in the texts of the removed messages, or in the tests and labels in front of them: the comparison can't see those (next sections). The other 21, and the 18 of the first two rounds, are no holes. They give the same
code: `while (2)` for `while (1)`, a change inside a `sizeof` that keeps the type, and exchanged labels with the same statements or the same number. Or they make a local buffer one byte longer, on the same stack, which `rules` reports
(R6, advisory).

## Two forms that only the bytes show

Both are in this release and in the American one, and only the bytes show them. `rules` keeps them to their places; another place needs a new decision.

**1. An empty loop in Kalidescope (render.c).** With `do { } while (0);` in front of the packet's first call, all 309 instructions match; without it 9 differ. It was tried at all 92 places between two statements, and only this one
matches. `while (0) { }` gives the same, a loop around the packet doesn't. It is probably what is left of a macro that did something in the studio's own builds. Music 3000 has such a macro, too. Here it is `DEBUG_ONLY()` of
`include/library.h`, which is our name.

**2. `MESSAGE(...)` in file.c, for messages that the release doesn't have.** It stands in the 18 places where the demo prints one, and assigns a global variable to itself: `(message_off = message_off)`. That gives no instruction. With it
all 16 functions of the file match, without it four of them don't. Both names are ours; the texts are the demo's. It replaces `message_gone()`, an empty inline function that stood in FileReadAlloc before. The next
section has the evidence, and what isn't known.

## The trace of the removed messages

The demo of this game has the same file.c with 18 calls of printf that this release lacks. It matches in full, and apart from comments its source differs from ours only in these 18 lines. [Music 3000](https://github.com/lemiur/music-3000-europe-decomp),
a later game of the studio, prints the same 18 texts. None of them is in this release's executable. But the original shows that something stood in their places until the compiler had given out the registers:

| Function | Messages in the demo | Instructions that differ with nothing in their place |
|---|---|---|
| FileSystemInit | 11: the kind of disc | 30 of 83 |
| FileGetFreeFile | 1: "no free handles" | none |
| FileOpen | 2: "opening file", "sceCdSearchFile cmd fail" | 6 of 35 |
| FileCDSector | 2: "SHOULD NEVER GET HERE", "cache nr" | 26 of 198 |
| FileReadAlloc | 2: "failed to open file", "failed to read from file" | 11 of 38 |

Instructions that differ with each form in all 18 places:

| In the place of the message | FileSystemInit | FileOpen | FileCDSector | FileReadAlloc |
|---|---|---|---|---|
| nothing; `if (0) printf(...)`; a global variable that is only read | 30 | 6 | 26 | 11 |
| an empty inline function | 30 | 6 | 26 | **0** |
| a call the compiler may drop, `__attribute__((const))` | 11 | 6 | 26 | **0** |
| `__asm__("")`, as in [Funkmaster Flex](https://github.com/lemiur/funkmaster-flex-usa-decomp) | 52 | 12 | 29 | 2 |
| `do { } while (0)` | 30 | 10 | 31 | 17 |
| `age_count` assigned to itself | **0** | **0** | 26 | **0** |
| `file_count` assigned to itself | **0** | 6 | **0** | **0** |
| a global `float` that nothing else uses, assigned to itself | 11 | **0** | **0** | **0** |
| **a global or static `int`, or a global `char` or pointer, that nothing else uses, assigned to itself** | **0** | **0** | **0** | **0** |

The line records of the original agree with it. In FileGetFreeFile, FileOpen, FileCDSector and FileReadAlloc ours stand at the same instructions and in the same order. In FileSystemInit ours has one more, for the brace in front of the
`else`: the original wrote that `if` without braces. It also has 15 lines from the `switch` to the next statement (146 to 161), enough for eleven cases of one line each. An empty inline function would leave records of its own: 20 in
FileReadAlloc, where the original has 16.

**What isn't known:**

- **What stood there.** The bytes show the trace, not the statement. Another one with the same trace is possible.
- **Which variable it was.** Not `age_count` or `file_count`, and not a `float`. The debug info doesn't name one, and `message_off` is only declared.
- **Whether all 18 were there.** Taken out one at a time, only 6 are missed: "PlayStation2 DVD", both of FileOpen, both of FileCDSector, and "failed to read from file". The other 12 rest on the demo. The DVD case alone isn't enough for
  FileSystemInit, though: then 24 instructions differ.
- **The texts, and some of the tests in front of them.** `!=` for `==` in FileOpen's `if (ret == 0)`, or `<` for `<=` in FileReadAlloc's `if (ret <= 0)`, gives the same code. Both are written as in the demo.

## The last two functions of render.c

Both match since 2026-12-25 with ordinary statements, the same in the American release:

- **draw_video_menu:** case 7 sets `pulse_on` for the second slider as it does for the first, with `else { pulse_on = 0; }`. With `pulse_on = 0;` in front of the `if`, 104 of 1,036 instructions differ, most of them far away: a copy of an
  address is missing in case 6, and two registers are exchanged. The original has a line record for the jump over this `else` (line 2928).
- **render_init:** the last call is `UpdateLoadingScreen(baseperc + 60)`, like those before it. With a plain `60`, 2 of 252 instructions stand in the other order.

## What differs from the American release

Of the 1,260 functions that the American project had when this one started, 89 have other code here, and 31 of these another size.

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

All settings are those of the American release. Each was tested again here, on 2026-12-25, with the finished source and with the untouched drafts:

| | Source | Drafts |
|---|---|---|
| **as in `config/toolchain.json`** | **1,268** | **1,013** |
| without `"ints": "call"` | 1,215 | 978 |
| without "nosmall" (`-G8` for all files) | 1,208 | 1,011 |
| the optimised files with 2.9-991111 and `"ints": "call"` | 1,210 | |
| the optimised files with `-O3` | 1,248 | |
| the optimised files with `-O0` | 1,128 | |
| all files with 2.9-990721 | 1,134 | 907 |
| the other 47 files with 2.9-991111-01 and `"ints": "call"`, and all files with its assembler | 1,133 | 933 |

- **`"ints": "call"`:** the original converts a float to an int by calling `fptosi`, in all 166 places, and never with `cvt.w.s` or `trunc.w.s`. 2.9-990721 does that, too, and 2.9-991111 doesn't. So the original's release for these files is
  probably one from between July and November 1999. The setting changes one test in a private copy of the compiler (tools/cc.sh, `hh_ints`).
- **"optcc" and "optimised":** `render.c` (86 functions), `rendfunc.c` (38) and `file.c` (16) have no frame pointer: 140 functions, 54,516 bytes. All the others have one. The table below
  has them with other compilers.
- **"nosmall":** none of the 154 functions of main.c, file.c, rendfunc.c and render.c uses `$gp`; 672 of the other 1,114 do. All 80 variables of up to 8 bytes of these four files stand at 0x4834A0 or below, and all 823 of the others from
  0x4A7200 on, in small data. By file, with and without the setting: main.c 14 and 6, rendfunc.c 38 and 27, render.c 86 and 49, file.c 16 and 12.
- The game was linked with SN's linker (`__sbss_org` and the like), on Windows. That doesn't change the code.

The functions of the optimised files that match, with each compiler we have:

| | file.c | rendfunc.c | render.c | of 140 |
|---|---|---|---|---|
| **2.9-990721 `-O2`, as in the project** | **16** | **38** | **86** | **140** |
| 2.9-990721 `-O3` | 11 | 36 | 73 | 120 |
| 2.9-990721 `-O1` | 2 | 4 | 2 | 8 |
| 2.9-991111 `-O2`, with `"ints": "call"` | 12 | 15 | 55 | 82 |
| 2.9-991111 or 2.9-991111a `-O2` | 12 | 15 | 52 | 79 |
| 2.9-991111-01 `-O2` | 12 | 14 | 50 | 76 |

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
  the compiler got rid of has no record at all. So a few locals have names of ours (`frame`, `nr`, `size`, `w`, `h`, `i`, `ret`, `cached`): our compiler leaves
  them out of its debug info, too. `cache_nr` in FileCDSector is recorded in the demo.
- **`TZOOM`** is two types, in notepara.c and in sampedit.c.

## Open

No function. What could still be looked at:

- Five places are marked `guess:`, in legal.c, memcard.c, render.c, sampedit.c and vibuf.c.
- An expression that repeats six times in demomode.c, `x / 16 * 10 + x % 16` for the clock's digits, is Sony's macro `btoi`. It could go to `library.h`.

## For the American project

Its source: https://github.com/lemiur/mtv-music-generator-2-decomp

- `volatile` for VoBuf.write has no evidence in this game: all functions match without it here. `filesize[i].FileSizeByte` could replace the pointer arithmetic in memcard.c there; that was compiled only here.
- Two comments could be corrected: get_message_position gives the middle of the screen, not of its top, and in memcard_loop `case 1:` is indented too far.

## Not checked

- Nothing was run. What the game does on screen comes from reading the code.
- The prototypes in `library.h` were written from knowledge of the libraries. A match confirms the number of parameters and their kind, not more.
- The texts behind the numbers of Translate() are in files on the disc, which weren't looked at.
