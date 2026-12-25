# Notes

## What the machine drafts reach

Drafts of the 47 unoptimised files as `tools/draft.c` writes them, compared with the retail game (2026-12-24). They were the starting point of `src/`.

| Function size | Functions | Drafts that match | without `"ints": "call"` |
|---|---|---|---|
| under 256 bytes | 508 | 496 (98%) | 495 (97%) |
| 256 to 1,023 bytes | 406 | 366 (90%) | 352 (87%) |
| 1,024 bytes and up | 213 | 146 (69%) | 126 (59%) |
| **all** | **1,127** | **1,008 (89%)**, 572,716 bytes, 69.4% | 973 (86%), 496,760 bytes, 60.2% |

- This was measured with `-G8` for every file; main.c turned out to need `-G0` (see "The four files without small data"). With that, 1,012 drafts match.
- All matching drafts pass the [match] rules.
- Every function matches in 9 files: audiodec.c, legal.c, mediapl.c, menu.c, modules.c, pointer.c, readbuf.c, shortcut.c, videolib.c.
- 5 drafts don't compile: MC_create_directory, Sort_Into_Order, check_dongle, undo_history_breakdowns, undo_redo.
- Mistakes planted in the matching drafts (`mutate -r 11`): 867 tried, 738 noticed, 125 didn't compile, 4 not noticed. None of the four changes the code: `while (2)`, `sizeof` of another variable of the same
  size, and twice a local `char buffer[51]` in place of 50, which takes the same stack. `rules` reports that one (R6, advisory).

## The optimised files

`render.c` (86 functions), `rendfunc.c` (38) and `file.c` (16) have no frame pointer: 140 functions, 54,556 bytes, 6.2% of the code. All the others have one. They were built with **another compiler than the
other 47 files: 2.9-990721, of July 1999, as it is**, with `-O2 -g -G0 -fno-common` and the same assembler. The setting is "optcc" in
`config/toolchain.json`; none of the workarounds for 2.9-991111 touches it, and the build stops when it is missing. The evidence, measured with the same finished source:

| Compiler and flags | file.c | rendfunc.c | render.c | of 140 |
|---|---|---|---|---|
| **2.9-990721 `-O2`** | 12 | 38 | 83 | **133** |
| 2.9-990721 `-O3` | 12 | 36 | 71 | 119 |
| 2.9-991111 `-O2`, with `"ints": "call"` | 10 | 15 | 55 | 80 |

- It explains three differences at once that had no answer with 2.9-991111: the original calls `fptosi`, keeps copies of values in registers (`move s2,v1` in the wave forms of rendfunc.c), and has no `nop` in
  its 17 short loops. 990721 has no step for that: `mips_r5900_lengthen_loops` isn't in the symbol table of its cc1.
- For the other files it is the worse one: 105 drafts are lost with it (see "The compiler").

## The four files without small data

`main.c`, `file.c`, `rendfunc.c` and `render.c` were built with `-G0`, all other files with `-G8`. The setting is "nosmall" in `config/toolchain.json`; it changes the flags of the compiler and of the assembler
(`hh_flags` and `hh_asflags` in tools/cc.sh). The evidence:

- In `config/variables.csv`, all 80 variables of up to 8 bytes of these four files are in .data and .bss, below 0x4A0000. Those of every other file are in small data, above it.
- None of their 154 functions uses `$gp`; 672 of the other 1,113 do. main.c loads even the text "QSR14B" (7 bytes, in check_dongle) with `lui`.
- The functions that matched with it, still with 2.9-991111. None was lost:

| File | with `-G8` | with `-G0` |
|---|---|---|
| main.c | 6 of 14 | **14** |
| file.c | 10 of 16 | 10 |
| rendfunc.c | 7 of 38 | 15 |
| render.c | 39 of 86 | 54 |
| together | 62 of 154 | **93** |

## The compiler

The same drafts with every release of the 2.9 family and SN's compilers. `+` and `-`: functions gained and lost against the first row.

| Compiler | Match | |
|---|---|---|
| 2.9-991111 | 973 | 2.9-991111a gives the same |
| 2.9-991111-01, with `"ints": "call"` | 992 | 16 fewer than 991111 with the setting: its assembler leaves out the `nop` behind a float compare, and it adds two in front of some `div.s` |
| 2.9-990721 | 903 | loses 105 of the best row's |
| SN 2.95.2-273a, 2.95.3-114, 2.95.3-136 | 0 | save registers with `sq`; the original has `sd` |
| **2.9-991111 with `"ints": "call"`** | **1,008** | in use: +35, none lost |

- **`"ints": "call"`:** the original converts a float to an int by calling `fptosi`, in all 166 places, and never with `cvt.w.s`. 2.9-990721 does that, too, and 2.9-991111 doesn't. So the original's release
  for these files is probably one from between July and November 1999, as for Japanese Go Go Golf. The setting changes one test in a private copy of the compiler (tools/cc.sh, `hh_ints`), so that it behaves like 990721 there.
- The other two settings of that game, `loops` and `varargs`, aren't needed: this game has no empty endless loop and no function of its own with `...`.
- The game was linked with SN's linker (`__sbss_org` and the like), on Windows. That doesn't change the code.

## What is odd in the debug info

- **Statics:** 40 of the 50 static variables have an offset into their file's data in place of an address. The symbol table has them as `NAME` or `NAME.123`; `tools/statics.h` and `tools/stabs.py` put the two together.
- **`_gp`** is a local symbol.
- **Narrow parameters behind the eighth** are recorded twice: as the int that arrives, and with their own type. The headers have their own type (DrawRectCol).
- **In the optimised files** they are recorded only once, as `int` (FeedBackRect, `NARROW` in tools/extract.py). Locals have their registers there, which `show.py` doesn't print. A local that
  the compiler got rid of has no record at all. So a few locals have names of ours (`frame`, `nr`, `size`, `w`, `h`, `i`): our compiler leaves them out of its debug info, too.
- **`TZOOM`** is two types, in notepara.c and in sampedit.c.

## Sibling releases

- **Europe** (SLES-50182, 2001-05-01, nine days earlier): the same functions and one more, SaveProgress in options.c. 1,236 have the same size. The others are mostly in memcard.c, mediapl.c, main.c and menutest.c.
- **Europe, demo** (Official PlayStation 2 Magazine 22): not compared.
- **Hard Hitter Tennis:** its movie player comes from the same Sony samples. 63 functions of this game have a namesake there: all of vibuf.c, vobuf.c and strfile.c, and part of videodec.c, audiodec.c, readbuf.c and movie.c.

## Open

**5 functions**, all written, in `notes/open/`. Each file says at its top what differs and what was tried.

| Function | File | Instructions that differ | |
|---|---|---|---|
| render_init | render.c | 2 of 252 | two instructions in the other order |
| FileOpen | file.c | 6 of 35 | an address is computed earlier |
| FileSystemInit | file.c | 30 of 83 | a `switch` with ten cases and nothing left under them |
| FileCDSector | file.c | 57 of 198 | `buffer` and `readbuf` share a register |
| draw_video_menu | render.c | 104 of 1036 | one missing copy of an address, which swaps two registers |

FileSystemInit stays open on purpose: its comparisons come back only with a statement under each case that does nothing, and nothing shows what stood there.

**Two forms that only the bytes show**, each for one place, here and in the European release, where they were found:

- `DEBUG_ONLY()` in Kalidescope (render.c), an empty loop in front of the packet's first call. Without it 9 of 309 instructions differ: the compiler works out a sum that the original adds when it runs. In the European release it was
  tried at all 92 places between two statements, and only this one matches. It is probably what is left of a debug macro; Music 3000, the studio's later game, has such a macro, too. The name is ours.
- `message_gone()` in FileReadAlloc (file.c), an empty inline function under the test of FileRead's result. Without it 11 of 38 instructions differ, two registers swapped. Music 3000 prints "failed to read from file %s\n" there. What
  the original had isn't known.

**Judgements that could be wrong**

- `VOLATILE_GLOBALS` in `tools/extract.py`: `oddeven` is volatile, because the original loads the whole word where only a short is needed.
- `OLD_STYLE` in `tools/extract.py`: five functions have a declaration with empty brackets, because a call passes something else than the definition takes. Each has its call as evidence.
- `NARROW` in `tools/extract.py`: FeedBackRect takes r, g and b as `unsigned char`; the debug info has `int`. With `int` it doesn't match, with 990721 either.
- `ALIGNED` and "aligned" in `config/game.json`: the sceVu0 types are aligned to 16 bytes and sceMcTblGetDir to 64, as in Sony's headers. Without the first, 18 functions are lost.
- In loadsave.c the offset of a volume track is read as a 32-bit field (marked `guess:`).
- An expression that repeats six times in demomode.c, `x / 16 * 10 + x % 16` for the clock's digits, is Sony's macro `btoi`. It could go to `library.h`.

## Not checked

- Nothing was run. What the game does on screen comes from reading the code.
- The prototypes in `library.h` were written from knowledge of the libraries. A match confirms the number of parameters and their kind, not more.
