// envelope.c -- the envelope editor: volume, pitch and pan curves of notes and of a riff, with presets

#include "common.h"

int move_point = 0;
int fine_tune = 0;
int selected_preset = -1;
int envelope_changed = 0;
MENU *envelopemenu = NULL;
MENU *presetmenu = NULL;
void (*envoldmode)() = NULL;
int envelope_type;
int envelope_undo_available;
int envelope_riff_nr;
int riff_envelope_yn;
SS_NOTE the_note;
ENV_STRUCTURE env_current;
ENV_STRUCTURE env_previous;
ENV_STRUCTURE env_temp;
ENV_STRUCTURE env_orig;
int all_value[256];             // x of each point of the composite line
int composite_y[256];           // and its height
int y_axis_offset;
int sample_size;
int note_volume_scale;
int previewed;
CELL *loop_icon;
void (*preset_fn[20])();
int min_move_x;
int max_move_x;
int grid_t;
int grid_b;
int grid_l;
int grid_r;
int layer_t;
int layer_b;
int preset_l;
int preset_r;
int preset_t;
int preset_b;
int nr_presets;
char preset[30][30];
int list_offset;
int list_offset_incr;
int top_of_list;
int stop_scroll_down;
int oldfreeze_x;

/*
================
envelope_add_undo

Keeps the envelope as it is for the undo, before a change, and marks it as changed
================
*/
void envelope_add_undo(void)
{
    memcpy(&env_previous, &env_current, sizeof(env_previous));
    envelope_undo_available = 1;
    envelope_changed = 1;
    SoundFXPlay(15);
}

/*
================
swap_envelope_buffers

Undo and redo: exchanges the envelope with the one kept
================
*/
void swap_envelope_buffers(void)
{
    memcpy(&env_temp, &env_current, sizeof(env_temp));
    memcpy(&env_current, &env_previous, sizeof(env_current));
    memcpy(&env_previous, &env_temp, sizeof(env_previous));
    if (envelope_undo_available == 1) {
        envelope_undo_available = 2;
    } else {
        envelope_undo_available = 1;
    }
}

/*
================
Toggle_Looping

Switches looping on or off for all six layers and changes the picture of the icon
================
*/
void Toggle_Looping(void)
{
    int i;
    u_char newloop;

    if (move_point) {
        return;
    }
    if (fine_tune) {
        return;
    }
    memcpy(&env_previous, &env_current, sizeof(env_previous));
    SoundFXPlay(15);

    newloop = env_current.looping[0] == 0;
    for (i = 0; i < 6; i++) {
        env_current.looping[i] = newloop;
    }
    if (loop_icon) {
        if (newloop) {
            loop_icon->dataptr1 = (void *) 90;
        } else {
            loop_icon->dataptr1 = (void *) 57;
        }
    }
}

/*
================
Flat_Envelope

Gives every point of the layer that may move up and down the height of the selected point
================
*/
void Flat_Envelope(void)
{
    int flat_y;
    int i;

    if (move_point) {
        return;
    }
    if (fine_tune) {
        return;
    }
    envelope_add_undo();
    flat_y = env_current.env_point[env_current.selected_layer][env_current.selected_point].y;
    for (i = 0; i < env_current.nr_env_points[env_current.selected_layer]; i++) {
        if (env_current.env_point[env_current.selected_layer][i].allow_y_move == 0) {
            continue;
        }
        env_current.env_point[env_current.selected_layer][i].y = flat_y;
    }
}

/*
================
IncreaseY

Next larger pitch range, for all layers. Pitch envelopes only
================
*/
void IncreaseY(void)
{
    int i;
    int v;

    if (move_point) {
        return;
    }
    if (fine_tune) {
        return;
    }
    if (envelope_type != 1) {
        return;
    }
    switch (env_current.high_value[0]) {
    case 9216:
        v = 9216;
        break;
    case 7680:
        v = 9216;
        break;
    case 6144:
        v = 7680;
        break;
    case 4608:
        v = 6144;
        break;
    case 3072:
        v = 4608;
        break;
    case 1536:
        v = 3072;
        break;
    case 1408:
        v = 1536;
        break;
    case 1280:
        v = 1408;
        break;
    case 1152:
        v = 1280;
        break;
    case 1024:
        v = 1152;
        break;
    case 896:
        v = 1024;
        break;
    case 768:
        v = 896;
        break;
    case 640:
        v = 768;
        break;
    case 512:
        v = 640;
        break;
    case 384:
        v = 512;
        break;
    case 256:
        v = 384;
        break;
    case 128:
        v = 256;
        break;
    case 64:
        v = 128;
        break;
    case 32:
        v = 64;
        break;
    case 16:
        v = 32;
        break;
    default:
        return;
    }
    envelope_add_undo();
    for (i = 0; i < 6; i++) {
        env_current.high_value[i] = v;
        env_current.low_value[i] = -env_current.high_value[i];
    }
}

/*
================
DecreaseY

Next smaller pitch range, for all layers. Pitch envelopes only
================
*/
void DecreaseY(void)
{
    int i;
    int v;

    if (move_point) {
        return;
    }
    if (fine_tune) {
        return;
    }
    if (envelope_type != 1) {
        return;
    }
    switch (env_current.high_value[0]) {
    case 9216:
        v = 7680;
        break;
    case 7680:
        v = 6144;
        break;
    case 6144:
        v = 4608;
        break;
    case 4608:
        v = 3072;
        break;
    case 3072:
        v = 1536;
        break;
    case 1536:
        v = 1408;
        break;
    case 1408:
        v = 1280;
        break;
    case 1280:
        v = 1152;
        break;
    case 1152:
        v = 1024;
        break;
    case 1024:
        v = 896;
        break;
    case 896:
        v = 768;
        break;
    case 768:
        v = 640;
        break;
    case 640:
        v = 512;
        break;
    case 512:
        v = 384;
        break;
    case 384:
        v = 256;
        break;
    case 256:
        v = 128;
        break;
    case 128:
        v = 64;
        break;
    case 64:
        v = 32;
        break;
    case 32:
        v = 16;
        break;
    case 16:
        v = 16;
        break;
    default:
        return;
    }
    envelope_add_undo();
    for (i = 0; i < 6; i++) {
        env_current.high_value[i] = v;
        env_current.low_value[i] = -env_current.high_value[i];
    }
}

/*
================
IncreaseX

Makes the envelope twice as long, for all layers
================
*/
void IncreaseX(void)
{
    int i;
    int c;

    if (move_point) {
        return;
    }
    if (fine_tune) {
        return;
    }
    envelope_add_undo();

    switch (env_current.calls[0]) {
    case 6400:
        c = 6400;
        break;
    case 3200:
        c = 6400;
        break;
    case 1600:
        c = 3200;
        break;
    case 800:
        c = 1600;
        break;
    case 400:
        c = 800;
        break;
    case 200:
        c = 400;
        break;
    case 100:
        c = 200;
        break;
    case 50:
        c = 100;
        break;
    case 25:
        c = 50;
        break;
    case 13:
        c = 25;
        break;
    default:
        return;
    }
    for (i = 0; i < 6; i++) {
        env_current.calls[i] = c;
    }
}

/*
================
DecreaseX

Makes the envelope half as long, for all layers
================
*/
void DecreaseX(void)
{
    int i;
    int c;

    if (move_point) {
        return;
    }
    if (fine_tune) {
        return;
    }
    envelope_add_undo();

    switch (env_current.calls[0]) {
    case 6400:
        c = 3200;
        break;
    case 3200:
        c = 1600;
        break;
    case 1600:
        c = 800;
        break;
    case 800:
        c = 400;
        break;
    case 400:
        c = 200;
        break;
    case 200:
        c = 100;
        break;
    case 100:
        c = 50;
        break;
    case 50:
        c = 25;
        break;
    case 25:
        c = 13;
        break;
    case 13:
        c = 13;
        break;
    default:
        return;
    }
    for (i = 0; i < 6; i++) {
        env_current.calls[i] = c;
    }
}

/*
================
Preset_Cancel

Leaves the preset list without a choice
================
*/
void Preset_Cancel(void)
{
    SoundFXPlay(17);
    gamemode = envelope_loop;
}

/*
================
Get_Preset

Opens the preset list
================
*/
void Get_Preset(void)
{
    if (move_point) {
        return;
    }
    if (fine_tune) {
        return;
    }
    SoundFXPlay(15);

    gamemode = preset_loop;
}

/*
================
Add_Point

Adds a point to the layer, halfway between the selected point and the next one. After the last point it
goes before it. A layer has at most 32 points
================
*/
void Add_Point(void)
{
    int after;
    int avx;
    int avy;
    int i;

    if (move_point) {
        return;
    }
    if (fine_tune) {
        return;
    }

    if (env_current.nr_env_points[env_current.selected_layer] == 32) {
        return;
    }
    envelope_add_undo();

    after = env_current.selected_point;
    if (after == env_current.nr_env_points[env_current.selected_layer] - 1) {
        after--;
    }

    for (i = env_current.nr_env_points[env_current.selected_layer]; i > after; i--) {
        memcpy(&env_current.env_point[env_current.selected_layer][i],
                &env_current.env_point[env_current.selected_layer][i - 1],
                sizeof(env_current.env_point[env_current.selected_layer][i]));
    }

    avx = (env_current.env_point[env_current.selected_layer][after].x
            + env_current.env_point[env_current.selected_layer][after + 2].x) / 2;
    avy = (env_current.env_point[env_current.selected_layer][after].y
            + env_current.env_point[env_current.selected_layer][after + 2].y) / 2;

    env_current.env_point[env_current.selected_layer][after + 1].x = avx;
    env_current.env_point[env_current.selected_layer][after + 1].y = avy;
    env_current.env_point[env_current.selected_layer][after + 1].allow_del = 1;
    env_current.env_point[env_current.selected_layer][after + 1].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][after + 1].allow_y_move = 1;

    env_current.nr_env_points[env_current.selected_layer]++;
}

/*
================
Delete_Point

Takes the selected point out of the layer, if it may be deleted
================
*/
void Delete_Point(void)
{
    int i;

    if (move_point) {
        return;
    }
    if (fine_tune) {
        return;
    }
    if (env_current.env_point[env_current.selected_layer][env_current.selected_point].allow_del == 0) {
        return;
    }
    envelope_add_undo();

    move_point = 0;
    fine_tune = 0;

    env_current.nr_env_points[env_current.selected_layer]--;
    for (i = 0; i < env_current.nr_env_points[env_current.selected_layer]; i++) {
        if (i >= env_current.selected_point) {
            memcpy(&env_current.env_point[env_current.selected_layer][i],
                    &env_current.env_point[env_current.selected_layer][i + 1],
                    sizeof(env_current.env_point[env_current.selected_layer][i]));
        }
    }
    if (env_current.selected_point == env_current.nr_env_points[env_current.selected_layer]) {
        env_current.selected_point = 0;
    }
}

/*
================
default_envelope

Says if a layer other than the first is still the flat line of two points that it starts as
================
*/
int default_envelope(int layer)
{
    if (layer == 0) {
        return 0;
    }
    if (env_current.nr_env_points[layer] == 2 && env_current.env_point[layer][0].x == 0
            && env_current.env_point[layer][0].y == y_axis_offset && env_current.env_point[layer][1].x == 255
            && env_current.env_point[layer][1].y == y_axis_offset) {
        return 1;
    }
    return 0;
}

/*
================
update_note_envelopes

Gives a note what was drawn in the editor, and stores the number of the changed note in it. For several notes
the composite curve is read at the note's place between the first and the last of them
================
*/
void update_note_envelopes(NOTES *note_ptr, int note_start)
{
    int i;
    int j;
    int new_note_nr;
    int timeperc;
    int valueperc;
    int vsize;

    if (envelope_type == 101 || envelope_type == 102) {
        SS_get_note_structure(note_ptr->note_nr, (int) &the_note);

        timeperc = (note_start - multi_note_orig_note) * 255 / (multi_note_end_note - multi_note_orig_note + 1);
        valueperc = composite_y[timeperc / 2] * 100 / 255;

        if (envelope_type == 101) {
            if (valueperc <= 0) {
                the_note.volume = 0;
            } else if (valueperc >= 100) {
                the_note.volume = 0x1000;
            } else {
                the_note.volume = valueperc * note_volume_scale;
            }
        } else {
            vsize = SS_get_sample_vag_size(note_ptr->instrument->inst_nr);
            sample_size = CalcPCMSize(vsize) / 2;
            the_note.sample_offset = sample_size * valueperc / 100;
            the_note.sample_offset -= the_note.sample_offset % 28;
            the_note.sample_offset = CalcVAGSize(the_note.sample_offset);

            if (the_note.sample_offset > vsize - 48) {
                the_note.sample_offset = vsize - 48;
                if (the_note.sample_offset < 0) {
                    the_note.sample_offset = 0;
                }
            }
        }

        new_note_nr = SS_set_note_structure(note_ptr->note_nr, (int) &the_note, note_start);
        note_ptr->note_nr = new_note_nr;
    } else if (envelope_type == 103) {
        timeperc = (note_start - multi_note_orig_note) * 255 / (multi_note_end_note - multi_note_orig_note + 1);
        valueperc = composite_y[timeperc / 2];

        SS_get_envelope(note_ptr->note_nr, 2, (int) SS_envelope_comms);

        SS_envelope_comms[0].nrpoints = 2;
        SS_envelope_comms[0].points[0].offset = 0;
        SS_envelope_comms[0].points[0].value = (composite_y[timeperc / 2] - y_axis_offset)
                * (SS_envelope_comms[0].HighValue - SS_envelope_comms[0].LowValue) / 255;
        SS_envelope_comms[0].points[1].offset = SS_envelope_comms[0].NrCalls;
        SS_envelope_comms[0].points[1].value = (composite_y[timeperc / 2] - y_axis_offset)
                * (SS_envelope_comms[0].HighValue - SS_envelope_comms[0].LowValue) / 255;

        for (j = 1; j < 6; j++) {
            SS_envelope_comms[j].nrpoints = 0;
        }
        new_note_nr = SS_update_envelope(note_ptr->note_nr, 2, note_start);
        note_ptr->note_nr = new_note_nr;
    } else {
        SS_get_envelope(note_ptr->note_nr, envelope_type, (int) SS_envelope_comms);
        for (j = 0; j < 6; j++) {
            if (default_envelope(j)) {
                SS_envelope_comms[j].nrpoints = 0;
            } else {
                SS_envelope_comms[j].nrpoints = env_current.nr_env_points[j];
                SS_envelope_comms[j].HighValue = env_current.high_value[j];
                SS_envelope_comms[j].LowValue = env_current.low_value[j];
                SS_envelope_comms[j].NrCalls = env_current.calls[j];
                SS_envelope_comms[j].loop = env_current.looping[j];
                for (i = 0; i < SS_envelope_comms[j].nrpoints; i++) {
                    SS_envelope_comms[j].points[i].offset = env_current.env_point[j][i].x
                            * SS_envelope_comms[j].NrCalls / 255;
                    SS_envelope_comms[j].points[i].value = (env_current.env_point[j][i].y - y_axis_offset)
                            * (SS_envelope_comms[j].HighValue - SS_envelope_comms[j].LowValue) / 255;
                }
            }
        }

        new_note_nr = SS_update_envelope(note_ptr->note_nr, envelope_type, note_start);
        note_ptr->note_nr = new_note_nr;
    }
}

/*
================
Envelope_Ok

Stores the envelope in the riff, the note or the selected notes, and goes back to where the editor was opened
================
*/
void Envelope_Ok(void)
{
    int i;

    paddata.ONJOYRb = 0;

    SS_stop_preview_riff();
    SS_stop_song();

    SoundFXPlay(16);

    clear_undo_buffers(0, 1);

    if (riff_envelope_yn == 0) {
        if (!over_note) {
            for (i = 0; i < multi_note_count; i++) {
                update_note_envelopes(multi_note[i].orig_note, multi_note[i].orig_note_start);
            }
        } else {
            update_note_envelopes(over_note, over_note_start);
            SS_set_default_note(over_note->note_nr);
        }
    } else {
        SS_envelope_comms[0].nrpoints = env_current.nr_env_points[0];
        SS_envelope_comms[0].loop = env_current.looping[0];
        for (i = 0; i < env_current.nr_env_points[0]; i++) {
            SS_envelope_comms[0].points[i].offset = env_current.env_point[0][i].x * 1000 / 255;
            SS_envelope_comms[0].points[i].value = (env_current.env_point[0][i].y - y_axis_offset)
                    * (SS_envelope_comms[0].HighValue - SS_envelope_comms[0].LowValue) / 255;
        }
        SS_update_riff_envelope(envelope_riff_nr);
    }

    freeze_x = oldfreeze_x;
    gamemode = envoldmode;

    if (riff_envelope_yn == 0) {
        update_pointer_pos(riff_edit_orig_posx, riff_edit_orig_posy);
    } else {
        update_pointer_pos(track_edit_orig_posx, track_edit_orig_posy);
    }
}

/*
================
Envelope_Cancel_Confirmed

Goes back without the changes. A note that was previewed gets its old envelope again
================
*/
void Envelope_Cancel_Confirmed(void)
{
    freeze_x = oldfreeze_x;
    gamemode = envoldmode;

    SS_stop_preview_riff();
    SS_stop_song();

    if (previewed) {
        printf("setting back\n");
        memcpy(&env_current, &env_orig, sizeof(env_current));
        update_note_envelopes(over_note, over_note_start);
    }

    if (riff_envelope_yn == 0) {
        update_pointer_pos(riff_edit_orig_posx, riff_edit_orig_posy);
    } else {
        update_pointer_pos(track_edit_orig_posx, track_edit_orig_posy);
    }
}

/*
================
Envelope_Cancel_Abandoned

The player doesn't want to cancel: back to the editor
================
*/
void Envelope_Cancel_Abandoned(void)
{
    envelopemenu->focus = 1;
}

/*
================
Envelope_Cancel

Cancels the editor, after a question if something was changed
================
*/
void Envelope_Cancel(void)
{
    SoundFXPlay(17);
    if (envelope_changed) {
        envelopemenu->focus = 0;
        show_message(Translate(218), 1, 1, -1, -1, Envelope_Cancel_Abandoned, Envelope_Cancel_Confirmed);
        return;
    }
    Envelope_Cancel_Confirmed();
}

/*
================
set_volume_default

Volume preset: a straight fall from full to nothing
================
*/
void set_volume_default(void)
{
    env_current.nr_env_points[env_current.selected_layer] = 2;
    env_current.env_point[env_current.selected_layer][0].x = 0;
    env_current.env_point[env_current.selected_layer][0].y = 255;
    env_current.env_point[env_current.selected_layer][0].allow_del = 0;
    env_current.env_point[env_current.selected_layer][0].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][0].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][1].x = 255;
    env_current.env_point[env_current.selected_layer][1].y = 0;
    env_current.env_point[env_current.selected_layer][1].allow_del = 0;
    env_current.env_point[env_current.selected_layer][1].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][1].allow_y_move = 0;
}

/*
================
set_volume_super_gate

Volume preset: full from the start to the end
================
*/
void set_volume_super_gate(void)
{
    env_current.nr_env_points[env_current.selected_layer] = 4;
    env_current.env_point[env_current.selected_layer][0].x = 0;
    env_current.env_point[env_current.selected_layer][0].y = 0;
    env_current.env_point[env_current.selected_layer][0].allow_del = 0;
    env_current.env_point[env_current.selected_layer][0].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][0].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][1].x = 0;
    env_current.env_point[env_current.selected_layer][1].y = 255;
    env_current.env_point[env_current.selected_layer][1].allow_del = 1;
    env_current.env_point[env_current.selected_layer][1].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][1].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][2].x = 255;
    env_current.env_point[env_current.selected_layer][2].y = 255;
    env_current.env_point[env_current.selected_layer][2].allow_del = 1;
    env_current.env_point[env_current.selected_layer][2].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][2].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][3].x = 255;
    env_current.env_point[env_current.selected_layer][3].y = 0;
    env_current.env_point[env_current.selected_layer][3].allow_del = 0;
    env_current.env_point[env_current.selected_layer][3].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][3].allow_y_move = 0;
}

/*
================
set_volume_long_release

Volume preset: full at once, held a short while, then a long fall
================
*/
void set_volume_long_release(void)
{
    env_current.nr_env_points[env_current.selected_layer] = 4;
    env_current.env_point[env_current.selected_layer][0].x = 0;
    env_current.env_point[env_current.selected_layer][0].y = 0;
    env_current.env_point[env_current.selected_layer][0].allow_del = 0;
    env_current.env_point[env_current.selected_layer][0].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][0].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][1].x = 0;
    env_current.env_point[env_current.selected_layer][1].y = 255;
    env_current.env_point[env_current.selected_layer][1].allow_del = 1;
    env_current.env_point[env_current.selected_layer][1].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][1].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][2].x = 20;
    env_current.env_point[env_current.selected_layer][2].y = 255;
    env_current.env_point[env_current.selected_layer][2].allow_del = 1;
    env_current.env_point[env_current.selected_layer][2].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][2].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][3].x = 255;
    env_current.env_point[env_current.selected_layer][3].y = 0;
    env_current.env_point[env_current.selected_layer][3].allow_del = 0;
    env_current.env_point[env_current.selected_layer][3].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][3].allow_y_move = 0;
}

/*
================
set_volume_smooth_in

Volume preset: a long rise, held near the end, then a short fall
================
*/
void set_volume_smooth_in(void)
{
    env_current.nr_env_points[env_current.selected_layer] = 4;
    env_current.env_point[env_current.selected_layer][0].x = 0;
    env_current.env_point[env_current.selected_layer][0].y = 0;
    env_current.env_point[env_current.selected_layer][0].allow_del = 0;
    env_current.env_point[env_current.selected_layer][0].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][0].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][1].x = 200;
    env_current.env_point[env_current.selected_layer][1].y = 255;
    env_current.env_point[env_current.selected_layer][1].allow_del = 1;
    env_current.env_point[env_current.selected_layer][1].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][1].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][2].x = 230;
    env_current.env_point[env_current.selected_layer][2].y = 255;
    env_current.env_point[env_current.selected_layer][2].allow_del = 1;
    env_current.env_point[env_current.selected_layer][2].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][2].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][3].x = 255;
    env_current.env_point[env_current.selected_layer][3].y = 0;
    env_current.env_point[env_current.selected_layer][3].allow_del = 0;
    env_current.env_point[env_current.selected_layer][3].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][3].allow_y_move = 0;
}

/*
================
set_volume_smooth_ends

Volume preset: a short rise and a short fall
================
*/
void set_volume_smooth_ends(void)
{
    env_current.nr_env_points[env_current.selected_layer] = 4;
    env_current.env_point[env_current.selected_layer][0].x = 0;
    env_current.env_point[env_current.selected_layer][0].y = 0;
    env_current.env_point[env_current.selected_layer][0].allow_del = 0;
    env_current.env_point[env_current.selected_layer][0].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][0].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][1].x = 15;
    env_current.env_point[env_current.selected_layer][1].y = 255;
    env_current.env_point[env_current.selected_layer][1].allow_del = 1;
    env_current.env_point[env_current.selected_layer][1].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][1].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][2].x = 240;
    env_current.env_point[env_current.selected_layer][2].y = 255;
    env_current.env_point[env_current.selected_layer][2].allow_del = 1;
    env_current.env_point[env_current.selected_layer][2].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][2].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][3].x = 255;
    env_current.env_point[env_current.selected_layer][3].y = 0;
    env_current.env_point[env_current.selected_layer][3].allow_del = 0;
    env_current.env_point[env_current.selected_layer][3].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][3].allow_y_move = 0;
}

/*
================
set_volume_smooth_release

Volume preset: a short rise, held a little, then a curved fall
================
*/
void set_volume_smooth_release(void)
{
    env_current.nr_env_points[env_current.selected_layer] = 7;
    env_current.env_point[env_current.selected_layer][0].x = 0;
    env_current.env_point[env_current.selected_layer][0].y = 0;
    env_current.env_point[env_current.selected_layer][0].allow_del = 0;
    env_current.env_point[env_current.selected_layer][0].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][0].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][1].x = 10;
    env_current.env_point[env_current.selected_layer][1].y = 255;
    env_current.env_point[env_current.selected_layer][1].allow_del = 1;
    env_current.env_point[env_current.selected_layer][1].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][1].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][2].x = 30;
    env_current.env_point[env_current.selected_layer][2].y = 255;
    env_current.env_point[env_current.selected_layer][2].allow_del = 1;
    env_current.env_point[env_current.selected_layer][2].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][2].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][3].x = 60;
    env_current.env_point[env_current.selected_layer][3].y = 150;
    env_current.env_point[env_current.selected_layer][3].allow_del = 1;
    env_current.env_point[env_current.selected_layer][3].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][3].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][4].x = 100;
    env_current.env_point[env_current.selected_layer][4].y = 75;
    env_current.env_point[env_current.selected_layer][4].allow_del = 1;
    env_current.env_point[env_current.selected_layer][4].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][4].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][5].x = 140;
    env_current.env_point[env_current.selected_layer][5].y = 30;
    env_current.env_point[env_current.selected_layer][5].allow_del = 1;
    env_current.env_point[env_current.selected_layer][5].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][5].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][6].x = 255;
    env_current.env_point[env_current.selected_layer][6].y = 0;
    env_current.env_point[env_current.selected_layer][6].allow_del = 0;
    env_current.env_point[env_current.selected_layer][6].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][6].allow_y_move = 0;
}

/*
================
set_pan_sine_curve

Pan preset: one period of a sine curve
================
*/
void set_pan_sine_curve(void)
{
    env_current.nr_env_points[env_current.selected_layer] = 9;
    env_current.env_point[env_current.selected_layer][0].x = 0;
    env_current.env_point[env_current.selected_layer][0].y = 128;
    env_current.env_point[env_current.selected_layer][0].allow_del = 0;
    env_current.env_point[env_current.selected_layer][0].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][0].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][1].x = 32;
    env_current.env_point[env_current.selected_layer][1].y = 216;
    env_current.env_point[env_current.selected_layer][1].allow_del = 1;
    env_current.env_point[env_current.selected_layer][1].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][1].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][2].x = 64;
    env_current.env_point[env_current.selected_layer][2].y = 255;
    env_current.env_point[env_current.selected_layer][2].allow_del = 1;
    env_current.env_point[env_current.selected_layer][2].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][2].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][3].x = 96;
    env_current.env_point[env_current.selected_layer][3].y = 216;
    env_current.env_point[env_current.selected_layer][3].allow_del = 1;
    env_current.env_point[env_current.selected_layer][3].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][3].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][4].x = 128;
    env_current.env_point[env_current.selected_layer][4].y = 128;
    env_current.env_point[env_current.selected_layer][4].allow_del = 1;
    env_current.env_point[env_current.selected_layer][4].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][4].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][5].x = 160;
    env_current.env_point[env_current.selected_layer][5].y = 40;
    env_current.env_point[env_current.selected_layer][5].allow_del = 1;
    env_current.env_point[env_current.selected_layer][5].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][5].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][6].x = 192;
    env_current.env_point[env_current.selected_layer][6].y = 0;
    env_current.env_point[env_current.selected_layer][6].allow_del = 1;
    env_current.env_point[env_current.selected_layer][6].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][6].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][7].x = 224;
    env_current.env_point[env_current.selected_layer][7].y = 40;
    env_current.env_point[env_current.selected_layer][7].allow_del = 1;
    env_current.env_point[env_current.selected_layer][7].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][7].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][8].x = 255;
    env_current.env_point[env_current.selected_layer][8].y = 128;
    env_current.env_point[env_current.selected_layer][8].allow_del = 0;
    env_current.env_point[env_current.selected_layer][8].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][8].allow_y_move = 1;
}

/*
================
set_pan_double_sine_curve

Pan preset: two periods of a sine curve
================
*/
void set_pan_double_sine_curve(void)
{
    env_current.nr_env_points[env_current.selected_layer] = 17;
    env_current.env_point[env_current.selected_layer][0].x = 0;
    env_current.env_point[env_current.selected_layer][0].y = 128;
    env_current.env_point[env_current.selected_layer][0].allow_del = 0;
    env_current.env_point[env_current.selected_layer][0].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][0].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][1].x = 16;
    env_current.env_point[env_current.selected_layer][1].y = 216;
    env_current.env_point[env_current.selected_layer][1].allow_del = 1;
    env_current.env_point[env_current.selected_layer][1].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][1].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][2].x = 32;
    env_current.env_point[env_current.selected_layer][2].y = 255;
    env_current.env_point[env_current.selected_layer][2].allow_del = 1;
    env_current.env_point[env_current.selected_layer][2].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][2].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][3].x = 48;
    env_current.env_point[env_current.selected_layer][3].y = 216;
    env_current.env_point[env_current.selected_layer][3].allow_del = 1;
    env_current.env_point[env_current.selected_layer][3].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][3].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][4].x = 64;
    env_current.env_point[env_current.selected_layer][4].y = 128;
    env_current.env_point[env_current.selected_layer][4].allow_del = 1;
    env_current.env_point[env_current.selected_layer][4].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][4].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][5].x = 80;
    env_current.env_point[env_current.selected_layer][5].y = 40;
    env_current.env_point[env_current.selected_layer][5].allow_del = 1;
    env_current.env_point[env_current.selected_layer][5].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][5].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][6].x = 96;
    env_current.env_point[env_current.selected_layer][6].y = 0;
    env_current.env_point[env_current.selected_layer][6].allow_del = 1;
    env_current.env_point[env_current.selected_layer][6].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][6].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][7].x = 112;
    env_current.env_point[env_current.selected_layer][7].y = 40;
    env_current.env_point[env_current.selected_layer][7].allow_del = 1;
    env_current.env_point[env_current.selected_layer][7].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][7].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][8].x = 128;
    env_current.env_point[env_current.selected_layer][8].y = 128;
    env_current.env_point[env_current.selected_layer][8].allow_del = 1;
    env_current.env_point[env_current.selected_layer][8].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][8].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][9].x = 144;
    env_current.env_point[env_current.selected_layer][9].y = 216;
    env_current.env_point[env_current.selected_layer][9].allow_del = 1;
    env_current.env_point[env_current.selected_layer][9].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][9].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][10].x = 160;
    env_current.env_point[env_current.selected_layer][10].y = 255;
    env_current.env_point[env_current.selected_layer][10].allow_del = 1;
    env_current.env_point[env_current.selected_layer][10].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][10].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][11].x = 176;
    env_current.env_point[env_current.selected_layer][11].y = 216;
    env_current.env_point[env_current.selected_layer][11].allow_del = 1;
    env_current.env_point[env_current.selected_layer][11].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][11].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][12].x = 192;
    env_current.env_point[env_current.selected_layer][12].y = 128;
    env_current.env_point[env_current.selected_layer][12].allow_del = 1;
    env_current.env_point[env_current.selected_layer][12].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][12].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][13].x = 208;
    env_current.env_point[env_current.selected_layer][13].y = 40;
    env_current.env_point[env_current.selected_layer][13].allow_del = 1;
    env_current.env_point[env_current.selected_layer][13].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][13].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][14].x = 224;
    env_current.env_point[env_current.selected_layer][14].y = 0;
    env_current.env_point[env_current.selected_layer][14].allow_del = 1;
    env_current.env_point[env_current.selected_layer][14].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][14].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][15].x = 240;
    env_current.env_point[env_current.selected_layer][15].y = 40;
    env_current.env_point[env_current.selected_layer][15].allow_del = 1;
    env_current.env_point[env_current.selected_layer][15].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][15].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][16].x = 255;
    env_current.env_point[env_current.selected_layer][16].y = 128;
    env_current.env_point[env_current.selected_layer][16].allow_del = 0;
    env_current.env_point[env_current.selected_layer][16].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][16].allow_y_move = 1;
}

/*
================
set_pan_sharp_left_to_right

Pan preset: one period of a triangle wave
================
*/
void set_pan_sharp_left_to_right(void)
{
    env_current.nr_env_points[env_current.selected_layer] = 4;
    env_current.env_point[env_current.selected_layer][0].x = 0;
    env_current.env_point[env_current.selected_layer][0].y = 128;
    env_current.env_point[env_current.selected_layer][0].allow_del = 0;
    env_current.env_point[env_current.selected_layer][0].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][0].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][1].x = 64;
    env_current.env_point[env_current.selected_layer][1].y = 255;
    env_current.env_point[env_current.selected_layer][1].allow_del = 1;
    env_current.env_point[env_current.selected_layer][1].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][1].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][2].x = 192;
    env_current.env_point[env_current.selected_layer][2].y = 0;
    env_current.env_point[env_current.selected_layer][2].allow_del = 1;
    env_current.env_point[env_current.selected_layer][2].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][2].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][3].x = 255;
    env_current.env_point[env_current.selected_layer][3].y = 128;
    env_current.env_point[env_current.selected_layer][3].allow_del = 0;
    env_current.env_point[env_current.selected_layer][3].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][3].allow_y_move = 1;
}

/*
================
set_pan_double_sharp_left_to_right

Pan preset: two periods of a triangle wave
================
*/
void set_pan_double_sharp_left_to_right(void)
{
    env_current.nr_env_points[env_current.selected_layer] = 6;
    env_current.env_point[env_current.selected_layer][0].x = 0;
    env_current.env_point[env_current.selected_layer][0].y = 128;
    env_current.env_point[env_current.selected_layer][0].allow_del = 0;
    env_current.env_point[env_current.selected_layer][0].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][0].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][1].x = 32;
    env_current.env_point[env_current.selected_layer][1].y = 255;
    env_current.env_point[env_current.selected_layer][1].allow_del = 1;
    env_current.env_point[env_current.selected_layer][1].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][1].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][2].x = 95;
    env_current.env_point[env_current.selected_layer][2].y = 0;
    env_current.env_point[env_current.selected_layer][2].allow_del = 1;
    env_current.env_point[env_current.selected_layer][2].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][2].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][3].x = 159;
    env_current.env_point[env_current.selected_layer][3].y = 255;
    env_current.env_point[env_current.selected_layer][3].allow_del = 1;
    env_current.env_point[env_current.selected_layer][3].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][3].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][4].x = 222;
    env_current.env_point[env_current.selected_layer][4].y = 0;
    env_current.env_point[env_current.selected_layer][4].allow_del = 1;
    env_current.env_point[env_current.selected_layer][4].allow_x_move = 1;
    env_current.env_point[env_current.selected_layer][4].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][5].x = 255;
    env_current.env_point[env_current.selected_layer][5].y = 128;
    env_current.env_point[env_current.selected_layer][5].allow_del = 0;
    env_current.env_point[env_current.selected_layer][5].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][5].allow_y_move = 1;
}

/*
================
set_pan_minus_100_to_plus_100

Pan preset: a straight line from -100 to +100
================
*/
void set_pan_minus_100_to_plus_100(void)
{
    env_current.nr_env_points[env_current.selected_layer] = 2;
    env_current.env_point[env_current.selected_layer][0].x = 0;
    env_current.env_point[env_current.selected_layer][0].y = 0;
    env_current.env_point[env_current.selected_layer][0].allow_del = 0;
    env_current.env_point[env_current.selected_layer][0].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][0].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][1].x = 255;
    env_current.env_point[env_current.selected_layer][1].y = 255;
    env_current.env_point[env_current.selected_layer][1].allow_del = 0;
    env_current.env_point[env_current.selected_layer][1].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][1].allow_y_move = 1;
}

/*
================
set_pan_plus_100_to_minus_100

Pan preset: a straight line from +100 to -100
================
*/
void set_pan_plus_100_to_minus_100(void)
{
    env_current.nr_env_points[env_current.selected_layer] = 2;
    env_current.env_point[env_current.selected_layer][0].x = 0;
    env_current.env_point[env_current.selected_layer][0].y = 255;
    env_current.env_point[env_current.selected_layer][0].allow_del = 0;
    env_current.env_point[env_current.selected_layer][0].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][0].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][1].x = 255;
    env_current.env_point[env_current.selected_layer][1].y = 0;
    env_current.env_point[env_current.selected_layer][1].allow_del = 0;
    env_current.env_point[env_current.selected_layer][1].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][1].allow_y_move = 1;
}

/*
================
set_pan_plus_100

Pan preset: +100 all the way
================
*/
void set_pan_plus_100(void)
{
    env_current.nr_env_points[env_current.selected_layer] = 2;
    env_current.env_point[env_current.selected_layer][0].x = 0;
    env_current.env_point[env_current.selected_layer][0].y = 255;
    env_current.env_point[env_current.selected_layer][0].allow_del = 0;
    env_current.env_point[env_current.selected_layer][0].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][0].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][1].x = 255;
    env_current.env_point[env_current.selected_layer][1].y = 255;
    env_current.env_point[env_current.selected_layer][1].allow_del = 0;
    env_current.env_point[env_current.selected_layer][1].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][1].allow_y_move = 1;
}

/*
================
set_pan_plus_50

Pan preset: +50 all the way
================
*/
void set_pan_plus_50(void)
{
    env_current.nr_env_points[env_current.selected_layer] = 2;
    env_current.env_point[env_current.selected_layer][0].x = 0;
    env_current.env_point[env_current.selected_layer][0].y = 192;
    env_current.env_point[env_current.selected_layer][0].allow_del = 0;
    env_current.env_point[env_current.selected_layer][0].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][0].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][1].x = 255;
    env_current.env_point[env_current.selected_layer][1].y = 192;
    env_current.env_point[env_current.selected_layer][1].allow_del = 0;
    env_current.env_point[env_current.selected_layer][1].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][1].allow_y_move = 1;
}

/*
================
set_pan_0

Pan preset: the middle all the way
================
*/
void set_pan_0(void)
{
    env_current.nr_env_points[env_current.selected_layer] = 2;
    env_current.env_point[env_current.selected_layer][0].x = 0;
    env_current.env_point[env_current.selected_layer][0].y = y_axis_offset;
    env_current.env_point[env_current.selected_layer][0].allow_del = 0;
    env_current.env_point[env_current.selected_layer][0].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][0].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][1].x = 255;
    env_current.env_point[env_current.selected_layer][1].y = y_axis_offset;
    env_current.env_point[env_current.selected_layer][1].allow_del = 0;
    env_current.env_point[env_current.selected_layer][1].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][1].allow_y_move = 1;
}

/*
================
set_pan_minus_50

Pan preset: -50 all the way
================
*/
void set_pan_minus_50(void)
{
    env_current.nr_env_points[env_current.selected_layer] = 2;
    env_current.env_point[env_current.selected_layer][0].x = 0;
    env_current.env_point[env_current.selected_layer][0].y = 64;
    env_current.env_point[env_current.selected_layer][0].allow_del = 0;
    env_current.env_point[env_current.selected_layer][0].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][0].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][1].x = 255;
    env_current.env_point[env_current.selected_layer][1].y = 64;
    env_current.env_point[env_current.selected_layer][1].allow_del = 0;
    env_current.env_point[env_current.selected_layer][1].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][1].allow_y_move = 1;
}

/*
================
set_pan_minus_100

Pan preset: -100 all the way
================
*/
void set_pan_minus_100(void)
{
    env_current.nr_env_points[env_current.selected_layer] = 2;
    env_current.env_point[env_current.selected_layer][0].x = 0;
    env_current.env_point[env_current.selected_layer][0].y = 0;
    env_current.env_point[env_current.selected_layer][0].allow_del = 0;
    env_current.env_point[env_current.selected_layer][0].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][0].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][1].x = 255;
    env_current.env_point[env_current.selected_layer][1].y = 0;
    env_current.env_point[env_current.selected_layer][1].allow_del = 0;
    env_current.env_point[env_current.selected_layer][1].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][1].allow_y_move = 1;
}

/*
================
set_pitch_plus_100

Pitch preset: the top of the range all the way
================
*/
void set_pitch_plus_100(void)
{
    env_current.nr_env_points[env_current.selected_layer] = 2;
    env_current.env_point[env_current.selected_layer][0].x = 0;
    env_current.env_point[env_current.selected_layer][0].y = 255;
    env_current.env_point[env_current.selected_layer][0].allow_del = 0;
    env_current.env_point[env_current.selected_layer][0].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][0].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][1].x = 255;
    env_current.env_point[env_current.selected_layer][1].y = 255;
    env_current.env_point[env_current.selected_layer][1].allow_del = 0;
    env_current.env_point[env_current.selected_layer][1].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][1].allow_y_move = 1;
}

/*
================
set_pitch_plus_50

Pitch preset: half way up all the way
================
*/
void set_pitch_plus_50(void)
{
    env_current.nr_env_points[env_current.selected_layer] = 2;
    env_current.env_point[env_current.selected_layer][0].x = 0;
    env_current.env_point[env_current.selected_layer][0].y = 192;
    env_current.env_point[env_current.selected_layer][0].allow_del = 0;
    env_current.env_point[env_current.selected_layer][0].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][0].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][1].x = 255;
    env_current.env_point[env_current.selected_layer][1].y = 192;
    env_current.env_point[env_current.selected_layer][1].allow_del = 0;
    env_current.env_point[env_current.selected_layer][1].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][1].allow_y_move = 1;
}

/*
================
set_pitch_0

Pitch preset: no change of pitch
================
*/
void set_pitch_0(void)
{
    env_current.nr_env_points[env_current.selected_layer] = 2;
    env_current.env_point[env_current.selected_layer][0].x = 0;
    env_current.env_point[env_current.selected_layer][0].y = y_axis_offset;
    env_current.env_point[env_current.selected_layer][0].allow_del = 0;
    env_current.env_point[env_current.selected_layer][0].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][0].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][1].x = 255;
    env_current.env_point[env_current.selected_layer][1].y = y_axis_offset;
    env_current.env_point[env_current.selected_layer][1].allow_del = 0;
    env_current.env_point[env_current.selected_layer][1].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][1].allow_y_move = 1;
}

/*
================
set_pitch_minus_50

Pitch preset: half way down all the way
================
*/
void set_pitch_minus_50(void)
{
    env_current.nr_env_points[env_current.selected_layer] = 2;
    env_current.env_point[env_current.selected_layer][0].x = 0;
    env_current.env_point[env_current.selected_layer][0].y = 64;
    env_current.env_point[env_current.selected_layer][0].allow_del = 0;
    env_current.env_point[env_current.selected_layer][0].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][0].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][1].x = 255;
    env_current.env_point[env_current.selected_layer][1].y = 64;
    env_current.env_point[env_current.selected_layer][1].allow_del = 0;
    env_current.env_point[env_current.selected_layer][1].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][1].allow_y_move = 1;
}

/*
================
set_pitch_minus_100

Pitch preset: the bottom of the range all the way
================
*/
void set_pitch_minus_100(void)
{
    env_current.nr_env_points[env_current.selected_layer] = 2;
    env_current.env_point[env_current.selected_layer][0].x = 0;
    env_current.env_point[env_current.selected_layer][0].y = 0;
    env_current.env_point[env_current.selected_layer][0].allow_del = 0;
    env_current.env_point[env_current.selected_layer][0].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][0].allow_y_move = 1;
    env_current.env_point[env_current.selected_layer][1].x = 255;
    env_current.env_point[env_current.selected_layer][1].y = 0;
    env_current.env_point[env_current.selected_layer][1].allow_del = 0;
    env_current.env_point[env_current.selected_layer][1].allow_x_move = 0;
    env_current.env_point[env_current.selected_layer][1].allow_y_move = 1;
}

/*
================
Do_Preset

Puts the preset under the pointer on the layer when the button is let go, and goes back to the editor
================
*/
void Do_Preset(void)
{
    if (paddata.OFFJOYRb == 0) {
        return;
    }
    if (selected_preset == -1) {
        return;
    }
    envelope_add_undo();

    SoundFXPlay(16);

    preset_fn[selected_preset]();

    gamemode = envelope_loop;
    env_current.selected_point = 0;
}

/*
================
Reset_Envelope

Makes the layer the plain line of its envelope type again
================
*/
void Reset_Envelope(void)
{
    envelope_add_undo();

    if (envelope_type == 0) {
        set_volume_default();
    } else if (envelope_type == 2) {
        set_pan_0();
    } else if (envelope_type == 1) {
        set_pitch_0();
    }
    env_current.selected_point = 0;
}

/*
================
Draw_Envelope_Icons

Draws an icon of the editor's menu and puts its help text on the hint line while the pointer is on it
================
*/
void Draw_Envelope_Icons(MENU *menu, CELL *cell)
{
    int i;

    i = (int) cell->dataptr1;
    TexturedSpritePacket(FontTex, cell->x << 4, cell->y << 4, vitems[i].w << 4, vitems[i].h << 4, 128, 128, 128,
            vitems[i].x << 4, vitems[i].y << 4, (vitems[i].x + vitems[i].w) << 4, (vitems[i].y + vitems[i].h) << 4,
            250);

    if (pointer.posx < cell->x) {
        return;
    }
    if (pointer.posx > cell->x + cell->w) {
        return;
    }
    if (pointer.posy < cell->y) {
        return;
    }
    if (pointer.posy > cell->y + cell->h) {
        return;
    }
    if (envelopemenu->focus == 0) {
        return;
    }

    if (cell->action == Get_Preset) {
        strcpy(the_hint[0], Translate(34));
    }
    if (cell->action == Add_Point) {
        strcpy(the_hint[0], Translate(36));
    }
    if (cell->action == Delete_Point) {
        strcpy(the_hint[0], Translate(37));
    }
    if (cell->action == Reset_Envelope) {
        strcpy(the_hint[0], Translate(38));
    }
    if (cell->action == Flat_Envelope) {
        strcpy(the_hint[0], Translate(285));
    }
    if (cell->action == Toggle_Looping) {
        strcpy(the_hint[0], Translate(185));
    }
    if (cell->action == IncreaseX) {
        strcpy(the_hint[0], Translate(142));
    }
    if (cell->action == DecreaseX) {
        strcpy(the_hint[0], Translate(143));
    }
    if (cell->action == IncreaseY) {
        strcpy(the_hint[0], Translate(144));
    }
    if (cell->action == DecreaseY) {
        strcpy(the_hint[0], Translate(145));
    }
    if (cell->action == Envelope_Ok) {
        strcpy(the_hint[0], Translate(40));
    }
    if (cell->action == Envelope_Cancel) {
        strcpy(the_hint[0], Translate(41));
    }
}

/*
================
Draw_Envelope_Grid

Draws the title, the grid, the layer buttons and the line over the grid: the length, the pitch range and
the values of the selected point
================
*/
void Draw_Envelope_Grid(int env_type)
{
    int grid_x;
    int grid_y;
    int x;
    int y;
    int temp;
    int h;
    float xpos;
    float ypos;
    int i;
    int lastx;
    int thisx;
    int space_avail;
    int space_used;
    int shift_by;
    char s[255];

    FontColour(&mainfont, 128, 128, 128);
    RectPacketShaded(TRACK_LEFT << 4, (TRACK_TOP - 12) << 4, (TRACK_LEFT + TRACK_WIDTH) << 4, TRACK_TOP << 4, 20, 0, 0,
            0, 0, 0, 0, 127, 127);
    if (envelope_type == 0 && riff_envelope_yn) {
        strcpy(s, Translate(154));
    } else if (envelope_type == 0) {
        strcpy(s, Translate(28));
    } else if (envelope_type == 1) {
        strcpy(s, Translate(29));
    } else if (envelope_type == 2) {
        strcpy(s, Translate(30));
    } else if (envelope_type == 101) {
        strcpy(s, Translate(159));
    } else if (envelope_type == 102) {
        strcpy(s, Translate(160));
    } else if (envelope_type == 103) {
        strcpy(s, Translate(318));
    } else {
        return;
    }
    FontCentre(&mainfont, s, TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH, TRACK_TOP - 14, 50, 1.0f, 0);

    temp = 15 - (TRACK_WIDTH - 40) % 15;
    grid_l = TRACK_LEFT;
    grid_r = TRACK_WIDTH - 40 + grid_l + temp;
    grid_x = (grid_r - grid_l) / 15;
    temp = 2;
    grid_t = TRACK_TOP + vitems[80].h;
    grid_b = grid_t + 70 + temp;
    grid_y = (grid_b - grid_t) / 4;

    space_avail = TRACK_HEIGHT - vitems[80].h;
    space_used = grid_b - grid_t;
    if (riff_envelope_yn == 0) {
        space_used += 14;
    }
    shift_by = (space_avail - space_used) / 2;
    grid_t += shift_by;
    grid_b += shift_by;

    space_avail = TRACK_WIDTH;
    space_used = grid_r - grid_l;
    shift_by = (space_avail - space_used) / 2;
    grid_l += shift_by;
    grid_r += shift_by;

    RectPacketShaded((grid_l - 2) << 4, (grid_t - 1) << 4, (grid_r + 3) << 4, (grid_b + 2) << 4, 20, 0, 0, 0, 0, 0, 0,
            41, 41);
    for (y = grid_t; y <= grid_b; y += grid_y) {
        LinePacketShaded(grid_l << 4, y << 4, grid_r << 4, y << 4, 20, 63, 128, 32, 63, 128, 32, 41, 41);
    }
    for (x = grid_l; x <= grid_r; x += grid_x) {
        LinePacketShaded(x << 4, grid_t << 4, x << 4, grid_b << 4, 20, 63, 128, 32, 63, 128, 32, 41, 41);
    }

    if (envelope_type == 2 || envelope_type == 103) {
        FontColourAlpha(&mainfont, 128, 128, 128, 63);
        h = -(mainfont.char_info->h / 4);
        FontCentre(&mainfont, Translate(31), TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH,
                (grid_b - grid_t) / 4 + grid_t - 2 + h, 35, 1.0f, 0);
        FontCentre(&mainfont, Translate(32), TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH,
                (grid_b - grid_t) * 3 / 4 + grid_t - 2 + h, 35, 1.0f, 0);
        LinePacketShaded(grid_l << 4, ((grid_b - grid_t) / 2 + grid_t) << 4, grid_r << 4,
                ((grid_b - grid_t) / 2 + grid_t) << 4, 35, 150, 0, 0, 150, 0, 0, 41, 41);
    }

    layer_t = grid_b + 10;
    layer_b = layer_t + 11;

    if (riff_envelope_yn == 0) {
        FontColour(&mainfont, 128, 128, 128);
        lastx = grid_l - 3;
        for (i = 0; i < 6; i++) {
            thisx = lastx + (grid_r - grid_l + 6) / 6;
            if (i == 5) {
                thisx = grid_r + 3;
            }
            if (i == env_current.selected_layer) {
                RectPacketShaded((lastx + 1) << 4, layer_t << 4, (thisx - 1) << 4, layer_b << 4, 20, 50, 150, 50, 50,
                        150, 50, 127, 127);
            } else {
                RectPacketShaded((lastx + 1) << 4, layer_t << 4, (thisx - 1) << 4, layer_b << 4, 20, 0, 0, 0, 0, 0, 0,
                        41, 41);
            }
            sprintf(s, "%d", i + 1);
            FontCentre(&mainfont, s, lastx, thisx, layer_t - 2, 500, 1.0f, 0);

            if (move_point == 0 && fine_tune == 0 && message.message_up == 0) {
                check_gravity_against_pointer(lastx, layer_t, thisx - lastx, layer_b - layer_t);
            }
            lastx = thisx;
        }
    }

    RectPacketShaded((grid_l - 2) << 4, (grid_t - 14) << 4, (grid_r + 3) << 4, (grid_t - 2) << 4, 20, 0, 0, 0, 0, 0, 0,
            63, 63);
    FontColour(&mainfont, 128, 128, 128);

    if (env_type < 100 && riff_envelope_yn == 0) {
        if (env_current.calls[env_current.selected_layer] > 100) {
            sprintf(s, "%d %s", env_current.calls[env_current.selected_layer] / 100, Translate(187));
        } else if (env_current.calls[env_current.selected_layer] == 100) {
            sprintf(s, "1 %s", Translate(286));
        } else if (env_current.calls[env_current.selected_layer] == 50) {
            sprintf(s, "1/2 %s", Translate(286));
        } else if (env_current.calls[env_current.selected_layer] == 25) {
            sprintf(s, "1/4 %s", Translate(286));
        } else if (env_current.calls[env_current.selected_layer] == 13) {
            sprintf(s, "1/8 %s", Translate(286));
        }
        if (env_type == 1) {
            if (env_current.high_value[env_current.selected_layer] > 127) {
                sprintf(s, "%s, %d %s", s, env_current.high_value[env_current.selected_layer] / 128, Translate(188));
            } else if (env_current.high_value[env_current.selected_layer] == 64) {
                sprintf(s, "%s, 1/2 %s", s, Translate(188));
            } else if (env_current.high_value[env_current.selected_layer] == 32) {
                sprintf(s, "%s, 1/4 %s", s, Translate(188));
            } else if (env_current.high_value[env_current.selected_layer] == 16) {
                sprintf(s, "%s, 1/8 %s", s, Translate(188));
            }
        }
        FontDraw(&mainfont, s, grid_l, grid_t - 16, 50, 1.0f, 0);
    }

    xpos = env_current.calls[env_current.selected_layer]
            * env_current.env_point[env_current.selected_layer][env_current.selected_point].x;
    xpos /= 255.0f;
    xpos /= 100.0f;

    ypos = env_current.high_value[env_current.selected_layer] - env_current.low_value[env_current.selected_layer];
    ypos *= env_current.env_point[env_current.selected_layer][env_current.selected_point].y;
    ypos /= 255.0f;

    if (env_type == 1) {
        ypos -= env_current.high_value[env_current.selected_layer];
        ypos /= 128.0f;
    } else if (env_type == 2 || env_type == 103) {
        ypos -= env_current.high_value[env_current.selected_layer];
        ypos /= env_current.high_value[env_current.selected_layer];
        ypos *= 100.0f;
        if (ypos > 100.0f) {
            ypos = 100.0f;
        }
        if (ypos < -100.0f) {
            ypos = -100.0f;
        }
    } else {
        ypos /= env_current.high_value[env_current.selected_layer];
        ypos *= 100.0f;
        if (ypos > 100.0f) {
            ypos = 100.0f;
        }
        if (ypos < 0.0f) {
            ypos = 0.0f;
        }
    }
    if (riff_envelope_yn) {
        if (env_current.selected_point == 0) {
            sprintf(s, "%s: %.2f", Translate(332), ypos);
        } else {
            sprintf(s, "%s: %.2f", Translate(333), ypos);
        }
    } else {
        sprintf(s, "X=%.3f Y=%.2f", xpos, ypos);
    }
    FontRJustify(&mainfont, s, grid_r, grid_t - 16, 50, 1.0f, 0);
}

/*
================
Draw_Envelope_Line

Draws the line of the selected layer with its points, or (env_composite) the sum of the six layers, which it
also keeps in composite_y. A point near the pointer pulls it and is selected
================
*/
void Draw_Envelope_Line(int env_type, int env_composite)
{
    int i;
    int x = 0;
    int y = 0;
    int w;
    int h;
    int lastx;
    int lasty;
    int dx;
    int dy;
    int r;
    int g;
    int b;
    int l;
    int p;
    int mind;
    int gravx;
    int gravy;
    int grav;
    int nr_points;
    int calcy;
    int diffx;
    int diffy;
    int liner;
    int lineg;
    int lineb;
    int linea;

    if (env_composite) {
        liner = 255;
        lineg = 255;
        lineb = 0;
        linea = 63;
    } else {
        liner = 63;
        lineg = 188;
        lineb = 32;
        linea = 127;
    }

    w = grid_r - grid_l;
    h = grid_b - grid_t;
    lastx = grid_l;
    lasty = grid_b;

    mind = 9999;

    if (env_composite) {
        all_value[0] = 0;
        for (i = 1; i < 128; i++) {
            all_value[i] = i * 2;
        }
        nr_points = 128;
    } else {
        nr_points = env_current.nr_env_points[env_current.selected_layer];
    }
    for (i = 0; i < nr_points; i++) {
        if (env_composite == 0) {
            x = grid_l + env_current.env_point[env_current.selected_layer][i].x * w / 255;
            y = grid_b - env_current.env_point[env_current.selected_layer][i].y * h / 255;
            if (message.message_up == 0 && env_current.selected_point == i && !((frame_cnt / 10) & 1)) {
                r = 128;
                g = 128;
                b = 255;
            } else {
                r = 255;
                g = 255;
                b = 255;
            }
            LinePacketShaded((x - 2) << 4, (y - 1) << 4, (x + 2) << 4, (y - 1) << 4, 41, r, g, b, r, g,
                    b, 127, 127);
            LinePacketShaded((x + 2) << 4, (y - 1) << 4, (x + 2) << 4, (y + 1) << 4, 41, r, g, b, r, g,
                    b, 127, 127);
            LinePacketShaded((x + 2) << 4, (y + 1) << 4, (x - 2) << 4, (y + 1) << 4, 41, r, g, b, r, g,
                    b, 127, 127);
            LinePacketShaded((x - 2) << 4, (y + 1) << 4, (x - 2) << 4, (y - 1) << 4, 41, r, g, b, r, g,
                    b, 127, 127);

            if (paddata.JOYRb == 0) {
                dx = abs((int) (pointer.posx - x));
                dy = abs((int) (pointer.posy - y));
                l = (int) sqrt(dx * dx + dy * dy);
                if (l < mind) {
                    mind = l;
                    gravx = x;
                    gravy = y;
                    grav = i;
                }
            }
        } else {
            calcy = y_axis_offset;
            for (l = 0; l < 6; l++) {
                for (p = 0; p < env_current.nr_env_points[l]; p++) {
                    if (env_current.env_point[l][p].x == all_value[i]) {
                        calcy += env_current.env_point[l][p].y - y_axis_offset;
                        break;
                    }

                    if (env_current.env_point[l][p].x > all_value[i]) {
                        diffx = env_current.env_point[l][p].x - env_current.env_point[l][p - 1].x;
                        diffy = env_current.env_point[l][p].y - y_axis_offset
                                - (env_current.env_point[l][p - 1].y - y_axis_offset);
                        calcy += env_current.env_point[l][p - 1].y - y_axis_offset
                                + (all_value[i] - env_current.env_point[l][p - 1].x) * diffy / diffx;
                        break;
                    }
                }
            }

            if (calcy > 255) {
                calcy = 255;
            }
            if (calcy < 0) {
                calcy = 0;
            }
            x = grid_l + all_value[i] * w / 255;
            y = grid_b - calcy * h / 255;

            composite_y[i] = calcy;
        }

        if (i > 0) {
            LinePacketShaded(lastx << 4, lasty << 4, x << 4, y << 4, 40, liner, lineg, lineb, liner, lineg,
                    lineb, linea, linea);
        }
        lastx = x;
        lasty = y;
    }

    if (mind < 16 && fine_tune == 0 && move_point == 0 && message.message_up == 0) {
        check_gravity_against_pointer(gravx - 6, gravy - 3, 12, 6);
        env_current.selected_point = grav;
    }
}

/*
================
Draw_Preset_List

Scrolls and draws the preset names and sets selected_preset to the one under the pointer
================
*/
void Draw_Preset_List(void)
{
    int i;
    int thisy;
    int nr;
    int ng;
    int nb;
    int hr;
    int hg;
    int hb;

    list_offset += list_offset_incr;
    if (list_offset_incr < 0 && abs(list_offset) >= mainfont.char_info->h / 2) {
        top_of_list++;
        if (paddata.PADLdown == 0) {
            list_offset_incr = 0;
        }
        if (stop_scroll_down) {
            list_offset_incr = 0;
        }
        list_offset = 0;
    }
    if (list_offset_incr > 0 && list_offset >= 0) {
        if (paddata.PADLup == 0 || top_of_list == 0) {
            list_offset_incr = 0;
            list_offset = 0;
        } else {
            top_of_list--;
            list_offset = -(mainfont.char_info->h / 2);
            list_offset_incr = 2;
        }
    }

    FontColour(&mainfont, 128, 128, 128);
    RectPacketShaded(TRACK_LEFT << 4, (TRACK_TOP - 12) << 4, (TRACK_LEFT + TRACK_WIDTH) << 4, TRACK_TOP << 4, 20, 0, 0,
            0, 0, 0, 0, 127, 127);
    FontCentre(&mainfont, Translate(35), TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH, TRACK_TOP - 14, 50, 1.0f, 0);

    preset_l = TRACK_LEFT;
    preset_r = TRACK_LEFT + TRACK_WIDTH;
    preset_t = TRACK_TOP + vitems[80].h;
    preset_b = TRACK_TOP + TRACK_HEIGHT;
    SetScissor(preset_l, preset_t, preset_r, preset_b);

    if (currSkin == 0) {
        nr = 0;
        ng = 0;
        nb = 0;
        hr = 50;
        hg = 150;
        hb = 50;
    }
    if (currSkin == 1) {
        nr = 0;
        ng = 0;
        nb = 0;
        hr = 50;
        hg = 150;
        hb = 50;
    }
    if (currSkin == 2) {
        nr = 128;
        ng = 128;
        nb = 128;
        hr = 50;
        hg = 150;
        hb = 50;
    }
    if (currSkin == 3) {
        nr = 128;
        ng = 128;
        nb = 128;
        hr = 50;
        hg = 150;
        hb = 50;
    }
    if (currSkin == 4) {
        nr = 128;
        ng = 128;
        nb = 128;
        hr = 50;
        hg = 150;
        hb = 50;
    }
    if (currSkin == 5) {
        nr = 0;
        ng = 0;
        nb = 0;
        hr = 50;
        hg = 50;
        hb = 150;
    }
    if (currSkin == 6) {
        nr = 128;
        ng = 128;
        nb = 128;
        hr = 50;
        hg = 150;
        hb = 50;
    }
    if (currSkin == 7) {
        nr = 128;
        ng = 128;
        nb = 128;
        hr = 50;
        hg = 150;
        hb = 50;
    }
    if (currSkin == 8) {
        nr = 128;
        ng = 128;
        nb = 128;
        hr = 50;
        hg = 150;
        hb = 50;
    }
    if (currSkin == 9) {
        nr = 0;
        ng = 0;
        nb = 0;
        hr = 50;
        hg = 150;
        hb = 50;
    }

    selected_preset = -1;
    i = 0;
    while (1) {
        thisy = preset_t - 2 + i * 11 + list_offset;
        if (thisy > preset_b) {
            break;
        }

        stop_scroll_down = 0;
        if (i + top_of_list >= nr_presets) {
            stop_scroll_down = 1;
            break;
        }
        FontColour(&mainfont, nr, ng, nb);
        if (pointer.posy >= thisy && pointer.posy < thisy + 11 && pointer.posx >= TRACK_LEFT
                && pointer.posx <= TRACK_LEFT + TRACK_WIDTH) {
            FontColour(&mainfont, hr, hg, hb);
            selected_preset = i + top_of_list;

            if (list_offset == 0) {
                check_gravity_against_pointer((int) (pointer.posx - 1.0f), thisy + 6, 2, 4);
            }
        }

        FontCentre(&mainfont, preset[i + top_of_list], TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH, thisy, 25, 1.0f, 0);
        i++;
    }
    SetScissor(0, 0, 640, 256);
}

/*
================
envelope_loop

One frame of the editor: moves the selected point with the pointer or the d-pad, picks a layer, plays a
preview on START and draws everything
================
*/
void envelope_loop(void)
{
    int x;
    int y;
    int w;
    int h;
    int this_layer;
    int grav;
    int oe;
    int ob;

    if (message.message_up == 0) {
        if (paddata.JOYRb == 0) {
            move_point = 0;
        }
        if (paddata.ONJOYRb && pointer.posx >= grid_l - 4 && pointer.posx <= grid_r + 4 && pointer.posy >= grid_t - 2
                && pointer.posy <= grid_b + 2) {
            envelope_add_undo();
            move_point = 1;

            grav = env_current.selected_point;
            if (grav == 0) {
                min_move_x = 0;
            } else {
                min_move_x = env_current.env_point[env_current.selected_layer][grav - 1].x;
            }
            if (grav == env_current.nr_env_points[env_current.selected_layer] - 1) {
                max_move_x = 255;
            } else {
                max_move_x = env_current.env_point[env_current.selected_layer][grav + 1].x;
            }
        }
        if (move_point) {
            if (pointer.posy < grid_t) {
                update_pointer_pos((int) pointer.posx, grid_t);
            }
            if (pointer.posy > grid_b) {
                update_pointer_pos((int) pointer.posx, grid_b);
            }
            if (pointer.posx < grid_l) {
                update_pointer_pos(grid_l, (int) pointer.posy);
            }
            if (pointer.posx > grid_r) {
                update_pointer_pos(grid_r, (int) pointer.posy);
            }
            w = grid_r - grid_l;
            h = grid_b - grid_t;
            x = (int) (pointer.posx - grid_l);
            x = x * 255 / w;
            y = (int) (h - (pointer.posy - grid_t));
            y = y * 255 / h;

            if (x < min_move_x) {
                x = min_move_x;
            }
            if (x > max_move_x) {
                x = max_move_x;
            }
            if (y < 0) {
                y = 0;
            }
            if (y > 255) {
                y = 255;
            }
            if (env_current.env_point[env_current.selected_layer][env_current.selected_point].allow_x_move) {
                env_current.env_point[env_current.selected_layer][env_current.selected_point].x = x;
            }
            if (env_current.env_point[env_current.selected_layer][env_current.selected_point].allow_y_move) {
                env_current.env_point[env_current.selected_layer][env_current.selected_point].y = y;
            }
        }

        if (paddata.PADLup == 0 && paddata.PADLdown == 0 && paddata.PADLleft == 0 && paddata.PADLright == 0) {
            fine_tune = 0;
        }
        if (move_point == 0 && fine_tune == 0 && (paddata.PADLup || paddata.PADLdown || paddata.PADLleft
                || paddata.PADLright)) {
            envelope_add_undo();
            fine_tune = 1;

            grav = env_current.selected_point;
            if (grav == 0) {
                min_move_x = 0;
            } else {
                min_move_x = env_current.env_point[env_current.selected_layer][grav - 1].x;
            }
            if (grav == env_current.nr_env_points[env_current.selected_layer] - 1) {
                max_move_x = 255;
            } else {
                max_move_x = env_current.env_point[env_current.selected_layer][grav + 1].x;
            }
        }
        if (fine_tune) {
            x = env_current.env_point[env_current.selected_layer][env_current.selected_point].x;
            y = env_current.env_point[env_current.selected_layer][env_current.selected_point].y;

            if (env_current.env_point[env_current.selected_layer][env_current.selected_point].allow_y_move) {
                if (paddata.PADLup) {
                    y += 2;
                } else if (paddata.PADLdown) {
                    y -= 2;
                }
            }
            if (env_current.env_point[env_current.selected_layer][env_current.selected_point].allow_x_move) {
                if (paddata.PADLright) {
                    x++;
                } else if (paddata.PADLleft) {
                    x--;
                }
            }
            if (x < min_move_x) {
                x = min_move_x;
            }
            if (x > max_move_x) {
                x = max_move_x;
            }
            if (y < 0) {
                y = 0;
            }
            if (y > 255) {
                y = 255;
            }
            env_current.env_point[env_current.selected_layer][env_current.selected_point].x = x;
            env_current.env_point[env_current.selected_layer][env_current.selected_point].y = y;
        }

        if (riff_envelope_yn == 0 && pointer.posx >= grid_l - 4 && pointer.posx <= grid_r + 4
                && pointer.posy >= layer_t && pointer.posy <= layer_b) {
            this_layer = (int) ((pointer.posx - grid_l) * 6.0f / (grid_r - grid_l));
            if (this_layer >= 6) {
                this_layer = 5;
            }
            sprintf(the_hint[0], "%s %d", Translate(39), this_layer + 1);
            if (paddata.ONJOYRb) {
                env_current.selected_layer = this_layer;
                env_current.selected_point = 0;
                SoundFXPlay(15);
            }
        }

        if (paddata.OFFPADstart && envelope_type < 100 && riff_envelope_yn == 0 && over_note) {
            update_note_envelopes(over_note, over_note_start);
            SS_play_riff_edit(over_note_start, the_position, 0, over_note_start + 1, over_note_key, over_note_key);
            previewed = 1;
        }
    }

    if (over_note && over_note_start + 1 <= ss_vb_update.riff_position) {
        SS_stop_preview_riff();
    }

    Draw_Screen();
    pad_icons(TRACK_LEFT, TRACK_TOP, TRACK_WIDTH);
    Draw_Envelope_Grid(envelope_type);
    if (riff_envelope_yn) {
        Draw_Envelope_Line(envelope_type, 0);
    } else {
        Draw_Envelope_Line(envelope_type, 1);
        Draw_Envelope_Line(envelope_type, 0);
    }
    Draw_Track_Border();
    update_pointer();

    if (fine_tune || move_point) {
        oe = envelopemenu->focus;
        envelopemenu->focus = 0;
        process_menu(envelopemenu, 1, &paddata);
        envelopemenu->focus = oe;

        ob = BtnMenu->focus;
        BtnMenu->focus = 0;
        process_menu(BtnMenu, 1, &paddata);
        BtnMenu->focus = ob;
    } else {
        process_menu(BtnMenu, 1, &paddata);
        process_menu(envelopemenu, 1, &paddata);
    }
}

/*
================
preset_loop

One frame of the preset list
================
*/
void preset_loop(void)
{
    process_menu(BtnMenu, 1, &paddata);
    process_menu(presetmenu, 1, &paddata);
    if (gamemode != preset_loop) {
        return;
    }

    Draw_Screen();
    pad_icons(TRACK_LEFT, TRACK_TOP, TRACK_WIDTH);
    Draw_Preset_List();
    Draw_Track_Border();
    update_pointer();

    if (pointer.posx >= preset_l && pointer.posx <= preset_r && pointer.posy >= preset_t && pointer.posy <= preset_b
            && paddata.OFFJOYRb) {
        Do_Preset();
    }

    if (paddata.ONPADLup && top_of_list > 0) {
        top_of_list--;
        list_offset = -(mainfont.char_info->h / 2);
        list_offset_incr = 2;
    }
    if (paddata.ONPADLdown && stop_scroll_down == 0) {
        list_offset_incr = -2;
    }
}

/*
================
envelope_editor

Opens the editor for the riff (riff_envelope_yn), for the note under the pointer or for the selected notes:
reads the envelope, builds the two menus and sets gamemode to envelope_loop
================
*/
void envelope_editor(void)
{
    int x;
    int y;
    int i;
    int j;
    CELL *jumpto;

    printf("\n### ENVELOPE EDITOR INIT STARTS...\n");
    if (riff_envelope_yn) {
        printf("### RIFF NR = %d\n", envelope_riff_nr);
    } else if (over_note) {
        printf("### NOTE NR = %d\n", over_note->note_nr);
    } else {
        printf("### SELECTION (%d NOTES)\n", multi_note_count);
    }

    if (envelope_type == 0) {
        y_axis_offset = 0;
        printf("### CHOSEN: VOLUME ENVELOPE\n");
    } else if (envelope_type == 1) {
        y_axis_offset = 127;
        printf("### CHOSEN: PITCH ENVELOPE\n");
    } else if (envelope_type == 2) {
        y_axis_offset = 127;
        printf("### CHOSEN: PAN ENVELOPE\n");
    } else if (envelope_type == 101) {
        y_axis_offset = 0;
        printf("### CHOSEN: VOLUME OVER TIME\n");
    } else if (envelope_type == 102) {
        y_axis_offset = 0;
        printf("### CHOSEN: OFFSET OVER TIME\n");
    } else if (envelope_type == 103) {
        y_axis_offset = 127;
        printf("### CHOSEN: PAN OVER TIME\n");
    } else {
        printf("### CHOSEN ENVELOPE: UNKNOWN\n");
        return;
    }
    note_volume_scale = 40;

    if (riff_envelope_yn == 0) {
        if (over_note) {
            SS_get_envelope(over_note->note_nr, envelope_type, (int) SS_envelope_comms);

            for (j = 0; j < 6; j++) {
                env_current.nr_env_points[j] = SS_envelope_comms[j].nrpoints;

                if (env_current.nr_env_points[j] == 0) {
                    env_current.nr_env_points[j] = 2;
                    env_current.high_value[j] = env_current.high_value[0];
                    env_current.low_value[j] = env_current.low_value[0];
                    env_current.calls[j] = env_current.calls[0];
                    env_current.looping[j] = env_current.looping[0];

                    env_current.env_point[j][0].x = 0;
                    env_current.env_point[j][0].y = y_axis_offset;
                    env_current.env_point[j][0].allow_del = 0;
                    env_current.env_point[j][0].allow_x_move = 0;
                    env_current.env_point[j][0].allow_y_move = 1;
                    env_current.env_point[j][1].x = 255;
                    env_current.env_point[j][1].y = y_axis_offset;
                    env_current.env_point[j][1].allow_del = 0;
                    env_current.env_point[j][1].allow_x_move = 0;
                    env_current.env_point[j][1].allow_y_move = 1;
                } else {
                    env_current.high_value[j] = SS_envelope_comms[j].HighValue;
                    env_current.low_value[j] = SS_envelope_comms[j].LowValue;
                    env_current.calls[j] = SS_envelope_comms[j].NrCalls;
                    env_current.looping[j] = SS_envelope_comms[j].loop;
                    for (i = 0; i < env_current.nr_env_points[j]; i++) {
                        env_current.env_point[j][i].x = SS_envelope_comms[j].points[i].offset * 255
                                / SS_envelope_comms[j].NrCalls;
                        env_current.env_point[j][i].y = SS_envelope_comms[j].points[i].value * 255
                                / (SS_envelope_comms[j].HighValue - SS_envelope_comms[j].LowValue);
                        env_current.env_point[j][i].y += y_axis_offset;
                        env_current.env_point[j][i].allow_del = i > 0 && i < env_current.nr_env_points[j] - 1;
                        env_current.env_point[j][i].allow_x_move = i > 0 && i < env_current.nr_env_points[j] - 1;
                        env_current.env_point[j][i].allow_y_move = 1;
                    }
                }

                if (envelope_type == 0) {
                    env_current.env_point[j][env_current.nr_env_points[j] - 1].allow_y_move = 0;
                }
            }
            memcpy(&env_orig, &env_current, sizeof(env_orig));
        } else if (!over_note) {
            for (j = 0; j < 6; j++) {
                env_current.nr_env_points[j] = 2;
                env_current.looping[j] = 0;
                env_current.calls[j] = 100;

                if (envelope_type == 0 || envelope_type == 101 || envelope_type == 102) {
                    env_current.high_value[j] = 0x1000;
                    env_current.low_value[j] = 0;
                } else if (envelope_type == 1) {
                    env_current.high_value[j] = 128;
                    env_current.low_value[j] = -128;
                } else if (envelope_type == 2 || envelope_type == 103) {
                    env_current.high_value[j] = 0x1000;
                    env_current.low_value[j] = -0x1000;
                }
                env_current.env_point[j][0].x = 0;
                env_current.env_point[j][0].y = y_axis_offset;
                env_current.env_point[j][0].allow_del = 0;
                env_current.env_point[j][0].allow_x_move = 0;
                env_current.env_point[j][0].allow_y_move = 1;
                env_current.env_point[j][1].x = 255;
                env_current.env_point[j][1].y = y_axis_offset;
                env_current.env_point[j][1].allow_del = 0;
                env_current.env_point[j][1].allow_x_move = 0;
                env_current.env_point[j][1].allow_y_move = 1;
            }
            if (envelope_type == 0) {
                env_current.env_point[0][0].y = 255;
            }
        }
    } else {
        SS_get_riff_envelope(envelope_riff_nr, (int) SS_envelope_comms);
        env_current.nr_env_points[0] = SS_envelope_comms[0].nrpoints;
        env_current.high_value[0] = SS_envelope_comms[0].HighValue;
        env_current.low_value[0] = SS_envelope_comms[0].LowValue;
        env_current.calls[0] = SS_envelope_comms[0].NrCalls;
        env_current.looping[0] = SS_envelope_comms[0].loop;
        for (i = 0; i < env_current.nr_env_points[0]; i++) {
            env_current.env_point[0][i].x = SS_envelope_comms[0].points[i].offset * 255 / SS_envelope_comms[0].NrCalls;
            env_current.env_point[0][i].y = SS_envelope_comms[0].points[i].value * 255
                    / (SS_envelope_comms[0].HighValue - SS_envelope_comms[0].LowValue);
            env_current.env_point[0][i].y += y_axis_offset;
            env_current.env_point[0][i].allow_del = i > 0 && i < env_current.nr_env_points[0] - 1;
            env_current.env_point[0][i].allow_x_move = i > 0 && i < env_current.nr_env_points[0] - 1;
            env_current.env_point[0][i].allow_y_move = 1;
        }
    }

    if (envelopemenu) {
        menu_finish(envelopemenu);
    }
    envelopemenu = create_menu("Envelope Menu", 1, 1, 1, 0, 0, Null_fnc, Delete_Point, Envelope_Cancel, Envelope_Ok,
            Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc,
            Null_fnc, Null_fnc, 0, 0, 0, 640, 0, 256, 0, 0, 0);

    envelopemenu->min_mvy = 0;
    envelopemenu->max_mvy = 0;
    envelopemenu->min_mvx = 0;
    envelopemenu->max_mvx = 0;

    x = TRACK_LEFT;
    y = TRACK_TOP;
    loop_icon = NULL;

    if (riff_envelope_yn == 0) {
        if (envelope_type < 100) {
            addcell(envelopemenu, Get_Preset, 0, 24, 12, x, y, (void *) 92, NULL, 4, Draw_Envelope_Icons, NULL, NULL,
                    NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
            update_icon_pos(&x, &y);
        }
        addcell(envelopemenu, Add_Point, 0, 24, 12, x, y, (void *) 83, NULL, 4, Draw_Envelope_Icons, NULL, NULL, NULL,
                NULL, 128, 128, 128, 1, 0, 2, NULL);
        update_icon_pos(&x, &y);
        addcell(envelopemenu, Delete_Point, 0, 24, 12, x, y, (void *) 95, NULL, 4, Draw_Envelope_Icons, NULL, NULL,
                NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
        update_icon_pos(&x, &y);
        if (envelope_type < 100) {
            addcell(envelopemenu, Reset_Envelope, 0, 24, 12, x, y, (void *) 84, NULL, 4, Draw_Envelope_Icons, NULL,
                    NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
            update_icon_pos(&x, &y);
        }
    }

    addcell(envelopemenu, Flat_Envelope, 0, 24, 12, x, y, (void *) 61, NULL, 4, Draw_Envelope_Icons, NULL, NULL, NULL,
            NULL, 128, 128, 128, 1, 0, 2, NULL);
    update_icon_pos(&x, &y);

    if (envelope_type < 10 && riff_envelope_yn == 0) {
        loop_icon = addcell(envelopemenu, Toggle_Looping, 0, 24, 12, x, y, (void *) 86, NULL, 4, Draw_Envelope_Icons,
                NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
        update_icon_pos(&x, &y);
        addcell(envelopemenu, IncreaseX, 0, 24, 12, x, y, (void *) 69, NULL, 4, Draw_Envelope_Icons, NULL, NULL, NULL,
                NULL, 128, 128, 128, 1, 0, 2, NULL);
        update_icon_pos(&x, &y);
        addcell(envelopemenu, DecreaseX, 0, 24, 12, x, y, (void *) 54, NULL, 4, Draw_Envelope_Icons, NULL, NULL, NULL,
                NULL, 128, 128, 128, 1, 0, 2, NULL);
        update_icon_pos(&x, &y);
    }
    if (envelope_type == 1) {
        addcell(envelopemenu, IncreaseY, 0, 24, 12, x, y, (void *) 70, NULL, 4, Draw_Envelope_Icons, NULL, NULL, NULL,
                NULL, 128, 128, 128, 1, 0, 2, NULL);
        update_icon_pos(&x, &y);
        addcell(envelopemenu, DecreaseY, 0, 24, 12, x, y, (void *) 55, NULL, 4, Draw_Envelope_Icons, NULL, NULL, NULL,
                NULL, 128, 128, 128, 1, 0, 2, NULL);
        update_icon_pos(&x, &y);
    }

    jumpto = addcell(envelopemenu, Envelope_Cancel, 0, 24, 12, x, y, (void *) 45, NULL, 4, Draw_Envelope_Icons, NULL,
            NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    update_icon_pos(&x, &y);
    addcell(envelopemenu, Envelope_Ok, 0, 24, 12, x, y, (void *) 80, NULL, 4, Draw_Envelope_Icons, NULL, NULL, NULL,
            NULL, 128, 128, 128, 1, 0, 2, NULL);

    if (presetmenu) {
        menu_finish(presetmenu);
    }
    presetmenu = create_menu("Preset Menu", 1, 1, 1, 0, 0, Null_fnc, Null_fnc, Preset_Cancel, Null_fnc, Null_fnc,
            Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc,
            Null_fnc, 0, 0, 0, 640, 0, 256, 0, 0, 0);

    presetmenu->min_mvy = 0;
    presetmenu->max_mvy = 0;
    presetmenu->min_mvx = 0;
    presetmenu->max_mvx = 0;

    addcell(presetmenu, Preset_Cancel, 0, 24, 12, TRACK_LEFT, TRACK_TOP, (void *) 45, NULL, 4, Draw_Envelope_Icons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);

    nr_presets = 0;
    if (envelope_type == 0) {
        nr_presets = 5;
        strcpy(preset[0], "Long Release");
        preset_fn[0] = set_volume_long_release;
        strcpy(preset[1], "Smooth Ends");
        preset_fn[1] = set_volume_smooth_ends;
        strcpy(preset[2], "Smooth In");
        preset_fn[2] = set_volume_smooth_in;
        strcpy(preset[3], "Smooth Release");
        preset_fn[3] = set_volume_smooth_release;
        strcpy(preset[4], "Super Gate");
        preset_fn[4] = set_volume_super_gate;
    } else if (envelope_type == 2) {
        nr_presets = 11;
        strcpy(preset[0], "Sine Curve");
        preset_fn[0] = set_pan_sine_curve;
        strcpy(preset[1], "Double Sine Curve");
        preset_fn[1] = set_pan_double_sine_curve;
        strcpy(preset[2], "Sharp Left To Right");
        preset_fn[2] = set_pan_sharp_left_to_right;
        strcpy(preset[3], "Double Sharp Left To Right");
        preset_fn[3] = set_pan_double_sharp_left_to_right;
        strcpy(preset[4], "100% Right To 100% Left");
        preset_fn[4] = set_pan_minus_100_to_plus_100;
        strcpy(preset[5], "100% Left To 100% Right");
        preset_fn[5] = set_pan_plus_100_to_minus_100;
        strcpy(preset[6], "100% Left");
        preset_fn[6] = set_pan_plus_100;
        strcpy(preset[7], "50% Left");
        preset_fn[7] = set_pan_plus_50;
        strcpy(preset[8], "0%");
        preset_fn[8] = set_pan_0;
        strcpy(preset[9], "50% Right");
        preset_fn[9] = set_pan_minus_50;
        strcpy(preset[10], "100% Right");
        preset_fn[10] = set_pan_minus_100;
    } else if (envelope_type == 1) {
        nr_presets = 5;
        strcpy(preset[0], "100%");
        preset_fn[0] = set_pitch_plus_100;
        strcpy(preset[1], "50%");
        preset_fn[1] = set_pitch_plus_50;
        strcpy(preset[2], "0%");
        preset_fn[2] = set_pitch_0;
        strcpy(preset[3], "-50%");
        preset_fn[3] = set_pitch_minus_50;
        strcpy(preset[4], "-100%");
        preset_fn[4] = set_pitch_minus_100;
    }
    if (loop_icon) {
        if (env_current.looping[0]) {
            loop_icon->dataptr1 = (void *) 90;
        } else {
            loop_icon->dataptr1 = (void *) 57;
        }
    }

    oldfreeze_x = freeze_x;
    envoldmode = gamemode;
    freeze_x = 0;
    gamemode = envelope_loop;

    selected_preset = 0;
    list_offset_incr = 0;
    list_offset = 0;
    top_of_list = 0;
    stop_scroll_down = 0;

    envelope_changed = 0;
    previewed = 0;

    env_current.selected_layer = 0;
    env_current.selected_point = 0;
    memcpy(&env_previous, &env_current, sizeof(env_previous));
    envelope_undo_available = 0;

    update_pointer_pos(jumpto->x + jumpto->w / 2, jumpto->y + jumpto->h / 2);
    printf("### ENVELOPE EDITOR INIT COMPLETE\n");
}
