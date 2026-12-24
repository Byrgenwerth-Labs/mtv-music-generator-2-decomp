// diamond.c -- the diamond: the menu of icons that opens at the pointer, and what each icon does.
// Which icons it has depends on where the pointer is: a riff, a track header, a note or an instrument.

#include "common.h"

MENU *diamond_menu = NULL;
int diamond_fadeval = 0;
int track_edit_orig_posx;
int track_edit_orig_posy;
int riff_edit_orig_posx;
int riff_edit_orig_posy;
TRACK_HEADER *the_th;
TRACK_COLUMN *the_tc;
int the_position;
char icon_hint[14][80];
int icon_type[14];
int DONT_LOAD;
RIFF *the_riff;
int on_music_column;
int on_video_column;
int on_header;
int diamond_posx;
int diamond_posy;
RIFF *pointer_riff;

/*
================
delete_riff_selection

Does nothing: it only names the undo entry of a deleted riff selection
================
*/
void delete_riff_selection(void)
{
}

/*
================
cut_riff_selection

Does nothing: it only names the undo entry of a cut riff selection
================
*/
void cut_riff_selection(void)
{
}

/*
================
paste_riff_selection

Does nothing
================
*/
void paste_riff_selection(void)
{
}

/*
================
Progress_bar

Draws the message box that is up with a bar filled to percent, over frames of its own,
and returns once no message is up
================
*/
void Progress_bar(int percent)
{
    int w;
    int h;
    int x;
    int y;
    int w2;
    int out;
    char s[20];

    if (percent < 0) {
        percent = 0;
    }
    if (percent > 100) {
        percent = 100;
    }
    sprintf(s, "%d%%", percent);

    music3procstat = 1;

    out = 0;
    while (out == 0) {
        gamemode();

        if (message.message_up) {
            out = show_message(message.text, message.okbtn, message.cancbtn, message.x, message.y, NULL, NULL);

            w = message_tw - 20;
            h = 12;
            x = message.x + message_tx + 10;
            y = message.y + message_ty + message_th - 5 - h;
            RectPacketShaded(x << 4, y << 4, (x + w) << 4, (y + h) << 4, 18000, 0, 0, 0, 0, 0, 0, 31, 31);

            w2 = w * percent / 100;
            RectPacketShaded(x << 4, y << 4, (x + w2) << 4, (y + h) << 4, 18001, 225, 0, 0, 225, 0, 0, 127, 127);

            FontCentre(&mainfont, s, x, x + w, y - 2, 18002, 1.0f, 0);
        } else {
            out = 1;
        }
        sceGsSyncV(0);
        FrameEnd();
        FrameBegin();
    }

    music3procstat = 0;
}

/*
================
exit_diamond

Closes the diamond. Unless it was only tried (init_diamond with dont_load), the menu under it
gets the focus back and the popup and note selection end
================
*/
void exit_diamond(void)
{
    run_diamond = 0;
    if (DONT_LOAD == 0) {
        BtnMenu->focus = 1;
        popup_mode = -1;
        note_selecting = 0;
        last_note_nr = 0;
    }
    if (diamond_menu) {
        menu_finish(diamond_menu);
        diamond_menu = NULL;
    }
    init_gravity_against_pointer();
}

/*
================
exit_diamond_sfx

The cancel button: closes the diamond with a sound and puts the pointer back where it was
================
*/
void exit_diamond_sfx(void)
{
    SoundFXPlay(17);
    exit_diamond();
    update_pointer_pos(diamond_posx, diamond_posy);
}

/*
================
diamond_rand_colour

Gives the riff one of the 16 colours of its type, at random
================
*/
void diamond_rand_colour(void)
{
    int c;
    int r;
    int g;
    int b;

    c = rand() % 16;
    switch (the_riff->type) {
    case 0:
        r = r_colour[c].r;
        g = r_colour[c].g;
        b = r_colour[c].b;
        break;
    case 1:
        r = b_colour[c].r;
        g = b_colour[c].g;
        b = b_colour[c].b;
        break;
    case 2:
        r = g_colour[c].r;
        g = g_colour[c].g;
        b = g_colour[c].b;
        break;
    case 3:
        r = y_colour[c].r;
        g = y_colour[c].g;
        b = y_colour[c].b;
        break;
    case 4:
        r = r_colour[c].r;
        g = r_colour[c].g;
        b = r_colour[c].b;
        break;
    case 5:
        r = b_colour[c].r;
        g = b_colour[c].g;
        b = b_colour[c].b;
        break;
    case 6:
        r = g_colour[c].r;
        g = g_colour[c].g;
        b = g_colour[c].b;
        break;
    case 7:
        r = y_colour[c].r;
        g = y_colour[c].g;
        b = y_colour[c].b;
        break;
    default:
        r = 128;
        g = 128;
        b = 128;
        break;
    }

    the_riff->r = r;
    the_riff->g = g;
    the_riff->b = b;

    update_pointer_pos(diamond_posx, diamond_posy);
    exit_diamond();
}

/*
================
diamond_song_rand_colour

Gives every riff of the riff palette a new colour
================
*/
void diamond_song_rand_colour(void)
{
    int i;

    for (i = 0; i < 1000; i++) {
        if (riff_palette->track_column->riff[i]) {
            the_riff = riff_palette->track_column->riff[i];
            diamond_rand_colour();
        }
    }
}

/*
================
diamond_video_rand_colour

Gives every riff of the video palette a new colour
================
*/
void diamond_video_rand_colour(void)
{
    int i;

    for (i = 0; i < 1000; i++) {
        if (video_palette->track_column->riff[i]) {
            the_riff = video_palette->track_column->riff[i];
            diamond_rand_colour();
        }
    }
}

/*
================
diamond_delete_track

Deletes every riff of the track, as one step of the undo history
================
*/
void diamond_delete_track(void)
{
    int i;
    int numdeleted;

    numdeleted = 0;
    for (i = 0; i < 1000; i++) {
        if (the_tc->riff[i]) {
            if (numdeleted == 0) {
                create_undo_hist(delete_riff_selection, the_th, the_tc, the_tc->riff[i], i, NULL);
            } else {
                create_undo_hist_bd(delete_riff, the_th, the_tc, the_tc->riff[i], i, NULL);
            }
            delete_riff(the_th, the_tc, i, 0, 1);
            numdeleted++;
        }
    }
    exit_diamond();
    update_pointer_pos(diamond_posx, diamond_posy);
}

/*
================
diamond_fullscreen_video

Shows the video track under the pointer full screen
================
*/
void diamond_fullscreen_video(void)
{
    current_video_track = the_position - 1;
    do_full_screen();
    exit_diamond();
}

/*
================
reset_envelopes

Sets the note back to its default values
================
*/
void reset_envelopes(void)
{
    SS_reset_note_to_default();
    exit_diamond();
    update_pointer_pos(diamond_posx, diamond_posy);
}

/*
================
auto_generate_video

Asks, then makes a video. The demo version only says that it can't
================
*/
void auto_generate_video(void)
{
    exit_diamond();

    if (COVERMOUNT_DEMO) {
        show_message(Translate(390), 1, 0, 0, 0, NULL, NULL);
        return;
    }
    show_message(Translate(442), 1, 1, 0, 0, NULL, init_auto_generate_video);
}

/*
================
optimise_riff_palette_accept

Removes from the riff palette every riff that no track uses, closes the gaps,
then goes on to the unused samples
================
*/
void optimise_riff_palette_accept(void)
{
    TRACK_HEADER *th;
    TRACK_COLUMN *tc;
    int i;
    int r;
    char found;
    float nr_riffs = 0.0f;
    float progress_dist = 0.0f;
    float curr_progress = 0.0f;

    SS_stop_song();

    clear_undo_buffers(1, 1);

    nr_riffs = 0.0f;
    for (i = 0; i < 1000; i++) {
        if (riff_palette->track_column->riff[i]) {
            nr_riffs += 1.0f;
        }
    }
    if (nr_riffs == 0.0f) {
        kill_message();
        optimise_sample_palette_accept();
        return;
    }
    show_message(Translate(384), 0, 0, -1, -1, NULL, NULL);

    progress_dist = 100.0f / nr_riffs;

    for (i = 0; i < 1000; i++) {
        if (!riff_palette->track_column->riff[i]) {
            continue;
        }
        curr_progress += progress_dist;
        Progress_bar(curr_progress);

        found = 0;
        th = rhythm_track;
        while (th != wave_track) {
            tc = th->track_column;
            while (tc) {
                for (r = 0; r < 1000; r++) {
                    if (!tc->riff[r]) {
                        continue;
                    }
                    if (tc->riff[r] == riff_palette->track_column->riff[i]) {
                        found = 1;
                        break;
                    }
                }

                if (found) {
                    break;
                }
                tc = tc->next_column;
            }
            if (found) {
                break;
            }
            th = th->next_th;
        }
        if (found == 0) {
            delete_riff(riff_palette, riff_palette->track_column, i, 0, 0);
        }
    }

    riff_palette->scroll_y = 0;
    riff_palette->topriff = 0;
    remove_gaps_from_column(riff_palette->track_column);
    kill_message();
    clear_undo_buffers(1, 1);
    video_palette->scroll_y = 0;
    video_palette->topriff = 0;

    optimise_sample_palette_accept();
}

/*
================
optimise_riff_palette

Asks before the riff palette is optimised
================
*/
void optimise_riff_palette(void)
{
    exit_diamond();
    show_message(Translate(254), 1, 1, -1, -1, NULL, optimise_riff_palette_accept);
}

/*
================
optimise_video_palette_accept

Removes from the video palette every riff that no video track uses and closes the gaps
================
*/
void optimise_video_palette_accept(void)
{
    TRACK_HEADER *th;
    TRACK_COLUMN *tc;
    int i;
    int r;
    char found;
    float nr_riffs;
    float progress_dist;
    float curr_progress;

    nr_riffs = 0.0f;
    progress_dist = 0.0f;
    curr_progress = 0.0f;

    clear_undo_buffers(1, 1);

    for (i = 0; i < 1000; i++) {
        if (video_palette->track_column->riff[i]) {
            nr_riffs += 1.0f;
        }
    }
    if (nr_riffs == 0.0f) {
        kill_message();
        exit_diamond();
        return;
    }
    show_message(Translate(385), 0, 0, -1, -1, NULL, NULL);

    progress_dist = 100.0f / nr_riffs;

    for (i = 0; i < 1000; i++) {
        if (!video_palette->track_column->riff[i]) {
            continue;
        }
        found = 0;

        curr_progress += progress_dist;
        Progress_bar(curr_progress);

        th = wave_track;
        while (th) {
            tc = th->track_column;
            while (tc) {
                for (r = 0; r < 1000; r++) {
                    if (!tc->riff[r]) {
                        continue;
                    }
                    if (tc->riff[r] == video_palette->track_column->riff[i]) {
                        found = 1;
                        break;
                    }
                }

                if (found) {
                    break;
                }
                tc = tc->next_column;
            }
            if (found) {
                break;
            }
            th = th->next_th;
        }

        if (found == 0) {
            delete_riff(video_palette, video_palette->track_column, i, 0, 0);
            free_marked_riff();
        }
    }

    video_palette->scroll_y = 0;
    video_palette->topriff = 0;
    remove_gaps_from_column(video_palette->track_column);
    kill_message();
    riff_palette->scroll_y = 0;
    riff_palette->topriff = 0;

    exit_diamond();
}

/*
================
optimise_video_palette

Asks before the video palette is optimised
================
*/
void optimise_video_palette(void)
{
    exit_diamond();
    show_message(Translate(256), 1, 1, -1, -1, NULL, optimise_video_palette_accept);
}

/*
================
optimise_sample_palette_accept

Deletes the samples that are not used. Instrument 0 is not looked at
================
*/
void optimise_sample_palette_accept(void)
{
    int i;
    int used;

    clear_undo_buffers(1, 1);

    show_message(Translate(386), 0, 0, -1, -1, NULL, NULL);

    for (i = 99; i > 0; i--) {
        if (instrument[i].inst_nr != -1) {
            used = SS_is_sample_used(i);
            if (used == 0) {
                SS_delete_sample_optimise(i);
                instrument[i].inst_nr = -1;
                if (curr_inst == &instrument[i]) {
                    curr_inst = NULL;
                }
            }
        }
        if (i % 5 == 0) {
            Progress_bar(101 - i);
        }
    }

    kill_message();
    exit_diamond();
}

/*
================
optimise_sample_palette

Asks before the unused samples are deleted
================
*/
void optimise_sample_palette(void)
{
    exit_diamond();
    show_message(Translate(255), 1, 1, -1, -1, NULL, optimise_sample_palette_accept);
}

/*
================
clear_all_music_accept

Clears all the music and puts the default riffs back
================
*/
void clear_all_music_accept(void)
{
    clear_all_data(1, 0);
    init_default_riffs();
}

/*
================
clear_all_music

Asks before all the music is cleared
================
*/
void clear_all_music(void)
{
    exit_diamond();
    show_message(Translate(246), 1, 1, -1, -1, NULL, clear_all_music_accept);
}

/*
================
clear_all_video_accept

Clears all the video
================
*/
void clear_all_video_accept(void)
{
    clear_all_data(0, 1);
    exit_diamond();
}

/*
================
clear_all_video

Asks before all the video is cleared
================
*/
void clear_all_video(void)
{
    exit_diamond();
    show_message(Translate(247), 1, 1, -1, -1, NULL, clear_all_video_accept);
}

/*
================
diamond_real_time_record

Plays the riff and records into the selected rows
================
*/
void diamond_real_time_record(void)
{
    int temp;

    real_time_rec_mode = 1;
    real_time_rec_start = selecty0;
    real_time_rec_end = selecty1;
    if (real_time_rec_start > real_time_rec_end) {
        temp = real_time_rec_start;
        real_time_rec_start = real_time_rec_end;
        real_time_rec_end = temp;
    }
    init_play_song(riffmenu);
    exit_diamond();
}

/*
================
diamond_downgrade_sample

Loads the sample at the next lower rate, 44 to 22 or 22 to 11 kHz
================
*/
void diamond_downgrade_sample(void)
{
    if (!over_inst) {
        return;
    }
    if (over_inst->sample_rate == 44) {
        over_inst->sample_rate = 22;
        over_inst->fullpath[8] = '2';
        over_inst->fullpath[9] = '2';
    } else if (over_inst->sample_rate == 22) {
        over_inst->sample_rate = 11;
        over_inst->fullpath[8] = '1';
        over_inst->fullpath[9] = '1';
    } else {
        return;
    }
    SS_comms_load_vag(over_inst->fullpath, over_inst->inst_nr, 0);
    update_pointer_pos(diamond_posx, diamond_posy);
    exit_diamond();
}

/*
================
diamond_upgrade_sample

Loads the sample at the next higher rate, 11 to 22 or 22 to 44 kHz
================
*/
void diamond_upgrade_sample(void)
{
    if (!over_inst) {
        return;
    }
    if (over_inst->sample_rate == 11) {
        over_inst->sample_rate = 22;
        over_inst->fullpath[8] = '2';
        over_inst->fullpath[9] = '2';
    } else if (over_inst->sample_rate == 22) {
        over_inst->sample_rate = 44;
        over_inst->fullpath[8] = '4';
        over_inst->fullpath[9] = '4';
    } else {
        return;
    }
    SS_comms_load_vag(over_inst->fullpath, over_inst->inst_nr, 0);
    update_pointer_pos(diamond_posx, diamond_posy);
    exit_diamond();
}

/*
================
replace_sample_accept

Opens the library to pick the sample that replaces the one chosen
================
*/
void replace_sample_accept(void)
{
    update_pointer_pos(diamond_posx, diamond_posy);
    the_library = 999;
    riff_library();
}

/*
================
diamond_replace_sample

Asks before the sample under the pointer is replaced
================
*/
void diamond_replace_sample(void)
{
    if (!over_inst) {
        return;
    }
    replace_position = over_inst->inst_nr;

    exit_diamond();
    show_message(Translate(403), 1, 1, -1, -1, NULL, replace_sample_accept);
}

/*
================
diamond_delete_note_selection

Deletes the selected notes
================
*/
void diamond_delete_note_selection(void)
{
    delete_note_selection_from_diamond(0);
    exit_diamond();
}

/*
================
diamond_copy_note_selection

Picks up a copy of the selected notes
================
*/
void diamond_copy_note_selection(void)
{
    copy_note_selection_from_diamond();
    curr_inst = NULL;
    exit_diamond();
}

/*
================
diamond_cut_note_selection

Picks up the selected notes and deletes them
================
*/
void diamond_cut_note_selection(void)
{
    copy_note_selection_from_diamond();
    delete_note_selection_from_diamond(1);
    curr_inst = NULL;
    exit_diamond();
}

/*
================
diamond_auto_chord

Opens the auto chord
================
*/
void diamond_auto_chord(void)
{
    arpegiator_flag = 0;
    init_auto_chord();
    exit_diamond();
}

/*
================
diamond_delete_note

Deletes the note under the pointer
================
*/
void diamond_delete_note(void)
{
    delete_note_from_diamond();
    exit_diamond();
    update_pointer_pos(diamond_posx, diamond_posy);
}

/*
================
diamond_copy_note

Picks up a copy of the note
================
*/
void diamond_copy_note(void)
{
    copy_note_from_diamond();
    exit_diamond();
    update_pointer_pos(diamond_posx, diamond_posy);
}

/*
================
diamond_cut_note

Picks up the note and deletes it
================
*/
void diamond_cut_note(void)
{
    copy_note_from_diamond();
    delete_note_from_diamond();
    exit_diamond();
    update_pointer_pos(diamond_posx, diamond_posy);
}

/*
================
diamond_sample_editor

Opens the sample editor
================
*/
void diamond_sample_editor(void)
{
    sample_editor();
    exit_diamond();
}

/*
================
diamond_note_volume

Opens the envelope editor for the volume of the note or the selection
================
*/
void diamond_note_volume(void)
{
    riff_envelope_yn = 0;
    if (note_selecting) {
        copy_note_selection_from_diamond();
        over_note = NULL;
    } else {
        copy_note_from_diamond();
    }
    envelope_type = 0;
    envelope_editor();
    exit_diamond();
}

/*
================
diamond_note_pitch

Opens the envelope editor for the pitch of the note or the selection
================
*/
void diamond_note_pitch(void)
{
    riff_envelope_yn = 0;
    if (note_selecting) {
        copy_note_selection_from_diamond();
        over_note = NULL;
    } else {
        copy_note_from_diamond();
    }
    envelope_type = 1;
    envelope_editor();
    exit_diamond();
}

/*
================
diamond_note_pan

Opens the envelope editor for the pan of the note or the selection
================
*/
void diamond_note_pan(void)
{
    riff_envelope_yn = 0;
    if (note_selecting) {
        copy_note_selection_from_diamond();
        over_note = NULL;
    } else {
        copy_note_from_diamond();
    }
    envelope_type = 2;
    envelope_editor();
    exit_diamond();
}

/*
================
diamond_note_parameters

Opens the parameters of the note or the selection
================
*/
void diamond_note_parameters(void)
{
    if (note_selecting) {
        copy_note_selection_from_diamond();
        over_note = NULL;
    } else {
        copy_note_from_diamond();
    }
    note_params();
    exit_diamond();
}

/*
================
diamond_note_volume_over_time

Opens the envelope editor for a volume change over the selected notes
================
*/
void diamond_note_volume_over_time(void)
{
    riff_envelope_yn = 0;
    if (note_selecting) {
        copy_note_selection_from_diamond();
        over_note = NULL;
    }
    envelope_type = 101;
    envelope_editor();
    exit_diamond();
}

/*
================
diamond_note_offset_over_time

Opens the envelope editor for a change of the sample start over the selected notes
================
*/
void diamond_note_offset_over_time(void)
{
    riff_envelope_yn = 0;
    if (note_selecting) {
        copy_note_selection_from_diamond();
        over_note = NULL;
    }
    envelope_type = 102;
    envelope_editor();
    exit_diamond();
}

/*
================
diamond_note_pan_over_time

Opens the envelope editor for a pan change over the selected notes
================
*/
void diamond_note_pan_over_time(void)
{
    riff_envelope_yn = 0;
    if (note_selecting) {
        copy_note_selection_from_diamond();
        over_note = NULL;
    }
    envelope_type = 103;
    envelope_editor();
    exit_diamond();
}

/*
================
diamond_humanise

Moves the volume and the sample start of each selected note a little, at random
================
*/
void diamond_humanise(void)
{
    int this_sample_offset;
    int this_repeat;
    int this_volume_scale;
    int this_volume;
    int i;
    int new_note_nr;
    int sample_size;
    int m;
    SS_NOTE humanise_note;

    clear_undo_buffers(0, 1);

    copy_note_selection_from_diamond();

    for (i = 0; i < multi_note_count; i++) {
        SS_get_note_structure(multi_note[i].orig_note->note_nr, (int) &humanise_note);

        this_volume_scale = 40;
        if (humanise_note.volume == 0x1000) {
            this_volume = 100;
        } else if (humanise_note.volume == 0) {
            this_volume = 0;
        } else {
            this_volume = humanise_note.volume / this_volume_scale;
        }
        this_sample_offset = humanise_note.sample_offset;
        this_repeat = humanise_note.retrigger;

        this_volume += rand() % 20 - 10;
        if (this_volume < 0) {
            this_volume = 0;
        }
        if (this_volume > 100) {
            this_volume = 100;
        }

        this_sample_offset = humanise_note.sample_offset;
        this_sample_offset = CalcPCMSize(this_sample_offset) / 2;
        this_sample_offset += (rand() % 9 - 4) * 28;   // 28 samples are one block of a VAG
        if (this_sample_offset < 0) {
            this_sample_offset = 0;
        }
        sample_size = CalcPCMSize(SS_get_sample_vag_size(multi_note[i].orig_note->instrument->inst_nr)) / 2;
        m = sample_size - 1 - (sample_size - 1) % 28;
        if (this_sample_offset > m) {
            this_sample_offset = m;
        }

        if (this_volume == 0) {
            humanise_note.volume = 0;
        } else if (this_volume == 100) {
            humanise_note.volume = 0x1000;
        } else {
            humanise_note.volume = this_volume * this_volume_scale;
        }
        humanise_note.sample_offset = this_sample_offset;
        humanise_note.sample_offset = CalcVAGSize(humanise_note.sample_offset);
        humanise_note.retrigger = this_repeat;

        new_note_nr = SS_set_note_structure(multi_note[i].orig_note->note_nr, (int) &humanise_note,
                multi_note_orig_note + multi_note[i].yoffset);

        printf("new_note_nr = %d \n", new_note_nr);

        if (new_note_nr >= 0) {
            SS_unuse_note(multi_note[i].note.note_nr);

            multi_note[i].orig_note->note_nr = new_note_nr;
            multi_note[i].note.note_nr = new_note_nr;

            SS_use_note(multi_note[i].note.note_nr);
        }
    }

    exit_diamond();
}

/*
================
diamond_arpegiator

Opens the auto chord as an arpeggiator
================
*/
void diamond_arpegiator(void)
{
    arpegiator_flag = 1;
    init_auto_chord();
    exit_diamond();
}

/*
================
delete_vol

Removes every volume change but the first row's, keeping them for undo
================
*/
void delete_vol(void)
{
    UNDO_TRACK_HIST_BD *hist_bd;
    int i;
    int first;

    first = 1;
    for (i = 1; i < 1000; i++) {
        if (!vol_track->track_column->riff[i]) {
            continue;
        }
        if (first) {
            create_undo_hist(remove_all_vol, vol_track, vol_track->track_column, vol_track->track_column->riff[i], i,
                    vol_track->track_column->riff[i]->name);
            SS_get_bpm_vol_sfx_tracks((int) &SS_te);
            memcpy(&undo.volume, &SS_te.vol_track[i - 1], sizeof(undo.volume));
            first = 0;
        } else {
            hist_bd = create_undo_hist_bd(remove_all_vol, vol_track, vol_track->track_column,
                    vol_track->track_column->riff[i], i, vol_track->track_column->riff[i]->name);
            SS_get_bpm_vol_sfx_tracks((int) &SS_te);
            memcpy(&hist_bd->volume, &SS_te.vol_track[i - 1], sizeof(hist_bd->volume));
        }

        free(vol_track->track_column->riff[i]);
        vol_track->track_column->riff[i] = NULL;

        SS_new_vol_track_env(i - 1, 0, 0, 0, 0);
    }

    init_default_vol();
    exit_diamond();
}

/*
================
delete_bpm

Removes every tempo change but the first row's, keeping them for undo
================
*/
void delete_bpm(void)
{
    UNDO_TRACK_HIST_BD *hist_bd;
    int i;
    int first;

    first = 1;
    for (i = 1; i < 1000; i++) {
        if (!bpm_track->track_column->riff[i]) {
            continue;
        }
        if (first) {
            create_undo_hist(remove_all_bpm, bpm_track, bpm_track->track_column, bpm_track->track_column->riff[i], i,
                    bpm_track->track_column->riff[i]->name);
            SS_get_bpm_vol_sfx_tracks((int) &SS_te);
            memcpy(&undo.bpm, &SS_te.bpm_track[i - 1], sizeof(undo.bpm));
            first = 0;
        } else {
            hist_bd = create_undo_hist_bd(remove_all_bpm, bpm_track, bpm_track->track_column,
                    bpm_track->track_column->riff[i], i, bpm_track->track_column->riff[i]->name);
            SS_get_bpm_vol_sfx_tracks((int) &SS_te);
            memcpy(&hist_bd->bpm, &SS_te.bpm_track[i - 1], sizeof(hist_bd->bpm));
        }

        free(bpm_track->track_column->riff[i]);
        bpm_track->track_column->riff[i] = NULL;

        SS_new_bpm_track_env(i - 1, 0, 0, 0, 0);
    }

    init_default_bpm();
    exit_diamond();
}

/*
================
delete_sfx

Removes every effect change but the first row's, keeping them for undo
================
*/
void delete_sfx(void)
{
    UNDO_TRACK_HIST_BD *hist_bd;
    int i;
    int first;

    first = 1;
    for (i = 1; i < 1000; i++) {
        if (!sfx_track->track_column->riff[i]) {
            continue;
        }
        if (first) {
            create_undo_hist(remove_all_sfx, sfx_track, sfx_track->track_column, sfx_track->track_column->riff[i], i,
                    sfx_track->track_column->riff[i]->name);
            SS_get_bpm_vol_sfx_tracks((int) &SS_te);
            memcpy(&undo.sfx, &SS_te.sfx_track[i - 1], sizeof(undo.sfx));
            first = 0;
        } else {
            hist_bd = create_undo_hist_bd(remove_all_sfx, sfx_track, sfx_track->track_column,
                    sfx_track->track_column->riff[i], i, sfx_track->track_column->riff[i]->name);
            SS_get_bpm_vol_sfx_tracks((int) &SS_te);
            memcpy(&hist_bd->sfx, &SS_te.sfx_track[i - 1], sizeof(hist_bd->sfx));
        }

        free(sfx_track->track_column->riff[i]);
        sfx_track->track_column->riff[i] = NULL;

        SS_new_fx_track_env(i - 1, 0, 0, 0, 0, 0, 0, 0, 0);
    }

    init_default_sfx();
    exit_diamond();
}

/*
================
diamond_delete_riff_selection

Deletes the riffs of the selected area, column by column from startcolumn to endcolumn
================
*/
void diamond_delete_riff_selection(void)
{
    TRACK_HEADER *th;
    TRACK_COLUMN *tc;
    int i;
    char firstdelete;

    th = startheader;
    tc = startcolumn;
    firstdelete = 1;
    while (1) {
        for (i = startriff; i <= endriff; i++) {
            if (tc->riff[i]) {
                if (firstdelete) {
                    create_undo_hist(delete_riff_selection, th, tc, tc->riff[i], i, NULL);
                    firstdelete = 0;
                } else {
                    create_undo_hist_bd(delete_riff, th, tc, tc->riff[i], i, NULL);
                }
                delete_riff(th, tc, i, 0, 1);
            }
        }

        if (tc == endcolumn) {
            break;
        }
        if (!tc->next_column) {
            if (!th->next_th) {
                break;
            }
            th = th->next_th;
            tc = th->track_column;
        } else {
            tc = tc->next_column;
        }
    }
    exit_diamond();
}

/*
================
diamond_count_riff_selection

How many riffs the selected area holds
================
*/
int diamond_count_riff_selection(void)
{
    TRACK_HEADER *th;
    TRACK_COLUMN *tc;
    int i;
    int howmany;

    th = startheader;
    tc = startcolumn;
    howmany = 0;
    while (1) {
        for (i = startriff; i <= endriff; i++) {
            if (tc->riff[i]) {
                howmany++;
            }
        }
        if (tc == endcolumn) {
            break;
        }
        if (!tc->next_column) {
            if (!th->next_th) {
                break;
            }
            th = th->next_th;
            tc = th->track_column;
        } else {
            tc = tc->next_column;
        }
    }
    return howmany;
}

/*
================
diamond_copy_riff_selection

Hangs the riffs of the selected area on the pointer as multi_riff, with their places
relative to the first row and column
================
*/
void diamond_copy_riff_selection(void)
{
    TRACK_HEADER *th;
    TRACK_COLUMN *tc;
    int i;
    int xoffset;
    int howmany = diamond_count_riff_selection();

    if (multi_riff) {
        FreeMultiRiff();
    }
    multi_riff = memalign(64, howmany * 12);
    if (!multi_riff) {
        return;
    }

    multi_riff_count = 0;
    xoffset = 0;
    th = startheader;
    tc = startcolumn;
    while (1) {
        for (i = startriff; i <= endriff; i++) {
            if (tc->riff[i]) {
                multi_riff[multi_riff_count].xoffset = xoffset;
                multi_riff[multi_riff_count].yoffset = i - startriff;
                multi_riff[multi_riff_count].riff = tc->riff[i];
                multi_riff[multi_riff_count].length = 0;

                if (th == rhythm_track || th == bass_track || th == melody_track || th == vocals_track) {
                    SS_use_riff(multi_riff[multi_riff_count].riff->riff_nr);
                }

                if (tc->riff[i]->parent) {
                    multi_riff[multi_riff_count].riff = tc->riff[i]->parent;
                    multi_riff[multi_riff_count].length = tc->riff[i]->length;
                }

                multi_riff_count++;

                if (multi_riff_count % 1000 == 0) {
                    // nothing under this test in the release
                }
            }
        }
        if (tc == endcolumn) {
            break;
        }
        if (!tc->next_column) {
            if (!th->next_th) {
                break;
            }
            th = th->next_th;
            tc = th->track_column;
        } else {
            tc = tc->next_column;
        }
        xoffset++;
    }
    pointer_riff = pointer.data_store;
    pointer.data_store = multi_riff;
    exit_diamond();
}

/*
================
diamond_cut_riff_selection

Picks up the riffs of the selected area and deletes them
================
*/
void diamond_cut_riff_selection(void)
{
    TRACK_HEADER *th;
    TRACK_COLUMN *tc;
    int i;
    char firstdelete;

    diamond_copy_riff_selection();

    th = startheader;
    tc = startcolumn;
    firstdelete = 1;
    while (1) {
        for (i = startriff; i <= endriff; i++) {
            if (tc->riff[i]) {
                if (firstdelete) {
                    create_undo_hist(cut_riff_selection, th, tc, tc->riff[i], i, NULL);
                    firstdelete = 0;
                } else {
                    create_undo_hist_bd(delete_riff, th, tc, tc->riff[i], i, NULL);
                }
                delete_riff(th, tc, i, 0, 1);
            }
        }
        if (tc == endcolumn) {
            break;
        }
        if (!tc->next_column) {
            if (!th->next_th) {
                break;
            }
            th = th->next_th;
            tc = th->track_column;
        } else {
            tc = tc->next_column;
        }
    }
    exit_diamond();
}

/*
================
diamond_delete_riff

Deletes the riff under the pointer
================
*/
void diamond_delete_riff(void)
{
    update_pointer_pos(diamond_posx, diamond_posy);
    delete_riff(the_th, the_tc, the_position, 1, 1);
    exit_diamond();
}

/*
================
diamond_copy_riff

Hangs the riff on the pointer; for a riff with a parent, the parent
================
*/
void diamond_copy_riff(void)
{
    pointer.data_store = the_riff;
    if (the_riff->parent) {
        pointer.data_store = the_riff->parent;
    }
    update_pointer_pos(diamond_posx, diamond_posy);
    exit_diamond();
}

/*
================
diamond_cut_riff

Picks up the riff and deletes it from the track
================
*/
void diamond_cut_riff(void)
{
    diamond_copy_riff();
    delete_riff(the_th, the_tc, the_position, 1, 1);
    exit_diamond();
}

/*
================
diamond_clone_riff

Adds a copy of the riff to its palette and hangs it on the pointer.
On a track, the copy also takes the riff's place
================
*/
void diamond_clone_riff(void)
{
    RIFF *clone_riff;
    int new_riff_nr;
    int newpos;
    int maxsize;
    int i;
    char name[80];

    if (!the_riff) {
        exit_diamond();
        return;
    }
    if (on_video_column) {
        newpos = remove_gaps_from_column(video_palette->track_column);
        maxsize = 1000 - newpos;
        if (the_riff->length <= maxsize) {
            sprintf(name, "%s %03d", Translate(107), video_instance++);
            clone_riff = add_to_video_palette(0, 1, name, the_riff->type);

            if (the_riff->type == 4) {
                clone_riff->data = render_clone_info(1, the_riff->data);
            } else if (the_riff->type == 5) {
                clone_riff->data = render_clone_info(2, the_riff->data);
            } else if (the_riff->type == 6) {
                clone_riff->data = render_clone_info(3, the_riff->data);
            } else if (the_riff->type == 7) {
                clone_riff->data = render_clone_info(4, the_riff->data);
            }

            for (i = 0; i < 1000; i++) {
                if (video_palette->track_column->riff[i] == clone_riff) {
                    break;
                }
            }
            create_undo_hist(diamond_clone_riff, video_palette, video_palette->track_column, clone_riff, i, NULL);

            if (the_th != video_palette) {
                create_undo_hist_bd(delete_riff, the_th, the_tc, the_tc->riff[the_position], the_position, NULL);
                delete_riff(the_th, the_tc, the_position, 0, 0);

                create_undo_hist_bd(paste_riff, the_th, the_tc, clone_riff, the_position, NULL);
                paste_riff(the_th, the_tc, 0, the_position, clone_riff, 0, 0);
            }

            pointer.data_store = clone_riff;
        } else {
            SoundFXPlay(17);
        }
    } else {
        newpos = remove_gaps_from_column(riff_palette->track_column);
        maxsize = 1000 - newpos;
        if (the_riff->length <= maxsize) {
            sprintf(name, "%s %03d", Translate(121), new_riff_instance++);
            new_riff_nr = SS_clone_riff(the_riff->riff_nr);
            clone_riff = add_to_riff_palette(new_riff_nr, the_riff->length, name, the_riff->type);

            for (i = 0; i < 1000; i++) {
                if (riff_palette->track_column->riff[i] == clone_riff) {
                    break;
                }
            }
            create_undo_hist(diamond_clone_riff, riff_palette, riff_palette->track_column, clone_riff, i, NULL);

            if (the_th != riff_palette) {
                create_undo_hist_bd(delete_riff, the_th, the_tc, the_tc->riff[the_position], the_position, NULL);
                delete_riff(the_th, the_tc, the_position, 0, 0);

                create_undo_hist_bd(paste_riff, the_th, the_tc, clone_riff, the_position, NULL);
                paste_riff(the_th, the_tc, 0, the_position, clone_riff, 0, 0);
            }

            pointer.data_store = clone_riff;
        } else {
            SoundFXPlay(17);
        }
    }
    update_pointer_pos(diamond_posx, diamond_posy);
    exit_diamond();
}

/*
================
diamond_demo_riff

Plays the riff
================
*/
void diamond_demo_riff(void)
{
    SS_mute_track(0, 0);
    SS_play_riff(the_riff->riff_nr);
    update_pointer_pos(diamond_posx, diamond_posy);
    exit_diamond();
}

/*
================
diamond_replace_single_riff

Puts the riff on the pointer in place of the one under it, if it is of the same type and fits
================
*/
void diamond_replace_single_riff(void)
{
    RIFF *new_riff;
    int i;
    int enough_space;

    new_riff = pointer.data_store;

    if (new_riff->type != the_riff->type) {
        update_pointer_pos(diamond_posx, diamond_posy);
        show_message(Translate(238), 1, 0, -1, -1, NULL, NULL);
        exit_diamond();
    } else if (new_riff == the_riff) {
        update_pointer_pos(diamond_posx, diamond_posy);
        exit_diamond();
    } else {
        enough_space = 1;
        if (new_riff->length > the_riff->length) {
            // BUG: the end of the column is not checked: a long riff near the last row reads past riff[]
            for (i = the_position + 1; i < new_riff->length + the_position; i++) {
                if (the_tc->riff[i]) {
                    enough_space = 0;
                    break;
                }
            }
        }

        if (enough_space) {
            create_undo_hist(diamond_replace_single_riff, NULL, NULL, NULL, 0, NULL);

            create_undo_hist_bd(delete_riff, the_th, the_tc, the_riff, the_position, NULL);
            delete_riff(the_th, the_tc, the_position, 0, 0);

            SS_put_riff_in_track(the_tc->column_index, the_position - 1, new_riff->riff_nr);
            the_tc->riff[the_position] = new_riff;
            create_undo_hist_bd(paste_riff, the_th, the_tc, new_riff, the_position, NULL);
        }

        update_pointer_pos(diamond_posx, diamond_posy);
        exit_diamond();
    }
}

/*
================
diamond_replace_all_riffs

Does the same for every place in all tracks where the riff under the pointer stands.
Places where the new riff doesn't fit are left as they are
================
*/
void diamond_replace_all_riffs(void)
{
    RIFF *new_riff;
    TRACK_HEADER *th;
    TRACK_COLUMN *tc;
    int i;
    int j;
    int enough_space;
    int r;
    int num_to_replace;
    int num_replaced;
    int do_undo;
    char s[128];

    new_riff = pointer.data_store;

    if (new_riff->type != the_riff->type) {
        update_pointer_pos(diamond_posx, diamond_posy);
        show_message(Translate(238), 1, 0, -1, -1, NULL, NULL);
        exit_diamond();
    } else if (new_riff == the_riff) {
        update_pointer_pos(diamond_posx, diamond_posy);
        exit_diamond();
    } else {
        clear_undo_buffers(1, 1);

        exit_diamond();
        kill_message();
        sprintf(s, "%s...", Translate(73));
        show_message(s, 0, 0, -1, -1, NULL, NULL);

        num_to_replace = 0;
        th = rhythm_track;
        while (th) {
            tc = th->track_column;
            while (tc) {
                for (i = 0; i < 1000; i++) {
                    if (tc->riff[i] == the_riff) {
                        num_to_replace++;
                    }
                }
                tc = tc->next_column;
            }
            th = th->next_th;
        }

        do_undo = 1;
        if (num_to_replace > 2000) {
            do_undo = 0;
        }

        num_replaced = 0;
        r = 0;
        th = rhythm_track;
        while (th) {
            tc = th->track_column;
            while (tc) {
                for (i = 0; i < 1000; i++) {
                    if (tc->riff[i] == the_riff) {
                        num_replaced++;
                        Progress_bar(num_replaced * 100 / num_to_replace);

                        enough_space = 1;
                        if (new_riff->length > the_riff->length) {
                            // BUG: not checked against the end of the column, as in diamond_replace_single_riff
                            for (j = i + 1; j < new_riff->length + i; j++) {
                                if (tc->riff[j]) {
                                    enough_space = 0;
                                    break;
                                }
                            }
                        }

                        if (enough_space) {
                            if (r == 0 && do_undo) {
                                create_undo_hist(diamond_replace_all_riffs, NULL, NULL, NULL, 0, NULL);
                            }
                            r++;

                            if (do_undo) {
                                create_undo_hist_bd(delete_riff, th, tc, tc->riff[i], i, NULL);
                            }
                            delete_riff(th, tc, i, 0, 0);

                            SS_put_riff_in_track(tc->column_index, i - 1, new_riff->riff_nr);
                            tc->riff[i] = new_riff;
                            if (do_undo) {
                                create_undo_hist_bd(paste_riff, th, tc, new_riff, i, NULL);
                            }
                        }
                    }
                }
                tc = tc->next_column;
            }
            th = th->next_th;
        }

        kill_message();
        update_pointer_pos(diamond_posx, diamond_posy);
    }
}

/*
================
diamond_video_editor

Opens the video editor for the riff
================
*/
void diamond_video_editor(void)
{
    current_video_track = the_position - 1;

    prev_posx = diamond_posx;
    prev_posy = diamond_posy;

    Video_edit_init(the_th, the_tc, the_position, the_th->type);
    exit_diamond();
}

/*
================
diamond_riff_editor

Opens the riff editor. On an empty row a new riff can be as long as the free rows and the free
rows of the palette, 16 at most; an existing riff as long as the shortest distance between
two of its places
================
*/
void diamond_riff_editor(void)
{
    TRACK_HEADER *th;
    TRACK_COLUMN *tc;
    int i;
    int smallest_gap;
    int this_gap;
    int palette_free;
    int track_free;
    int riff_size;

    if (!the_riff) {
        palette_free = 1000 - remove_gaps_from_column(riff_palette->track_column);

        for (track_free = 0; track_free < 16; track_free++) {
            if (the_position + track_free >= 1000) {
                break;
            }
            if (the_tc->riff[the_position + track_free]) {
                break;
            }
        }

        riff_size = MIN(track_free, palette_free);

        if (riff_size <= 0 || riff_size > 16) {
            exit_diamond_sfx();
            show_message(Translate(235), 1, 0, 0, 0, NULL, NULL);
            return;
        }
        init_Riff_Editor(NULL, 0, riff_size, the_sample_type);
        exit_diamond();
    } else {
        smallest_gap = 16;
        th = rhythm_track;
        while (th) {
            tc = th->track_column;
            while (tc) {
                this_gap = 0;
                for (i = 1; i < 1000; i++) {
                    if (tc->riff[i] == the_riff && this_gap == 0) {
                        this_gap = 1;
                    } else if (tc->riff[i] == the_riff && this_gap > 0) {
                        if (this_gap < smallest_gap) {
                            smallest_gap = this_gap;
                        }
                        this_gap = 1;
                    } else if (!tc->riff[i] && this_gap > 0) {
                        this_gap++;
                    } else if (this_gap > 0) {
                        if (this_gap < smallest_gap) {
                            smallest_gap = this_gap;
                        }
                        this_gap = 0;
                    }
                }
                tc = tc->next_column;
            }
            th = th->next_th;
        }

        if (the_position + smallest_gap >= 1000) {
            smallest_gap = 1000 - the_position;
        }

        init_Riff_Editor(the_riff, the_riff->riff_nr, smallest_gap, the_sample_type);
        exit_diamond();
    }
}

/*
================
diamond_riff_volume

Opens the envelope editor for the volume of the riff
================
*/
void diamond_riff_volume(void)
{
    riff_envelope_yn = 1;
    envelope_riff_nr = the_riff->riff_nr;
    envelope_type = 0;
    envelope_editor();
    exit_diamond();
}

/*
================
diamond_rename_riff

Opens the entry of a new name for the riff
================
*/
void diamond_rename_riff(void)
{
    exit_diamond();

    popup_riff = the_riff;
    if (popup_riff->parent) {
        popup_riff = popup_riff->parent;
    }
    enter_riff_name = 2;

    strcpy(edit_riff_name, popup_riff->name);
    update_pointer_pos(diamond_posx, diamond_posy);
    init_label_entry_size(16);
    letgo = 1;
    popup_mode = 9;
}

/*
================
diamond_rename_sample

Opens the entry of a new name for the sample
================
*/
void diamond_rename_sample(void)
{
    exit_diamond();

    enter_sample_name = 1;
    popup_mode = 9;
    update_pointer_pos(diamond_posx, diamond_posy);
    init_label_entry_size(30);
    BtnMenu->focus = 0;
    riffmenu->focus = 0;
}

/*
================
diamond_select_riff

Opens the riff library for this track
================
*/
void diamond_select_riff(void)
{
    update_pointer_pos(diamond_posx, diamond_posy);
    the_library = the_th->type;
    replace_position = -1;
    riff_library();
    exit_diamond();
}

/*
================
diamond_mute_the_track

Mutes the track or unmutes it. For a video track that hides what it shows
================
*/
void diamond_mute_the_track(TRACK_HEADER *mute_th, TRACK_COLUMN *mute_tc)
{
    mute_tc->mute = !mute_tc->mute;
    if (mute_th->type == 0 || mute_th->type == 1 || mute_th->type == 2 || mute_th->type == 3) {
        SS_mute_track(mute_tc->column_index, mute_tc->mute);
    } else if (mute_th->type == 4 || mute_th->type == 5 || mute_th->type == 6 || mute_th->type == 7) {
        if (mute_th->type == 4) {
            object_hidden[mute_tc->curr_col] = mute_tc->mute;
        }
        if (mute_th->type == 5) {
            lights_hidden = mute_tc->mute;
        }
        if (mute_th->type == 6) {
            dve_hidden = mute_tc->mute;
        }
        if (mute_th->type == 7) {
            camera_hidden = mute_tc->mute;
        }
    }
}

/*
================
diamond_mute_track

Mutes or unmutes the track under the pointer
================
*/
void diamond_mute_track(void)
{
    diamond_mute_the_track(the_th, the_tc);
    exit_diamond();
    update_pointer_pos(diamond_posx, diamond_posy);
}

/*
================
Draw_buttons

Draws an icon of the diamond. For the one under the pointer it shows the hint, with the
shortcut button if it has one, and L1, L2, R1 or R2 held there makes that button its shortcut
================
*/
void Draw_buttons(MENU *menu, CELL *cell)
{
    CELL *find_cell;
    int idx;
    int r;
    int g;
    int b;
    int cell_nr;
    int the_key;
    char t[80];

    if (run_diamond == 0) {
        return;
    }

    cell_nr = 0;
    find_cell = menu->cell;
    while (find_cell != cell) {
        find_cell = find_cell->nextcell;
        cell_nr++;
    }
    the_key = get_shortcut_key(icon_type[cell_nr]);

    t[0] = '\0';
    r = g = b = 128;
    if (the_key != -1) {
        r = 200;
        g = 200;
        b = 0;
        if (the_key == 0) {
            strcpy(t, " (L1)");
        }
        if (the_key == 1) {
            strcpy(t, " (L2)");
        }
        if (the_key == 2) {
            strcpy(t, " (R1)");
        }
        if (the_key == 3) {
            strcpy(t, " (R2)");
        }
    }

    if (cell->action != exit_diamond_sfx) {
        idx = (int) cell->dataptr1;
        TexturedSpritePacket(FontTex, cell->x << 4, cell->y << 4, vitems[idx].w << 4, vitems[idx].h << 4, r, g, b,
                vitems[idx].x << 4, vitems[idx].y << 4, (vitems[idx].x + vitems[idx].w) << 4,
                (vitems[idx].y + vitems[idx].h) << 4, 650);
    }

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

    if (menu->focus == 0) {
        return;
    }

    if (cell->action == exit_diamond_sfx) {
        sprintf(the_hint[0], Translate(41));
        return;
    }
    if (cell_nr >= 0 && cell_nr < 14) {
        sprintf(the_hint[0], "%s%s", icon_hint[cell_nr], t);

        if (paddata.ONPADL1) {
            set_shortcut(0, icon_type[cell_nr]);
        } else if (paddata.ONPADL2) {
            set_shortcut(1, icon_type[cell_nr]);
        } else if (paddata.ONPADR1) {
            set_shortcut(2, icon_type[cell_nr]);
        } else if (paddata.ONPADR2) {
            set_shortcut(3, icon_type[cell_nr]);
        }
    }
    if (paddata.OFFJOYRb) {
        SoundFXPlay(16);
    }
}

/*
================
process_diamond

Draws the diamond and runs its menu for one frame, fading the screen behind it
================
*/
void process_diamond(void)
{
    if (diamond_fadeval < 63) {
        diamond_fadeval += 12;
    }

    if (!prevmode) {
        RectPacketShaded(0, 0, 10240, 3200, 599, 0, 0, 0, 0, 0, 0, diamond_fadeval, diamond_fadeval);
    }

    AlphaSendToVRAM(&diamond);
    TransTexturedSprite(&diamond, diamond_menu->x << 4, diamond_menu->y << 4, diamond.origw << 4, diamond.origh << 4,
            128, 128, 128, 0, 0, diamond.origw << 4, diamond.origh << 4, 600);
    AlphaFreeVRAM(&diamond);

    process_menu(diamond_menu, 1, &paddata);

    if (prevmode) {
        RectPacketShaded(0, 0, 10240, 3200, 660, 0, 0, 0, 0, 0, 0, diamond_fadeval, diamond_fadeval);
    }
}

/*
================
init_diamond

Builds the diamond for what is under the pointer and opens it. Returns 0 if there is nothing
to open it on. With dont_load it is only tried: it is closed again at once
================
*/
int init_diamond(int dont_load)
{
    int x;
    int y;
    int i;
    int k;
    int t;
    int item_count;
    int j;
    int found_column;
    int from_source;
    int show_output;
    CELL *jumpto;
    RIFF *test_riff;

    jumpto = NULL;

    run_diamond = 1;

    for (i = 0; i < 14; i++) {
        memset(&icon_hint[i], 0, 15);
        icon_type[i] = -1;
    }

    diamond_posx = pointer.posx;
    diamond_posy = pointer.posy;

    DONT_LOAD = dont_load;
    show_output = dont_load == 0;

    if (dont_load && note_selecting) {
        exit_diamond();
        return 1;
    }
    if (dont_load && popup_mode == 100) {
        exit_diamond();
        return 1;
    }
    if (mem_pop) {
        exit_diamond();
        return 0;
    }
    if (popup_mode != -1 && popup_mode != 100) {
        exit_diamond();
        return 0;
    }

    if (pointer.posx < TRACK_LEFT || pointer.posx > TRACK_LEFT + TRACK_WIDTH || pointer.posy < TRACK_TOP
            || pointer.posy > TRACK_TOP + TRACK_HEIGHT) {
        if (show_output) {
            // nothing under this test in the release
        }
        exit_diamond();
        return 0;
    }
    if (playing) {
        if (show_output) {
            // nothing under this test in the release
        }
        exit_diamond();
        return 0;
    }
    if (show_label) {
        if (show_output) {
            // nothing under this test in the release
        }
        exit_diamond();
        return 0;
    }
    if (message.message_up) {
        if (show_output) {
            // nothing under this test in the release
        }
        exit_diamond();
        return 0;
    }
    if (recording) {
        if (show_output) {
            // nothing under this test in the release
        }
        exit_diamond();
        return 0;
    }
    if (note_pasting) {
        if (show_output) {
            // nothing under this test in the release
        }
        exit_diamond();
        return 0;
    }
    if (multi_note) {
        if (show_output) {
            // nothing under this test in the release
        }
        exit_diamond();
        return 0;
    }
    if (multi_riff) {
        if (show_output) {
            // nothing under this test in the release
        }
        exit_diamond();
        return 0;
    }

    AnimCancelHold(1, &ai);
    AnimCancelHold(2, &ai);

    if (gamemode == menu_loop) {
        from_source = 0;   // 0: the main screen, 1: the riff editor

        track_edit_orig_posx = pointer.posx;
        track_edit_orig_posy = pointer.posy;

        found_column = 0;
        the_th = riff_palette;
        while (the_th) {
            the_tc = the_th->track_column;
            while (the_tc) {
                if (pointer.posx > the_th->start_x + the_th->scroll_x + the_th->col_width * the_tc->curr_col
                        && pointer.posx < the_th->start_x + the_th->scroll_x + the_th->col_width * the_tc->curr_col
                        + the_th->col_width) {
                    found_column = 1;
                    break;
                }
                the_tc = the_tc->next_column;
            }
            if (found_column) {
                break;
            }
            the_th = the_th->next_th;
        }
        if (found_column == 0) {
            if (show_output) {
                // nothing under this test in the release
            }
            exit_diamond();
            return 0;
        }

        the_riff = check_for_riff(the_th, the_tc, 1000, 0, 0);
        the_position = paste_pos;
        if (the_riff) {
            the_position = check_for_riff_pos;
        }

        on_music_column = the_th == riff_palette || the_th == bass_track || the_th == melody_track
                || the_th == vocals_track || the_th == rhythm_track;

        on_video_column = the_th == video_palette || the_th == wave_track || the_th == particle_track
                || the_th == deltamap_track || the_th == palette_track;

        on_header = pointer.posy > the_th->start_y && pointer.posy < the_th->start_y + the_th->header_height ? 1 : 0;

        the_sample_type = the_th->type;
    } else if (gamemode == riff_loop) {
        from_source = 1;

        riff_edit_orig_posx = pointer.posx;
        riff_edit_orig_posy = pointer.posy;
    } else {
        if (show_output) {
            // nothing under this test in the release
        }
        exit_diamond();
        return 0;
    }

    x = pointer.posx - diamond.origw / 2;
    y = pointer.posy - diamond.origh / 2;
    if (x + diamond.origw > 640) {
        x = 640 - diamond.origw;
    }
    if (y + diamond.origh > 200) {
        y = 200 - diamond.origh;
    }
    if (x < 0) {
        x = 0;
    }
    if (y < 0) {
        y = 0;
    }
    if (diamond_menu) {
        menu_finish(diamond_menu);
        diamond_menu = NULL;
    }
    diamond_menu = create_menu("Diamond Menu", 1, 1, 1, x, y, Null_fnc, Null_fnc, exit_diamond_sfx,
            Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc,
            Null_fnc, Null_fnc, Null_fnc, 0, 0, 0, 640, 0, 200, 0, 20, 20);
    diamond_menu->min_mvy = 0;
    diamond_menu->max_mvy = 0;
    diamond_menu->min_mvx = 0;
    diamond_menu->max_mvx = 0;

    if (from_source == 1 && over_note && note_selecting == 0) {
        i = 0;

        addcell(diamond_menu, diamond_copy_note, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 8, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(263));
        icon_type[i] = 14;
        i++;

        addcell(diamond_menu, diamond_cut_note, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 9, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(130));
        icon_type[i] = 15;
        i++;

        addcell(diamond_menu, diamond_delete_note, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 11, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(131));
        icon_type[i] = 16;
        i++;

        addcell(diamond_menu, diamond_note_volume, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 31, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(28));
        icon_type[i] = 17;
        i++;

        addcell(diamond_menu, diamond_note_pitch, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 24, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(29));
        icon_type[i] = 18;
        i++;

        addcell(diamond_menu, diamond_note_pan, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 21, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(30));
        icon_type[i] = 19;
        i++;

        addcell(diamond_menu, diamond_note_parameters, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 23, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(33));
        icon_type[i] = 20;
        i++;

        jumpto = addcell(diamond_menu, diamond_auto_chord, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 5, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(158));
        icon_type[i] = 21;
        i++;
    } else if (from_source == 1 && note_selecting) {
        i = 0;

        if (diamond_count_note_selection() > 0) {
            jumpto = addcell(diamond_menu, diamond_copy_note_selection, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y + diamond_positions.icon[i].y, (void *) 8, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128,
                    128, 128, 1, 0, 2, NULL);
            sprintf(icon_hint[i], Translate(132));
            icon_type[i] = 26;
            i++;

            addcell(diamond_menu, diamond_cut_note_selection, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y + diamond_positions.icon[i].y, (void *) 9, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128,
                    128, 128, 1, 0, 2, NULL);
            sprintf(icon_hint[i], Translate(133));
            icon_type[i] = 27;
            i++;

            addcell(diamond_menu, diamond_delete_note_selection, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y + diamond_positions.icon[i].y, (void *) 11, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128,
                    128, 128, 1, 0, 2, NULL);
            sprintf(icon_hint[i], Translate(134));
            icon_type[i] = 28;
            i++;

            addcell(diamond_menu, diamond_note_volume, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y + diamond_positions.icon[i].y, (void *) 31, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128,
                    128, 128, 1, 0, 2, NULL);
            sprintf(icon_hint[i], Translate(28));
            icon_type[i] = 17;
            i++;

            addcell(diamond_menu, diamond_note_pitch, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y + diamond_positions.icon[i].y, (void *) 24, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128,
                    128, 128, 1, 0, 2, NULL);
            sprintf(icon_hint[i], Translate(29));
            icon_type[i] = 18;
            i++;

            addcell(diamond_menu, diamond_note_pan, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y + diamond_positions.icon[i].y, (void *) 21, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128,
                    128, 128, 1, 0, 2, NULL);
            sprintf(icon_hint[i], Translate(30));
            icon_type[i] = 19;
            i++;

            addcell(diamond_menu, diamond_note_parameters, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y + diamond_positions.icon[i].y, (void *) 23, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128,
                    128, 128, 1, 0, 2, NULL);
            sprintf(icon_hint[i], Translate(33));
            icon_type[i] = 20;
            i++;

            addcell(diamond_menu, diamond_note_volume_over_time, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y + diamond_positions.icon[i].y, (void *) 32, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128,
                    128, 128, 1, 0, 2, NULL);
            sprintf(icon_hint[i], Translate(159));
            icon_type[i] = 31;
            i++;

            addcell(diamond_menu, diamond_note_offset_over_time, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y + diamond_positions.icon[i].y, (void *) 19, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128,
                    128, 128, 1, 0, 2, NULL);
            sprintf(icon_hint[i], Translate(160));
            icon_type[i] = 29;
            i++;

            addcell(diamond_menu, diamond_note_pan_over_time, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y + diamond_positions.icon[i].y, (void *) 22, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128,
                    128, 128, 1, 0, 2, NULL);
            sprintf(icon_hint[i], Translate(319));
            icon_type[i] = 30;
            i++;

            addcell(diamond_menu, diamond_humanise, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y + diamond_positions.icon[i].y, (void *) 16, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128,
                    128, 128, 1, 0, 2, NULL);

            sprintf(icon_hint[i], "Humanize");

            icon_type[i] = 22;
            i++;

            k = selectx0;
            if (selectx1 < selectx0) {
                k = selectx1;
            }
            t = selecty0;
            if (selecty1 < selecty0) {
                t = selecty1;
            }
            if (riff_edit->keys[k].notes[t].ON == 1) {
                addcell(diamond_menu, diamond_arpegiator, 0, 24, 12, x + diamond_positions.icon[i].x,
                        y + diamond_positions.icon[i].y, (void *) 4, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL,
                        128, 128, 128, 1, 0, 2, NULL);
                sprintf(icon_hint[i], Translate(162));
                icon_type[i] = 23;
                i++;
            }

            if (curr_inst) {
                addcell(diamond_menu, diamond_real_time_record, 0, 24, 12, x + diamond_positions.icon[i].x,
                        y + diamond_positions.icon[i].y, (void *) 29, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL,
                        128, 128, 128, 1, 0, 2, NULL);
                sprintf(icon_hint[i], Translate(123));
                icon_type[i] = 24;
                i++;
            }
        } else if (curr_inst) {
            jumpto = addcell(diamond_menu, diamond_real_time_record, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y + diamond_positions.icon[i].y, (void *) 29, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128,
                    128, 128, 1, 0, 2, NULL);
            sprintf(icon_hint[i], Translate(123));
            icon_type[i] = 24;
            i++;
        } else {
            exit_diamond();
            return 0;
        }
    } else if (from_source == 1 && over_inst_header && note_selecting == 0) {
        i = 0;

        jumpto = addcell(diamond_menu, optimise_sample_palette, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 20, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);

        sprintf(icon_hint[i], "Optimize Samples");

        icon_type[i] = 37;
        i++;
    } else if (from_source == 1 && over_inst && note_selecting == 0) {
        i = 0;

        if (DONT_LOAD == 0) {
            curr_inst = over_inst;
        }
        jumpto = addcell(diamond_menu, diamond_sample_editor, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 14, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(70));
        icon_type[i] = 32;
        i++;

        addcell(diamond_menu, diamond_delete_note, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 11, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(135));
        icon_type[i] = 16;
        i++;

        if (over_inst->changed == 0 && over_inst->sample_rate >= 12) {
            addcell(diamond_menu, diamond_downgrade_sample, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y + diamond_positions.icon[i].y, (void *) 13, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128,
                    128, 128, 1, 0, 2, NULL);
            sprintf(icon_hint[i], Translate(136));
            icon_type[i] = 33;
            i++;
        }

        if (over_inst->changed == 0 && over_inst->sample_rate < 44) {
            addcell(diamond_menu, diamond_upgrade_sample, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y + diamond_positions.icon[i].y, (void *) 30, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128,
                    128, 128, 1, 0, 2, NULL);
            sprintf(icon_hint[i], Translate(137));
            icon_type[i] = 34;
            i++;
        }

        addcell(diamond_menu, diamond_replace_sample, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 17, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(138));
        icon_type[i] = 35;
        i++;

        if (over_inst->changed) {
            addcell(diamond_menu, diamond_rename_sample, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y + diamond_positions.icon[i].y, (void *) 25, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128,
                    128, 128, 1, 0, 2, NULL);
            sprintf(icon_hint[i], Translate(317));
            icon_type[i] = 36;
            i++;
        }
    } else if (from_source == 1 && !over_note && !over_inst && track >= 0) {
        i = 0;

        jumpto = addcell(diamond_menu, reset_envelopes, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 10, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(314));
        icon_type[i] = 25;
        i++;
    } else if (from_source == 0 && popup_mode == 100) {
        i = 0;

        if (!diamond_count_riff_selection()) {
            exit_diamond();
            paddata.OFFPADRdown = 0;
            return 0;
        }
        addcell(diamond_menu, diamond_copy_riff_selection, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 8, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(132));
        icon_type[i] = 10;
        i++;

        addcell(diamond_menu, diamond_cut_riff_selection, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 9, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(133));
        icon_type[i] = 11;
        i++;

        addcell(diamond_menu, diamond_delete_riff_selection, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 11, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(134));
        icon_type[i] = 12;
        i++;
    } else if (from_source == 0 && on_header && riff_palette->focus == 1 && the_th == riff_palette) {
        item_count = 0;
        for (j = 1; j < 1000; j++) {
            if (riff_palette->track_column->riff[j]) {
                item_count++;
            }
        }
        i = 0;

        jumpto = addcell(diamond_menu, clear_all_music, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 11, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(163));
        icon_type[i] = 49;
        i++;

        addcell(diamond_menu, optimise_riff_palette, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 20, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);

        sprintf(icon_hint[i], "Optimize Song");

        icon_type[i] = 50;
        i++;

        if (item_count > 0) {
            addcell(diamond_menu, diamond_song_rand_colour, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y + diamond_positions.icon[i].y, (void *) 28, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128,
                    128, 128, 1, 0, 2, NULL);

            sprintf(icon_hint[i], "Random Color");

            icon_type[i] = 13;
            i++;
        }
    } else if (from_source == 0 && on_header && riff_palette->focus == 1 && the_th == video_palette) {
        item_count = 0;
        for (j = 1; j < 1000; j++) {
            if (video_palette->track_column->riff[j]) {
                item_count++;
            }
        }
        i = 0;

        jumpto = addcell(diamond_menu, clear_all_video, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 11, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(164));
        icon_type[i] = 46;
        i++;

        addcell(diamond_menu, optimise_video_palette, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 20, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);

        sprintf(icon_hint[i], "Optimize Video");

        icon_type[i] = 47;
        i++;

        addcell(diamond_menu, auto_generate_video, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 6, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(315));
        icon_type[i] = 48;
        i++;

        if (item_count > 0) {
            addcell(diamond_menu, diamond_video_rand_colour, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y + diamond_positions.icon[i].y, (void *) 28, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128,
                    128, 128, 1, 0, 2, NULL);

            sprintf(icon_hint[i], "Random Color");

            icon_type[i] = 13;
            i++;
        }
    } else if (from_source == 0 && on_header && the_th == vol_track) {
        i = 0;

        jumpto = addcell(diamond_menu, delete_vol, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 11, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(139));
        icon_type[i] = 41;
        i++;
    } else if (from_source == 0 && on_header && the_th == bpm_track) {
        i = 0;

        jumpto = addcell(diamond_menu, delete_bpm, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 11, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(140));
        icon_type[i] = 42;
        i++;
    } else if (from_source == 0 && on_header && the_th == sfx_track) {
        i = 0;

        jumpto = addcell(diamond_menu, delete_sfx, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 11, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(141));
        icon_type[i] = 43;
        i++;
    } else if (from_source == 0 && on_header && on_music_column && the_th != riff_palette) {
        item_count = 0;
        for (j = 1; j < 1000; j++) {
            if (the_tc->riff[j]) {
                item_count++;
            }
        }
        i = 0;

        if (item_count > 0) {
            jumpto = addcell(diamond_menu, diamond_delete_track, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y + diamond_positions.icon[i].y, (void *) 11, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128,
                    128, 128, 1, 0, 2, NULL);
            sprintf(icon_hint[i], Translate(79));
            icon_type[i] = 40;
            i++;
        }

        if (item_count == 0) {
            jumpto = addcell(diamond_menu, diamond_mute_track, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y + diamond_positions.icon[i].y, (void *) 18, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128,
                    128, 128, 1, 0, 2, NULL);
        } else {
            addcell(diamond_menu, diamond_mute_track, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y + diamond_positions.icon[i].y, (void *) 18, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128,
                    128, 128, 1, 0, 2, NULL);
        }
        if (the_tc->mute) {
            sprintf(icon_hint[i], Translate(78));
        } else {
            sprintf(icon_hint[i], Translate(77));
        }
        icon_type[i] = 39;
        i++;

        addcell(diamond_menu, diamond_select_riff, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 17, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(75));
        icon_type[i] = 38;
        i++;
    } else if (from_source == 0 && on_header && on_video_column && the_th != video_palette) {
        i = 0;

        item_count = 0;
        for (j = 1; j < 1000; j++) {
            if (the_tc->riff[j]) {
                item_count++;
            }
        }
        if (item_count > 0) {
            jumpto = addcell(diamond_menu, diamond_delete_track, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y + diamond_positions.icon[i].y, (void *) 11, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128,
                    128, 128, 1, 0, 2, NULL);
            sprintf(icon_hint[i], Translate(79));
            icon_type[i] = 40;
            i++;
        }

        if (item_count == 0) {
            jumpto = addcell(diamond_menu, diamond_mute_track, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y - 1 + diamond_positions.icon[i].y, (void *) 15, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL,
                    128, 128, 128, 1, 0, 2, NULL);
        } else {
            addcell(diamond_menu, diamond_mute_track, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y - 1 + diamond_positions.icon[i].y, (void *) 15, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL,
                    128, 128, 128, 1, 0, 2, NULL);
        }
        if (the_tc->mute) {
            sprintf(icon_hint[i], Translate(406));
        } else {
            sprintf(icon_hint[i], Translate(407));
        }
        icon_type[i] = 39;
        i++;
    } else if (from_source == 0 && on_header == 0 && on_music_column && the_riff) {
        i = 0;

        addcell(diamond_menu, diamond_copy_riff, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 8, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(146));
        icon_type[i] = 0;
        i++;

        if (riff_palette->focus == 0) {
            addcell(diamond_menu, diamond_cut_riff, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y + diamond_positions.icon[i].y, (void *) 9, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128,
                    128, 128, 1, 0, 2, NULL);
            sprintf(icon_hint[i], Translate(147));
            icon_type[i] = 1;
            i++;
        }

        addcell(diamond_menu, diamond_delete_riff, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 11, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(148));
        icon_type[i] = 2;
        i++;

        addcell(diamond_menu, diamond_clone_riff, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 7, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(149));
        icon_type[i] = 3;
        i++;

        jumpto = addcell(diamond_menu, diamond_demo_riff, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 12, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(150));
        icon_type[i] = 4;
        i++;

        if (riff_palette->focus == 0 && pointer.data_store) {
            test_riff = pointer.data_store;
            if (test_riff != the_riff && test_riff->type == the_riff->type) {
                addcell(diamond_menu, diamond_replace_single_riff, 0, 24, 12, x + diamond_positions.icon[i].x,
                        y + diamond_positions.icon[i].y, (void *) 26, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL,
                        128, 128, 128, 1, 0, 2, NULL);
                sprintf(icon_hint[i], Translate(72));
                icon_type[i] = 5;
                i++;

                addcell(diamond_menu, diamond_replace_all_riffs, 0, 24, 12, x + diamond_positions.icon[i].x,
                        y + diamond_positions.icon[i].y, (void *) 27, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL,
                        128, 128, 128, 1, 0, 2, NULL);
                sprintf(icon_hint[i], Translate(73));
                icon_type[i] = 6;
                i++;
            }
        }

        if (riff_palette->focus == 0) {
            jumpto = addcell(diamond_menu, diamond_riff_editor, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y + diamond_positions.icon[i].y, (void *) 14, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128,
                    128, 128, 1, 0, 2, NULL);
            sprintf(icon_hint[i], Translate(71));
            icon_type[i] = 7;
            i++;
        }

        addcell(diamond_menu, diamond_riff_volume, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 31, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(154));
        icon_type[i] = 8;
        i++;

        addcell(diamond_menu, diamond_rename_riff, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 25, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(155));
        icon_type[i] = 9;
        i++;

        addcell(diamond_menu, diamond_rand_colour, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 28, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);

        sprintf(icon_hint[i], "Random Color");

        icon_type[i] = 13;
        i++;

        addcell(diamond_menu, diamond_fullscreen_video, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 123, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(307));
        icon_type[i] = 45;
        i++;

        if (riff_palette->focus == 0) {
            addcell(diamond_menu, diamond_mute_track, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y + diamond_positions.icon[i].y, (void *) 18, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128,
                    128, 128, 1, 0, 2, NULL);
            if (the_tc->mute) {
                sprintf(icon_hint[i], Translate(78));
            } else {
                sprintf(icon_hint[i], Translate(77));
            }
            icon_type[i] = 39;
            i++;
        }
    } else if (from_source == 0 && on_header == 0 && on_music_column && riff_palette->focus == 0 && !the_riff) {
        i = 0;

        jumpto = addcell(diamond_menu, diamond_riff_editor, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 14, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(71));
        icon_type[i] = 7;
        i++;

        addcell(diamond_menu, diamond_select_riff, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 17, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(75));
        icon_type[i] = 38;
        i++;

        addcell(diamond_menu, diamond_fullscreen_video, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 123, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(307));
        icon_type[i] = 45;
        i++;

        if (riff_palette->focus == 0) {
            addcell(diamond_menu, diamond_mute_track, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y + diamond_positions.icon[i].y, (void *) 18, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128,
                    128, 128, 1, 0, 2, NULL);
            if (the_tc->mute) {
                sprintf(icon_hint[i], Translate(78));
            } else {
                sprintf(icon_hint[i], Translate(77));
            }
            icon_type[i] = 39;
            i++;
        }
    } else if (from_source == 0 && on_header == 0 && on_video_column && the_riff) {
        i = 0;

        addcell(diamond_menu, diamond_copy_riff, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 8, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(146));
        icon_type[i] = 0;
        i++;

        if (video_palette->focus == 0) {
            addcell(diamond_menu, diamond_cut_riff, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y + diamond_positions.icon[i].y, (void *) 9, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128,
                    128, 128, 1, 0, 2, NULL);
            sprintf(icon_hint[i], Translate(147));
            icon_type[i] = 1;
            i++;
        }

        addcell(diamond_menu, diamond_delete_riff, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 11, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(148));
        icon_type[i] = 2;
        i++;

        addcell(diamond_menu, diamond_clone_riff, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 7, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(149));
        icon_type[i] = 3;
        i++;

        if (the_th != video_palette) {
            jumpto = addcell(diamond_menu, diamond_video_editor, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y + diamond_positions.icon[i].y, (void *) 14, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128,
                    128, 128, 1, 0, 2, NULL);
            sprintf(icon_hint[i], Translate(316));
            icon_type[i] = 44;
            i++;
        }

        addcell(diamond_menu, diamond_rename_riff, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 25, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(155));
        icon_type[i] = 9;
        i++;

        addcell(diamond_menu, diamond_rand_colour, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 28, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);

        sprintf(icon_hint[i], "Random Color");

        icon_type[i] = 13;
        i++;

        if (the_th != video_palette) {
            addcell(diamond_menu, diamond_fullscreen_video, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y + diamond_positions.icon[i].y, (void *) 123, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128,
                    128, 128, 1, 0, 2, NULL);
        } else {
            jumpto = addcell(diamond_menu, diamond_fullscreen_video, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y + diamond_positions.icon[i].y, (void *) 123, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128,
                    128, 128, 1, 0, 2, NULL);
        }
        sprintf(icon_hint[i], Translate(307));
        icon_type[i] = 45;
        i++;

        if (the_th != video_palette) {
            addcell(diamond_menu, diamond_mute_track, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y - 1 + diamond_positions.icon[i].y, (void *) 15, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL,
                    128, 128, 128, 1, 0, 2, NULL);
            if (the_tc->mute) {
                sprintf(icon_hint[i], Translate(406));
            } else {
                sprintf(icon_hint[i], Translate(407));
            }
            icon_type[i] = 39;
            i++;
        }
    } else if (from_source == 0 && on_header == 0 && on_video_column && video_palette->focus == 0 && !the_riff) {
        i = 0;

        jumpto = addcell(diamond_menu, diamond_video_editor, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 14, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(316));
        icon_type[i] = 44;
        i++;

        addcell(diamond_menu, diamond_fullscreen_video, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 123, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(307));
        icon_type[i] = 45;
        i++;

        if (the_th != video_palette) {
            addcell(diamond_menu, diamond_mute_track, 0, 24, 12, x + diamond_positions.icon[i].x,
                    y - 1 + diamond_positions.icon[i].y, (void *) 15, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL,
                    128, 128, 128, 1, 0, 2, NULL);
            if (the_tc->mute) {
                sprintf(icon_hint[i], Translate(406));
            } else {
                sprintf(icon_hint[i], Translate(407));
            }
            icon_type[i] = 39;
            i++;
        }
    } else if (from_source == 0 && on_header == 0 && (the_th == label_track || the_th == vol_track
            || the_th == bpm_track || the_th == sfx_track) && the_riff) {
        i = 0;

        jumpto = addcell(diamond_menu, diamond_delete_riff, 0, 24, 12, x + diamond_positions.icon[i].x,
                y + diamond_positions.icon[i].y, (void *) 11, NULL, 4, Draw_buttons, NULL, NULL, NULL, NULL, 128, 128,
                128, 1, 0, 2, NULL);
        sprintf(icon_hint[i], Translate(148));
        icon_type[i] = 2;
        i++;
    } else {
        if (show_output) {
            // nothing under this test in the release
        }
        exit_diamond();
        return 0;
    }

    addcell(diamond_menu, exit_diamond_sfx, 0, diamond_positions.cancel.w, diamond_positions.cancel.h,
            x + diamond_positions.cancel.x, y + diamond_positions.cancel.y, NULL, NULL, 4, Draw_buttons, NULL, NULL,
            NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    diamond_fadeval = 0;

    if (dont_load) {
        exit_diamond();
        return 1;
    }
    SS_stop_song();
    SoundFXPlay(15);
    BtnMenu->focus = 0;
    if (jumpto) {
        update_pointer_pos(jumpto->x + (jumpto->w / 2), jumpto->y + (jumpto->h / 2));
    }
    return 1;
}

/*
================
diamond_function

Does for a shortcut button what the icon the_function does, if the diamond has it here
================
*/
void diamond_function(int the_function)
{
    int found_function;
    int i;
    CELL *c;

    init_diamond(0);
    found_function = -1;
    for (i = 0; i < 14; i++) {
        if (icon_type[i] == the_function) {
            found_function = i;
            break;
        }
    }

    if (found_function >= 0) {
        c = diamond_menu->cell;
        for (i = 0; i < found_function; i++) {
            c = c->nextcell;
        }
        c->action(diamond_menu);
    } else {
        exit_diamond();
        SoundFXPlay(17);
    }

    update_pointer_pos(diamond_posx, diamond_posy);
}
