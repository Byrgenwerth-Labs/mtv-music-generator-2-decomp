// loadsave.c -- Saving the song into memory and loading it: the IOP writes and reads the song itself, and the EE adds
// what only it knows, such as names, colours, labels, bookmarks and the samples made by the player.

#include "common.h"

/*
================
get_label_size

Returns the bytes that the labels take in a saved song.
================
*/
int get_label_size(void)
{
    int i;
    int size;
    int texlen;
    TRACK_COLUMN *tc;

    size = 0;

    tc = label_track->track_column;
    for (i = 0; i < 1000; i++) {
        if (tc->riff[i]) {
            size += sizeof(SAVE_LABEL);
            texlen = strlen(tc->riff[i]->name) + 1;
            texlen += 15;
            texlen &= ~0xF;
            size += texlen;
        }
    }

    return size;
}

/*
================
get_bookmark_size

Returns the bytes that the bookmarks take in a saved song.
================
*/
int get_bookmark_size(void)
{
    int i;
    int size;
    TRACK_COLUMN *tc;

    size = 0;

    tc = time_track->track_column;
    for (i = 0; i < 1000; i++) {
        if (tc->riff[i]) {
            size += sizeof(SAVE_BOOKMARK);
        }
    }

    return size;
}

/*
================
FillInEEData

Fills in the EE's part of the song that the IOP has written to data: sample names, riff names and colours,
labels, bookmarks and the data of changed samples. Always returns 0.
================
*/
int FillInEEData(char *data)
{
    LOAD_SAVE save;
    LOAD_SAVE sample;
    SAVE_HEADER *header;
    int ch;
    int i;
    int f;
    int u;
    int error;
    TRACK_COLUMN *tc;

    error = 0;

    save.save_header = (SAVE_HEADER *) data;
    header = (SAVE_HEADER *) data;

    save.save_header->column_widths[0] = rhythm_track->col_count;
    save.save_header->column_widths[1] = bass_track->col_count;
    save.save_header->column_widths[2] = melody_track->col_count;
    save.save_header->column_widths[3] = vocals_track->col_count;

    save.save_header->timing = controler_conf.time_signature;
    // the tracks' columns, up to the track of type 4
    {
        TRACK_HEADER *th;
        TRACK_COLUMN *tc;
        int column;

        column = 0;

        th = rhythm_track;
        while (th) {
            tc = th->track_column;
            while (tc) {
                header->column_index[column] = tc->column_index;
                column++;
                tc = tc->next_column;
            }
            th = th->next_th;
            if (th->type == 4) {
                break;
            }
        }
    }

    LoadSaveProgress(60);

    // walk the records that follow the header, in their order, filling in as they pass
    save.save_header++;

    sample.save_header = save.save_header;

    for (i = 0; header->nr_samples > i; i++) {
        if (instrument[save.save_sample->old_sample_nr].changed) {
            strncpy(save.save_sample->filename, instrument[save.save_sample->old_sample_nr].name, 128);
        } else {
            strncpy(save.save_sample->filename, instrument[save.save_sample->old_sample_nr].fullpath, 128);
        }
        save.save_sample->changed = instrument[save.save_sample->old_sample_nr].changed;
        save.save_sample++;
    }

    for (i = 0; header->nr_envelopes > i; i++) {
        int points;

        points = save.save_envelope->nrpoints;

        save.save_envelope++;

        for (u = 0; u < points; u++) {
            save.save_envelope_points++;
        }
    }

    for (i = 0; header->nr_notes > i; i++) {
        save.save_note++;
    }

    for (i = 0; header->nr_riffs > i; i++) {
        RIFF *riff;
        int nrnotes;

        nrnotes = save.save_riff->nr_notes;

        riff = get_riff_info(save.save_riff->riff_nr);
        if (riff) {
            strncpy(save.save_riff->name, riff->name, 32);
            save.save_riff->r = riff->r;
            save.save_riff->g = riff->g;
            save.save_riff->b = riff->b;
            save.save_riff->type = riff->type;

            tc = riff_palette->track_column;
            for (f = 0; f < 1000; f++) {
                if (tc->riff[f]) {
                    if (tc->riff[f]->riff_nr == save.save_riff->riff_nr) {
                        save.save_riff->palette_offset = f;
                        break;
                    }
                }
            }
        } else {
            strcpy(save.save_riff->name, "ZOMBIE");
            save.save_riff->r = 0;
            save.save_riff->g = 0;
            save.save_riff->b = 0;
            save.save_riff->type = 0;
            save.save_riff->palette_offset = 0;
        }

        save.save_riff++;

        for (u = 0; u < nrnotes; u++) {
            save.save_riff_note++;
        }
    }
    LoadSaveProgress(70);

    for (ch = 0; ch < 48; ch++) {
        for (i = 0; header->nr_song_items[ch] > i; i++) {
            save.save_song++;
        }
    }

    for (i = 0; header->nr_sfx > i; i++) {
        save.save_sfx_track++;
    }

    for (i = 0; header->nr_volume > i; i++) {
        save.save_vol_track++;
    }

    for (i = 0; header->nr_bpm > i; i++) {
        save.save_bpm_track++;
    }

    header->nr_labels = 0;
    tc = label_track->track_column;
    for (i = 0; i < 1000; i++) {
        if (tc->riff[i]) {
            int texlen;

            texlen = strlen(tc->riff[i]->name) + 1;
            texlen += 15;
            texlen &= ~0xF;

            save.save_label->offset = i;
            save.save_label->length = tc->riff[i]->length;
            save.save_label->size = texlen;
            save.save_label->r = tc->riff[i]->r;
            save.save_label->g = tc->riff[i]->g;
            save.save_label->b = tc->riff[i]->b;
            save.save_label++;
            header->nr_labels++;

            memset(save.save_char, 0, texlen);
            strncpy((char *) save.save_char, tc->riff[i]->name, texlen - 1);
            save.save_char += texlen;
        }
    }

    header->nr_bookmarks = 0;
    tc = time_track->track_column;
    for (i = 0; i < 1000; i++) {
        if (tc->riff[i]) {
            save.save_bookmark->offset = i;
            save.save_bookmark++;
            header->nr_bookmarks++;
        }
    }

    LoadSaveProgress(80);

    for (i = 0; header->nr_samples > i; i++) {
        if (sample.save_sample->changed) {
            int sample_size;
            int sample_nr;
            char *vag;

            sample_nr = sample.save_sample->old_sample_nr;

            save.save_vag_header->size = SS_get_sample_vag_size(sample_nr);
            save.save_vag_header->rate = instrument[sample_nr].sample_rate;
            save.save_vag_header->type = instrument[sample_nr].type;
            save.save_vag_header++;

            save.save_char += 15;
            save.save_char = (SAVE_CHAR *) ((int) save.save_char & ~0xF);

            vag = SS_get_vag_sample(sample_nr, &sample_size);
            if (!vag) {
                printf("OUT OF MEMORY\n");
                while (1) {
                }
            }
            sample_size += 15;
            sample_size &= ~0xF;
            memcpy(save.save_char, vag, sample_size);
            save.save_char += sample_size;

            free(vag);
        }
        sample.save_sample++;
    }

    LoadSaveProgress(100);
    return error;
}

/*
================
set_btn_menu_focus

Gives the button menu the focus back, when the message of BuildEETrackAppend is closed.
================
*/
void set_btn_menu_focus(void)
{
    BtnMenu->focus = 1;
}

/*
================
BuildEETrackAppend

Adds the song in data to the song on screen, from append_pos on. Shows a message if the two together
need more than 48 columns. Always returns 0.
================
*/
int BuildEETrackAppend(char *data, int append_pos)
{
    TRACK_HEADER *APPrhythm_track;
    TRACK_HEADER *APPbass_track;
    TRACK_HEADER *APPmelody_track;
    TRACK_HEADER *APPvocals_track;
    TRACK_HEADER *th;
    TRACK_HEADER *th1;
    TRACK_COLUMN *tc;
    TRACK_COLUMN *tc1;
    LOAD_SAVE save;
    SAVE_HEADER *header;
    RIFF *riff_lookup[999];
    int ch;
    int i;
    int u;
    int error;
    int column;
    int points;
    int existing_riffs;
    int cols_needed;

    error = 0;

    save.save_header = (SAVE_HEADER *) data;
    header = (SAVE_HEADER *) data;

    cols_needed = 0;
    if (rhythm_track->col_count > save.save_header->column_widths[0]) {
        cols_needed += rhythm_track->col_count;
    } else {
        cols_needed += save.save_header->column_widths[0];
    }
    if (bass_track->col_count > save.save_header->column_widths[1]) {
        cols_needed += bass_track->col_count;
    } else {
        cols_needed += save.save_header->column_widths[1];
    }
    if (melody_track->col_count > save.save_header->column_widths[2]) {
        cols_needed += melody_track->col_count;
    } else {
        cols_needed += save.save_header->column_widths[2];
    }
    if (vocals_track->col_count > save.save_header->column_widths[3]) {
        cols_needed += vocals_track->col_count;
    } else {
        cols_needed += save.save_header->column_widths[3];
    }
    if (cols_needed >= 49) {
        show_message(Translate(226), 1, 0, -1, -1, NULL, set_btn_menu_focus);
        BtnMenu->focus = 0;
        return 0;
    }

    // the song is built into four tracks of its own first and pasted from there
    APPrhythm_track = create_track_header(Translate(12), 0, RHYTHM_TRACK, TRACK_TOP, 1, 24, 12, 0, 0, 0, -56,
            (void *) 89, (void *) 89, NULL, NULL, 12, 24, 1, 0);
    APPbass_track = create_track_header(Translate(11), 1, BASS_TRACK, TRACK_TOP, 1, 24, 12, 0, -56, 0, 10, (void *) 43,
            (void *) 43, NULL, NULL, 12, 24, 1, 0);
    APPmelody_track = create_track_header(Translate(13), 2, MELODY_TRACK, TRACK_TOP, 1, 24, 12, 0, -56, -56, 10,
            (void *) 75, (void *) 75, NULL, NULL, 12, 24, 1, 0);
    APPvocals_track = create_track_header(Translate(14), 3, VOCALS_TRACK, TRACK_TOP, 1, 24, 12, 0, 0, -56, 10,
            (void *) 106, (void *) 106, NULL, NULL, 12, 24, 1, 0);
    APPrhythm_track->next_th = APPbass_track;
    APPbass_track->next_th = APPmelody_track;
    APPmelody_track->next_th = APPvocals_track;
    APPvocals_track->next_th = NULL;
    APPrhythm_track->track_column = create_track_column(APPrhythm_track, 0);
    APPbass_track->track_column = create_track_column(APPbass_track, 0);
    APPmelody_track->track_column = create_track_column(APPmelody_track, 0);
    APPvocals_track->track_column = create_track_column(APPvocals_track, 0);

    while (APPrhythm_track->col_count < save.save_header->column_widths[0]) {
        expand_track(APPrhythm_track, 1);
    }
    while (APPbass_track->col_count < save.save_header->column_widths[1]) {
        expand_track(APPbass_track, 1);
    }
    while (APPmelody_track->col_count < save.save_header->column_widths[2]) {
        expand_track(APPmelody_track, 1);
    }
    while (APPvocals_track->col_count < save.save_header->column_widths[3]) {
        expand_track(APPvocals_track, 1);
    }

    while (rhythm_track->col_count < save.save_header->column_widths[0]) {
        expand_track(rhythm_track, 0);
    }
    while (bass_track->col_count < save.save_header->column_widths[1]) {
        expand_track(bass_track, 0);
    }
    while (melody_track->col_count < save.save_header->column_widths[2]) {
        expand_track(melody_track, 0);
    }
    while (vocals_track->col_count < save.save_header->column_widths[3]) {
        expand_track(vocals_track, 0);
    }

    init_track_alloc();
    column = 0;
    th = APPrhythm_track;
    i = 0;
    while (th) {
        i++;
        tc = th->track_column;
        while (tc) {
            tc->column_index = header->column_index[column];
            track_alloc[header->column_index[column]] = 1;
            tc = tc->next_column;
            column++;
        }
        th = th->next_th;
    }

    save.save_header++;

    for (i = 0; header->nr_samples > i; i++) {
        save.save_sample++;
    }

    for (i = 0; header->nr_envelopes > i; i++) {
        points = save.save_envelope->nrpoints;
        save.save_envelope++;
        for (u = 0; u < points; u++) {
            save.save_envelope_points++;
        }
    }

    for (i = 0; header->nr_notes > i; i++) {
        save.save_note++;
    }

    existing_riffs = 0;
    for (i = 0; i < 1000; i++) {
        if (riff_palette->track_column->riff[i]) {
            existing_riffs += riff_palette->track_column->riff[i]->length;
        }
    }

    for (i = 0; header->nr_riffs > i; i++) {
        int max_size;
        int nrnotes;
        void *g1;
        void *g2;
        void *g3;
        char s[256];

        if (save.save_riff->nr_bars == 1) {
            g1 = (void *) 2;
            g2 = NULL;
            g3 = NULL;
        } else {
            g1 = (void *) 3;
            g2 = (void *) 1;
            g3 = NULL;
        }

        nrnotes = save.save_riff->nr_notes;

        memset(s, 0, sizeof(s));
        strncpy(s, save.save_riff->name, 16);

        max_size = 1000 - remove_gaps_from_column(riff_palette->track_column);

        if (save.save_riff->nr_bars > max_size) {
            riff_lookup[save.save_riff->riff_nr] = NULL;
        } else {
            riff_palette->track_column->riff[save.save_riff->palette_offset
                    + existing_riffs] = create_riff(save.save_riff->type, save.save_riff->nr_bars, save.save_riff->r,
                    save.save_riff->g, save.save_riff->b, g1, g2, g3, s);
            riff_palette->track_column->riff[save.save_riff->palette_offset
                    + existing_riffs]->riff_nr = save.save_riff->riff_nr;
            riff_lookup[save.save_riff->riff_nr] = riff_palette->track_column->riff[save.save_riff->palette_offset
                    + existing_riffs];
        }

        save.save_riff++;

        for (u = 0; u < nrnotes; u++) {
            save.save_riff_note++;
        }
    }

    {
        char found = 0;
        int repeat;
        int pos = append_pos;


        // this walk changes nothing
        th = APPrhythm_track;
        while (th) {
            tc = th->track_column;
            while (tc) {
                tc = tc->next_column;
            }
            th = th->next_th;
        }

        for (ch = 0; ch < 48; ch++) {
            th = APPrhythm_track;
            while (th) {
                tc = th->track_column;
                while (tc) {
                    if (tc->column_index == ch) {
                        found = 1;
                        break;
                    }
                    tc = tc->next_column;
                }
                if (found) {
                    break;
                }
                th = th->next_th;
            }
            found = 0;

            for (i = 0; header->nr_song_items[ch] > i; i++) {
                if (!riff_lookup[save.save_song->riff_nr]) {
                    // nothing under this test in the release
                } else {
                    for (pos = save.save_song->offset + 1, repeat = 0; repeat < save.save_song->repeat;
                            repeat++, pos += riff_lookup[save.save_song->riff_nr]->length) {
                        if (pos + append_pos < 1000) {
                            tc->riff[pos + append_pos] = riff_lookup[save.save_song->riff_nr];
                        }
                    }
                }
                save.save_song++;
            }
        }
    }

    th = APPrhythm_track;
    th1 = rhythm_track;
    while (th) {
        tc = th->track_column;
        tc1 = th1->track_column;
        while (tc) {
            for (i = append_pos + 1; i < 1000; i++) {
                paste_riff(th1, tc1, 0, i, tc->riff[i], 0, 0);
            }

            tc = tc->next_column;
            tc1 = tc1->next_column;
        }
        th = th->next_th;
        th1 = th1->next_th;
    }

    for (i = 0; header->nr_sfx > i; i++) {
        char sfx_name[128];
        void *g1;
        void *g2;
        void *g3;

        if (save.save_sfx_track->length == 1) {
            g1 = (void *) 2;
            g2 = NULL;
            g3 = NULL;
        } else {
            g1 = (void *) 3;
            g2 = (void *) 1;
            g3 = NULL;
        }
        get_sfx_riff_name(save.save_sfx_track->reverb_type, sfx_name);
        sfx_track->track_column->riff[save.save_sfx_track->offset + 1 + append_pos] = create_riff(12,
                save.save_sfx_track->length, 221, 204, 107, g1, g2, g3, sfx_name);
        save.save_sfx_track++;
    }

    for (i = 0; header->nr_volume > i; i++) {
        char vol_name[128];
        void *g1;
        void *g2;
        void *g3;

        if (save.save_vol_track->length == 1) {
            g1 = (void *) 2;
            g2 = NULL;
            g3 = NULL;
        } else {
            g1 = (void *) 3;
            g2 = (void *) 1;
            g3 = NULL;
        }
        get_vol_riff_name(save.save_vol_track->from / 40, save.save_vol_track->to / 40, vol_name);
        // the offset is read through the effect record; the volume record has it in the same 10 bits
        vol_track->track_column->riff[save.save_sfx_track->offset + 1 + append_pos] = create_riff(10,
                save.save_vol_track->length, 216, 140, 2, g1, g2, g3, vol_name);
        save.save_vol_track++;
    }

    for (i = 0; header->nr_bpm > i; i++) {
        char bpm_name[128];
        void *g1;
        void *g2;
        void *g3;

        if (save.save_bpm_track->length == 1) {
            g1 = (void *) 2;
            g2 = NULL;
            g3 = NULL;
        } else {
            g1 = (void *) 3;
            g2 = (void *) 1;
            g3 = NULL;
        }
        get_bpm_riff_name(save.save_bpm_track->from, save.save_bpm_track->to, bpm_name);
        bpm_track->track_column->riff[save.save_bpm_track->offset + 1 + append_pos] = create_riff(11,
                save.save_bpm_track->length, 63, 96, 117, g1, g2, g3, bpm_name);
        save.save_bpm_track++;
    }

    for (i = 0; header->nr_labels > i; i++) {
        SAVE_LABEL label;
        void *g1;
        void *g2;
        void *g3;

        if (save.save_label->length == 1) {
            g1 = (void *) 2;
            g2 = NULL;
            g3 = NULL;
        } else {
            g1 = (void *) 3;
            g2 = (void *) 1;
            g3 = NULL;
        }
        memcpy(&label, save.save_label, sizeof(label));
        save.save_label++;
        label_track->track_column->riff[label.offset + append_pos] = create_riff(9, label.length, 99, 48, 94,
                g1, g2, g3, (char *) save.save_char);
        save.save_char += label.size;
    }

    for (i = 0; header->nr_bookmarks > i; i++) {
        time_track->track_column->riff[save.save_bookmark->offset + append_pos] = create_riff(13, 0, 128, 128, 128,
                NULL, NULL, NULL, Translate(3));

        save.save_bookmark++;
    }

    th = APPrhythm_track;
    while (th) {
        tc = th->track_column;
        while (tc) {
            tc1 = tc;
            tc = tc->next_column;
            free(tc1);
        }
        th1 = th;
        th = th->next_th;
        free(th1);
    }

    return error;
}

/*
================
BuildEETrack

Builds the tracks, the palette, the labels and the bookmarks on the EE from the song in data. With
append_pos of 0 or more the song is added there instead, and nothing happens from 999 on. Returns 0.
================
*/
int BuildEETrack(char *data, int append_pos)
{
    LOAD_SAVE save;
    SAVE_HEADER *header;
    int ch;
    int i;
    int u;
    int error;
    int column;
    int points;
    TRACK_HEADER *th;
    TRACK_COLUMN *tc;
    RIFF *riff_lookup[999];

    error = 0;

    if (append_pos >= 999) {
        return 0;
    }

    if (append_pos > -1) {
        return BuildEETrackAppend(data, append_pos);
    }

    save.save_header = (SAVE_HEADER *) data;
    header = (SAVE_HEADER *) data;

    while (rhythm_track->col_count < save.save_header->column_widths[0]) {
        expand_track(rhythm_track, 0);
    }
    while (bass_track->col_count < save.save_header->column_widths[1]) {
        expand_track(bass_track, 0);
    }
    while (melody_track->col_count < save.save_header->column_widths[2]) {
        expand_track(melody_track, 0);
    }
    while (vocals_track->col_count < save.save_header->column_widths[3]) {
        expand_track(vocals_track, 0);
    }

    init_track_alloc();
    column = 0;
    th = rhythm_track;
    while (th != wave_track) {
        tc = th->track_column;
        while (tc) {
            tc->column_index = header->column_index[column];
            track_alloc[header->column_index[column]] = 1;
            tc = tc->next_column;
            column++;
        }
        th = th->next_th;
    }

    save.save_header++;

    for (i = 0; header->nr_samples > i; i++) {
        save.save_sample++;
    }

    for (i = 0; header->nr_envelopes > i; i++) {
        points = save.save_envelope->nrpoints;
        save.save_envelope++;
        for (u = 0; u < points; u++) {
            save.save_envelope_points++;
        }
    }

    for (i = 0; header->nr_notes > i; i++) {
        save.save_note++;
    }

    for (i = 0; header->nr_riffs > i; i++) {
        int nrnotes;
        void *g1;
        void *g2;
        void *g3;
        char s[256];

        if (save.save_riff->nr_bars == 1) {
            g1 = (void *) 2;
            g2 = NULL;
            g3 = NULL;
        } else {
            g1 = (void *) 3;
            g2 = (void *) 1;
            g3 = NULL;
        }

        nrnotes = save.save_riff->nr_notes;

        memset(s, 0, sizeof(s));
        strncpy(s, save.save_riff->name, 16);

        riff_palette->track_column->riff[save.save_riff->palette_offset] = create_riff(save.save_riff->type,
                save.save_riff->nr_bars, save.save_riff->r, save.save_riff->g, save.save_riff->b, g1, g2, g3, s);
        riff_palette->track_column->riff[save.save_riff->palette_offset]->riff_nr = save.save_riff->riff_nr;
        riff_lookup[save.save_riff->riff_nr] = riff_palette->track_column->riff[save.save_riff->palette_offset];
        save.save_riff++;

        for (u = 0; u < nrnotes; u++) {
            save.save_riff_note++;
        }
    }

    {
        char found = 0;
        int repeat;
        int pos = 0;

        for (ch = 0; ch < 48; ch++) {
            th = rhythm_track;
            while (th != wave_track) {
                tc = th->track_column;
                while (tc) {
                    if (tc->column_index == ch) {
                        found = 1;
                        break;
                    }
                    tc = tc->next_column;
                }
                if (found) {
                    break;
                }
                th = th->next_th;
            }
            found = 0;

            for (i = 0; header->nr_song_items[ch] > i; i++) {
                for (pos = save.save_song->offset + 1, repeat = 0; repeat < save.save_song->repeat;
                        repeat++, pos += riff_lookup[save.save_song->riff_nr]->length) {
                    tc->riff[pos] = riff_lookup[save.save_song->riff_nr];
                }
                save.save_song++;
            }
        }
    }

    for (i = 0; header->nr_sfx > i; i++) {
        char sfx_name[128];
        void *g1;
        void *g2;
        void *g3;

        if (save.save_sfx_track->length == 1) {
            g1 = (void *) 2;
            g2 = NULL;
            g3 = NULL;
        } else {
            g1 = (void *) 3;
            g2 = (void *) 1;
            g3 = NULL;
        }
        get_sfx_riff_name(save.save_sfx_track->reverb_type, sfx_name);
        sfx_track->track_column->riff[save.save_sfx_track->offset + 1] = create_riff(12, save.save_sfx_track->length,
                221, 204, 107, g1, g2, g3, sfx_name);
        save.save_sfx_track++;
    }

    for (i = 0; header->nr_volume > i; i++) {
        char vol_name[128];
        void *g1;
        void *g2;
        void *g3;

        if (save.save_vol_track->length == 1) {
            g1 = (void *) 2;
            g2 = NULL;
            g3 = NULL;
        } else {
            g1 = (void *) 3;
            g2 = (void *) 1;
            g3 = NULL;
        }
        get_vol_riff_name(save.save_vol_track->from / 40, save.save_vol_track->to / 40, vol_name);
        // the offset is read through the effect record; the volume record has it in the same 10 bits
        vol_track->track_column->riff[save.save_sfx_track->offset + 1] = create_riff(10, save.save_vol_track->length,
                216, 140, 2, g1, g2, g3, vol_name);
        save.save_vol_track++;
    }

    for (i = 0; header->nr_bpm > i; i++) {
        char bpm_name[128];
        void *g1;
        void *g2;
        void *g3;

        if (save.save_bpm_track->length == 1) {
            g1 = (void *) 2;
            g2 = NULL;
            g3 = NULL;
        } else {
            g1 = (void *) 3;
            g2 = (void *) 1;
            g3 = NULL;
        }
        get_bpm_riff_name(save.save_bpm_track->from, save.save_bpm_track->to, bpm_name);
        bpm_track->track_column->riff[save.save_bpm_track->offset + 1] = create_riff(11, save.save_bpm_track->length,
                63, 96, 117, g1, g2, g3, bpm_name);
        save.save_bpm_track++;
    }

    for (i = 0; header->nr_labels > i; i++) {
        SAVE_LABEL label;
        void *g1;
        void *g2;
        void *g3;

        if (save.save_label->length == 1) {
            g1 = (void *) 2;
            g2 = NULL;
            g3 = NULL;
        } else {
            g1 = (void *) 3;
            g2 = (void *) 1;
            g3 = NULL;
        }
        memcpy(&label, save.save_label, sizeof(label));
        save.save_label++;
        label_track->track_column->riff[label.offset] = create_riff(9, label.length, 99, 48, 94, g1, g2, g3,
                (char *) save.save_char);
        save.save_char += label.size;
    }

    for (i = 0; header->nr_bookmarks > i; i++) {
        time_track->track_column->riff[save.save_bookmark->offset] = create_riff(13, 0, 128, 128, 128, NULL, NULL,
                NULL, Translate(3));

        save.save_bookmark++;
    }

    return error;
}

/*
================
SS_get_sample_save_size

Returns the bytes that the changed samples take in a saved song.
================
*/
int SS_get_sample_save_size(void)
{
    int i;
    int size;
    int sample_size;

    size = 0;

    for (i = 1; i < 99; i++) {
        if (instrument[i].inst_nr != -1 && instrument[i].changed) {
            size += sizeof(SAVE_VAG_HEADER);
            sample_size = SS_get_sample_vag_size(instrument[i].inst_nr);
            sample_size += 15;
            sample_size &= ~0xF;
            size += sample_size;
        }
    }
    return size;
}

/*
================
SS_get_song_save_size

Returns the size that the song would have when saved.
================
*/
int SS_get_song_save_size(void)
{
    int i;
    int size;

    transfer_complete = 0;

    i = 0;
    out_data[i++] = 50;
    out_data[i++] = (unsigned int) COMMS_result;
    SS_comms_send_data(out_data, i * 4);

    FlushCache(0);

    while (transfer_complete == 0) {
        sceGsSyncV(0);

        FlushCache(0);
    }

    size = COMMS_result[0];

    if (size) {
        size += get_label_size();
        size += get_bookmark_size();
    }

    size += SS_get_sample_save_size();

    return size;
}

/*
================
SS_save_song_to_mem

Saves the song into a new buffer, which the caller frees. Returns it, and its size in save_size.
================
*/
char *SS_save_song_to_mem(int *save_size)
{
    int i;
    int size;
    int sample_size;
    char *data;

    clear_undo_and_copy_buffers();

    transfer_complete = 0;
    i = 0;
    out_data[i++] = 50;
    out_data[i++] = (unsigned int) COMMS_result;
    SS_comms_send_data(out_data, i * 4);
    FlushCache(0);
    while (transfer_complete == 0) {
        sceGsSyncV(0);

        FlushCache(0);
    }
    size = COMMS_result[0];
    printf("size of song %d\n", size);

    size += get_label_size();
    size += get_bookmark_size();
    *save_size = size;

    LoadSaveProgress(30);

    // BUG: a failed memalign is not checked for, neither here nor for newdata
    data = memalign(64, size);
    if (!data) {
        // nothing under this test in the release
    }
    memset(data, 69, COMMS_result[0]);

    transfer_complete = 0;
    i = 0;
    out_data[i++] = 51;
    out_data[i++] = (unsigned int) data;
    SS_comms_send_data(out_data, i * 4);
    FlushCache(0);
    while (transfer_complete == 0) {
        sceGsSyncV(0);

        FlushCache(0);
    }

    LoadSaveProgress(40);

    sample_size = SS_get_sample_save_size();
    if (sample_size > 0) {
        char *newdata;

        // BUG: save_size leaves out the padding that FillInEEData puts before the first sample's data, so
        // the end of the last sample can fall outside it
        newdata = memalign(64, size + sample_size + 16);
        memcpy(newdata, data, size);
        *save_size = size + sample_size;
        free(data);
        data = newdata;
    }

    LoadSaveProgress(50);

    FillInEEData(data);

    return data;
}

/*
================
SS_get_data_size

Returns the bytes of the saved song in data without the sample data. size is not used.
================
*/
int SS_get_data_size(char *data, int song_size)
{
    LOAD_SAVE save;
    SAVE_HEADER *header;
    int ch;
    int i;
    int u;
    int points;
    int size;
    int nrnotes;
    SAVE_LABEL label;

    size = 0;
    save.save_header = (SAVE_HEADER *) data;
    header = (SAVE_HEADER *) data;

    save.save_header++;
    size += sizeof(SAVE_HEADER);

    for (i = 0; header->nr_samples > i; i++) {
        size += sizeof(SAVE_SAMPLE);
        save.save_sample++;
    }

    for (i = 0; header->nr_envelopes > i; i++) {
        points = save.save_envelope->nrpoints;
        size += sizeof(SAVE_ENVELOPE);
        save.save_envelope++;
        for (u = 0; u < points; u++) {
            size += sizeof(SAVE_ENVELOPE_POINTS);
            save.save_envelope_points++;
        }
    }

    for (i = 0; header->nr_notes > i; i++) {
        size += sizeof(SAVE_NOTE);
        save.save_note++;
    }

    for (i = 0; header->nr_riffs > i; i++) {
        nrnotes = save.save_riff->nr_notes;
        size += sizeof(SAVE_RIFF);
        save.save_riff++;
        for (u = 0; u < nrnotes; u++) {
            size += sizeof(SAVE_RIFF_NOTE);
            save.save_riff_note++;
        }
    }

    for (ch = 0; ch < 48; ch++) {
        for (i = 0; header->nr_song_items[ch] > i; i++) {
            size += sizeof(SAVE_SONG);
            save.save_song++;
        }
    }

    for (i = 0; header->nr_sfx > i; i++) {
        size += sizeof(SAVE_SFX_TRACK);
        save.save_sfx_track++;
    }

    for (i = 0; header->nr_volume > i; i++) {
        size += sizeof(SAVE_VOL_TRACK);
        save.save_vol_track++;
    }

    for (i = 0; header->nr_bpm > i; i++) {
        size += sizeof(SAVE_BPM_TRACK);
        save.save_bpm_track++;
    }

    for (i = 0; header->nr_labels > i; i++) {
        memcpy(&label, save.save_label, sizeof(label));
        save.save_label++;
        size += sizeof(SAVE_LABEL);
        save.save_char += label.size;
        // BUG: 4 is added for a label's text, not label.size
        size += 4;
    }

    for (i = 0; header->nr_bookmarks > i; i++) {
        save.save_bookmark++;
        size += sizeof(SAVE_BOOKMARK);
    }

    return size;
}

/*
================
SS_load_song_from_mem

Loads the samples of a saved song, hands the song to the IOP and builds it on the EE. Bit 0 of flags adds
it at append_pos; with bit 1 set it is not built on the EE. Returns 0, -1 if a sample can't be loaded,
-2 if address holds no song, -3 if a song to add has another time signature.
================
*/
char SS_load_song_from_mem(char *address, int size, int flags, int append_pos)
{
    int i = 0;
    int nr_samples;
    int ch;
    int thisperc;
    int version;
    int datasize;
    int samp_nr;
    int samples_done;
    SAVE_HEADER *header;
    LOAD_SAVE save;
    LOAD_SAVE sample;

    if (append_pos > 0) {
        flags |= 1;
    }
    save.save_header = (SAVE_HEADER *) address;
    header = save.save_header;

    if (!memcmp(save.save_header, "REE3", 4)) {
        version = 3;
    } else if (!memcmp(save.save_header, "REE4", 4)) {
        version = 4;
    } else {
        return -2;
    }

    if (header->timing == 0) {
        header->timing = 4;
    }
    if (append_pos > 0 && header->timing != controler_conf.time_signature) {
        return -3;
    }

    controler_conf.time_signature = header->timing;
    SS_set_timing(controler_conf.time_signature);

    LoadSaveProgress(0);
    samples_done = 0;

    nr_samples = save.save_header->nr_samples;
    save.save_header++;
    sample.save_header = save.save_header;
    for (i = 0; i < nr_samples; i++) {
        thisperc = samples_done * 90 / nr_samples;
        LoadSaveProgress(thisperc);

        if (version == 3) {
            samp_nr = SS_load_sample(save.save_sample->filename, 1, save.save_sample->delete_flag);
            if (samp_nr <= 0) {
                return -1;
            }
            save.save_sample->new_sample_nr = samp_nr;
            samples_done++;
        } else if (version == 4) {
            if (save.save_sample->changed == 0) {
                samp_nr = SS_load_sample(save.save_sample->filename, 1, save.save_sample->delete_flag);
                if (samp_nr <= 0) {
                    return -1;
                }
                save.save_sample->new_sample_nr = samp_nr;
                samples_done++;
            } else {
                save.save_sample->new_sample_nr = RL_get_free_sample_pos();
                instrument[save.save_sample->new_sample_nr].inst_nr = save.save_sample->new_sample_nr;
            }
        }
        save.save_sample++;
    }

    if (version == 4) {
        header = (SAVE_HEADER *) address;
        save.save_header = sample.save_header;

        for (i = 0; header->nr_samples > i; i++) {
            save.save_sample++;
        }
        {
            int points;
            int u;

            for (i = 0; header->nr_envelopes > i; i++) {
                points = save.save_envelope->nrpoints;
                save.save_envelope++;
                for (u = 0; u < points; u++) {
                    save.save_envelope_points++;
                }
            }

            for (i = 0; header->nr_notes > i; i++) {
                save.save_note++;
            }

            // here u is the number of notes and points counts them
            for (i = 0; header->nr_riffs > i; i++) {
                u = save.save_riff->nr_notes;
                save.save_riff++;
                for (points = 0; points < u; points++) {
                    save.save_riff_note++;
                }
            }
        }
        for (ch = 0; ch < 48; ch++) {
            for (i = 0; header->nr_song_items[ch] > i; i++) {
                save.save_song++;
            }
        }
        for (i = 0; header->nr_sfx > i; i++) {
            save.save_sfx_track++;
        }
        for (i = 0; header->nr_volume > i; i++) {
            save.save_vol_track++;
        }
        for (i = 0; header->nr_bpm > i; i++) {
            save.save_bpm_track++;
        }

        for (i = 0; header->nr_labels > i; i++) {
            int nrnotes;    // unused in the original as well: the debug info and the stack frame have it
            int u;    // unused as well
            SAVE_LABEL label;

            memcpy(&label, save.save_label, sizeof(label));
            save.save_label++;
            save.save_char += label.size;
        }

        for (i = 0; header->nr_bookmarks > i; i++) {
            save.save_bookmark++;
        }

        for (i = 0; i < nr_samples; i++) {
            thisperc = samples_done * 90 / nr_samples;
            LoadSaveProgress(thisperc);

            if (sample.save_sample->changed) {
                {
                    int inst_nr;
                    int sample_size;

                    inst_nr = sample.save_sample->new_sample_nr;

                    instrument[inst_nr].type = save.save_vag_header->type;
                    instrument[inst_nr].sample_rate = save.save_vag_header->rate;
                    instrument[inst_nr].inst_nr = inst_nr;
                    instrument[inst_nr].changed = 1;
                    curr_inst = &instrument[inst_nr];

                    strcpy(instrument[inst_nr].name, sample.save_sample->filename);
                    strcpy(instrument[inst_nr].fullpath, sample.save_sample->filename);

                    RL_assign_colours(instrument[inst_nr].type, &instrument[inst_nr].r, &instrument[inst_nr].g,
                            &instrument[inst_nr].b);

                    sample_size = save.save_vag_header->size;
                    save.save_vag_header++;

                    save.save_char += 15;
                    save.save_char = (SAVE_CHAR *) ((int) save.save_char & ~0xF);
                    if (SS_comms_send_vag(inst_nr, (char *) save.save_char, sample_size, 0)) {
                        return -1;
                    }

                    save.save_char += sample_size;
                }
                samples_done++;
            }
            sample.save_sample++;
        }
    }

    LoadSaveProgress(90);

    transfer_complete = 0;
    i = 0;
    out_data[i++] = 52;
    out_data[i++] = (unsigned int) address;
    datasize = SS_get_data_size(address, size);
    datasize += 63;
    datasize &= ~0x3F;
    out_data[i++] = datasize;
    out_data[i++] = flags & 1;
    out_data[i++] = append_pos;
    SS_comms_send_data(out_data, i * 4);
    FlushCache(0);
    while (transfer_complete == 0) {
        sceGsSyncV(0);

        FlushCache(0);
    }
    FlushCache(0);

    LoadSaveProgress(100);

    if (!(flags & 2)) {
        BuildEETrack(address, append_pos);
    }

    return 0;
}

/*
================
SS_all_save_song

Does nothing.
================
*/
void SS_all_save_song(void)
{
}

/*
================
SS_all_load_song

Does nothing.
================
*/
void SS_all_load_song(void)
{
}
