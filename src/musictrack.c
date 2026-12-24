// musictrack.c -- the music editor's tracks: their columns of riffs, pasting and deleting, drawing, scrolling
// and what the pointer does on them

#include "common.h"

RIFF *curr_riff = NULL;
MULTI_RIFF *multi_riff = NULL;
float sinriff = 0.0f;
int pos_in_song = 0;
int calc_video_pos = -1;
int popup_mode = -1;
int riff_length = 0;
char letgo = 1;
char run_diamond = 0;
int riff_pal_scroll_dist = 0;
int allow_riff_update = 1;
short startriff = 0;
short endriff = 0;
short pointerpos = 0;
TRACK_COLUMN *startcolumn = NULL;
TRACK_COLUMN *endcolumn = NULL;
TRACK_HEADER *startheader = NULL;
TRACK_HEADER *endheader = NULL;
int song_title_alpha = 127;
char show_label = 0;
static int top_label = 0;
int label_scroll_y = 0;
int count = 0;
char playing_area = 0;
SS_SONG_DATA SS_song_data[1000][48];
RIFF *marked_riff;
TRACK_HEADER *riff_palette;
TRACK_HEADER *video_palette;
TRACK_HEADER *time_track;
TRACK_HEADER *label_track;
TRACK_HEADER *vol_track;
TRACK_HEADER *bpm_track;
TRACK_HEADER *sfx_track;
TRACK_HEADER *rhythm_track;
TRACK_HEADER *bass_track;
TRACK_HEADER *melody_track;
TRACK_HEADER *vocals_track;
TRACK_HEADER *wave_track;
TRACK_HEADER *particle_track;
TRACK_HEADER *deltamap_track;
TRACK_HEADER *palette_track;
TRACK_HEADER *over_header;
void *pre_selection_data_store;
TRACK_INFO track_info;
int paste_pos;
int check_for_riff_pos;
int track_alloc[48];
int play_x;
int multi_riff_count;
TCOLOUR r_colour[16];
TCOLOUR g_colour[16];
TCOLOUR b_colour[16];
TCOLOUR y_colour[16];
int riff_rhythm_colour_idx;
int riff_bass_colour_idx;
int riff_melody_colour_idx;
int riff_vocals_colour_idx;
int sample_rhythm_colour_idx;
int sample_bass_colour_idx;
int sample_melody_colour_idx;
int sample_vocals_colour_idx;
int video_wave_colour_idx;
int video_particle_colour_idx;
int video_deltamap_colour_idx;
int video_palette_colour_idx;
int track_right_edge;
int label_index;
int object_hidden[4];
int lights_hidden;
int camera_hidden;
int dve_hidden;
TRACK_HEADER *multi_riff_header[100];
TRACK_COLUMN *multi_riff_column[100];
int alphariff;
int over_button;
int minstart;
int minend;
u_int *wait_for_press;
TRACK_COLUMN *selection_column;
int selection_startriff;
int selection_new_startriff;
LABELS labels[1000];
int mutestatus[100];
RIFF *the_deleted_riff;
RIFF *this_riff;
TRACK_HEADER *pal_header;
TRACK_COLUMN *pal_column;

/*
================
stop_preview_area

Stops playing the selected area and puts back the mutes of the sound channels and the hidden video objects,
lights, effects and camera from the columns.
================
*/
void stop_preview_area(void)
{
    TRACK_HEADER *th;
    TRACK_COLUMN *tc;
    int i;

    paddata.OFFPADstart = 0;

    playing_area = 0;
    SS_stop_song();

    th = rhythm_track;
    tc = rhythm_track->track_column;
    while (th != wave_track) {
        tc = th->track_column;
        while (tc) {
            SS_mute_track(tc->column_index, tc->mute);
            tc = tc->next_column;
        }
        th = th->next_th;
    }

    for (i = 0; i < 4; i++) {
        object_hidden[i] = 0;
    }
    tc = wave_track->track_column;
    while (tc) {
        object_hidden[tc->curr_col] = tc->mute;
        tc = tc->next_column;
    }
    lights_hidden = particle_track->track_column->mute;
    dve_hidden = deltamap_track->track_column->mute;
    camera_hidden = palette_track->track_column->mute;
}

/*
================
cancel_selection

Leaves the selection of an area without doing anything to it.
================
*/
void cancel_selection(void)
{
    BtnMenu->focus = 1;
    letgo = 1;
    paddata.OFFPADselect = 0;
    popup_mode = -1;
    exit_diamond();
    stop_preview_area();

    FreeMultiRiff();
}

/*
================
FreeMultiRiff

Drops the held selection of riffs: gives their sound riffs back to the driver and tidies the columns of the
tracks that can grow.
================
*/
void FreeMultiRiff(void)
{
    TRACK_HEADER *th;
    int i;
    int riffsfound;

    if (multi_riff) {
        for (i = 0; i < multi_riff_count; i++) {
            if (multi_riff[i].riff->type != 0 && multi_riff[i].riff->type != 1 && multi_riff[i].riff->type != 2
                    && multi_riff[i].riff->type != 3) {
                continue;
            }

            SS_unuse_riff(multi_riff[i].riff->riff_nr);
        }

        free(multi_riff);
        multi_riff = NULL;
    }
    multi_riff_count = 0;

    th = rhythm_track;
    while (th) {
        if (th->fixed == 0) {
            riffsfound = 0;
            for (i = 0; i < 1000; i++) {
                if (th->last_column->riff[i]) {
                    riffsfound = 1;
                    break;
                }
            }
            if (riffsfound) {
                expand_track(th, 0);
            }
            contract_track(th);
        }
        th = th->next_th;
    }
}

/*
================
clear_undo_and_copy_buffers

Drops the held selection of riffs and empties the undo buffers.
================
*/
void clear_undo_and_copy_buffers(void)
{
    int i;

    if (multi_riff) {
        for (i = 0; i < multi_riff_count; i++) {
            if (multi_riff[i].riff->type == 0 || multi_riff[i].riff->type == 1 || multi_riff[i].riff->type == 2
                    || multi_riff[i].riff->type == 3) {
                SS_unuse_riff(multi_riff[i].riff->riff_nr);
            }
        }
        free(multi_riff);
        multi_riff = NULL;
    }
    multi_riff_count = 0;

    clear_undo_buffers(1, 1);
}

/*
================
clear_all_data

Throws away the tracks of the music, of the video or of both and builds them again empty.
================
*/
void clear_all_data(char music, char video)
{
    TRACK_HEADER *th;
    TRACK_HEADER *freeth;
    TRACK_COLUMN *tc;
    TRACK_COLUMN *freetc;
    int i;
    int thisx;

    clear_undo_and_copy_buffers();

    th = riff_palette;
    while (th) {
        if ((th == riff_palette && music == 0) || (th == video_palette && video == 0)
                || (th == time_track && music == 0) || (th == label_track && music == 0)
                || (th == vol_track && music == 0) || (th == bpm_track && music == 0)
                || (th == sfx_track && music == 0) || (th == rhythm_track && music == 0)
                || (th == bass_track && music == 0) || (th == melody_track && music == 0)
                || (th == vocals_track && music == 0) || (th == wave_track && video == 0)
                || (th == particle_track && video == 0) || (th == deltamap_track && video == 0)
                || (th == palette_track && video == 0)) {
            th = th->next_th;
            continue;
        }
        tc = th->track_column;
        while (tc) {
            for (i = 0; i < 1000; i++) {
                if (tc->riff[i]) {
                    if (th == video_palette) {
                        free(tc->riff[i]->data);
                    }

                    if (th == riff_palette || th == video_palette) {
                        if (tc->riff[i]->name) {
                            free(tc->riff[i]->name);
                        }
                        free(tc->riff[i]);
                    }

                    if (th == time_track || th == label_track || th == vol_track || th == bpm_track
                            || th == sfx_track) {
                        if (tc->riff[i]->name) {
                            free(tc->riff[i]->name);
                        }
                        free(tc->riff[i]);
                    }

                    if (th == wave_track || th == particle_track || th == deltamap_track || th == palette_track) {
                        delete_into_video(th, tc, i, tc->curr_col);
                    }
                }
            }

            // BUG: on the sound and video tracks the riffs themselves are not freed, so the copies of another
            // length (those with a parent) and their names are lost
            freetc = tc;
            tc = tc->next_column;
            free(freetc);
        }

        freeth = th;
        th = th->next_th;
        free(freeth->header);
        free(freeth);
    }
    if (music) {
        SS_wipe_song(0);
        init_track_alloc();
        clear_sample_palette();
        SS_reset_note_to_default();
        new_riff_instance = 1;
    }

    if (video) {
        video_instance = 1;
    }

    init_tracks(music, video);

    th = riff_palette;
    while (th) {
        th->topriff = 0;
        th->scroll_y = 0;
        th->scroll_x = 0;
        th = th->next_th;
    }

    riff_palette->start_x = RIFF_PALETTE;
    video_palette->start_x = VID_PAL;
    time_track->start_x = TIME_TRACK;
    label_track->start_x = LABEL_TRACK;
    vol_track->start_x = VOL_TRACK;
    bpm_track->start_x = BPM_TRACK;
    sfx_track->start_x = SFX_TRACK;
    thisx = RHYTHM_TRACK;
    th = rhythm_track;
    while (th) {
        th->start_x = thisx;
        thisx += th->col_count * 24;
        th = th->next_th;
    }

    if (music) {
        memset(track_info.songname, 0, sizeof(track_info.songname));
    }
    track_edit_changed = 0;
    pointer.data_store = NULL;
}

/*
================
show_labels

Draws the list of the labels over the label track. A click on one makes label_index its row and scrolls the
tracks there.
================
*/
void show_labels(void)
{
    int i;
    int y;
    char s[10];
    TRACK_HEADER *th;

    for (count = 0, i = 0; i < 1000; i++) {
        if (label_track->track_column->riff[i]) {
            labels[count].riff = label_track->track_column->riff[i];
            labels[count].index = i;
            count++;
        }
    }

    label_index = 0;

    FontColour(&mainfont, 128, 128, 128);
    if (currSkin == 5) {
        FontColour(&mainfont, 0, 0, 0);
    }
    if (currSkin == 1) {
        FontColour(&mainfont, 0, 0, 0);
    }
    if (currSkin == 0) {
        FontColour(&mainfont, 0, 0, 0);
    }
    if (currSkin == 9) {
        FontColour(&mainfont, 0, 0, 0);
    }
    y = -12;
    for (i = top_label; i < count; i++) {
        y += time_track->section_height;

        sprintf(s, "%03d", labels[i].index);
        FontCentre(&mainfont, s, time_track->start_x, time_track->start_x + time_track->col_width,
                time_track->yoffset + (label_scroll_y + y) - 1, 9, 1.0f, 6);

        TexturedSpritePacket(FontTex, label_track->start_x << 4, (label_track->yoffset + label_scroll_y + y) << 4,
                label_track->col_width << 4, label_track->section_height << 4, 99, 48, 94, vitems[2].x << 4,
                vitems[2].y << 4, (vitems[2].x + vitems[2].w) << 4, (vitems[2].y + vitems[2].h) << 4, 7);

        if (paddata.OFFPADRup) {
            show_label = 0;
            SoundFXPlay(17);
            break;
        }

        if (label_track->start_x < pointer.posx && label_track->start_x + label_track->col_width > pointer.posx) {
            if (label_track->yoffset + y + label_scroll_y < pointer.posy
                    && label_track->section_height + y + label_track->yoffset + label_scroll_y > pointer.posy) {
                if (paddata.OFFJOYRb) {
                    th = time_track;
                    while (th) {
                        th->topriff = labels[i].index - 1;
                        th = th->next_th;
                    }
                    show_label = 0;
                    break;
                }

                show_riff_name(label_track, label_track->track_column, labels[i].riff);

                label_index = labels[i].index - 1;
            }
        }
    }
}

/*
================
update_icon_pos

Moves an icon position one place of 24 to the right, to the start of the next line of 12 at the right edge.
================
*/
void update_icon_pos(int *x, int *y)
{
    *x += 24;
    if (*x + 24 >= TRACK_LEFT + TRACK_WIDTH) {
        *x = TRACK_LEFT;
        *y += 12;
    }
}

/*
================
get_riff

The riff of a column that covers row pos, or NULL.
================
*/
RIFF *get_riff(TRACK_COLUMN *tc, int pos)
{
    int i;

    for (i = pos; i > 0; i--) {
        if (tc->riff[i]) {
            if (pos < tc->riff[i]->length + i) {
                return tc->riff[i];
            } else {
                return NULL;
            }
        }
    }
    return NULL;
}

/*
================
get_riff_info

The riff of the riff palette with this riff number, or NULL.
================
*/
RIFF *get_riff_info(int riff_nr)
{
    int i;

    for (i = 1; i < 1000; i++) {
        if (riff_palette->track_column->riff[i]) {
            if (riff_palette->track_column->riff[i]->riff_nr == riff_nr) {
                return riff_palette->track_column->riff[i];
            }
        }
    }
    return NULL;
}

/*
================
get_video_info

The video riff at song position pos on a video track: type 1 wave (object_nr picks the column), 2 particle,
3 deltamap, 4 palette.
================
*/
RIFF *get_video_info(int type, int pos, int object_nr)
{
    TRACK_COLUMN *tc;
    int i;

    if (type == 1) {
        tc = wave_track->track_column;
        for (i = 0; i < object_nr; i++) {
            tc = tc->next_column;
        }
        return tc->riff[pos + 1];
    } else if (type == 2) {
        return particle_track->track_column->riff[pos + 1];
    } else if (type == 3) {
        return deltamap_track->track_column->riff[pos + 1];
    } else if (type == 4) {
        return palette_track->track_column->riff[pos + 1];
    }
    return NULL;
}

/*
================
init_track_alloc

Marks all 48 sound channels free.
================
*/
void init_track_alloc(void)
{
    int i;

    for (i = 0; i < 48; i++) {
        track_alloc[i] = -1;
    }
}

/*
================
allocate_track

Takes a free sound channel and returns its number, -1 if all are taken.
================
*/
int allocate_track(void)
{
    int i;

    for (i = 0; i < 48; i++) {
        if (track_alloc[i] == -1) {
            track_alloc[i] = 1;
            return i;
        }
    }
    return -1;
}

/*
================
free_track

Gives a sound channel back.
================
*/
void free_track(int track_nr)
{
    track_alloc[track_nr] = -1;
}

/*
================
draw_outlines

Draws where the held selection of riffs would land from row pos, faint where the track is of another type.
================
*/
void draw_outlines(TRACK_HEADER *th, TRACK_COLUMN *tc, int pos)
{
    TRACK_HEADER *new_th;
    TRACK_COLUMN *new_tc;
    int i;
    int x;
    int y;
    int h;
    int thisalpha;

    for (i = 0; i < 100; i++) {
        multi_riff_header[i] = NULL;
        multi_riff_column[i] = NULL;
    }

    new_th = th;
    new_tc = tc;
    for (i = 0; i < 100; i++) {
        multi_riff_header[i] = new_th;
        multi_riff_column[i] = new_tc;

        if (!new_tc->next_column) {
            new_th = new_th->next_th;
            if (!new_th) {
                break;
            }
            new_tc = new_th->track_column;
        } else {
            new_tc = new_tc->next_column;
        }
    }

    for (i = 0; i < multi_riff_count; i++) {
        if (multi_riff[i].yoffset + pos >= 1000) {
            continue;
        }

        if (multi_riff[i].xoffset >= 100) {
            continue;
        }
        new_th = multi_riff_header[multi_riff[i].xoffset];
        new_tc = multi_riff_column[multi_riff[i].xoffset];
        if (!new_th) {
            continue;
        }
        if (!new_tc) {
            continue;
        }

        thisalpha = 127;
        if (multi_riff[i].riff->type != new_th->type) {
            thisalpha = 31;
        }

        x = (int) (multi_riff[i].xoffset * 24 + pointer.posx - 12.0f);
        y = (int) (multi_riff[i].yoffset * 12 + pointer.posy - 6.0f);
        if (y >= 0 && y <= 500) {
            if (multi_riff[i].length) {
                h = multi_riff[i].length * 12;
            } else {
                h = multi_riff[i].riff->length * 12;
            }
            Draw_Line_Box(x, y, x + 24, y + h, 100, multi_riff[i].riff->r, multi_riff[i].riff->g,
                    multi_riff[i].riff->b, thisalpha);
        }
    }
}

/*
================
draw_box

Draws the box round the area being selected, and on the start button plays just that area, round and round,
with everything outside its columns muted or hidden.
================
*/
void draw_box(void)
{
    int box_x1;
    int box_x2;
    int box_y1;
    int box_y2;
    int yoffset;
    int temp;
    int sr;
    int fr;
    int ms;
    TRACK_HEADER *th;
    TRACK_COLUMN *tc;
    TRACK_COLUMN *sc;
    TRACK_COLUMN *fc;

    if (prevmode) {
        return;
    }
    if (hold_play_position != -1) {
        return;
    }

    pos_in_song = endriff - 1;

    if (popup_mode == 9) {
        SetScissor(label_track->start_x, TRACK_TOP, TRACK_LEFT + TRACK_WIDTH, TRACK_TOP + TRACK_HEIGHT);
    } else {
        SetScissor(vol_track->start_x, TRACK_TOP + 12, TRACK_LEFT + TRACK_WIDTH, TRACK_TOP + TRACK_HEIGHT);
    }

    box_x1 = startheader->start_x + startheader->scroll_x + startheader->col_width * startcolumn->curr_col;
    box_x2 = endheader->start_x + endheader->scroll_x + endheader->col_width * endcolumn->curr_col;
    if (box_x2 >= box_x1) {
        box_x2 += endheader->col_width;
    } else {
        box_x1 += startheader->col_width;
    }
    if (box_x1 > box_x2) {
        temp = box_x1;
        box_x1 = box_x2;
        box_x2 = temp;
    }
    yoffset = startriff - label_track->topriff - 1;
    if (startriff > endriff) {
        yoffset++;
    }
    box_y1 = label_track->start_y + label_track->header_height + label_track->section_height * yoffset;
    yoffset = endriff - label_track->topriff - 1;
    if (endriff >= startriff) {
        yoffset++;
    }
    box_y2 = label_track->start_y + label_track->header_height + label_track->section_height * yoffset;
    if (box_y1 > box_y2) {
        temp = box_y1;
        box_y1 = box_y2;
        box_y2 = temp;
    }

    if (box_y1 < 0) {
        box_y1 = 0;
    }
    if (box_y1 >= 240) {
        box_y1 = 239;
    }
    if (box_y2 < 0) {
        box_y2 = 0;
    }
    if (box_y2 >= 240) {
        box_y2 = 239;
    }

    RectPacketShaded(box_x1 << 4, box_y1 << 4, box_x2 << 4, box_y2 << 4, 50, 0, 64, 0, 0, 64, 0, 30, 30);
    Draw_Line_Box(box_x1, box_y1, box_x2, box_y2, 500, 63, 255, 32, 128);

    sc = startcolumn;
    fc = endcolumn;
    if (endheader->start_x < startheader->start_x) {
        sc = endcolumn;
        fc = startcolumn;
    } else if (startheader == endheader && endcolumn->curr_col < startcolumn->curr_col) {
        sc = endcolumn;
        fc = startcolumn;
    }
    sr = startriff;
    fr = endriff;
    if (fr < sr) {
        sr = endriff;
        fr = startriff;
    }

    if (paddata.OFFPADstart && playing_area == 0) {
        th = rhythm_track;
        tc = rhythm_track->track_column;
        ms = 0;
        while (th) {
            tc = th->track_column;
            while (tc) {
                mutestatus[ms] = 0;
                ms++;
                tc = tc->next_column;
            }
            th = th->next_th;
        }

        playing_area = 1;
        SS_play_song(sr - 1);
    } else if (paddata.OFFPADstart && playing_area) {
        stop_preview_area();
    }
    if (playing_area == 1) {
        int x1;
        int x2;
        int y1;
        int y2;
        int i;
        int c;
        int offset_16;
        int mutevalue;

        mutevalue = 1;
        th = rhythm_track;
        tc = rhythm_track->track_column;
        ms = 0;
        while (th) {
            tc = th->track_column;
            while (tc) {
                if (tc == sc) {
                    mutevalue = 0;
                }
                if (mutevalue != mutestatus[ms]) {
                    if (th->type == 4) {
                        if (tc->mute == 0) {
                            object_hidden[tc->curr_col] = mutevalue;
                        }
                    } else if (th->type == 5) {
                        if (tc->mute == 0) {
                            lights_hidden = mutevalue;
                        }
                    } else if (th->type == 6) {
                        if (tc->mute == 0) {
                            dve_hidden = mutevalue;
                        }
                    } else if (th->type == 7) {
                        if (tc->mute == 0) {
                            camera_hidden = mutevalue;
                        }
                    } else if (th->type == 0 || th->type == 1 || th->type == 2 || th->type == 3) {
                        if (tc->mute == 0) {
                            SS_mute_track(tc->column_index, mutevalue);
                        }
                    }
                    mutestatus[ms] = mutevalue;
                }
                ms++;
                if (tc == fc) {
                    mutevalue = 1;
                }
                tc = tc->next_column;
            }
            th = th->next_th;
        }

        if (sr - 1 <= ss_vb_update.song_position && fr - 1 >= ss_vb_update.song_position) {
            x1 = box_x1;
            x2 = box_x2;
            if (x2 > TRACK_LEFT + TRACK_WIDTH) {
                x2 = TRACK_LEFT + TRACK_WIDTH;
            }
            yoffset = ss_vb_update.song_position - label_track->topriff;
            y1 = label_track->start_y + label_track->header_height + label_track->section_height * yoffset;
            y2 = y1 + time_track->section_height;

            if (y1 >= -49 && y1 < 500) {
                LinePacketShaded(x1 << 4, y1 << 4, x2 << 4, y1 << 4, 590, 0, 255, 0, 0, 255, 0, 127, 127);
                LinePacketShaded(x1 << 4, y2 << 4, x2 << 4, y2 << 4, 590, 0, 255, 0, 0, 255, 0, 127, 127);

                offset_16 = ss_vb_update.riff_position * 12 / (controler_conf.time_signature * 4);
                for (c = 0, i = offset_16; i > -1; i--) {
                    yoffset = MIN(offset_16, i);
                    LinePacketShaded(x1 << 4, (y1 + yoffset) << 4, x2 << 4, (y1 + yoffset) << 4, 590, 63, 128, 32, 63,
                            128, 32, 100 - c, 100 - c);
                    c += 8;
                }
            }
        }

        if (sr - 1 > ss_vb_update.song_position || fr - 1 < ss_vb_update.song_position
                || ss_vb_update.song_position == 999) {
            SS_stop_song();
            SS_play_song(sr - 1);
        }
    }
}

/*
================
create_bookmark

Puts a bookmark at paste_pos on the time track, or removes the one that is there.
================
*/
void create_bookmark(TRACK_HEADER *track_header, TRACK_COLUMN *track_column)
{
    RIFF *any_riff;

    any_riff = check_for_riff(track_header, track_column, 1000, 0, 0);

    if (!any_riff) {
        track_column->riff[paste_pos] = create_riff(13, 1, 64, 16, 16, NULL, NULL, NULL, Translate(3));
    } else {
        free(track_column->riff[paste_pos]->name);
        free(track_column->riff[paste_pos]);
        track_column->riff[paste_pos] = NULL;
    }

    SoundFXPlay(15);
}

/*
================
jump_to_bookmark

Scrolls the tracks to the next bookmark below the top row, round to the first after the last.
================
*/
void jump_to_bookmark(void)
{
    TRACK_HEADER *th;
    int i;

    i = time_track->topriff + 1;
    while (1) {
        if (i >= 999) {
            i = 0;
        }
        if (i == time_track->topriff) {
            break;
        }
        if (time_track->track_column->riff[i + 1]) {
            break;
        }
        i++;
    }

    if (!time_track->track_column->riff[i + 1]) {
        BtnMenu->focus = 0;
        show_message(Translate(252), 1, 0, -1, -1, NULL, NULL);
        return;
    }
    th = time_track;
    while (th) {
        th->topriff = i;
        th = th->next_th;
    }

    SoundFXPlay(15);
}

/*
================
create_riff

Allocates a riff with a copy of the name and the three graphics (head, middle and end of its box). Returns NULL
without memory.
================
*/
RIFF *create_riff(char type, short length, short r, short g, short b, void *graphic1, void *graphic2, void *graphic3,
        char *name)
{
    RIFF *riff;
    int len;

    riff = memalign(64, sizeof(*riff));
    if (!riff) {
        return NULL;
    }

    len = strlen(name) + 1;
    riff->name = memalign(64, len);
    if (!riff->name) {
        free(riff);

        return NULL;
    }
    memcpy(riff->name, name, len - 1);
    riff->name[len - 1] = '\0';

    riff->type = type;
    riff->length = length;
    riff->r = r;
    riff->g = g;
    riff->b = b;
    riff->graphic1 = graphic1;
    riff->graphic2 = graphic2;
    riff->graphic3 = graphic3;
    riff->parent = NULL;
    riff->riff_nr = 0;
    riff->data = NULL;

    return riff;
}

/*
================
expand_track

Adds a column to a track that can grow and starts its header widening. A fake column gets no sound channel.
Returns the column, or NULL if none was added.
================
*/
TRACK_COLUMN *expand_track(TRACK_HEADER *th, char fake)
{
    TRACK_COLUMN *new;

    if (th->fixed == 1) {
        return NULL;
    }

    if (pointer.data_store == multi_riff && multi_riff) {
        return NULL;
    }

    if (th == wave_track && th->col_count >= 4) {
        return NULL;
    }

    if (fake) {
        new = create_track_column(th, 0);
    } else {
        new = create_track_column(th, 1);
    }
    if (!new) {
        return NULL;
    }

    th->col_count++;
    th->expanding = 1;
    th->expand_length += 24;
    return new;
}

/*
================
contract_track

If a track ends in more than one empty column, starts narrowing it; one empty column stays.
================
*/
void contract_track(TRACK_HEADER *track_header)
{
    int found;
    int i;
    int empty_count;
    TRACK_COLUMN *tc;
    TRACK_COLUMN *to_delete;

    to_delete = NULL;

    if (track_header->fixed == 1) {
        return;
    }

    if (pointer.data_store == multi_riff && multi_riff) {
        return;
    }

    if (track_header->track_column == track_header->last_column) {
        return;
    }

    empty_count = 0;
    tc = track_header->last_column;
    while (1) {
        found = 0;
        for (i = 0; i < 1000; i++) {
            if (tc->riff[i]) {
                found = 1;
                break;
            }
        }

        if (found) {
            break;
        }

        empty_count++;
        to_delete = tc->next_column;

        tc = tc->prev_column;
        if (!tc) {
            break;
        }
    }

    if (empty_count > 1) {
        track_header->contracting = 1;
        track_header->col_to_delete = to_delete;
        track_header->contract_length += (empty_count - 1) * 24;
    }
}

/*
================
create_track_header

Allocates a track header without columns: title, type, place, sizes, colour and icons.
================
*/
TRACK_HEADER *create_track_header(char *header, char type, int start_x, int start_y, int col_count, int col_width,
        int section_height, char fixed, char r, char g, char b, void *icon, void *icon2, void *block, void *block2,
        int header_height, int header_width, char focus, char no_scroll_horizontal)
{
    TRACK_HEADER *track_header;
    int len;

    track_header = memalign(64, sizeof(*track_header));

    len = strlen(header) + 1;
    track_header->header = memalign(64, len);
    memcpy(track_header->header, header, len - 1);
    track_header->header[len - 1] = '\0';

    track_header->focus = focus;
    track_header->type = type;
    track_header->expanding = 0;
    track_header->expand_length = 0;
    track_header->contracting = 0;
    track_header->contract_length = 0;
    track_header->scroll_x = 0;
    track_header->start_x = start_x;
    track_header->start_y = start_y;
    track_header->col_count = col_count;
    track_header->fixed = fixed;
    track_header->header_height = header_height;
    track_header->header_width = header_width;
    track_header->icon = icon;
    track_header->block = block;
    track_header->icon2 = icon2;
    track_header->block2 = block2;
    track_header->track_column = NULL;
    track_header->col_width = col_width;
    track_header->section_height = section_height;
    track_header->r = r;
    track_header->g = g;
    track_header->b = b;
    track_header->topriff = 0;
    track_header->yoffset = track_header->start_y + track_header->header_height;
    track_header->no_scroll_horizontal = no_scroll_horizontal;
    track_header->next_th = NULL;
    track_header->scroll_y = 0;
    track_header->scroll_x = 0;

    return track_header;
}

/*
================
create_track_column

Adds a column to the end of a track, with a sound channel if need_ind is set. Returns NULL without memory or
without a free channel.
================
*/
TRACK_COLUMN *create_track_column(TRACK_HEADER *track_head, char need_ind)
{
    TRACK_COLUMN *tc;
    TRACK_COLUMN *newtc;
    int i;
    int new_index;

    new_index = -1;
    if (need_ind) {
        new_index = allocate_track();
        if (new_index == -1) {
            return NULL;
        }
    }

    if (!track_head->track_column) {
        tc = memalign(64, sizeof(*tc));
        if (!tc) {
            return NULL;
        }
        memset(tc, 0, sizeof(*tc));
        track_head->last_column = tc;
        tc->next_column = NULL;
        tc->prev_column = NULL;
        tc->curr_col = 0;
        tc->column_index = new_index;
        tc->mute = 0;
        for (i = 0; i < 1000; i++) {
            tc->riff[i] = NULL;
        }
        if (track_head == wave_track) {
            object_hidden[tc->curr_col] = 0;
        }
        return tc;
    } else {
        tc = track_head->last_column;

        newtc = memalign(64, sizeof(*newtc));
        if (!newtc) {
            return NULL;
        }
        memset(newtc, 0, sizeof(*newtc));
        tc->next_column = newtc;
        newtc->curr_col = tc->curr_col + 1;
        newtc->prev_column = tc;
        newtc->mute = 0;
        newtc->column_index = new_index;
        for (i = 0; i < 1000; i++) {
            newtc->riff[i] = NULL;
        }
        track_head->last_column = newtc;

        if (track_head == wave_track) {
            object_hidden[newtc->curr_col] = 0;
        }
        return newtc;
    }
}

/*
================
delete_column

Frees the columns from track_column to the end and their sound channels, and adds an empty one again if the
new last column has riffs.
================
*/
void delete_column(TRACK_HEADER *track_header, TRACK_COLUMN *track_column)
{
    TRACK_COLUMN *tc;
    TRACK_COLUMN *tccomp;
    char add_blank_col;
    int i;

    if (!track_column) {
        return;
    }
    tccomp = track_header->col_to_delete->prev_column;

    if (track_header->track_column == track_header->col_to_delete) {
        track_header->track_column = tccomp;
    }

    while (track_column) {
        tc = track_column;

        free_track(track_column->column_index);
        track_header->col_count -= 1;

        track_column = tc->next_column;
        free(tc);
    }

    tccomp->next_column = NULL;
    track_header->last_column = tccomp;
    add_blank_col = 0;
    tccomp = track_header->last_column;

    for (i = 0; i < 1000; i++) {
        if (tccomp->riff[i]) {
            add_blank_col = 1;
            break;
        }
    }

    if (add_blank_col == 1) {
        create_track_column(track_header, 1);
    }
    track_header->col_to_delete = NULL;
}

/*
================
check_for_riff

The riff of the column under the pointer, or NULL. Sets paste_pos to the row under the pointer,
check_for_riff_pos to the row the riff found starts in and riff_length to the rows up to the next riff, at
most 16. It looks up to nr_scan rows back for a riff that reaches the row. With paste set it also finds a riff
that the held one would run into.
================
*/
RIFF *check_for_riff(TRACK_HEADER *track_header, TRACK_COLUMN *track_column, int nr_scan, char to_edit, char paste)
{
    int top_riff;
    int i;
    int y;
    int t;
    int scan;

    check_for_riff_pos = -1;
    paste_pos = -1;

    if (track_header->start_x + track_header->scroll_x + track_column->curr_col * track_header->col_width
            > pointer.posx) {
        return NULL;
    }
    if (track_header->start_x + track_header->scroll_x + track_column->curr_col * track_header->col_width
            + track_header->col_width < pointer.posx) {
        return NULL;
    }
    top_riff = track_header->topriff;
    for (y = track_header->yoffset - 12, i = top_riff; i < top_riff + MAX_ROWS_ON_SCREEN;
            i++, y += track_header->section_height) {
        if (i >= 1000) {
            break;
        }

        if (y > pointer.posy) {
            continue;
        }
        if (track_header->section_height + y < pointer.posy) {
            continue;
        }
        paste_pos = i;

        if (track_column->riff[i]) {
            check_for_riff_pos = i;
            // BUG: near row 999 the three loops over riff_length, and the one over t, read past the array
            for (riff_length = 1; riff_length < 16; riff_length++) {
                if (track_column->riff[i + riff_length]) {
                    break;
                }
            }
            return track_column->riff[i];
        }

        for (riff_length = 0; riff_length < 16; riff_length++) {
            if (track_column->riff[i + riff_length]) {
                break;
            }
        }
        if (i < nr_scan) {
            nr_scan = i;
        }

        scan = 0;
        if (paste == 1 && pointer.data_store) {
            scan = ((RIFF *) pointer.data_store)->length - 1;
        }
        for (t = i + scan; t > i - nr_scan; t--) {
            if (track_column->riff[t] && i <= track_column->riff[t]->length + t - 1) {
                check_for_riff_pos = t;
                for (riff_length = 0; riff_length < 16; riff_length++) {
                    if (track_column->riff[t + riff_length]) {
                        break;
                    }
                }
                return track_column->riff[t];
            }
        }
    }

    return NULL;
}

/*
================
show_riff_name

Makes the hint the name of a riff, or of the one under the pointer if riff is NULL. A '~' in the name starts a
new line. A bookmark gets its number, a muted column says so.
================
*/
void show_riff_name(TRACK_HEADER *track_header, TRACK_COLUMN *track_column, RIFF *riff)
{
    int i;
    int the_line;
    int the_char;
    int count;
    char s[5];

    if (!riff) {
        riff = check_for_riff(track_header, track_column, 1000, 0, 0);
    }
    if (!riff) {
        return;
    }

    if (riff->parent) {
        riff = riff->parent;
    }

    the_line = 0;
    the_char = 0;
    for (i = 0; i < strlen(riff->name); i++) {
        if (riff->name[i] == '~') {
            the_hint[the_line][the_char] = '\0';
            the_line++;
            the_char = 0;
        } else {
            the_hint[the_line][the_char++] = riff->name[i];
        }
    }

    if (track_header->type == 13) {
        count = 0;
        for (i = check_for_riff_pos; i > 0; i--) {
            if (track_column->riff[i]) {
                count++;
            }
        }
        sprintf(s, " %03d", count);
        strcpy(the_hint[the_line] + the_char, s);
        the_char += strlen(s);
    }

    the_hint[the_line][the_char] = '\0';

    if (riff->type == 0 || riff->type == 2 || riff->type == 3 || riff->type == 1) {
        if (track_column->mute) {
            sprintf(the_hint[0], "%s (%s)", the_hint[0], Translate(21));
        }
    }

    if (riff->type == 4 || riff->type == 5 || riff->type == 6 || riff->type == 7) {
        if (track_column->mute) {
            sprintf(the_hint[0], "%s (%s)", the_hint[0], Translate(405));
        }
    }
}

/*
================
pick_up_riff

Takes the riff under the pointer as the one the pointer holds.
================
*/
void pick_up_riff(TRACK_HEADER *track_header, TRACK_COLUMN *track_column)
{
    RIFF *riff;

    riff = check_for_riff(track_header, track_column, 1000, 0, 0);
    if (riff) {
        if (riff->parent) {
            riff = riff->parent;
        }
        pointer.data_store = riff;
    }
}

/*
================
remove_gaps_from_column

Moves the riffs of a column up so they follow each other from row 1, and returns the first free row.
================
*/
int remove_gaps_from_column(TRACK_COLUMN *tc)
{
    int count;
    int i;
    RIFF *column_store[1000];

    for (i = 1; i < 1000; i++) {
        column_store[i] = tc->riff[i];
        tc->riff[i] = NULL;
    }

    // an empty row puts a NULL at count, which the next riff overwrites
    for (count = 1, i = 1; i < 1000; i++) {
        tc->riff[count] = column_store[i];
        if (column_store[i]) {
            count += column_store[i]->length;
        }
        column_store[i] = NULL;
    }
    return count;
}

/*
================
paste_video_riff

Pastes a riff at song position pos into column column_idx of a track, adding columns up to it. Returns 1.
================
*/
int paste_video_riff(TRACK_HEADER *track_header, int column_idx, int pos, void *riff)
{
    TRACK_COLUMN *tc;

    pos++;

    tc = track_header->track_column;
    while (tc) {
        if (tc->curr_col == column_idx) {
            paste_riff(track_header, tc, 0, pos, riff, 0, 0);
            break;
        }
        if (!tc->next_column) {
            tc->next_column = expand_track(track_header, 0);
        }
        tc = tc->next_column;
    }
    return 1;
}

/*
================
paste_into_video

Gives the video data of a riff pasted on a video track to the renderer.
================
*/
void paste_into_video(TRACK_HEADER *track_header, TRACK_COLUMN *track_column, int pos, RIFF *the_riff)
{
    int type;

    pos--;

    if (track_header == wave_track) {
        type = 1;
    } else if (track_header == particle_track) {
        type = 2;
    } else if (track_header == deltamap_track) {
        type = 3;
    } else if (track_header == palette_track) {
        type = 4;
    } else {
        return;
    }
    render_paste_riff(the_riff->data, pos, type, track_column->curr_col);
}

/*
================
delete_into_video

Takes the riff at row pos of a video track out of the renderer.
================
*/
void delete_into_video(TRACK_HEADER *track_header, TRACK_COLUMN *track_column, int pos, int object_nr)
{
    int type;

    if (track_header == wave_track) {
        type = 1;
    } else if (track_header == particle_track) {
        type = 2;
    } else if (track_header == deltamap_track) {
        type = 3;
    } else if (track_header == palette_track) {
        type = 4;
    } else {
        return;
    }
    render_delete_riff(pos - 1, type, object_nr);
}

/*
================
paste_riff

Puts a riff, or the held selection if allow_multi is set, into a column from row pos, where it fits and the
type matches. child_riff above 0 pastes a copy of that length. create_hist records it for undo. A NULL riff
only says that the palette is empty. Returns 1 if it pasted.
================
*/
int paste_riff(TRACK_HEADER *track_header, TRACK_COLUMN *track_column, char create_hist, int pos, void *riff,
        int allow_multi, int child_riff)
{
    RIFF *the_riff;
    RIFF *new_riff;
    TRACK_HEADER *new_th;
    TRACK_COLUMN *new_tc;
    int i;
    int overwrite_riff;
    int found;
    int num_pasted;
    int error;
    RIFF *sriff;

    sriff = riff;

    if (!riff) {
        found = 0;
        for (i = 0; i < 1000; i++) {
            if (riff_palette->track_column->riff[i]) {
                found = 1;
                break;
            }
        }
        if (found == 0) {
            if (track_header->type == 0 || track_header->type == 2 || track_header->type == 3
                    || track_header->type == 1) {
                show_message(Translate(212), 1, 0, 320 - messpop.origw / 2, 128 - messpop.origh / 2, NULL, NULL);
            }
            if (track_header->type == 4 || track_header->type == 5 || track_header->type == 6
                    || track_header->type == 7) {
                show_message(Translate(402), 1, 0, 320 - messpop.origw / 2, 128 - messpop.origh / 2, NULL, NULL);
            }
        }
        return 0;
    }

    // BUG: track_header is read here, before it is tested for NULL
    if (track_header->contracting) {
        while (track_header->contracting || track_header->expanding) {
            expand_contract_track_update(track_header);
        }
        return 0;
    }

    if (!track_header) {
        return 0;
    }
    if (!track_column) {
        return 0;
    }
    if (pos <= 0 || sriff->length + pos > 1000) {
        return 0;
    }
    if (child_riff < 0) {
        return 0;
    }
    if (popup_mode != -1 && message.message_up) {
        return 0;
    }

    if (riff == multi_riff && allow_multi) {
        for (i = 0; i < 100; i++) {
            multi_riff_header[i] = NULL;
            multi_riff_column[i] = NULL;
        }

        new_th = track_header;
        new_tc = track_column;
        for (i = 0; i < 100; i++) {
            multi_riff_header[i] = new_th;
            multi_riff_column[i] = new_tc;
            if (!new_tc->next_column) {
                new_th = new_th->next_th;
                if (!new_th) {
                    break;
                }
                new_tc = new_th->track_column;
            } else {
                new_tc = new_tc->next_column;
            }
        }

        num_pasted = 0;
        error = 1;
        for (i = 0; i < multi_riff_count; i++) {
            if (multi_riff[i].yoffset + pos >= 1000) {
                continue;
            }

            if (multi_riff[i].xoffset >= 100) {
                continue;
            }
            new_th = multi_riff_header[multi_riff[i].xoffset];
            new_tc = multi_riff_column[multi_riff[i].xoffset];
            if (!new_th) {
                continue;
            }
            if (!new_tc) {
                continue;
            }

            if (paste_riff(new_th, new_tc, 0, multi_riff[i].yoffset + pos, multi_riff[i].riff, 0,
                    multi_riff[i].length)) {
                if (num_pasted == 0) {
                    create_undo_hist(paste_riff_selection, new_th, new_tc, multi_riff[i].riff,
                            multi_riff[i].yoffset + pos, NULL);
                } else {
                    create_undo_hist_bd(paste_riff, new_th, new_tc, multi_riff[i].riff, multi_riff[i].yoffset + pos,
                            NULL);
                }
                num_pasted++;
            } else if (multi_riff[i].riff->type == new_th->type) {
                error = 0;
            }
        }
        if (num_pasted == 0 && error) {
            show_message(Translate(257), 1, 0, -1, -1, NULL, NULL);
        }
        return 1;
    }

    the_riff = riff;

    if (pointer.data_store && pointer.data_store != multi_riff && the_riff->type != track_header->type
            && track_header != riff_palette && track_header != video_palette) {
        show_message(Translate(210), 1, 0, 320 - messpop.origw / 2, 128 - messpop.origh / 2, NULL, NULL);
        return 0;
    }
    if (the_riff->type != track_header->type && track_header != riff_palette && track_header != video_palette) {
        return 0;
    }

    overwrite_riff = 0;
    for (i = pos; i > 0; i--) {
        if (track_column->riff[i]) {
            if (pos <= track_column->riff[i]->length + i - 1) {
                overwrite_riff = 1;
                break;
            }
        }
    }
    for (i = pos; i < the_riff->length + pos; i++) {
        if (i >= 1000) {
            break;
        }
        if (track_column->riff[i]) {
            overwrite_riff = 1;
            break;
        }
    }
    if (pointer.data_store && pointer.data_store != multi_riff && overwrite_riff) {
        show_message(Translate(211), 1, 0, 320 - messpop.origw / 2, 128 - messpop.origh / 2, NULL, NULL);
        return 0;
    }
    if (overwrite_riff) {
        return 0;
    }

    if (child_riff > 0) {
        new_riff = create_riff(the_riff->type, child_riff, the_riff->r, the_riff->g, the_riff->b, (void *) 2,
                (void *) 1, NULL, the_riff->name);
        if (child_riff > 1) {
            new_riff->graphic1 = (void *) 3;
        }
        new_riff->parent = the_riff;
        the_riff = new_riff;
    }

    track_column->riff[pos] = the_riff;
    if (track_column == track_header->last_column) {
        expand_track(track_header, 0);
    }
    if (create_hist) {
        create_undo_hist(paste_riff, track_header, track_column, the_riff, pos, NULL);
    }

    if (track_header == rhythm_track || track_header == bass_track || track_header == melody_track
            || track_header == vocals_track) {
        SS_put_riff_in_track(track_column->column_index, pos - 1, the_riff->riff_nr);
    }

    if (track_header == wave_track || track_header == particle_track || track_header == deltamap_track
            || track_header == palette_track) {
        paste_into_video(track_header, track_column, pos, the_riff);
    }
    return 1;
}

int pal_pos = 0;

int pal_contract = 0;

/*
================
delete_riff_from_palette

Removes the riff the_deleted_riff from its palette and every place it is used on the tracks, then closes the
gap in the palette. aut is 0 when the user deletes, which records it for undo, and 1 from delete_riff without
history, which frees the riff.
================
*/
void delete_riff_from_palette(char aut)
{
    TRACK_HEADER *th;
    TRACK_COLUMN *tc;
    int i;
    int y;

    if (aut == 0) {
        create_undo_hist(delete_riff, pal_header, pal_column, pal_column->riff[pal_pos], pal_pos, NULL);
    }

    pal_column->riff[pal_pos] = NULL;

    th = rhythm_track;
    while (th) {
        tc = th->track_column;
        while (tc) {
            for (i = 0; i < 1000; i++) {
                this_riff = tc->riff[i];

                if (!this_riff) {
                    continue;
                }
                if (this_riff->parent) {
                    this_riff = this_riff->parent;
                }
                if (this_riff != the_deleted_riff) {
                    continue;
                }

                while (th->contracting || th->expanding) {
                    expand_contract_track_update(th);
                }

                if (aut == 0) {
                    create_undo_hist_bd(delete_riff, th, tc, tc->riff[i], i, NULL);
                }

                if (tc->riff[i]->parent) {
                    free(tc->riff[i]->name);
                    free(tc->riff[i]);
                }

                tc->riff[i] = NULL;

                if ((th == rhythm_track || th == bass_track || th == melody_track || th == vocals_track) && aut == 0) {
                    SS_remove_riff_from_track(tc->column_index, i - 1);
                }

                if ((th == wave_track || th == particle_track || th == deltamap_track || th == palette_track)
                        && aut == 0) {
                    delete_into_video(th, tc, i, tc->curr_col);
                }

                if (pal_contract) {
                    contract_track(th);
                }
            }
            tc = tc->next_column;
        }
        th = th->next_th;
    }

    if (pointer.data_store == the_deleted_riff) {
        pointer.data_store = NULL;
    }

    if (aut == 0) {
        marked_riff = the_deleted_riff;

        y = remove_gaps_from_column(riff_palette->track_column);
        if (pal_header == riff_palette) {
            if (y < MAX_ROWS_ON_SCREEN - 2) {
                riff_palette->topriff = 0;
                riff_palette->scroll_y = 0;

                video_palette->topriff = 0;
                video_palette->scroll_y = 0;
            } else if (y <= riff_palette->topriff + MAX_ROWS_ON_SCREEN - 2) {
                riff_palette->topriff = y - MAX_ROWS_ON_SCREEN + 2;
                riff_palette->scroll_y = 0;

                video_palette->topriff = y - MAX_ROWS_ON_SCREEN + 2;
                video_palette->scroll_y = 0;
            }
        }
        y = remove_gaps_from_column(video_palette->track_column);
        if (pal_header == video_palette) {
            if (y < MAX_ROWS_ON_SCREEN - 2) {
                riff_palette->topriff = 0;
                riff_palette->scroll_y = 0;

                video_palette->topriff = 0;
                video_palette->scroll_y = 0;
            } else if (y <= riff_palette->topriff + MAX_ROWS_ON_SCREEN - 2) {
                riff_palette->topriff = y - MAX_ROWS_ON_SCREEN + 2;
                riff_palette->scroll_y = 0;

                video_palette->topriff = y - MAX_ROWS_ON_SCREEN + 2;
                video_palette->scroll_y = 0;
            }
        }
        return;
    }

    marked_riff = the_deleted_riff;
    free_marked_riff();
}

/*
================
delete_riff_from_palette_message

The "yes" of the question whether to delete a palette riff.
================
*/
void delete_riff_from_palette_message(void)
{
    delete_riff_from_palette(0);
}

/*
================
delete_riff

Deletes the riff at row pos of a column. For a palette riff it asks first. create_hist records it for undo,
contract narrows the track if a column becomes empty. Returns 0 if nothing is to delete.
================
*/
int delete_riff(TRACK_HEADER *track_header, TRACK_COLUMN *track_column, int pos, char create_hist, char contract)
{
    if (!track_header) {
        return 0;
    }
    if (!track_column) {
        return 0;
    }
    if (pos <= 0 || pos >= 1000) {
        return 0;
    }
    if (!track_column->riff[pos]) {
        return 0;
    }
    if (playing && (track_header == riff_palette || track_header == video_palette)) {
        return 0;
    }
    if (popup_mode == 100) {
        SS_stop_song();
    }
    if (pos == 1 && (track_header->type == 9 || track_header->type == 10 || track_header->type == 11
            || track_header->type == 12)) {
        show_message(Translate(214), 1, 0, -1, -1, NULL, NULL);
        return 0;
    }
    the_deleted_riff = track_column->riff[pos];

    if (track_header->type == 15) {
        SS_stop_song();

        pal_pos = pos;
        pal_contract = contract;
        pal_header = track_header;
        pal_column = track_column;
        if (create_hist) {
            show_message(Translate(215), 1, 1, -1, -1, NULL, delete_riff_from_palette_message);
        } else {
            delete_riff_from_palette(1);
        }
        return 1;
    }

    if (track_header->type == 14 && create_hist) {
        pal_pos = pos;
        pal_contract = contract;
        pal_header = track_header;
        pal_column = track_column;
        show_message(Translate(217), 1, 1, -1, -1, NULL, delete_riff_from_palette_message);
        return 1;
    }

    while (track_header->contracting || track_header->expanding) {
        expand_contract_track_update(track_header);
    }

    if (track_header == vol_track) {
        if (create_hist) {
            SS_get_bpm_vol_sfx_tracks((int) &SS_te);
            memcpy(&last_volume, &SS_te.vol_track[pos - 1], sizeof(last_volume));
            strcpy(oldname, the_deleted_riff->name);
        }
        SS_new_vol_track_env(pos - 1, 0, 0, 0, 0);
    } else if (track_header == bpm_track) {
        if (create_hist) {
            SS_get_bpm_vol_sfx_tracks((int) &SS_te);
            memcpy(&last_bpm, &SS_te.bpm_track[pos - 1], sizeof(last_bpm));
            strcpy(oldname, the_deleted_riff->name);
        }
        SS_new_bpm_track_env(pos - 1, 0, 0, 0, 0);
    } else if (track_header == sfx_track) {
        if (create_hist) {
            SS_get_bpm_vol_sfx_tracks((int) &SS_te);
            memcpy(&last_sfx, &SS_te.sfx_track[pos - 1], sizeof(last_sfx));
            strcpy(oldname, the_deleted_riff->name);
        }
        SS_new_fx_track_env(pos - 1, 0, 0, 0, 0, 0, 0, 0, 0);
    } else if (track_header == label_track) {
        if (create_hist) {
            oldlength = the_deleted_riff->length;
            strcpy(oldname, the_deleted_riff->name);
        }
    }
    if (create_hist) {
        create_undo_hist(delete_riff, track_header, track_column, track_column->riff[pos], pos, NULL);
    }

    if (track_column->riff[pos]->parent) {
        free(track_column->riff[pos]->name);
        free(track_column->riff[pos]);
    }

    track_column->riff[pos] = NULL;

    if (track_header == rhythm_track || track_header == bass_track || track_header == melody_track
            || track_header == vocals_track) {
        SS_remove_riff_from_track(track_column->column_index, pos - 1);
    }

    if (track_header == wave_track || track_header == particle_track || track_header == deltamap_track
            || track_header == palette_track) {
        delete_into_video(track_header, track_column, pos, track_column->curr_col);
    }

    if (contract) {
        contract_track(track_header);
    }
    return 1;
}

/*
================
add_to_riff_palette

Makes a sound riff of the given type (0 rhythm, 1 bass, 2 melody, 3 vocals) in the next colour of that type and
adds it to the end of the riff palette. Returns NULL if it can't.
================
*/
RIFF *add_to_riff_palette(int riff_nr, int length, char *name, int type)
{
    int newpos;
    int r;
    int g;
    int b;
    RIFF *new_riff;

    newpos = remove_gaps_from_column(riff_palette->track_column);
    if (newpos + length - 1 >= 1000) {
        return NULL;
    }

    switch (type) {
    case 0:
        r = r_colour[riff_rhythm_colour_idx].r;
        g = r_colour[riff_rhythm_colour_idx].g;
        b = r_colour[riff_rhythm_colour_idx].b;
        riff_rhythm_colour_idx++;
        riff_rhythm_colour_idx %= 16;
        break;
    case 1:
        r = b_colour[riff_bass_colour_idx].r;
        g = b_colour[riff_bass_colour_idx].g;
        b = b_colour[riff_bass_colour_idx].b;
        riff_bass_colour_idx++;
        riff_bass_colour_idx %= 16;
        break;
    case 2:
        r = g_colour[riff_melody_colour_idx].r;
        g = g_colour[riff_melody_colour_idx].g;
        b = g_colour[riff_melody_colour_idx].b;
        riff_melody_colour_idx++;
        riff_melody_colour_idx %= 16;
        break;
    case 3:
        r = y_colour[riff_vocals_colour_idx].r;
        g = y_colour[riff_vocals_colour_idx].g;
        b = y_colour[riff_vocals_colour_idx].b;
        riff_vocals_colour_idx++;
        riff_vocals_colour_idx %= 16;
        break;
    default:
        return NULL;
        break;
    }

    if (length < 2) {
        new_riff = create_riff(type, length, r, g, b, (void *) 2, NULL, NULL, name);
    } else {
        new_riff = create_riff(type, length, r, g, b, (void *) 3, (void *) 1, NULL, name);
    }
    if (!new_riff) {
        return NULL;
    }
    new_riff->riff_nr = riff_nr;
    paste_riff(riff_palette, riff_palette->track_column, 0, newpos, new_riff, 1, 0);
    return new_riff;
}

/*
================
add_to_video_palette

The same for a video riff (4 wave, 5 particle, 6 deltamap, 7 palette) and the video palette.
================
*/
RIFF *add_to_video_palette(int riff_nr, int length, char *name, int type)
{
    int newpos;
    int r;
    int g;
    int b;
    RIFF *new_riff;

    newpos = remove_gaps_from_column(video_palette->track_column);
    if (newpos >= 1000) {
        return NULL;
    }

    switch (type) {
    case 4:
        r = r_colour[video_wave_colour_idx].r;
        g = r_colour[video_wave_colour_idx].g;
        b = r_colour[video_wave_colour_idx].b;
        video_wave_colour_idx++;
        video_wave_colour_idx %= 16;
        break;
    case 5:
        r = b_colour[video_particle_colour_idx].r;
        g = b_colour[video_particle_colour_idx].g;
        b = b_colour[video_particle_colour_idx].b;
        video_particle_colour_idx++;
        video_particle_colour_idx %= 16;
        break;
    case 6:
        r = g_colour[video_deltamap_colour_idx].r;
        g = g_colour[video_deltamap_colour_idx].g;
        b = g_colour[video_deltamap_colour_idx].b;
        video_deltamap_colour_idx++;
        video_deltamap_colour_idx %= 16;
        break;
    case 7:
        r = y_colour[video_palette_colour_idx].r;
        g = y_colour[video_palette_colour_idx].g;
        b = y_colour[video_palette_colour_idx].b;
        video_palette_colour_idx++;
        video_palette_colour_idx %= 16;
        break;
    default:
        return NULL;
        break;
    }

    if (length < 2) {
        new_riff = create_riff(type, length, r, g, b, (void *) 2, NULL, NULL, name);
    } else {
        new_riff = create_riff(type, length, r, g, b, (void *) 3, (void *) 1, NULL, name);
    }
    if (!new_riff) {
        return NULL;
    }
    new_riff->riff_nr = riff_nr;
    paste_riff(video_palette, video_palette->track_column, 0, newpos, new_riff, 1, 0);
    return new_riff;
}

/*
================
draw_track_header

Draws the icon above each column of a track and shades the muted columns.
================
*/
void draw_track_header(TRACK_HEADER *track_header)
{
    TRACK_COLUMN *tc;
    int idx;
    int count;
    int mainh;
    int minorh;
    int mainw;
    int minorw;
    int x;
    int y;

    count = 0;
    tc = track_header->track_column;
    while (tc) {
        mainh = track_header->header_height;
        mainw = track_header->col_width;
        minorh = vitems[(int) track_header->icon].h;
        minorw = vitems[(int) track_header->icon].w;
        x = track_header->start_x + track_header->scroll_x + track_header->col_width * count + (mainw - minorw) / 2;
        y = track_header->start_y + (mainh - minorh) / 2;

        idx = (int) track_header->icon;
        if (tc != track_header->track_column) {
            idx = (int) track_header->icon2;
        }
        if (track_header->next_th && track_header->start_x >= rhythm_track->start_x) {
            if (x >= track_header->next_th->start_x + track_header->next_th->scroll_x) {
                break;
            }
        }

        RectPacketShaded(x << 4, y << 4, (x + vitems[idx].w) << 4, (y + vitems[idx].h) << 4, 200, 0, 0, 0, 0, 0, 0,
                127, 127);

        TexturedSpritePacket(FontTex, x << 4, y << 4, vitems[idx].w << 4, vitems[idx].h << 4, 128, 128, 128,
                vitems[idx].x << 4, vitems[idx].y << 4, (vitems[idx].x + vitems[idx].w) << 4,
                (vitems[idx].y + vitems[idx].h) << 4, 200);

        track_right_edge = x + vitems[idx].w;

        if (tc->mute) {
            RectPacketShaded(x << 4, TRACK_TOP << 4, (x + vitems[idx].w) << 4, (TRACK_TOP + TRACK_HEIGHT) << 4, 205, 0,
                    0, 0, 0, 0, 0, 47, 47);
        }

        tc = tc->next_column;
        count++;
    }
}

/*
================
draw_track_column

Draws the riffs of a column on screen, head, middle and end, and flashes the uses of the held riff.
================
*/
void draw_track_column(TRACK_HEADER *track_header, TRACK_COLUMN *track_column)
{
    int idx;
    int y;
    int i;
    int top_riff;
    int hx0;
    int hx1;
    int hy0;
    int hy1;
    int last_riff;
    RIFF *check_riff;

    if (track_header->next_th && track_header->next_th->start_x + track_header->scroll_x < track_header->start_x
            + track_header->scroll_x + track_column->curr_col * track_header->col_width) {
        return;
    }

    last_riff = -1;
    for (i = track_header->topriff; i >= 0; i--) {
        if (track_column->riff[i]) {
            last_riff = i;
            break;
        }
    }

    top_riff = track_header->topriff;
    for (y = -12, i = top_riff; i < top_riff + MAX_ROWS_ON_SCREEN + 1; i++, y += track_header->section_height) {
        if (i >= 1000) {
            break;
        }

        if (track_column->riff[i]) {
            last_riff = i;

            idx = (int) track_column->riff[i]->graphic1;
            TexturedSpritePacket(FontTex, (track_header->start_x + track_header->scroll_x
                    + track_column->curr_col * track_header->col_width) << 4,
                    (track_header->yoffset + track_header->scroll_y + y) << 4, track_header->col_width << 4,
                    track_header->section_height << 4, track_column->riff[i]->r, track_column->riff[i]->g,
                    track_column->riff[i]->b, vitems[idx].x << 4, vitems[idx].y << 4,
                    (vitems[idx].x + vitems[idx].w) << 4, (vitems[idx].y + vitems[idx].h) << 4, 7);

            check_riff = track_column->riff[i];
            if (check_riff->parent) {
                check_riff = check_riff->parent;
            }
            if (pointer.data_store && pointer.data_store == check_riff) {
                hx0 = track_header->start_x + track_header->scroll_x + track_column->curr_col * 24;
                hy0 = track_header->yoffset + y + track_header->scroll_y;
                hx1 = hx0 + 24;
                hy1 = hy0 + 12;
                RectPacketShaded(hx0 << 4, hy0 << 4, hx1 << 4, hy1 << 4, 20, 0, 0, 0, 0, 0, 0, alphariff, alphariff);
            }
            continue;
        }
        if (last_riff != -1) {
            idx = -1;
            if (track_column->riff[last_riff]->length + last_riff - 1 == i) {
                idx = (int) track_column->riff[last_riff]->graphic3;
            } else if (i < track_column->riff[last_riff]->length + last_riff - 1) {
                idx = (int) track_column->riff[last_riff]->graphic2;
            }
            if (idx != -1) {
                TexturedSpritePacket(FontTex, (track_header->start_x + track_header->scroll_x
                        + track_column->curr_col * track_header->col_width) << 4,
                        (track_header->yoffset + track_header->scroll_y + y) << 4, track_header->col_width << 4,
                        track_header->section_height << 4, track_column->riff[last_riff]->r,
                        track_column->riff[last_riff]->g, track_column->riff[last_riff]->b, vitems[idx].x << 4,
                        vitems[idx].y << 4, (vitems[idx].x + vitems[idx].w) << 4, (vitems[idx].y + vitems[idx].h) << 4,
                        7);

                check_riff = track_column->riff[last_riff];
                if (check_riff->parent) {
                    check_riff = check_riff->parent;
                }
                if (pointer.data_store && pointer.data_store == check_riff) {
                    hx0 = track_header->start_x + track_header->scroll_x + track_column->curr_col * 24;
                    hy0 = track_header->yoffset + y + track_header->scroll_y;
                    hx1 = hx0 + 24;
                    hy1 = hy0 + 12;
                    RectPacketShaded(hx0 << 4, hy0 << 4, hx1 << 4, hy1 << 4, 20, 0, 0, 0, 0, 0, 0, alphariff,
                            alphariff);
                }
            }
        }
    }
}

/*
================
draw_time_column

Draws the row numbers of the time track, yellow where there is a bookmark.
================
*/
void draw_time_column(TRACK_HEADER *track_header, TRACK_COLUMN *track_column)
{
    int y;
    int i;
    int top_riff;
    char s[10];

    top_riff = track_header->topriff;
    for (y = -12, i = top_riff; i < top_riff + MAX_ROWS_ON_SCREEN + 2; i++, y += track_header->section_height) {
        if (i >= 1000) {
            break;
        }

        FontColour(&mainfont, 128, 128, 128);
        if (currSkin == 5) {
            FontColour(&mainfont, 0, 0, 0);
        }
        if (currSkin == 1) {
            FontColour(&mainfont, 0, 0, 0);
        }
        if (currSkin == 0) {
            FontColour(&mainfont, 0, 0, 0);
        }
        if (currSkin == 9) {
            FontColour(&mainfont, 0, 0, 0);
        }

        if (track_column->riff[i]) {
            FontColour(&mainfont, 200, 200, 0);
        }

        sprintf(s, "%03d", i);
        FontCentre(&mainfont, s, track_header->start_x, track_header->start_x + track_header->col_width,
                track_header->yoffset + (track_header->scroll_y + y) - 1, 9, 1.0f, 6);
    }
}

/*
================
scroll_track_up

Scrolls a track, or the list of labels, towards row 0; speed is in sixteenths of a pixel. While the song
plays it rewinds instead, except on the palettes.
================
*/
void scroll_track_up(TRACK_HEADER *track_header, int speed)
{
    int trackspeed;
    int pixelspeed;

    if (playing && track_header != riff_palette && track_header != video_palette) {
        SS_fast_rewind(speed);
        return;
    }

    if (show_label) {
        if (top_label <= 0) {
            return;
        }
        speed &= ~1;
        trackspeed = (speed >> 4) / track_header->section_height;
        pixelspeed = (speed >> 4) % track_header->section_height;

        label_scroll_y += pixelspeed;
        top_label -= trackspeed;
        top_label -= label_scroll_y / track_header->section_height;
        label_scroll_y %= track_header->section_height;

        if (top_label <= 0) {
            top_label = 0;
            label_scroll_y = 0;
        }

        return;
    }

    if (track_header->topriff <= 0) {
        return;
    }
    speed &= ~1;
    trackspeed = (speed >> 4) / track_header->section_height;
    pixelspeed = (speed >> 4) % track_header->section_height;

    track_header->scroll_y += pixelspeed;
    track_header->topriff -= trackspeed;
    track_header->topriff -= track_header->scroll_y / track_header->section_height;
    track_header->scroll_y %= track_header->section_height;

    if (track_header->topriff <= 0) {
        track_header->topriff = 0;
        track_header->scroll_y = 0;
    }
}

/*
================
scroll_track_down

The same downwards. The two palettes stop together at the end of the longer one.
================
*/
void scroll_track_down(TRACK_HEADER *track_header, int speed)
{
    int trackspeed;
    int pixelspeed;
    int i;
    int riffcount;

    riffcount = 0;

    if (playing && track_header != riff_palette && track_header != video_palette) {
        if (ss_vb_update.song_position < 998) {
            SS_fast_forward(speed);
        } else {
            force_stop_song(0);
        }
        return;
    }

    if (show_label) {
        if (count < MAX_ROWS_ON_SCREEN) {
            return;
        }
        speed &= ~1;
        trackspeed = (speed >> 4) / track_header->section_height;
        pixelspeed = (speed >> 4) % track_header->section_height;

        label_scroll_y -= pixelspeed;
        top_label += trackspeed;
        top_label -= label_scroll_y / track_header->section_height;
        label_scroll_y %= track_header->section_height;

        if (top_label + MAX_ROWS_ON_SCREEN - 2 >= count) {
            top_label = count - MAX_ROWS_ON_SCREEN + 2;
            label_scroll_y = 0;
        }

        return;
    }

    if (track_header->topriff >= 998) {
        return;
    }
    speed &= ~1;
    trackspeed = (speed >> 4) / track_header->section_height;
    pixelspeed = (speed >> 4) % track_header->section_height;

    track_header->scroll_y -= pixelspeed;
    track_header->topriff += trackspeed;
    track_header->topriff -= track_header->scroll_y / track_header->section_height;
    track_header->scroll_y %= track_header->section_height;

    if (track_header == riff_palette || track_header == video_palette) {
        riffcount = 0;
        for (i = 0; i < 1000;) {
            if (riff_palette->track_column->riff[i]) {
                riffcount += riff_palette->track_column->riff[i]->length;
                i += riff_palette->track_column->riff[i]->length;
                continue;
            } else if (video_palette->track_column->riff[i]) {
                riffcount += video_palette->track_column->riff[i]->length;
                i += video_palette->track_column->riff[i]->length;
                continue;
            }
            i++;
        }

        if (riffcount < MAX_ROWS_ON_SCREEN - 2) {
            riff_palette->topriff = 0;
            riff_palette->scroll_y = 0;

            video_palette->topriff = 0;
            video_palette->scroll_y = 0;
            return;
        }
        if (riffcount <= riff_palette->topriff + MAX_ROWS_ON_SCREEN - 2) {
            riff_palette->topriff = riffcount - MAX_ROWS_ON_SCREEN + 2;
            riff_palette->scroll_y = 0;

            video_palette->topriff = riffcount - MAX_ROWS_ON_SCREEN + 2;
            video_palette->scroll_y = 0;
        }
    } else if (track_header->topriff >= 998) {
        track_header->topriff = 998;
        track_header->scroll_y = 0;
    }
}

/*
================
scroll_track_left

Moves a track to the right on screen, showing what is left of it, up to its place.
================
*/
void scroll_track_left(TRACK_HEADER *track_header, int speed)
{
    track_header->scroll_x += speed >> 5;
    if (track_header->scroll_x > 0) {
        track_header->scroll_x = 0;
    }
}

/*
================
scroll_track_right

Moves a track to the left on screen, showing what is right of it, up to the width of all columns.
================
*/
void scroll_track_right(TRACK_HEADER *track_header, int speed)
{
    TRACK_HEADER *th;
    TRACK_COLUMN *tc;
    int min = 0;

    th = vol_track;
    while (th) {
        tc = th->track_column;
        while (tc) {
            min += th->col_width;
            tc = tc->next_column;
        }
        th = th->next_th;
    }
    min = -min + palette_track->col_width;

    track_header->scroll_x -= speed >> 5;
    if (track_header->scroll_x < min) {
        track_header->scroll_x = min;
    }
}

/*
================
init_gravity_against_pointer

Starts a new search for the button nearest to the pointer.
================
*/
void init_gravity_against_pointer(void)
{
    gravity.dclosest = 100000;    // nothing found yet
    gravity.x = 0;
    gravity.y = 0;
    gravity.w = 0;
    gravity.h = 0;

    over_button = 0;
}

/*
================
check_gravity_against_pointer

Takes a button's box as the one to pull the pointer to if the pointer is in it, or if it is the nearest so far
and the pointer has been in none.
================
*/
void check_gravity_against_pointer(int x, int y, int w, int h)
{
    int d;
    int ty;
    int tx;
    int rx;
    int ry;

    rx = x + w / 2;
    ry = y + h / 2;
    tx = abs((int) (pointer.posx - rx));
    ty = abs((int) (pointer.posy - ry));
    d = sqrt(tx * tx + ty * ty);

    if (x <= pointer.posx && x + w > pointer.posx && y <= pointer.posy && y + h > pointer.posy) {
        over_button = 1;

        gravity.dclosest = d;
        gravity.x = x;
        gravity.y = y;
        gravity.w = w;
        gravity.h = h;
    }

    if (over_button == 0 && d < gravity.dclosest) {
        gravity.dclosest = d;
        gravity.x = x;
        gravity.y = y;
        gravity.w = w;
        gravity.h = h;
    }
}

/*
================
apply_gravity

Pulls the pointer towards the middle of the box found.
================
*/
void apply_gravity(void)
{
    if (gravity.dclosest != 100000) {
        set_gravity_point(gravity.w / 2 + gravity.x, gravity.h / 2 + gravity.y);
        move_to_point();
    }
}

/*
================
check_for_gravity

Offers the cells of a column to the pointer's gravity. Over an empty cell of the volume, tempo or effect track
it also makes the hint the value in force there.
================
*/
void check_for_gravity(TRACK_HEADER *track_header, TRACK_COLUMN *track_column)
{
    int i;
    int y;
    int x;
    int songpos;

    if (popup_mode != -1 && letgo == 1 && message.message_up) {
        return;
    }
    if (run_diamond) {
        return;
    }
    if (mem_pop) {
        return;
    }
    if (track_header->scroll_x % track_header->col_width != 0) {
        return;
    }

    x = track_header->start_x + track_header->scroll_x + track_column->curr_col * track_header->col_width;
    for (i = 0; i < MAX_ROWS_ON_SCREEN; i++) {
        y = track_header->yoffset + track_header->section_height * i;
        check_gravity_against_pointer(x, y, track_header->col_width, track_header->section_height);
    }

    if (track_header->start_x + track_header->scroll_x + track_column->curr_col * track_header->col_width
            >= pointer.posx) {
        return;
    }
    if (track_header->start_x + track_header->scroll_x + track_header->col_width
            + track_column->curr_col * track_header->col_width <= pointer.posx) {
        return;
    }
    for (i = 0; i < MAX_ROWS_ON_SCREEN; i++) {
        y = track_header->yoffset + track_header->section_height * i;

        if (y >= pointer.posy) {
            continue;
        }
        if (pointer.posy >= track_header->section_height + y) {
            continue;
        }
        // the value in force is that of the last entry above, unless it reaches down to this row
        songpos = i + label_track->topriff;

        if (track_header->type == 10) {
            if (!track_header->track_column->riff[songpos + 1]) {
                for (i = songpos + 1; i > 0; i--) {
                    if (track_header->track_column->riff[i]) {
                        if (track_header->track_column->riff[i]->length + i > songpos + 1) {
                            break;
                        }

                        sprintf(the_hint[0], "%s: %03d", Translate(6), ((unsigned int) SS_te.vol_track[i - 1].to / 40)
                                & 0xFFFF);
                        break;
                    }
                }
            }
        }

        if (track_header->type == 11) {
            if (!track_header->track_column->riff[songpos + 1]) {
                for (i = songpos + 1; i > 0; i--) {
                    if (track_header->track_column->riff[i]) {
                        if (track_header->track_column->riff[i]->length + i > songpos + 1) {
                            break;
                        }

                        sprintf(the_hint[0], "%s: %03d", Translate(8), SS_te.bpm_track[i - 1].to);
                        break;
                    }
                }
            }
        }

        if (track_header->type == 12) {
            if (!track_header->track_column->riff[songpos + 1]) {
                for (i = songpos + 1; i > 0; i--) {
                    if (track_header->track_column->riff[i]) {
                        if (track_header->track_column->riff[i]->length + i > songpos + 1) {
                            break;
                        }

                        sprintf(the_hint[0], "%s", track_header->track_column->riff[i]->name);
                        break;
                    }
                }
            }
        }

        break;
    }
}

/*
================
process_track_pad

Scrolls the focused track with the d-pad, and goes on until a whole row or column is reached.
================
*/
void process_track_pad(TRACK_HEADER *track_header)
{
    static int last_pad_UD = 0;
    static int last_pad_LR = 0;

    if (popup_mode != -1 && letgo == 1) {
        return;
    }
    if (mem_pop) {
        return;
    }

    if (paddata.PADLup && paddata.PADstart == 0 && message.message_up == 0 && run_diamond == 0) {
        scroll_track_up(track_header, paddata.PADLup);
        last_pad_UD = 1;
    } else if (paddata.PADLdown && paddata.PADstart == 0 && message.message_up == 0 && run_diamond == 0) {
        scroll_track_down(track_header, paddata.PADLdown);
        last_pad_UD = 2;
    } else if (popup_mode == -1 || startheader->start_x >= rhythm_track->start_x) {
        if (paddata.PADLleft && track_header->no_scroll_horizontal == 0 && message.message_up == 0
                && run_diamond == 0) {
            scroll_track_left(track_header, paddata.PADLleft);
            last_pad_LR = 3;
        } else if (paddata.PADLright && track_header->no_scroll_horizontal == 0 && message.message_up == 0
                && run_diamond == 0) {
            scroll_track_right(track_header, paddata.PADLright);
            last_pad_LR = 4;
        }
    }
    switch (last_pad_UD) {
    case 1:
        if (show_label && label_scroll_y) {
            scroll_track_up(track_header, 16);
        } else if (track_header->scroll_y) {
            scroll_track_up(track_header, 16);
        } else {
            last_pad_UD = 0;
        }
        break;
    case 2:
        if (show_label && label_scroll_y) {
            scroll_track_down(track_header, 16);
        } else if (track_header->scroll_y) {
            scroll_track_down(track_header, 16);
        } else {
            last_pad_UD = 0;
        }
        break;
    }
    switch (last_pad_LR) {
    case 3:
        if (track_header->scroll_x % track_header->col_width != 0 && track_header->no_scroll_horizontal == 0) {
            scroll_track_left(track_header, 32);
        } else if (track_header->no_scroll_horizontal == 0) {
            last_pad_LR = 0;
        }
        break;
    case 4:
        if (track_header->scroll_x % track_header->col_width != 0 && track_header->no_scroll_horizontal == 0) {
            scroll_track_right(track_header, 32);
        } else if (track_header->no_scroll_horizontal == 0) {
            last_pad_LR = 0;
        }
        break;
    }
}

/*
================
set_track_focus

Gives the d-pad to the palettes or to the tracks, by where the pointer is. While a riff is held it keeps that
riff in view in the palettes.
================
*/
void set_track_focus(void)
{
    int i;
    int left_to_scroll = 0;
    TRACK_HEADER *th;

    if (riff_palette->start_x - 5 < pointer.posx && video_palette->start_x + video_palette->header_width > pointer.posx
            && riff_palette->start_y < pointer.posy && TRACK_TOP + TRACK_HEIGHT > pointer.posy) {
        riff_palette->focus = 1;
        video_palette->focus = 1;
        time_track->focus = 0;
        label_track->focus = 0;
        vol_track->focus = 0;
        bpm_track->focus = 0;
        sfx_track->focus = 0;
        rhythm_track->focus = 0;
        bass_track->focus = 0;
        melody_track->focus = 0;
        vocals_track->focus = 0;
        wave_track->focus = 0;
        particle_track->focus = 0;
        deltamap_track->focus = 0;
        palette_track->focus = 0;

        if (vol_track->scroll_x % vol_track->col_width != 0) {
            left_to_scroll = vol_track->scroll_x % vol_track->col_width;
            th = vol_track;
            while (th) {
                th->scroll_x -= left_to_scroll;
                th = th->next_th;
            }
        }

        if (time_track->scroll_y % time_track->section_height != 0) {
            left_to_scroll = time_track->scroll_y % time_track->section_height;
            th = time_track;
            while (th) {
                th->scroll_y -= left_to_scroll;
                th = th->next_th;
            }
        }
        return;
    }

    riff_palette->focus = 0;
    video_palette->focus = 0;
    time_track->focus = 1;
    label_track->focus = 1;
    vol_track->focus = 1;
    bpm_track->focus = 1;
    sfx_track->focus = 1;
    rhythm_track->focus = 1;
    bass_track->focus = 1;
    melody_track->focus = 1;
    vocals_track->focus = 1;
    wave_track->focus = 1;
    particle_track->focus = 1;
    deltamap_track->focus = 1;
    palette_track->focus = 1;

    if (!pointer.data_store) {
        if (video_palette->scroll_y % video_palette->section_height != 0) {
            left_to_scroll = video_palette->scroll_y % video_palette->section_height;
            video_palette->scroll_y -= left_to_scroll;
            riff_palette->scroll_y -= left_to_scroll;
        }
    }

    if (pointer.data_store && message.message_up == 0) {
        for (i = 1; i < 1000; i++) {
            if (riff_palette->track_column->riff[i] == pointer.data_store) {
                if (i <= riff_palette->topriff) {
                    scroll_track_up(riff_palette, 255);
                    scroll_track_up(video_palette, 255);
                    break;
                } else if (i > MAX_ROWS_ON_SCREEN - 2 + riff_palette->topriff) {
                    scroll_track_down(video_palette, 255);
                    scroll_track_down(riff_palette, 255);
                    break;
                } else {
                    left_to_scroll = video_palette->scroll_y % video_palette->section_height;
                    video_palette->scroll_y -= left_to_scroll;
                    riff_palette->scroll_y -= left_to_scroll;
                }
            }
        }
    }
    if (pointer.data_store && message.message_up == 0) {
        for (i = 1; i < 1000; i++) {
            if (video_palette->track_column->riff[i] == pointer.data_store) {
                if (i <= video_palette->topriff) {
                    scroll_track_up(riff_palette, 400);
                    scroll_track_up(video_palette, 400);
                    break;
                } else if (i > MAX_ROWS_ON_SCREEN - 2 + video_palette->topriff) {
                    scroll_track_down(riff_palette, 400);
                    scroll_track_down(video_palette, 400);
                    break;
                } else {
                    left_to_scroll = video_palette->scroll_y % video_palette->section_height;
                    video_palette->scroll_y -= left_to_scroll;
                    riff_palette->scroll_y -= left_to_scroll;
                }
            }
        }
    }
}

/*
================
Draw_track_grid

Draws the grid behind the tracks and marks the row under the pointer, which also becomes calc_video_pos.
================
*/
void Draw_track_grid(void)
{
    int x;
    int y;
    int x2;
    int r;
    int g;
    int b;
    int GRID_ALPHA;
    int i;
    int drawline;

    GRID_ALPHA = 16;
    r = g = b = 0;
    if (currSkin == 0) {
        GRID_ALPHA = 32;
    }
    if (currSkin == 1) {
        GRID_ALPHA = 20;
    }
    if (currSkin == 3) {
        GRID_ALPHA = 32;
    }
    if (currSkin == 9) {
        GRID_ALPHA = 20;
    }
    if (currSkin == 7) {
        r = g = b = 90;
        GRID_ALPHA = 48;
    }
    if (currSkin == 6) {
        GRID_ALPHA = 30;
    }

    RectPacketShaded(time_track->start_x << 4, time_track->start_y << 4,
            (label_track->start_x + label_track->col_width) << 4, (TRACK_TOP + TRACK_HEIGHT + 5) << 4, 6, 0, 0, 0, 0,
            0, 0, GRID_ALPHA, GRID_ALPHA);

    LinePacketShaded(time_track->start_x << 4, TRACK_TOP << 4, time_track->start_x << 4,
            (TRACK_TOP + TRACK_HEIGHT) << 4, 10, 128, 128, 128, 128, 128, 128, 128, 128);
    LinePacketShaded((label_track->start_x + 23) << 4, TRACK_TOP << 4, (label_track->start_x + 23) << 4,
            (TRACK_TOP + TRACK_HEIGHT) << 4, 10, 128, 128, 128, 128, 128, 128, 128, 128);

    LinePacketShaded((TRACK_LEFT + 24) << 4, (TRACK_TOP + 12) << 4, (TRACK_LEFT + 24) << 4,
            (TRACK_TOP + TRACK_HEIGHT) << 4, 6, 0, 0, 0, 0, 0, 0, GRID_ALPHA, GRID_ALPHA);

    x2 = track_right_edge;
    if (x2 > TRACK_LEFT + TRACK_WIDTH) {
        x2 = TRACK_LEFT + TRACK_WIDTH;
    }

    x = vol_track->start_x + vol_track->scroll_x;
    while (x <= x2) {
        if (x > label_track->start_x + 24) {
            LinePacketShaded(x << 4, (TRACK_TOP + 12) << 4, x << 4, (TRACK_TOP + TRACK_HEIGHT) << 4, 6,
                    (unsigned char) r, g, b, r, g, b, GRID_ALPHA, GRID_ALPHA);
        }
        x += vol_track->col_width;
    }

    drawline = 1;
    if (currSkin == 5 && main_positions.videopreview.x <= pointer.posx
            && main_positions.videopreview.x + main_positions.videopreview.w > pointer.posx
            && main_positions.videopreview.y <= pointer.posy
            && main_positions.videopreview.y + main_positions.videopreview.h > pointer.posy) {
        drawline = 0;
    }

    for (y = riff_palette->start_y + riff_palette->header_height, i = time_track->topriff;
            y < TRACK_TOP + TRACK_HEIGHT; y += riff_palette->section_height, i++) {
        if (y < pointer.posy && riff_palette->section_height + y > pointer.posy && TRACK_LEFT < pointer.posx
                && TRACK_LEFT + TRACK_WIDTH > pointer.posx && popup_mode == -1 && run_diamond == 0
                && message.message_up == 0 && mem_pop == 0 && i < 999 && drawline) {
            RectPacketShaded(TRACK_LEFT << 4, (y + 1) << 4, x2 << 4, (label_track->section_height + y) << 4, 6, 0, 0,
                    0, 0, 0, 0, 20, 20);
            calc_video_pos = i;
            pos_in_song = i;
        }
        LinePacketShaded(TRACK_LEFT << 4, y << 4, x2 << 4, y << 4, 6, r, g, b, r, g, b, GRID_ALPHA, GRID_ALPHA);
    }
}

/*
================
draw_song_title

Draws the bar above the tracks: song name, play time, the time of the row under the pointer and the level
bars. A click on the name starts renaming the song.
================
*/
void draw_song_title(void)
{
    int song_w;
    int play_w;
    int pos_w;
    int the_time;
    int fw = 6;
    int song_x;
    int pos_x;
    char play_buffer[32];
    char pos_buffer[32];

    if (playing == 0 && song_title_alpha < 127) {
        song_title_alpha += 2;
    } else if (playing && song_title_alpha > 0) {
        song_title_alpha -= 2;
    }
    if (song_title_alpha > 127) {
        song_title_alpha = 127;
    }
    if (song_title_alpha < 0) {
        song_title_alpha = 0;
    }

    // the time comes packed as hours, minutes and seconds, a byte each
    the_time = SS_get_track_time(pos_in_song);
    track_info.Possecs = the_time & 0xFF;
    track_info.Posmins = (the_time & 0xFF00) >> 8;
    track_info.Poshours = (the_time & 0xFF0000) >> 16;
    pos_in_song = 0;

    track_info.Playsecs = 0;
    track_info.Playmins = 0;
    track_info.Playhours = 0;
    if (playing || playing_area) {
        the_time = SS_get_track_time(ss_vb_update.song_position);
        track_info.Playsecs = the_time & 0xFF;
        track_info.Playmins = (the_time & 0xFF00) >> 8;
        track_info.Playhours = (the_time & 0xFF0000) >> 16;
    }

    if (!strcmp(track_info.songname, "")) {
        strcpy(track_info.songname, Translate(204));
    }
    sprintf(play_buffer, "%d:%02d:%02d", track_info.Playhours, track_info.Playmins, track_info.Playsecs);
    sprintf(pos_buffer, "%d:%02d:%02d", track_info.Poshours, track_info.Posmins, track_info.Possecs);

    song_w = FontWidth(&mainfont, track_info.songname, 1.0f, 0);
    play_w = FontWidth(&mainfont, play_buffer, 1.0f, fw);
    pos_w = FontWidth(&mainfont, pos_buffer, 1.0f, fw);
    song_x = TRACK_LEFT + 5;
    if (currSkin == 4) {
        song_x = TRACK_LEFT + 18;
    }
    play_x = TRACK_LEFT + TRACK_WIDTH - pos_w - play_w - 13;
    pos_x = TRACK_LEFT + TRACK_WIDTH - pos_w - 5;

    if (currSkin == 0) {
        play_x -= 8;
        pos_x -= 8;
    }
    if (currSkin == 1) {
        play_x -= 5;
        pos_x -= 5;
    }
    if (currSkin == 3) {
        play_x -= 5;
        pos_x -= 5;
    }
    RectPacketShaded(TRACK_LEFT << 4, (TRACK_TOP - 12) << 4, (TRACK_LEFT + TRACK_WIDTH) << 4, TRACK_TOP << 4, 20, 0, 0,
            0, 0, 0, 0, 127, 127);
    Draw_Play_Bars(20);

    if (run_diamond == 0 && mem_pop == 0 && popup_mode == -1 && message.message_up == 0) {
        check_gravity_against_pointer(play_x, TRACK_TOP - 12, play_w, 12);
        check_gravity_against_pointer(pos_x, TRACK_TOP - 12, pos_w, 12);
    }

    FontColourAlpha(&mainfont, 128, 128, 128, song_title_alpha);
    if (song_x <= pointer.posx && song_x + song_w > pointer.posx && TRACK_TOP - 12 <= pointer.posy
            && TRACK_TOP > pointer.posy && run_diamond == 0 && mem_pop == 0 && popup_mode == -1
            && message.message_up == 0 && playing == 0) {
        FontColourAlpha(&mainfont, 255, 255, 0, song_title_alpha);
        check_gravity_against_pointer((int) pointer.posx, TRACK_TOP - 12, 0, 12);

        sprintf(the_hint[0], Translate(22));

        if (paddata.OFFJOYRb) {
            enter_song_name = 1;
            popup_mode = 9;
            init_label_entry_size(16);
        }
    }
    FontDraw(&mainfont, track_info.songname, song_x, TRACK_TOP - 14, 250, 1.0f, 0);

    FontColourAlpha(&mainfont, 128, 128, 128, 127);

    if (play_x <= pointer.posx && play_x + play_w > pointer.posx && TRACK_TOP - 12 <= pointer.posy
            && TRACK_TOP > pointer.posy && run_diamond == 0 && mem_pop == 0 && popup_mode == -1
            && message.message_up == 0) {
        sprintf(the_hint[0], Translate(24));
    }
    FontDraw(&mainfont, play_buffer, play_x, TRACK_TOP - 14, 250, 1.0f, fw);

    if (pos_x <= pointer.posx && pos_x + pos_w > pointer.posx && TRACK_TOP - 12 <= pointer.posy
            && TRACK_TOP > pointer.posy && run_diamond == 0 && mem_pop == 0 && popup_mode == -1
            && message.message_up == 0) {
        sprintf(the_hint[0], Translate(25));
    }
    FontDraw(&mainfont, pos_buffer, pos_x, TRACK_TOP - 14, 250, 1.0f, fw);
}

/*
================
expand_contract_track_update

One step of a track widening or narrowing by 2 pixels; the columns are deleted when the narrowing ends.
================
*/
void expand_contract_track_update(TRACK_HEADER *track_header)
{
    TRACK_HEADER *th;

    if (track_header->contracting == 1) {
        track_header->header_width -= 2;

        th = track_header->next_th;
        while (th) {
            th->start_x -= 2;
            th = th->next_th;
        }

        track_header->contract_length -= 2;
        if (track_header->contract_length <= 0) {
            track_header->contracting = 0;
            track_header->contract_length = 0;
            delete_column(track_header, track_header->col_to_delete);
        }
        if (palette_track->scroll_x + palette_track->start_x < label_track->start_x) {
            th = vol_track;
            while (th) {
                th->scroll_x += th->col_width * 2;
                th = th->next_th;
            }
        }
        return;
    }

    if (track_header->expanding == 1) {
        track_header->header_width += 2;

        th = track_header->next_th;
        while (th) {
            th->start_x += 2;
            th = th->next_th;
        }

        track_header->expand_length -= 2;
        if (track_header->expand_length <= 0) {
            track_header->expanding = 0;
            track_header->expand_length = 0;
        }
    }
}

/*
================
finish_track_resizing

Runs all widening and narrowing of the sound and video tracks to the end.
================
*/
void finish_track_resizing(void)
{
    TRACK_HEADER *fix_th;

    fix_th = rhythm_track;
    while (fix_th) {
        while (fix_th->contracting || fix_th->expanding) {
            expand_contract_track_update(fix_th);
        }
        fix_th = fix_th->next_th;
    }
}

/*
================
get_stretchy_limits

Sets minstart and minend to the rows an entry from startriff can be stretched to without meeting a riff. With
set_min_to_start it can't grow upwards.
================
*/
void get_stretchy_limits(TRACK_COLUMN *track_column, int set_min_to_start)
{
    int i;

    for (i = startriff - 1; i > 0; i--) {
        if (track_column->riff[i]) {
            minstart = i + track_column->riff[i]->length;
            break;
        }
    }

    for (i = startriff + 1; i < 1000; i++) {
        if (track_column->riff[i]) {
            minend = i - 1;
            break;
        }
    }

    if (set_min_to_start) {
        minstart = startriff;
    }
}

/*
================
process_track_header

One frame of one track: scrolls and draws it, and does what the pointer and buttons ask for on its columns:
pasting, deleting, muting, opening a library, selecting an area and stretching a label, volume, tempo or
effect entry.
================
*/
void process_track_header(TRACK_HEADER *track_header)
{
    int thisy;
    int temp;
    int x;
    int y;
    int r;
    int g;
    int b;
    int t;
    TRACK_HEADER *temph;
    TRACK_COLUMN *track_column;
    TRACK_COLUMN *tempc;
    RIFF *over_riff;

    if (track_header->type == 10) {
        SetScissor(track_header->start_x, TRACK_TOP, TRACK_LEFT + TRACK_WIDTH, TRACK_TOP + TRACK_HEIGHT);
    }

    expand_contract_track_update(track_header);

    if (track_header->focus == 1 && show_label == 0) {
        process_track_pad(track_header);
    }

    track_column = track_header->track_column;
    while (track_column) {
        if (track_header->type == 13 && show_label == 0) {
            draw_time_column(track_header, track_column);
        } else if (show_label == 0) {
            draw_track_column(track_header, track_column);
        }

        if (track_header->start_x > label_track->start_x && track_header->start_x + track_header->scroll_x
                + track_header->col_width * track_column->curr_col < label_track->start_x + label_track->col_width) {
            track_column = track_column->next_column;
            continue;
        }
        if (track_header->start_x + track_header->scroll_x + track_header->col_width * track_column->curr_col
                > TRACK_LEFT + TRACK_WIDTH) {
            track_column = track_column->next_column;
            continue;
        }
        if (currSkin == 5 && main_positions.videopreview.x <= pointer.posx
                && main_positions.videopreview.x + main_positions.videopreview.w > pointer.posx
                && main_positions.videopreview.y <= pointer.posy
                && main_positions.videopreview.y + main_positions.videopreview.h > pointer.posy) {
            track_column = track_column->next_column;
            continue;
        }
        over_riff = check_for_riff(track_header, track_column, 1000, 1, 0);

        if (popup_mode == -1 && run_diamond == 0 && mem_pop == 0 && message.message_up == 0
                && track_header->scroll_x % track_header->col_width == 0) {
            x = track_header->start_x + track_header->scroll_x + track_column->curr_col * track_header->col_width;
            y = track_header->start_y;
            check_gravity_against_pointer(x, y, 24, 12);
        }

        if (popup_mode == -1 && run_diamond == 0 && mem_pop == 0 && message.message_up == 0 && TRACK_TOP < pointer.posy
                && TRACK_TOP + TRACK_HEIGHT > pointer.posy && track_header->start_x + track_header->scroll_x
                + track_header->col_width * track_column->curr_col < pointer.posx
                && track_header->start_x + track_header->scroll_x + track_header->col_width * track_column->curr_col
                + track_header->col_width > pointer.posx) {
            over_header = track_header;
            curr_riff = over_riff;

            if (paddata.OFFPADRdown && paste_pos != -1) {
                startheader = endheader = track_header;
                startcolumn = endcolumn = track_column;
                run_diamond = 1;
                init_diamond(0);
            }

            if (track_header->start_y + track_header->header_height > pointer.posy) {
                sprintf(the_hint[0], "%s", track_header->header);
                if (track_column->mute) {
                    if (track_header->type == 0 || track_header->type == 2 || track_header->type == 3
                            || track_header->type == 1) {
                        sprintf(the_hint[0], "%s (%s)", the_hint[0], Translate(21));
                    } else {
                        sprintf(the_hint[0], "%s (%s)", the_hint[0], Translate(405));
                    }
                }

                if (paddata.OFFPADselect && (track_header->type == 0 || track_header->type == 2
                        || track_header->type == 3 || track_header->type == 1 || track_header->type == 4
                        || track_header->type == 5 || track_header->type == 6 || track_header->type == 7)) {
                    diamond_mute_the_track(track_header, track_column);
                    SoundFXPlay(15);
                }

                if (paddata.OFFJOYRb && playing == 0) {
                    if (track_header->type == 13) {
                        jump_to_bookmark();
                    } else if (track_header->type == 9) {
                        show_label = !show_label;
                        SoundFXPlay(15);
                    } else if (track_header->type == 0 || track_header->type == 1 || track_header->type == 2
                            || track_header->type == 3) {
                        the_library = track_header->type;
                        replace_position = -1;
                        riff_library();
                    } else if (track_header->type == 4 || track_header->type == 5 || track_header->type == 6
                            || track_header->type == 7) {
                        if (COVERMOUNT_DEMO) {
                            show_message(Translate(390), 1, 0, -1, -1, NULL, NULL);
                        } else {
                            show_message(Translate(402), 1, 0, -1, -1, NULL, NULL);
                        }
                    }
                }
            } else if (paste_pos != -1) {
                if (pointer.data_store == multi_riff && multi_riff_count > 0) {
                    draw_outlines(track_header, track_column, paste_pos);
                }

                if (show_label == 0) {
                    show_riff_name(track_header, track_column, NULL);
                }

                check_for_gravity(track_header, track_column);

                if (playing == 0 && !multi_riff && show_label == 0 && ((paddata.ONJOYRb
                        && track_header->start_x >= label_track->start_x
                        && track_header->start_x <= sfx_track->start_x)
                        || (paddata.OFFPADselect && track_header->start_x >= rhythm_track->start_x))) {
                    pre_selection_data_store = pointer.data_store;

                    if (paddata.ONJOYRb) {
                        wait_for_press = &paddata.OFFJOYRb;
                    } else {
                        wait_for_press = &paddata.OFFPADRdown;
                    }
                    paddata.OFFPADselect = 0;

                    startriff = (int) (track_header->topriff
                            + (pointer.posy - (track_header->start_y + track_header->header_height))
                            / track_header->section_height + 1.0f);

                    endriff = startriff;
                    pointerpos = startriff;
                    startheader = track_header;
                    endheader = startheader;
                    startcolumn = track_column;
                    endcolumn = startcolumn;

                    minstart = 1;
                    minend = 999;

                    popup_riff_created = 0;
                    allow_riff_update = 1;

                    // popup_mode 100: selecting an area; else the type of the track whose entry is stretched
                    if (wait_for_press == &paddata.OFFPADRdown) {
                        popup_mode = 100;
                        letgo = 0;
                        BtnMenu->focus = 0;
                    } else if (over_riff && (track_header == label_track || track_header == vol_track
                            || track_header == bpm_track || track_header == sfx_track)) {
                        popup_riff = over_riff;
                        popup_riff->graphic2 = (void *) 1;
                        popup_riff->graphic3 = NULL;

                        startriff = check_for_riff_pos;
                        endriff = startriff + popup_riff->length - 1;
                        get_stretchy_limits(track_column, 1);

                        selection_column = track_column;
                        selection_startriff = startriff;

                        // an entry only changes its length when it is taken at its last row
                        if (pointerpos != endriff) {
                            allow_riff_update = 0;
                        }
                        popup_mode = track_header->type;
                        letgo = 0;
                        BtnMenu->focus = 0;
                    } else if (!over_riff) {
                        get_stretchy_limits(track_column, 0);

                        if (track_header == label_track) {
                            r = 99;
                            g = 48;
                            b = 94;
                            t = 9;
                        } else if (track_header == vol_track) {
                            r = 216;
                            g = 140;
                            b = 2;
                            t = 10;
                        } else if (track_header == bpm_track) {
                            r = 63;
                            g = 96;
                            b = 117;
                            t = 11;
                        } else if (track_header == sfx_track) {
                            r = 221;
                            g = 204;
                            b = 107;
                            t = 12;
                        } else {
                            r = 128;
                            g = 128;
                            b = 128;
                        }

                        // BUG: t is not set on a sound or video track, reached with select while the button is held
                        popup_riff = create_riff(t, 1, r, g, b, (void *) 2, (void *) 1,
                                NULL, "");

                        if (track_header->start_x >= label_track->start_x
                                && track_header->start_x <= sfx_track->start_x) {
                            popup_riff->parent = popup_riff;
                        }
                        selection_column = track_column;
                        selection_startriff = startriff;
                        popup_riff_created = 1;

                        popup_mode = track_header->type;
                        letgo = 0;
                        BtnMenu->focus = 0;
                    }
                } else if (paddata.ONJOYRb && show_label == 0) {
                    if (track_header == time_track && show_label == 0) {
                        create_bookmark(track_header, track_column);
                    } else if (track_header == riff_palette || track_header == video_palette) {
                        pick_up_riff(track_header, track_column);
                    } else {
                        paste_riff(track_header, track_column, 1, paste_pos, pointer.data_store, 1, 0);
                    }
                } else if (paddata.ONPADRleft && !multi_riff && show_label == 0) {
                    delete_riff(track_header, track_column, check_for_riff_pos, 1, 1);
                }
            }
        } else if (popup_mode != -1 && letgo == 0) {
            thisy = (int) pointer.posy;
            if (track_header->start_y + track_header->header_height > thisy) {
                thisy = track_header->start_y + track_header->header_height;
            }
            if (thisy > TRACK_TOP + TRACK_HEIGHT) {
                thisy = TRACK_TOP + TRACK_HEIGHT;
            }

            if (TRACK_TOP < pointer.posy && TRACK_TOP + TRACK_HEIGHT > pointer.posy
                    && track_header->start_x + track_header->scroll_x
                    + track_header->col_width * track_column->curr_col < pointer.posx
                    && track_header->start_x + track_header->scroll_x
                    + track_header->col_width * track_column->curr_col + track_header->col_width > pointer.posx
                    && allow_riff_update) {
                endriff = track_header->topriff + (thisy - (track_header->start_y + track_header->header_height))
                        / track_header->section_height + 1;

                if (endriff < minstart) {
                    endriff = minstart;
                }
                if (endriff > minend) {
                    endriff = minend;
                }
                endheader = track_header;
                endcolumn = track_column;
                if (startheader->start_x >= rhythm_track->start_x && endheader->start_x < rhythm_track->start_x) {
                    endheader = rhythm_track;
                    endcolumn = rhythm_track->track_column;
                }
            }

            if (wait_for_press != &paddata.OFFPADRdown && allow_riff_update) {
                popup_riff->length = abs(endriff - startriff) + 1;
                if (popup_riff->length > 1) {
                    popup_riff->graphic1 = (void *) 3;
                } else {
                    popup_riff->graphic1 = (void *) 2;
                }
                selection_new_startriff = startriff;
                if (endriff < startriff) {
                    selection_new_startriff = endriff;
                }
                if (selection_new_startriff != selection_startriff) {
                    selection_column->riff[selection_startriff] = NULL;
                }
                selection_startriff = selection_new_startriff;
                selection_column->riff[selection_new_startriff] = popup_riff;
            }

            if ((paddata.OFFPADRup || paddata.OFFPADselect) && wait_for_press == &paddata.OFFPADRdown) {
                cancel_selection();
            } else if (paddata.OFFPADRleft && wait_for_press == &paddata.OFFPADRdown) {
                BtnMenu->focus = 1;
                letgo = 1;

                if (startheader->start_x > endheader->start_x) {
                    temph = startheader;
                    tempc = startcolumn;
                    startheader = endheader;
                    startcolumn = endcolumn;
                    endheader = temph;
                    endcolumn = tempc;
                }
                if (startheader == endheader && startcolumn->column_index > endcolumn->column_index) {
                    tempc = startcolumn;
                    startcolumn = endcolumn;
                    endcolumn = tempc;
                }
                if (startriff > endriff) {
                    temp = startriff;
                    startriff = endriff;
                    endriff = temp;
                }

                stop_preview_area();
                run_diamond = 1;
                paddata.OFFJOYRb = 0;
                init_diamond(0);
                popup_mode = -1;
                diamond_delete_riff_selection();
            } else if (*wait_for_press) {
                BtnMenu->focus = 1;
                letgo = 1;

                if (startheader->start_x > endheader->start_x) {
                    temph = startheader;
                    tempc = startcolumn;
                    startheader = endheader;
                    startcolumn = endcolumn;
                    endheader = temph;
                    endcolumn = tempc;
                }
                if (startheader == endheader && startcolumn->column_index > endcolumn->column_index) {
                    tempc = startcolumn;
                    startcolumn = endcolumn;
                    endcolumn = tempc;
                }
                if (startriff > endriff) {
                    temp = startriff;
                    startriff = endriff;
                    endriff = temp;
                }

                if (wait_for_press != &paddata.OFFPADRdown) {
                    paddata.OFFJOYRb = 0;
                    if (popup_mode == 9) {
                        init_label_entry_size(999);
                    } else if (popup_mode == 12) {
                        init_sfx_entry();
                    } else if (popup_mode == 11) {
                        init_bpm_entry();
                    } else if (popup_mode == 10) {
                        init_volume_entry();
                    } else {
                        popup_mode = -1;
                    }
                } else {
                    stop_preview_area();
                    run_diamond = 1;
                    paddata.OFFJOYRb = 0;
                    init_diamond(0);
                    popup_mode = -1;
                }
            }
        }

        track_column = track_column->next_column;
    }
    draw_track_header(track_header);
}

/*
================
process_track_headers

One frame of all the tracks, the title bar and the grid. Sets current_video_track to the row to preview.
================
*/
void process_track_headers(void)
{
    TRACK_HEADER *th;
    int scroll_y = 0;
    int scroll_x = 0;

    SetScissor(TRACK_LEFT, TRACK_TOP, TRACK_LEFT + TRACK_WIDTH, TRACK_TOP + TRACK_HEIGHT);

    alphariff = (int) (sin(sinriff) * 16.0 + 16.0);    // 0 to 32 and back, for the flash of the held riff
    sinriff += 0.1;

    set_track_focus();

    if (show_label) {
        process_track_pad(label_track);
        show_labels();
    }

    curr_riff = NULL;
    over_header = NULL;

    th = riff_palette;
    while (th) {
        process_track_header(th);
        th = th->next_th;
    }

    th = time_track;
    scroll_y = time_track->scroll_y;
    scroll_x = vol_track->scroll_x;
    while (th) {
        th->scroll_y = scroll_y;
        if ((message.message_up || run_diamond == 1) && (th == vol_track || th == bpm_track || th == sfx_track
                || th == rhythm_track || th == bass_track || th == melody_track || th == vocals_track
                || th == wave_track || th == particle_track || th == deltamap_track || th == palette_track)) {
            th->scroll_x = scroll_x;
        }
        th = th->next_th;
    }

    SetScissor(0, 0, 640, 239);
    draw_song_title();

    calc_video_pos = -1;
    Draw_track_grid();
    if (playing || playing_area) {
        calc_video_pos = ss_vb_update.song_position;
    }
    if (calc_video_pos < 0) {
        calc_video_pos = -1;
    }
    if (show_label == 1) {
        calc_video_pos = -1;
    }
    current_video_track = calc_video_pos;
}

/*
================
init_colours

The riff colours: eight shades each of red, green, blue and yellow, repeated to sixteen and darkened.
================
*/
void init_colours(void)
{
    int i;
    double DARKEN_BY;

    DARKEN_BY = 0.85;


    r_colour[0].r = 112;
    r_colour[0].g = 38;
    r_colour[0].b = 39;
    r_colour[1].r = 120;
    r_colour[1].g = 49;
    r_colour[1].b = 55;
    r_colour[2].r = 127;
    r_colour[2].g = 56;
    r_colour[2].b = 58;
    r_colour[3].r = 142;
    r_colour[3].g = 71;
    r_colour[3].b = 73;
    r_colour[4].r = 153;
    r_colour[4].g = 75;
    r_colour[4].b = 81;
    r_colour[5].r = 171;
    r_colour[5].g = 87;
    r_colour[5].b = 93;
    r_colour[6].r = 178;
    r_colour[6].g = 97;
    r_colour[6].b = 102;
    r_colour[7].r = 184;
    r_colour[7].g = 103;
    r_colour[7].b = 107;

    g_colour[0].r = 153;
    g_colour[0].g = 142;
    g_colour[0].b = 7;
    g_colour[1].r = 166;
    g_colour[1].g = 154;
    g_colour[1].b = 11;
    g_colour[2].r = 178;
    g_colour[2].g = 168;
    g_colour[2].b = 11;
    g_colour[3].r = 175;
    g_colour[3].g = 168;
    g_colour[3].b = 10;
    g_colour[4].r = 181;
    g_colour[4].g = 181;
    g_colour[4].b = 11;
    g_colour[5].r = 184;
    g_colour[5].g = 182;
    g_colour[5].b = 15;
    g_colour[6].r = 193;
    g_colour[6].g = 191;
    g_colour[6].b = 10;
    g_colour[7].r = 199;
    g_colour[7].g = 204;
    g_colour[7].b = 24;

    b_colour[0].r = 0;
    b_colour[0].g = 53;
    b_colour[0].b = 58;
    b_colour[1].r = 20;
    b_colour[1].g = 71;
    b_colour[1].b = 78;
    b_colour[2].r = 47;
    b_colour[2].g = 100;
    b_colour[2].b = 102;
    b_colour[3].r = 38;
    b_colour[3].g = 104;
    b_colour[3].b = 109;
    b_colour[4].r = 68;
    b_colour[4].g = 123;
    b_colour[4].b = 128;
    b_colour[5].r = 96;
    b_colour[5].g = 145;
    b_colour[5].b = 145;
    b_colour[6].r = 97;
    b_colour[6].g = 149;
    b_colour[6].b = 155;
    b_colour[7].r = 88;
    b_colour[7].g = 155;
    b_colour[7].b = 180;

    y_colour[0].r = 122;
    y_colour[0].g = 91;
    y_colour[0].b = 15;
    y_colour[1].r = 141;
    y_colour[1].g = 98;
    y_colour[1].b = 18;
    y_colour[2].r = 175;
    y_colour[2].g = 117;
    y_colour[2].b = 5;
    y_colour[3].r = 199;
    y_colour[3].g = 134;
    y_colour[3].b = 8;
    y_colour[4].r = 218;
    y_colour[4].g = 140;
    y_colour[4].b = 2;
    y_colour[5].r = 224;
    y_colour[5].g = 150;
    y_colour[5].b = 13;
    y_colour[6].r = 235;
    y_colour[6].g = 161;
    y_colour[6].b = 26;
    y_colour[7].r = 252;
    y_colour[7].g = 153;
    y_colour[7].b = 17;

    for (i = 0; i < 8; i++) {
        r_colour[i + 8].r = r_colour[i].r;
        r_colour[i + 8].g = r_colour[i].g;
        r_colour[i + 8].b = r_colour[i].b;
        g_colour[i + 8].r = g_colour[i].r;
        g_colour[i + 8].g = g_colour[i].g;
        g_colour[i + 8].b = g_colour[i].b;
        b_colour[i + 8].r = b_colour[i].r;
        b_colour[i + 8].g = b_colour[i].g;
        b_colour[i + 8].b = b_colour[i].b;
        y_colour[i + 8].r = y_colour[i].r;
        y_colour[i + 8].g = y_colour[i].g;
        y_colour[i + 8].b = y_colour[i].b;
    }

    for (i = 0; i < 16; i++) {
        r_colour[i].r *= DARKEN_BY;
        r_colour[i].g *= DARKEN_BY;
        r_colour[i].b *= DARKEN_BY;
        g_colour[i].r *= DARKEN_BY;
        g_colour[i].g *= DARKEN_BY;
        g_colour[i].b *= DARKEN_BY;
        b_colour[i].r *= DARKEN_BY;
        b_colour[i].g *= DARKEN_BY;
        b_colour[i].b *= DARKEN_BY;
        y_colour[i].r *= DARKEN_BY;
        y_colour[i].g *= DARKEN_BY;
        y_colour[i].b *= DARKEN_BY;
    }
}

/*
================
init_tracks

Creates the track headers and their first columns, for the music, the video or both, and links them from left
to right. The track types: 0 rhythm, 1 bass, 2 melody, 3 vocals, 4 wave, 5 particle, 6 deltamap, 7 palette,
9 label, 10 volume, 11 tempo, 12 effect, 13 time, 14 video palette, 15 riff palette.
================
*/
void init_tracks(char music, char video)
{
    if (music) {
        riff_palette = create_track_header(Translate(0), 15, RIFF_PALETTE, TRACK_TOP, 1, 24, 12, 1, 243, 66, 204,
                (void *) 90, (void *) 90, NULL, NULL, 12, 24, 0, 1);
        time_track = create_track_header(Translate(2), 13, TIME_TRACK, TRACK_TOP, 1, 36, 12, 1, 32, 64, 32,
                (void *) 44, (void *) 44, NULL, NULL, 12, 36, 1, 1);
        label_track = create_track_header(Translate(4), 9, LABEL_TRACK, TRACK_TOP, 1, 24, 12, 1, 135, 0, 202,
                (void *) 73, (void *) 73, NULL, NULL, 12, 24, 1, 1);
        vol_track = create_track_header(Translate(5), 10, VOL_TRACK, TRACK_TOP, 1, 24, 12, 1, 200, 200, 10,
                (void *) 107, (void *) 107, NULL, NULL, 12, 24, 1, 0);
        bpm_track = create_track_header(Translate(7), 11, BPM_TRACK, TRACK_TOP, 1, 24, 12, 1, 200, 200, 200,
                (void *) 45, (void *) 45, NULL, NULL, 12, 24, 1, 0);
        sfx_track = create_track_header(Translate(9), 12, SFX_TRACK, TRACK_TOP, 1, 24, 12, 1, 200, 129, 10,
                (void *) 68, (void *) 68, NULL, NULL, 12, 24, 1, 0);
        rhythm_track = create_track_header(Translate(12), 0, RHYTHM_TRACK, TRACK_TOP, 1, 24, 12, 0, 0, 0, 200,
                (void *) 89, (void *) 89, NULL, NULL, 12, 24, 1, 0);
        bass_track = create_track_header(Translate(11), 1, BASS_TRACK, TRACK_TOP, 1, 24, 12, 0, 200, 0, 10,
                (void *) 43, (void *) 43, NULL, NULL, 12, 24, 1, 0);
        melody_track = create_track_header(Translate(13), 2, MELODY_TRACK, TRACK_TOP, 1, 24, 12, 0, 200, 200, 10,
                (void *) 75, (void *) 75, NULL, NULL, 12, 24, 1, 0);
        vocals_track = create_track_header(Translate(14), 3, VOCALS_TRACK, TRACK_TOP, 1, 24, 12, 0, 0, 200, 10,
                (void *) 106, (void *) 106, NULL, NULL, 12, 24, 1, 0);

        riff_palette->track_column = create_track_column(riff_palette, 0);
        time_track->track_column = create_track_column(time_track, 0);
        label_track->track_column = create_track_column(label_track, 0);
        vol_track->track_column = create_track_column(vol_track, 0);
        bpm_track->track_column = create_track_column(bpm_track, 0);
        sfx_track->track_column = create_track_column(sfx_track, 0);
        rhythm_track->track_column = create_track_column(rhythm_track, 1);
        bass_track->track_column = create_track_column(bass_track, 1);
        melody_track->track_column = create_track_column(melody_track, 1);
        vocals_track->track_column = create_track_column(vocals_track, 1);

        riff_rhythm_colour_idx = 0;
        riff_bass_colour_idx = 0;
        riff_melody_colour_idx = 0;
        riff_vocals_colour_idx = 0;
        sample_rhythm_colour_idx = 0;
        sample_bass_colour_idx = 0;
        sample_melody_colour_idx = 0;
        sample_vocals_colour_idx = 0;
    }

    if (video) {
        video_palette = create_track_header(Translate(1), 14, VID_PAL, TRACK_TOP, 1, 24, 12, 1, 207, 174, 255,
                (void *) 109, (void *) 109, NULL, NULL, 12, 24, 0, 1);

        wave_track = create_track_header(Translate(308), 4, WAVE_TRACK, TRACK_TOP, 1, 24, 12, 0, 121, 200, 200,
                (void *) 105, (void *) 105, NULL, NULL, 12, 24, 1, 0);
        particle_track = create_track_header(Translate(309), 5, PARTICLE_TRACK, TRACK_TOP, 1, 24, 12, 1, 214, 30,
                255,
                (void *) 104, (void *) 104, NULL, NULL, 12, 24, 1, 0);
        deltamap_track = create_track_header(Translate(310), 6, DELTAMAP_TRACK, TRACK_TOP, 1, 24, 12, 1, 214, 30,
                255,
                (void *) 103, (void *) 103, NULL, NULL, 12, 24, 1, 0);
        palette_track = create_track_header(Translate(311), 7, PALETTE_TRACK, TRACK_TOP, 1, 24, 12, 1, 214, 30,
                255,
                (void *) 102, (void *) 102, NULL, NULL, 12, 24, 1, 0);

        video_palette->track_column = create_track_column(video_palette, 0);
        wave_track->track_column = create_track_column(wave_track, 0);
        particle_track->track_column = create_track_column(particle_track, 0);
        deltamap_track->track_column = create_track_column(deltamap_track, 0);
        palette_track->track_column = create_track_column(palette_track, 0);

        video_wave_colour_idx = 0;
        video_particle_colour_idx = 0;
        video_deltamap_colour_idx = 0;
        video_palette_colour_idx = 0;

        object_hidden[0] = 0;
        object_hidden[1] = 0;
        object_hidden[2] = 0;
        object_hidden[3] = 0;
        lights_hidden = 0;
        camera_hidden = 0;
        dve_hidden = 0;
    }

    riff_palette->next_th = video_palette;
    video_palette->next_th = time_track;
    time_track->next_th = label_track;
    label_track->next_th = vol_track;
    vol_track->next_th = bpm_track;
    bpm_track->next_th = sfx_track;
    sfx_track->next_th = rhythm_track;
    rhythm_track->next_th = bass_track;
    bass_track->next_th = melody_track;
    melody_track->next_th = vocals_track;
    vocals_track->next_th = wave_track;

    wave_track->next_th = particle_track;
    particle_track->next_th = deltamap_track;
    deltamap_track->next_th = palette_track;
    palette_track->next_th = NULL;
}

/*
================
init_music_track

Sets up the channels, colours and tracks of the music editor.
================
*/
void init_music_track(void)
{
    init_track_alloc();
    init_colours();
    init_tracks(1, 1);
}
