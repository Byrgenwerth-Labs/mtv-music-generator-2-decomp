// rifflib.c -- The library screen of riffs and samples: its folders and list, previewing an entry,
// choosing and loading, and reading a single riff or sample file.

#include "common.h"

int SCROLL_SPEED = 2;
int last_riff_lib[8] = { 1, 1, 1, 1, 1, 1, 1, 1 };
int last_sample_lib[8] = { 1, 1, 1, 1, 1, 1, 1, 1 };
int last_riff_slib[8] = { 1, 1, 1, 1, 1, 1, 1, 1 };
int last_sample_slib[8] = { 1, 1, 1, 1, 1, 1, 1, 1 };
int last_riff_top[8] = { 0 };
int last_sample_top[8] = { 0 };
int sub_library[8] = { 1, 1, 1, 1, 1, 1, 1, 1 };
int sub_sub_library[8] = { 1, 1, 1, 1, 1, 1, 1, 1 };
int selected_item[8] = { -1, -1, -1, -1, -1, -1, -1, -1 };
CELL *last_cell = NULL;
int preview_nr = -1;
int replace_position = -1;
int scroll_speed = 5;
int last_riff_nr = -1;
MENU *librarymenu = NULL;
void (*oldmode)() = NULL;
int the_library;
int the_sample_type;
FONTINFO *thefont;
LIST list[8];
int lastx[8];
int lasty[8];
char library_title[8][80];
int library_offset[8];
int library_offset_incr[8];
int stop_scroll_down2[8];
int last_drawn[8];
int top_of_library[8];
int num_to_load;
int jup;
int jupdelay[8];
int jdown;
int jdowndelay[8];
int jleft;
int jleftdelay[8];
int jright;
int jrightdelay[8];
int mode[8];
int orig_library_posx;
int orig_library_posy;
int numNames;
DIRECTORYINFO names;
DIRECTORYINFO names2;
DIRECTORYINFO names3;
DIRECTORYINFO dir[8];
int fonth;
int yoffset;
int libx;
int liby;
char last_demo_riff[256];
char sample_was_loaded[100];

/*
================
LoadJAM

Sets the jam file name of one instance to the selected entry, with the chosen sample rate in its path.
================
*/
void LoadJAM(int instance)
{
    int rate;
    char path[255];
    char file[255];
    char full_filename[255];
    DIRECTORYINFO getselected;

    memcpy(&getselected, &list[instance].sub_list[sub_library[instance] - 1].sub_sub_list[sub_sub_library[instance]
            - 1].dir, sizeof(getselected));
    DirectoryGetPath(&getselected, path);

    DirectoryItem(&getselected, selected_item[instance], file);
    sprintf(full_filename, "%s%s", path, file);

    if (mode[instance] == 1) {
        rate = list[instance].sub_list[sub_library[instance] - 1].sub_sub_list[sub_sub_library[instance]
                - 1].item[selected_item[instance]].speed;
        // the two characters at 8 are the rate folder of "samples/44/..."
        if (rate == 11) {
            full_filename[8] = '1';
            full_filename[9] = '1';
        } else if (rate == 22) {
            full_filename[8] = '2';
            full_filename[9] = '2';
        } else if (rate == 44) {
            full_filename[8] = '4';
            full_filename[9] = '4';
        }
    }
    strcpy(filename[instance], full_filename);
}

/*
================
remove_previous_demo_sample

Stops the sample that is being previewed and deletes it.
================
*/
void remove_previous_demo_sample(void)
{
    if (preview_nr == -1) {
        return;
    }

    SS_stop_preview_sample();

    SS_delete_sample(preview_nr);
    instrument[preview_nr].inst_nr = -1;
    preview_nr = -1;
}

/*
================
remove_previous_demo_riff

Removes the riff that was previewed, with the samples that were loaded for it.
================
*/
void remove_previous_demo_riff(void)
{
    int i;

    if (last_riff_nr == -1) {
        return;
    }

    SS_stop_song();

    // the preview put the riff at the end of the palette
    for (i = 999; i > 0; i--) {
        if (!riff_palette->track_column->riff[i]) {
            continue;
        }
        delete_riff(riff_palette, riff_palette->track_column, i, 0, 0);
        break;
    }

    for (i = 0; i < 100; i++) {
        if (instrument[i].inst_nr != -1 && sample_was_loaded[i] == '\0') {
            SS_delete_sample(i);
            instrument[i].inst_nr = -1;
        }
    }
}

/*
================
Library_Icon

A folder button of the library: shows the first sub-library of that folder.
================
*/
void Library_Icon(void)
{
    if (list[0].sub_list_count <= 0) {
        return;
    }
    if (!librarymenu) {
        return;
    }
    if (!librarymenu->Present_cell) {
        return;
    }
    if ((int) librarymenu->Present_cell->dataptr2 < 100) {
        return;
    }
    SoundFXPlay(15);

    sub_library[0] = (int) librarymenu->Present_cell->dataptr2 - 99;

    if (sub_library[0] <= 0) {
        sub_library[0] = 1;
    }
    sub_sub_library[0] = 1;
    Change_Sub_Library(0);
}

/*
================
Library_Ok

Loads all the ticked entries with a progress bar and leaves the library.
================
*/
void Library_Ok(void)
{
    int sl;
    int ssl;
    int i;
    int slen;
    int rate;
    int num_loaded;
    int error;
    int error_found;
    char path[255];
    char file[255];
    char full_filename[255];
    char name[255];
    DIRECTORYINFO getselected;

    paddata.OFFJOYRb = 0;

    remove_previous_demo_riff();
    remove_previous_demo_sample();
    clear_undo_buffers(1, 1);

    SoundFXPlay(16);

    error_found = 0;
    if (num_to_load > 0) {
        kill_message();
        show_message(Translate(276), 0, 0, -1, -1, NULL, NULL);
        LibraryLoadProgress(0);

        num_loaded = 0;
        for (sl = 0; sl < list[0].sub_list_count; sl++) {
            for (ssl = 0; ssl < list[0].sub_list[sl].sub_sub_list_count; ssl++) {
                memcpy(&getselected, &list[0].sub_list[sl].sub_sub_list[ssl].dir, sizeof(getselected));
                DirectoryGetPath(&getselected, path);

                for (i = 0; i < list[0].sub_list[sl].sub_sub_list[ssl].item_count; i++) {
                    if (list[0].sub_list[sl].sub_sub_list[ssl].item[i].selected == 0) {
                        continue;
                    }

                    DirectoryItem(&getselected, i, file);
                    sprintf(full_filename, "%s%s", path, file);
                    rate = list[0].sub_list[sl].sub_sub_list[ssl].item[i].speed;
                    memcpy(name, file, 30);
                    slen = strlen(name);
                    if (slen >= 4 && name[slen - 4] == '.') {
                        name[slen - 4] = '\0';
                    }

                    if (mode[0] == 1) {
                        if (rate == 11) {
                            full_filename[8] = '1';
                            full_filename[9] = '1';
                        } else if (rate == 22) {
                            full_filename[8] = '2';
                            full_filename[9] = '2';
                        } else if (rate == 44) {
                            full_filename[8] = '4';
                            full_filename[9] = '4';
                        }
                    }

                    if (!WadPositionFile(full_filename)) {
                        continue;
                    }

                    num_loaded++;
                    LibraryLoadProgress(num_loaded * 100 / num_to_load);

                    if (mode[0] == 1) {
                        error = SS_load_sample(full_filename, 0, 0);
                    } else if (mode[0] == 0) {
                        error = SS_load_library_riff(full_filename, 1);
                    }

                    if (error <= 0) {
                        error_found = 1;
                    }
                }
            }
        }
        LibraryLoadProgress(100);
        kill_message();

        if (error_found) {
            if (mode[0] == 1) {
                show_message(Translate(237), 1, 0, -1, -1, NULL, NULL);
            } else {
                show_message(Translate(236), 1, 0, -1, -1, NULL, NULL);
            }
            if (riffmenu) {
                riffmenu->focus = 0;
            }
        }
    }
    Free_Library(0);
    replace_position = -1;
    gamemode = oldmode;

    if (error_found == 0) {
        update_pointer_pos(orig_library_posx, orig_library_posy);
    }
    SS_mute_track(0, rhythm_track->track_column->mute);
}

/*
================
Library_Canc_Confirmed

Leaves the library without loading anything.
================
*/
void Library_Canc_Confirmed(void)
{
    remove_previous_demo_riff();
    remove_previous_demo_sample();

    Free_Library(0);
    replace_position = -1;
    gamemode = oldmode;

    update_pointer_pos(orig_library_posx, orig_library_posy);
    SS_mute_track(0, rhythm_track->track_column->mute);
}

/*
================
Library_Canc_Abandoned

The player chose not to leave: gives the menu its focus back.
================
*/
void Library_Canc_Abandoned(void)
{
    librarymenu->focus = 1;
}

/*
================
Library_Canc

Menu button: leaves the library, after asking if something is ticked.
================
*/
void Library_Canc(void)
{
    SoundFXPlay(17);

    if (num_to_load > 0) {
        librarymenu->focus = 0;
        show_message(Translate(388), 1, 1, -1, -1, Library_Canc_Abandoned, Library_Canc_Confirmed);
        return;
    }
    Library_Canc_Confirmed();
}

/*
================
library_set_active

Gives the library's menu its focus back after a message.
================
*/
void library_set_active(void)
{
    librarymenu->focus = 1;
}

/*
================
Library_Demo

Plays the selected entry: a sample at the given rate (11, 22 or 44 kHz), or a riff.
================
*/
void Library_Demo(int instance, int rate)
{
    char path[255];
    char file[255];
    char full_filename[256];
    DIRECTORYINFO getselected;
    int i;

    list[instance].sub_list[sub_library[instance] - 1].sub_sub_list[sub_sub_library[instance]
            - 1].item[selected_item[instance]].speed = rate;

    memcpy(&getselected, &list[instance].sub_list[sub_library[instance] - 1].sub_sub_list[sub_sub_library[instance]
            - 1].dir, sizeof(getselected));
    DirectoryGetPath(&getselected, path);
    DirectoryItem(&getselected, selected_item[instance], file);
    sprintf(full_filename, "%s%s", path, file);

    if (mode[instance] == 1) {
        if (rate == 11) {
            full_filename[8] = '1';
            full_filename[9] = '1';
        } else if (rate == 22) {
            full_filename[8] = '2';
            full_filename[9] = '2';
        } else if (rate == 44) {
            full_filename[8] = '4';
            full_filename[9] = '4';
        }
    }

    if (!WadPositionFile(full_filename)) {
        return;
    }

    if (mode[instance] == 1) {
        remove_previous_demo_sample();

        preview_nr = -1;
        for (i = 1; i < 99; i++) {
            if (instrument[i].inst_nr == -1) {
                preview_nr = i;
                break;
            }
        }

        if (preview_nr > 0) {
            if (SS_comms_load_vag(full_filename, preview_nr, 0) != -1) {
                if (rate == 44) {
                    SS_play_preview_sample(preview_nr, 60);
                } else if (rate == 22) {
                    SS_play_preview_sample(preview_nr, 48);
                } else if (rate == 11) {
                    SS_play_preview_sample(preview_nr, 36);
                }
            } else {
                librarymenu->focus = 0;
                show_message(Translate(237), 1, 0, -1, -1, NULL, library_set_active);
                printf("### can't demo sample as there is no SPU ram left\n");
                preview_nr = -1;
            }
        }
        return;
    }

    if (mode[instance] == 0) {
        SS_stop_song();
        if (strcmp(full_filename, last_demo_riff)) {
            remove_previous_demo_riff();

            for (i = 0; i < 100; i++) {
                sample_was_loaded[i] = instrument[i].inst_nr != -1;
            }

            last_riff_nr = SS_load_library_riff(full_filename, 0);

            if (last_riff_nr > 0) {
                strcpy(last_demo_riff, full_filename);
            } else {
                last_riff_nr = -1;
            }
        }
        if (last_riff_nr > 0) {
            SS_play_riff(last_riff_nr);
        } else {
            librarymenu->focus = 0;
            show_message(Translate(236), 1, 0, -1, -1, NULL, library_set_active);
        }
    }
}

/*
================
Draw_Library_Icons

Draws one button of the library and, under the pointer, sets its hint.
================
*/
void Draw_Library_Icons(MENU *menu, CELL *cell)
{
    int i;

    i = (int) cell->dataptr1;
    if (i) {
        TexturedSpritePacket(FontTex, cell->x << 4, cell->y << 4, vitems[i].w << 4, vitems[i].h << 4, 128, 128, 128,
                vitems[i].x << 4, vitems[i].y << 4, (vitems[i].x + vitems[i].w) << 4, (vitems[i].y + vitems[i].h) << 4,
                250);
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
    if (menu->focus == 0) {
        return;
    }
    if ((int) cell->dataptr2 >= 100) {
        DirectoryItem(&names, (int) cell->dataptr2 - 100, the_hint[0]);
        if (!strcasecmp(the_hint[0], "BRA")) {
            strcpy(the_hint[0], "BRA");
        }
        if (!strcasecmp(the_hint[0], "SHOW U DUB")) {
            strcpy(the_hint[0], "Show You Dub");
        }
        if (!strcasecmp(the_hint[0], "RED MELON PROJECT")) {
            strcpy(the_hint[0], "Tony Hewitt");
        }
        if (!strcasecmp(the_hint[0], "FLEX")) {
            strcpy(the_hint[0], "Funkmaster Flex");
        }
    }
    if (cell->action == category_left) {
        sprintf(the_hint[0], Translate(312));
    }
    if (cell->action == category_right) {
        sprintf(the_hint[0], Translate(312));
    }
    if (cell->action == Library_Canc) {
        sprintf(the_hint[0], Translate(41));
    }
    if (cell->action == Library_Ok) {
        sprintf(the_hint[0], Translate(43));
    }
}

/*
================
Draw_Library_List

Draws the list of one library instance with its title and scroll bar, and finds the entry under the pointer.
With fromjam set it is the smaller list of the jam mode.
================
*/
void Draw_Library_List(int instance, PADDATA *thepad, int x0, int y0, int x1, int y1, int fromjam)
{
    int thisy;
    int xoffset;
    int slen;
    int i;
    int j;
    int zoffset;
    int docopy;
    int wherey;
    int library_scroll_b;
    int library_scroll_t;
    int sb_l;
    int sb_t;
    int sb_r;
    int sb_b;
    int dc;
    int nr;
    int ng;
    int nb;
    int hr;
    int hg;
    int hb;
    int toobig;
    int lastspace;
    char s[80];
    char t[80];
    char tmp[80];

    library_offset[instance] += library_offset_incr[instance];

    if (library_offset_incr[instance] < 0 && abs(library_offset[instance]) >= thefont->char_info->h / 2) {
        top_of_library[instance]++;
        if (paddata.PADLdown == 0 || fromjam) {
            library_offset_incr[instance] = 0;
        }
        if (stop_scroll_down2[instance]) {
            library_offset_incr[instance] = 0;
        }
        library_offset[instance] = 0;
    }

    if (library_offset_incr[instance] > 0 && library_offset[instance] >= 0) {
        if (paddata.PADLup == 0 || fromjam || top_of_library[instance] == 0) {
            library_offset_incr[instance] = 0;
            library_offset[instance] = 0;
        } else {
            top_of_library[instance]--;
            library_offset[instance] = -(thefont->char_info->h / 2);
            library_offset_incr[instance] = SCROLL_SPEED;
        }
    }

    zoffset = 0;
    if (fromjam) {
        zoffset = 1900;
    }

    if (mode[instance] == 0) {
        last_riff_top[instance] = top_of_library[instance];
    } else if (mode[instance] == 1) {
        last_sample_top[instance] = top_of_library[instance];
    }

    // the title is the folder's path, without its first part ("riffs" or "samples/44")
    if (fromjam == 0) {
        if (mode[instance] == 0) {
            i = 5;
        } else if (mode[instance] == 1) {
            i = 10;
        } else {
            i = 0;
        }
        j = 0;
        s[0] = '\0';

        while (i < strlen(library_title[instance])) {
            if (!strncasecmp(library_title[instance] + i, "/GUITAR/GUITAR", 14)) {
                i += 7;
            }

            if (!strncasecmp(library_title[instance] + i, "/BRA/", 5)) {
                library_title[instance][i + 1] = 'B';
                library_title[instance][i + 2] = 'R';
                library_title[instance][i + 3] = 'A';
            }

            if (!strncasecmp(library_title[instance] + i, "/RED MELON PROJECT/", 19)) {
                i += 18;
                strcpy(s + j, " Tony Hewitt");
                j += 12;
            }

            if (!strncasecmp(library_title[instance] + i, "/SHOW U DUB/", 12)) {
                i += 11;
                strcpy(s + j, " Show You Dub");
                j += 13;
            }

            if (!strncasecmp(library_title[instance] + i, "/FLEX/", 6)) {
                i += 5;
                strcpy(s + j, " Funkmaster Flex");
                j += 16;
            }

            if (!strncasecmp(library_title[instance] + i, "/DUMMY/", 6)) {
                i += 6;
            }

            if (!strncasecmp(library_title[instance] + i, "/RHYTHM/", 8)) {
                sprintf(s + j, "%s:", Translate(12));
                i += 7;
                j += strlen(Translate(12)) + 1;
            } else if (!strncasecmp(library_title[instance] + i, "/BASS/", 6)) {
                sprintf(s + j, "%s:", Translate(11));
                i += 5;
                j += strlen(Translate(11)) + 1;
            } else if (!strncasecmp(library_title[instance] + i, "/MELODY/", 8)) {
                sprintf(s + j, "%s:", Translate(13));
                i += 7;
                j += strlen(Translate(13)) + 1;
            } else if (!strncasecmp(library_title[instance] + i, "/VOCALS/", 8)) {
                sprintf(s + j, "%s:", Translate(14));
                i += 7;
                j += strlen(Translate(14)) + 1;
            } else {
                s[j] = library_title[instance][i];

                if (s[j] == '/') {
                    s[j] = ' ';
                }

                i++;
                j++;
            }
        }
        s[j] = '\0';
    } else {
        if (mode[instance] == 0) {
            i = 6;
        } else if (mode[instance] == 1) {
            i = 11;
        } else {
            i = 0;
        }
        docopy = 0;
        j = 0;
        s[0] = '\0';
        while (i < strlen(library_title[instance])) {
            if (library_title[instance][i] == '\0') {
                break;
            }
            if (!strncasecmp(library_title[instance] + i, "/DUMMY/", 6)) {
                break;
            } else if (library_title[instance][i] == '/') {
                if (docopy == 0) {
                    docopy = 1;
                } else {
                    s[j++] = ' ';
                }
            } else if (docopy) {
                s[j++] = library_title[instance][i];
            }
            i++;
        }
        s[j] = '\0';
        if (j > 0 && s[j - 1] == ' ') {
            s[j - 1] = '\0';
        }
        toobig = 0;
        if (FontWidth(thefont, s, 1.0f, 0) > x1 - x0 - 34) {
            toobig = 1;
        }
        if (toobig) {
            lastspace = 0;
            for (j = strlen(s) - 1; j >= 0; j--) {
                if (s[j] == ' ') {
                    lastspace = j;
                    break;
                }
            }
            if (lastspace > 0) {
                strcpy(t, s + lastspace);
                strcpy(s, t);
            }
        }

        if (!strncasecmp(s, "BRA", 3)) {
            s[0] = 'B';
            s[1] = 'R';
            s[2] = 'A';
        }
    }

    if (fromjam == 0) {
        yoffset = liby - y0 + 12;
    } else {
        yoffset = 0;
        y0 += fonth;
    }

    FontColour(thefont, 128, 128, 128);
    RectPacketShaded(x0 << 4, (y0 - fonth) << 4, x1 << 4, y0 << 4, zoffset + 20, 0, 0, 0, 0, 0, 0, 127, 127);
    if (list[instance].sub_list[sub_library[instance] - 1].sub_sub_list_count == 0) {
        FontCentre(thefont, Translate(42), x0, x1, y0 - fonth - 2, zoffset + 50, 1.0f, 0);
    } else {
        FontCentre(thefont, s, x0, x1, y0 - fonth - 2, zoffset + 50, 1.0f, 0);

        TexturedSpritePacket(FontTex, (x0 + 2) << 4, (y0 - fonth + 2) << 4, 192, 96, 255, 255, 0, vitems[156].x << 4,
                vitems[156].y << 4, (vitems[156].x + vitems[156].w) << 4, (vitems[156].y + vitems[156].h) << 4,
                zoffset + 50);
        TexturedSpritePacket(FontTex, (x1 - 17) << 4, (y0 - fonth + 2) << 4, 192, 96, 255, 255, 0,
                (vitems[156].x + vitems[156].w) << 4, vitems[156].y << 4, vitems[156].x << 4,
                (vitems[156].y + vitems[156].h) << 4, zoffset + 50);

        SetScissor(x0, y0 + yoffset, x1, y1);

        sb_t = y0 + yoffset;
        sb_l = x1 - 10;
        if (fromjam) {
            sb_l = x1 - 6;
        }
        sb_r = x1;
        sb_b = y1;
        if (fromjam == 0 && currSkin == 5) {
            sb_b = y1 - 20;
        }
        if (DirectoryCount(&dir[instance]) > 0) {
            RectPacketShaded(sb_l << 4, sb_t << 4, sb_r << 4, sb_b << 4, zoffset + 20, 0, 0, 0, 0, 0, 0, 63, 63);
            dc = DirectoryCount(&dir[instance]) - 1;
            if (dc <= 0) {
                library_scroll_t = 0;
                library_scroll_b = sb_b - sb_t;
            } else {
                library_scroll_t = top_of_library[instance] * (sb_b - sb_t) / dc;
                library_scroll_b = last_drawn[instance] * (sb_b - sb_t) / dc;
            }
            RectPacketShaded(sb_l << 4, (sb_t + library_scroll_t) << 4, sb_r << 4, (sb_t + library_scroll_b) << 4,
                    zoffset + 20, 0, 150, 0, 0, 150, 0, 127, 127);
        }

        if (fromjam == 0) {
            selected_item[instance] = -1;
        }
        stop_scroll_down2[instance] = 0;
        last_drawn[instance] = 0;
        i = 0;
        while (1) {
            thisy = y0 + yoffset - 2 + i * fonth + library_offset[instance];
            if (thisy >= y1) {
                break;
            }

            if (i + top_of_library[instance] >= DirectoryCount(&dir[instance])) {
                stop_scroll_down2[instance] = 1;
                break;
            }
            wherey = y0 + yoffset - 2 + i * fonth + fonth + library_offset[instance];
            if (wherey <= y1) {
                last_drawn[instance] = i + top_of_library[instance];
            }

            nr = 128;
            ng = 128;
            nb = 128;
            hr = 200;
            hg = 200;
            hb = 0;
            if (currSkin == 1) {
                nr = 0;
                ng = 0;
                nb = 0;
            }
            if (currSkin == 0) {
                nr = 0;
                ng = 0;
                nb = 0;
            }
            if (currSkin == 9) {
                nr = 0;
                ng = 0;
                nb = 0;
                hr = 0;
                hg = 0;
                hb = 100;
            }
            if (currSkin == 5) {
                nr = 0;
                ng = 0;
                nb = 0;
                hr = 150;
                hg = 0;
                hb = 0;
            }

            if (fromjam == 0 && y0 + yoffset - 2 + i * fonth < pointer.posy
                    && y0 + yoffset - 2 + (i + 1) * fonth >= pointer.posy && x0 <= pointer.posx && sb_l >= pointer.posx
                    && message.message_up == 0) {
                RectPacketShaded(x0 << 4, (-library_offset[instance] + y0 + yoffset + i * fonth
                        + library_offset[instance] + 1) << 4, sb_l << 4, (-library_offset[instance] + y0 + yoffset
                        + (i + 1) * fonth + library_offset[instance]) << 4, zoffset + 22, 0, 0, 0, 0, 0, 0, 63, 63);
                LinePacketShaded(x0 << 4, (-library_offset[instance] + y0 + yoffset + i * fonth
                        + library_offset[instance]) << 4, sb_l << 4, (-library_offset[instance] + y0 + yoffset
                        + i * fonth + library_offset[instance]) << 4, zoffset + 22, 0, 150, 0, 0, 150, 0, 79, 79);
                LinePacketShaded(x0 << 4, (-library_offset[instance] + y0 + yoffset + (i + 1) * fonth
                        + library_offset[instance]) << 4, sb_l << 4, (-library_offset[instance] + y0 + yoffset
                        + (i + 1) * fonth + library_offset[instance]) << 4, zoffset + 22, 0, 150, 0, 0, 150, 0, 79, 79);
                selected_item[instance] = i + top_of_library[instance];

                if (library_offset[instance] == 0 && x0 + 66 < pointer.posx) {
                    check_gravity_against_pointer(pointer.posx,
                            library_offset[instance] + y0 + yoffset + i * fonth + library_offset[instance], 0, 12);
                }
            } else if (fromjam && selected_item[instance] == i + top_of_library[instance]) {
                RectPacketShaded(x0 << 4, (y0 + yoffset + i * fonth + library_offset[instance] + 1) << 4, sb_l << 4,
                        (y0 + yoffset + (i + 1) * fonth + library_offset[instance]) << 4, zoffset + 20, 0, 0, 0, 0, 0,
                        0, 63, 63);
            }

            xoffset = 9;
            if (fromjam == 0 && mode[instance] == 1) {
                FontColour(thefont, nr, ng, nb);
                if (list[instance].sub_list[sub_library[instance] - 1].sub_sub_list[sub_sub_library[instance]
                        - 1].item[i + top_of_library[instance]].speed == 11) {
                    FontColour(thefont, hr, hg, hb);
                }
                FontCentre(thefont, "11", x0, x0 + 22, thisy, zoffset + 23, 1.0f, 0);

                FontColour(thefont, nr, ng, nb);
                if (list[instance].sub_list[sub_library[instance] - 1].sub_sub_list[sub_sub_library[instance]
                        - 1].item[i + top_of_library[instance]].speed == 22) {
                    FontColour(thefont, hr, hg, hb);
                }
                FontCentre(thefont, "22", x0 + 22, x0 + 44, thisy, zoffset + 23, 1.0f, 0);

                FontColour(thefont, nr, ng, nb);
                if (list[instance].sub_list[sub_library[instance] - 1].sub_sub_list[sub_sub_library[instance]
                        - 1].item[i + top_of_library[instance]].speed == 44) {
                    FontColour(thefont, hr, hg, hb);
                }
                FontCentre(thefont, "44", x0 + 44, x0 + 66, thisy, zoffset + 23, 1.0f, 0);

                xoffset = 75;
            } else if (fromjam == 0 && mode[instance] == 0) {
                FontColour(thefont, nr, ng, nb);
                FontCentre(thefont, Translate(157), x0, x0 + 66, thisy, zoffset + 23, 1.0f, 0);
                xoffset = 75;
            }

            DirectoryItem(&dir[instance], i + top_of_library[instance], s);
            slen = strlen(s);
            if (slen >= 4 && s[slen - 4] == '.') {
                s[slen - 4] = '\0';
            }
            if (fromjam == 0) {
                FontColour(thefont, nr, ng, nb);
                if (list[instance].sub_list[sub_library[instance] - 1].sub_sub_list[sub_sub_library[instance]
                        - 1].item[i + top_of_library[instance]].selected) {
                    FontColour(thefont, hr, hg, hb);
                }
                if (!strcasecmp(s, "squwak")) {
                    strcpy(s, "squawk");
                }
                FontDraw(thefont, s, x0 + xoffset, thisy, zoffset + 23, 1.0f, 0);
            } else {
                if (!strcasecmp(s, "monkey business 1")) {
                    strcpy(s, "monkey business1");
                } else if (!strcasecmp(s, "monkey business 2")) {
                    strcpy(s, "monkey business2");
                } else if (!strcasecmp(s, "compresseddrumloop")) {
                    strcpy(s, "compressed drum");
                } else if (!strcasecmp(s, "percussivefx - part1")) {
                    strcpy(s, "percussivefx 1");
                } else if (!strcasecmp(s, "percussivefx - part2")) {
                    strcpy(s, "percussivefx 2");
                } else if (!strcasecmp(s, "percussivefx - part3")) {
                    strcpy(s, "percussivefx 3");
                } else if (!strcasecmp(s, "now were cooking 1")) {
                    strcpy(s, "now cooking 1");
                } else if (!strcasecmp(s, "now were cooking 2")) {
                    strcpy(s, "now cooking 2");
                } else if (!strcasecmp(s, "now were cooking 3")) {
                    strcpy(s, "now cooking 3");
                } else if (!strcasecmp(s, "now were cooking 4")) {
                    strcpy(s, "now cooking 4");
                } else if (!strcasecmp(s, "now were cooking 5")) {
                    strcpy(s, "now cooking 5");
                } else if (!strcasecmp(s, "now were cooking 6")) {
                    strcpy(s, "now cooking 6");
                } else if (!strcasecmp(s, "now were cooking 7")) {
                    strcpy(s, "now cooking 7");
                } else if (!strcasecmp(s, "cheeky monday")) {
                    strcpy(s, "cheeky mon");
                } else if (!strcasecmp(s, "cheeky tuesday")) {
                    strcpy(s, "cheeky tue");
                } else if (!strcasecmp(s, "cheeky wednesday")) {
                    strcpy(s, "cheeky wed");
                } else if (!strcasecmp(s, "cheeky thursday")) {
                    strcpy(s, "cheeky thurs");
                } else if (!strcasecmp(s, "cheeky friday")) {
                    strcpy(s, "cheeky fri");
                } else if (!strcasecmp(s, "cheeky saturday")) {
                    strcpy(s, "cheeky sat");
                } else if (!strcasecmp(s, "cheeky sunday")) {
                    strcpy(s, "cheeky sun");
                } else if (!strcasecmp(s, "wemakethingshappen")) {
                    strcpy(s, "wemakethings");
                } else if (!strcasecmp(s, "sunny day nowhere")) {
                    strcpy(s, "sunny nowhere");
                } else if (!strcasecmp(s, "everybody scream")) {
                    strcpy(s, "every scream");
                } else if (!strcasecmp(s, "never moved earth")) {
                    strcpy(s, "never moved e");
                } else if (!strcasecmp(s, "squwak")) {
                    strcpy(s, "squawk");
                } else if (!strncasecmp(s, "backingvox-", 11)) {
                    strcpy(tmp, s + 7);
                    strcpy(s + 1, tmp);
                } else if (!strncasecmp(s, "sunnyday guess", 14)) {
                    strcpy(tmp, s + 8);
                    strcpy(s + 5, tmp);
                }
                FontColour(thefont, 0, 0, 0);
                FontCentre(thefont, s, x0, x1, thisy, zoffset + 23, 1.0f, 0);
            }

            i++;
        }
    }
}

/*
================
Change_Sub_Library

Shows the current sub-sub-library from its top and remembers it for the next visit.
================
*/
void Change_Sub_Library(int instance)
{
    if (list[instance].sub_list[sub_library[instance] - 1].sub_sub_list_count == 0) {
        return;
    }

    memcpy(&dir[instance], &list[instance].sub_list[sub_library[instance] - 1].sub_sub_list[sub_sub_library[instance]
            - 1].dir, sizeof(dir[instance]));
    selected_item[instance] = -1;
    library_offset[instance] = 0;
    library_offset_incr[instance] = 0;
    top_of_library[instance] = 0;
    stop_scroll_down2[instance] = 0;
    DirectoryGetPath(&dir[instance], library_title[instance]);

    if (mode[instance] == 0) {
        last_riff_lib[instance] = sub_library[instance];
        last_riff_slib[instance] = sub_sub_library[instance];
    } else if (mode[instance] == 1) {
        last_sample_lib[instance] = sub_library[instance];
        last_sample_slib[instance] = sub_sub_library[instance];
    }
}

/*
================
Move_Sub_Library

Goes to the previous (left) or next sub-sub-library, across sub-libraries and round at the ends.
================
*/
void Move_Sub_Library(int instance, int left)
{
    if (left && sub_sub_library[instance] > 1) {
        sub_sub_library[instance]--;
        Change_Sub_Library(instance);
    } else if (left && sub_sub_library[instance] == 1 && sub_library[instance] > 1) {
        sub_library[instance]--;
        sub_sub_library[instance] = list[instance].sub_list[sub_library[instance] - 1].sub_sub_list_count;
        Change_Sub_Library(instance);
    } else if (left) {
        sub_library[instance] = list[instance].sub_list_count;
        sub_sub_library[instance] = list[instance].sub_list[sub_library[instance] - 1].sub_sub_list_count;
        Change_Sub_Library(instance);
    } else if (!left && sub_sub_library[instance] < list[instance].sub_list[sub_library[instance]
            - 1].sub_sub_list_count) {
        sub_sub_library[instance]++;
        Change_Sub_Library(instance);
    } else if (!left && sub_sub_library[instance] == list[instance].sub_list[sub_library[instance]
            - 1].sub_sub_list_count && sub_library[instance] < list[instance].sub_list_count) {
        sub_library[instance]++;
        sub_sub_library[instance] = 1;
        Change_Sub_Library(instance);
    } else if (!left) {
        sub_library[instance] = 1;
        sub_sub_library[instance] = 1;
        Change_Sub_Library(instance);
    }
}

/*
================
category_left

Menu button: the previous sub-sub-library.
================
*/
void category_left(void)
{
    SoundFXPlay(15);
    Move_Sub_Library(0, 1);
}

/*
================
category_right

Menu button: the next sub-sub-library.
================
*/
void category_right(void)
{
    SoundFXPlay(15);
    Move_Sub_Library(0, 0);
}

/*
================
highlight_folder

Sets the graphic of the folder buttons: the one of the shown folder gets the colour of the library's kind.
================
*/
void highlight_folder(void)
{
    int i;
    int lookfor;
    CELL *the_cell;

    if (!last_cell) {
        return;
    }
    i = 0;
    the_cell = librarymenu->cell;
    while (the_cell) {
        if (i == sub_library[0] - 1) {
            lookfor = the_library;
            if (the_library == 999) {
                lookfor = the_sample_type;
            }
            switch (lookfor) {
            case 0:
                the_cell->dataptr1 = (void *) 65;
                break;
            case 1:
                the_cell->dataptr1 = (void *) 63;
                break;
            case 2:
                the_cell->dataptr1 = (void *) 64;
                break;
            case 3:
                the_cell->dataptr1 = (void *) 67;
                break;
            }
        } else {
            the_cell->dataptr1 = (void *) 66;
        }
        if (the_cell == last_cell) {
            break;
        }
        the_cell = the_cell->nextcell;
        i++;
    }
}

/*
================
process_library

One frame of a library list. The full screen (fromjam 0) is worked with the pointer, the jam mode's list
with a stick. Returns 1 when the jam list has chosen an entry and is closed.
================
*/
int process_library(int instance, PADDATA *thepad, int leftstick, int x0, int y0, int x1, int y1, int fromjam)
{
    int thisx;
    int thisy;
    int thisb;
    int origy1;

    if (fromjam == 0) {
        Draw_Screen();
        pad_icons(TRACK_LEFT, TRACK_TOP, TRACK_WIDTH);
        if (liby > TRACK_TOP) {
            pad_icons(TRACK_LEFT, liby, TRACK_WIDTH);
        }
        Draw_Library_List(instance, thepad, x0, y0, x1, y1, fromjam);
        Draw_Track_Border();
        update_pointer();

        if (message.message_up == 0) {
            librarymenu->focus = 0;
            if (library_offset[instance] == 0) {
                librarymenu->focus = 1;
            }
            highlight_folder();
            process_menu(librarymenu, 1, &paddata);

            if (thepad->PADLup) {
                SCROLL_SPEED = thepad->PADLup / 50 + 1;
            } else if (thepad->PADLdown) {
                SCROLL_SPEED = thepad->PADLdown / 50 + 1;
            }
            if (thepad->ONPADLup && top_of_library[instance] > 0) {
                top_of_library[instance]--;
                library_offset[instance] = -(thefont->char_info->h / 2);
                library_offset_incr[instance] = SCROLL_SPEED;
            }
            if (thepad->PADLup && top_of_library[instance] > 0) {
                library_offset_incr[instance] = SCROLL_SPEED;
            } else if (thepad->PADLdown && stop_scroll_down2[instance] == 0) {
                library_offset_incr[instance] = -SCROLL_SPEED;
            }

            if (thepad->ONPADLleft) {
                SoundFXPlay(15);
                Move_Sub_Library(instance, 1);
            } else if (thepad->ONPADLright) {
                SoundFXPlay(15);
                Move_Sub_Library(instance, 0);
            }

            if (selected_item[instance] >= 0 && x0 <= pointer.posx && x1 >= pointer.posx) {
                if (mode[instance] == 1) {
                    if (library_offset[instance] == 0) {
                        check_gravity_against_pointer(x0,
                                y0 + yoffset + (selected_item[instance] - top_of_library[instance]) * fonth
                                + library_offset[instance], 22, 12);
                        check_gravity_against_pointer(x0 + 22,
                                y0 + yoffset + (selected_item[instance] - top_of_library[instance]) * fonth
                                + library_offset[instance], 22, 12);
                        check_gravity_against_pointer(x0 + 44,
                                y0 + yoffset + (selected_item[instance] - top_of_library[instance]) * fonth
                                + library_offset[instance], 22, 12);
                    }
                    if (x0 + 22 > pointer.posx) {
                        sprintf(the_hint[0], Translate(151));
                        if (thepad->ONJOYRb) {
                            Library_Demo(instance, 11);
                        }
                    } else if (x0 + 44 > pointer.posx) {
                        sprintf(the_hint[0], Translate(152));
                        if (thepad->ONJOYRb) {
                            Library_Demo(instance, 22);
                        }
                    } else if (x0 + 66 > pointer.posx) {
                        sprintf(the_hint[0], Translate(153));
                        if (thepad->ONJOYRb) {
                            Library_Demo(instance, 44);
                        }
                    }
                } else if (mode[instance] == 0) {
                    if (library_offset[instance] == 0) {
                        check_gravity_against_pointer(x0,
                                y0 + yoffset + (selected_item[instance] - top_of_library[instance]) * fonth
                                + library_offset[instance], 66, 12);
                    }
                    if (x0 + 66 > pointer.posx) {
                        sprintf(the_hint[0], Translate(150));
                        if (thepad->ONJOYRb) {
                            Library_Demo(instance, 44);
                        }
                    }
                }
                if (x0 + 66 <= pointer.posx) {
                    if (list[instance].sub_list[sub_library[instance] - 1].sub_sub_list[sub_sub_library[instance]
                            - 1].item[selected_item[instance]].selected) {
                        sprintf(the_hint[0], Translate(290));
                    } else {
                        sprintf(the_hint[0], Translate(289));
                    }
                    if (thepad->ONJOYRb) {
                        if (replace_position != -1) {
                            if (num_to_load > 0 && list[instance].sub_list[sub_library[instance]
                                    - 1].sub_sub_list[sub_sub_library[instance]
                                    - 1].item[selected_item[instance]].selected == 0) {
                                SoundFXPlay(17);
                            } else {
                                list[instance].sub_list[sub_library[instance] - 1].sub_sub_list[
                                        sub_sub_library[instance]
                                        - 1].item[selected_item[instance]].selected = !list[instance].sub_list[
                                        sub_library[instance] - 1].sub_sub_list[sub_sub_library[instance] - 1].item[
                                        selected_item[instance]].selected;
                                if (list[instance].sub_list[sub_library[instance]
                                        - 1].sub_sub_list[sub_sub_library[instance]
                                        - 1].item[selected_item[instance]].selected) {
                                    num_to_load++;
                                } else {
                                    num_to_load--;
                                }
                                SoundFXPlay(15);
                            }
                        } else {
                            list[instance].sub_list[sub_library[instance] - 1].sub_sub_list[sub_sub_library[instance]
                                    - 1].item[selected_item[instance]].selected = !list[instance].sub_list[
                                    sub_library[instance] - 1].sub_sub_list[sub_sub_library[instance] - 1].item[
                                    selected_item[instance]].selected;
                            if (list[instance].sub_list[sub_library[instance]
                                    - 1].sub_sub_list[sub_sub_library[instance]
                                    - 1].item[selected_item[instance]].selected) {
                                num_to_load++;
                            } else {
                                num_to_load--;
                            }
                            SoundFXPlay(15);
                        }
                    }
                }
            }
        } else {
            librarymenu->focus = 0;
            process_menu(librarymenu, 1, &paddata);
        }
    } else {
        origy1 = y1;
        y1 = y0 + (y1 - y0) / fonth * fonth;
        RectPacketShaded(x0 << 4, y1 << 4, x1 << 4, origy1 << 4, 2000, 0, 0, 0, 0, 0, 0, 127, 127);

        if (selected_item[instance] < 0) {
            selected_item[instance] = top_of_library[instance];
        }
        Draw_Library_List(instance, thepad, x0, y0, x1, y1, fromjam);
        SetScissor(0, 0, 639, 255);

        if (leftstick) {
            thisx = thepad->JOYLx;
            thisy = thepad->JOYLy;
            thisb = thepad->OFFJOYLb;
        } else {
            thisx = thepad->JOYRx;
            thisy = thepad->JOYRy;
            thisb = thepad->OFFJOYRb;
        }

        if (thisb) {
            if (leftstick) {
                thepad->OFFJOYLb = 0;
            } else {
                thepad->OFFJOYRb = 0;
            }
            list[instance].sub_list[sub_library[instance] - 1].sub_sub_list[sub_sub_library[instance]
                    - 1].item[selected_item[instance]].selected = 1;
            LoadJAM(instance);
            Free_Library(instance);
            return 1;
        }

        jleft = 0;
        if (thisx < 5 && lastx[instance] >= 5) {
            jleft = 1;
            jleftdelay[instance] = 0;
        } else if (thisx < 5 && jleftdelay[instance] >= 4) {
            jleft = 1;
            jleftdelay[instance] = 0;
        } else if (thisx < 5) {
            jleftdelay[instance]++;
        }
        jright = 0;
        if (thisx > 250 && lastx[instance] <= 250) {
            jright = 1;
            jrightdelay[instance] = 0;
        } else if (thisx > 250 && jrightdelay[instance] >= 4) {
            jright = 1;
            jrightdelay[instance] = 0;
        } else if (thisx > 250) {
            jrightdelay[instance]++;
        }
        if (jleft) {
            Move_Sub_Library(instance, 1);
        } else if (jright) {
            Move_Sub_Library(instance, 0);
        }
        SCROLL_SPEED = 2;

        jup = 0;
        if (thisy < 5 && lasty[instance] >= 5) {
            jup = 1;
            jupdelay[instance] = 0;
        } else if (thisy < 5 && jupdelay[instance] >= 4) {
            jup = 1;
            jupdelay[instance] = 0;
        } else if (thisy < 5) {
            jupdelay[instance]++;
        }
        jdown = 0;
        if (thisy > 250 && lasty[instance] <= 250) {
            jdown = 1;
            jdowndelay[instance] = 0;
        } else if (thisy > 250 && jdowndelay[instance] >= 4) {
            jdown = 1;
            jdowndelay[instance] = 0;
        } else if (thisy > 250) {
            jdowndelay[instance]++;
        }
        if (jup && selected_item[instance] > 0) {
            selected_item[instance]--;
            if (selected_item[instance] < top_of_library[instance]) {
                top_of_library[instance]--;
                library_offset[instance] = -(thefont->char_info->h / 2);
                library_offset_incr[instance] = SCROLL_SPEED;
            }
        } else if (jdown && selected_item[instance] < list[instance].sub_list[sub_library[instance]
                - 1].sub_sub_list[sub_sub_library[instance] - 1].item_count - 1) {
            selected_item[instance]++;
            if (y1 <= y0 + yoffset + (selected_item[instance] - top_of_library[instance] + 1) * fonth) {
                library_offset_incr[instance] = -SCROLL_SPEED;
            }
        }
        lastx[instance] = thisx;
        lasty[instance] = thisy;
    }

    return 0;
}

/*
================
Read_Library

Reads the folders of one library from the disc and returns to the place shown last time.
================
*/
void Read_Library(int instance, int this_library, FONTINFO *usefont)
{
    char s[2][80];
    char t[2][80];
    char libdir[80];
    int sl;
    int ssl;
    int i;
    int num;

    thefont = usefont;
    fonth = thefont->char_info->h / 2 + 3;

    lastx[instance] = 128;
    lasty[instance] = 128;

    list[instance].sub_list_count = 0;
    for (sl = 0; sl < 25; sl++) {
        list[instance].sub_list[sl].sub_sub_list_count = 0;
        for (ssl = 0; ssl < 18; ssl++) {
            list[instance].sub_list[sl].sub_sub_list[ssl].item_count = 0;
            list[instance].sub_list[sl].sub_sub_list[ssl].item = NULL;
        }
    }
    sub_library[instance] = 1;
    sub_sub_library[instance] = 1;

    if (this_library == 0) {
        strcpy(libdir, "riffs/Rhythm");
    } else if (this_library == 1) {
        strcpy(libdir, "riffs/Bass");
    } else if (this_library == 2) {
        strcpy(libdir, "riffs/Melody");
    } else if (this_library == 3) {
        strcpy(libdir, "riffs/Vocals");
    } else if (this_library == 999 && the_sample_type == 0) {
        strcpy(libdir, "samples/44/Rhythm");
    } else if (this_library == 999 && the_sample_type == 1) {
        strcpy(libdir, "samples/44/Bass");
    } else if (this_library == 999 && the_sample_type == 2) {
        strcpy(libdir, "samples/44/Melody");
    } else if (this_library == 999 && the_sample_type == 3) {
        strcpy(libdir, "samples/44/Vocals");
    } else {
        return;
    }

    mode[instance] = -1;
    if (!strncasecmp(libdir, "RIFFS", 5)) {
        mode[instance] = 0;
    } else if (!strncasecmp(libdir, "SAMPLES", 7)) {
        mode[instance] = 1;
    }

    DirectoryRead(&names, libdir);
    num = DirectoryCount(&names);
    if (num > 25) {
        num = 25;
    }
    list[instance].sub_list_count = num;

    if (num == 0) {
        return;
    }

    for (sl = 0; sl < list[instance].sub_list_count; sl++) {
        DirectoryItem(&names, sl, s[0]);
        sprintf(t[0], "%s/%s", libdir, s[0]);
        DirectoryRead(&names2, t[0]);
        num = DirectoryCount(&names2);
        if (num > 18) {
            num = 18;
        }
        list[instance].sub_list[sl].sub_sub_list_count = num;
        if (list[instance].sub_list[sl].sub_sub_list_count == 0) {
            continue;
        }

        for (ssl = 0; ssl < list[instance].sub_list[sl].sub_sub_list_count; ssl++) {
            DirectoryItem(&names2, ssl, s[1]);
            sprintf(t[1], "%s/%s/%s", libdir, s[0], s[1]);

            DirectoryRead(&names3, t[1]);
            list[instance].sub_list[sl].sub_sub_list[ssl].item_count = DirectoryCount(&names3);
            memcpy(&list[instance].sub_list[sl].sub_sub_list[ssl].dir, &names3,
                    sizeof(list[instance].sub_list[sl].sub_sub_list[ssl].dir));
            if (list[instance].sub_list[sl].sub_sub_list[ssl].item_count == 0) {
                continue;
            }

            list[instance].sub_list[sl].sub_sub_list[ssl].item = memalign(64,
                    list[instance].sub_list[sl].sub_sub_list[ssl].item_count * sizeof(ITEM));
            if (!list[instance].sub_list[sl].sub_sub_list[ssl].item) {
                list[instance].sub_list[sl].sub_sub_list[ssl].item_count = 0;
            }

            for (i = 0; i < list[instance].sub_list[sl].sub_sub_list[ssl].item_count; i++) {
                list[instance].sub_list[sl].sub_sub_list[ssl].item[i].speed = 22;
                list[instance].sub_list[sl].sub_sub_list[ssl].item[i].selected = 0;
            }
        }
    }

    if (mode[instance] == 0) {
        sub_library[instance] = last_riff_lib[instance];
        sub_sub_library[instance] = last_riff_slib[instance];
        top_of_library[instance] = last_riff_top[instance];
    } else if (mode[instance] == 1) {
        sub_library[instance] = last_sample_lib[instance];
        sub_sub_library[instance] = last_sample_slib[instance];
        top_of_library[instance] = last_sample_top[instance];
    }
    if (sub_library[instance] > list[instance].sub_list_count) {
        sub_library[instance] = 1;
    }
    if (sub_sub_library[instance] > list[instance].sub_list[sub_library[instance] - 1].sub_sub_list_count) {
        sub_sub_library[instance] = 1;
    }
    Change_Sub_Library(instance);
}

/*
================
Free_Library

Frees the entry tables of a library instance.
================
*/
void Free_Library(int instance)
{
    int sl;
    int ssl;

    if (list[instance].sub_list_count == 0) {
        return;
    }
    for (sl = 0; sl < 25; sl++) {
        for (ssl = 0; ssl < 18; ssl++) {
            if (!list[instance].sub_list[sl].sub_sub_list[ssl].item) {
                continue;
            }
            free(list[instance].sub_list[sl].sub_sub_list[ssl].item);
        }
    }
    list[instance].sub_list_count = 0;
}

/*
================
library_loop

One frame of the library screen.
================
*/
void library_loop(void)
{
    int x;

    if (paddata.OFFJOYRb) {
        remove_previous_demo_sample();
    }
    x = TRACK_LEFT;
    if (currSkin == 4) {
        x = TRACK_LEFT + 10;
    }
    if (currSkin == 0) {
        x = TRACK_LEFT + 10;
    }
    if (currSkin == 6) {
        x = TRACK_LEFT + 30;
    }
    process_library(0, &paddata, 1, x, TRACK_TOP, TRACK_LEFT + TRACK_WIDTH, TRACK_TOP + TRACK_HEIGHT, 0);
}

/*
================
LibraryLoadProgress

Redraws the library with the loading message and a bar at percent.
================
*/
void LibraryLoadProgress(int percent)
{
    int w;
    int h;
    int x;
    int y;
    int w2;
    int out;
    char s[20];
    char oldfocus;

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
        Draw_Screen();
        pad_icons(TRACK_LEFT, TRACK_TOP, TRACK_WIDTH);
        if (liby > TRACK_TOP) {
            pad_icons(TRACK_LEFT, liby, TRACK_WIDTH);
        }
        oldfocus = librarymenu->focus;
        librarymenu->focus = 0;
        process_menu(librarymenu, 1, &paddata);
        librarymenu->focus = oldfocus;

        x = TRACK_LEFT;
        if (currSkin == 4) {
            x = TRACK_LEFT + 10;
        }
        if (currSkin == 0) {
            x = TRACK_LEFT + 10;
        }
        if (currSkin == 6) {
            x = TRACK_LEFT + 30;
        }
        Draw_Library_List(0, &paddata, x, TRACK_TOP, TRACK_LEFT + TRACK_WIDTH, TRACK_TOP + TRACK_HEIGHT, 0);
        Draw_Track_Border();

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
riff_library

Opens the library screen for the_library: 0 to 3 are riffs, 999 samples.
================
*/
void riff_library(void)
{
    int i;
    int the_icon;
    int x;
    char s[255];
    CELL *jumpto;
    int palette_free;

    if (the_library == 0 || the_library == 1 || the_library == 2 || the_library == 3) {
        palette_free = 1000 - remove_gaps_from_column(riff_palette->track_column);
        if (palette_free < 5) {
            show_message(Translate(235), 1, 0, 0, 0, NULL, NULL);
            return;
        }
    }

    if (playing) {
        return;
    }
    SS_mute_track(0, 0);
    preview_nr = -1;
    last_riff_nr = -1;

    orig_library_posx = pointer.posx;
    orig_library_posy = pointer.posy;

    if (controler_conf.time_signature != 4 && (the_library == 0 || the_library == 1 || the_library == 2
            || the_library == 3)) {
        show_message(Translate(262), 1, 0, -1, -1, NULL, NULL);
        return;
    }
    Read_Library(0, the_library, &mainfont);

    clear_undo_buffers(1, 0);
    last_demo_riff[0] = '\0';

    if (librarymenu) {
        menu_finish(librarymenu);
    }
    librarymenu = create_menu("Riff Library", 1, 1, 1, 0, 0, Null_fnc, Null_fnc, Library_Canc, Library_Ok, Null_fnc,
            Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc,
            Null_fnc, 0, 0, 0, 640, 0, 256, 0, 0, 0);
    librarymenu->min_mvy = 0;
    librarymenu->max_mvy = 0;
    librarymenu->min_mvx = 0;
    librarymenu->max_mvx = 0;

    numNames = DirectoryCount(&names);
    libx = TRACK_LEFT;
    liby = TRACK_TOP;
    last_cell = NULL;
    for (i = 0; i < numNames; i++) {
        DirectoryItem(&names, i, s);
        the_icon = 66;
        last_cell = addcell(librarymenu, Library_Icon, 0, vitems[the_icon].w, vitems[the_icon].h, libx, liby,
                (void *) the_icon, (void *) (i + 100), 4, Draw_Library_Icons, NULL, NULL, NULL, NULL, 128, 128, 128, 1,
                0, 2, NULL);
        update_icon_pos(&libx, &liby);
    }
    jumpto = addcell(librarymenu, Library_Canc, 0, vitems[46].w, vitems[46].h, libx, liby, (void *) 46, NULL, 4,
            Draw_Library_Icons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    update_icon_pos(&libx, &liby);
    addcell(librarymenu, Library_Ok, 0, vitems[82].w, vitems[82].h, libx, liby, (void *) 82, NULL, 4,
            Draw_Library_Icons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);

    x = TRACK_LEFT;
    if (currSkin == 4) {
        x = TRACK_LEFT + 10;
    }
    if (currSkin == 0) {
        x = TRACK_LEFT + 10;
    }
    if (currSkin == 6) {
        x = TRACK_LEFT + 30;
    }
    addcell(librarymenu, category_left, 0, 24, 12, x, TRACK_TOP - 12, NULL, NULL, 4, Draw_Library_Icons, NULL, NULL,
            NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(librarymenu, category_right, 0, 24, 12, TRACK_LEFT + TRACK_WIDTH - 24, TRACK_TOP - 12, NULL, NULL, 4,
            Draw_Library_Icons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);

    num_to_load = 0;

    paddata.OFFJOYRb = 0;
    oldmode = gamemode;
    gamemode = library_loop;

    SoundFXPlay(15);
    update_pointer_pos(jumpto->x + (jumpto->w / 2), jumpto->y + (jumpto->h / 2));
}

/*
================
GetNameOnly

Puts into name the file name of a path, without folders and extension.
================
*/
void GetNameOnly(char *filename, char *name)
{
    char s[255];
    int len;
    int i;

    strcpy(s, filename);

    len = strlen(s) - 1;
    for (i = len; i >= 0; i--) {
        if (s[i] == '.') {
            s[i] = '\0';
            break;
        }
    }
    len = strlen(s) - 1;
    for (i = len; i >= 0; i--) {
        if (s[i] == '/') {
            break;
        }
    }
    strcpy(name, &s[i + 1]);
}

/*
================
RL_get_free_sample_pos

Returns a free instrument slot, or 0 if all are taken.
================
*/
int RL_get_free_sample_pos(void)
{
    int i;

    for (i = 1; i < 99; i++) {
        if (instrument[i].inst_nr == -1) {
            return i;
        }
    }

    return 0;
}

/*
================
RL_assign_colours

Gives the next colour of the sample type's palette.
================
*/
void RL_assign_colours(int type, char *r, char *g, char *b)
{
    switch (type) {
    case 0:
        *r = r_colour[sample_rhythm_colour_idx].r;
        *g = r_colour[sample_rhythm_colour_idx].g;
        *b = r_colour[sample_rhythm_colour_idx].b;
        sample_rhythm_colour_idx++;
        sample_rhythm_colour_idx %= 16;
        break;
    case 1:
        *r = b_colour[sample_bass_colour_idx].r;
        *g = b_colour[sample_bass_colour_idx].g;
        *b = b_colour[sample_bass_colour_idx].b;
        sample_bass_colour_idx++;
        sample_bass_colour_idx %= 16;
        break;
    case 2:
        *r = g_colour[sample_melody_colour_idx].r;
        *g = g_colour[sample_melody_colour_idx].g;
        *b = g_colour[sample_melody_colour_idx].b;
        sample_melody_colour_idx++;
        sample_melody_colour_idx %= 16;
        break;
    case 3:
        *r = y_colour[sample_vocals_colour_idx].r;
        *g = y_colour[sample_vocals_colour_idx].g;
        *b = y_colour[sample_vocals_colour_idx].b;
        sample_vocals_colour_idx++;
        sample_vocals_colour_idx %= 16;
        break;
    }
}

/*
================
SS_load_sample

Loads a sample file into an instrument slot and makes it the current instrument. With return_if_found set, an
unchanged copy that is loaded already is returned instead. Returns the slot, or -1 on failure.
================
*/
int SS_load_sample(char *filename, int return_if_found, int delete_flag)
{
    int i;
    int newpos;
    int rate;
    int type;
    int nr_existing;
    char num[80];
    char fname[255];

    for (i = 0; i < strlen(filename); i++) {
        if (filename[i] == '*') {
            filename[i] = '/';
        }
    }

    if (filename[8] == '1') {
        rate = 11;
    } else if (filename[8] == '2') {
        rate = 22;
    } else if (filename[8] == '4') {
        rate = 44;
    } else {
        return -1;
    }

    if (!strncasecmp(filename + 11, "RHYTHM", 6)) {
        type = 0;
    } else if (!strncasecmp(filename + 11, "BASS", 4)) {
        type = 1;
    } else if (!strncasecmp(filename + 11, "MELODY", 6)) {
        type = 2;
    } else if (!strncasecmp(filename + 11, "VOCALS", 6)) {
        type = 3;
    } else {
        return -1;
    }

    if (replace_position == -1) {
        nr_existing = 0;
        newpos = 0;
        for (i = 1; i < 99; i++) {
            if (instrument[i].inst_nr == -1 && newpos == 0) {
                newpos = i;
            }

            if (instrument[i].inst_nr != -1 && !strcasecmp(instrument[i].fullpath, filename)
                    && instrument[i].sample_rate == rate && instrument[i].changed == 0) {
                if (return_if_found) {
                    return i;
                }
                nr_existing++;
            }
        }
        if (newpos == 0) {
            return -1;
        }
    } else {
        newpos = replace_position;
        replace_position = -1;
    }

    if (SS_comms_load_vag(filename, newpos, delete_flag) == -1) {
        return -1;
    }

    num[0] = '\0';
    // BUG: nr_existing is not set when replace_position chose the slot
    if (nr_existing > 0) {
        sprintf(num, " (%d)", nr_existing + 1);
    }
    GetNameOnly(filename, fname);
    if (!strcasecmp(fname, "squwak")) {
        strcpy(fname, "squawk");
    }
    sprintf(instrument[newpos].name, "%s%s", fname, num);

    strcpy(instrument[newpos].fullpath, filename);

    switch (type) {
    case 0:
        instrument[newpos].r = r_colour[sample_rhythm_colour_idx].r;
        instrument[newpos].g = r_colour[sample_rhythm_colour_idx].g;
        instrument[newpos].b = r_colour[sample_rhythm_colour_idx].b;
        sample_rhythm_colour_idx++;
        sample_rhythm_colour_idx %= 16;
        break;
    case 1:
        instrument[newpos].r = b_colour[sample_bass_colour_idx].r;
        instrument[newpos].g = b_colour[sample_bass_colour_idx].g;
        instrument[newpos].b = b_colour[sample_bass_colour_idx].b;
        sample_bass_colour_idx++;
        sample_bass_colour_idx %= 16;
        break;
    case 2:
        instrument[newpos].r = g_colour[sample_melody_colour_idx].r;
        instrument[newpos].g = g_colour[sample_melody_colour_idx].g;
        instrument[newpos].b = g_colour[sample_melody_colour_idx].b;
        sample_melody_colour_idx++;
        sample_melody_colour_idx %= 16;
        break;
    case 3:
        instrument[newpos].r = y_colour[sample_vocals_colour_idx].r;
        instrument[newpos].g = y_colour[sample_vocals_colour_idx].g;
        instrument[newpos].b = y_colour[sample_vocals_colour_idx].b;
        sample_vocals_colour_idx++;
        sample_vocals_colour_idx %= 16;
        break;
    }

    instrument[newpos].sample_rate = rate;
    instrument[newpos].inst_nr = newpos;
    instrument[newpos].type = type;
    instrument[newpos].changed = 0;
    curr_inst = &instrument[newpos];

    instrument[newpos].ss_type = type + 5;
    if (type == 0) {
        if (strstr(filename, "Kickdrum")) {
            instrument[newpos].ss_type = 1;
        } else if (strstr(filename, "Hi Hat")) {
            instrument[newpos].ss_type = 2;
        } else if (strstr(filename, "Snare")) {
            instrument[newpos].ss_type = 3;
        } else if (strstr(filename, "Cymbal")) {
            instrument[newpos].ss_type = 4;
        }
    }
    return newpos;
}

/*
================
SS_load_library_riff

Loads a riff file and the samples it uses. Outside the jam mode the riff is added to the palette.
Returns the riff number, or -1 on failure.
================
*/
int SS_load_library_riff(char *filename, int delete_flag)
{
    int load_size;
    int i;
    int riff_nr;
    int nr_bars;
    int nr_samples;
    int samp_nr;
    int slash_pos;
    SAVE_LIB_RIFF_HEADER *header;
    LOAD_SAVE save;
    RIFF *new_riff;
    char *data;

    load_size = WadPositionFile(filename);
    data = WadReadAlloc(filename);
    if (!data) {
        return -1;
    }
    save.save_header = (SAVE_HEADER *) data;
    header = (SAVE_LIB_RIFF_HEADER *) data;

    nr_samples = save.save_lib_riff_header->nr_samples;
    save.save_lib_riff_header++;

    for (i = 0; i < nr_samples; i++) {
        samp_nr = SS_load_sample(save.save_sample->filename, 1, delete_flag);
        if (samp_nr <= 0) {
            free(data);
            return -1;
        }
        save.save_sample->new_sample_nr = samp_nr;
        save.save_sample++;
    }

    for (i = 0; i < header->nr_envelopes; i++) {
        int nr_points;
        int u;

        nr_points = save.save_envelope->nrpoints;
        save.save_envelope++;
        for (u = 0; u < nr_points; u++) {
            save.save_envelope_points++;
        }
    }

    for (i = 0; i < header->nr_notes; i++) {
        save.save_note++;
    }

    riff_nr = SS_send_library_riff((int) data, load_size, &nr_bars);
    if (riff_nr == -1) {
        free(data);
        return -1;
    }

    if (gamemode != jam_loop) {
        slash_pos = 0;
        for (i = 0; i < strlen(filename); i++) {
            if (filename[i] == '/') {
                slash_pos = i + 1;
            }
        }
        new_riff = add_to_riff_palette(riff_nr, nr_bars, filename + slash_pos, save.save_riff->type);
        if (new_riff) {
            pointer.data_store = new_riff;
            for (i = 0; i < strlen(new_riff->name); i++) {
                if (new_riff->name[i] >= 'A' && new_riff->name[i] <= 'Z') {
                    new_riff->name[i] += 'a' - 'A';
                }
            }
        } else {
            free(data);
            SS_unuse_riff(riff_nr);
            return -1;
        }
    }

    free(data);

    return riff_nr;
}
