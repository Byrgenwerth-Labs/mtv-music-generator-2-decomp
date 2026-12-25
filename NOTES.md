# Notes

## Status, 2026-12-25

| | Functions | Bytes |
|---|---|---|
| in the game | 1,236 | 843,760 |
| the full version's source, untouched, matches | 460 | 154,580 |
| machine drafts, untouched, match | 988 | 561,368 |
| **finished, in `src/`** | **1,236** | **843,760 (100%)** |

- All 49 files are complete, constants included. `rules` has no [match] finding and 60 advisory ones: 36 names of locals that the debug info doesn't have, or has and we don't (R7), 12 of inline assembly (R18), 7 calls
  without a prototype (R25), 4 of R17 (the `volatile` below, and three values assigned to themselves) and the place of G3Packet in rendfunc.c (R15).
- With the full version's source many functions weren't compared at all, because 22 of its files don't compile against this program's types.
- The drafts by size: under 256 bytes 473 of 550 match, up to 1,023 bytes 379 of 481, above that 136 of 205.
- Mistakes planted in the finished `src/` (`mutate -s src -n 2 -r 91`): 2,132 tried, 296 of them didn't compile, 1,828 were noticed and 8 not. Each of the 8 was read, and none is a hole. Five give the same code: a change
  inside a `sizeof` that keeps the size (3), and exchanged labels with the same statements or the same number (2). The other 3 make a local buffer one byte longer, on the same stack.

## Odd forms

Each stands only at the places named here, because the instructions show it there. The addresses are offsets into the function.

**1. `else if (1) { ... } else { ... }` in music3thread (main.c).** The last arm is never reached. The original has its code, with a jump around it and no test in front:

    5f4  b     66c            the end of `if (COVERMOUNT_DEMO)`
    5fc  lui   v0,dongle_found     the arm with the dongle: no test before it
    ...
    644  b     66c            jumps over the next arm
    64c  lui   v0,gamemode    `if (gamemode) { gamemode(); }`: nothing jumps here
    66c  ...

What the constant was called isn't known: probably a macro that says whether a build asks for the dongle.

**2. `if (1) { ... } else { ... }` in File_Select (mediapl.c).** The same: the name of a movie on the disc, then the name of one on the developers' computer, which nothing reaches.

    164  jal   sprintf        "cdrom0:\MG2DATA\%s;1"
    16c  b     194
    174  addiu v1,fp,the_fmv  nothing jumps here
    18c  jal   sprintf        "host0:%s"
    194  ...

**3. Empty `if (!run_diamond)` in draw_pointer (pointer.c).** The test is there, and its jump goes to the next statement. By the recorded lines there is room for 20 lines between the two (172 and 193).

    600  lui   v0,run_diamond
    604  lb    v0,run_diamond(v0)
    608  bnez  v0,610
    60c  nop
    610  sw    zero,numLines(fp)

**4. Five more empty blocks,** in the same places as in the full version. They have the comment `nothing under this test in the release`.

| Function | Form | Instructions |
|---|---|---|
| test_f1 (comms.c) | `if (h->opt == 254) { }` | 10c `bne v1,v0,114` |
| video_event (jammode.c) | `if (record_mode == 3) { }` | 5d0 `bne v0,v1,5d8` |
| Draw_keys (riffedit.c) | `if (...) { } else if (...) { } else { ... }`: two arms | 92c `beqz v0,93c`, 934 `b 142c`; 958 `beqz v1,968`, 960 `b 142c` |
| set_trigger_reg (notepara.c) | an empty `else { }` | fc `b 104`: only a jump to the next instruction, no test |

**5. `x = x` three times in Process_object_menu (videolib.c),** with `equation->equ[curr_equation].value1`. The original works out the address twice, loads the value and stores it in the same place: `lwc1 f0,0(a0)` and
`swc1 f0,0(v0)` at 11c4, 1238 and 14ac. Two other arms of the same `else if` chain take the smaller or larger of the value and 1, so it may be what a macro left.

## This demo and the full version

The [full version](https://github.com/lemiur/mtv-music-generator-2-europe-decomp) (1 May 2001) has 1,268 functions, 882,524 bytes, in 50 files. 1,219 functions have the same name and file in both; 352 of these have another size and 11 other parameters. The two
executables have the same name, `SLES_501.82`. When the demo was built isn't known: no date was found in its executable. Its source looks like the older one: it still has
developers' messages and a dongle, and lacks checks and screens.

**Only in the demo (17):** CDdebug (drawimag.c); render_preview (render.c); MC_Check_memory_Card (jmemcard.c); set_accept, print_config, initialise_config (cconfig.c); show_mem_avail, show_nr_riffs, show_nr_samples,
show_nr_notes (options.c); save_configs, save_configurations, wait_frame_update, load_cd_anim, show_name, create_Dir, prepare_to_format (memcard.c).

**Only in the full version (49):**

- legal.c, all 10: the legal screen
- memcard.c, 13: create_card_string, create_card_string2, set_memcard_menu_focus, round_to_cluster, show_jukebox_error, in_jukebox_list, draw_directory_icon, create_dir, proceed_to_save, check_format, re_enter_file_name,
  overwrite_the_config, file_already_there
- menutest.c, 5: do_full_scr, init_default_label, init_default_vol, init_default_bpm, init_default_sfx
- jammode.c, 4: Check_for_unused_samples, ask_to_clear_recording, ask_to_delete_last_recording, Quit_Jam_mode
- videolib.c, 4: actually_set_preset, actually_inc_preset, actually_dec_preset, GetMenuHeaders
- options.c, 3: get_current_time_signature, set_current_time_signature, init_register
- two each: SS_reset_jam_timing and SS_delete_sample_optimise (comms.c); remove_dead_riff and resurrect_dead_riff (riffedit.c); config_loaded_message and check_bomb_date (language.c)
- one each: finish_track_resizing (musictrack.c), ASyncIsEmpty (jwad.c), FontBodge (jfont.c), Actually_Do_USB (sampedit.c)

**What the program does differently:**

- **Two ways to start.** With 5 arguments or more, as a demo disc's launcher passes them, it is a covermount demo: after 60 seconds without input it plays a song from the disc, and it ends when that song is over, after 240 seconds, or
  with start and select. The launcher can name other times. In ten places it then only shows message 389: the jam mode, the sample editor, the USB sampler, the video editor, the automatic video, the video viewer, the list of skins,
  saving the options, and changing the memory card, up and down.
- **A dongle.** Started without those arguments, it asks for a memory card with the file `Dongle/Dongle` before it runs any screen (check_dongle). In the full version nothing calls that function.
- **Languages:** the choice comes without a look at the memory cards for a saved configuration. The loading screen has a picture for each of the five languages. The text tables have 450 entries, not 500, and the numbers for Translate() are one less from
  274 on. Those of `vitems` are one less from 33 to 61 and two less from 82 on.
- **Messages:** many printf calls are still in. Those of file.c stand where the full version has only a trace of them.
- **The configuration:** `accept` is a function that can be put on another button, one of five (set_accept).
- **Files:** the movies are CODIES, JESTER, VJPAL and MTV.PSS in `MG2DATA`. Saves are called `BESLES-50182`.
- **Checks that aren't there yet:** render_load_from_mem writes past the end of the video track when an appended video is too long, and doesn't look whether a riff could be made. The full version tests both.

## The compiler

The settings are those of the [American release](https://github.com/lemiur/mtv-music-generator-2-decomp). Each was taken out alone or changed, and the finished source was compiled again, on 2026-12-25:

| | Functions that match |
|---|---|
| **as in `config/toolchain.json`** | **1,236** |
| without `"ints": "call"` | 1,178 |
| without "nosmall" (`-G8` for all files) | 1,177 |
| the optimised files with 2.9-991111 and `"ints": "call"` | 1,177 |
| the optimised files with 2.9-991111-01 | 1,173 |
| the optimised files with `-O3` | 1,216 |
| the optimised files with `-O1` | 1,103 |
| the optimised files with `-O0` | 1,095 |
| all files with 2.9-990721 | 1,105 |
| all files with 2.9-991111-01, its assembler and `"ints": "call"` | 1,064 |

- **`"ints": "call"`:** the original converts a float to an int by calling `fptosi`, in all 164 places, and never with `cvt.w.s` or `trunc.w.s`. 2.9-990721 does that, too, and 2.9-991111 doesn't. So the original's release for these files
  is probably one from between July and November 1999. The setting changes one test in a private copy of the compiler (tools/cc.sh, `hh_ints`).
- **"optcc" and "optimised":** `render.c` (87 functions), `rendfunc.c` (38) and `file.c` (16) have no frame pointer: 141 functions, 54,032 bytes. All 1,095 others have one.
- **"nosmall":** none of the 155 functions of main.c, file.c, rendfunc.c and render.c uses `$gp`; 656 of the other 1,081 do. All 77 variables of up to 8 bytes of these four files stand at 0x478470 or below, and all 807 of the others from
  0x491080 on, where the small data begins.

## The headers' judgements

The debug info records none of them. Each was taken out alone and everything compiled again.

| In `tools/extract.py` | Without it |
|---|---|
| `ALIGNED`: the sceVu0 types are aligned to 16 bytes, as in Sony's libvu0.h | 4 functions of rendfunc.c and 3 of render.c are lost |
| "aligned" in `config/game.json`: sceMcTblGetDir to 64, as in libmc.h | 17 functions of memcard.c are lost. `memcard` proves it, too: its recorded size is 12,800 bytes, and without the alignment it has 12,720 |
| `VOLATILE_GLOBALS`: oddeven | vblankHandler (disp.c) is lost when `volatile` goes from disp.c, too |
| `NARROW`: FeedBackRect takes r, g and b as `unsigned char`; the debug info has `int` | render.c doesn't compile |
| `OLD_STYLE`: SetAlphaBlend, redo_riff_breakdowns, Get_Directory and draw_jam_pad have a declaration with empty brackets, because a call passes something else than the definition takes | the calls don't compile |
| `OLD_STYLE`: USB_open_sampler, because sampedit.c passes a 64-bit size | Do_USB_Function (sampedit.c) is lost |

## What is odd in the debug info

- **Statics:** 132 of the 143 static variables in the debug info have an offset into their file's data in place of an address. The symbol table has them as `NAME` or `NAME.123`; `tools/statics.h` and `tools/stabs.py` put the
  two together.
- **`_gp`** is a local symbol.
- **The optimised files** have no record of a local that the compiler got rid of, and record narrow parameters on the stack as `int` (FeedBackRect). So a few locals have names of ours; each says so in a comment.
- **`TZOOM`** is two types, in notepara.c and in sampedit.c.

## Mistakes of the original

They are kept. 118 places in 30 files are marked: `grep -n "BUG:" src/*.c`. The ones that matter most:

- **Writing or reading past the end:** init_jam_mode and Draw_message (jammode.c) index two-column tables of four rows with a fifth row or a third column. diamond_riff_editor and the two diamond_replace functions (diamond.c), paste_riff
  (musictrack.c), BuildEETrackAppend (loadsave.c) and render_load_from_mem (render.c) don't check the end of a column or track near the last row.
- **Memory used after it was freed:** exit_mediapl frees the menu whose pad handling called it, and Check_Pad goes on reading it.
- **Values that were never set:** delete_vol, delete_bpm and delete_sfx (diamond.c), process_animation (animicon.c), FX_Ok (fxeditor.c), FontLoad (jfont.c), Video_edit_init (videolib.c).
- **A semaphore that isn't given back:** viBufAddDMA (vibuf.c), when the channel is stopped.
- **Wrong values:** auto_generate_video_go loads the cameras with the names of the effects. Variable 12 of the lights, the height of the second one, sets that of the third. SS_comms_load_aif puts the start of a loop at twice its place.
  USB_check_for_sampler and USB_open_sampler send a command with length 0.
- **A message that is always wrong:** FileReadAlloc reports "failed to read from file" for every file, because FileRead always returns 0.

## Not checked

- Four places are marked `guess:`, in main (main.c), save_configurations (memcard.c), sample_editor_loop (sampedit.c) and viBufGetTs (vibuf.c).
- `match -l` lists 696 notes on structure in 189 functions: the recorded lines suggest another form of the source there. 616 of them are about braces, such as `else { if` for `else if`, or an early `return`. The bytes don't decide between
  the forms.
- Nothing was run. What the program does on screen comes from reading the code.
- The disc's files weren't looked at: neither the texts behind the numbers of Translate() nor whether the movies and pictures named here are on it.
- The prototypes in `library.h` were written from knowledge of the libraries. A match confirms the number of parameters and their kind, not more.
- The functions that match with the full version's source untouched were not all read again for this program. Their descriptions come from there.
