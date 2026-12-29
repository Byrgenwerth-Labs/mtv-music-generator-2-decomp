# Source rules

**Before any code is left out of this project, for whatever reason, the project's owner has to be asked.** That goes for people and for AI agents alike.

The rules are those of the [Hard Hitter Tennis project](https://github.com/lemiur/hard-hitter-tennis-decomp/blob/main/AGENTS.md). The most important ones, and what is different here:

- **What counts:** every instruction and every address is the original's (`python tools/compare.py`), and `build/bin/rules` has no [match] finding. All functions match. One that no longer does leaves `src/` and goes to
  `notes/open/NAME.c`, with what differs and what was tried.
- **Names** are the recorded ones, odd spellings included. A few locals of the optimised files have no record; their names are ours and marked so. Constants have no recorded names here: they stay numbers, unless a
  hardware manual names them.
- **Generated files:** `include/types.h`, `functions.h`, `globals.h` and the lists in `config/`. Change `tools/extract.py`, not the files.
- **The compilers:** 47 files are built with Sony's 2.9-991111 at `-O0`, and `file.c`, `rendfunc.c` and `render.c` with 2.9-990721 at `-O2`. These three and `main.c` have `-G0`. Compile only through `tools/build.py`,
  `tools/compare.py` or `match`: they apply the settings of `config/toolchain.json`. NOTES.md has the evidence for each.
- **Float to int:** write `(int) x`, never `fptosi(x)`. The setting `"ints": "call"` makes 2.9-991111 call the library function, as the original does in all 166 places.
- **Drafts** (`build/bin/draft NAME`) are a start, not a finished function: read them against `show.py NAME`, and settle every `??` and every `structure:` note. There are none for the three optimised files.
- **`TZOOM`:** notepara.c and sampedit.c have a type of that name each, with other members. Each defines its own.
- **Macros of our own** are in `include/library.h`, marked as ours, and used only where compiling confirms them.
- **Empty tests (R17).** This compiler keeps an empty `if`, an empty `else` and code that can't be reached, so the instructions prove them. `rules` accepts them where the function matches, and asks for a comment in the braces.
- **Two forms that only the bytes show (R17):** `DEBUG_ONLY()`, an empty loop, for one place in Kalidescope (render.c), and `MESSAGE(...)`, a global variable assigned to itself, for a message that the release doesn't have: only in
  file.c, in the 18 places where the game's demo prints one. NOTES.md has the evidence, and what isn't known. `rules` blocks a second empty loop, `x = x` anywhere else unless the original's code shows it, and any function of ours
  that does nothing. It lists the functions with `MESSAGE`, but doesn't count the places.
- **Inline assembly (R18):** only where the original has instructions that C can't give, and only for the stretch that has them.
- **Text from the American source:** a comment has to be true for this release. The picture here has 240 lines and 50 fields a second, not 200 and 60.
- **Texts:** the game's encoding is Windows-1252. `src/` is UTF-8, and the build converts it.
- **Layout:** four spaces, the function's brace on its own line, other braces on the same line, always braced. The original's layout is unknown.
- **C dialect:** gnu89, declarations at the top of a block.
- **Tools:** new ones in C. `tools/` comes from the Hard Hitter and Go Go Golf projects, so parts of it speak of those games.
