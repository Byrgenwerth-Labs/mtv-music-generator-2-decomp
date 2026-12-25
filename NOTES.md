# Notes

## Status, 2026-12-25

All 1,267 functions of the game (879,916 bytes, 50 files) are in `src/` and match, constants included. `rules` has no [match] finding and 66 advisory ones: 35 of names that the debug info doesn't have, or has and we don't (R7), 12 of
inline assembly (R18), 10 of R17 (5 for `MESSAGE()`, one for `DEBUG_ONLY()`, one `volatile`, and three values that the original assigns to themselves, too), 8 of prototypes (R25) and one of a function's file (R15).

Mistakes planted in the finished `src/` (`mutate -s src -n 1 -r 1225`): 1,094 tried, 866 noticed, 223 didn't compile, 5 not noticed. Each of the 5 was read. Four are no holes: `while (2)` for `while (1)`, a change inside a `sizeof` that
keeps the type, exchanged labels with the same statements, and a local buffer one byte longer on the same stack. The fifth is a test in front of a removed message, which the comparison can't see ("The trace of the removed messages").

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
`config/toolchain.json`; none of the workarounds for 2.9-991111 touches it, and the build stops when it is missing. The evidence, measured with the finished source on 2026-12-25:

| Compiler and flags | file.c | rendfunc.c | render.c | of 140 |
|---|---|---|---|---|
| **2.9-990721 `-O2`** | **16** | **38** | **86** | **140** |
| 2.9-990721 `-O3` | 11 | 36 | 73 | 120 |
| 2.9-991111 `-O2`, with `"ints": "call"` | 12 | 15 | 55 | 82 |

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
  the compiler got rid of has no record at all. So a few locals have names of ours (`frame`, `nr`, `size`, `w`, `h`, `i`, `ret`, `cached`): our compiler leaves
  them out of its debug info, too. `cache_nr` in FileCDSector is recorded in the demo.
- **`TZOOM`** is two types, in notepara.c and in sampedit.c.

## Sibling releases

- **Europe** (SLES-50182, 2001-05-01, nine days earlier): the same functions and one more, SaveProgress in options.c. 1,236 have the same size. The others are mostly in memcard.c, mediapl.c, main.c and menutest.c.
- **Europe, demo** (Official PlayStation 2 Magazine 22): an executable of its own, with many messages for the developers still in. All its functions match, too; that project isn't public.
- **Hard Hitter Tennis:** its movie player comes from the same Sony samples. 63 functions of this game have a namesake there: all of vibuf.c, vobuf.c and strfile.c, and part of videodec.c, audiodec.c, readbuf.c and movie.c.

## Two forms that only the bytes show

Both are in this release and in the European one, and only the bytes show them. `rules` keeps them to their places; another place needs a new decision.

**1. An empty loop in Kalidescope (render.c).** With `do { } while (0);` in front of the packet's first call, all 309 instructions match; without it 9 differ. In the European release it was tried at all 92 places between two statements, and only
this one matches. `while (0) { }` gives the same, a loop around the packet doesn't. It is probably what is left of a macro that did something in the studio's own builds. Music 3000 has such a macro, too. Here it is `DEBUG_ONLY()` of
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

Both match since 2026-12-25 with ordinary statements, the same in the European release:

- **draw_video_menu:** case 7 sets `pulse_on` for the second slider as it does for the first, with `else { pulse_on = 0; }`. With `pulse_on = 0;` in front of the `if`, 104 of 1,036 instructions differ, most of them far away: a copy of an
  address is missing in case 6, and two registers are exchanged. The original has a line record for the jump over this `else` (line 2928).
- **render_init:** the last call is `UpdateLoadingScreen(baseperc + 60)`, like those before it. With a plain `60`, 2 of 252 instructions stand in the other order.

## Open

**Judgements that could be wrong**

- `VOLATILE_GLOBALS` in `tools/extract.py`: `oddeven` is volatile, because the original loads the whole word where only a short is needed.
- `OLD_STYLE` in `tools/extract.py`: five functions have a declaration with empty brackets, because a call passes something else than the definition takes. Each has its call as evidence.
- `NARROW` in `tools/extract.py`: FeedBackRect takes r, g and b as `unsigned char`; the debug info has `int`. With `int` it doesn't match, with 990721 either.
- `ALIGNED` and "aligned" in `config/game.json`: the sceVu0 types are aligned to 16 bytes and sceMcTblGetDir to 64, as in Sony's headers. Without the first, 18 functions are lost.
- An expression that repeats six times in demomode.c, `x / 16 * 10 + x % 16` for the clock's digits, is Sony's macro `btoi`. It could go to `library.h`.

## Not checked

- Nothing was run. What the game does on screen comes from reading the code.
- The prototypes in `library.h` were written from knowledge of the libraries. A match confirms the number of parameters and their kind, not more.
