// notepara.c -- the editor for the settings of a placed note: mute, back speakers, volume, retriggering on its
// 16 steps, the note it bends to and where in the sample it starts.

#include "common.h"

typedef struct {
    int np_l_edge;                                  // 0x0
    int np_r_edge;                                  // 0x4
} TZOOM;    // 0x8 bytes

MENU *npmenu = NULL;
MENU *rtmenu = NULL;
short *the_np = NULL;
short *np_min_array = NULL;
short *np_max_array = NULL;
void (*npoldmode)() = NULL;
int np_volume_scale = 40;
int pb_scroll_x = 0;
int pb_left_key = 0;
int last_scroll_LR = 0;
int MAX_PB_KEYS_ON_SCREEN = 0;
int barwidth = 2;
CELL *m_cell = NULL;
CELL *b_cell = NULL;
SS_NOTE np_note;
int np_previewed;
int p_accel;
int p_factor;
int np_back_speakers;
int np_note_mute;
int np_note_trigger[16];
int np_note_volume;
long np_sample_offset;
int np_pitch_bend;
int np_l;
int np_r;
int np_t;
int np_b;
int np_x;
int np_y;
int np_midy;
int npscroll_l;
int npscroll_r;
int npscroll_t;
int npscroll_b;
int np_orig_posx;
int np_orig_npscroll_l;
int np_orig_npscroll_r;
int npselection;
int npscroll;
long np_edit_start;
long np_edit_finish;
long the_np_size;
long np_scale;
long np_l_edge;
long np_r_edge;
long np_arraysize;
int npoldfreeze_x;
int np_iconx;
int np_icony;
int update_rt_menu;
int vol_l;
int vol_t;
int vol_h;
int orig_note_mute;
int orig_back_speakers;
int orig_sample_offset;
int orig_pitch_bend;
int orig_note_volume;
int orig_note_trigger[16];
TZOOM np_zstack[20];
int np_zstack_count;

/*
================
set_trigger_reg

Packs the 16 retrigger steps into one value, two bits a step with step 0 in the highest ones.
================
*/
int set_trigger_reg(void)
{
    int i;
    int value;
    int shift;

    value = 0;
    for (i = 0; i < 16; i++) {
        shift = 30 - i * 2;
        if (np_note_trigger[i] == 0) {
            continue;
        }
        if (np_note_trigger[i] == 1) {
            value |= 2 << shift;
        } else if (np_note_trigger[i] == 2) {
            value |= 3 << shift;
        } else {
            // nothing under this test in the release
        }
    }
    return value;
}

/*
================
Free_Note_Param_Graph

Frees the lowest and highest value of each column of the waveform.
================
*/
void Free_Note_Param_Graph(void)
{
    if (np_min_array) {
        free(np_min_array);
        np_min_array = NULL;
    }
    if (np_max_array) {
        free(np_max_array);
        np_max_array = NULL;
    }
}

/*
================
Compute_Note_Param_Graph

Finds the lowest and highest value for each pixel column of the whole sample at the current zoom.
================
*/
void Compute_Note_Param_Graph(void)
{
    long i;
    long from_sample;
    long to_sample;
    long min;
    long max;
    long x;

    np_arraysize = (np_r + 1 - np_l) * the_np_size / (np_r_edge - np_l_edge + 1);

    // BUG: the arrays of the last zoom aren't freed (no Free_Note_Param_Graph), so their memory is lost

    np_min_array = memalign(64, np_arraysize * 2);
    np_max_array = memalign(64, np_arraysize * 2);
    from_sample = 0;
    for (x = 0; x < np_arraysize; x++) {
        to_sample = x * the_np_size / np_arraysize;
        min = 999999;
        max = -999999;
        for (i = from_sample; i <= to_sample; i++) {
            if (the_np[i] > max) {
                max = the_np[i];
            }
            if (the_np[i] < min) {
                min = the_np[i];
            }
        }
        if (from_sample == to_sample) {
            min = 0;
            max = 0;
        }
        np_min_array[x] = min / np_scale;
        np_max_array[x] = max / np_scale;
        from_sample = to_sample;
    }
}

/*
================
update_note_params

Writes the settings of the editor into the note.
================
*/
void update_note_params(NOTES *note_ptr, int note_start)
{
    int new_note_nr;

    SS_get_note_structure(note_ptr->note_nr, (int) &np_note);

    np_note.mute = np_note_mute;
    np_note.front_or_back = np_back_speakers;
    np_note.retrigger = set_trigger_reg();
    if (over_note) {
        np_note.sample_offset = CalcVAGSize(np_sample_offset);
    }
    if (np_pitch_bend == -1) {
        np_note.pitch_bend = -1;
    } else {
        np_note.pitch_bend = np_pitch_bend * 128;
    }
    if (np_note_volume == 0) {
        np_note.volume = 0;
    } else if (np_note_volume == 100) {
        np_note.volume = 0x1000;
    } else {
        np_note.volume = np_note_volume * np_volume_scale;
    }

    new_note_nr = SS_set_note_structure(note_ptr->note_nr, (int) &np_note, note_start);
    note_ptr->note_nr = new_note_nr;
}

/*
================
Note_Param_Ok

Writes the settings into the note, or into every selected note, and leaves the editor.
================
*/
void Note_Param_Ok(void)
{
    int i;

    SS_stop_preview_riff();
    SS_stop_song();

    clear_undo_buffers(1, 1);

    if (!over_note) {
        for (i = 0; i < multi_note_count; i++) {
            update_note_params(multi_note[i].orig_note, multi_note[i].orig_note_start);
        }
    } else {
        update_note_params(over_note, over_note_start);
        SS_set_default_note(over_note->note_nr);
    }

    if (the_np) {
        free(the_np);
        the_np = NULL;
    }
    Free_Note_Param_Graph();
    freeze_x = npoldfreeze_x;
    gamemode = npoldmode;

    SoundFXPlay(16);
    update_pointer_pos(riff_edit_orig_posx, riff_edit_orig_posy);
}

/*
================
Note_Param_Cancel

Leaves the editor, putting the note's old settings back if a preview had changed them.
================
*/
void Note_Param_Cancel(void)
{
    int i;

    SS_stop_preview_riff();
    SS_stop_song();

    if (np_previewed) {
        printf("setting back\n");

        np_note_mute = orig_note_mute;
        np_back_speakers = orig_back_speakers;
        np_sample_offset = orig_sample_offset;
        np_pitch_bend = orig_pitch_bend;
        np_note_volume = orig_note_volume;
        for (i = 0; i < 16; i++) {
            np_note_trigger[i] = orig_note_trigger[i];
        }
        update_note_params(over_note, over_note_start);
    }

    if (the_np) {
        free(the_np);
        the_np = NULL;
    }
    Free_Note_Param_Graph();
    freeze_x = npoldfreeze_x;
    gamemode = npoldmode;

    SoundFXPlay(17);
    update_pointer_pos(riff_edit_orig_posx, riff_edit_orig_posy);
}

/*
================
Note_Param_Zoom_In

Makes the selection fill the view. It has to be at least 1024 samples long. The old view goes on a stack.
================
*/
void Note_Param_Zoom_In(void)
{
    if (!over_note) {
        return;
    }

    if (np_edit_start == np_edit_finish) {
        return;
    }

    if (np_edit_finish + 1 - np_edit_start < 1024) {
        return;
    }

    if (np_edit_start == np_l_edge && np_edit_finish == np_r_edge) {
        return;
    }

    if (np_zstack_count < 20) {
        np_zstack[np_zstack_count].np_l_edge = np_l_edge;
        np_zstack[np_zstack_count].np_r_edge = np_r_edge;
        np_zstack_count++;
    }

    np_l_edge = np_edit_start;
    np_r_edge = np_edit_finish;
    npscroll_l = np_l + ((np_r - np_l) * np_l_edge / the_np_size);
    npscroll_r = np_l + ((np_r - np_l) * np_r_edge / the_np_size);
    Compute_Note_Param_Graph();

    SoundFXPlay(15);
}

/*
================
Note_Param_Zoom_Out

Goes back to the view before the last zoom, or to the whole sample.
================
*/
void Note_Param_Zoom_Out(void)
{
    if (!over_note) {
        return;
    }

    if (np_zstack_count == 0) {
        np_l_edge = 0;
        np_r_edge = the_np_size - 1;
    } else {
        np_zstack_count--;
        np_l_edge = np_zstack[np_zstack_count].np_l_edge;
        np_r_edge = np_zstack[np_zstack_count].np_r_edge;
        if (np_l_edge < 0) {
            np_l_edge = 0;
        }
        if (np_r_edge >= the_np_size) {
            np_r_edge = the_np_size - 1;
        }
    }

    npscroll_l = np_l + ((np_r - np_l) * np_l_edge / the_np_size);
    npscroll_r = np_l + ((np_r - np_l) * np_r_edge / the_np_size);
    Compute_Note_Param_Graph();

    SoundFXPlay(15);
}

/*
================
Note_Param_Set_Offset

Starts the note at the sample under the pointer, rounded to a multiple of 28 samples (a block of sound memory).
================
*/
void Note_Param_Set_Offset(void)
{
    int d;
    int pos;

    if (!over_note) {
        return;
    }

    pos = np_l_edge + (pointer.posx - np_l) * (np_r_edge - np_l_edge + 1) / (np_r - np_l + 1);
    if (pos < np_l_edge) {
        pos = np_l_edge;
    }
    if (pos > np_r_edge) {
        pos = np_r_edge;
    }

    d = pos % 28;
    if (d < 14) {
        np_sample_offset = pos - d;
    } else {
        np_sample_offset = pos + 28 - d;
    }
}

/*
================
Draw_Param_Icons

Draws a button of the editor and, while the pointer is on it, sets the hint text.
================
*/
void Draw_Param_Icons(MENU *menu, CELL *cell)
{
    int i;

    i = (int) cell->dataptr1;
    TexturedSpritePacket(FontTex, cell->x << 4, cell->y << 4, vitems[i].w << 4, vitems[i].h << 4, 128, 128, 128,
            vitems[i].x << 4, vitems[i].y << 4, (vitems[i].x + vitems[i].w) << 4, (vitems[i].y + vitems[i].h) << 4,
            250);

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

    if (menu->focus == 0) {
        return;
    }

    if (cell->action == Note_Param_Zoom_In) {
        strcpy(the_hint[0], Translate(54));
    }
    if (cell->action == Note_Param_Zoom_Out) {
        strcpy(the_hint[0], Translate(55));
    }
    if (cell->action == Note_Param_Ok) {
        strcpy(the_hint[0], Translate(40));
    }
    if (cell->action == Note_Param_Cancel) {
        strcpy(the_hint[0], Translate(41));
    }
}

/*
================
Compute_Note_Param_Positions

Places the waveform in the track area of the screen. With several notes there is none, only its top is kept.
================
*/
void Compute_Note_Param_Positions(void)
{
    int temp;

    temp = (15 - (TRACK_WIDTH - 40) % 15) / 2;
    np_l = TRACK_LEFT + 20 - temp;
    np_r = TRACK_LEFT + TRACK_WIDTH - 20 + temp;
    np_x = (np_r - np_l) / 15;
    temp = 2;
    np_t = TRACK_TOP + 42;
    np_b = np_t + 30 + temp;
    np_y = (np_b - np_t) / 4;

    if (np_b > TRACK_TOP + TRACK_HEIGHT - 75) {
        np_b = TRACK_TOP + TRACK_HEIGHT - 75;
    }
    if (currSkin == 5 && np_b > TRACK_TOP + TRACK_HEIGHT - 90) {
        np_b = TRACK_TOP + TRACK_HEIGHT - 90;
    }

    np_midy = np_t + (np_b - np_t) / 2;
    np_scale = 0x8000 / ((np_b - np_t) / 2);

    if (!over_note) {
        np_b = np_t;
    }
}

/*
================
Draw_Note_Param_Header

Draws the title bar and the labels of the mute and back speaker boxes.
================
*/
void Draw_Note_Param_Header(void)
{
    FontColour(&mainfont, 128, 128, 128);
    RectPacketShaded(TRACK_LEFT << 4, (TRACK_TOP - 12) << 4, (TRACK_LEFT + TRACK_WIDTH) << 4, TRACK_TOP << 4, 20, 0, 0,
            0, 0, 0, 0, 127, 127);
    FontCentre(&mainfont, Translate(33), TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH, TRACK_TOP - 14, 50, 1.0f, 0);

    FontColour(&mainfont, 128, 128, 128);
    if (currSkin == 5) {
        FontColour(&mainfont, 0, 0, 0);
    }
    if (currSkin == 9) {
        FontColour(&mainfont, 0, 0, 0);
    }
    if (currSkin == 1) {
        FontColour(&mainfont, 0, 0, 0);
    }
    if (m_cell) {
        FontDraw(&mainfont, Translate(189), m_cell->x + 30, m_cell->y - 2, 25, 1.0f, 0);
    }
    if (b_cell) {
        FontDraw(&mainfont, Translate(192), b_cell->x + 30, b_cell->y - 2, 25, 1.0f, 0);
    }
}

/*
================
Draw_Note_Param_Graph

Draws the waveform with its scroll bar, the selection and the start position.
================
*/
void Draw_Note_Param_Graph(void)
{
    int sl;
    int st;
    int sr;
    int sb;
    int d;
    int r;
    int g;
    int b;
    int ymin;
    int ymax;
    int lastymin;
    int lastymax;
    int offset;
    long edit1;
    long edit2;
    long x;
    char s[255];

    if (!over_note) {
        return;
    }

    RectPacketShaded((np_l - 2) << 4, (np_t - 1) << 4, (np_r + 2) << 4, (np_b + 2) << 4, 20, 0, 0, 0, 0, 0, 0, 25, 25);
    LinePacketShaded(np_l << 4, np_midy << 4, np_r << 4, np_midy << 4, 40, 150, 0, 0, 150, 0, 0, 25, 25);

    npscroll_t = np_b + 3;
    npscroll_b = np_b + 8;
    RectPacketShaded(np_l << 4, npscroll_t << 4, np_r << 4, npscroll_b << 4, 29, 0, 0, 0, 0, 0, 0, 25, 25);
    sl = npscroll_l;
    sr = npscroll_r;
    st = npscroll_t;
    sb = npscroll_b;
    d = sr - sl;
    if (d < 10) {
        sl -= (10 - d) / 2;
        sr += (10 - d) / 2;
    }
    RectPacketShaded(sl << 4, st << 4, sr << 4, sb << 4, 30, 0, 150, 0, 0, 150, 0, 127, 127);

    if (the_np_size > 0) {
        if (np_edit_start < np_l_edge) {
            edit1 = np_l;
        } else if (np_edit_start > np_r_edge) {
            edit1 = np_r;
        } else {
            edit1 = np_l + (np_edit_start - np_l_edge) * (np_r - np_l + 1) / (np_r_edge - np_l_edge + 1);
        }
        if (np_edit_finish < np_l_edge) {
            edit2 = np_l;
        } else if (np_edit_finish > np_r_edge) {
            edit2 = np_r;
        } else {
            edit2 = np_l + (np_edit_finish - np_l_edge) * (np_r - np_l + 1) / (np_r_edge - np_l_edge + 1);
        }
        RectPacketShaded(edit1 << 4, np_t << 4, edit2 << 4, (np_b + 1) << 4, 20, 200, 200, 200, 200, 200, 200, 25, 25);
    }

    if (the_np_size > 0 && np_sample_offset >= np_l_edge && np_sample_offset <= np_r_edge) {
        x = np_l + (np_sample_offset - np_l_edge) * (np_r + 1 - np_l) / (np_r_edge - np_l_edge + 1);
        LinePacketShaded((x - 1) << 4, np_t << 4, (x - 1) << 4, np_b << 4, 50, 140, 0, 0, 140, 0, 0, 63, 63);
        LinePacketShaded(x << 4, np_t << 4, x << 4, np_b << 4, 50, 180, 0, 0, 180, 0, 0, 127, 127);
        LinePacketShaded((x + 1) << 4, np_t << 4, (x + 1) << 4, np_b << 4, 50, 140, 0, 0, 140, 0, 0, 63, 63);
    }

    if (np_edit_start < np_l_edge) {
        edit1 = np_l;
    } else if (np_edit_start > np_r_edge) {
        edit1 = np_r;
    } else {
        edit1 = np_l + (np_edit_start - np_l_edge) * (np_r - np_l + 1) / (np_r_edge - np_l_edge + 1);
    }
    if (np_edit_finish < np_l_edge) {
        edit2 = np_l;
    } else if (np_edit_finish > np_r_edge) {
        edit2 = np_r;
    } else {
        edit2 = np_l + (np_edit_finish - np_l_edge) * (np_r - np_l + 1) / (np_r_edge - np_l_edge + 1);
    }
    if (edit1 > edit2) {
        x = edit1;
        edit1 = edit2;
        edit2 = x;
    }

    offset = np_l_edge * np_arraysize / the_np_size;
    for (x = np_l; x <= np_r; x++) {
        if (x >= edit1 && x <= edit2) {
            r = 219;
            g = 0;
            b = 255;
        } else {
            r = 0;
            g = 215;
            b = 0;
        }
        ymin = np_midy - np_min_array[x - np_l + offset];
        ymax = np_midy - np_max_array[x - np_l + offset];

        LinePacketShaded(x << 4, ymin << 4, x << 4, ymax << 4, 35, r, g, b, r, g, b, 127, 127);

        if (x > np_l) {
            LinePacketShaded(x << 4, ymin << 4, (x - 1) << 4, lastymax << 4, 35, r, g, b, r, g, b, 127, 127);
        }
        lastymin = ymin;
        lastymax = ymax;
    }

    sprintf(s, "%s: %06ld", Translate(190), np_sample_offset);    // the text is never drawn
    FontColour(&mainfont, 128, 128, 128);
}

/*
================
Draw_Note_Volume

Draws the volume bar and sets the volume from it.
================
*/
void Draw_Note_Volume(void)
{
    char s[128];
    int i;

    RectPacketShaded(vol_l << 4, vol_t << 4, (barwidth * 100 + vol_l) << 4, (vol_t + vol_h) << 4, 640, 28, 28, 28, 28,
            28, 28, 32, 32);

    for (i = 0; i < 100; i++) {
        if (i < np_note_volume) {
            TexturedSpritePacket(FontTex, (i * barwidth + vol_l) << 4, vol_t << 4, vitems[108].w << 4,
                    vitems[108].h << 4, 128, 128, 128, vitems[108].x << 4, vitems[108].y << 4,
                    (vitems[108].x + vitems[108].w) << 4, (vitems[108].y + vitems[108].h) << 4, 650);
        }

        if (pointer.posy >= vol_t && pointer.posy < vol_t + vol_h && pointer.posx >= i * barwidth + vol_l
                && pointer.posx < i * barwidth + vol_l + barwidth) {
            if (paddata.JOYRb) {
                np_note_volume = i + 1;
            }
            if (np_note_volume > 100) {
                np_note_volume = 100;
            }
            if (np_note_volume < 0) {
                np_note_volume = 0;
            }
            check_gravity_against_pointer(i * barwidth + vol_l, vol_t, barwidth, vol_h);
        }
    }

    sprintf(s, "%s %d%%", Translate(6), np_note_volume);
    FontColour(&mainfont, 128, 128, 128);
    FontCentre(&mainfont, s, TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH, vol_t - 2, 660, 1.0f, 0);
}

/*
================
pb_scroll_left

Scrolls the keyboard to the left by speed / 16 pixels.
================
*/
void pb_scroll_left(int speed)
{
    if (pb_scroll_x < 0) {
        pb_scroll_x += speed >> 4;
        if (pb_scroll_x % riff_edit->section_width == 0) {
            pb_left_key = abs(pb_scroll_x / riff_edit->section_width);
        }
    }

    if (pb_scroll_x > 0) {
        pb_scroll_x = 0;
        pb_left_key = 0;
    }
}

/*
================
pb_scroll_right

Scrolls the keyboard to the right by speed / 16 pixels.
================
*/
void pb_scroll_right(int speed)
{
    if (pb_scroll_x > -(riff_edit->section_width * 73) + MAX_PB_KEYS_ON_SCREEN * riff_edit->section_width) {
        pb_scroll_x -= speed >> 4;

        if (pb_scroll_x % riff_edit->section_width == 0) {
            pb_left_key = abs(pb_scroll_x / riff_edit->section_width);
        }
    }

    if (pb_scroll_x < -(riff_edit->section_width * 73) + MAX_PB_KEYS_ON_SCREEN * riff_edit->section_width) {
        pb_scroll_x = -(riff_edit->section_width * 73) + MAX_PB_KEYS_ON_SCREEN * riff_edit->section_width;
        pb_left_key = abs(pb_scroll_x / riff_edit->section_width);
    }
}

/*
================
Draw_Note_Pitch_Bend_Key

Draws the keyboard on which the note to bend to is chosen, and scrolls it. The note's own key is green, the
chosen one red.
================
*/
void Draw_Note_Pitch_Bend_Key(void)
{
    int x;
    int w;
    int r;
    int g;
    int b;
    int max_keys_on_screen;
    int i;
    int idx;
    int kx;
    int ky;

    max_keys_on_screen = TRACK_WIDTH / riff_edit->section_width + 12;

    SetScissor(TRACK_LEFT, TRACK_TOP, TRACK_LEFT + TRACK_WIDTH, TRACK_TOP + TRACK_HEIGHT);

    for (x = (pb_left_key - 14) * riff_edit->section_width, i = pb_left_key - 14;
            i < pb_left_key + max_keys_on_screen + 14; i++, x += riff_edit->section_width) {
        if (i >= 73) {
            break;
        }
        if (i < 0) {
            continue;
        }

        if (i % 12 == 0) {
            idx = 130;
            w = vitems[idx].w;
            TexturedSpritePacket(FontTex, (TRACK_LEFT + x + pb_scroll_x - keys[riff_edit->keys[i].key].space) << 4,
                    (TRACK_TOP + vitems[82].h) << 4, w << 4, vitems[idx].h << 4, 128, 128, 128, vitems[idx].x << 4,
                    vitems[idx].y << 4, (vitems[idx].x + w) << 4, (vitems[idx].y + vitems[idx].h) << 4, 35);
        }

        if (i == key) {
            r = 30;
            g = 128;
            b = 30;
        } else if (i == np_pitch_bend) {
            r = 160;
            g = 0;
            b = 0;
        } else if (riff_edit->keys[i].key == 0) {
            r = g = b = 64;
        } else {
            r = g = b = 128;
        }
        kx = TRACK_LEFT + x + pb_scroll_x - keys[riff_edit->keys[i].key].space;
        ky = TRACK_TOP + vitems[82].h + vitems[130].h;

        TexturedSpritePacket(FontTex, kx << 4, ky << 4, vitems[keys[riff_edit->keys[i].key].key].w << 4,
                vitems[keys[riff_edit->keys[i].key].key].h << 4, r, g,
                b, vitems[keys[riff_edit->keys[i].key].key].x << 4,
                vitems[keys[riff_edit->keys[i].key].key].y << 4,
                (vitems[keys[riff_edit->keys[i].key].key].x + vitems[keys[riff_edit->keys[i].key].key].w) << 4,
                (vitems[keys[riff_edit->keys[i].key].key].y + vitems[keys[riff_edit->keys[i].key].key].h) << 4, 30);

        if (pointer.posx >= kx && pointer.posx <= kx + vitems[keys[riff_edit->keys[i].key].key].w && pointer.posy >= ky
                && pointer.posy <= ky + vitems[keys[riff_edit->keys[i].key].key].h) {
            check_gravity_against_pointer(pointer.posx, pointer.posy, 0, 0);
            if (paddata.ONJOYRb) {
                if (i == key) {
                    np_pitch_bend = -1;
                } else {
                    np_pitch_bend = i;
                }
            }
        }
    }

    if (paddata.PADLleft) {
        pb_scroll_left(paddata.PADLleft);
        last_scroll_LR = 3;
    } else if (paddata.PADLright) {
        pb_scroll_right(paddata.PADLright);
        last_scroll_LR = 4;
    }
    switch (last_scroll_LR) {
    case 3:
        if (pb_scroll_x % riff_edit->section_width != 0) {
            pb_scroll_left(16);
        }
        break;
    case 4:
        if (pb_scroll_x % riff_edit->section_width != 0) {
            pb_scroll_right(16);
        }
        break;
    }
}

/*
================
change_trigger

Steps the retrigger box under the pointer to its next of three states.
================
*/
void change_trigger(void)
{
    int i;
    CELL *the_cell;

    the_cell = rtmenu->cell;
    for (i = 0; i < 16; i++) {
        if (the_cell == rtmenu->Present_cell) {
            break;
        }
        the_cell = the_cell->nextcell;
    }
    if (i > 15) {
        return;
    }
    SoundFXPlay(15);

    np_note_trigger[i]++;
    np_note_trigger[i] %= 3;
    update_rt_menu = 1;
}

/*
================
change_mute

Turns muting of the note on or off.
================
*/
void change_mute(void)
{
    np_note_mute = !np_note_mute;
    update_rt_menu = 1;
    SoundFXPlay(15);
}

/*
================
change_back_speaker

Turns the back speakers for the note on or off.
================
*/
void change_back_speaker(void)
{
    np_back_speakers = !np_back_speakers;
    update_rt_menu = 1;
    SoundFXPlay(15);
}

/*
================
np_inc_volume

Turns the note up: one step at once, and a step a frame when the button is held.
================
*/
void np_inc_volume(void)
{
    p_accel++;
    if (p_accel % 10 == 0) {
        p_factor++;
    }
    if ((p_accel == 1 && p_factor == 0) || p_factor > 1) {
        np_note_volume++;
        SoundFXPlay(15);
    }
    if (np_note_volume > 100) {
        np_note_volume = 100;
    }
}

/*
================
np_dec_volume

Turns the note down, like np_inc_volume.
================
*/
void np_dec_volume(void)
{
    p_accel++;
    if (p_accel % 10 == 0) {
        p_factor++;
    }
    if ((p_accel == 1 && p_factor == 0) || p_factor > 1) {
        np_note_volume--;
        SoundFXPlay(15);
    }
    if (np_note_volume < 0) {
        np_note_volume = 0;
    }
}

/*
================
update_retrigger_menu

Rebuilds the menu of retrigger boxes, check boxes and volume arrows with their present states.
================
*/
void update_retrigger_menu(void)
{
    int i;
    int x;
    int y;
    int the_icon;

    if (rtmenu) {
        menu_finish(rtmenu);
    }
    rtmenu = create_menu("Retrigger Menu", 1, 1, 1, 0, 0, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc,
            Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, 0, 0,
            0, 640, 0, 256, 0, 0, 0);

    rtmenu->min_mvy = 0;
    rtmenu->max_mvy = 0;
    rtmenu->min_mvx = 0;
    rtmenu->max_mvx = 0;

    x = TRACK_WIDTH / 2 + TRACK_LEFT - vitems[79].w * 8;
    y = np_b + 15;

    for (i = 0; i < 16; i++) {
        if (np_note_trigger[i] == 1) {
            the_icon = 80;
        } else if (np_note_trigger[i] == 2) {
            the_icon = 81;
        } else {
            the_icon = 79;
        }
        addcell(rtmenu, change_trigger, 0, 24, 12, x, y, (void *) the_icon, NULL, 4, Draw_Param_Icons, NULL, NULL,
                NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
        x += vitems[79].w;
    }

    if (np_note_mute) {
        the_icon = 82;
    } else {
        the_icon = 46;
    }
    x = TRACK_WIDTH / 2 + TRACK_LEFT - 127;
    m_cell = addcell(rtmenu, change_mute, 0, 24, 12, x, np_b + 30, (void *) the_icon, NULL, 4, Draw_Param_Icons, NULL,
            NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);

    if (np_back_speakers) {
        the_icon = 82;
    } else {
        the_icon = 46;
    }
    x = TRACK_WIDTH / 2 + TRACK_LEFT - 127;
    b_cell = addcell(rtmenu, change_back_speaker, 0, 24, 12, x, np_b + 45, (void *) the_icon, NULL, 4,
            Draw_Param_Icons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);

    vol_l = TRACK_WIDTH / 2 + TRACK_LEFT - barwidth * 50;
    vol_t = np_b + 60;
    vol_h = 12;
    x = TRACK_WIDTH / 2 + TRACK_LEFT + 103;
    addcell(rtmenu, np_inc_volume, 1, 24, 12, x, vol_t, (void *) 85, NULL, 4, Draw_Param_Icons, NULL, NULL, NULL, NULL,
            128, 128, 128, 1, 0, 2, NULL);
    x = TRACK_WIDTH / 2 + TRACK_LEFT - 127;
    addcell(rtmenu, np_dec_volume, 1, 24, 12, x, vol_t, (void *) 97, NULL, 4, Draw_Param_Icons, NULL, NULL, NULL, NULL,
            128, 128, 128, 1, 0, 2, NULL);
}

/*
================
note_param_loop

One frame of the editor: the menus, the drawing, previewing the note and selecting and scrolling in the
waveform.
================
*/
void note_param_loop(void)
{
    long t;
    int diff;
    int i;
    int idx;
    CELL *find_cell;
    char trigger_status[80];

    update_rt_menu = 0;
    process_menu(rtmenu, 1, &paddata);
    process_menu(npmenu, 1, &paddata);
    if (update_rt_menu) {
        update_retrigger_menu();
    }
    if (gamemode != note_param_loop) {
        return;
    }
    if (paddata.OFFJOYRb) {
        p_accel = 0;
        p_factor = 0;
    }

    if (rtmenu->Present_cell) {
        find_cell = rtmenu->cell;
        for (i = 0; i < 16; i++) {
            if (!find_cell) {
                break;
            }
            if (find_cell == rtmenu->Present_cell) {
                idx = (int) find_cell->dataptr1;
                trigger_status[0] = '\0';
                switch (idx) {
                case 79:
                    strcpy(trigger_status, Translate(351));
                    break;
                case 80:
                    strcpy(trigger_status, Translate(352));
                    break;
                case 81:
                    strcpy(trigger_status, Translate(353));
                    break;
                }
                sprintf(the_hint[0], "%s %d : %s", Translate(350), i + 1, trigger_status);
                break;
            }

            find_cell = find_cell->nextcell;
        }
    }

    Draw_Screen();
    pad_icons(TRACK_LEFT, TRACK_TOP, TRACK_WIDTH);
    Draw_Note_Param_Header();
    if (over_note) {
        Draw_Note_Param_Graph();
    }
    Draw_Note_Volume();
    Draw_Note_Pitch_Bend_Key();
    Draw_Track_Border();
    update_pointer();

    if (!over_note) {
        return;
    }

    if (paddata.PADselect && pointer.posx >= TRACK_LEFT && pointer.posx <= TRACK_LEFT + TRACK_WIDTH
            && pointer.posy >= np_t && pointer.posy <= np_b) {
        Note_Param_Set_Offset();
    }

    if (paddata.ONPADstart && over_note) {
        update_note_params(over_note, over_note_start);
        SS_play_riff_edit(over_note_start, the_position, 0, over_note_start + 1, over_note_key, over_note_key);
        np_previewed = 1;
    }

    if (over_note && over_note_start + 1 <= ss_vb_update.riff_position) {
        SS_stop_preview_riff();
    }

    if (paddata.JOYRb == 0) {
        npselection = 0;
        npscroll = 0;
    }

    if (paddata.JOYRb == 0 && np_edit_start > np_edit_finish) {
        t = np_edit_start;
        np_edit_start = np_edit_finish;
        np_edit_finish = t;
    }

    if (pointer.posx >= np_l && pointer.posx <= np_r && pointer.posy >= np_t && pointer.posy <= np_b) {
        check_gravity_against_pointer(pointer.posx, pointer.posy, 0, 0);

        if (paddata.ONJOYRb) {
            np_edit_start = np_l_edge + (pointer.posx - np_l) * (np_r_edge - np_l_edge + 1) / (np_r - np_l + 1);
            if (np_edit_start < np_l_edge) {
                np_edit_start = np_l_edge;
            }
            if (np_edit_start > np_r_edge) {
                np_edit_start = np_r_edge;
            }
            np_edit_finish = np_edit_start;
            npselection = 1;
        }

        strcpy(the_hint[0], Translate(272));
        strcpy(the_hint[1], Translate(273));
    }

    if (npselection) {
        np_edit_finish = np_l_edge + (pointer.posx - np_l) * (np_r_edge - np_l_edge + 1) / (np_r - np_l + 1);
        if (np_edit_finish < np_l_edge) {
            np_edit_finish = np_l_edge;
        }
        if (np_edit_finish > np_r_edge) {
            np_edit_finish = np_r_edge;
        }
    }

    if (pointer.posx >= npscroll_l && pointer.posx <= npscroll_r && pointer.posy >= npscroll_t
            && pointer.posy <= npscroll_b) {
        if (paddata.JOYRb == 0) {
            check_gravity_against_pointer(npscroll_l, npscroll_t, npscroll_r - npscroll_l, npscroll_b - npscroll_t);
        }

        if (paddata.ONJOYRb) {
            np_orig_npscroll_l = npscroll_l;
            np_orig_npscroll_r = npscroll_r;
            np_orig_posx = pointer.posx;
            npscroll = 1;
        }

        // the drag only goes on while the pointer is on the bar
        if (npscroll) {
            npscroll_l = np_orig_npscroll_l + pointer.posx - np_orig_posx;
            npscroll_r = np_orig_npscroll_r + pointer.posx - np_orig_posx;
            if (npscroll_l < np_l) {
                diff = np_l - npscroll_l;
                npscroll_l += diff;
                npscroll_r += diff;
            } else if (npscroll_r > np_r) {
                diff = npscroll_r - np_r;
                npscroll_l -= diff;
                npscroll_r -= diff;
            }
            np_l_edge = (npscroll_l - np_l) * (the_np_size - 1) / (np_r - np_l);
            np_r_edge = (npscroll_r - np_l) * (the_np_size - 1) / (np_r - np_l);
        }
    }
}

/*
================
get_trigger_value

Returns the state 0 to 2 of retrigger step pos in a packed value.
================
*/
int get_trigger_value(int reg, int pos)
{
    int value;
    int shift;

    shift = 30 - pos * 2;

    value = reg & (3 << shift);
    value >>= shift;
    value &= 3;

    if (value == 0) {
        return 0;
    }
    if (value == 2) {
        return 1;
    }
    if (value == 3) {
        return 2;
    }
    return 0;
}

/*
================
note_params

Opens the editor for the note under the pointer, or for all selected notes when there is none.
================
*/
void note_params(void)
{
    int the_size;
    int i;
    short *the_data;
    CELL *jumpto;

    Compute_Note_Param_Positions();

    if (over_note) {
        the_data = SS_comms_get_sample(over_note->instrument->inst_nr, &the_size);
        if (!the_data) {
            SoundFXPlay(17);
            update_pointer_pos(riff_edit_orig_posx, riff_edit_orig_posy);
            return;
        }

        the_np_size = the_size / 2;

        if (the_np_size > 1000000) {
            SoundFXPlay(17);
            update_pointer_pos(riff_edit_orig_posx, riff_edit_orig_posy);
            free(the_data);
            return;
        }

        the_np = memalign(64, 2000000);
        if (!the_np) {
            SoundFXPlay(17);
            update_pointer_pos(riff_edit_orig_posx, riff_edit_orig_posy);
            free(the_data);
            return;
        }

        memcpy(the_np, the_data, the_np_size * 2);
        free(the_data);
        np_l_edge = 0;
        np_r_edge = the_np_size - 1;

        Compute_Note_Param_Graph();
        np_edit_start = 0;
        np_edit_finish = the_np_size - 1;
    }

    if (over_note) {
        SS_get_note_structure(over_note->note_nr, (int) &np_note);
        np_note_mute = np_note.mute;
        np_back_speakers = np_note.front_or_back;
        np_sample_offset = CalcPCMSize(np_note.sample_offset) / 2;
        np_pitch_bend = np_note.pitch_bend;
        if (np_pitch_bend >= 0) {
            np_pitch_bend /= 128;
        }
        if (np_note.volume == 0x1000) {
            np_note_volume = 100;
        } else if (np_note.volume == 0) {
            np_note_volume = 0;
        } else {
            np_note_volume = np_note.volume / np_volume_scale;
        }
        for (i = 0; i < 16; i++) {
            np_note_trigger[i] = get_trigger_value(np_note.retrigger, i);
        }
        orig_note_mute = np_note_mute;
        orig_back_speakers = np_back_speakers;
        orig_sample_offset = np_sample_offset;
        orig_pitch_bend = np_pitch_bend;
        orig_note_volume = np_note_volume;
        for (i = 0; i < 16; i++) {
            orig_note_trigger[i] = np_note_trigger[i];
        }
    } else {
        np_note_mute = 0;
        np_back_speakers = 0;
        np_sample_offset = 0;
        np_pitch_bend = -1;
        np_note_volume = 100;
        for (i = 0; i < 16; i++) {
            np_note_trigger[i] = 0;
        }
        np_note_trigger[0] = 1;
    }

    if (npmenu) {
        menu_finish(npmenu);
    }
    npmenu = create_menu("Note Param Menu", 1, 1, 1, 0, 0, Null_fnc, Null_fnc, Note_Param_Cancel, Note_Param_Ok,
            Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc,
            Null_fnc, Null_fnc, 0, 0, 0, 640, 0, 256, 0, 0, 0);

    npmenu->min_mvy = 0;
    npmenu->max_mvy = 0;
    npmenu->min_mvx = 0;
    npmenu->max_mvx = 0;

    np_iconx = TRACK_LEFT;
    np_icony = TRACK_TOP;

    if (over_note) {
        addcell(npmenu, Note_Param_Zoom_In, 0, 24, 12, np_iconx, np_icony, (void *) 112, NULL, 4, Draw_Param_Icons,
                NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
        update_icon_pos(&np_iconx, &np_icony);
        addcell(npmenu, Note_Param_Zoom_Out, 0, 24, 12, np_iconx, np_icony, (void *) 113, NULL, 4, Draw_Param_Icons,
                NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
        update_icon_pos(&np_iconx, &np_icony);
    }
    jumpto = addcell(npmenu, Note_Param_Cancel, 0, 24, 12, np_iconx, np_icony, (void *) 46, NULL, 4, Draw_Param_Icons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    update_icon_pos(&np_iconx, &np_icony);
    addcell(npmenu, Note_Param_Ok, 0, 24, 12, np_iconx, np_icony, (void *) 82, NULL, 4, Draw_Param_Icons, NULL, NULL,
            NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);

    update_retrigger_menu();
    npselection = 0;
    npscroll = 0;
    npscroll_l = np_l;
    npscroll_r = np_r;
    np_zstack_count = 0;

    pb_scroll_x = riff_edit->scroll_x;
    pb_left_key = riff_edit->left_key;
    MAX_PB_KEYS_ON_SCREEN = (TRACK_WIDTH - vitems[139].w) / riff_edit->section_width;

    npoldmode = gamemode;
    npoldfreeze_x = freeze_x;
    gamemode = note_param_loop;
    freeze_x = 0;

    update_pointer_pos(jumpto->x + (jumpto->w / 2), jumpto->y + (jumpto->h / 2));

    p_accel = 0;
    p_factor = 0;
    np_previewed = 0;
}
