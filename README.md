# MTV Music Generator 2 demo decompilation (Europe)

A byte-matching decompilation of the **demo of MTV Music Generator 2 (Europe)**, PlayStation 2. It is on the disc of the Official PlayStation 2 Magazine Demo 22 (SCED-50744), as `SLES_501.82`. Its source started as that of the finished
full version (https://github.com/lemiur/mtv-music-generator-2-europe-decomp), whose executable has the same name. There is an American one, too (https://github.com/lemiur/mtv-music-generator-2-decomp).
46 of the demo's 49 source files were built unoptimised, and all with debug info, so types, names, source files and lines are the originals.

**Progress: done.** All 1,236 functions of the program's own code (843,760 bytes, 49 files) compile to the original's bytes.

NOTES.md says what differs from the full version, how the compiler settings were tested, which odd forms the source has and why, and what isn't known.

No executable, picture, sound or other file of the demo is in this repository, and neither is a compiler. You need your own copy of the disc. The texts that stand in the program's code are here, because the
source doesn't match without them: the developers' messages and some of the screens. They belong to their owners. This is an unofficial project, not connected with the game's developer or publishers, nor with the magazine.

## Setup

1. Put the disc's `SLES_501.82` (5,997,341 bytes) in `orig/`. SHA-1: `acf22b7b9d6ac838bf6cf7c915b67f8b2b85b1de`. The full version's file of the same name is another one:
   `108ce236432d7a5c9552f727686eb6280ad934f8`. With that one in `orig/full/`, `near` can compare the two; nothing else needs it.
2. Get `ee-gcc2.9-991111` and `ee-gcc2.9-990721` from [decompme/compilers](https://github.com/decompme/compilers), each in a folder of its name under `~/ps2-compilers`. For another place, change "compilers" in
   `config/toolchain.json`, or set `HH_COMPILERS` in both Windows and WSL. They are Linux programs. The scripts are written for Windows and run them in WSL; plain Linux isn't tested.
3. `python tools/extract.py`, then `python tools/build.py --types`: all 2,271 layout checks must pass.
4. Build the C tools with the host `gcc` in WSL: `wsl.exe -e make -C tools`. They go to `build/bin/`.
5. `python tools/compare.py` must say `1236 of 1236 functions match`, and `wsl.exe -e build/bin/rules` must report 0 [match] findings.

You need Python 3.9 or later. `pip install capstone` adds instruction text to the listings.

## Working on a function

```
python tools/show.py check_dongle                       # prototype, locals, original source lines and instructions with names
python tools/show.py autogen.c                          # a file's variables and functions, in order
python tools/compare.py                                 # the gate: build what changed and compare everything
```

The C tools run in WSL. From PowerShell, put `wsl.exe -e` in front:

```
build/bin/match check_dongle                            # compile, compare, and show what differs by statement (-a: every instruction)
build/bin/match autogen.c                               # one line for each function in the file
build/bin/near check_dongle                             # near-twins in this program, and in the releases of tools/near.conf
build/bin/rules                                         # check src/ against the source rules (exit code 1: a [match] rule is broken)
build/bin/draft check_dongle                            # a first draft in C; also FILE.c, or all -o DIR
```

- Below a MATCH, `structure:` means that the bytes are right but the original may have been written in another form.
- `CONSTANTS` lines, only from `compare.py`, are about the constants of a file as a whole.
- In a draft, `??` marks something it doesn't express. `bash tools/draft_measure.sh`, from Git Bash, drafts everything and prints the score.
- To use another source folder: `match -s DIR`; `HH_SRC` for `near` and `rules`; `HH_SRC` and `HH_BUILD` for `compare.py`. `HH_JOBS` is the number of files that are compiled at once.

A function counts as matched when its length and every instruction are identical, every address points at the same function, variable or constant as in the original, and it declares
the same static variables. It must also pass the [match] rules (`rules`); until then it is MATCH-PENDING.

## Compiler

| | |
|---|---|
| Compiler, assembler | Sony `ee-gcc 2.9-991111`, C |
| Flags | `-O0 -g -G8 -fno-common`; assembler `-g -G8` |
| `render.c`, `rendfunc.c`, `file.c` | `ee-gcc 2.9-990721` ("optcc" in `config/toolchain.json`), and `-O2` in place of `-O0` ("optimised") |
| these three and `main.c` | `-G0` in place of `-G8`, for the assembler, too ("nosmall") |

2.9-991111 is the closest release that is available for the other 46 files, not the exact one: one setting stands in for a difference, `"ints": "call"`. The older compiler is used as it is. NOTES.md, "The compiler", has the
evidence from this program.

## Layout

| Path | |
|---|---|
| `src/` | the decompiled C, in one folder like the original's `C:\demodisc` |
| `include/types.h`, `functions.h`, `globals.h` | generated from the debug info; don't edit |
| `include/library.h` | the library functions that the program calls, and our macros. Written by hand |
| `config/` | the compiler settings, and generated lists of functions, variables and symbols |
| `tools/` | extraction, build, comparison, drafts and the rule checker. `tools/game.h` and the top of `tools/stabs.py` have what is particular to this program |
| `docs/idioms.md` | which C gives which instructions |
| `NOTES.md`, `AGENTS.md` | what is known and what isn't; the source rules |

## Is the comparison to be trusted?

`build/bin/mutate` plants a mistake in the matching functions and compares again. Two rounds on the finished source (2026-12-25) planted 2,132 mistakes, and 1,836 of them compiled. 1,828 were noticed. The other 8 were read, and none is
a hole: five compile to the same code, and three make a local buffer one byte longer, on the same stack.

The self-tests of the tools are in [Hard Hitter Tennis](https://github.com/lemiur/hard-hitter-tennis-decomp), where the tools come from.

## Not done yet

- The program was never run for this project. What the comments say about it comes from reading the code.
- There is no link step: functions are compared one by one, and no complete executable is built.
- Many offsets and counts are still plain numbers: the debug info has no names for constants.
- A few locals of the three optimised files have names of ours, because the debug info doesn't list them. They are marked `our name`.
