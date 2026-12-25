# MTV Music Generator 2 decompilation (USA)

A byte-matching decompilation of **MTV Music Generator 2 (USA)**, PlayStation 2, SLUS-20222, May 2001.
47 of its 50 source files were built unoptimised, and all with debug info, so types, names, source files and lines are the originals.

**Progress: 1,262 of 1,267 functions** of the game's own code compile to the original's bytes, 99.3% of 879,916 bytes, and 48 of the 50 files are complete. Five functions are missing, three of `file.c` and two of
`render.c`: `notes/open/` has the best version of each, with what differs.

NOTES.md says what the code revealed, how the compilers were found, and what is still open.

No executable, picture, sound or other file of the game is in this repository, and neither is a compiler. You need your own copy of the game. The texts that stand in its code are here, because the
source doesn't match without them: the menus, and in `legal.c` the credits and notes about the artists. They belong to their owners. This is an unofficial project, not connected with the game's
developer or publishers.

## Setup

1. Put the disc's `SLUS_202.22` in `orig/`. SHA-1: `ba317f690d3256c0988164c4493c0bf20cda26f8`
2. Get `ee-gcc2.9-991111` and `ee-gcc2.9-990721` from [decompme/compilers](https://github.com/decompme/compilers), each in a folder of its name under `~/ps2-compilers`. For another place, change
   `config/toolchain.json` or set `HH_COMPILERS`. They are Linux programs. The scripts are written for Windows and run them in WSL; plain Linux isn't tested.
3. `python tools/extract.py`, then `python tools/build.py --types`: all 2,279 layout checks must pass.
4. Build the C tools with the host `gcc` in WSL: `wsl.exe -e make -C tools`. They go to `build/bin/`.
5. `bash tools/draft_measure.sh` from Git Bash (about 10 seconds). It writes the drafts to `build/draft/src`, compares them and prints the score.

You need Python 3.9 or later. `pip install capstone` adds instruction text to the listings.

## Working on a function

```
python tools/show.py dec_objects                        # prototype, locals, original source lines and instructions with names
python tools/show.py autogen.c                          # a file's variables and functions, in order
python tools/compare.py --todo 20                       # the smallest functions still to do
python tools/compare.py                                 # the gate: build what changed and compare everything
```

The C tools run in WSL. From PowerShell, put `wsl.exe -e` in front:

```
build/bin/draft dec_objects                             # a first draft in C; also FILE.c, or all -o DIR
build/bin/match dec_objects                             # compile, compare, and show what differs by statement (-a: every instruction)
build/bin/match autogen.c                               # one line for each function in the file
build/bin/near dec_objects                              # near-twins in this game, and in the releases of tools/near.conf
build/bin/rules                                         # check src/ against the source rules (exit code 1: a [match] rule is broken)
```

- Below a MATCH, `structure:` means that the bytes are right but the original was written in another form. Settle these before a function is finished.
- `CONSTANTS` lines, only from `compare.py`, are about the constants of a file as a whole.
- In a draft, `??` marks something it doesn't express.
- To use another source folder: `match -s DIR`; `HH_SRC` for `near` and `rules`; `HH_SRC` and `HH_BUILD` for `compare.py`.

A function counts as matched when its length and every instruction are identical, every address points at the same function, variable or constant as in the original, and it declares
the same static variables. It must also pass the [match] rules (`rules`); until then it is MATCH-PENDING.

## Compiler

| | |
|---|---|
| Compiler, assembler | Sony `ee-gcc 2.9-991111`, C |
| Flags | `-O0 -g -G8 -fno-common`; assembler `-g -G8` |
| `render.c`, `rendfunc.c`, `file.c` | `ee-gcc 2.9-990721` ("optcc" in `config/toolchain.json`), and `-O2` in place of `-O0` ("optimised") |
| these three and `main.c` | `-G0` in place of `-G8`, for the assembler, too ("nosmall") |

2.9-991111 is the closest release that is available for the 47 files, not the exact one: one setting stands in for a difference, `"ints": "call"`. The older compiler is used as it is. NOTES.md, "The compiler" and
"The optimised files", has the evidence.

## Layout

| Path | |
|---|---|
| `src/` | the decompiled C, in one folder like the original's `C:\work\ps2\music3` |
| `include/types.h`, `functions.h`, `globals.h` | generated from the debug info; don't edit |
| `include/library.h` | the library functions that the game calls, and our macros. Written by hand |
| `config/` | the compiler settings, and generated lists of functions, variables and symbols |
| `tools/` | extraction, build, comparison, drafts and the rule checker. `tools/game.h` and the top of `tools/stabs.py` have what is particular to this game |
| `docs/idioms.md` | which C gives which instructions |
| `notes/open/` | the best version of each function that doesn't match, with what was tried |
| `NOTES.md`, `AGENTS.md` | what is known and open; the source rules |

## Is the comparison to be trusted?

`build/bin/mutate` plants a mistake in the matching functions and compares again. A round on the finished source (2026-12-25) planted 955 mistakes that compile, and 5 of them still matched. All were read, and none is a
hole, because they compile to the same code: `while (2)`, twice another variable or element of the same type inside a `sizeof`, and twice two `case` labels with the same number or the same value.

The self-tests of the tools are in [Hard Hitter Tennis](https://github.com/lemiur/hard-hitter-tennis-decomp), where the tools come from.

## Not done yet

- The game was never run for this project. What the comments say about it comes from reading the code.
- There is no link step: functions are compared one by one, and no complete executable is built.
- Many offsets and counts are still plain numbers: the debug info has no names for constants.
- The European release has [a project of its own](https://github.com/lemiur/mtv-music-generator-2-europe-decomp). Its versions of FileCDSector and FileSystemInit, in `notes/open/`, are closer than the ones here.
