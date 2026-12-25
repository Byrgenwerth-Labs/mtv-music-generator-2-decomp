// musicpl.c -- playing the song and a single riff from the editors: start and stop, the line that follows the position,
// and the level bars of the sound channels

#include "common.h"

char playing = 0;
int riff_gap = 0;
int original_top_key = 0;
int last_bpm_value = -1;
int bpm_alpha = 127;
int song_end_position;
int riff_end_position;
int LastSongPos;
int LastRiffPos;
int play_frame;

/*
================
calculate_bpm_alpha

While something plays: sets bpm_alpha to 127 on each new beat and takes 6 off it in every call.
last_bpm_value is the beat within the bar.
================
*/
void calculate_bpm_alpha(void)
{
    if (playing == 0) {
        return;
    }
    if (last_bpm_value != ss_vb_update.pulse_beat) {
        bpm_alpha = 127;

        last_bpm_value = ss_vb_update.pulse_beat;
        if (last_bpm_value >= controler_conf.time_signature) {
            last_bpm_value = 0;
        }
    }
    if (bpm_alpha >= 6) {
        bpm_alpha -= 6;
    }
}

/*
================
Draw_Play_Bars

While something plays, draws a level bar for each of the 48 sound channels on the top edge of the tracks,
at depth zval. A louder channel gives a higher bar.
================
*/
void Draw_Play_Bars(int zval)
{
    int x;
    int y;
    int w;
    int core;
    int ch;
    int dx;

    if (playing == 0) {
        return;
    }

    // one bar per channel: w is its width, dx centres the row of bars
    w = (play_x - TRACK_LEFT) / 48;
    dx = (play_x - TRACK_LEFT) % 48 / 2;

    for (core = 0; core < 2; core++) {
        for (ch = 0; ch < 24; ch++) {
            x = TRACK_LEFT + dx + (core * 24 + ch) * w;

            y = abs((ss_hard_channel[core][ch].volL + ss_hard_channel[core][ch].volR) / 2);

            y = y * 12 / 4096;

            G4Packet(x << 4, (TRACK_TOP - y) << 4, zval << 4, (x + w - 1) << 4, (TRACK_TOP - y) << 4, (zval + 1) << 4,
                    x << 4, TRACK_TOP << 4, zval << 4, (x + w - 1) << 4, TRACK_TOP << 4, (zval + 1) << 4, y * 10,
                    128 - y * 10, 0, y * 10, 128 - y * 10, 0, 0, 128, 0, 0, 128, 0);
        }
    }
}

/*
================
force_stop_song

Stops playing and goes back to the menu loop or, from the riff editor, to the riff loop, ending a real time
recording. flag is 0 for the song and 1 for a riff. In the jukebox the next file is started.
================
*/
void force_stop_song(int flag)
{
    playing = 0;

    AnimCancelHold(0, &ai);

    SS_normal_play();

    if (flag == 0) {
        SS_stop_song();
    } else {
        SS_stop_preview_riff();
    }
    if (gamemode == menu_loop || gamemode == play_song) {
        track_info.Playhours = 0;
        track_info.Playmins = 0;
        track_info.Playsecs = 0;
        gamemode = menu_loop;
    } else {
        real_time_rec_mode = 0;
        real_time_rec_start = -10;
        real_time_rec_end = -10;
        recording = 0;
        freeze_y = 0;
        gamemode = riff_loop;
    }

    if (JUKEBOX_MODE == 2) {
        play_next_juke_file();
    }
}

/*
================
play_song

The game mode while the song plays: the menu loop, plus up and down of the d-pad, which go a row back or on,
scrolling the tracks with the song, the playing time in track_info, and the lines round the row being played.
================
*/
void play_song(struct _MENU_ *menu)
{
    int i;
    int c;
    int x1;
    int x2;
    int y1;
    int y2;
    int newtop;
    int yoffset;
    int offset_16;
    int current_position;
    TRACK_HEADER *th;

    menu_loop();
    if (gamemode != play_song) {
        return;
    }

    if (paddata.OFFPADLup) {
        SS_stop_song();
        SS_normal_play();
        SS_play_song(MAX(0, LastSongPos - 1));
    } else if (paddata.OFFPADLdown) {
        SS_stop_song();
        SS_normal_play();

        if (LastSongPos + 1 < 998) {
            SS_play_song(LastSongPos + 1);
        } else {
            force_stop_song(0);
        }
    }
    current_position = ss_vb_update.song_position;
    if (hold_play_position >= 0) {
        current_position = hold_play_position;
    }

    if (LastSongPos != current_position) {
        if (current_position > song_end_position || current_position >= 999) {
            force_stop_song(0);
            return;
        }

        newtop = current_position - riff_gap;
        if (newtop < 0) {
            newtop = 0;
            riff_gap = current_position - 1;
            if (riff_gap < 0) {
                riff_gap = 0;
            }
        }
        th = time_track;
        while (th) {
            th->topriff = newtop;
            th->scroll_y = 0;
            th = th->next_th;
        }

        LastSongPos = current_position;
    }

    if (playing) {
        idle_frames = 0;
    }

    play_frame++;
    if (play_frame == 50) {    // a second
        play_frame = 0;
        track_info.Playsecs++;
    }
    if (track_info.Playsecs >= 60) {
        track_info.Playsecs = 0;
        if (track_info.Playmins < 59) {
            track_info.Playmins++;
        } else {
            track_info.Playmins = 0;
            track_info.Playhours++;
        }
    }

    if (hold_play_position == -1) {
        x1 = time_track->start_x;
        x2 = palette_track->start_x + palette_track->scroll_x + 24;
        if (x2 > TRACK_LEFT + TRACK_WIDTH) {
            x2 = TRACK_LEFT + TRACK_WIDTH;
        }
        y1 = time_track->yoffset + time_track->section_height * riff_gap;
        y2 = y1 + time_track->section_height;

        LinePacketShaded(x1 << 4, y1 << 4, x2 << 4, y1 << 4, 590, 0, 255, 0, 0, 255, 0, 127, 127);
        LinePacketShaded(x1 << 4, y2 << 4, x2 << 4, y2 << 4, 590, 0, 255, 0, 0, 255, 0, 127, 127);

        offset_16 = ss_vb_update.riff_position * 12 / (controler_conf.time_signature * 4);
        // the row is 12 lines high: shade the part already played, fading away from the current line
        for (c = 0, i = offset_16; i > -1; i--) {
            yoffset = MIN(offset_16, i);
            LinePacketShaded(x1 << 4, (y1 + yoffset) << 4, x2 << 4, (y1 + yoffset) << 4, 590, 63, 128, 32, 63, 128, 32,
                    100 - c, 100 - c);
            c += 8;
        }
    }
}

/*
================
get_song_position

The row the song is to start from: the label's if one is shown, which also scrolls the tracks there, the row
under the pointer on the start button, else the top row on screen.
================
*/
int get_song_position(void)
{
    TRACK_HEADER *th;
    int y;
    int i;

    if (show_label == 1) {
        th = time_track;
        while (th) {
            th->topriff = label_index;
            th->scroll_y = 0;
            th = th->next_th;
        }
        show_label = 0;
        return label_index;
    }

    if (paddata.OFFPADstart) {
        for (y = time_track->yoffset, i = time_track->topriff; i < time_track->topriff + MAX_ROWS_ON_SCREEN;
                i++, y += time_track->section_height) {
            if (pointer.posx < TRACK_LEFT) {
                continue;
            }
            if (pointer.posx > TRACK_LEFT + TRACK_WIDTH) {
                continue;
            }
            if (pointer.posy < TRACK_TOP) {
                continue;
            }
            if (pointer.posy > TRACK_TOP + TRACK_HEIGHT) {
                continue;
            }

            if (pointer.posy < y) {
                continue;
            }
            if (pointer.posy > y + time_track->section_height) {
                continue;
            }

            return i;
        }
    }

    return time_track->topriff;
}

/*
================
init_song

Starts playing the song from get_song_position, or only the current riff if the riff palette has the focus.
Says so if the song is empty.
================
*/
void init_song(void)
{
    int play_position;
    int i;
    TRACK_HEADER *th;
    TRACK_COLUMN *tc;

    SS_mute_track(0, rhythm_track->track_column->mute);

    if (paddata.PADLdown || paddata.PADLup) {
        printf("aborted play track as scrolling\n");
        return;
    }

    if (rhythm_track->scroll_y % rhythm_track->section_height != 0) {
        printf("aborted play track as auto-scrolling\n");
        return;
    }

    if (riff_palette->focus == 1) {
        if (curr_riff) {
            if (curr_riff->riff_nr > 0) {
                printf("about to play riff %d\n", curr_riff->riff_nr);
                SS_mute_track(0, 0);
                SS_stop_song();
                SS_play_riff(curr_riff->riff_nr);
                return;
            }
        }
    }

    song_end_position = 0;
    th = rhythm_track;
    while (th) {
        tc = th->track_column;
        while (tc) {
            for (i = 0; i < 1000; i++) {
                if (tc->riff[i]) {
                    if (song_end_position < tc->riff[i]->length + i) {
                        song_end_position = tc->riff[i]->length + i - 1;
                    }
                }
            }
            tc = tc->next_column;
        }
        th = th->next_th;
    }

    if (song_end_position == 0) {
        show_message(Translate(253), 1, 0, -1, -1, NULL, NULL);
        return;
    }

    play_position = get_song_position();
    riff_gap = play_position - time_track->topriff;

    printf("play position = %d\n", play_position);

    if (play_position >= song_end_position) {
        return;
    }

    SS_normal_play();
    SS_play_song(play_position);

    playing = 1;
    LastSongPos = 0;

    last_bpm_value = -1;
    bpm_alpha = 127;

    AnimPlay(0, 21, &ai);
    gamemode = play_song;
}

/*
================
play_riff_mode

The game mode while a riff plays in the riff editor: scrolls the editor with it, draws the lines round the
position, and stops at the last note or when the sound driver has stopped.
================
*/
void play_riff_mode(struct _MENU_ *menu)
{
    int x1;
    int x2;
    int y1;
    int y2;
    int newpos;
    static int wait_frame = 0;

    riff_loop();

    if (gamemode != play_riff_mode) {
        return;
    }

    if (ss_vb_update.riff_position > riff_end_position && real_time_rec_mode == 0) {
        printf("AUTO STOPPING RIFF AS CALCULATED ENDPOINT WAS REACHED\n");
        force_stop_song(1);
        riff_edit->top_key = original_top_key;
        return;
    }
    // the position is negative when the driver has stopped: wait one frame before believing it
    if (ss_vb_update.riff_position < 0) {
        if (wait_frame > 0) {
            wait_frame = 0;
            printf("RIFF PLAYBACK WAS STOPPED BY SOUND DRIVER\n");
            force_stop_song(1);
            riff_edit->top_key = original_top_key;
            return;
        } else {
            wait_frame++;
        }
    }
    if (playing) {
        idle_frames = 0;
    }

    if (LastRiffPos != ss_vb_update.riff_position) {
        LastRiffPos = ss_vb_update.riff_position;
        newpos = ss_vb_update.riff_position - riff_gap;
        if (newpos < 0) {
            newpos = 0;
        }
        riff_edit->top_key = newpos;
    }

    x1 = sample_palette.x + sample_palette.w + vitems[137].w;
    x2 = TRACK_LEFT + TRACK_WIDTH;
    y1 = riff_edit_top + riff_edit->section_height * riff_gap;
    y2 = y1 + riff_edit->section_height;

    LinePacketShaded(x1 << 4, y1 << 4, x2 << 4, y1 << 4, 590, 0, 255, 0, 0, 255, 0, 127, 127);
    LinePacketShaded(x1 << 4, y2 << 4, x2 << 4, y2 << 4, 590, 0, 255, 0, 0, 255, 0, 127, 127);
}

/*
================
init_riff

Start in the riff editor. Over the instrument palette it plays the instrument under the pointer. Else it plays
the riff from the row under the pointer, or starts a real time recording.
================
*/
void init_riff(void)
{
    int play_position = 0;
    int y;
    int i;
    int o;
    int k;

    SS_mute_track(0, 0);

    if (over_inst_palette) {
        if (over_inst) {
            printf("ABORTED PLAYING RIFF EDITOR - PLAYING SAMPLE %d INSTEAD\n", over_inst->inst_nr);
            SS_stop_preview_sample();
            // a lower note for a sample of a lower rate
            if (over_inst->sample_rate == 11) {
                SS_play_preview_sample(over_inst->inst_nr, 36);
            } else if (over_inst->sample_rate == 22) {
                SS_play_preview_sample(over_inst->inst_nr, 48);
            } else {
                SS_play_preview_sample(over_inst->inst_nr, 60);
            }
            stop_preview = 1;
        }
        return;
    }

    if (note_pasting) {
        printf("ABORTED PLAYING - NOTE PASTING ACTIVE\n");
        return;
    }

    if (note_selecting && real_time_rec_mode == 0) {
        printf("ABORTED PLAYING - NOTE SELECTION ACTIVE\n");
        return;
    }

    riff_end_position = -1;
    for (o = controler_conf.time_signature * 4 * RIFF_LENGTH - 1; o >= 0; o--) {
        for (k = 0; k < 73; k++) {
            if (riff_edit->keys[k].notes[o].ON == 1) {
                if (riff_edit->keys[k].notes[o].length + o > riff_end_position) {
                    riff_end_position = o + riff_edit->keys[k].notes[o].length;
                }
            }
        }
    }

    if (riff_end_position == -1 && real_time_rec_mode == 0) {
        show_message(Translate(258), 1, 0, -1, -1, NULL, NULL);
    } else {
        if (track < 0) {
            riff_edit->top_key = 0;
        }

        original_top_key = riff_edit->top_key;

        play_position = riff_edit->top_key;
        if (track >= 0 && real_time_rec_mode == 0) {
            for (y = riff_edit_top, i = riff_edit->top_key; i < riff_edit->top_key + MAX_ON_SCREEN;
                    i++, y += riff_edit->section_height) {
                if (y > pointer.posy) {
                    continue;
                }
                if (y + riff_edit->section_height < pointer.posy) {
                    continue;
                }

                play_position = i;
                break;
            }
        }

        if (play_position >= riff_end_position && real_time_rec_mode == 0) {
            printf("ABORTED PLAYING - START POSITION >= RIFF_END_POSITION\n");
            return;
        }

        printf("the_position %d \n", the_position);

        riff_gap = play_position - riff_edit->top_key;

        if (real_time_rec_mode) {
            SS_play_riff_edit(real_time_rec_start, the_position - 1, 1, real_time_rec_end, 0, 72);
            update_pointer_pos((int) pointer.posx, TRACK_TOP + vitems[80].h + vitems[128].h + vitems[113].h + 3);
            recording = 1;
            freeze_y = 1;
        } else {
            SS_play_riff_edit(play_position, the_position - 1, 0, 0, 0, 72);
        }
        LastRiffPos = -1;

        playing = 1;

        last_bpm_value = -1;
        bpm_alpha = 127;

        AnimPlay(0, 21, &ai);
        gamemode = play_riff_mode;
    }
}

/*
================
init_play_song

The start button: stops what is playing, else starts the song or the riff, depending on the screen.
================
*/
void init_play_song(struct _MENU_ *menu)
{
    if (gamemode != menu_loop && gamemode != play_song && gamemode != riff_loop && gamemode != play_riff_mode
            && gamemode != render_loop) {
        return;
    }

    if (ignore_start) {
        ignore_start = 0;
        return;
    }
    play_frame = 0;

    if (playing == 1) {
        force_stop_song(0);
    } else if (gamemode == menu_loop || gamemode == play_song || gamemode == render_loop) {
        init_song();
    } else {
        init_riff();
    }
}
