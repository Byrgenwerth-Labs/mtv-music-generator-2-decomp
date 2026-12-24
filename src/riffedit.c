// riffedit.c -- The riff editor: the piano roll, the instrument list beside it,
// the note clipboard, undo records and leaving it.

#include "common.h"

INSTRUMENT *over_inst = NULL;
INSTRUMENT *curr_inst = NULL;
INSTRUMENT *pre_selection_inst = NULL;
int over_inst_header = 0;
int over_inst_palette = 0;
int last_note_nr = 0;
int last_sample_offset = 0;
float sininst = 0.0f;
int stop_preview = 0;
int preview_end = -1;
int stop_when_off = 0;
int track_last = 0;
int MAX_KEYS_ON_SCREEN = 0;
int RIFF_LENGTH = 0;
char enter_sample_name = 0;
char enter_riff_name = 0;
char note_pasting = 0;
char note_selecting = 0;
BAR_MARKERS bars[] = {
    { 140 },
    { 148 },
    { 149 },
    { 150 },
    { 151 },
    { 152 },
    { 153 },
    { 154 },
    { 155 },
    { 141 },
    { 142 },
    { 143 },
    { 144 },
    { 145 },
    { 146 },
    { 147 }
};
KEYS keys[] = {
    { 114, 0 },
    { 115, 0 },
    { 116, 7 },
    { 117, 7 },
    { 118, 0 }
};
KEY_DEFS key_defs[] = {
    { "C" },
    { "C#" },
    { "D" },
    { "D#" },
    { "E" },
    { "F" },
    { "F#" },
    { "G" },
    { "G#" },
    { "A" },
    { "A#" },
    { "B" },
    { "C" },
    { "C#" },
    { "D" },
    { "D#" },
    { "E" },
    { "F" },
    { "F#" },
    { "G" },
    { "G#" },
    { "A" },
    { "A#" },
    { "B" },
    { "C" },
    { "C#" },
    { "D" },
    { "D#" },
    { "E" },
    { "F" },
    { "F#" },
    { "G" },
    { "G#" },
    { "A" },
    { "A#" },
    { "B" },
    { "C" },
    { "C#" },
    { "D" },
    { "D#" },
    { "E" },
    { "F" },
    { "F#" },
    { "G" },
    { "G#" },
    { "A" },
    { "A#" },
    { "B" },
    { "C" },
    { "C#" },
    { "D" },
    { "D#" },
    { "E" },
    { "F" },
    { "F#" },
    { "G" },
    { "G#" },
    { "A" },
    { "A#" },
    { "B" },
    { "C" },
    { "C#" },
    { "D" },
    { "D#" },
    { "E" },
    { "F" },
    { "F#" },
    { "G" },
    { "G#" },
    { "A" },
    { "A#" },
    { "B" },
    { "C" },
    { "C#" },
    { "D" },
    { "D#" },
    { "E" },
    { "F" },
    { "F#" },
    { "G" },
    { "G#" },
    { "A" },
    { "A#" },
    { "B" }
};
int new_riff_instance = 1;
MULTI_NOTE *multi_note = NULL;
char real_time_rec_mode = 0;
int real_time_rec_start = -10;
int real_time_rec_end = -10;
char recording = 0;
SS_RIFF_EDIT RiffEdit;
MENU *riffmenu;
int key;
int track;
int the_type;
int selectx0;
int selecty0;
int selectx1;
int selecty1;
RIFF_EDIT *riff_edit;
SAMPLE_PAL sample_palette;
INSTRUMENT instrument[100];
NOTES *over_note;
int over_note_start;
int over_note_key;
short multi_note_count;
short multi_note_orig_key;
short multi_note_orig_note;
short multi_note_end_key;
short multi_note_end_note;
int riff_edit_top;
int MAX_ON_SCREEN;
char edit_riff_name[50];
RIFF **dead_riff[1000];
int dead_riff_count;
INSTRUMENT *disp_inst[100];
int k0;
int k1;
int n0;
int n1;
int remove_riffs_flag;
int instalpha;
int numsamp;
int remove_riff_from_ee;
int area_t;
int area_b;
int area_l;
int area_r;
int palette_scroll_y;
int oct_scroll_x;
int note_start;
int note_key;
int max_length;
RIFF *edit_riff;
int edit_riff_nr;

/*
================
cut_selection

Does nothing. Its address names a cut in the undo history.
================
*/
void cut_selection(void)
{
}

/*
================
paste_selection

Does nothing. Its address names the paste of the copied notes in the undo history.
================
*/
void paste_selection(void)
{
}

/*
================
FreeMultiNote

Drops the copied notes. With update_curr_inst set, the instrument chosen before the copy is chosen again.
================
*/
void FreeMultiNote(int update_curr_inst)
{
    int i;

    if (multi_note) {
        for (i = 0; i < multi_note_count; i++) {
            SS_unuse_note(multi_note[i].note.note_nr);
        }
        free(multi_note);
        multi_note = NULL;
    }
    multi_note_count = 0;
    last_note_nr = 0;

    if (update_curr_inst && pre_selection_inst) {
        curr_inst = pre_selection_inst;
    }
    pre_selection_inst = NULL;
}

/*
================
get_sample_info

Returns the file path of an instrument's sample.
================
*/
char *get_sample_info(int sample_nr)
{
    return instrument[sample_nr].fullpath;
}

/*
================
delete_note_selection_from_diamond

Deletes every note in the selected rectangle as one undo step. cut says whether it is recorded as a cut.
================
*/
void delete_note_selection_from_diamond(char cut)
{
    int k0;
    int k1;
    int n0;
    int n1;
    int note;
    int i = 0;

    k0 = selectx0;
    k1 = selectx1;
    if (selectx0 > selectx1) {
        k0 = selectx1;
        k1 = selectx0;
    }
    n0 = selecty0;
    n1 = selecty1;
    if (selecty0 > selecty1) {
        n0 = selecty1;
        n1 = selecty0;
    }

    for (key = k0; key <= k1; key++) {
        for (note = n0; note <= n1; note++) {
            if (riff_edit->keys[key].notes[note].ON == 1) {
                // the first note opens an undo step, the others are added to it
                if (i == 0) {
                    if (cut) {
                        create_riff_hist(cut_selection, key, note, riff_edit->keys[key].notes[note].length,
                                riff_edit->keys[key].notes[note].instrument->inst_nr,
                                riff_edit->keys[key].notes[note].instrument, riff_edit->keys[key].notes[note].note_nr);
                    } else {
                        create_riff_hist(delete_note_selection_from_diamond, key, note,
                                riff_edit->keys[key].notes[note].length,
                                riff_edit->keys[key].notes[note].instrument->inst_nr,
                                riff_edit->keys[key].notes[note].instrument, riff_edit->keys[key].notes[note].note_nr);
                    }
                } else {
                    create_riff_hist_bd(delete_note, key, note, riff_edit->keys[key].notes[note].length,
                            riff_edit->keys[key].notes[note].instrument->inst_nr,
                            riff_edit->keys[key].notes[note].instrument, riff_edit->keys[key].notes[note].note_nr);
                }

                i++;
                delete_note(note, 0);
            }
        }
    }
}

/*
================
diamond_count_note_selection

Returns the number of notes that start in the selected rectangle. It leaves the rectangle's sorted corners
in k0, n0, k1 and n1.
================
*/
int diamond_count_note_selection(void)
{
    int howmany;
    int note;

    k0 = selectx0;
    k1 = selectx1;
    if (selectx0 > selectx1) {
        k0 = selectx1;
        k1 = selectx0;
    }
    n0 = selecty0;
    n1 = selecty1;
    if (selecty0 > selecty1) {
        n0 = selecty1;
        n1 = selecty0;
    }

    howmany = 0;
    for (key = k0; key <= k1; key++) {
        for (note = n0; note <= n1; note++) {
            if (riff_edit->keys[key].notes[note].ON == 1) {
                howmany++;
            }
        }
    }
    return howmany;
}

/*
================
copy_note_selection_from_diamond

Copies the notes of the selected rectangle, with their places relative to its corner.
================
*/
void copy_note_selection_from_diamond(void)
{
    int note;
    int howmany;

    if (multi_note) {
        FreeMultiNote(1);
    }

    pre_selection_inst = curr_inst;

    howmany = diamond_count_note_selection();

    multi_note = memalign(64, howmany * sizeof(MULTI_NOTE));
    if (!multi_note) {
        return;
    }

    multi_note_orig_key = k0;
    multi_note_orig_note = n0;
    multi_note_end_key = k1;
    multi_note_end_note = n1;
    multi_note_count = 0;
    for (key = k0; key <= k1; key++) {
        for (note = n0; note <= n1; note++) {
            if (riff_edit->keys[key].notes[note].ON == 1) {
                multi_note[multi_note_count].xoffset = key - k0;
                multi_note[multi_note_count].yoffset = note - n0;
                memcpy(&multi_note[multi_note_count].note, &riff_edit->keys[key].notes[note],
                        sizeof(multi_note[multi_note_count].note));
                multi_note[multi_note_count].orig_note = &riff_edit->keys[key].notes[note];
                multi_note[multi_note_count].orig_note_start = note;

                SS_use_note(multi_note[multi_note_count].note.note_nr);

                multi_note_count++;
            }
        }
    }
}

INSTRUMENT *delete_inst = NULL;

/*
================
delete_sample

Deletes the instrument delete_inst and all its notes, once the player has confirmed it.
================
*/
void delete_sample(void)
{
    int notes_left;

    clear_undo_buffers(1, 1);

    notes_left = 0;
    for (key = 0; key < 73; key++) {
        for (track = 0; track < controler_conf.time_signature * 4 * RIFF_LENGTH; track++) {
            if (riff_edit->keys[key].notes[track].ON == 1 && riff_edit->keys[key].notes[track].instrument->inst_nr
                    == delete_inst->inst_nr) {
                delete_note(track, 0);
            } else if (riff_edit->keys[key].notes[track].ON == 1) {
                notes_left++;
            }
        }
    }
    SS_delete_sample(delete_inst->inst_nr);

    delete_inst->inst_nr = -1;
    if (curr_inst == delete_inst) {
        curr_inst = NULL;
    }
    delete_inst = NULL;

    remove_riffs_flag = 1;

    if (notes_left == 0) {
        edit_riff = NULL;
        remove_riff_from_ee = 1;
    }
}

/*
================
delete_note_from_diamond

Over an instrument of the list, asks whether to delete it. Over the grid, deletes the note under the pointer.
================
*/
void delete_note_from_diamond(void)
{
    int i;

    if (over_inst) {
        delete_inst = over_inst;
        show_message(Translate(216), 1, 1, -1, -1, NULL, delete_sample);
        return;
    } else {
        if (key < 0 || key >= 73) {
            return;
        }
        if (track < 0 || controler_conf.time_signature * 4 * RIFF_LENGTH <= track) {
            return;
        }
        for (i = track; i >= 0; i--) {
            if (riff_edit->keys[key].notes[i].ON == 1 && riff_edit->keys[key].notes[i].length + i > track) {
                delete_note(i, 1);
                break;
            }
        }
    }
}

/*
================
copy_note_from_diamond

Takes the instrument and the settings of the note under the pointer for the next notes.
================
*/
void copy_note_from_diamond(void)
{
    int i;

    if (key < 0 || key >= 73) {
        return;
    }
    if (track < 0 || controler_conf.time_signature * 4 * RIFF_LENGTH <= track) {
        return;
    }

    for (i = track; i >= 0; i--) {
        if (riff_edit->keys[key].notes[i].ON == 1 && riff_edit->keys[key].notes[i].length + i > track) {
            curr_inst = riff_edit->keys[key].notes[i].instrument;

            printf("setting default note \n");
            SS_set_default_note(riff_edit->keys[key].notes[i].note_nr);
            printf("done setting default note \n");
            break;
        }
    }
}

/*
================
Draw_instrument_palette

Draws the instrument list, notes which part of it the pointer is over and chooses an instrument on a click.
================
*/
void Draw_instrument_palette(void)
{
    int x;
    int y;

    SetScissor(sample_palette.x, sample_palette.y, sample_palette.x + sample_palette.w,
            sample_palette.y + sample_palette.h);

    if (run_diamond == 0 && popup_mode == -1) {
        over_inst = NULL;
        over_inst_header = 0;
        over_inst_palette = 0;
        if (riffmenu) {
            over_inst_header = riffmenu->cell->x <= pointer.posx
                    && riffmenu->cell->x + riffmenu->cell->w >= pointer.posx && riffmenu->cell->y <= pointer.posy
                    && riffmenu->cell->y + riffmenu->cell->h >= pointer.posy;

            over_inst_palette = sample_palette.x - 5 <= pointer.posx
                    && sample_palette.x + sample_palette.w >= pointer.posx && sample_palette.y <= pointer.posy
                    && sample_palette.y + sample_palette.h >= pointer.posy;
        }
    }

    for (y = sample_palette.y + palette_scroll_y, x = 1; x < 100; x++, y += sample_palette.section_height) {
        if (!disp_inst[x]) {
            continue;
        }

        TexturedSpritePacket(FontTex, sample_palette.x << 4, y << 4, vitems[2].w << 4, vitems[2].h << 4,
                disp_inst[x]->r, disp_inst[x]->g, disp_inst[x]->b, vitems[2].x << 4, vitems[2].y << 4,
                (vitems[2].x + vitems[2].w) << 4, (vitems[2].y + vitems[2].h) << 4, 100);

        if (disp_inst[x] == curr_inst) {
            RectPacketShaded(sample_palette.x << 4, y << 4, (sample_palette.x + sample_palette.w) << 4,
                    (y + sample_palette.section_height) << 4, 101, 0, 0, 0, 0, 0, 0, instalpha, instalpha);
        }

        if (y < sample_palette.y) {
            continue;
        }

        if (y < pointer.posy && y + 11 > pointer.posy && TRACK_LEFT < pointer.posx
                && TRACK_LEFT + vitems[2].w > pointer.posx && run_diamond == 0 && popup_mode == -1
                && message.message_up == 0) {
            over_inst = disp_inst[x];

            if (paddata.ONJOYRb) {
                curr_inst = over_inst;
            }

            sprintf(the_hint[0], "%s @ %dKHz", over_inst, over_inst->sample_rate);
        }
    }

    if (!over_inst && stop_preview) {
        SS_stop_preview_sample();
        stop_preview = 0;
    }
}

/*
================
paste_note

Sets the note being drawn: it starts at note_key, note_start and reaches to the pointer's track.
================
*/
void paste_note(void)
{
    if (note_key < 0 || note_key >= 73) {
        return;
    }
    if (note_start < 0 || controler_conf.time_signature * 4 * RIFF_LENGTH < note_start) {
        return;
    }
    if (track < 0 || controler_conf.time_signature * 4 * RIFF_LENGTH < track) {
        return;
    }
    riff_edit->keys[note_key].notes[note_start].ON = 1;
    riff_edit->keys[note_key].notes[note_start].instrument = curr_inst;
    riff_edit->keys[note_key].notes[note_start].length = track - note_start + 1;
    if (riff_edit->keys[note_key].notes[note_start].length <= 0) {
        riff_edit->keys[note_key].notes[note_start].length = 1;
    }
    if (riff_edit->keys[note_key].notes[note_start].length > max_length) {
        riff_edit->keys[note_key].notes[note_start].length = max_length;
    }
}

/*
================
delete_note

Removes the note that starts at this track of the current key, with an undo record if create_hist is set.
================
*/
void delete_note(int note, char create_hist)
{
    if (create_hist) {
        create_riff_hist(delete_note, key, note, riff_edit->keys[key].notes[note].length,
                riff_edit->keys[key].notes[note].instrument->inst_nr, riff_edit->keys[key].notes[note].instrument,
                riff_edit->keys[key].notes[note].note_nr);
    }

    riff_edit->keys[key].notes[note].ON = 0;
    riff_edit->keys[key].notes[note].length = 0;
    SS_remove_note_from_riff(key, note, (int) &RiffEdit);
}

/*
================
scroll_up

Scrolls up the instrument list if the pointer is over it, otherwise the grid.
================
*/
void scroll_up(int speed)
{
    int trackspeed;
    int pixelspeed;

    if (playing) {
        return;
    }
    speed &= ~1;

    if (note_pasting == 1) {
        speed /= 2;
    }

    if (TRACK_LEFT - 5 < pointer.posx && TRACK_LEFT + 22 > pointer.posx) {
        pixelspeed = (speed >> 4) % bpm_track->section_height;

        palette_scroll_y += pixelspeed;

        if (palette_scroll_y > 0) {
            palette_scroll_y = 0;
        }

        return;
    }

    trackspeed = (speed >> 4) / riff_edit->section_height;
    pixelspeed = (speed >> 4) % riff_edit->section_height;
    if (riff_edit->top_key > 0) {
        riff_edit->scroll_y += pixelspeed;
        riff_edit->top_key -= trackspeed;
        riff_edit->top_key -= riff_edit->scroll_y / riff_edit->section_height;
        riff_edit->scroll_y %= riff_edit->section_height;

        if (riff_edit->top_key <= 0) {
            riff_edit->top_key = 0;
            riff_edit->scroll_y = 0;
        }
    }
}

/*
================
scroll_down

Scrolls down the instrument list if the pointer is over it, otherwise the grid.
================
*/
void scroll_down(int speed)
{
    int trackspeed;
    int pixelspeed;

    if (playing) {
        return;
    }

    speed &= ~1;
    if (note_pasting == 1) {
        speed /= 2;
    }

    if (TRACK_LEFT - 5 < pointer.posx && TRACK_LEFT + 22 > pointer.posx) {
        pixelspeed = (speed >> 4) % 12;
        palette_scroll_y -= pixelspeed;

        if (palette_scroll_y > 0) {
            palette_scroll_y = 0;
        }
        if (-((numsamp - 1) * 12) > palette_scroll_y) {
            palette_scroll_y = -((numsamp - 1) * 12);
        }
        return;
    }

    trackspeed = (speed >> 4) / riff_edit->section_height;
    pixelspeed = (speed >> 4) % riff_edit->section_height;

    if (riff_edit->top_key + MAX_ON_SCREEN - 1 < controler_conf.time_signature * 4 * RIFF_LENGTH) {
        riff_edit->scroll_y -= pixelspeed;
        riff_edit->top_key += trackspeed;
        riff_edit->top_key -= riff_edit->scroll_y / riff_edit->section_height;
        riff_edit->scroll_y %= riff_edit->section_height;

        if (riff_edit->top_key + MAX_ON_SCREEN - 1 >= controler_conf.time_signature * 4 * RIFF_LENGTH) {
            riff_edit->top_key = controler_conf.time_signature * 4 * RIFF_LENGTH - MAX_ON_SCREEN + 1;
            riff_edit->scroll_y = 0;
        }
    }
}

/*
================
scroll_left

Scrolls the keys towards the low end.
================
*/
void scroll_left(int speed)
{
    if (TRACK_LEFT - 5 < pointer.posx && TRACK_LEFT + 22 > pointer.posx) {
        return;
    }

    if (riff_edit->scroll_x < 0) {
        riff_edit->scroll_x += speed >> 4;

        if (riff_edit->scroll_x % riff_edit->section_width == 0) {
            riff_edit->left_key = abs(riff_edit->scroll_x / riff_edit->section_width);
        }
    }

    if (riff_edit->scroll_x > 0) {
        riff_edit->scroll_x = 0;

        riff_edit->left_key = 0;
    }
}

/*
================
scroll_right

Scrolls the keys towards the high end.
================
*/
void scroll_right(int speed)
{
    if (TRACK_LEFT - 5 < pointer.posx && TRACK_LEFT + 22 > pointer.posx) {
        return;
    }

    if (riff_edit->scroll_x > -(riff_edit->section_width * 73) + MAX_KEYS_ON_SCREEN * riff_edit->section_width) {
        riff_edit->scroll_x -= speed >> 4;

        if (riff_edit->scroll_x % riff_edit->section_width == 0) {
            riff_edit->left_key = abs(riff_edit->scroll_x / riff_edit->section_width);
        }
    }

    if (riff_edit->scroll_x < -(riff_edit->section_width * 73) + MAX_KEYS_ON_SCREEN * riff_edit->section_width) {
        riff_edit->scroll_x = -(riff_edit->section_width * 73) + MAX_KEYS_ON_SCREEN * riff_edit->section_width;
        riff_edit->left_key = abs(riff_edit->scroll_x / riff_edit->section_width);
    }
}

/*
================
check_gravity

Offers the pointer the places it snaps to: the instruments, the keys or the grid cells near it.
================
*/
void check_gravity(void)
{
    int y;
    int x;
    int i;

    if (TRACK_LEFT > pointer.posx) {
        return;
    }
    if (pointer.posx > TRACK_LEFT + TRACK_WIDTH) {
        return;
    }
    if (pointer.posy < TRACK_TOP + vitems[94].h) {
        return;
    }
    if (pointer.posy > TRACK_TOP + TRACK_HEIGHT) {
        return;
    }

    if (sample_palette.x - 5 < pointer.posx && sample_palette.x + sample_palette.w > pointer.posx
            && real_time_rec_mode == 0) {
        for (y = sample_palette.y, i = 0; i < sample_palette.max_on_screen; i++, y += sample_palette.section_height) {
            check_gravity_against_pointer(sample_palette.x, y, sample_palette.w, sample_palette.section_height);
        }
        return;
    }

    if (riff_edit_top - vitems[115].h <= pointer.posy && riff_edit_top > pointer.posy
            && sample_palette.x + sample_palette.w + vitems[139].w < pointer.posx && real_time_rec_mode == 0) {
        y = riff_edit_top - vitems[115].h;
        for (x = sample_palette.x + sample_palette.w + vitems[139].w; x < TRACK_LEFT + TRACK_WIDTH;
                x += riff_edit->section_width) {
            check_gravity_against_pointer(x, y, riff_edit->section_width, vitems[115].h);
        }
        return;
    }

    if (sample_palette.x + sample_palette.w + vitems[139].w < pointer.posx && riff_edit_top <= pointer.posy) {
        for (x = sample_palette.x + sample_palette.w + vitems[139].w; x < TRACK_LEFT + TRACK_WIDTH;
                x += riff_edit->section_width) {
            if (pointer.posx < x - riff_edit->section_width * 3) {
                continue;
            }
            if (pointer.posx > x + riff_edit->section_width * 3) {
                continue;
            }
            for (y = riff_edit_top, i = 0; i < MAX_ON_SCREEN; i++, y += riff_edit->section_height) {
                if (pointer.posy < y - riff_edit->section_height * 3) {
                    continue;
                }
                if (pointer.posy > y + riff_edit->section_height * 3) {
                    continue;
                }
                check_gravity_against_pointer(x, y, riff_edit->section_width, riff_edit->section_height);
            }
        }
    }
}

/*
================
process_pad

The pad in the editor: deleting, drawing a note, pasting the copied notes, playing a key and scrolling.
================
*/
void process_pad(void)
{
    static int last_pad_UD = 0;
    static int last_pad_LR = 0;
    int startkey;
    int starttrack;
    int i;
    int j;
    int ok;
    int new_note_nr;
    int t;
    static char replacing = 0;   // the note being drawn takes the place of one under the pointer
    UNDO_RIFF_HIST *hist;
    int num_pasted;

    if (enter_riff_name == 1) {
        return;
    }
    if (enter_sample_name == 1) {
        return;
    }
    if (run_diamond == 1) {
        return;
    }

    if (paddata.OFFPADRleft && note_pasting == 0 && note_selecting == 0 && playing == 0 && recording == 0
            && !multi_note) {
        delete_note_from_diamond();
    } else {
        if (paddata.ONJOYRb && note_selecting == 0 && note_pasting == 0 && !multi_note
                && TRACK_LEFT + sample_palette.w + vitems[139].w < pointer.posx
                && TRACK_LEFT + TRACK_WIDTH > pointer.posx && riff_edit_top < pointer.posy
                && TRACK_TOP + TRACK_HEIGHT > pointer.posy && ((real_time_rec_mode == 0 && playing == 0)
                || (real_time_rec_mode && recording))
                && (key >= 0 && key < 73 && track >= 0 && controler_conf.time_signature * 4 * RIFF_LENGTH > track)) {
            if (!curr_inst) {
                show_message(Translate(213), 1, 0, 320 - messpop.origw / 2, 128 - messpop.origh / 2, NULL, NULL);
            } else {
                note_key = key;
                note_start = track;
                replacing = 0;
                note_pasting = 1;

                for (i = track; i >= 0; i--) {
                    if (riff_edit->keys[key].notes[i].ON == 1) {
                        if (riff_edit->keys[key].notes[i].length + i > track) {
                            note_start = i;
                            replacing = 1;
                            create_riff_hist(replace_note, key, note_start,
                                    riff_edit->keys[key].notes[note_start].length, curr_inst->inst_nr, curr_inst,
                                    riff_edit->keys[key].notes[note_start].note_nr);
                        }

                        break;
                    }
                }

                max_length = 1;
                for (i = note_start + 1; i < controler_conf.time_signature * 4 * RIFF_LENGTH; i++) {
                    if (riff_edit->keys[key].notes[i].ON == 1) {
                        break;
                    }
                    max_length++;
                }
            }
        } else if (note_pasting) {
            paste_note();

            t = TRACK_TOP + vitems[82].h + vitems[130].h + vitems[115].h;
            if (pointer.posy <= t) {
                paddata.PADLup = 100;
            }
            if (pointer.posy >= TRACK_TOP + TRACK_HEIGHT - 5) {
                paddata.PADLdown = 100;
            }

            if (paddata.OFFJOYRb) {
                if (real_time_rec_mode == 0) {
                    SS_stop_preview_sample();
                    SS_stop_song();
                }
                riff_edit->keys[note_key].notes[note_start].note_nr = SS_create_and_paste_note(note_key, note_start,
                        curr_inst->inst_nr, riff_edit->keys[note_key].notes[note_start].length, (int) &RiffEdit,
                        the_position - 1);

                if (replacing) {
                    create_riff_hist_bd(replace_note, note_key, note_start,
                            riff_edit->keys[note_key].notes[note_start].length, curr_inst->inst_nr, curr_inst,
                            riff_edit->keys[note_key].notes[note_start].note_nr);
                } else {
                    create_riff_hist(paste_note, note_key, note_start,
                            riff_edit->keys[note_key].notes[note_start].length, curr_inst->inst_nr, curr_inst,
                            riff_edit->keys[note_key].notes[note_start].note_nr);
                }

                note_pasting = 0;
                last_note_nr = 0;
            }
        } else if (paddata.OFFJOYRb && !curr_inst && multi_note_count > 0 && note_selecting == 0 && note_pasting == 0
                && TRACK_LEFT + sample_palette.w + vitems[139].w < pointer.posx
                && TRACK_LEFT + TRACK_WIDTH > pointer.posx && riff_edit_top < pointer.posy
                && TRACK_TOP + TRACK_HEIGHT > pointer.posy && real_time_rec_mode == 0 && recording == 0 && playing == 0
                && key >= 0 && key < 73 && track >= 0 && controler_conf.time_signature * 4 * RIFF_LENGTH > track) {
            hist = NULL;
            startkey = key;
            starttrack = track;
            num_pasted = 0;

            for (i = 0; i < multi_note_count; i++) {
                key = startkey + multi_note[i].xoffset;
                note_start = starttrack + multi_note[i].yoffset;
                if (key < 0 || key >= 73) {
                    continue;
                }
                if (note_start < 0 || controler_conf.time_signature * 4 * RIFF_LENGTH < note_start) {
                    continue;
                }
                if (multi_note[i].note.length + note_start > controler_conf.time_signature * 4 * RIFF_LENGTH) {
                    continue;
                }

                ok = 1;
                for (j = note_start; j < multi_note[i].note.length + note_start; j++) {
                    if (riff_edit->keys[key].notes[j].ON == 1) {
                        ok = 0;
                    }
                }
                if (ok == 0) {
                    continue;
                }

                ok = 1;
                for (j = note_start; j >= 0; j--) {
                    if (riff_edit->keys[key].notes[j].ON == 1) {
                        if (riff_edit->keys[key].notes[j].length + j > note_start) {
                            ok = 0;
                        }
                        break;
                    }
                }
                if (ok == 0) {
                    continue;
                }

                memcpy(&riff_edit->keys[key].notes[note_start], &multi_note[i].note,
                        sizeof(riff_edit->keys[key].notes[note_start]));
                new_note_nr = SS_reinstate_note(riff_edit->keys[key].notes[note_start].note_nr, note_start, key);

                SS_unuse_note(multi_note[i].note.note_nr);
                riff_edit->keys[key].notes[note_start].note_nr = new_note_nr;
                multi_note[i].note.note_nr = new_note_nr;
                SS_use_note(multi_note[i].note.note_nr);

                if (num_pasted == 0) {
                    create_riff_hist(paste_selection, key, note_start, riff_edit->keys[key].notes[note_start].length,
                            riff_edit->keys[key].notes[note_start].instrument->inst_nr,
                            riff_edit->keys[key].notes[note_start].instrument,
                            riff_edit->keys[key].notes[note_start].note_nr);
                } else {
                    create_riff_hist_bd(paste_note, key, note_start, riff_edit->keys[key].notes[note_start].length,
                            riff_edit->keys[key].notes[note_start].instrument->inst_nr,
                            riff_edit->keys[key].notes[note_start].instrument,
                            riff_edit->keys[key].notes[note_start].note_nr);
                }

                num_pasted++;
            }

            last_note_nr = 0;
            key = startkey;
        } else if (TRACK_LEFT + sample_palette.w + vitems[139].w < pointer.posx
                && TRACK_LEFT + TRACK_WIDTH > pointer.posx && riff_edit_top - vitems[115].h < pointer.posy
                && riff_edit_top > pointer.posy && key != -1 && note_selecting == 0 && note_pasting == 0
                && playing == 0) {
            if (!curr_inst) {
                sprintf(the_hint[0], "%s%d", key_defs[key].keydef, key / 12 + 1);
            } else {
                sprintf(the_hint[0], "%s%d %s", key_defs[key].keydef, key / 12 + 1, Translate(157));
            }
            if (paddata.ONJOYRb && curr_inst) {
                SS_stop_preview_sample();
                SS_play_preview_sample(curr_inst->inst_nr, key);
                stop_when_off = 1;
            }
        }
    }

    if (paddata.PADLup && recording == 0) {
        scroll_up(paddata.PADLup);
        last_pad_UD = 1;
    } else if (paddata.PADLdown && recording == 0) {
        scroll_down(paddata.PADLdown);
        last_pad_UD = 2;
    }
    if (paddata.PADLleft && note_pasting == 0) {
        scroll_left(paddata.PADLleft);
        last_pad_LR = 3;
    } else if (paddata.PADLright && note_pasting == 0) {
        scroll_right(paddata.PADLright);
        last_pad_LR = 4;
    }
    // after the stick is let go, scroll on until a whole row is reached
    // last_pad_UD: 1 up, 2 down; last_pad_LR: 3 left, 4 right
    switch (last_pad_UD) {
    case 1:
        if (TRACK_LEFT - 5 < pointer.posx && TRACK_LEFT + 22 > pointer.posx) {
            if (palette_scroll_y % bpm_track->section_height != 0) {
                scroll_up(16);
            }
        }

        if (riff_edit->scroll_y && recording == 0) {
            scroll_up(16);
        }
        break;
    case 2:
        if (TRACK_LEFT - 5 < pointer.posx && TRACK_LEFT + 22 > pointer.posx) {
            if (palette_scroll_y % bpm_track->section_height != 0) {
                scroll_down(16);
            }
        }

        if (riff_edit->scroll_y && recording == 0) {
            scroll_down(16);
        }
        break;
    }

    switch (last_pad_LR) {
    case 3:
        if (riff_edit->scroll_x % riff_edit->section_width != 0) {
            scroll_left(16);
        }
        break;
    case 4:
        if (riff_edit->scroll_x % riff_edit->section_width != 0) {
            scroll_right(16);
        }
        break;
    }
}

/*
================
Draw_keys

Draws the keyboard, the notes, the line under the pointer and the selection, and sets key and track
from the pointer.
================
*/
void Draw_keys(void)
{
    int i;
    int x;
    int y;
    int u;
    int count;
    int r = 128;
    int g = 128;
    int b = 128;
    int w;
    int idx;
    int x0;
    int y0;
    int x1;
    int y1;
    int t;
    int nte;
    int nte_y;
    int scan_to;
    INSTRUMENT inst;
    static float sinx;
    char a;
    int max_keys_on_screen;
    int starty;
    int from_key;
    int to_key;

    scan_to = 0;

    max_keys_on_screen = 0;

    if (run_diamond == 0) {
        key = -1;
        track = -1;
    }

    area_t = TRACK_TOP + vitems[82].h + vitems[130].h + vitems[115].h;
    area_b = TRACK_TOP + TRACK_HEIGHT;
    area_l = sample_palette.x + sample_palette.w + vitems[139].w;
    area_r = TRACK_LEFT + TRACK_WIDTH;

    SetScissor(area_l - 1, TRACK_TOP + vitems[82].h, area_r, area_b);

    max_keys_on_screen = (area_r - area_l) / riff_edit->section_width + 12;

    for (x = (riff_edit->left_key - 14) * riff_edit->section_width, i = riff_edit->left_key - 14;
            i < riff_edit->left_key + max_keys_on_screen + 14; i++, x += riff_edit->section_width) {
        if (i >= 73) {
            break;
        }
        if (i < 0) {
            continue;
        }
        if (i % 12 == 0) {
            idx = 130;
            w = vitems[idx].w;
            TexturedSpritePacket(FontTex,
                    (TRACK_LEFT + 36 + x + riff_edit->scroll_x - keys[riff_edit->keys[i].key].space) << 4,
                    (TRACK_TOP + vitems[82].h) << 4, w << 4, vitems[idx].h << 4, 128, 128, 128, vitems[idx].x << 4,
                    vitems[idx].y << 4, (vitems[idx].x + w) << 4, (vitems[idx].y + vitems[idx].h) << 4, 35);
        }

        if (run_diamond == 0 && message.message_up == 0 && popup_mode == -1
                && TRACK_TOP + vitems[82].h + vitems[130].h <= pointer.posy && area_b >= pointer.posy
                && area_l + riff_edit->scroll_x + i * 14 <= pointer.posx && area_l + riff_edit->scroll_x + i * 14
                + 14 > pointer.posx) {
            r = 30;
            g = 128;
            b = 30;
            if (run_diamond == 0) {
                key = i;
            }
        } else if (riff_edit->keys[i].key == 0) {
            r = g = b = 64;
        } else {
            r = g = b = 128;
        }
        TexturedSpritePacket(FontTex,
                (TRACK_LEFT + 36 + x + riff_edit->scroll_x - keys[riff_edit->keys[i].key].space) << 4,
                (TRACK_TOP + vitems[82].h + vitems[130].h) << 4, vitems[keys[riff_edit->keys[i].key].key].w << 4,
                vitems[keys[riff_edit->keys[i].key].key].h << 4, r, g,
                b, vitems[keys[riff_edit->keys[i].key].key].x << 4,
                vitems[keys[riff_edit->keys[i].key].key].y << 4,
                (vitems[keys[riff_edit->keys[i].key].key].x + vitems[keys[riff_edit->keys[i].key].key].w) << 4,
                (vitems[keys[riff_edit->keys[i].key].key].y + vitems[keys[riff_edit->keys[i].key].key].h) << 4, 30);

        if (riff_edit->top_key + MAX_ON_SCREEN > controler_conf.time_signature * 4 * RIFF_LENGTH) {
            scan_to = RIFF_LENGTH * (controler_conf.time_signature * 4);
        } else {
            scan_to = riff_edit->top_key + MAX_ON_SCREEN;
        }
        if (i < riff_edit->left_key - 5) {
            // nothing under this test in the release
        } else if (i > riff_edit->left_key + max_keys_on_screen + 5) {
            // nothing under this test in the release
        } else {
            for (y = -riff_edit->top_key, u = 0; u < scan_to; u++, y++) {
                if (riff_edit->keys[i].notes[u].ON == 1) {
                    inst = *riff_edit->keys[i].notes[u].instrument;

                    nte_y = area_t + y * riff_edit->section_height;
                    if (nte_y > TRACK_TOP + TRACK_HEIGHT) {
                        continue;
                    }
                    if (riff_edit->keys[i].notes[u].length + u < riff_edit->top_key) {
                        continue;
                    }

                    if (riff_edit->keys[i].notes[u].length == 1) {
                        TexturedSpritePacket(FontTex, (TRACK_LEFT + 37 + i * riff_edit->section_width
                                + riff_edit->scroll_x) << 4,
                                (y * riff_edit->section_height + area_t + riff_edit->scroll_y) << 4,
                                vitems[128].w << 4, vitems[128].h << 4, inst.r, inst.g,
                                inst.b, vitems[128].x << 4, vitems[128].y << 4,
                                (vitems[128].x + vitems[128].w) << 4, (vitems[128].y + vitems[128].h) << 4, 20);
                        if (riff_edit->keys[i].notes[u].instrument == curr_inst) {
                            RectPacketShaded((TRACK_LEFT + 37 + i * riff_edit->section_width
                                    + riff_edit->scroll_x) << 4,
                                    (y * riff_edit->section_height + area_t + riff_edit->scroll_y) << 4,
                                    (TRACK_LEFT + 36 + vitems[128].w + i * riff_edit->section_width
                                    + riff_edit->scroll_x) << 4,
                                    (area_t + vitems[128].h + y * riff_edit->section_height
                                    + riff_edit->scroll_y) << 4, 21, 0, 0, 0, 0, 0, 0, instalpha, instalpha);
                        }
                        continue;
                    }

                    TexturedSpritePacket(FontTex, (TRACK_LEFT + 37 + i * riff_edit->section_width
                            + riff_edit->scroll_x) << 4, (nte_y + riff_edit->scroll_y) << 4, vitems[129].w << 4,
                            vitems[129].h << 4, inst.r, inst.g, inst.b,
                            vitems[129].x << 4, vitems[129].y << 4, (vitems[129].x + vitems[129].w) << 4,
                            (vitems[129].y + vitems[129].h) << 4, 20);
                    if (riff_edit->keys[i].notes[u].instrument == curr_inst) {
                        RectPacketShaded((TRACK_LEFT + 37 + i * riff_edit->section_width + riff_edit->scroll_x) << 4,
                                (nte_y + riff_edit->scroll_y) << 4,
                                (TRACK_LEFT + 36 + vitems[128].w + i * riff_edit->section_width
                                + riff_edit->scroll_x) << 4, (nte_y + vitems[128].h + riff_edit->scroll_y) << 4, 21, 0,
                                0, 0, 0, 0, 0, instalpha, instalpha);
                    }
                    nte_y += vitems[129].h;

                    if (riff_edit->keys[i].notes[u].length >= 3) {
                        for (nte = 2; riff_edit->keys[i].notes[u].length > nte; nte++) {
                            if (u + nte >= riff_edit->top_key) {
                                TexturedSpritePacket(FontTex, (TRACK_LEFT + 37 + i * riff_edit->section_width
                                        + riff_edit->scroll_x) << 4, (nte_y + riff_edit->scroll_y) << 4,
                                        vitems[127].w << 4, vitems[127].h << 4, inst.r,
                                        inst.g, inst.b, vitems[127].x << 4,
                                        vitems[127].y << 4, (vitems[127].x + vitems[127].w) << 4,
                                        (vitems[127].y + vitems[127].h) << 4, 20);
                                if (riff_edit->keys[i].notes[u].instrument == curr_inst) {
                                    RectPacketShaded((TRACK_LEFT + 37 + i * riff_edit->section_width
                                            + riff_edit->scroll_x) << 4, (nte_y + riff_edit->scroll_y) << 4,
                                            (TRACK_LEFT + 36 + vitems[128].w + i * riff_edit->section_width
                                            + riff_edit->scroll_x) << 4,
                                            (nte_y + vitems[128].h + riff_edit->scroll_y) << 4, 21, 0, 0, 0, 0, 0, 0,
                                            instalpha, instalpha);
                                }
                            }
                            nte_y += vitems[127].h;
                            if (nte_y > TRACK_TOP + TRACK_HEIGHT) {
                                break;
                            }
                        }
                    }

                    TexturedSpritePacket(FontTex, (TRACK_LEFT + 37 + i * riff_edit->section_width
                            + riff_edit->scroll_x) << 4, (nte_y + riff_edit->scroll_y) << 4, vitems[126].w << 4,
                            vitems[126].h << 4, inst.r, inst.g, inst.b,
                            vitems[126].x << 4, vitems[126].y << 4, (vitems[126].x + vitems[126].w) << 4,
                            (vitems[126].y + vitems[126].h) << 4, 20);
                    if (riff_edit->keys[i].notes[u].instrument == curr_inst) {
                        RectPacketShaded((TRACK_LEFT + 37 + i * riff_edit->section_width + riff_edit->scroll_x) << 4,
                                (nte_y + riff_edit->scroll_y) << 4,
                                (TRACK_LEFT + 36 + vitems[128].w + i * riff_edit->section_width
                                + riff_edit->scroll_x) << 4, (nte_y + vitems[128].h + riff_edit->scroll_y) << 4, 21, 0,
                                0, 0, 0, 0, 0, instalpha, instalpha);
                    }
                }
            }
        }
    }

    x = TRACK_LEFT + sample_palette.w + vitems[139].w;
    for (count = 0, y = area_t; y < TRACK_TOP + TRACK_HEIGHT; y += riff_edit->section_height, count++) {
        if (riff_edit->top_key + count >= controler_conf.time_signature * 4 * RIFF_LENGTH) {
            break;
        }

        if (y <= pointer.posy && y + riff_edit->section_height > pointer.posy && area_l <= pointer.posx
                && area_r >= pointer.posx && message.message_up == 0) {
            if (run_diamond == 0) {
                track = riff_edit->top_key + count;
            }
            a = (int) (sin(sinx) * 32.0 + 96.0);
            if (note_selecting == 0 && run_diamond == 0 && enter_riff_name == 0 && enter_sample_name == 0) {
                RectPacketShaded(area_l << 4, y << 4, area_r << 4, (y + riff_edit->section_height) << 4, 10, 64, 255,
                        64, 64, 255, 64, a, a);
            }
        }

        if (!((riff_edit->top_key + count) & 3)) {
            RectPacketShaded(area_l << 4, (y + riff_edit->scroll_y) << 4, area_r << 4,
                    (y + riff_edit->section_height + riff_edit->scroll_y) << 4, 10, 255, 255, 255, 255, 255, 255, 20,
                    20);
        }

        if (real_time_rec_mode && (riff_edit->top_key + count == real_time_rec_start
                || riff_edit->top_key + count == real_time_rec_end)) {
            RectPacketShaded(area_l << 4, (y + riff_edit->scroll_y) << 4, area_r << 4,
                    (y + riff_edit->section_height + riff_edit->scroll_y) << 4, 10, 128, 32, 32, 128, 32, 32, 32, 32);
        }
    }

    sinx += 0.2;

    SetScissor(area_l, area_t, area_r, area_b);
    if (note_selecting) {
        if (run_diamond == 0) {
            selectx1 = (int) ((abs(riff_edit->scroll_x) + (pointer.posx - (TRACK_LEFT + 36)))
                    / riff_edit->section_width);
            selecty1 = (int) (riff_edit->top_key + (abs(riff_edit->scroll_y)
                    + (pointer.posy - (TRACK_TOP + vitems[82].h + vitems[130].h + vitems[115].h)))
                    / riff_edit->section_height);
            if (selectx1 < 0) {
                selectx1 = 0;
            }
            if (selectx1 >= 73) {
                selectx1 = 72;
            }
            if (selecty1 < 0) {
                selecty1 = 0;
            }
            if (controler_conf.time_signature * 4 * RIFF_LENGTH <= selecty1) {
                selecty1 = controler_conf.time_signature * 4 * RIFF_LENGTH - 1;
            }
        }

        x0 = TRACK_LEFT + 36 + riff_edit->scroll_x + selectx0 * riff_edit->section_width;
        y0 = TRACK_TOP + vitems[82].h + vitems[130].h + vitems[115].h
                + (selecty0 - riff_edit->top_key) * riff_edit->section_height;
        x1 = TRACK_LEFT + 36 + riff_edit->scroll_x + selectx1 * riff_edit->section_width;
        y1 = TRACK_TOP + vitems[82].h + vitems[130].h + vitems[115].h
                + (selecty1 - riff_edit->top_key) * riff_edit->section_height;
        if (x0 > x1) {
            t = x0;
            x0 = x1;
            x1 = t;
        }
        if (y0 > y1) {
            t = y0;
            y0 = y1;
            y1 = t;
        }
        x1 += riff_edit->section_width;
        y1 += riff_edit->section_height;

        if (y0 < -100) {
            y0 = -100;
        }
        if (y1 < -100) {
            y1 = -100;
        }
        if (y0 > 1000) {
            y0 = 1000;
        }
        if (y1 > 1000) {
            y1 = 1000;
        }
        RectPacketShaded(x0 << 4, y0 << 4, x1 << 4, y1 << 4, 50, 0, 64, 0, 0, 64, 0, 30, 30);
        Draw_Line_Box(x0, y0, x1, y1, 50, 63, 255, 32, 128);

        if (paddata.OFFPADstart) {
            starty = selecty0;
            preview_end = selecty1;
            if (selecty1 < starty) {
                starty = selecty1;
                preview_end = selecty0;
            }
            from_key = selectx0;
            to_key = selectx1;
            if (selectx1 < selectx0) {
                from_key = selectx1;
                to_key = selectx0;
            }
            ss_vb_update.riff_position = -1;
            SS_play_riff_edit(starty, the_position, 0, preview_end, from_key, to_key);
        }
    }

    for (y = area_t - 1; y < TRACK_TOP + TRACK_HEIGHT; y += riff_edit->section_height) {
        LinePacketShaded(area_l, y << 4, (TRACK_LEFT + TRACK_WIDTH) << 4, y << 4, 10, 0, 0, 0, 0, 0, 0, 10, 10);
    }
    for (x = area_l - 1; x < TRACK_LEFT + TRACK_WIDTH; x += riff_edit->section_width) {
        LinePacketShaded(x << 4, area_t << 4, x << 4, area_b << 4, 10, 0, 0, 0, 0, 0, 0, 10, 10);
    }
}

/*
================
Draw_Bar_Markers

Draws the column beside the grid that numbers the bars and marks the steps.
================
*/
void Draw_Bar_Markers(void)
{
    int i;
    int j;
    int y;
    int barlength;
    int idx;
    int r;
    int g;
    int b;

    SetScissor(TRACK_LEFT, TRACK_TOP + vitems[82].h, TRACK_LEFT + TRACK_WIDTH, TRACK_TOP + TRACK_HEIGHT);

    barlength = controler_conf.time_signature * 4;
    y = TRACK_TOP + vitems[94].h + vitems[130].h + vitems[115].h - riff_edit->section_height * 10 + riff_edit->scroll_y;
    for (i = riff_edit->top_key - 10; i < riff_edit->top_key + MAX_ON_SCREEN + 10; i++) {
        if (i >= RIFF_LENGTH * controler_conf.time_signature * 4) {
            continue;
        }

        r = g = b = 128;
        if (i >= controler_conf.time_signature * 4 * RIFF_LENGTH || i < 0) {
            r = g = b = 80;
        }

        j = i;
        if (j < 0) {
            j += controler_conf.time_signature * 4;
        }
        if (j % (controler_conf.time_signature * 4) == 0) {
            idx = bars[j / (controler_conf.time_signature * 4)].bar;
        } else if (j % (controler_conf.time_signature * 4) == controler_conf.time_signature * 4 - 1) {
            idx = 138;
        } else {
            idx = 139;
        }

        if (y + vitems[idx].h > TRACK_TOP + TRACK_HEIGHT + 20) {
            break;
        }

        TexturedSpritePacket(FontTex, (TRACK_LEFT + sample_palette.w) << 4, y << 4, vitems[idx].w << 4,
                vitems[idx].h << 4, r, g, b, vitems[idx].x << 4, vitems[idx].y << 4,
                (vitems[idx].x + vitems[idx].w) << 4, (vitems[idx].y + vitems[idx].h) << 4, 50);

        y += vitems[idx].h;
    }
}

/*
================
check_inst_is_on_screen

Scrolls the instrument list, a little at a time, until the chosen instrument is fully shown.
================
*/
void check_inst_is_on_screen(void)
{
    int y;
    int x;

    if (!curr_inst) {
        return;
    }
    if (TRACK_LEFT + TRACK_WIDTH > pointer.posx && TRACK_LEFT + 22 < pointer.posx) {
        for (y = sample_palette.y + palette_scroll_y, x = 1; x < 99; x++, y += sample_palette.section_height) {
            if (disp_inst[x] == curr_inst) {
                if (y < TRACK_TOP + vitems[94].h) {
                    palette_scroll_y += 2;
                } else if (y + sample_palette.section_height > TRACK_TOP + TRACK_HEIGHT) {
                    palette_scroll_y -= 2;
                } else if (palette_scroll_y % sample_palette.section_height != 0) {
                    palette_scroll_y--;
                }
                if (palette_scroll_y > 0) {
                    palette_scroll_y = 0;
                }
            }
        }
    }
}

/*
================
check_for_note_name

Fills the hint lines for the note under the pointer: pitch, instrument, volume, offset and retrigger.
================
*/
void check_for_note_name(void)
{
    static SS_NOTE alinote;
    int i;
    int j;
    int vol;
    char mute[16];
    char pitch[16];
    char back[16];
    char repeat[64];

    if (playing) {
        return;
    }
    if (recording) {
        return;
    }
    if (run_diamond == 1) {
        return;
    }
    if (enter_riff_name) {
        return;
    }
    if (enter_sample_name) {
        return;
    }
    if (multi_note) {
        return;
    }
    if (note_selecting) {
        return;
    }
    if (note_pasting) {
        return;
    }
    // BUG: the upper limit is tested on note_key, not on key
    if (key < 0 || note_key >= 73) {
        return;
    }
    if (track < 0 || controler_conf.time_signature * 4 * RIFF_LENGTH < track) {
        return;
    }

    over_note = NULL;

    for (i = track; i >= 0; i--) {
        if (riff_edit->keys[key].notes[i].ON == 1) {
            if (track < riff_edit->keys[key].notes[i].length + i) {
                over_note = &riff_edit->keys[key].notes[i];
                over_note_start = i;
                over_note_key = key;

                if (over_note->note_nr != last_note_nr && over_note->note_nr > 0) {
                    SS_get_note_structure(riff_edit->keys[key].notes[i].note_nr, (int) &alinote);
                    last_sample_offset = CalcPCMSize(alinote.sample_offset) / 2;
                }
                last_note_nr = over_note->note_nr;

                sprintf(pitch, "%s%d", key_defs[key].keydef, key / 12 + 1);
                sprintf(the_hint[0], "%s %s @ %dKHz (%d)", pitch, riff_edit->keys[key].notes[i].instrument,
                        riff_edit->keys[key].notes[i].instrument->sample_rate, alinote.length);

                if (alinote.volume == 0x1000) {
                    vol = 100;
                } else if (alinote.volume == 0) {
                    vol = 0;
                } else {
                    vol = (u_short) (alinote.volume / 40);
                }
                mute[0] = '\0';
                if (alinote.mute) {
                    sprintf(mute, " (%s)", Translate(21));
                }
                back[0] = '\0';
                if (alinote.front_or_back) {
                    sprintf(back, " (%s)", Translate(387));
                }
                sprintf(the_hint[1], "%s : %d%%%s%s", Translate(6), vol, mute, back);

                sprintf(the_hint[2], "%s : %d", Translate(190), last_sample_offset);

                memset(repeat, 0, sizeof(repeat));
                for (j = 0; j < 16; j++) {
                    repeat[j] = 'o';
                    if ((alinote.retrigger >> (31 - j * 2)) & 1) {
                        repeat[j] = 'T';
                    }
                    if ((alinote.retrigger >> (30 - j * 2)) & 1) {
                        repeat[j] = 'R';
                    }
                }
                sprintf(the_hint[3], "%s : %s", Translate(361), repeat);
            }
            break;
        }
    }
}

/*
================
draw_riff_name

Draws the bar with the riff's type and name. A click on it starts editing the name.
================
*/
void draw_riff_name(void)
{
    char s[255];
    char t[255];

    RectPacketShaded(TRACK_LEFT << 4, (TRACK_TOP - 12) << 4, (TRACK_LEFT + TRACK_WIDTH) << 4, TRACK_TOP << 4, 20, 0, 0,
            0, 0, 0, 0, 127, 127);
    Draw_Play_Bars(20);

    if (!strcmp(edit_riff_name, "")) {
        sprintf(edit_riff_name, "%s", Translate(204));
    }
    switch (the_type) {
    case 0:
        strcpy(t, Translate(12));
        break;
    case 1:
        strcpy(t, Translate(11));
        break;
    case 2:
        strcpy(t, Translate(13));
        break;
    case 3:
        strcpy(t, Translate(14));
        break;
    default:
        return;
    }
    sprintf(s, "%s: %s", t, edit_riff_name);
    FontColour(&mainfont, 128, 128, 128);
    FontCentre(&mainfont, s, TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH, TRACK_TOP - 14, 250, 1.0f, 0);

    if (TRACK_LEFT < pointer.posx && TRACK_LEFT + TRACK_WIDTH > pointer.posx && TRACK_TOP - 12 < pointer.posy
            && TRACK_TOP > pointer.posy && popup_mode == -1 && run_diamond == 0 && note_pasting == 0
            && note_selecting == 0 && message.message_up == 0) {
        Draw_Line_Box(TRACK_LEFT, TRACK_TOP - 12, TRACK_LEFT + TRACK_WIDTH, TRACK_TOP - 1, 250, 32, 164, 32, 128);

        check_gravity_against_pointer(pointer.posx, TRACK_TOP - 12, 0, 12);

        sprintf(the_hint[0], Translate(26));

        if (paddata.OFFJOYRb) {
            enter_riff_name = 1;
            popup_mode = 9;
            init_label_entry_size(16);
            BtnMenu->focus = 0;
            riffmenu->focus = 0;
        }
    }
}

/*
================
Draw_Paste_Outline

Draws a box where each copied note would go if pasted at the pointer.
================
*/
void Draw_Paste_Outline(void)
{
    int i;
    int x;
    int y;
    int r;
    int g;
    int b;

    r = g = b = 128;
    if (currSkin == 0) {
        r = g = b = 0;
    }
    if (currSkin == 1) {
        r = g = b = 0;
    }
    if (currSkin == 5) {
        r = g = b = 0;
    }
    if (currSkin == 9) {
        r = g = b = 0;
    }
    SetScissor(0, 0, 639, 199);

    // BUG: the upper limit is tested on note_key, not on key
    if (key < 0 || note_key >= 73) {
        return;
    }
    if (track < 0 || controler_conf.time_signature * 4 * RIFF_LENGTH < track) {
        return;
    }
    if (note_selecting) {
        return;
    }
    if (run_diamond == 1) {
        return;
    }
    for (i = 0; i < multi_note_count; i++) {
        if (multi_note[i].xoffset + key < 0) {
            continue;
        }
        if (multi_note[i].xoffset + key >= 73) {
            continue;
        }
        if (multi_note[i].yoffset + track < 0) {
            continue;
        }
        if (multi_note[i].yoffset + track >= controler_conf.time_signature * 4 * RIFF_LENGTH) {
            continue;
        }
        x = TRACK_LEFT + 36 + key * riff_edit->section_width + riff_edit->scroll_x + multi_note[i].xoffset * 14;
        y = (track - riff_edit->top_key) * riff_edit->section_height + area_t + riff_edit->scroll_y
                + multi_note[i].yoffset * 7;

        if (x > TRACK_LEFT + TRACK_WIDTH) {
            continue;
        }
        if (y > TRACK_TOP + TRACK_HEIGHT) {
            continue;
        }
        Draw_Line_Box(x, y, x + 14, multi_note[i].note.length * 7 + y, 100, r, g, b, 127);
    }
}

/*
================
riff_loop

One frame of the riff editor.
================
*/
void riff_loop(void)
{
    int count;
    int i;
    int curr_valid;
    int fixedy;

    if (paddata.OFFJOYRb && stop_when_off) {
        SS_stop_preview_sample();
        stop_when_off = 0;
    }

    if (note_selecting) {
        if (ss_vb_update.riff_position >= preview_end && preview_end >= 0) {
            SS_stop_preview_riff();
            preview_end = -1;
        }
    }

    instalpha = sin(sininst) * 16.0 + 16.0;
    sininst += 0.1;

    for (i = 0; i < 100; i++) {
        disp_inst[i] = NULL;
    }
    curr_valid = 0;
    for (count = 1, i = 0; i < 100; i++) {
        if (instrument[i].inst_nr != -1 && instrument[i].type == the_type) {
            disp_inst[count] = &instrument[i];
            if (curr_inst == disp_inst[count]) {
                curr_valid = 1;
            }
            count++;
        }
    }
    numsamp = count - 1;
    if (curr_valid == 0 && multi_note_count == 0) {
        curr_inst = disp_inst[1];
    }

    Draw_Screen();
    pad_icons(TRACK_LEFT, TRACK_TOP, TRACK_WIDTH);
    draw_riff_name();
    Draw_keys();
    Draw_Bar_Markers();
    Draw_instrument_palette();
    Draw_Track_Border();
    update_pointer();

    if (track >= 0 && key >= 0 && key < 73 && popup_mode == -1) {
        int xnote;
        int kdy;
        char s[80];

        kdy = TRACK_TOP - 12;
        if (currSkin == 3) {
            kdy = TRACK_TOP;
        }
        if (currSkin == 9) {
            kdy = TRACK_TOP;
        }
        if (currSkin == 1) {
            kdy = TRACK_TOP;
        }
        xnote = TRACK_LEFT + TRACK_WIDTH - 50;
        if (currSkin == 0) {
            xnote -= 8;
        }
        if (currSkin == 1) {
            xnote -= 8;
        }
        if (currSkin == 3) {
            xnote -= 8;
        }
        sprintf(s, "%s%d", key_defs[key].keydef, key / 12 + 1);
        FontCentre(&mainfont, s, xnote, xnote + 30, kdy - 2, 400, 1.0f, 0);

        xnote = TRACK_LEFT + TRACK_WIDTH - 20;
        if (currSkin == 0) {
            xnote -= 8;
        }
        if (currSkin == 1) {
            xnote -= 8;
        }
        if (currSkin == 3) {
            xnote -= 8;
        }
        sprintf(s, "%d", track % (controler_conf.time_signature * 4) + 1);
        FontCentre(&mainfont, s, xnote, xnote + 20, kdy - 2, 400, 1.0f, 0);
    }

    if (curr_inst && multi_note) {
        FreeMultiNote(0);
    }

    if ((paddata.OFFPADRup || paddata.OFFPADselect) && multi_note) {
        FreeMultiNote(1);
        if (paddata.OFFPADRup) {
            paddata.OFFPADRup = 0;
        }
        if (paddata.OFFPADselect) {
            paddata.OFFPADselect = 0;
        }
    }

    if (real_time_rec_mode == 0) {
        process_menu(BtnMenu, 1, &paddata);
        process_menu(riffmenu, 1, &paddata);
    } else {
        fixedy = riff_edit_top + riff_edit->section_height / 2;

        if (pointer.posx > TRACK_LEFT + TRACK_WIDTH) {
            update_pointer_pos(TRACK_LEFT + TRACK_WIDTH, fixedy);
        } else if (pointer.posx < sample_palette.x + sample_palette.w + vitems[139].w) {
            update_pointer_pos(sample_palette.x + sample_palette.w + vitems[139].w, fixedy);
        } else {
            update_pointer_pos(pointer.posx, fixedy);
        }
        if (paddata.OFFPADstart || paddata.OFFPADRup) {
            init_play_song(BtnMenu);
        }
    }
    if (popup_mode == 9) {
        enter_label();
    } else if (run_diamond == 0 && message.message_up == 0) {
        BtnMenu->focus = 1;
        riffmenu->focus = 1;

        check_for_note_name();
        process_pad();
        check_gravity();
        check_inst_is_on_screen();

        if (!curr_inst && multi_note_count > 0) {
            Draw_Paste_Outline();
        }

        if (paddata.ONPADL1) {
            play_shortcut(0);
        } else if (paddata.ONPADL2) {
            play_shortcut(1);
        } else if (paddata.ONPADR1) {
            play_shortcut(2);
        } else if (paddata.ONPADR2) {
            play_shortcut(3);
        }

        if (paddata.OFFPADRdown && note_selecting == 0) {
            run_diamond = 1;
            BtnMenu->focus = 0;
            riffmenu->focus = 0;
            SS_stop_preview_sample();
            init_diamond(0);
        }

        if (fadeval > 0) {
            fadeval -= 12;
            if (fadeval < 0) {
                fadeval = 0;
            }
            RectPacketShaded(0, 0, 640 << 4, 256 << 4, 599, 0, 0, 0, 0, 0, 0, fadeval, fadeval);
        }
    }

    if (run_diamond == 0 && popup_mode == -1) {
        if (paddata.OFFPADselect && note_selecting == 0 && note_pasting == 0 && playing == 0 && recording == 0
                && key != -1 && track != -1) {
            selectx0 = (abs(riff_edit->scroll_x) + (pointer.posx - (TRACK_LEFT + 36))) / riff_edit->section_width;
            selecty0 = riff_edit->top_key + (abs(riff_edit->scroll_y)
                    + (pointer.posy - (TRACK_TOP + vitems[82].h + vitems[130].h + vitems[115].h)))
                    / riff_edit->section_height;
            selectx1 = selectx0;
            selecty1 = selecty0;
            note_selecting = 1;
        } else if (paddata.OFFPADRleft && note_selecting) {
            run_diamond = 1;
            BtnMenu->focus = 0;
            riffmenu->focus = 0;
            SS_stop_preview_sample();
            init_diamond(0);
            diamond_delete_note_selection();
        } else if (paddata.OFFPADRdown && note_selecting) {
            run_diamond = 1;
            BtnMenu->focus = 0;
            riffmenu->focus = 0;
            SS_stop_preview_sample();
            init_diamond(0);
        } else if ((paddata.OFFPADRup || paddata.OFFPADselect) && note_selecting) {
            paddata.OFFPADRup = 0;
            note_selecting = 0;
            SS_stop_preview_riff();
        }
    }
    if (run_diamond == 1) {
        process_diamond();
    }
}

/*
================
init_sample_library

Menu button: goes to the sample library.
================
*/
void init_sample_library(void)
{
    if (run_diamond == 1) {
        return;
    }
    if (note_selecting) {
        return;
    }
    if (note_pasting) {
        return;
    }
    if (recording) {
        return;
    }
    if (playing) {
        return;
    }
    the_library = 999;
    replace_position = -1;
    riff_library();
}

/*
================
remove_obsolete_riffs

If an instrument was deleted, removes the riffs from the palette that are gone from the sound processor.
================
*/
void remove_obsolete_riffs(void)
{
    int i;

    if (!remove_riffs_flag) {
        return;
    }

    for (i = 0; i < 1000; i++) {
        if (riff_palette->track_column->riff[i]) {
            if (SS_get_riff_instance(riff_palette->track_column->riff[i]->riff_nr) == -1) {
                delete_riff(riff_palette, riff_palette->track_column, i, 0, 1);
            }
        }
    }
    remove_gaps_from_column(riff_palette->track_column);
}

/*
================
remove_dead_riff

Takes the edited riff off all the tracks and the palette, and remembers the places it had on the tracks.
================
*/
void remove_dead_riff(void)
{
    TRACK_HEADER *dead_th;
    TRACK_COLUMN *dead_tc;
    int i;

    dead_riff_count = 0;

    dead_th = rhythm_track;
    while (dead_th != wave_track) {
        dead_tc = dead_th->track_column;
        while (dead_tc) {
            for (i = 0; i < 1000; i++) {
                if (!dead_tc->riff[i]) {
                    continue;
                }
                if (dead_tc->riff[i]->riff_nr == edit_riff_nr) {
                    dead_riff[dead_riff_count] = &dead_tc->riff[i];
                    dead_tc->riff[i] = NULL;
                    dead_riff_count++;
                }
            }
            dead_tc = dead_tc->next_column;
        }
        dead_th = dead_th->next_th;
    }

    for (i = 0; i < 1000; i++) {
        if (!riff_palette->track_column->riff[i]) {
            continue;
        }
        if (riff_palette->track_column->riff[i]->riff_nr == edit_riff_nr) {
            riff_palette->track_column->riff[i] = NULL;
            break;
        }
    }
}

/*
================
resurrect_dead_riff

Puts the new riff into the places remove_dead_riff emptied.
================
*/
void resurrect_dead_riff(RIFF *resurrect_riff)
{
    TRACK_HEADER *dead_th;
    TRACK_COLUMN *dead_tc;
    int i;
    int j;

    j = 0;
    dead_th = rhythm_track;
    while (dead_th != wave_track) {
        dead_tc = dead_th->track_column;
        while (dead_tc) {
            for (i = 0; i < 1000; i++) {
                // the caller has already pasted the riff here
                // BUG: if this place is dead_riff[j], j stays and no later place is filled again
                if (dead_tc == the_tc && i == the_position) {
                    continue;
                }
                if (dead_riff[j] == &dead_tc->riff[i]) {
                    paste_riff(dead_th, dead_tc, 0, i, resurrect_riff, 1, 0);
                    j++;
                }
            }
            dead_tc = dead_tc->next_column;
        }
        dead_th = dead_th->next_th;
    }
}

/*
================
exit_riff_edit_ok

Menu button: keeps the riff and returns to the song. An empty riff that existed before is removed.
================
*/
void exit_riff_edit_ok(void)
{
    TRACK_HEADER *fixth;
    TRACK_COLUMN *fixtc;
    int k;
    int o;
    int lastnote;
    int length;
    int riff_nr;
    int i;
    RIFF *new_riff;

    if (run_diamond == 1) {
        return;
    }
    if (note_selecting) {
        return;
    }
    if (note_pasting) {
        return;
    }
    if (recording) {
        return;
    }
    if (playing) {
        return;
    }

    SS_stop_preview_sample();
    SoundFXPlay(16);

    FreeMultiNote(1);
    clear_undo_buffers(1, 1);

    lastnote = -1;
    for (o = controler_conf.time_signature * 4 * RIFF_LENGTH - 1; o >= 0; o--) {
        for (k = 0; k < 73; k++) {
            if (riff_edit->keys[k].notes[o].ON == 1) {
                if (lastnote < riff_edit->keys[k].notes[o].length + o) {
                    lastnote = riff_edit->keys[k].notes[o].length + o - 1;
                }
            }
        }
    }

    if (lastnote > -1) {
        length = lastnote / (controler_conf.time_signature * 4) + 1;

        if (the_th == riff_palette) {
            riff_nr = SS_put_riff_buffer_in_track(the_tc->column_index, the_position - 1, 1);
        } else if (!edit_riff) {
            riff_nr = SS_put_riff_buffer_in_track(the_tc->column_index, the_position - 1, 2);
        } else {
            riff_nr = SS_put_riff_buffer_in_track(the_tc->column_index, the_position - 1, 1);
        }

        if (riff_nr <= 0) {
            gamemode = menu_loop;
            free(riff_edit);
            show_message(Translate(236), 1, 0, -1, -1, NULL, NULL);
            return;
        }

        if (!edit_riff) {
            if (remove_riff_from_ee) {
                remove_dead_riff();
            }

            new_riff = add_to_riff_palette(riff_nr, length, edit_riff_name, the_th->type);
            strncpy(new_riff->name, edit_riff_name, strlen(edit_riff_name));

            if (the_th != riff_palette) {
                paste_riff(the_th, the_tc, 1, the_position, new_riff, 1, 0);
            }
            if (remove_riff_from_ee) {
                resurrect_dead_riff(new_riff);
            }
            pointer.data_store = new_riff;
        } else {
            free(edit_riff->name);
            edit_riff->name = memalign(64, strlen(edit_riff_name) + 1);
            memset(edit_riff->name, 0, strlen(edit_riff_name) + 1);
            strncpy(edit_riff->name, edit_riff_name, strlen(edit_riff_name));

            edit_riff->length = length;
            edit_riff->riff_nr = riff_nr;
            if (length < 2) {
                edit_riff->graphic1 = (void *) 2;
            } else {
                edit_riff->graphic1 = (void *) 3;
            }
            edit_riff->graphic2 = (void *) 1;
            edit_riff->graphic3 = NULL;

            remove_gaps_from_column(riff_palette->track_column);
            pointer.data_store = edit_riff;
        }
    } else if (lastnote == -1 && edit_riff) {
        riff_nr = SS_put_riff_buffer_in_track(the_tc->column_index, the_position - 1, 0);

        fixth = riff_palette;
        while (fixth) {
            fixtc = fixth->track_column;
            while (fixtc) {
                for (i = 0; i < 1000; i++) {
                    if (fixtc->riff[i] == edit_riff) {
                        fixtc->riff[i] = NULL;
                    }
                }
                fixtc = fixtc->next_column;
            }
            fixth = fixth->next_th;
        }
        remove_gaps_from_column(riff_palette->track_column);
        if (pointer.data_store == edit_riff) {
            pointer.data_store = NULL;
        }
    }
    update_pointer_pos(track_edit_orig_posx, track_edit_orig_posy);

    gamemode = menu_loop;
    free(riff_edit);

    remove_obsolete_riffs();
}

/*
================
exit_riff_edit_confirmed

Throws the changes away and returns to the song.
================
*/
void exit_riff_edit_confirmed(void)
{
    FreeMultiNote(1);
    clear_undo_buffers(1, 1);
    SS_trash_riff_edit(the_tc->column_index, the_position - 1);

    update_pointer_pos(track_edit_orig_posx, track_edit_orig_posy);

    BtnMenu->focus = 1;
    gamemode = menu_loop;
    free(riff_edit);

    remove_obsolete_riffs();
}

/*
================
exit_riff_edit_abandoned

The player chose not to leave: gives the menu its focus back.
================
*/
void exit_riff_edit_abandoned(void)
{
    BtnMenu->focus = 1;
}

/*
================
exit_riff_edit_canc

Menu button: leaves without keeping, after asking if the riff was changed.
================
*/
void exit_riff_edit_canc(void)
{
    if (run_diamond == 1) {
        return;
    }
    if (note_selecting) {
        return;
    }
    if (note_pasting) {
        return;
    }
    if (recording) {
        return;
    }
    if (playing) {
        return;
    }
    SS_stop_preview_sample();
    SoundFXPlay(17);

    if (riff_edit_changed) {
        show_message(Translate(218), 1, 1, -1, -1, exit_riff_edit_abandoned, exit_riff_edit_confirmed);
    } else {
        exit_riff_edit_confirmed();
    }
}

/*
================
init_sample_editor

Menu button: goes to the sample editor, if the USB device it needs is there.
================
*/
void init_sample_editor(void)
{
    int usb_ok;
    int px;
    int py;

    if (run_diamond == 1) {
        return;
    }
    if (note_selecting) {
        return;
    }
    if (note_pasting) {
        return;
    }
    if (recording) {
        return;
    }
    if (playing) {
        return;
    }

    if (COVERMOUNT_DEMO) {
        show_message(Translate(390), 1, 0, 0, 0, NULL, NULL);
        return;
    }
    px = pointer.posx;
    py = pointer.posy;

    sample_editor();
    if (gamemode != sample_editor_loop) {
        return;
    }
    usb_ok = Do_USB_Function(1);
    if (usb_ok == 0) {
        Sample_Editor_Cancel_Confirmed();
        update_pointer_pos(px, py);
        gamemode = riff_loop;

        show_message(Translate(277), 1, 0, 0, 0, NULL, NULL);
        return;
    }
    update_pointer_pos(usb_button->x + (usb_button->w / 2), usb_button->y + (usb_button->h / 2));
}

/*
================
Draw_riff_Btns

Draws one of the editor's buttons and, under the pointer, sets its hint.
================
*/
void Draw_riff_Btns(MENU *menu, CELL *cell)
{
    int i;

    i = (int) cell->dataptr1;
    TexturedSpritePacket(FontTex, cell->x << 4, cell->y << 4, vitems[i].w << 4, vitems[i].h << 4, 128, 128, 128,
            vitems[i].x << 4, vitems[i].y << 4, (vitems[i].x + vitems[i].w) << 4, (vitems[i].y + vitems[i].h) << 4,
            250);

    if (menu->focus == 0) {
        return;
    }

    if (cell->x > pointer.posx) {
        return;
    }
    if (pointer.posx > cell->x + cell->w) {
        return;
    }
    if (cell->y > pointer.posy) {
        return;
    }
    if (pointer.posy > cell->y + cell->h) {
        return;
    }
    if (note_selecting) {
        return;
    }

    if (cell->action == init_sample_library) {
        strcpy(the_hint[0], Translate(69));
    }
    if (cell->action == init_sample_editor) {
        strcpy(the_hint[0], Translate(363));
    }
    if (cell->action == exit_riff_edit_ok) {
        strcpy(the_hint[0], Translate(40));
    }
    if (cell->action == exit_riff_edit_canc) {
        strcpy(the_hint[0], Translate(41));
    }
}

/*
================
init_Riff_Editor

Opens the editor on a riff, or on a new one if riff is NULL: the grid, the menu, the notes and the view.
================
*/
void init_Riff_Editor(RIFF *riff, int riff_nr, int riff_length, int type)
{
    int i;
    int y;
    int topnote_key;
    int topnote_track;
    int topnote_found;
    CELL *jumpto;

    current_video_track = -1;

    recording = 0;
    real_time_rec_mode = 0;
    real_time_rec_start = -10;
    real_time_rec_end = -10;

    remove_riff_from_ee = 0;
    remove_riffs_flag = 0;
    multi_note_count = 0;
    riff_edit_changed = 0;
    note_selecting = 0;
    note_pasting = 0;
    over_inst = NULL;
    over_note = NULL;

    the_type = type;
    RIFF_LENGTH = riff_length;
    edit_riff = riff;
    edit_riff_nr = riff_nr;

    riff_edit = memalign(64, sizeof(RIFF_EDIT));
    if (!riff_edit) {
        return;
    }
    palette_scroll_y = 0;
    riff_edit->left_key = 0;
    riff_edit->top_key = 0;
    riff_edit->scroll_x = 0;
    riff_edit->scroll_y = 0;
    riff_edit->section_width = 14;
    riff_edit->section_height = 7;

    // key: which of the key pictures in keys[] to draw, 0 for a black key; six octaves and one more C
    for (i = 0; i < 6; i++) {
        riff_edit->keys[i * 12].key = 1;
        riff_edit->keys[i * 12 + 1].key = 0;
        riff_edit->keys[i * 12 + 2].key = 2;
        riff_edit->keys[i * 12 + 3].key = 0;
        riff_edit->keys[i * 12 + 4].key = 3;
        riff_edit->keys[i * 12 + 5].key = 1;
        riff_edit->keys[i * 12 + 6].key = 0;
        riff_edit->keys[i * 12 + 7].key = 2;
        riff_edit->keys[i * 12 + 8].key = 0;
        riff_edit->keys[i * 12 + 9].key = 2;
        riff_edit->keys[i * 12 + 10].key = 0;
        riff_edit->keys[i * 12 + 11].key = 3;
    }
    riff_edit->keys[72].key = 4;

    if (riffmenu) {
        menu_finish(riffmenu);
    }
    riffmenu = create_menu("Riff Menu", 1, 1, 1, 0, 0, Null_fnc, Null_fnc, exit_riff_edit_canc, exit_riff_edit_ok,
            Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc,
            Null_fnc, Null_fnc, 0, 0, 0, 640, 0, 256, 0, 0, 0);

    if (!riffmenu) {
        return;
    }
    riffmenu->min_mvy = 0;
    riffmenu->max_mvy = 0;
    riffmenu->min_mvx = 0;
    riffmenu->max_mvx = 0;

    addcell(riffmenu, init_sample_library, 0, 24, 12, TRACK_LEFT, TRACK_TOP, (void *) 94, NULL, 4, Draw_riff_Btns,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(riffmenu, init_sample_editor, 0, 24, 12, TRACK_LEFT + 24, TRACK_TOP, (void *) 157, NULL, 4, Draw_riff_Btns,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    jumpto = addcell(riffmenu, exit_riff_edit_canc, 0, 24, 12, TRACK_LEFT + 48, TRACK_TOP, (void *) 46, NULL, 4,
            Draw_riff_Btns, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(riffmenu, exit_riff_edit_ok, 0, 24, 12, TRACK_LEFT + 72, TRACK_TOP, (void *) 82, NULL, 4, Draw_riff_Btns,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);

    SS_get_riff_data(riff_nr, (int) &RiffEdit);
    sceGsSyncV(0);
    FlushCache(0);

    // the earliest note of the riff, for the automatic view below
    topnote_key = 999;
    topnote_track = 999;
    topnote_found = 0;
    for (i = 0; i < 73; i++) {
        for (y = 0; y < 448; y++) {
            riff_edit->keys[i].notes[y].ON = 0;
            riff_edit->keys[i].notes[y].length = 0;
        }
        for (y = 0; y < controler_conf.time_signature * 4 * RIFF_LENGTH; y++) {
            if (RiffEdit.notes[i][y].note_nr) {
                riff_edit->keys[i].notes[y].ON = 1;
                riff_edit->keys[i].notes[y].note_nr = RiffEdit.notes[i][y].note_nr;
                riff_edit->keys[i].notes[y].length = RiffEdit.notes[i][y].length;
                riff_edit->keys[i].notes[y].instrument = &instrument[RiffEdit.notes[i][y].instrument];
                if (y <= topnote_track) {
                    topnote_key = i;
                    topnote_track = y;
                    topnote_found = 1;
                }
            }
        }
    }
    if (topnote_found) {
        printf("### FOUND TOP NOTE AT KEY %d TRACK %d\n", topnote_key, topnote_track);
    }

    sample_palette.x = TRACK_LEFT;
    sample_palette.y = TRACK_TOP + vitems[94].h;
    sample_palette.w = vitems[0].w;
    sample_palette.h = TRACK_TOP + TRACK_HEIGHT - (TRACK_TOP + vitems[94].h);
    sample_palette.section_height = vitems[0].h;
    sample_palette.max_on_screen = sample_palette.h / sample_palette.section_height;

    riff_edit_top = TRACK_TOP + vitems[94].h + vitems[130].h + vitems[115].h;
    MAX_ON_SCREEN = TRACK_TOP + TRACK_HEIGHT - riff_edit_top;
    MAX_ON_SCREEN /= riff_edit->section_height;
    MAX_ON_SCREEN++;
    MAX_KEYS_ON_SCREEN = (TRACK_WIDTH - sample_palette.w - vitems[139].w) / riff_edit->section_width;

    riff_edit->scroll_x = MAX_KEYS_ON_SCREEN * riff_edit->section_width - riff_edit->section_width * 73;
    riff_edit->left_key = abs(riff_edit->scroll_x / riff_edit->section_width);

    if (controler_conf.note_auto_locate) {
        if (topnote_found && topnote_track > MAX_ON_SCREEN) {
            riff_edit->top_key = topnote_track + 2 - MAX_ON_SCREEN;
        }

        if (topnote_found && topnote_key < riff_edit->left_key) {
            riff_edit->scroll_x = -(topnote_key * riff_edit->section_width);
            riff_edit->left_key = topnote_key;
        }
    }

    memset(edit_riff_name, 0, sizeof(edit_riff_name));
    if (edit_riff) {
        strncpy(edit_riff_name, riff->name, strlen(riff->name));
    } else {
        sprintf(edit_riff_name, "%s %03d", Translate(121), new_riff_instance++);
    }
    update_pointer_pos(jumpto->x + (jumpto->w / 2), jumpto->y + (jumpto->h / 2));

    gamemode = riff_loop;
}

/*
================
clear_sample_palette

Empties all instrument slots.
================
*/
void clear_sample_palette(void)
{
    int i;

    for (i = 0; i < 100; i++) {
        memset(instrument[i].name, 0, sizeof(instrument[i].name));
        memset(instrument[i].fullpath, 0, sizeof(instrument[i].fullpath));
        instrument[i].inst_nr = -1;
        instrument[i].sample_rate = 0;
        instrument[i].type = -1;
        instrument[i].r = 0;
        instrument[i].g = 0;
        instrument[i].b = 0;
        instrument[i].changed = 0;
    }
}

/*
================
remove_inst_from_palette

Empties the slot of one instrument.
================
*/
void remove_inst_from_palette(int inst_nr)
{
    int i;

    for (i = 1; i < 100; i++) {
        if (instrument[i].inst_nr == inst_nr) {
            memset(instrument[i].name, 0, sizeof(instrument[i].name));
            memset(instrument[i].fullpath, 0, sizeof(instrument[i].fullpath));
            instrument[i].inst_nr = -1;
            instrument[i].sample_rate = 0;
            instrument[i].type = -1;
            instrument[i].r = 0;
            instrument[i].g = 0;
            instrument[i].b = 0;
            instrument[i].changed = 0;
            break;
        }
    }
}
