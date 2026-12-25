// history.c -- Undo and redo for the song's tracks, for the riff editor and for the envelope editor.
// An entry names what was done by the address of the function that did it.

#include "common.h"

int track_edit_changed = 0;
int riff_edit_changed = 0;
int total_alloc = 0;
SS_BPM_TRACK last_bpm;
SS_VOLUME_TRACK last_volume;
SS_SFX_TRACK last_sfx;
char newname[256];
char oldname[256];
int oldlength;
UNDO_TRACK_HIST undo;
UNDO_TRACK_HIST redo;
UNDO_RIFF_HIST undo_riff;
UNDO_RIFF_HIST redo_riff;
SS_BPM_TRACK temp_bpm;
SS_VOLUME_TRACK temp_volume;
SS_SFX_TRACK temp_sfx;

/*
================
change_riff_name

Does nothing. Its address is the action of a change of a riff's name.
================
*/
void change_riff_name(void)
{
}

/*
================
song_name_change

Does nothing. Its address is the action of a change of the song's name.
================
*/
void song_name_change(void)
{
}

/*
================
changed_cryteria

Does nothing. Its address is the action of a change of a ramp's settings.
================
*/
void changed_cryteria(void)
{
}

/*
================
remove_all_vol

Does nothing. Its address is the action of removing a volume ramp.
================
*/
void remove_all_vol(void)
{
}

/*
================
remove_all_bpm

Does nothing. Its address is the action of removing a tempo ramp.
================
*/
void remove_all_bpm(void)
{
}

/*
================
remove_all_sfx

Does nothing. Its address is the action of removing an effect ramp.
================
*/
void remove_all_sfx(void)
{
}

/*
================
replace_note

Does nothing. Its address is the action of replacing a note.
================
*/
void replace_note(void)
{
}

int health_check_on = 0;

/*
================
M3Init

Does nothing.
================
*/
void M3Init(void)
{
}

/*
================
undo_history_breakdowns

Undoes (type 1) or redoes (type 2) the further entries of a track edit, backwards to undo and forwards to redo.
================
*/
void undo_history_breakdowns(UNDO_TRACK_HIST undoredo, int type)
{
    UNDO_TRACK_HIST_BD *undo_hist_bd;
    TRACK_COLUMN *tc;
    void *g1;
    void *g2;
    void *g3;

    if (type == 1) {
        undo_hist_bd = undoredo.last_bd;
    } else {
        undo_hist_bd = undoredo.undo_hist_bd;
    }
    while (undo_hist_bd) {
        if ((undo_hist_bd->action == delete_riff && type == 1) || (undo_hist_bd->action == paste_riff && type == 2)) {
            // let a track that is still opening or closing columns finish
            while (undo_hist_bd->header->contracting || undo_hist_bd->header->expanding) {
                expand_contract_track_update(undo_hist_bd->header);
            }

            tc = undo_hist_bd->header->track_column;
            while (tc) {
                if (tc->curr_col == undo_hist_bd->thiscol) {
                    paste_riff(undo_hist_bd->header, tc, 0, undo_hist_bd->position, undo_hist_bd->riff, 0, 0);
                    break;
                }
                if (!tc->next_column) {
                    tc->next_column = expand_track(undo_hist_bd->header, 0);
                }
                tc = tc->next_column;
            }
        } else if ((undo_hist_bd->action == paste_riff && type == 1) || (undo_hist_bd->action == delete_riff
                && type == 2)) {
            tc = undo_hist_bd->header->track_column;
            while (tc) {
                if (tc->curr_col == undo_hist_bd->thiscol) {
                    delete_riff(undo_hist_bd->header, tc, undo_hist_bd->position, 0, 0);
                    break;
                }
                tc = tc->next_column;
            }
        } else if (undo_hist_bd->action == remove_all_vol) {
            SS_new_vol_track_env(undo_hist_bd->position - 1, undo_hist_bd->length, undo_hist_bd->volume.from,
                    undo_hist_bd->volume.to, undo_hist_bd->volume.ramp_id);
            if (undo_hist_bd->length == 1) {
                g1 = (void *) 2;
                g2 = (void *) 1;
                g3 = NULL;
            } else {
                g1 = (void *) 3;
                g2 = (void *) 1;
                g3 = NULL;
            }
            undo_hist_bd->column->riff[undo_hist_bd->position] = create_riff(10, undo_hist_bd->length, 216,
                    140, 2, g1, g2, g3, undo_hist_bd->name);
        } else if (undo_hist_bd->action == remove_all_bpm) {
            SS_new_bpm_track_env(undo_hist_bd->position - 1, undo_hist_bd->length, undo_hist_bd->bpm.from,
                    undo_hist_bd->bpm.to, undo_hist_bd->bpm.ramp_id);
            if (undo_hist_bd->length == 1) {
                g1 = (void *) 2;
                g2 = (void *) 1;
                g3 = NULL;
            } else {
                g1 = (void *) 3;
                g2 = (void *) 1;
                g3 = NULL;
            }
            undo_hist_bd->column->riff[undo_hist_bd->position] = create_riff(11, undo_hist_bd->length, 63, 96,
                    117, g1, g2, g3, undo_hist_bd->name);
        } else if (undo_hist_bd->action == remove_all_sfx) {
            SS_new_fx_track_env(undo_hist_bd->position - 1, undo_hist_bd->length, undo_hist_bd->sfx.from_delay,
                    undo_hist_bd->sfx.to_delay, undo_hist_bd->sfx.from_depth, undo_hist_bd->sfx.to_depth,
                    undo_hist_bd->sfx.from_feedback, undo_hist_bd->sfx.to_feedback, undo_hist_bd->sfx.reverb_type);
            if (undo_hist_bd->length == 1) {
                g1 = (void *) 2;
                g2 = (void *) 1;
                g3 = NULL;
            } else {
                g1 = (void *) 3;
                g2 = (void *) 1;
                g3 = NULL;
            }
            undo_hist_bd->column->riff[undo_hist_bd->position] = create_riff(12, undo_hist_bd->length, 221,
                    204, 107, g1, g2, g3, undo_hist_bd->name);
        }
        if (type == 1) {
            undo_hist_bd = undo_hist_bd->prev_bd;
        } else {
            undo_hist_bd = undo_hist_bd->next_bd;
        }
    }
}

/*
================
undo_redo

Undoes (type 1) or redoes (type 2) the track edit in undotype, then closes up the tracks' columns
and keeps the edit in redo.
================
*/
void undo_redo(UNDO_TRACK_HIST undotype, int type)
{
    TRACK_HEADER *th;
    TRACK_COLUMN *tc;
    void *g1;
    void *g2;
    void *g3;
    int count;
    int u;
    int i;
    RIFF *column_store[1000];

    if (undotype.action == diamond_replace_all_riffs || undotype.action == diamond_replace_single_riff) {
        undo_history_breakdowns(undotype, type);
        memcpy(&redo, &undotype, sizeof(redo));
    } else if (type == 2 && undotype.action == remove_all_vol) {
        for (i = 1; i < 1000; i++) {
            if (!vol_track->track_column->riff[i]) {
                continue;
            }
            free(vol_track->track_column->riff[i]);
            vol_track->track_column->riff[i] = NULL;
        }
        init_default_vol();
    } else if (type == 2 && undotype.action == remove_all_bpm) {
        for (i = 1; i < 1000; i++) {
            if (!bpm_track->track_column->riff[i]) {
                continue;
            }
            free(bpm_track->track_column->riff[i]);
            bpm_track->track_column->riff[i] = NULL;
        }
        init_default_bpm();
    } else if (type == 2 && undotype.action == remove_all_sfx) {
        for (i = 1; i < 1000; i++) {
            if (!sfx_track->track_column->riff[i]) {
                continue;
            }
            free(sfx_track->track_column->riff[i]);
            sfx_track->track_column->riff[i] = NULL;
        }
        init_default_sfx();
    } else {
        if (undotype.action == change_riff_name) {
            if (type == 1) {
                redo.position = undotype.position;
                redo.length = undotype.length;
                redo.thcolcount = undotype.thcolcount;
                redo.thiscol = undotype.thiscol;
                redo.riff = undotype.riff;
                redo.action = undotype.action;
                redo.header = undotype.header;
                redo.column = undotype.column;
                redo.undo_hist_bd = undotype.undo_hist_bd;

                free(redo.name);
                // BUG: the buffer is sized by the song's name and holds the riff's name, which may be longer
                redo.name = memalign(64, strlen(track_info.songname) + 1);
                memset(redo.name, 0, strlen(undo.riff->name) + 1);
                strcpy(redo.name, undo.riff->name);

                free(undo.riff->name);
                undo.riff->name = memalign(64, strlen(undo.name) + 1);
                memset(undo.riff->name, 0, strlen(undo.name) + 1);
                strcpy(undo.riff->name, undo.name);
            } else if (type == 2) {
                // BUG: the riff's name has room for the old name only (see above), the new one may be longer
                memset(redo.riff->name, 0, 5);
                strcpy(redo.riff->name, redo.name);
            }
            return;
        }

        if (undotype.action == song_name_change) {
            if (type == 1) {
                redo.position = undotype.position;
                redo.length = undotype.length;
                redo.thcolcount = undotype.thcolcount;
                redo.thiscol = undotype.thiscol;
                redo.riff = undotype.riff;
                redo.action = undotype.action;
                redo.header = undotype.header;
                redo.column = undotype.column;
                redo.undo_hist_bd = undotype.undo_hist_bd;

                free(redo.name);
                redo.name = memalign(64, strlen(track_info.songname) + 1);
                memset(redo.name, 0, strlen(track_info.songname) + 1);
                strncpy(redo.name, track_info.songname, strlen(track_info.songname));

                memset(&track_info, 0, 32);
                strncpy(track_info.songname, undo.name, strlen(undo.name));
            } else if (type == 2) {
                memset(track_info.songname, 0, sizeof(track_info.songname));
                strncpy(track_info.songname, redo.name, strlen(redo.name));
            }
            return;
        }

        if ((type == 2 && (undotype.action == paste_riff || undotype.action == paste_riff_selection
                || undotype.action == diamond_clone_riff)) || (type == 1
                && (undotype.action == delete_riff || undotype.action == cut_riff_selection
                || undotype.action == delete_riff_selection)) || undotype.action == changed_cryteria) {
            if (undotype.header->type == 10) {
                strcpy(newname, oldname);
                memcpy(&temp_volume, &last_volume, sizeof(temp_volume));

                if (undotype.action == changed_cryteria) {
                    SS_get_bpm_vol_sfx_tracks((int) &SS_te);
                    memcpy(&last_volume, &SS_te.vol_track[undotype.position - 1], sizeof(last_volume));
                    strcpy(oldname, undotype.riff->name);
                }

                SS_new_vol_track_env(undotype.position - 1, temp_volume.length, temp_volume.from, temp_volume.to,
                        temp_volume.ramp_id);
                if (undotype.action != changed_cryteria) {
                    // BUG: the volume ramp comes back as type 12, the effect track's, not 10
                    undotype.column->riff[undotype.position] = create_riff(12, temp_volume.length, 216, 140, 2,
                            (void *) 2, (void *) 1, NULL, newname);
                    if (temp_volume.length > 1) {
                        undotype.column->riff[undotype.position]->graphic1 = (void *) 3;
                    }
                } else {
                    strcpy(undotype.riff->name, newname);
                }
            } else if (undotype.header->type == 11) {
                strcpy(newname, oldname);
                memcpy(&temp_bpm, &last_bpm, sizeof(temp_bpm));

                if (undotype.action == changed_cryteria) {
                    SS_get_bpm_vol_sfx_tracks((int) &SS_te);
                    memcpy(&last_bpm, &SS_te.bpm_track[undotype.position - 1], sizeof(last_bpm));
                    strcpy(oldname, undotype.riff->name);
                }

                SS_new_bpm_track_env(undotype.position - 1, temp_bpm.length, temp_bpm.from, temp_bpm.to,
                        temp_bpm.ramp_id);
                if (undotype.action != changed_cryteria) {
                    undotype.column->riff[undotype.position] = create_riff(11, temp_bpm.length, 63, 96, 117,
                            (void *) 2, (void *) 1, NULL, newname);
                    if (temp_bpm.length > 1) {
                        undotype.column->riff[undotype.position]->graphic1 = (void *) 3;
                    }
                } else {
                    strcpy(undotype.riff->name, newname);
                }
            } else if (undotype.header->type == 12) {
                strcpy(newname, oldname);
                memcpy(&temp_sfx, &last_sfx, sizeof(temp_sfx));

                if (undotype.action == changed_cryteria) {
                    SS_get_bpm_vol_sfx_tracks((int) &SS_te);
                    memcpy(&last_sfx, &SS_te.sfx_track[undotype.position - 1], sizeof(last_sfx));
                    strcpy(oldname, undotype.riff->name);
                }

                SS_new_fx_track_env(undotype.position - 1, temp_sfx.length, temp_sfx.from_delay, temp_sfx.to_delay,
                        temp_sfx.from_depth, temp_sfx.to_depth, temp_sfx.from_feedback, temp_sfx.to_feedback,
                        temp_sfx.reverb_type);
                if (undotype.action != changed_cryteria) {
                    undotype.column->riff[undotype.position] = create_riff(12, temp_sfx.length, 221, 204, 107,
                            (void *) 2, (void *) 1, NULL, newname);
                    if (temp_sfx.length > 1) {
                        undotype.column->riff[undotype.position]->graphic1 = (void *) 3;
                    }
                } else {
                    free(undotype.riff->name);
                    undotype.riff->name = memalign(64, 257);
                    memset(undotype.riff->name, 0, 257);
                    strcpy(undotype.riff->name, newname);
                }
            } else if (undotype.header->type == 9) {
                strcpy(newname, oldname);

                if (undotype.action == changed_cryteria) {
                    strcpy(oldname, undotype.riff->name);
                }

                if (undotype.action != changed_cryteria) {
                    undotype.column->riff[undotype.position] = create_riff(9, oldlength, 99, 48, 94,
                            (void *) 2, (void *) 1, NULL, newname);
                    if (oldlength > 1) {
                        undotype.column->riff[undotype.position]->graphic1 = (void *) 3;
                    }
                } else {
                    strcpy(undotype.riff->name, newname);
                }
            } else if (undotype.header->type == 14 || undotype.header->type == 15) {
                // the palette: empty the column and fill it again, with the riff at its old position
                for (u = 0; u < 1000; u++) {
                    column_store[u] = undotype.header->track_column->riff[u];
                    undotype.header->track_column->riff[u] = 0;
                }

                for (count = 1, u = 0; u < 1000; u++) {
                    if (u == undotype.position) {
                        undotype.header->track_column->riff[u] = undotype.riff;
                        count += undotype.length;
                    }

                    undotype.header->track_column->riff[count] = column_store[u];
                    if (column_store[u]) {
                        count += column_store[u]->length;
                    }
                    column_store[u] = NULL;
                }

                marked_riff = NULL;
            } else {
                while (undotype.header->contracting || undotype.header->expanding) {
                    expand_contract_track_update(undotype.header);
                }

                tc = undotype.header->track_column;
                while (tc) {
                    if (tc->curr_col == undotype.thiscol) {
                        paste_riff(undotype.header, tc, 0, undotype.position, undotype.riff, 0, 0);
                        break;
                    }
                    if (!tc->next_column) {
                        tc->next_column = expand_track(undotype.header, 0);
                    }
                    tc = tc->next_column;
                }
            }
        } else if ((type == 1 && (undotype.action == paste_riff || undotype.action == paste_riff_selection
                || undotype.action == diamond_clone_riff)) || (type == 2
                && (undotype.action == delete_riff || undotype.action == cut_riff_selection
                || undotype.action == delete_riff_selection))) {
            if (undotype.header->type == 15 || undotype.header->type == 14) {
                marked_riff = undotype.column->riff[undotype.position];
                delete_riff(undotype.header, undotype.column, undotype.position, 0, 0);
            } else if (undotype.header->type == 10) {
                // keep the ramp's settings and name before it is deleted
                // BUG: here and for the tempo and effect tracks the settings are read at startriff, the name at
                // undotype.position
                SS_get_bpm_vol_sfx_tracks((int) &SS_te);
                memcpy(&last_volume, &SS_te.vol_track[startriff - 1], sizeof(last_volume));
                strcpy(oldname, undotype.column->riff[undotype.position]->name);
                delete_riff(undotype.header, undotype.column, undotype.position, 0, 0);
            } else if (undotype.header->type == 11) {
                SS_get_bpm_vol_sfx_tracks((int) &SS_te);
                memcpy(&last_bpm, &SS_te.bpm_track[startriff - 1], sizeof(last_bpm));
                strcpy(oldname, undotype.column->riff[undotype.position]->name);
                delete_riff(undotype.header, undotype.column, undotype.position, 0, 0);
            } else if (undotype.header->type == 12) {
                SS_get_bpm_vol_sfx_tracks((int) &SS_te);
                memcpy(&last_sfx, &SS_te.sfx_track[startriff - 1], sizeof(last_sfx));
                strcpy(oldname, undotype.column->riff[undotype.position]->name);
                delete_riff(undotype.header, undotype.column, undotype.position, 0, 0);
            } else if (undotype.header->type == 9) {
                strcpy(oldname, undotype.column->riff[undotype.position]->name);
                oldlength = undotype.column->riff[undotype.position]->length;
                delete_riff(undotype.header, undotype.column, undotype.position, 0, 0);
            } else {
                tc = undotype.header->track_column;
                while (tc) {
                    if (tc->curr_col == undotype.thiscol) {
                        delete_riff(undotype.header, tc, undotype.position, 0, 0);
                        break;
                    }
                    tc = tc->next_column;
                }
            }
        } else if (undotype.action == remove_all_vol) {
            redo.action = remove_all_vol;

            SS_new_vol_track_env(undotype.position - 1, undotype.length, undotype.volume.from, undotype.volume.to,
                    undotype.volume.ramp_id);
            if (undotype.length == 1) {
                g1 = (void *) 2;
                g2 = (void *) 1;
                g3 = NULL;
            } else {
                g1 = (void *) 3;
                g2 = (void *) 1;
                g3 = NULL;
            }
            undotype.column->riff[undotype.position] = create_riff(10, undotype.length, 216, 140, 2, g1, g2, g3,
                    undotype.name);
        } else if (undotype.action == remove_all_bpm) {
            redo.action = remove_all_bpm;

            SS_new_bpm_track_env(undotype.position - 1, undotype.length, undotype.bpm.from, undotype.bpm.to,
                    undotype.bpm.ramp_id);
            if (undotype.length == 1) {
                g1 = (void *) 2;
                g2 = (void *) 1;
                g3 = NULL;
            } else {
                g1 = (void *) 3;
                g2 = (void *) 1;
                g3 = NULL;
            }
            undotype.column->riff[undotype.position] = create_riff(11, undotype.length, 63, 96, 117, g1, g2, g3,
                    undotype.name);
        } else if (undotype.action == remove_all_sfx) {
            redo.action = remove_all_sfx;

            SS_new_fx_track_env(undotype.position - 1, undotype.length, undotype.sfx.from_delay, undotype.sfx.to_delay,
                    undotype.sfx.from_depth, undotype.sfx.to_depth, undotype.sfx.from_feedback,
                    undotype.sfx.to_feedback, undotype.sfx.reverb_type);
            if (undotype.length == 1) {
                g1 = (void *) 2;
                g2 = (void *) 1;
                g3 = NULL;
            } else {
                g1 = (void *) 3;
                g2 = (void *) 1;
                g3 = NULL;
            }
            undotype.column->riff[undotype.position] = create_riff(12, undotype.length, 221, 204, 107, g1, g2, g3,
                    undotype.name);
        }
        if (undotype.undo_hist_bd) {
            undo_history_breakdowns(undotype, type);
        }

        th = rhythm_track;
        while (th) {
            contract_track(th);
            th = th->next_th;
        }

        memcpy(&redo, &undotype, sizeof(redo));
    }
}

/*
================
undo_last_move

Undoes the last edit of the screen the game is on: the song, the riff editor or the envelope editor.
================
*/
void undo_last_move(void)
{
    if (gamemode == menu_loop && undo.undone == 0) {
        if (!undo.action) {
            return;
        }
        undo_redo(undo, 1);
        undo.undone = 1;

        SoundFXPlay(6);
        AnimPlay(7, 5, &ai);
    } else if (gamemode == riff_loop) {
        if (!undo_riff.action) {
            return;
        }
        undo_last_riff_move();

        SoundFXPlay(6);
        AnimPlay(7, 5, &ai);
    } else if (gamemode == envelope_loop) {
        if (envelope_undo_available == 1) {
            swap_envelope_buffers();
        }
        SoundFXPlay(6);
        AnimPlay(7, 5, &ai);
    }
}

/*
================
Redo_last_move

Redoes what undo_last_move undid.
================
*/
void Redo_last_move(void)
{
    if (gamemode == menu_loop && undo.undone == 1) {
        if (!redo.action) {
            return;
        }
        undo_redo(redo, 2);
        undo.undone = 0;

        SoundFXPlay(7);
        if (currSkin == 8) {
            AnimPlay(7, 5, &ai);
        } else {
            AnimPlay(8, 5, &ai);
        }
    } else if (gamemode == riff_loop) {
        if (!redo_riff.action) {
            return;
        }
        redo_last_riff_move();

        SoundFXPlay(7);
        if (currSkin == 8) {
            AnimPlay(7, 5, &ai);
        } else {
            AnimPlay(8, 5, &ai);
        }
    } else if (gamemode == envelope_loop) {
        if (envelope_undo_available == 2) {
            swap_envelope_buffers();
        }
        SoundFXPlay(7);
        if (currSkin == 8) {
            AnimPlay(7, 5, &ai);
        } else {
            AnimPlay(8, 5, &ai);
        }
    }
}

/*
================
create_undo_hist_bd

Adds a further entry to the track edit in undo. Returns it, or NULL if memory is out.
================
*/
UNDO_TRACK_HIST_BD *create_undo_hist_bd(void *action, TRACK_HEADER *header, TRACK_COLUMN *column, RIFF *riff,
        int position, char *string)
{
    UNDO_TRACK_HIST_BD *undo_hist_bd;
    UNDO_TRACK_HIST_BD *new_hist_bd;
    int rifflength;

    if (!undo.undo_hist_bd) {
        undo_hist_bd = memalign(64, sizeof(UNDO_TRACK_HIST_BD));
        if (!undo_hist_bd) {
            return NULL;
        }
        memset(undo_hist_bd, 0, sizeof(*undo_hist_bd));

        rifflength = riff->length;
        if (riff->parent) {
            riff = riff->parent;
        }
        undo_hist_bd->length = rifflength;
        undo_hist_bd->position = position;
        undo_hist_bd->riff = riff;
        undo_hist_bd->column = column;
        undo_hist_bd->action = action;
        undo_hist_bd->header = header;
        undo_hist_bd->thcolcount = header->col_count + 1;
        undo_hist_bd->thiscol = column->curr_col;

        if (undo_hist_bd->riff->type == 0 || undo_hist_bd->riff->type == 1 || undo_hist_bd->riff->type == 2
                || undo_hist_bd->riff->type == 3) {
            if (undo_hist_bd->riff->riff_nr > 0) {
                SS_use_riff(undo_hist_bd->riff->riff_nr);
            }
        }
        if (string) {
            undo_hist_bd->name = memalign(64, strlen(string) + 1);
            memset(undo_hist_bd->name, 0, strlen(string) + 1);
            strncpy(undo_hist_bd->name, string, strlen(string));
        }

        undo_hist_bd->next_bd = NULL;
        undo_hist_bd->prev_bd = NULL;
        undo.last_bd = undo_hist_bd;
        undo.undo_hist_bd = undo_hist_bd;

        return undo_hist_bd;
    } else {
        undo_hist_bd = undo.last_bd;

        new_hist_bd = memalign(64, sizeof(UNDO_TRACK_HIST_BD));
        if (!new_hist_bd) {
            return NULL;
        }
        memset(new_hist_bd, 0, sizeof(*new_hist_bd));

        rifflength = riff->length;
        if (riff->parent) {
            riff = riff->parent;
        }
        new_hist_bd->length = rifflength;
        new_hist_bd->action = action;
        new_hist_bd->column = column;
        new_hist_bd->header = header;
        new_hist_bd->riff = riff;
        new_hist_bd->position = position;
        new_hist_bd->next_bd = NULL;
        new_hist_bd->thcolcount = header->col_count + 1;
        new_hist_bd->thiscol = column->curr_col;

        if (new_hist_bd->riff->type == 0 || new_hist_bd->riff->type == 1 || new_hist_bd->riff->type == 2
                || new_hist_bd->riff->type == 3) {
            if (new_hist_bd->riff->riff_nr > 0) {
                SS_use_riff(new_hist_bd->riff->riff_nr);
            }
        }
        if (string) {
            new_hist_bd->name = memalign(64, strlen(string) + 1);
            memset(new_hist_bd->name, 0, strlen(string) + 1);
            strncpy(new_hist_bd->name, string, strlen(string));
        }

        undo_hist_bd->next_bd = new_hist_bd;
        new_hist_bd->prev_bd = undo_hist_bd;
        undo.last_bd = new_hist_bd;
        new_hist_bd->next_bd = NULL;

        return new_hist_bd;
    }
}

/*
================
free_marked_riff

Frees marked_riff, a riff that was taken off the palette.
================
*/
void free_marked_riff(void)
{
    if (marked_riff) {
        if (marked_riff->type == 0 || marked_riff->type == 1 || marked_riff->type == 2 || marked_riff->type == 3) {
            if (marked_riff->riff_nr > 0) {
                SS_unuse_riff(marked_riff->riff_nr);
            }
        }

        if (marked_riff->type == 4 || marked_riff->type == 5 || marked_riff->type == 6 || marked_riff->type == 7) {
            free(marked_riff->data);
        }

        free(marked_riff);
        marked_riff = NULL;
    }
}

/*
================
free_undo_hist

Frees the track edit's undo and redo.
================
*/
void free_undo_hist(void)
{
    UNDO_TRACK_HIST_BD *hist_bd;
    UNDO_TRACK_HIST_BD *free_bd;

    if (undo.name) {
        free(undo.name);
    }
    if (undo.header == rhythm_track || undo.header == bass_track || undo.header == melody_track
            || undo.header == vocals_track || undo.header == riff_palette) {
        if (undo.riff) {
            if (undo.riff->riff_nr > 0) {
                SS_unuse_riff(undo.riff->riff_nr);
            }
        }
    }

    if (undo.undo_hist_bd) {
        hist_bd = undo.undo_hist_bd;
        while (hist_bd) {
            if (hist_bd->name) {
                free(hist_bd->name);
            }
            if (hist_bd->header == rhythm_track || hist_bd->header == bass_track || hist_bd->header == melody_track
                    || hist_bd->header == vocals_track || hist_bd->header == riff_palette) {
                if (hist_bd->riff) {
                    if (hist_bd->riff->riff_nr > 0) {
                        SS_unuse_riff(hist_bd->riff->riff_nr);
                    }
                }
            }
            free_bd = hist_bd;
            hist_bd = hist_bd->next_bd;
            free(free_bd);
        }
    }

    free_marked_riff();

    // BUG: the redo.name that undo_redo allocates for a change of name is never freed
    memset(&undo, 0, sizeof(undo));
    memset(&redo, 0, sizeof(redo));
}

/*
================
create_undo_hist

Starts the undo of a new track edit, forgetting the one before. string is the old name for a change of name.
================
*/
void create_undo_hist(void *action, TRACK_HEADER *header, TRACK_COLUMN *column, RIFF *riff, int position, char *string)
{
    int rifflength;

    track_edit_changed = 1;

    free_undo_hist();

    undo.action = action;
    undo.column = column;
    undo.header = header;
    undo.position = position;
    undo.undone = 0;

    if (action == diamond_replace_all_riffs || action == diamond_replace_single_riff) {
        return;
    }

    if (action == song_name_change) {
        undo.name = memalign(64, strlen(string) + 1);
        memset(undo.name, 0, strlen(string) + 1);
        strncpy(undo.name, string, strlen(string));
    } else if (action == change_riff_name) {
        undo.name = memalign(64, strlen(string) + 1);
        memset(undo.name, 0, strlen(string) + 1);
        strncpy(undo.name, string, strlen(string));
        undo.riff = riff;
    } else {
        rifflength = riff->length;
        if (riff->parent) {
            riff = riff->parent;
        }
        undo.thcolcount = header->col_count + 1;
        undo.thiscol = column->curr_col;
        undo.length = rifflength;
        undo.r = riff->r;
        undo.g = riff->g;
        undo.b = riff->b;
        undo.type = riff->type;
        undo.riff = riff;

        if (undo.riff->type == 0 || undo.riff->type == 1 || undo.riff->type == 2 || undo.riff->type == 3) {
            if (undo.riff->riff_nr > 0) {
                SS_use_riff(undo.riff->riff_nr);
            }
        }
        if (riff->name) {
            undo.name = memalign(64, strlen(riff->name) + 1);
            memset(undo.name, 0, strlen(riff->name) + 1);
            strncpy(undo.name, riff->name, strlen(riff->name));
        }

        strcpy(oldname, undo.column->riff[undo.position]->name);
    }
}

/*
================
free_undo_riff_hist

Frees the riff editor's undo and redo.
================
*/
void free_undo_riff_hist(void)
{
    UNDO_RIFF_HIST_BD *riff_hist_bd;
    UNDO_RIFF_HIST_BD *riff_free_bd;

    if (undo_riff.instrument) {
        SS_unuse_note(undo_riff.note_nr);
    }

    if (undo_riff.riff_hist_bd) {
        riff_hist_bd = undo_riff.riff_hist_bd;
        while (riff_hist_bd) {
            SS_unuse_note(riff_hist_bd->note_nr);

            riff_free_bd = riff_hist_bd;
            riff_hist_bd = riff_hist_bd->next_bd;
            free(riff_free_bd);
        }
    }

    memset(&undo_riff, 0, sizeof(undo_riff));
    memset(&redo_riff, 0, sizeof(redo_riff));
}

/*
================
create_riff_hist

Starts the undo of a new edit in the riff editor, forgetting the one before.
================
*/
void create_riff_hist(void *action, int key, int track, int length, int inst_nr, INSTRUMENT *instrument, int note_nr)
{
    riff_edit_changed = 1;

    free_undo_riff_hist();

    undo_riff.key = key;
    undo_riff.track = track;
    undo_riff.action = action;
    undo_riff.length = length;
    undo_riff.instrument = instrument;
    undo_riff.next_hist = NULL;
    undo_riff.prev_hist = NULL;
    undo_riff.undone = 0;
    undo_riff.note_nr = note_nr;
    SS_use_note(note_nr);
}

/*
================
create_riff_hist_bd

Adds a further note to the riff editor's undo. Returns its entry.
================
*/
UNDO_RIFF_HIST_BD *create_riff_hist_bd(void *action, int key, int track, int length, int inst_nr,
        INSTRUMENT *instrument, int note_nr)
{
    UNDO_RIFF_HIST_BD *riff_hist_bd;
    UNDO_RIFF_HIST_BD *new_riff_bd;

    if (!undo_riff.riff_hist_bd) {
        // BUG: a failed memalign is not checked for, here and below
        riff_hist_bd = memalign(64, sizeof(UNDO_RIFF_HIST_BD));
        memset(riff_hist_bd, 0, sizeof(*riff_hist_bd));

        SS_use_note(note_nr);
        riff_hist_bd->key = key;
        riff_hist_bd->track = track;
        riff_hist_bd->action = action;
        riff_hist_bd->length = length;
        riff_hist_bd->instrument = instrument;
        riff_hist_bd->next_bd = NULL;
        riff_hist_bd->prev_bd = NULL;
        riff_hist_bd->note_nr = note_nr;

        undo_riff.riff_hist_bd = riff_hist_bd;
        undo_riff.last_bd = riff_hist_bd;
        return riff_hist_bd;
    } else {
        riff_hist_bd = undo_riff.last_bd;

        new_riff_bd = memalign(64, sizeof(UNDO_RIFF_HIST_BD));
        memset(new_riff_bd, 0, sizeof(*new_riff_bd));

        SS_use_note(note_nr);
        new_riff_bd->key = key;
        new_riff_bd->track = track;
        new_riff_bd->action = action;
        new_riff_bd->length = length;
        new_riff_bd->instrument = instrument;
        new_riff_bd->next_bd = NULL;
        new_riff_bd->prev_bd = NULL;
        new_riff_bd->note_nr = note_nr;

        riff_hist_bd->next_bd = new_riff_bd;

        new_riff_bd->prev_bd = riff_hist_bd;
        undo_riff.last_bd = new_riff_bd;
        new_riff_bd->next_bd = NULL;

        return new_riff_bd;
    }
}

/*
================
undo_riff_breakdowns

Undoes the further notes of a riff edit, the last one first.
================
*/
void undo_riff_breakdowns(void)
{
    UNDO_RIFF_HIST_BD *riff_bd;
    int new_note_nr;

    riff_bd = undo_riff.last_bd;
    while (riff_bd) {
        if (riff_bd->action == paste_note) {
            SS_remove_note_from_riff(riff_bd->key, riff_bd->track, (int) &RiffEdit);
            riff_edit->keys[riff_bd->key].notes[riff_bd->track].ON = 0;
            riff_edit->keys[riff_bd->key].notes[riff_bd->track].instrument = NULL;
            riff_edit->keys[riff_bd->key].notes[riff_bd->track].length = 0;
        } else if (riff_bd->action == delete_note) {
            new_note_nr = SS_reinstate_note(riff_bd->note_nr, riff_bd->track, riff_bd->key);
            riff_edit->keys[riff_bd->key].notes[riff_bd->track].ON = 1;
            riff_edit->keys[riff_bd->key].notes[riff_bd->track].instrument = riff_bd->instrument;
            riff_edit->keys[riff_bd->key].notes[riff_bd->track].length = riff_bd->length;
            riff_edit->keys[riff_bd->key].notes[riff_bd->track].note_nr = new_note_nr;
        }
        riff_bd = riff_bd->prev_bd;
    }
}

/*
================
redo_riff_breakdowns

Redoes the further notes of a riff edit, the last one first.
================
*/
void redo_riff_breakdowns()
{
    UNDO_RIFF_HIST_BD *riff_bd;
    int new_note_nr;

    riff_bd = undo_riff.last_bd;
    while (riff_bd) {
        if (riff_bd->action == delete_note) {
            SS_remove_note_from_riff(riff_bd->key, riff_bd->track, (int) &RiffEdit);
            riff_edit->keys[riff_bd->key].notes[riff_bd->track].ON = 0;
            riff_edit->keys[riff_bd->key].notes[riff_bd->track].instrument = NULL;
            riff_edit->keys[riff_bd->key].notes[riff_bd->track].length = 0;
        } else if (riff_bd->action == paste_note) {
            new_note_nr = SS_reinstate_note(riff_bd->note_nr, riff_bd->track, riff_bd->key);
            riff_edit->keys[riff_bd->key].notes[riff_bd->track].ON = 1;
            riff_edit->keys[riff_bd->key].notes[riff_bd->track].instrument = riff_bd->instrument;
            riff_edit->keys[riff_bd->key].notes[riff_bd->track].length = riff_bd->length;
            riff_edit->keys[riff_bd->key].notes[riff_bd->track].note_nr = new_note_nr;
        }
        riff_bd = riff_bd->prev_bd;
    }
}

/*
================
redo_last_riff_move

Redoes the riff editor's edit that was undone.
================
*/
void redo_last_riff_move(void)
{
    int new_note_nr;

    if (undo_riff.undone == 0) {
        return;
    }
    undo_riff.undone = 0;

    if (undo_riff.action == replace_note) {
        riff_edit->keys[undo_riff.last_bd->key].notes[undo_riff.last_bd->track].instrument =
                undo_riff.last_bd->instrument;
        riff_edit->keys[undo_riff.last_bd->key].notes[undo_riff.last_bd->track].length = undo_riff.last_bd->length;
        // BUG: the note number that comes back is not stored, here and in undo_last_riff_move
        new_note_nr = SS_reinstate_note(undo_riff.last_bd->note_nr, undo_riff.last_bd->track, undo_riff.last_bd->key);
    } else if (undo_riff.action == change_riff_name) {
        memset(edit_riff_name, 0, 16);
        strcpy(edit_riff_name, redo_riff.name);
    } else {
        if (redo_riff.action == delete_note || redo_riff.action == delete_note_selection_from_diamond
                || redo_riff.action == cut_selection) {
            riff_edit->keys[redo_riff.key].notes[redo_riff.track].ON = 0;
            riff_edit->keys[redo_riff.key].notes[redo_riff.track].instrument = NULL;
            riff_edit->keys[redo_riff.key].notes[redo_riff.track].length = 0;
            SS_remove_note_from_riff(redo_riff.key, redo_riff.track, (int) &RiffEdit);

            if (redo_riff.riff_hist_bd) {
                redo_riff_breakdowns();
            }
            return;
        }
        if (redo_riff.action != paste_note && redo_riff.action != paste_selection
                && redo_riff.action != paste_arpegiator) {
            return;
        }
        riff_edit->keys[redo_riff.key].notes[redo_riff.track].ON = 1;
        riff_edit->keys[redo_riff.key].notes[redo_riff.track].instrument = redo_riff.instrument;
        riff_edit->keys[redo_riff.key].notes[redo_riff.track].length = redo_riff.length;
        new_note_nr = SS_reinstate_note(redo_riff.note_nr, redo_riff.track, redo_riff.key);
        riff_edit->keys[undo_riff.key].notes[undo_riff.track].note_nr = new_note_nr;

        if (redo_riff.riff_hist_bd) {
            // RULE-EXCEPTION: R25, the original passes an argument that redo_riff_breakdowns doesn't take
            redo_riff_breakdowns(&redo_riff);
        }
    }
}

/*
================
undo_last_riff_move

Undoes the riff editor's last edit and keeps it for redo.
================
*/
void undo_last_riff_move(void)
{
    int new_note_nr;

    if (undo_riff.undone == 1) {
        return;
    }
    undo_riff.undone = 1;

    if (undo_riff.action == replace_note) {
        riff_edit->keys[undo_riff.key].notes[undo_riff.track].instrument = undo_riff.instrument;
        riff_edit->keys[undo_riff.key].notes[undo_riff.track].length = undo_riff.length;
        new_note_nr = SS_reinstate_note(undo_riff.note_nr, undo_riff.track, undo_riff.key);
    } else if (undo_riff.action == change_riff_name) {
        redo_riff.key = 0;
        redo_riff.track = 0;
        redo_riff.action = change_riff_name;
        redo_riff.length = 0;
        redo_riff.instrument = NULL;
        redo_riff.next_hist = NULL;
        redo_riff.prev_hist = NULL;

        memset(redo_riff.name, 0, sizeof(redo_riff.name));
        strcpy(redo_riff.name, edit_riff_name);

        memset(edit_riff_name, 0, 16);
        strcpy(edit_riff_name, undo_riff.name);
    } else {
        if (undo_riff.action == paste_selection || undo_riff.action == paste_note
                || undo_riff.action == paste_arpegiator) {
            SS_remove_note_from_riff(undo_riff.key, undo_riff.track, (int) &RiffEdit);
            riff_edit->keys[undo_riff.key].notes[undo_riff.track].ON = 0;
            riff_edit->keys[undo_riff.key].notes[undo_riff.track].instrument = NULL;
            riff_edit->keys[undo_riff.key].notes[undo_riff.track].length = 0;

            if (undo_riff.riff_hist_bd) {
                undo_riff_breakdowns();
            }
        } else if (undo_riff.action == delete_note || undo_riff.action == cut_selection
                || undo_riff.action == delete_note_selection_from_diamond) {
            new_note_nr = SS_reinstate_note(undo_riff.note_nr, undo_riff.track, undo_riff.key);
            riff_edit->keys[undo_riff.key].notes[undo_riff.track].ON = 1;
            riff_edit->keys[undo_riff.key].notes[undo_riff.track].instrument = undo_riff.instrument;
            riff_edit->keys[undo_riff.key].notes[undo_riff.track].length = undo_riff.length;
            riff_edit->keys[undo_riff.key].notes[undo_riff.track].note_nr = new_note_nr;

            if (undo_riff.riff_hist_bd) {
                undo_riff_breakdowns();
            }
        }
        memcpy(&redo_riff, &undo_riff, sizeof(redo_riff));
    }
}

/*
================
clear_undo_buffers

Frees the undo of the track edits, of the riff editor, or both.
================
*/
void clear_undo_buffers(int wipe_track_edit, int wipe_riff_edit)
{
    if (wipe_track_edit) {
        free_undo_hist();
    }
    if (wipe_riff_edit) {
        free_undo_riff_hist();
    }
}
