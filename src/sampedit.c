// sampedit.c -- the sample editor: edits a sample's waveform, records one with a USB sampler and time stretches it.
// Positions are counted in 16-bit samples; the edit buffer holds 0x100000 of them.

#include "common.h"

typedef struct {
    int left_edge;                                  // 0x0
    int right_edge;                                 // 0x4
} TZOOM;    // 0x8 bytes

MENU *timestretchmenu = NULL;
MENU *samplemenu = NULL;
CELL *jumpto = NULL;
long clipboard_size = 0;
short *clipboard = NULL;
short *min_array = NULL;
short *max_array = NULL;
void (*sampoldmode)() = NULL;
char sampling = 0;
char attached = 0;
char playing_sample = 0;
CELL *usb_button;
short *the_sample;
long edit_start;
long edit_finish;
TZOOM zoomstack[20];
int zoomstack_count;
int sample_l;
int sample_r;
int sample_t;
int sample_b;
int sample_x;
int sample_y;
int sample_midy;
int scroll_l;
int scroll_r;
int scroll_t;
int scroll_b;
int original_posx;
int original_scroll_l;
int original_scroll_r;
int doselection;
int doscroll;
long *nearest_end;
long curr_position;
long the_sample_size;
long loop_point;
long sample_scale;
long left_edge;
long right_edge;
long arraysize;
int sampoldfreeze_x;
int iconx;
int icony;
int stats_box_top;
int stats_box_bottom;
int stats_line_height;
int timestretch;
int timestretch_percent;
int usb_sample_performed;
int proper_rate;
int playstart;
int playsize;
int se_changes_made;

/*
================
stop_the_sample_playing

Stops the sample that is being heard, gives the menu back its focus and restores the master volume.
================
*/
void stop_the_sample_playing(void)
{
    SS_stop_pcm_sample();
    playing_sample = 0;
    samplemenu->focus = 1;
    SS_set_master_volume(controler_conf.master_volume);
}

/*
================
Sample_Editor_Reset

Gives the sample editor's menu the focus again after a message.
================
*/
void Sample_Editor_Reset(void)
{
    samplemenu->focus = 1;
}

/*
================
clear_sample_data

Silences the whole edit buffer and makes it the current sample.
================
*/
void clear_sample_data(void)
{
    the_sample_size = 0x100000;
    left_edge = 0;
    right_edge = the_sample_size - 1;
    memset(the_sample, 0, 0x200000);
}

/*
================
Do_USB_Function

Drives the USB sampler. 1 looks for it and starts monitoring, 2 starts recording into the edit buffer,
3 stops and finds the length of the recording. Returns 1 if it did that, else 0.
================
*/
int Do_USB_Function(int function_nr)
{
    int i;
    int count = 0;
    int the_thingy = 0;

    if (COVERMOUNT_DEMO) {
        show_message(Translate(390), 1, 0, 0, 0, NULL, Sample_Editor_Reset);
        samplemenu->focus = 0;
        return 0;
    }

    if (function_nr == 1) {
        while ((the_thingy = USB_check_for_sampler((int) the_sample, 0x200000)) != 1) {
            if (count >= 6) {
                break;
            }
            count++;
        }

        if (the_thingy != 1) {
            USB_close_sampler();
            attached = 0;
            sampling = 0;
            return 0;
        } else {
            over_inst = NULL;
            loop_point = -1;

            attached = 1;
            sampling = 1;
            usb_sample_performed = 0;

            usb_button->dataptr1 = (void *) 158;

            clear_sample_data();
            Compute_Sample_Editor_Graph();
            Sample_Editor_Select_All();
            return 1;
        }
    } else if (function_nr == 2) {
        clear_sample_data();
        usb_sample_performed = 1;
        // RULE-EXCEPTION: R25, the original passes a 64-bit size without converting it
        USB_open_sampler(the_sample, the_sample_size * 2);

        sampling = 1;
        Sample_Editor_Select_All();
        se_changes_made = 1;

        usb_button->dataptr1 = (void *) 159;
        return 1;
    } else if (function_nr == 3) {
        USB_close_sampler();

        the_sample_size = 0;
        left_edge = 0;
        right_edge = 0;

        if (usb_sample_performed) {
            // BUG: the length is the index of the last value that isn't zero, so that value is lost
            for (i = 0xFFFFF; i >= 0; i--) {
                if (the_sample[i]) {
                    the_sample_size = i;
                    break;
                }
            }

            if (the_sample_size > 0) {
                left_edge = 0;
                right_edge = the_sample_size - 1;
            }
        }

        Compute_Sample_Editor_Graph();
        Sample_Editor_Select_All();

        sampling = 0;
        attached = 0;
        usb_sample_performed = 0;
        usb_button->dataptr1 = (void *) 157;
        return 1;
    }
    return 0;
}

/*
================
Actually_Do_USB

Does the next step of the sampler, which the graphic on its button tells.
================
*/
void Actually_Do_USB(void)
{
    int usb_ok;

    if (usb_button->dataptr1 == (void *) 157) {
        usb_ok = Do_USB_Function(1);
        if (usb_ok == 0) {
            show_message(Translate(277), 1, 0, 0, 0, NULL, Sample_Editor_Reset);
            samplemenu->focus = 0;
        }
        return;
    }
    if (usb_button->dataptr1 == (void *) 158) {
        Do_USB_Function(2);
    } else if (usb_button->dataptr1 == (void *) 159) {
        Do_USB_Function(3);
    }
}

/*
================
Do_USB

The sampler button. Before the first step it asks whether unsaved changes may be lost.
================
*/
void Do_USB(void)
{
    if (se_changes_made && sampling == 0) {
        show_message(Translate(218), 1, 1, -1, -1, NULL, Actually_Do_USB);
    } else {
        Actually_Do_USB();
    }
}

/*
================
inc_time_stretch

Raises the time stretch by 5%, to 150% at most.
================
*/
void inc_time_stretch(void)
{
    SoundFXPlay(15);
    timestretch_percent += 5;
    if (timestretch_percent > 150) {
        timestretch_percent = 150;
    }
}

/*
================
dec_time_stretch

Lowers the time stretch by 5%, to 50% at least.
================
*/
void dec_time_stretch(void)
{
    SoundFXPlay(15);
    timestretch_percent -= 5;
    if (timestretch_percent < 50) {
        timestretch_percent = 50;
    }
}

/*
================
Draw_Time_Stretch_Icons

Draws one of the two arrows of the time stretch box.
================
*/
void Draw_Time_Stretch_Icons(MENU *menu, CELL *cell)
{
    int x;
    int y;
    int i;

    get_message_position(&x, &y);
    if (x != message.x) {
        return;
    }

    i = (int) cell->dataptr1;
    TexturedSpritePacket(FontTex, cell->x << 4, cell->y << 4, vitems[i].w << 4, vitems[i].h << 4, 128, 128, 128,
            vitems[i].x << 4, vitems[i].y << 4, (vitems[i].x + vitems[i].w) << 4, (vitems[i].y + vitems[i].h) << 4,
            19000);

    if (cell->x > pointer.posx) {
        return;
    }
    if (cell->x + cell->w < pointer.posx) {
        return;
    }
    if (cell->y > pointer.posy) {
        return;
    }
    if (cell->y + cell->h < pointer.posy) {
        return;
    }

    if (menu->focus == 0) {
        return;
    }
}

/*
================
display_timestretch

Draws the contents of the time stretch box and runs its menu.
================
*/
void display_timestretch(void)
{
    char s[80];

    FontCentre(&mainfont, Translate(278), message.x + message_tx, message.x + message_tx + message_tw,
            message.y + message_ty + 10, 19000, 1.0f, 0);

    sprintf(s, "%d%%", timestretch_percent);
    FontCentre(&mainfont, s, message.x + message_tx, message.x + message_tx + message_tw,
            message.y + message_ty + message_th - 30, 19000, 1.0f, 0);

    process_menu(timestretchmenu, 1, &paddata);
}

/*
================
accept_timestretch

Stretches the sample to the chosen percentage: it is cut into blocks of 512 samples, and every n-th block is
left out or played twice. Nothing changes if the result would not fit in the buffer.
================
*/
void accept_timestretch(void)
{
    int blocksize = 512;
    int numblocks;
    int drop;
    int every;
    int diff;
    int i;
    int s;
    int d;
    int j;
    short *buffer;

    timestretch = 0;
    samplemenu->focus = 1;

    if (timestretch_percent == 100) {
        return;
    }

    if (blocksize >= the_sample_size) {
        SoundFXPlay(17);
        return;
    }
    numblocks = the_sample_size / blocksize;
    diff = abs(timestretch_percent - 100);
    drop = timestretch_percent < 100;
    every = 100 / diff;

    buffer = memalign(64, 2097152);
    if (!buffer) {
        return;
    }
    s = 0;
    d = 0;
    for (i = 1; i <= numblocks; i++) {
        if (i % every == 0 && drop) {
            s += blocksize;
        } else {
            for (j = 0; j < blocksize; j++) {
                if (d >= 0x100000) {
                    break;
                }
                buffer[d] = the_sample[s];
                d++;
                s++;
            }

            if (i % every == 0 && !drop) {
                for (j = 0; j < blocksize; j++) {
                    if (d >= 0x100000) {
                        break;
                    }
                    buffer[d] = buffer[d - blocksize];
                    d++;
                }
            }
        }
    }

    if (d >= 0x100000) {
        free(buffer);
        SoundFXPlay(17);
        return;
    }
    the_sample_size = d;
    memcpy(the_sample, buffer, d * 2);
    free(buffer);

    se_changes_made = 1;

    zoomstack_count = 0;
    Sample_Editor_Zoom_Out();

    Compute_Sample_Editor_Graph();
    Sample_Editor_Select_All();
}

/*
================
reject_timestretch

Closes the time stretch box without a change.
================
*/
void reject_timestretch(void)
{
    timestretch = 0;
    samplemenu->focus = 1;
}

/*
================
Sample_Editor_Time_Stretch

Opens the time stretch box, with an arrow on each side of the percentage.
================
*/
void Sample_Editor_Time_Stretch(void)
{
    int x;
    int y;

    if (the_sample_size == 0) {
        return;
    }
    if (the_sample_size == 0) {    // the original tests this twice
        return;
    }
    if (sampling == 1) {
        return;
    }
    timestretch = 1;
    timestretch_percent = 100;

    show_message(" ", 1, 1, -1, -1, reject_timestretch, accept_timestretch);
    message.display_fn = display_timestretch;

    samplemenu->focus = 0;

    if (timestretchmenu) {
        menu_finish(timestretchmenu);
    }
    timestretchmenu = create_menu("Time Stretch Menu", 1, 1, 1, 0, 0, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc,
            Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc,
            Null_fnc, 0, 0, 0, 640, 0, 256, 0, 0, 0);

    timestretchmenu->min_mvy = 0;
    timestretchmenu->max_mvy = 0;
    timestretchmenu->min_mvx = 0;
    timestretchmenu->max_mvx = 0;

    get_message_position(&x, &y);
    addcell(timestretchmenu, dec_time_stretch, 0, 24, 12, x + message_tx + 40, y + message_ty + message_th - 27,
            (void *) 97, NULL, 4, Draw_Time_Stretch_Icons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(timestretchmenu, inc_time_stretch, 0, 24, 12, x + message_tx + message_tw - 64,
            y + message_ty + message_th - 27, (void *) 85, NULL, 4, Draw_Time_Stretch_Icons, NULL, NULL, NULL, NULL,
            128, 128, 128, 1, 0, 2, NULL);
}

/*
================
Free_Sample_Editor_Graph

Frees the lowest and highest value of each column of the waveform.
================
*/
void Free_Sample_Editor_Graph(void)
{
    if (min_array) {
        free(min_array);
        min_array = NULL;
    }
    if (max_array) {
        free(max_array);
        max_array = NULL;
    }
}

/*
================
Compute_Sample_Editor_Graph

Finds the lowest and highest value for each pixel column of the whole sample at the current zoom.
A long sample is only read every few values.
================
*/
void Compute_Sample_Editor_Graph(void)
{
    long i;
    long from_sample;
    long to_sample;
    long min;
    long max;
    long x;
    long skip;

    if (the_sample_size <= 0) {
        return;
    }
    arraysize = (sample_r + 1 - sample_l) * the_sample_size / (right_edge - left_edge + 1);

    Free_Sample_Editor_Graph();

    min_array = memalign(64, arraysize * 2);
    max_array = memalign(64, arraysize * 2);

    from_sample = 0;

    skip = the_sample_size / 10000;
    if (!skip) {
        skip = 1;
    }
    for (x = 0; x < arraysize; x++) {
        to_sample = x * the_sample_size / arraysize;
        if (to_sample >= the_sample_size) {
            to_sample = the_sample_size - 1;
        }
        if (to_sample < 0) {
            to_sample = 0;
        }

        min = 999999;
        max = -999999;
        for (i = from_sample; i <= to_sample; i += skip) {
            if (the_sample[i] > max) {
                max = the_sample[i];
            }
            if (the_sample[i] < min) {
                min = the_sample[i];
            }
        }
        if (from_sample == to_sample) {
            min = 0;
            max = 0;
        }
        if (min == 999999) {
            min = 0;
        }
        if (max == -999999) {
            max = 0;
        }

        min_array[x] = min / sample_scale;
        max_array[x] = max / sample_scale;

        from_sample = to_sample;
    }
}

/*
================
sample_focus

Gives the sample editor's menu the focus again after a message.
================
*/
void sample_focus(void)
{
    samplemenu->focus = 1;
}

/*
================
Sample_Editor_Ok

Sends the changed sample to the sound processor, as a new instrument if none was edited, and leaves the editor.
The editor stays open if the sample can't be sent.
================
*/
void Sample_Editor_Ok(void)
{
    int i;
    int newpos;
    int val;

    printf("SAMPLE EDITOR ACCEPT STARTS...\n");

    if (sampling == 1) {
        Do_USB_Function(3);
    }
    stop_the_sample_playing();

    clear_undo_buffers(1, 1);

    if (the_sample_size < 280 && the_sample_size) {
        // a sample shorter than 280 is padded with silence
        memset(the_sample_size + the_sample, 0, 1024);
        the_sample_size = 280;
    }

    if (!over_inst && the_sample_size > 0 && se_changes_made) {
        newpos = 0;
        for (i = 1; i < 99; i++) {
            if (instrument[i].inst_nr == -1) {
                newpos = i;
                break;
            }
        }
        // with no free instrument the sample is thrown away
        if (newpos > 0) {
            over_inst = &instrument[newpos];
            strcpy(over_inst->name, Translate(362));
            over_inst->r = -128;
            over_inst->g = -128;
            over_inst->b = -128;
            memset(over_inst->fullpath, 0, sizeof(over_inst->fullpath));
            over_inst->sample_rate = 44;
            over_inst->inst_nr = newpos;
            over_inst->type = the_type;
            over_inst->ss_type = the_type + 5;
            over_inst->changed = 1;

            if (loop_point == -1) {
                SS_loop_offset = -1;
            } else {
                SS_loop_offset = CalcVAGSize(loop_point);
            }
            val = SS_comms_send_sample(over_inst->inst_nr, the_sample, the_sample_size * 2, 0);
            if (val == -1) {
                over_inst->inst_nr = -1;
                over_inst = NULL;
                show_message(Translate(237), 1, 0, -1, -1, NULL, sample_focus);
                samplemenu->focus = 0;
                return;
            } else {
                over_inst->changed = 1;
                curr_inst = over_inst;
            }
        }
    } else if (over_inst && se_changes_made) {
        if (loop_point == -1) {
            SS_loop_offset = -1;
        } else {
            SS_loop_offset = CalcVAGSize(loop_point);
        }
        val = SS_comms_send_sample(over_inst->inst_nr, the_sample, the_sample_size * 2, 0);
        if (val == -1) {
            show_message(Translate(237), 1, 0, -1, -1, NULL, sample_focus);
            samplemenu->focus = 0;
            return;
        } else {
            over_inst->changed = 1;
            curr_inst = over_inst;
        }
    }

    free(the_sample);
    Free_Sample_Editor_Graph();
    freeze_x = sampoldfreeze_x;
    gamemode = sampoldmode;
    SoundFXPlay(16);

    update_pointer_pos(riff_edit_orig_posx, riff_edit_orig_posy);

    printf("SAMPLE EDITOR ACCEPT COMPLETED\n");
}

/*
================
Sample_Editor_Cancel_Abandoned

The player chose not to leave: the menu gets the focus again.
================
*/
void Sample_Editor_Cancel_Abandoned(void)
{
    samplemenu->focus = 1;
}

/*
================
Sample_Editor_Cancel_Confirmed

Leaves the editor without keeping the sample.
================
*/
void Sample_Editor_Cancel_Confirmed(void)
{
    free(the_sample);
    Free_Sample_Editor_Graph();
    freeze_x = sampoldfreeze_x;
    gamemode = sampoldmode;
    SoundFXPlay(17);
    update_pointer_pos(riff_edit_orig_posx, riff_edit_orig_posy);
}

/*
================
Sample_Editor_Cancel

Leaves the editor, after asking if the sample was changed.
================
*/
void Sample_Editor_Cancel(void)
{
    if (sampling == 1) {
        Do_USB_Function(3);
    }
    stop_the_sample_playing();

    if (se_changes_made) {
        samplemenu->focus = 0;
        show_message(Translate(218), 1, 1, -1, -1, Sample_Editor_Cancel_Abandoned, Sample_Editor_Cancel_Confirmed);
        return;
    }
    Sample_Editor_Cancel_Confirmed();
}

/*
================
Sample_Editor_Play

Plays the selection, or the whole sample if nothing is selected, at half the master volume.
================
*/
void Sample_Editor_Play(void)
{
    long lp;

    if (the_sample_size == 0) {
        return;
    }
    if (sampling == 1) {
        return;
    }
    if (edit_finish == edit_start) {
        playstart = 0;
        playsize = the_sample_size * 2;
        lp = loop_point;
    } else {
        playstart = edit_start;
        playsize = (edit_finish - edit_start) * 2;
        lp = loop_point - edit_start;
        if (lp < 0) {
            lp = -1;
        }
        if (lp > edit_finish - edit_start) {
            lp = -1;
        }
    }
    if (!over_inst) {
        proper_rate = 44100;
    } else {
        switch (over_inst->sample_rate) {
        case 11:
            proper_rate = 11025;
            break;
        case 22:
            proper_rate = 22050;
            break;
        case 44:
            proper_rate = 44100;
            break;
        }
    }
    SS_set_master_volume(controler_conf.master_volume / 2);

    SS_stop_pcm_sample();
    SS_play_pcm_sample((int) (playstart + the_sample), playsize, proper_rate, lp);
    playing_sample = 1;
    samplemenu->focus = 0;
}

/*
================
Sample_Editor_BandPass

Opens the filter editor as a band pass.
================
*/
void Sample_Editor_BandPass(void)
{
    if (the_sample_size == 0) {
        return;
    }
    if (sampling == 1) {
        return;
    }
    SoundFXPlay(15);

    fx_type = 0;
    fx_editor();
    se_changes_made = 1;
}

/*
================
Sample_Editor_HighPass

Opens the filter editor as a high pass.
================
*/
void Sample_Editor_HighPass(void)
{
    if (the_sample_size == 0) {
        return;
    }
    if (sampling == 1) {
        return;
    }
    SoundFXPlay(15);

    fx_type = 1;
    fx_editor();
    se_changes_made = 1;
}

/*
================
Sample_Editor_LowPass

Opens the filter editor as a low pass.
================
*/
void Sample_Editor_LowPass(void)
{
    if (the_sample_size == 0) {
        return;
    }
    if (sampling == 1) {
        return;
    }
    SoundFXPlay(15);

    fx_type = 2;
    fx_editor();
    se_changes_made = 1;
}

/*
================
Sample_Editor_Cut_Area

Moves the selection to the clipboard and closes the gap.
================
*/
void Sample_Editor_Cut_Area(void)
{
    long move_size;

    if (the_sample_size == 0) {
        return;
    }
    if (left_edge == right_edge) {
        return;
    }
    if (sampling == 1) {
        return;
    }

    Sample_Editor_Copy_Area();
    if (clipboard_size == 0) {
        return;
    }
    se_changes_made = 1;
    SoundFXPlay(15);

    move_size = the_sample_size - edit_finish - 1;
    if (move_size > 0) {
        memcpy(edit_start + the_sample, &the_sample[edit_finish + 1], move_size * 2);
    }
    the_sample_size -= clipboard_size;
    if (right_edge >= the_sample_size) {
        right_edge = the_sample_size - 1;
    }
    if (right_edge < 0) {
        right_edge = 0;
    }

    Compute_Sample_Editor_Graph();
    Sample_Editor_Select_All();
}

/*
================
Sample_Editor_Copy_Area

Copies the selection to the clipboard.
================
*/
void Sample_Editor_Copy_Area(void)
{
    if (the_sample_size == 0) {
        return;
    }
    if (left_edge == right_edge) {
        return;
    }
    if (sampling == 1) {
        return;
    }
    SoundFXPlay(15);

    if (clipboard) {
        free(clipboard);
    }
    clipboard_size = edit_finish + 1 - edit_start;
    clipboard = memalign(64, clipboard_size * 2);
    if (!clipboard) {
        clipboard_size = 0;
        return;
    }
    memcpy(clipboard, edit_start + the_sample, clipboard_size * 2);
}

/*
================
Sample_Editor_Paste_Area

Inserts the clipboard at the start of the selection and selects what was inserted.
================
*/
void Sample_Editor_Paste_Area(void)
{
    long i;

    if (!clipboard) {
        return;
    }
    if (the_sample_size + clipboard_size > 0x100000) {
        return;
    }
    if (sampling == 1) {
        return;
    }
    se_changes_made = 1;
    SoundFXPlay(15);

    // BUG: starts one past the new end; when the result fills the buffer, that is outside it
    for (i = the_sample_size + clipboard_size; i >= edit_start + clipboard_size; i--) {
        the_sample[i] = the_sample[i - clipboard_size];
    }
    the_sample_size += clipboard_size;
    right_edge += clipboard_size;
    if (right_edge >= the_sample_size) {
        right_edge = the_sample_size - 1;
    }

    memcpy(edit_start + the_sample, clipboard, clipboard_size * 2);

    Compute_Sample_Editor_Graph();
    Sample_Editor_Select(edit_start, edit_start + clipboard_size - 1);
}

/*
================
Sample_Editor_Zoom_In

Makes the selection fill the view. It has to be at least 1024 samples long. The old view goes on a stack.
================
*/
void Sample_Editor_Zoom_In(void)
{
    if (the_sample_size == 0) {
        return;
    }
    if (sampling == 1) {
        return;
    }

    if (edit_start == edit_finish) {
        SoundFXPlay(17);
    } else if (edit_finish + 1 - edit_start < 1024) {
        SoundFXPlay(17);
    } else {
        if (edit_start == left_edge && edit_finish == right_edge) {
            return;
        }
        SoundFXPlay(15);

        if (zoomstack_count < 20) {
            zoomstack[zoomstack_count].left_edge = left_edge;
            zoomstack[zoomstack_count].right_edge = right_edge;
            zoomstack_count++;
        }

        left_edge = edit_start;
        right_edge = edit_finish;
        scroll_l = sample_l + ((sample_r - sample_l) * left_edge / the_sample_size);
        scroll_r = sample_l + ((sample_r - sample_l) * right_edge / the_sample_size);
        Compute_Sample_Editor_Graph();
    }
}

/*
================
Sample_Editor_Zoom_Out

Goes back to the view before the last zoom, or to the whole sample.
================
*/
void Sample_Editor_Zoom_Out(void)
{
    if (the_sample_size == 0) {
        return;
    }
    if (sampling == 1) {
        return;
    }

    if (zoomstack_count == 0) {
        left_edge = 0;
        right_edge = the_sample_size - 1;
    } else {
        zoomstack_count--;
        left_edge = zoomstack[zoomstack_count].left_edge;
        right_edge = zoomstack[zoomstack_count].right_edge;
        if (left_edge < 0) {
            left_edge = 0;
        }
        if (right_edge >= the_sample_size) {
            right_edge = the_sample_size - 1;
        }
    }
    SoundFXPlay(15);

    scroll_l = sample_l + ((sample_r - sample_l) * left_edge / the_sample_size);
    scroll_r = sample_l + ((sample_r - sample_l) * right_edge / the_sample_size);
    Compute_Sample_Editor_Graph();
}

/*
================
Sample_Editor_Trim_Area

Throws away everything outside the selection.
================
*/
void Sample_Editor_Trim_Area(void)
{
    if (the_sample_size == 0) {
        return;
    }
    if (sampling == 1) {
        return;
    }
    if (edit_start == edit_finish) {
        return;
    }
    se_changes_made = 1;
    SoundFXPlay(15);

    the_sample_size = edit_finish + 1 - edit_start;
    memcpy(the_sample, edit_start + the_sample, the_sample_size * 2);
    left_edge = 0;
    right_edge = the_sample_size - 1;

    zoomstack_count = 0;
    Sample_Editor_Zoom_Out();

    Compute_Sample_Editor_Graph();
    Sample_Editor_Select_All();
}

/*
================
Sample_Editor_Vol_Change

Changes the volume of the selection by adjust_perc percent, clipped at 30719.
================
*/
void Sample_Editor_Vol_Change(double adjust_perc)
{
    long i;
    double scale_ratio;
    double newval;

    if (the_sample_size == 0) {
        return;
    }
    if (sampling == 1) {
        return;
    }
    if (edit_start == edit_finish) {
        return;
    }
    se_changes_made = 1;
    SoundFXPlay(15);

    scale_ratio = adjust_perc / 100.0 + 1.0;

    for (i = edit_start; i <= edit_finish; i++) {
        newval = the_sample[i];
        newval *= scale_ratio;
        if (!(newval <= 30719.0)) {
            newval = 30719.0;
        }
        if (!(newval >= -30719.0)) {
            newval = -30719.0;
        }
        the_sample[i] = newval;
    }
    Compute_Sample_Editor_Graph();
}

/*
================
Sample_Editor_Down_Volume

Turns the selection down by 5%.
================
*/
void Sample_Editor_Down_Volume(void)
{
    Sample_Editor_Vol_Change(-5.0);
}

/*
================
Sample_Editor_Up_Volume

Turns the selection up by 5%.
================
*/
void Sample_Editor_Up_Volume(void)
{
    Sample_Editor_Vol_Change(5.0);
}

/*
================
Sample_Editor_Norm_Area

Scales the selection so that its loudest sample is at 30719.
================
*/
void Sample_Editor_Norm_Area(void)
{
    long i;
    double max;
    double scale_ratio;

    if (the_sample_size == 0) {
        return;
    }
    if (sampling == 1) {
        return;
    }
    if (edit_start == edit_finish) {
        return;
    }
    se_changes_made = 1;
    SoundFXPlay(15);

    max = 0.0;
    for (i = edit_start; i <= edit_finish; i++) {
        if (!(abs(the_sample[i]) <= max)) {
            max = abs(the_sample[i]);
        }
    }
    scale_ratio = 30719.0 / max;

    for (i = edit_start; i <= edit_finish; i++) {
        the_sample[i] = the_sample[i] * scale_ratio;
    }
    Compute_Sample_Editor_Graph();
}

/*
================
Sample_Editor_Reverse_Area

Turns the selection back to front.
================
*/
void Sample_Editor_Reverse_Area(void)
{
    long s;
    long t;
    short temp;

    if (the_sample_size == 0) {
        return;
    }
    if (sampling == 1) {
        return;
    }
    if (edit_start == edit_finish) {
        return;
    }
    se_changes_made = 1;
    SoundFXPlay(15);

    s = edit_finish + 1 - edit_start;
    for (t = 0; t < s / 2; t++) {
        temp = the_sample[edit_start + t];
        the_sample[edit_start + t] = the_sample[edit_finish - t];
        the_sample[edit_finish - t] = temp;
    }
    Compute_Sample_Editor_Graph();
}

/*
================
Sample_Editor_Mix_Samples

Adds the clipboard to the selection, from its start on.
================
*/
void Sample_Editor_Mix_Samples(void)
{
    long i;
    long j;
    int result;

    if (the_sample_size == 0) {
        return;
    }
    if (sampling == 1) {
        return;
    }
    if (!clipboard) {
        return;
    }
    se_changes_made = 1;
    SoundFXPlay(15);

    j = clipboard_size;
    if (j > the_sample_size) {
        j = the_sample_size;
    }
    for (i = 0; i < j; i++) {
        if (edit_finish < edit_start + i) {
            break;
        }

        result = the_sample[edit_start + i] + clipboard[i];
        if (result > 0x7FFF) {
            result = 0x7FFF;
        }
        if (result < -32767) {
            result = -32767;
        }
        the_sample[edit_start + i] = result;
    }

    Compute_Sample_Editor_Graph();
}

/*
================
Sample_Editor_Select_All

Selects the whole sample.
================
*/
void Sample_Editor_Select_All(void)
{
    Sample_Editor_Select(0, the_sample_size - 1);
    SoundFXPlay(15);
}

/*
================
Sample_Editor_Select

Selects from es to ef; a negative position is taken as 0.
================
*/
void Sample_Editor_Select(int es, int ef)
{
    if (es < 0) {
        es = 0;
    }
    if (ef < 0) {
        ef = 0;
    }
    edit_start = es;
    edit_finish = ef;
}

/*
================
Sample_Editor_Remove_DC

Moves the selection up or down so that its highest and lowest value are equally far from zero.
================
*/
void Sample_Editor_Remove_DC(void)
{
    long i;
    long dropby;
    long max;
    long min;

    if (the_sample_size == 0) {
        return;
    }
    if (sampling == 1) {
        return;
    }
    se_changes_made = 1;
    SoundFXPlay(15);

    max = -999999;
    min = 999999;
    for (i = edit_start; i <= edit_finish; i++) {
        if (the_sample[i] > max) {
            max = the_sample[i];
        }
        if (the_sample[i] < min) {
            min = the_sample[i];
        }
    }
    dropby = min + (max - min) / 2;

    for (i = edit_start; i <= edit_finish; i++) {
        the_sample[i] -= dropby;
    }
    Compute_Sample_Editor_Graph();
}

/*
================
Sample_Editor_Silence

Sets the selection to zero.
================
*/
void Sample_Editor_Silence(void)
{
    long i;

    if (the_sample_size == 0) {
        return;
    }
    if (sampling == 1) {
        return;
    }
    se_changes_made = 1;
    SoundFXPlay(15);

    for (i = edit_start; i <= edit_finish; i++) {
        the_sample[i] = 0;
    }
    Compute_Sample_Editor_Graph();
}

/*
================
Sample_Editor_Set_Loop

Puts the loop point at the start of the selection, rounded to a multiple of 28 samples (a block of sound memory).
================
*/
void Sample_Editor_Set_Loop(void)
{
    int d;

    if (the_sample_size == 0) {
        return;
    }
    if (sampling == 1) {
        return;
    }
    se_changes_made = 1;
    SoundFXPlay(15);

    d = edit_start % 28;
    if (d < 14) {
        loop_point = edit_start - d;
    } else {
        loop_point = edit_start + 28 - d;
    }
}

/*
================
Sample_Editor_Delete_Loop

Removes the loop point.
================
*/
void Sample_Editor_Delete_Loop(void)
{
    se_changes_made = 1;
    SoundFXPlay(15);
    loop_point = -1;
}

/*
================
Draw_Sample_Icons

Draws a button of the sample editor and, while the pointer is on it, sets the hint text.
================
*/
void Draw_Sample_Icons(MENU *menu, CELL *cell)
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

    if (cell->action == Sample_Editor_Cut_Area) {
        strcpy(the_hint[0], Translate(51));
    }
    if (cell->action == Sample_Editor_Copy_Area) {
        strcpy(the_hint[0], Translate(52));
    }
    if (cell->action == Sample_Editor_Paste_Area) {
        strcpy(the_hint[0], Translate(53));
    }
    if (cell->action == Sample_Editor_Zoom_In) {
        strcpy(the_hint[0], Translate(54));
    }
    if (cell->action == Sample_Editor_Zoom_Out) {
        strcpy(the_hint[0], Translate(55));
    }
    if (cell->action == Sample_Editor_Trim_Area) {
        strcpy(the_hint[0], Translate(56));
    }
    if (cell->action == Sample_Editor_Norm_Area) {
        strcpy(the_hint[0], Translate(57));
    }

    if (cell->action == Sample_Editor_Reverse_Area) {
        strcpy(the_hint[0], Translate(58));
    }
    if (cell->action == Sample_Editor_Mix_Samples) {
        strcpy(the_hint[0], Translate(59));
    }
    if (cell->action == Sample_Editor_Select_All) {
        strcpy(the_hint[0], Translate(60));
    }
    if (cell->action == Sample_Editor_Remove_DC) {
        strcpy(the_hint[0], Translate(61));
    }
    if (cell->action == Sample_Editor_Silence) {
        strcpy(the_hint[0], Translate(62));
    }
    if (cell->action == Sample_Editor_Set_Loop) {
        strcpy(the_hint[0], Translate(63));
    }
    if (cell->action == Sample_Editor_Delete_Loop) {
        strcpy(the_hint[0], Translate(64));
    }
    if (cell->action == Sample_Editor_BandPass) {
        strcpy(the_hint[0], Translate(125));
    }
    if (cell->action == Sample_Editor_HighPass) {
        strcpy(the_hint[0], Translate(126));
    }
    if (cell->action == Sample_Editor_LowPass) {
        strcpy(the_hint[0], Translate(127));
    }
    if (cell->action == Sample_Editor_Time_Stretch) {
        strcpy(the_hint[0], Translate(313));
    }
    if (cell->action == Sample_Editor_Down_Volume) {
        strcpy(the_hint[0], Translate(279));
    }
    if (cell->action == Sample_Editor_Up_Volume) {
        strcpy(the_hint[0], Translate(280));
    }
    if (cell->action == Do_USB) {
        if (cell->dataptr1 == (void *) 157) {
            strcpy(the_hint[0], Translate(363));
        }
        if (cell->dataptr1 == (void *) 158) {
            strcpy(the_hint[0], Translate(364));
        }
        if (cell->dataptr1 == (void *) 159) {
            strcpy(the_hint[0], Translate(365));
        }
    }
    if (cell->action == Sample_Editor_Ok) {
        strcpy(the_hint[0], Translate(40));
    }
    if (cell->action == Sample_Editor_Cancel) {
        strcpy(the_hint[0], Translate(41));
    }
}

/*
================
Compute_Sample_Editor_Positions

Places the waveform and the box of numbers in the track area of the screen.
================
*/
void Compute_Sample_Editor_Positions(void)
{
    int temp;

    stats_line_height = 11;
    stats_box_bottom = TRACK_TOP + TRACK_HEIGHT - 5;
    if (currSkin == 5) {
        stats_box_bottom -= 19;
    }
    if (currSkin == 3) {
        stats_box_bottom -= 9;
    }
    stats_box_top = stats_box_bottom - stats_line_height * 5;

    temp = (15 - (TRACK_WIDTH - 40) % 15) / 2;
    sample_l = TRACK_LEFT + 20 - temp;
    sample_r = TRACK_LEFT + TRACK_WIDTH - 20 + temp;
    sample_x = (sample_r - sample_l) / 15;
    temp = 2;
    sample_t = icony + 15;
    sample_b = stats_box_top - 15 + temp;
    sample_y = (sample_b - sample_t) / 4;
    sample_midy = sample_t + (sample_b - sample_t) / 2;
    sample_scale = 0x8000 / ((sample_b - sample_t) / 2);
}

/*
================
Draw_Sample_Editor_Grid

Draws the box and grid of the waveform, the scroll bar, the selection, the play position and the loop point.
================
*/
void Draw_Sample_Editor_Grid(void)
{
    int sl;
    int st;
    int sr;
    int sb;
    int d;
    int y;
    long edit1;
    long edit2;
    long x;
    long currx;

    FontColour(&mainfont, 128, 128, 128);
    RectPacketShaded(TRACK_LEFT << 4, (TRACK_TOP - 12) << 4, (TRACK_LEFT + TRACK_WIDTH) << 4, TRACK_TOP << 4, 20, 0, 0,
            0, 0, 0, 0, 127, 127);
    FontCentre(&mainfont, Translate(70), TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH, TRACK_TOP - 14, 50, 1.0f, 0);

    RectPacketShaded((sample_l - 2) << 4, (sample_t - 1) << 4, (sample_r + 2) << 4, (sample_b + 2) << 4, 20, 0, 0, 0,
            0, 0, 0, 25, 25);
    LinePacketShaded(sample_l << 4, sample_midy << 4, sample_r << 4, sample_midy << 4, 40, 150, 0, 0, 150, 0, 0, 25,
            25);

    for (y = sample_t; y <= sample_b; y += sample_y) {
        LinePacketShaded(sample_l << 4, y << 4, sample_r << 4, y << 4, 20, 63, 128, 32, 63, 128, 32, 25, 25);
    }
    for (x = sample_l; x <= sample_r; x += sample_x) {
        LinePacketShaded(x << 4, sample_t << 4, x << 4, sample_b << 4, 20, 63, 128, 32, 63, 128, 32, 25, 25);
    }

    scroll_t = sample_b + 3;
    scroll_b = sample_b + 8;
    RectPacketShaded(sample_l << 4, scroll_t << 4, sample_r << 4, scroll_b << 4, 29, 0, 0, 0, 0, 0, 0, 25, 25);
    sl = scroll_l;
    sr = scroll_r;
    st = scroll_t;
    sb = scroll_b;
    d = sr - sl;
    if (d < 10) {
        sl -= (10 - d) / 2;
        sr += (10 - d) / 2;
    }
    RectPacketShaded(sl << 4, st << 4, sr << 4, sb << 4, 30, 0, 150, 0, 0, 150, 0, 127, 127);

    if (the_sample_size > 0) {
        if (edit_start < left_edge) {
            edit1 = sample_l;
        } else if (edit_start > right_edge) {
            edit1 = sample_r;
        } else {
            edit1 = sample_l + (edit_start - left_edge) * (sample_r - sample_l + 1) / (right_edge - left_edge + 1);
        }
        if (edit_finish < left_edge) {
            edit2 = sample_l;
        } else if (edit_finish > right_edge) {
            edit2 = sample_r;
        } else {
            edit2 = sample_l + (edit_finish - left_edge) * (sample_r - sample_l + 1) / (right_edge - left_edge + 1);
        }
        RectPacketShaded(edit1 << 4, sample_t << 4, edit2 << 4, (sample_b + 1) << 4, 20, 200, 200, 200, 200, 200, 200,
                25, 25);
    }

    if (the_sample_size > 0 && curr_position >= left_edge && curr_position <= right_edge) {
        currx = sample_l + (curr_position - left_edge) * (sample_r - sample_l + 1) / (right_edge - left_edge + 1);
        LinePacketShaded(currx << 4, (sample_t + 2) << 4, (currx - 4) << 4, (sample_t - 1) << 4, 50, 255, 255, 0, 255,
                255, 0, 127, 127);
        LinePacketShaded(currx << 4, (sample_t + 2) << 4, (currx + 4) << 4, (sample_t - 1) << 4, 50, 255, 255, 0, 255,
                255, 0, 127, 127);
        LinePacketShaded(currx << 4, (sample_b - 2) << 4, (currx - 4) << 4, (sample_b + 1) << 4, 50, 255, 255, 0, 255,
                255, 0, 127, 127);
        LinePacketShaded(currx << 4, (sample_b - 2) << 4, (currx + 4) << 4, (sample_b + 1) << 4, 50, 255, 255, 0, 255,
                255, 0, 127, 127);
    }

    if (the_sample_size > 0 && loop_point >= left_edge && loop_point <= right_edge) {
        x = sample_l + (loop_point - left_edge) * (sample_r + 1 - sample_l) / (right_edge - left_edge + 1);
        LinePacketShaded((x - 1) << 4, sample_t << 4, (x - 1) << 4, sample_b << 4, 50, 140, 0, 0, 140, 0, 0, 63, 63);
        LinePacketShaded(x << 4, sample_t << 4, x << 4, sample_b << 4, 50, 180, 0, 0, 180, 0, 0, 127, 127);
        LinePacketShaded((x + 1) << 4, sample_t << 4, (x + 1) << 4, sample_b << 4, 50, 140, 0, 0, 140, 0, 0, 63, 63);
    }
}

/*
================
Draw_Sample_Editor_Line

Draws the waveform, with the selected part in another colour.
================
*/
void Draw_Sample_Editor_Line(void)
{
    int r;
    int g;
    int b;
    int edit1;
    int edit2;
    int x;
    int ymin;
    int ymax;
    int lastymin;
    int lastymax;
    int offset;

    if (the_sample_size < 2) {
        return;
    }
    if (usb_button->dataptr1 == (void *) 158) {
        return;
    }

    if (edit_start < left_edge) {
        edit1 = sample_l;
    } else if (edit_start > right_edge) {
        edit1 = sample_r;
    } else {
        edit1 = sample_l + ((edit_start - left_edge) * (sample_r - sample_l + 1) / (right_edge - left_edge + 1));
    }
    if (edit_finish < left_edge) {
        edit2 = sample_l;
    } else if (edit_finish > right_edge) {
        edit2 = sample_r;
    } else {
        edit2 = sample_l + ((edit_finish - left_edge) * (sample_r - sample_l + 1) / (right_edge - left_edge + 1));
    }
    if (edit1 > edit2) {
        x = edit1;
        edit1 = edit2;
        edit2 = x;
    }

    offset = left_edge * arraysize / the_sample_size;

    for (x = sample_l; x <= sample_r; x++) {
        if (x >= edit1 && x <= edit2) {
            r = 219;
            g = 0;
            b = 255;
        } else {
            r = 0;
            g = 215;
            b = 0;
        }
        ymin = sample_midy - min_array[x - sample_l + offset];
        ymax = sample_midy - max_array[x - sample_l + offset];

        LinePacketShaded(x << 4, ymin << 4, x << 4, ymax << 4, 35, r, g, b, r, g, b, 127, 127);

        if (x > sample_l) {
            LinePacketShaded(x << 4, ymin << 4, (x - 1) << 4, lastymax << 4, 35, r, g, b, r, g, b, 127, 127);
        }
        lastymin = ymin;
        lastymax = ymax;
    }
}

/*
================
Draw_Sample_Editor_Stats

Writes the position, selection, view, loop point and length of the sample under the waveform.
================
*/
void Draw_Sample_Editor_Stats(void)
{
    int thisy;
    int fwidth = 8;
    int r;
    int g;
    int b;
    int stats_x;
    int stats_x2;
    char s[80];

    if (currSkin == 0) {
        r = 0;
        g = 0;
        b = 0;
    }
    if (currSkin == 1) {
        r = 0;
        g = 0;
        b = 0;
    }
    if (currSkin == 2) {
        r = 128;
        g = 128;
        b = 128;
    }
    if (currSkin == 3) {
        r = 128;
        g = 128;
        b = 128;
    }
    if (currSkin == 4) {
        r = 128;
        g = 128;
        b = 128;
    }
    if (currSkin == 5) {
        r = 0;
        g = 0;
        b = 0;
    }
    if (currSkin == 6) {
        r = 128;
        g = 128;
        b = 128;
    }
    if (currSkin == 7) {
        r = 128;
        g = 128;
        b = 128;
    }
    if (currSkin == 8) {
        r = 128;
        g = 128;
        b = 128;
    }
    if (currSkin == 9) {
        r = 0;
        g = 0;
        b = 0;
    }
    FontColour(&mainfont, r, g, b);

    stats_x = TRACK_LEFT + 8;
    if (currSkin == 6) {
        stats_x = sample_l + 25;
    }
    stats_x2 = TRACK_LEFT + TRACK_WIDTH - 8;

    RectPacketShaded((stats_x - 1) << 4, stats_box_top << 4, (stats_x2 + 1) << 4, stats_box_bottom << 4, 20, 0, 0, 0,
            0, 0, 0, 25, 25);

    curr_position = edit_start;
    if (edit_finish < curr_position) {
        curr_position = edit_finish;
    }
    thisy = stats_box_top - 2;
    FontDraw(&mainfont, Translate(45), stats_x, thisy, 25, 1.0f, 0);
    sprintf(s, "%06ld", curr_position + 1);
    FontRJustify(&mainfont, s, stats_x2, thisy, 25, 1.0f, fwidth);

    thisy += stats_line_height;
    FontDraw(&mainfont, Translate(46), stats_x, thisy, 25, 1.0f, 0);
    sprintf(s, "%06ld-%06ld", edit_start + 1, edit_finish + 1);
    FontRJustify(&mainfont, s, stats_x2, thisy, 25, 1.0f, fwidth);

    thisy += stats_line_height;
    FontDraw(&mainfont, Translate(50), stats_x, thisy, 25, 1.0f, 0);
    sprintf(s, "%06ld-%06ld", left_edge + 1, right_edge + 1);
    FontRJustify(&mainfont, s, stats_x2, thisy, 25, 1.0f, fwidth);

    thisy += stats_line_height;
    FontDraw(&mainfont, Translate(48), stats_x, thisy, 25, 1.0f, 0);
    if (loop_point >= 0) {
        sprintf(s, "%06ld", loop_point);
    } else {
        sprintf(s, Translate(80));
    }
    FontRJustify(&mainfont, s, stats_x2, thisy, 25, 1.0f, fwidth);

    thisy += stats_line_height;
    FontDraw(&mainfont, Translate(49), stats_x, thisy, 25, 1.0f, 0);
    sprintf(s, "%06ld", the_sample_size);
    FontRJustify(&mainfont, s, stats_x2, thisy, 25, 1.0f, fwidth);
}

/*
================
GetNearestEnd

Returns the end of the selection that is nearer to the pointer.
================
*/
long *GetNearestEnd(void)
{
    int startdiff;
    int finishdiff;
    int thisx;

    thisx = left_edge + (pointer.posx - sample_l) * (right_edge - left_edge + 1) / (sample_r - sample_l + 1);
    startdiff = abs(edit_start - thisx);
    finishdiff = abs(edit_finish - thisx);

    if (startdiff < finishdiff) {
        return &edit_start;
    } else {
        return &edit_finish;
    }
}

/*
================
sample_editor_loop

One frame of the sample editor: the menu, the drawing, playing, selecting with the pointer and scrolling.
================
*/
void sample_editor_loop(void)
{
    long t;
    int diff;
    char oldfocus;

    if (loop_point >= the_sample_size) {
        loop_point = 0;
    }
    if (sampling == 1) {
        Compute_Sample_Editor_Graph();
    }
    if (ss_vb_update.song_position == 1000) {    // guess: the sound processor's sign that the recording is over
        Do_USB_Function(3);
    }
    SetScissor(0, 0, 640, 240);

    oldfocus = samplemenu->focus;
    if (doselection) {
        samplemenu->focus = 0;
    }
    if (message.message_up == 1) {
        samplemenu->focus = 0;
    }
    process_menu(samplemenu, 1, &paddata);
    if (gamemode != sample_editor_loop) {
        return;
    }
    samplemenu->focus = oldfocus;

    Draw_Screen();
    pad_icons(TRACK_LEFT, TRACK_TOP, TRACK_WIDTH);
    if (icony > TRACK_TOP) {
        pad_icons(TRACK_LEFT, icony, TRACK_WIDTH);
    }
    Draw_Sample_Editor_Grid();
    Draw_Sample_Editor_Line();
    Draw_Sample_Editor_Stats();
    Draw_Track_Border();
    update_pointer();

    if (message.message_up == 1) {
        return;
    }

    if (timestretch) {
        return;
    }

    if (paddata.OFFPADstart && attached == 0) {
        if (playing_sample == 0) {
            Sample_Editor_Play();
        } else if (playing_sample == 1) {
            stop_the_sample_playing();
        }
    }

    if (playing_sample == 1) {
        float x;
        long v;

        if (edit_start == edit_finish) {
            v = ss_vb_update.sample_position / 2;

            if (ss_vb_update.sample_position < 0) {
                stop_the_sample_playing();
            } else if (v >= left_edge && v <= right_edge) {
                x = sample_l + (sample_r - sample_l) * (v - left_edge) / (right_edge - left_edge);
                LinePacketShaded((int) x << 4, sample_t << 4, (int) x << 4, sample_b << 4, 100, 255, 255, 0, 255, 255,
                        0, 128, 128);
            }
        } else {
            v = ss_vb_update.sample_position / 2;
            v += edit_start;

            if (ss_vb_update.sample_position < 0) {
                stop_the_sample_playing();
            } else if (v >= left_edge && v <= right_edge && v >= edit_start && v <= edit_finish) {
                x = sample_l + (sample_r - sample_l) * (v - left_edge) / (right_edge - left_edge);
                LinePacketShaded((int) x << 4, sample_t << 4, (int) x << 4, sample_b << 4, 100, 255, 255, 0, 255, 255,
                        0, 128, 128);
            }
        }
    }
    if (samplemenu->focus == 0) {
        return;
    }

    if (paddata.JOYRb == 0) {
        doselection = 0;
        doscroll = 0;
    }

    if (paddata.JOYRb == 0 && paddata.PADLleft == 0 && paddata.PADLright == 0 && edit_start > edit_finish) {
        t = edit_start;
        edit_start = edit_finish;
        edit_finish = t;
    }

    if (pointer.posx >= sample_l && pointer.posx <= sample_r && pointer.posy >= sample_t && pointer.posy <= sample_b) {
        if (paddata.ONJOYRb) {
            edit_start = left_edge + (pointer.posx - sample_l) * (right_edge - left_edge + 1) / (sample_r - sample_l
                    + 1);
            if (edit_start < left_edge) {
                edit_start = left_edge;
            }
            if (edit_start > right_edge) {
                edit_start = right_edge;
            }
            edit_finish = edit_start;
            doselection = 1;
        }

        if (paddata.PADLleft) {
            update_pointer_pos(pointer.posx - 1.0f, pointer.posy);
        } else if (paddata.PADLright) {
            update_pointer_pos(pointer.posx + 1.0f, pointer.posy);
        }

        if (paddata.PADLleft || paddata.PADLright) {
            nearest_end = GetNearestEnd();
            *nearest_end = left_edge + (pointer.posx - sample_l) * (right_edge - left_edge + 1) / (sample_r - sample_l
                    + 1);
            if (*nearest_end < left_edge) {
                *nearest_end = left_edge;
            }
            if (*nearest_end > right_edge) {
                *nearest_end = right_edge;
            }
        }

        check_gravity_against_pointer(pointer.posx, pointer.posy, 0, 0);
    }

    if (doselection) {
        edit_finish = left_edge + (pointer.posx - sample_l) * (right_edge - left_edge + 1) / (sample_r - sample_l + 1);
        if (edit_finish < left_edge) {
            edit_finish = left_edge;
        }
        if (edit_finish > right_edge) {
            edit_finish = right_edge;
        }
    }

    if (pointer.posx >= scroll_l && pointer.posx <= scroll_r && pointer.posy >= scroll_t && pointer.posy <= scroll_b) {
        if (paddata.JOYRb == 0) {
            check_gravity_against_pointer(scroll_l, scroll_t, scroll_r - scroll_l, scroll_b - scroll_t);
        }

        if (paddata.ONJOYRb) {
            original_scroll_l = scroll_l;
            original_scroll_r = scroll_r;
            original_posx = pointer.posx;
            doscroll = 1;
        }
    }

    if (doscroll) {
        scroll_l = original_scroll_l + pointer.posx - original_posx;
        scroll_r = original_scroll_r + pointer.posx - original_posx;
        if (scroll_l < sample_l) {
            diff = sample_l - scroll_l;
            scroll_l += diff;
            scroll_r += diff;
        } else if (scroll_r > sample_r) {
            diff = scroll_r - sample_r;
            scroll_l -= diff;
            scroll_r -= diff;
        }
        left_edge = (scroll_l - sample_l) * (the_sample_size - 1) / (sample_r - sample_l);
        right_edge = (scroll_r - sample_l) * (the_sample_size - 1) / (sample_r - sample_l);
    }
}

/*
================
create_sample_menu

Makes the menu with the buttons of the sample editor.
================
*/
void create_sample_menu(void)
{
    if (samplemenu) {
        menu_finish(samplemenu);
    }
    samplemenu = create_menu("Sample Editor Menu", 1, 1, 1, 0, 0, Null_fnc, Sample_Editor_Cut_Area,
            Sample_Editor_Cancel, Sample_Editor_Ok, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc,
            Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, 0, 0, 0, 640, 0, 256, 0, 0, 0);

    samplemenu->min_mvy = 0;
    samplemenu->max_mvy = 0;
    samplemenu->min_mvx = 0;
    samplemenu->max_mvx = 0;

    iconx = TRACK_LEFT;
    icony = TRACK_TOP;
    addcell(samplemenu, Sample_Editor_Cut_Area, 0, 24, 12, iconx, icony, (void *) 53, NULL, 4, Draw_Sample_Icons, NULL,
            NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    update_icon_pos(&iconx, &icony);
    addcell(samplemenu, Sample_Editor_Copy_Area, 0, 24, 12, iconx, icony, (void *) 52, NULL, 4, Draw_Sample_Icons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    update_icon_pos(&iconx, &icony);
    addcell(samplemenu, Sample_Editor_Paste_Area, 0, 24, 12, iconx, icony, (void *) 83, NULL, 4, Draw_Sample_Icons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    update_icon_pos(&iconx, &icony);
    addcell(samplemenu, Sample_Editor_Zoom_In, 0, 24, 12, iconx, icony, (void *) 112, NULL, 4, Draw_Sample_Icons, NULL,
            NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    update_icon_pos(&iconx, &icony);
    addcell(samplemenu, Sample_Editor_Zoom_Out, 0, 24, 12, iconx, icony, (void *) 113, NULL, 4, Draw_Sample_Icons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    update_icon_pos(&iconx, &icony);
    addcell(samplemenu, Sample_Editor_Trim_Area, 0, 24, 12, iconx, icony, (void *) 99, NULL, 4, Draw_Sample_Icons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    update_icon_pos(&iconx, &icony);
    addcell(samplemenu, Sample_Editor_Norm_Area, 0, 24, 12, iconx, icony, (void *) 77, NULL, 4, Draw_Sample_Icons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    update_icon_pos(&iconx, &icony);
    addcell(samplemenu, Sample_Editor_Reverse_Area, 0, 24, 12, iconx, icony, (void *) 88, NULL, 4, Draw_Sample_Icons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    update_icon_pos(&iconx, &icony);
    addcell(samplemenu, Sample_Editor_Mix_Samples, 0, 24, 12, iconx, icony, (void *) 76, NULL, 4, Draw_Sample_Icons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    update_icon_pos(&iconx, &icony);
    addcell(samplemenu, Sample_Editor_Select_All, 0, 24, 12, iconx, icony, (void *) 40, NULL, 4, Draw_Sample_Icons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    update_icon_pos(&iconx, &icony);
    addcell(samplemenu, Sample_Editor_Remove_DC, 0, 24, 12, iconx, icony, (void *) 54, NULL, 4, Draw_Sample_Icons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    update_icon_pos(&iconx, &icony);
    addcell(samplemenu, Sample_Editor_Silence, 0, 24, 12, iconx, icony, (void *) 93, NULL, 4, Draw_Sample_Icons, NULL,
            NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    update_icon_pos(&iconx, &icony);
    addcell(samplemenu, Sample_Editor_Set_Loop, 0, 24, 12, iconx, icony, (void *) 92, NULL, 4, Draw_Sample_Icons, NULL,
            NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    update_icon_pos(&iconx, &icony);
    addcell(samplemenu, Sample_Editor_Delete_Loop, 0, 24, 12, iconx, icony, (void *) 58, NULL, 4, Draw_Sample_Icons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    update_icon_pos(&iconx, &icony);
    addcell(samplemenu, Sample_Editor_LowPass, 0, 24, 12, iconx, icony, (void *) 74, NULL, 4, Draw_Sample_Icons, NULL,
            NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    update_icon_pos(&iconx, &icony);
    addcell(samplemenu, Sample_Editor_BandPass, 0, 24, 12, iconx, icony, (void *) 42, NULL, 4, Draw_Sample_Icons, NULL,
            NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    update_icon_pos(&iconx, &icony);
    addcell(samplemenu, Sample_Editor_HighPass, 0, 24, 12, iconx, icony, (void *) 69, NULL, 4, Draw_Sample_Icons, NULL,
            NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    update_icon_pos(&iconx, &icony);
    addcell(samplemenu, Sample_Editor_Time_Stretch, 0, 24, 12, iconx, icony, (void *) 95, NULL, 4, Draw_Sample_Icons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    update_icon_pos(&iconx, &icony);
    addcell(samplemenu, Sample_Editor_Down_Volume, 0, 24, 12, iconx, icony, (void *) 101, NULL, 4, Draw_Sample_Icons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    update_icon_pos(&iconx, &icony);
    addcell(samplemenu, Sample_Editor_Up_Volume, 0, 24, 12, iconx, icony, (void *) 110, NULL, 4, Draw_Sample_Icons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    update_icon_pos(&iconx, &icony);
    usb_button = addcell(samplemenu, Do_USB, 0, 24, 12, iconx, icony, (void *) 157, NULL, 4, Draw_Sample_Icons, NULL,
            NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    update_icon_pos(&iconx, &icony);
    jumpto = addcell(samplemenu, Sample_Editor_Cancel, 0, 24, 12, iconx, icony, (void *) 46, NULL, 4,
            Draw_Sample_Icons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    update_icon_pos(&iconx, &icony);
    addcell(samplemenu, Sample_Editor_Ok, 0, 24, 12, iconx, icony, (void *) 82, NULL, 4, Draw_Sample_Icons, NULL, NULL,
            NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
}

/*
================
sample_editor

Opens the sample editor on the instrument under the pointer, or empty.
================
*/
void sample_editor(void)
{
    int the_size;
    short *the_data;

    the_sample = memalign(64, 2097152);
    if (!the_sample) {
        SoundFXPlay(17);
        update_pointer_pos(riff_edit_orig_posx, riff_edit_orig_posy);
        return;
    }

    the_sample_size = 0;
    loop_point = -1;
    the_data = NULL;
    left_edge = 0;
    right_edge = 0;
    sampling = 0;
    attached = 0;

    if (over_inst) {
        the_data = SS_comms_get_sample(over_inst->inst_nr, &the_size);
        if (!the_data) {
            free(the_sample);
            SoundFXPlay(17);
            update_pointer_pos(riff_edit_orig_posx, riff_edit_orig_posy);
            return;
        }

        the_sample_size = the_size / 2;

        if (SS_loop_change == 0xFFFFFFFF) {
            loop_point = -1;
        } else {
            loop_point = CalcPCMSize(SS_loop_change) / 2;
        }

        if (the_sample_size > 0x100000) {
            free(the_data);
            free(the_sample);
            SoundFXPlay(17);
            update_pointer_pos(riff_edit_orig_posx, riff_edit_orig_posy);
            return;
        }

        memcpy(the_sample, the_data, the_sample_size * 2);
        free(the_data);
        left_edge = 0;
        right_edge = the_sample_size - 1;
    }

    create_sample_menu();

    doselection = 0;
    doscroll = 0;
    Compute_Sample_Editor_Positions();
    scroll_l = sample_l;
    scroll_r = sample_r;
    Compute_Sample_Editor_Graph();
    Sample_Editor_Select(0, the_sample_size - 1);
    zoomstack_count = 0;
    timestretch = 0;

    sampoldmode = gamemode;
    sampoldfreeze_x = freeze_x;
    gamemode = sample_editor_loop;
    freeze_x = 0;

    se_changes_made = 0;

    if (jumpto) {
        update_pointer_pos(jumpto->x + (jumpto->w / 2), jumpto->y + (jumpto->h / 2));
    }
}
