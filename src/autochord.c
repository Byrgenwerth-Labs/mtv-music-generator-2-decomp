// autochord.c -- the auto chord and the arpeggiator of the riff editor: builds a chord from a list on a note,
// or runs its tones over a selection

#include "common.h"

int arpegiator_flag = 0;
MENU *autochordmenu = NULL;
int need_arpegiator_undo;
int chord_l;
int chord_r;
int chord_t;
int chord_b;
int origkey;
int origtrack;
int from_track;
int to_track;
int from_key;
int to_key;
char chord[30][50];
char chordoffset[30][8];
int nr_chords;
int selected_chord;
int over_chord;
int chord_list_offset;
int chord_list_offset_incr;
int chord_top_of_list;
int chord_stop_scroll_down;
int selected_style;
int selected_timing;
void (*autochordoldmode)();

/*
================
Arpegiator_Style

Next style of 1 to 4: up, up and down, up in swapped pairs, the first tone only
================
*/
void Arpegiator_Style(void)
{
    selected_style++;
    if (selected_style >= 5) {
        selected_style = 1;
    }
}

/*
================
Arpegiator_Timing

Next number of arpeggio notes to 16 rows: 16, 8, 4, 2, 1
================
*/
void Arpegiator_Timing(void)
{
    switch (selected_timing) {
    case 16:
        selected_timing = 8;
        break;
    case 8:
        selected_timing = 4;
        break;
    case 4:
        selected_timing = 2;
        break;
    case 2:
        selected_timing = 1;
        break;
    case 1:
        selected_timing = 16;
        break;
    }
}

/*
================
Auto_Chord_Cancel

Takes back the preview and returns to the riff editor
================
*/
void Auto_Chord_Cancel(void)
{
    SoundFXPlay(17);

    if (need_arpegiator_undo) {
        undo_last_riff_move();
    }
    if (autochordmenu) {
        menu_finish(autochordmenu);
        autochordmenu = NULL;
    }
    gamemode = autochordoldmode;

    update_pointer_pos(riff_edit_orig_posx, riff_edit_orig_posy);
}

/*
================
paste_arpegiator

Puts copies of the first selected note through the selected rows, taking the tones of the chosen
chord in the order of the style. Places that are taken or would pass the end of the riff stay free
================
*/
void paste_arpegiator(void)
{
    int k;
    int t;
    int num_pasted;
    int len;
    int idx;
    int c;
    int used;
    int j;
    int new_note_nr;

    for (len = 1; len < 8; len++) {
        if (chordoffset[selected_chord][len] == 0) {
            break;
        }
    }
    num_pasted = 0;
    idx = 0;

    t = from_track;
    while (t <= to_track && len > 0) {
        if (selected_style == 1) {
            c = idx % len;
        } else if (selected_style == 2) {
            c = idx % (len * 2 - 1);
            if (c >= len) {
                c = len * 2 - 2 - c;
            }
        } else if (selected_style == 3) {
            c = idx % len;
            if (c > 0) {
                if (c % 2 == 0) {
                    c--;
                } else {
                    c++;
                }
                if (c < 0) {
                    c = 0;
                }
                if (c >= len) {
                    c = len - 1;
                }
            }
        } else if (selected_style == 4) {
            c = 0;
        }
        idx++;

        if (c == 0) {
            k = from_key;
        } else {
            k = from_key + chordoffset[selected_chord][c];
        }

        if (k > to_key) {
            continue;
        }
        used = 0;

        for (j = t; j >= 0; j--) {
            if (riff_edit->keys[k].notes[j].ON == 1) {
                if (t < riff_edit->keys[k].notes[j].length + j) {
                    used = 1;
                }
                break;
            }
        }

        for (j = t; j < riff_edit->keys[origkey].notes[origtrack].length + t; j++) {
            if (riff_edit->keys[k].notes[j].ON == 1) {
                used = 1;
            }
        }

        if (riff_edit->keys[origkey].notes[origtrack].length + t > controler_conf.time_signature * 4 * RIFF_LENGTH) {
            used = 1;
        }

        if (used == 0) {
            memcpy(&riff_edit->keys[k].notes[t], &riff_edit->keys[origkey].notes[origtrack],
                    sizeof(riff_edit->keys[k].notes[t]));
            new_note_nr = SS_reinstate_note(riff_edit->keys[origkey].notes[origtrack].note_nr, t, k);
            riff_edit->keys[k].notes[t].note_nr = new_note_nr;

            if (num_pasted == 0) {
                create_riff_hist(paste_arpegiator, k, t, riff_edit->keys[k].notes[t].length,
                        riff_edit->keys[k].notes[t].instrument->inst_nr, riff_edit->keys[k].notes[t].instrument,
                        riff_edit->keys[k].notes[t].note_nr);
            } else {
                create_riff_hist_bd(paste_note, k, t, riff_edit->keys[k].notes[t].length,
                        riff_edit->keys[k].notes[t].instrument->inst_nr, riff_edit->keys[k].notes[t].instrument,
                        riff_edit->keys[k].notes[t].note_nr);
            }
            num_pasted++;

            need_arpegiator_undo = 1;
        }

        t += 16 / selected_timing;
    }
}

/*
================
paste_autochord

Adds the other tones of the chosen chord to the note, where their keys are free
================
*/
void paste_autochord(void)
{
    int i;
    int j;
    int ok;
    int new_note_nr;
    int num_pasted;

    num_pasted = 0;

    for (i = 1; i < 8; i++) {
        if (chordoffset[selected_chord][i] == 0) {
            continue;
        }

        key = origkey + chordoffset[selected_chord][i];
        if (key < 0 || key >= 73) {
            continue;
        }

        ok = 1;
        for (j = origtrack; j < over_note->length + origtrack; j++) {
            if (riff_edit->keys[key].notes[j].ON == 1) {
                ok = 0;
            }
        }
        if (ok == 0) {
            continue;
        }

        ok = 1;
        // BUG: row 0 is not looked at (paste_arpegiator does): a long note from there is not seen
        for (j = origtrack; j > 0; j--) {
            if (riff_edit->keys[key].notes[j].ON == 1) {
                if (origtrack < riff_edit->keys[key].notes[j].length + j) {
                    ok = 0;
                }
                break;
            }
        }
        if (ok == 0) {
            continue;
        }

        memcpy(&riff_edit->keys[key].notes[origtrack], &riff_edit->keys[origkey].notes[origtrack],
                sizeof(riff_edit->keys[key].notes[origtrack]));
        new_note_nr = SS_reinstate_note(riff_edit->keys[origkey].notes[origtrack].note_nr, origtrack, key);
        riff_edit->keys[key].notes[origtrack].note_nr = new_note_nr;

        if (num_pasted == 0) {
            create_riff_hist(paste_selection, key, origtrack, riff_edit->keys[key].notes[origtrack].length,
                    riff_edit->keys[key].notes[origtrack].instrument->inst_nr,
                    riff_edit->keys[key].notes[origtrack].instrument, riff_edit->keys[key].notes[origtrack].note_nr);
        } else {
            create_riff_hist_bd(paste_note, key, origtrack, riff_edit->keys[key].notes[origtrack].length,
                    riff_edit->keys[key].notes[origtrack].instrument->inst_nr,
                    riff_edit->keys[key].notes[origtrack].instrument, riff_edit->keys[key].notes[origtrack].note_nr);
        }
        num_pasted++;
    }
}

/*
================
Auto_Chord_Accept

Puts the chosen chord or arpeggio into the riff and returns to the riff editor
================
*/
void Auto_Chord_Accept(void)
{
    if (selected_chord < 0) {
        return;
    }
    SoundFXPlay(16);

    // BUG: a preview is not taken back first: a chord picked after it is added on top of it
    if (arpegiator_flag) {
        paste_arpegiator();
    } else {
        paste_autochord();
    }

    last_note_nr = 0;

    if (autochordmenu) {
        menu_finish(autochordmenu);
        autochordmenu = NULL;
    }
    gamemode = autochordoldmode;

    update_pointer_pos(riff_edit_orig_posx, riff_edit_orig_posy);
}

/*
================
Draw_Auto_Chord_Icons

Draws an icon of the auto chord, and shows its hint under the pointer
================
*/
void Draw_Auto_Chord_Icons(MENU *menu, CELL *cell)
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
    if (menu->focus == 0) {
        return;
    }

    if (cell->action == Auto_Chord_Accept) {
        strcpy(the_hint[0], Translate(40));
    }
    if (cell->action == Auto_Chord_Cancel) {
        strcpy(the_hint[0], Translate(41));
    }
    if (cell->action == Arpegiator_Style) {
        strcpy(the_hint[0], Translate(283));
    }
    if (cell->action == Arpegiator_Timing) {
        strcpy(the_hint[0], Translate(284));
    }
}

/*
================
Draw_Auto_Chord_Header

Draws the title over the list, for the arpeggiator with style and timing
================
*/
void Draw_Auto_Chord_Header(void)
{
    char s[80];

    FontColour(&mainfont, 128, 128, 128);
    RectPacketShaded(TRACK_LEFT << 4, (TRACK_TOP - 12) << 4, (TRACK_LEFT + TRACK_WIDTH) << 4, TRACK_TOP << 4, 20, 0, 0,
            0, 0, 0, 0, 127, 127);
    if (arpegiator_flag) {
        sprintf(s, "%s : %s %d %s %d", Translate(162), Translate(283), selected_style, Translate(284), selected_timing);
        FontCentre(&mainfont, s, TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH, TRACK_TOP - 14, 50, 1.0f, 0);
        return;
    }
    FontCentre(&mainfont, Translate(158), TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH, TRACK_TOP - 14, 50, 1.0f, 0);
}

/*
================
Draw_Auto_Chord_List

Scrolls and draws the list of chords, and finds the one under the pointer as over_chord
================
*/
void Draw_Auto_Chord_List(void)
{
    int i;
    int thisy;
    int nr;
    int ng;
    int nb;
    int hr;
    int hg;
    int hb;

    chord_list_offset += chord_list_offset_incr;
    if (chord_list_offset_incr < 0 && abs(chord_list_offset) >= mainfont.char_info->h / 2) {
        chord_top_of_list++;
        if (paddata.PADLdown == 0) {
            chord_list_offset_incr = 0;
        }
        if (chord_stop_scroll_down) {
            chord_list_offset_incr = 0;
        }
        chord_list_offset = 0;
    }
    if (chord_list_offset_incr > 0 && chord_list_offset >= 0) {
        if (paddata.PADLup == 0 || chord_top_of_list == 0) {
            chord_list_offset_incr = 0;
            chord_list_offset = 0;
        } else {
            chord_top_of_list--;
            chord_list_offset = -(mainfont.char_info->h / 2);
            chord_list_offset_incr = 2;
        }
    }

    chord_l = TRACK_LEFT;
    chord_r = TRACK_LEFT + TRACK_WIDTH;
    chord_t = TRACK_TOP + vitems[82].h;
    chord_b = TRACK_TOP + TRACK_HEIGHT;
    SetScissor(chord_l, chord_t, chord_r, chord_b);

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

    over_chord = -1;
    i = 0;
    while (1) {
        thisy = chord_t - 2 + i * 11 + chord_list_offset;
        if (thisy > chord_b) {
            break;
        }

        chord_stop_scroll_down = 0;
        if (i + chord_top_of_list >= nr_chords) {
            chord_stop_scroll_down = 1;
            break;
        }
        if (pointer.posy >= thisy && pointer.posy < thisy + 11 && pointer.posx >= TRACK_LEFT
                && pointer.posx <= TRACK_LEFT + TRACK_WIDTH) {
            over_chord = i + chord_top_of_list;

            if (chord_list_offset == 0) {
                check_gravity_against_pointer((int) (pointer.posx - 1.0f), thisy + 6, 2, 4);
            }
        }

        FontColour(&mainfont, nr, ng, nb);
        if (i + chord_top_of_list == selected_chord) {
            FontColour(&mainfont, hr, hg, hb);
        }
        FontCentre(&mainfont, chord[i + chord_top_of_list], TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH, thisy, 25, 1.0f, 0);

        i++;
    }
    SetScissor(0, 0, 639, 255);
}

/*
================
auto_chord_loop

One frame of the auto chord. Start plays the arpeggio as it would be
================
*/
void auto_chord_loop(void)
{
    process_menu(BtnMenu, 1, &paddata);
    process_menu(autochordmenu, 1, &paddata);
    if (gamemode != auto_chord_loop) {
        return;
    }

    Draw_Screen();
    pad_icons(TRACK_LEFT, TRACK_TOP, TRACK_WIDTH);

    Draw_Auto_Chord_Header();
    if (!arpegiator_flag || selected_style != 4) {
        Draw_Auto_Chord_List();
    }
    Draw_Track_Border();
    update_pointer();

    if (arpegiator_flag && paddata.ONPADstart) {
        // BUG: need_arpegiator_undo stays set: if this paste adds no note, the next undo takes back an older step
        if (need_arpegiator_undo) {
            undo_last_riff_move();
        }
        paste_arpegiator();
        SS_play_riff_edit(from_track, to_track, 0, from_track, from_key, to_key);
    }

    if (paddata.ONJOYRb && over_chord >= 0) {
        selected_chord = over_chord;
        SoundFXPlay(15);
    }

    if (paddata.ONPADLup && chord_top_of_list > 0) {
        chord_top_of_list--;
        chord_list_offset = -(mainfont.char_info->h / 2);
        chord_list_offset_incr = 2;
    }
    if (paddata.ONPADLdown && chord_stop_scroll_down == 0) {
        chord_list_offset_incr = -2;
    }
}

/*
================
init_auto_chord

Opens the auto chord for the note under the pointer, or the arpeggiator for the selection,
and sets up the chords. A chord is up to 8 tones, in semitones above the first
================
*/
void init_auto_chord(void)
{
    int x;
    int y;
    int i;
    int j;
    CELL *jumpto;

    need_arpegiator_undo = 0;

    if (arpegiator_flag) {
        from_track = selecty0;
        to_track = selecty1;
        if (selecty1 < selecty0) {
            from_track = selecty1;
            to_track = selecty0;
        }

        from_key = selectx0;
        to_key = selectx1;
        if (selectx1 < selectx0) {
            from_key = selectx1;
            to_key = selectx0;
        }

        origkey = from_key;
        origtrack = from_track;
        if (riff_edit->keys[origkey].notes[origtrack].ON != 1) {
            return;
        }
    } else {
        origkey = key;
        for (origtrack = track; origtrack >= 0; origtrack--) {
            if (riff_edit->keys[origkey].notes[origtrack].ON == 1) {
                break;
            }
        }
        if (origtrack < 0) {
            return;
        }
    }

    if (autochordmenu) {
        menu_finish(autochordmenu);
    }
    autochordmenu = create_menu("Auto Chord Menu", 1, 1, 1, 0, 0, Null_fnc, Null_fnc, Auto_Chord_Cancel,
            Auto_Chord_Accept, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc,
            Null_fnc, Null_fnc, Null_fnc, Null_fnc, 0, 0, 0, 640, 0, 256, 0, 0, 0);

    autochordmenu->min_mvy = 0;
    autochordmenu->max_mvy = 0;
    autochordmenu->min_mvx = 0;
    autochordmenu->max_mvx = 0;

    x = TRACK_LEFT;
    y = TRACK_TOP;
    if (arpegiator_flag) {
        addcell(autochordmenu, Arpegiator_Style, 0, 24, 12, x, y, (void *) 96, NULL, 4, Draw_Auto_Chord_Icons, NULL,
                NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
        update_icon_pos(&x, &y);
        addcell(autochordmenu, Arpegiator_Timing, 0, 24, 12, x, y, (void *) 98, NULL, 4, Draw_Auto_Chord_Icons, NULL,
                NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
        update_icon_pos(&x, &y);
    }
    jumpto = addcell(autochordmenu, Auto_Chord_Cancel, 0, 24, 12, x, y, (void *) 46, NULL, 4, Draw_Auto_Chord_Icons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    update_icon_pos(&x, &y);
    addcell(autochordmenu, Auto_Chord_Accept, 0, 24, 12, x, y, (void *) 82, NULL, 4, Draw_Auto_Chord_Icons, NULL, NULL,
            NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);

    for (i = 0; i < 30; i++) {
        for (j = 0; j < 8; j++) {
            chordoffset[i][j] = 0;
        }
    }
    nr_chords = 15;
    strcpy(chord[0], Translate(368));
    chordoffset[0][1] = 4;
    chordoffset[0][2] = 7;
    strcpy(chord[1], Translate(369));
    chordoffset[1][1] = 3;
    chordoffset[1][2] = 7;
    strcpy(chord[2], Translate(370));
    chordoffset[2][1] = 4;
    chordoffset[2][2] = 7;
    chordoffset[2][3] = 10;
    strcpy(chord[3], Translate(371));
    chordoffset[3][1] = 3;
    chordoffset[3][2] = 7;
    chordoffset[3][3] = 10;
    strcpy(chord[4], Translate(372));
    chordoffset[4][1] = 4;
    chordoffset[4][2] = 7;
    chordoffset[4][3] = 11;
    strcpy(chord[5], Translate(373));
    chordoffset[5][1] = 4;
    chordoffset[5][2] = 9;
    strcpy(chord[6], Translate(374));
    chordoffset[6][1] = 3;
    chordoffset[6][2] = 9;
    strcpy(chord[7], Translate(375));
    chordoffset[7][1] = 4;
    chordoffset[7][2] = 8;
    strcpy(chord[8], Translate(376));
    chordoffset[8][1] = 3;
    chordoffset[8][2] = 6;
    chordoffset[8][3] = 9;
    strcpy(chord[9], Translate(377));
    chordoffset[9][1] = 5;
    chordoffset[9][2] = 7;
    strcpy(chord[10], Translate(378));
    chordoffset[10][1] = 2;
    chordoffset[10][2] = 7;
    strcpy(chord[11], Translate(382));
    chordoffset[11][1] = 3;
    chordoffset[11][2] = 6;
    chordoffset[11][3] = 14;
    strcpy(chord[12], Translate(379));
    chordoffset[12][1] = 4;
    chordoffset[12][2] = 7;
    chordoffset[12][3] = 10;
    chordoffset[12][4] = 14;
    strcpy(chord[13], Translate(380));
    chordoffset[13][1] = 3;
    chordoffset[13][2] = 7;
    chordoffset[13][3] = 10;
    chordoffset[13][4] = 14;
    strcpy(chord[14], Translate(381));
    chordoffset[14][1] = 4;
    chordoffset[14][2] = 7;
    chordoffset[14][3] = 10;
    chordoffset[14][4] = 14;
    chordoffset[14][5] = 17;

    over_chord = -1;
    selected_chord = 0;
    selected_style = 1;
    selected_timing = 16;
    chord_list_offset_incr = 0;
    chord_list_offset = 0;
    chord_top_of_list = 0;
    chord_stop_scroll_down = 0;

    update_pointer_pos(jumpto->x + (jumpto->w / 2), jumpto->y + (jumpto->h / 2));
    autochordoldmode = gamemode;
    gamemode = auto_chord_loop;
}
