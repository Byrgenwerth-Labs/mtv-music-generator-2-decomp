// memcard.c -- the load and save screen: the memory cards and the songs of the game disc, the jukebox, and
// the files on a card

#include "common.h"

sceVu0IVECTOR bgcolor[4] = {
    { 221, 204, 107, 1 },
    { 98, 13, 129, 1 },
    { 221, 204, 107, 1 },
    { 61, 8, 81, 1 }
};
sceVu0FVECTOR lightdir[3] = {
    { 0.0f, 0.5f, -0.5f },
    { 0.5f, 0.0f, 0.5f },
    { 0.0f, -0.5f, -0.5f }
};
sceVu0FVECTOR lightcol[3] = {
    { 0.9f, 0.8f, 0.8f },
    { 0.8f, 0.9f, 0.8f },
    { 0.8f, 0.8f, 0.9f }
};
sceVu0FVECTOR iambient = { 0.8f, 0.8f, 0.8f, 1.0f };
int delay_options = 0;
MENU *mem_card = NULL;
MENU *currdir = NULL;
int Mport = 0;
int Mslot = 0;
int curr_card = 1;    // 0 the game disc, 1 and 2 the memory card slots
char mem_pop = 0;
char from_main_track = 0;
char from_jam = 0;
char from_options = 0;
int wait_frame = 0;    // frames until mem_mode becomes wait_frame_mode
char show_dir = 0;
char draw_icon = 0;
int load_song_size = 0;
int load_vid_size = 0;
int load_jam_size = 0;
int load_jamrec_size = 0;
// what a file holds: 1 music, 2 video, 3 both, 4 jam, 5 jam and recording, 6 configuration
int curr_save_type = 3;
int curr_load_type = 3;
int nr_samples = 0;
JUKEBOX jukebox_list[100];
int current_jukebox_file;
int chosen_file;
char loadfile[128];
char mem_mode;    // what memcard_loop does next, 0 is nothing
int mcx;
int mcy;
char JUKEBOX_MODE;    // 1 while files are chosen for the jukebox, 2 while it plays
sceMcTblGetDir filesize[99];
sceMcIconSys icons[99];
char real_name[99][128];
int types[99];
char the_cd_dir[80];
// the cards in the two slots
struct {
    char card_present;
    int type;             // as sceMcGetInfo gives it: 1 is a card of the first PlayStation
    int free_space;       // in kilobytes
    int format;           // 0 if the card isn't formatted
    int result;           // what the last call for this card returned
    int files_on_card;
    sceMcTblGetDir directory[99];
} memcard[2];
int use_debug_licence;
int fade;
int wait_frame_mode;
int mem_frame_count;
DIRECTORYINFO cddir;
CELL *topcell;
int numadded;
int numrows;
int currentrow;
int song_size;
int vid_size;
int jam_size;
int jam_rec_size;
int save_size;
char loadstring[128];
char overwritename[128];
int cd_flag;
int append_flag;

/*
================
save_configs

Saves the configuration on the current card and goes back to the options.
================
*/
void save_configs(void)
{
    gamemode = options_loop;
    mem_pop = 0;
    save_config(Mport);
    exit_memcard();
}

/*
================
save_configurations

Saves the configuration. If the card has one already, it asks first; the cancel button leaves the screen.
================
*/
void save_configurations(void)
{
    char alreadythere = 0;
    int i;

    // guess: text 392 is the title of a saved configuration, which save_config writes as "MTV MG2 Configuration"
    for (i = 0; i < 99; i++) {
        if (!strcmp(real_name[i], Translate(392))) {
            alreadythere = 1;
            break;
        }
    }
    if (alreadythere == 1) {
        memset(overwritename, 0, sizeof(overwritename));
        strcpy(overwritename, (char const *) memcard[Mport].directory[i].EntryName);
        show_message(Translate(388), 1, 1, 320 - messpop.origw / 2, 120 - messpop.origh / 2, exit_memcard,
                save_configs);
    } else {
        save_configs();
    }
}

/*
================
play_next_juke_file

Stops the song and loads the next file of the jukebox's list. After the last one the jukebox ends and the game
goes back to the menu.
================
*/
void play_next_juke_file(void)
{
    if (JUKEBOX_MODE != 2) {
        return;
    }
    SS_stop_song();
    clear_all_data(1, 1);
    kill_message();

    while (1) {
        if (current_jukebox_file >= 100) {
            JUKEBOX_MODE = 0;
            init_default_riffs();
            if (demo_running) {
                init_demo_wait();
            } else {
                show_message(Translate(261), 1, 0, -1, -1, NULL, NULL);
            }
            gamemode = menu_loop;
            mem_pop = 0;
            return;
        }

        if (jukebox_list[current_jukebox_file].empty == 0) {
            break;
        }

        current_jukebox_file++;
    }

    Mport = 0;
    curr_card = jukebox_list[current_jukebox_file].curr_card;
    if (curr_card == 2) {
        Mport = 1;
    }
    cd_flag = curr_card == 0;
    curr_load_type = jukebox_list[current_jukebox_file].load_type;
    append_flag = 0;
    strcpy(loadstring, jukebox_list[current_jukebox_file].loadstring);
    strcpy(loadfile, jukebox_list[current_jukebox_file].loadfile);

    load_routine();

    current_jukebox_file++;

    gamemode = memcard_loop;
}

/*
================
wait_frame_update

Counts wait_frame down. At 0, mem_mode becomes wait_frame_mode.
================
*/
void wait_frame_update(void)
{
    if (wait_frame <= 0) {
        mem_mode = wait_frame_mode;
        wait_frame_mode = 0;
    } else {
        wait_frame--;
    }
}

/*
================
Check_Memcard_Space

Returns 1 if a save of save_size bytes fits on the card. The space of a file that would be overwritten isn't
counted.
================
*/
int Check_Memcard_Space(void)
{
    if (memcard[Mport].free_space < save_size / 1024) {
        return 0;
    }
    return 1;
}

/*
================
add_jukebox_choice

Puts a file of the current card on the jukebox's list, or takes it off if it is there.
================
*/
void add_jukebox_choice(int idx)
{
    int i;

    for (i = 0; i < 100; i++) {
        if (jukebox_list[i].empty) {
            continue;
        }
        if (jukebox_list[i].curr_card == curr_card && jukebox_list[i].idx == idx) {
            jukebox_list[i].empty = 1;
            return;
        }
    }

    for (i = 0; i < 100; i++) {
        if (jukebox_list[i].empty) {
            jukebox_list[i].empty = 0;
            jukebox_list[i].curr_card = curr_card;
            jukebox_list[i].idx = idx;
            jukebox_list[i].load_type = curr_load_type;
            strcpy(jukebox_list[i].loadstring, loadstring);
            strcpy(jukebox_list[i].loadfile, loadfile);
            break;
        }
    }
}

/*
================
clear_card_information

Forgets what is known about the card in Mport and the files on it, and drops the file list and the icon.
================
*/
void clear_card_information(void)
{
    int i;

    memcard[Mport].card_present = 0;
    memcard[Mport].type = 0;
    memcard[Mport].free_space = 0;
    memcard[Mport].format = 0;
    memcard[Mport].result = 0;
    memcard[Mport].files_on_card = 0;

    for (i = 0; i < 99; i++) {
        strcpy((char *) memcard[Mport].directory[i].EntryName, " ");
        types[i] = -1;
        memset(&icons[i], 0, sizeof(icons[i]));
        memset(real_name[i], 0, sizeof(real_name[i]));
    }

    topcell = NULL;
    numrows = 0;
    currentrow = 0;

    if (currdir) {
        menu_finish(currdir);
        currdir = NULL;
    }
    if (draw_icon) {
        freeicon();
        draw_icon = 0;
    }
    chosen_file = -1;
}

/*
================
delete_memcard_dir

Deletes the chosen file's directory from the card. Returns 1 if it did.
================
*/
int delete_memcard_dir(void)
{
    if (MC_delete_dir(Mport, Mslot, (char *) memcard[Mport].directory[chosen_file].EntryName) > 0) {
        load_song_size = 0;
        load_vid_size = 0;
        mem_mode = 1;
        clear_card_information();
        return 1;
    } else {
        return 0;
    }
}

/*
================
load_cd_anim

Loads the game's memory card icon from the archive and starts to show it in the preview window. idx is not
used.
================
*/
void load_cd_anim(int idx)
{
    char *s;    // the icon file, which freeicon frees
    char filename[128];
    int filesize;
    sceMcIconSys iconsys;

    memset(&iconsys, 0, sizeof(iconsys));
    strcpy((char *) iconsys.Head, "PS2D");
    iconsys.OffsLF = 24;
    iconsys.TransRate = 96;
    memcpy(iconsys.BgColor, bgcolor, sizeof(iconsys.BgColor));
    memcpy(iconsys.LightDir, lightdir, sizeof(iconsys.LightDir));
    memcpy(iconsys.LightColor, lightcol, sizeof(iconsys.LightColor));
    memcpy(iconsys.Ambient, iambient, sizeof(iconsys.Ambient));
    strcpy((char *) iconsys.FnameView, "Music1.ico");
    strcpy((char *) iconsys.FnameCopy, "Music1.ico");
    strcpy((char *) iconsys.FnameDel, "Music1.ico");

    memset(filename, 0, sizeof(filename));
    strcpy(filename, "mcdata/Music1.ico");

    filesize = WadPositionFile(filename);
    s = memalign(64, filesize);

    WadReadFile(s, filesize);

    IconRead(s, (char *) &iconsys);
    anim_icon_init(memcard_positions.icon_preview.w / 2 + memcard_positions.icon_preview.x + mcx,
            memcard_positions.icon_preview.h / 2 + memcard_positions.icon_preview.y + mcy);

    draw_icon = 1;
}

/*
================
load_anim

Loads the icon file with the name icon_type from the archive and starts to show it in the preview window, with
the lights of file idx's icon.sys.
================
*/
void load_anim(int idx, char *icon_type)
{
    char *s;    // the icon file, which freeicon frees
    char filename[128];
    int filesize;

    memset(filename, 0, sizeof(filename));
    sprintf(filename, "mcdata/%s", icon_type);

    filesize = WadPositionFile(filename);
    s = memalign(64, filesize);
    WadReadFile(s, filesize);

    IconRead(s, (char *) &icons[idx]);

    anim_icon_init(memcard_positions.icon_preview.w / 2 + memcard_positions.icon_preview.x + mcx,
            memcard_positions.icon_preview.h / 2 + memcard_positions.icon_preview.y + mcy);

    draw_icon = 1;
}

/*
================
delete_chosen_file_accept

Deletes the chosen file and looks at the card again.
================
*/
void delete_chosen_file_accept(void)
{
    delete_memcard_dir();
    mem_mode = 1;
}

/*
================
delete_chosen_file_reject

The delete was called off: looks at the card again.
================
*/
void delete_chosen_file_reject(void)
{
    mem_mode = 1;
}

/*
================
delete_chosen_file

Asks whether the chosen file is really to be deleted, with its icon for that turning in the preview window.
menu is not used.
================
*/
void delete_chosen_file(MENU *menu)
{
    if (from_options) {
        return;
    }
    // BUG: draw_icon isn't asked. After a cancelled name entry the icon is gone already and is freed again
    freeicon();
    load_anim(chosen_file, (char *) icons[chosen_file].FnameDel);
    show_message(Translate(220), 1, 1, mcx + memcard_positions.icon_preview.x - messpop.origw, 120 - messpop.origh / 2,
            delete_chosen_file_reject, delete_chosen_file_accept);
    mem_mode = 9;
}

/*
================
view_cd_icon

A song of the game disc was clicked: chooses it, or unchooses the chosen one. Finds which files it has, what
can be loaded from it and how large that is.
================
*/
void view_cd_icon(MENU *menu)
{
    int i;
    int len;
    int the_count;
    DIRECTORYINFO dirsize;
    char directoryname[128];
    char compname[128];
    char the_path[128];
    char song_found;
    char vid_found;

    if (from_options) {
        return;
    }
    memset(loadstring, 0, sizeof(loadstring));
    memset(loadfile, 0, sizeof(loadfile));

    if (menu->Present_cell->riff_idx == chosen_file) {
        mem_mode = 12;
        chosen_file = -1;
    } else if (menu->Present_cell->riff_idx != chosen_file || chosen_file < 0) {    // always true here
        chosen_file = menu->Present_cell->riff_idx;

        memset(directoryname, 0, sizeof(directoryname));

        DirectoryItem(&cddir, chosen_file, loadfile);
        DirectoryItem(&cddir, chosen_file, the_path);

        sprintf(directoryname, "%s/%s", the_cd_dir, the_path);
        len = strlen(directoryname);
        strcpy(loadstring, directoryname);

        DirectoryRead(&dirsize, directoryname);
        the_count = DirectoryCount(&dirsize);
        directoryname[len] = '/';

        load_song_size = 0;
        load_vid_size = 0;
        song_found = 0;
        vid_found = 0;

        for (i = 0; i < the_count; i++) {
            DirectoryItem(&dirsize, i, compname);

            if (!strcmp(compname, "music")) {
                memset(the_path, 0, sizeof(the_path));
                sprintf(the_path, "%s%s", directoryname, compname);
                load_song_size = WadPositionFile(the_path);
                song_found = 1;
            } else if (!strcmp(compname, "video")) {
                memset(the_path, 0, sizeof(the_path));
                sprintf(the_path, "%s%s", directoryname, compname);
                load_vid_size = WadPositionFile(the_path);
                vid_found = 1;
            }
        }

        if (from_options) {
            curr_load_type = 6;
        } else if (song_found && vid_found) {
            curr_load_type = 3;
        } else if (song_found) {
            curr_load_type = 1;
        } else if (vid_found) {
            curr_load_type = 2;
        }
        if (JUKEBOX_MODE == 1) {
            add_jukebox_choice(menu->Present_cell->riff_idx);
        }
    }
    if (draw_icon) {
        freeicon();
        draw_icon = 0;
    }

    // without a chosen file, mem_mode 12 takes the icon away again
    load_cd_anim(chosen_file);
}

/*
================
view_icon

view_cd_icon for a file on a memory card. The icon is left to memcard_loop.
================
*/
void view_icon(MENU *menu)
{
    int ret;
    int i;
    int size;
    int len;
    char directoryname[128];
    char comp_name[128];
    char song_found;
    char vid_found;
    char jam_found;
    char jamrec_found;

    if (from_options) {
        return;
    }
    memset(loadstring, 0, sizeof(loadstring));
    memset(loadfile, 0, sizeof(loadfile));

    if (menu->Present_cell->riff_idx == chosen_file) {
        mem_mode = 12;
        chosen_file = -1;
    } else {
        if (menu->Present_cell->riff_idx == chosen_file && chosen_file >= 0) {    // never true here
            return;
        }
        memset(filesize, 0, sizeof(filesize));
        memset(directoryname, 0, sizeof(directoryname));

        chosen_file = menu->Present_cell->riff_idx;

        strncpy(directoryname, (char const *) memcard[Mport].directory[chosen_file].EntryName, 32);
        len = strlen((char const *) memcard[Mport].directory[chosen_file].EntryName);

        sceMcChdir(Mport, Mslot, directoryname, NULL);
        sceMcSync(0, NULL, &ret);
        if (ret) {
            return;
        }
        directoryname[len] = '/';
        ret = sceMcGetDir(Mport, Mslot, "*", 0, 99, filesize);
        if (!sceMcSync(0, &size, &ret)) {
            return;
        }
        load_song_size = 0;
        load_vid_size = 0;

        song_found = 0;
        vid_found = 0;
        jam_found = 0;
        jamrec_found = 0;

        for (i = 0; i < 99; i++) {
            memset(comp_name, 0, sizeof(comp_name));
            sprintf(comp_name, "%sM", real_name[chosen_file]);
            if (!strcmp((char const *) filesize[i].EntryName, comp_name)) {
                song_found = 1;
                load_song_size = filesize[i].FileSizeByte;
            }

            memset(comp_name, 0, sizeof(comp_name));
            sprintf(comp_name, "%sV", real_name[chosen_file]);
            if (!strcmp((char const *) filesize[i].EntryName, comp_name)) {
                vid_found = 1;
                load_vid_size = filesize[i].FileSizeByte;
            }

            memset(comp_name, 0, sizeof(comp_name));
            sprintf(comp_name, "%sJ", real_name[chosen_file]);
            if (!strcmp((char const *) filesize[i].EntryName, comp_name)) {
                jam_found = 1;
                load_jam_size = filesize[i].FileSizeByte;
            }

            memset(comp_name, 0, sizeof(comp_name));
            sprintf(comp_name, "%sR", real_name[chosen_file]);
            if (!strcmp((char const *) filesize[i].EntryName, comp_name)) {
                jamrec_found = 1;
                load_jamrec_size = filesize[i].FileSizeByte;
            }
        }

        if (from_options) {
            curr_load_type = 6;
        } else if (song_found && vid_found) {
            curr_load_type = 3;
        } else if (song_found) {
            curr_load_type = 1;
        } else if (vid_found) {
            curr_load_type = 2;
        } else if (jam_found && jamrec_found) {
            curr_load_type = 5;
        } else if (jam_found) {
            curr_load_type = 4;
        }
        sceMcChdir(Mport, Mslot, "..", NULL);
        sceMcSync(0, NULL, &ret);
        if (ret) {
            return;
        }
        mem_mode = 12;

        sprintf(loadstring, "%s/%s", memcard[Mport].directory[chosen_file].EntryName, real_name[chosen_file]);
        strcpy(loadfile, real_name[chosen_file]);

        if (JUKEBOX_MODE == 1) {
            add_jukebox_choice(menu->Present_cell->riff_idx);
        }
    }
}

/*
================
show_name

Draws a file of the list: the icon of its type, in a red frame if it is chosen and dark if another one is.
Writes the name of the chosen file, or of the one under the pointer, and sets the hint.
================
*/
void show_name(MENU *menu, CELL *cell)
{
    int idx;
    int r;
    int g;
    int b;
    int i;
    char str[128];

    if (memcard[Mport].type == 1) {
        return;
    }
    if (cell->x == 0 && cell->y == 0) {
        return;
    }

    if (paddata.OFFJOYRb && cell->x <= pointer.posx && cell->x + cell->w >= pointer.posx && cell->y <= pointer.posy
            && cell->y + cell->h >= pointer.posy) {
        SoundFXPlay(15);
    }

    if (curr_card > 0) {
        strncpy(str, real_name[cell->riff_idx], 128);
    } else {
        DirectoryItem(&cddir, cell->riff_idx, str);
    }

    if ((cell == menu->Present_cell && (chosen_file < 0 || JUKEBOX_MODE))
            || (chosen_file == cell->riff_idx && JUKEBOX_MODE == 0)) {
        FontColour(&mainfont, 128, 128, 128);
        if (currSkin == 7) {
            FontColour(&mainfont, 0, 0, 0);
        }
        if (currSkin == 9) {
            FontColour(&mainfont, 0, 0, 0);
        }
        if (currSkin == 3) {
            FontColour(&mainfont, 0, 0, 0);
        }
        FontCentre(&mainfont, str, mcx + memcard_positions.file_name.x,
                mcx + memcard_positions.file_name.x + memcard_positions.file_name.w,
                mcy + memcard_positions.file_name.y - 2, 650, 1.0f, 0);
    }

    if (JUKEBOX_MODE == 0 && message.message_up == 0 && from_options == 0) {
        if (chosen_file == cell->riff_idx && cell->x <= pointer.posx && cell->x + cell->w >= pointer.posx
                && cell->y <= pointer.posy && cell->y + cell->h >= pointer.posy) {
            sprintf(the_hint[0], Translate(298));
        } else if (cell->x <= pointer.posx && cell->x + cell->w >= pointer.posx && cell->y <= pointer.posy
                && cell->y + cell->h >= pointer.posy) {
            sprintf(the_hint[0], "%s: %s", Translate(297), str);
        }
    }

    if (JUKEBOX_MODE) {
        for (i = 0; i < 100; i++) {
            if (jukebox_list[i].empty) {
                continue;
            }
            if (jukebox_list[i].curr_card == curr_card && jukebox_list[i].idx == cell->riff_idx) {
                Draw_Line_Box(cell->x, cell->y, cell->x + cell->w, cell->y + cell->h, 650, 255, 32, 32, 128);
            }
        }
        r = 128;
        g = 128;
        b = 128;
    } else if (chosen_file == cell->riff_idx) {
        Draw_Line_Box(cell->x, cell->y, cell->x + cell->w, cell->y + cell->h, 650, 255, 32, 32, 128);
        r = 128;
        g = 128;
        b = 128;
    } else {
        r = 64;
        g = 64;
        b = 64;
    }
    if (chosen_file < 0) {
        r = 128;
        g = 128;
        b = 128;
    }

    idx = (int) cell->dataptr2;
    if (from_options) {
        idx = 117;
    } else {
        switch (types[cell->riff_idx]) {
        case 1:
            idx = 120;
            break;
        case 2:
            idx = 121;
            break;
        case 3:
            idx = 122;
            break;
        case 4:
            idx = 118;
            break;
        case 5:
            idx = 119;
            break;
        case 6:
            idx = 117;
            break;
        }
    }
    TexturedSpritePacket(FontTex, cell->x << 4, cell->y << 4, cell->w << 4, cell->h << 4, r, g, b, vitems[idx].x << 4,
            vitems[idx].y << 4, (vitems[idx].x + vitems[idx].w) << 4, (vitems[idx].y + vitems[idx].h) << 4, 650);
}

/*
================
show_scroll_bar

Draws the scroll bar of the file list.
================
*/
void show_scroll_bar(void)
{
    int l;
    int l1;
    int l2;

    if (numadded <= 0) {
        return;
    }
    if (numrows <= 0) {
        return;
    }
    l = sb_h;
    if (numrows == 1) {
        l1 = 0;
        l2 = l;
    } else {
        l1 = l * currentrow / (numrows - 1);
        l2 = (currentrow + 3) * l / (numrows - 1);
        if (l2 > l) {
            l2 = l;
        }
    }
    RectPacketShaded((mcx + sb_x) << 4, (mcy + sb_y + l1) << 4, (mcx + sb_x + sb_w) << 4, (mcy + sb_y + l2) << 4, 650,
            128, 128, 128, 128, 128, 128, 127, 127);
}

/*
================
show_cd_directory

Makes the list of the game disc's songs if there is none, else runs it.
================
*/
void show_cd_directory(void)
{
    int i;
    int r;
    int filecount;
    char str[128];
    char str2[128];
    CELL *cell;
    CELL *set_cell;

    if (!currdir) {
        filecount = DirectoryCount(&cddir);
        numadded = 0;
        numrows = 0;
        currentrow = 0;

        if (filecount > 0) {
            if (currdir) {
                menu_finish(currdir);
            }
            currdir = create_menu("CD LISTING", 1, 1, 1, mcx, mcy, Null_fnc, Null_fnc, Null_fnc, Null_fnc,
                    Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc,
                    Null_fnc, Null_fnc, 0, 0, 0, 640, 0, 256, 0, 20, 20);

            for (i = 0; i < filecount; i++) {
                DirectoryItem(&cddir, i, str2);
                sprintf(str, "%s/%s/type", the_cd_dir, str2);
                WadPositionFile(str);
                WadReadFile((char *) &r, 4);
                types[i] = r;

                // str is the path of the type file, so this is always true
                if (strcmp(str, "          ")) {
                    cell = addcell(currdir, view_cd_icon, 0, memcard_positions.icon[i].w, memcard_positions.icon[i].h,
                            0, 0, str, (void *) 118, 4, show_name, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2,
                            NULL);

                    cell->riff_idx = i;

                    if (numadded == 0) {
                        topcell = cell;
                    }
                    numadded++;
                }
            }

            numrows = (numadded + 3) / 4;

            set_cell = topcell;
            for (i = 0; i < 16; i++) {
                if (!set_cell) {
                    break;
                }
                set_cell->x = mcx + memcard_positions.icon[i].x;
                set_cell->y = mcy + memcard_positions.icon[i].y;
                set_cell = set_cell->nextcell;
            }
        }
        return;
    }
    process_menu(currdir, 1, &paddata);
    show_scroll_bar();
}

/*
================
show_directory

Makes the list of the files on the card if there is none, else runs it.
================
*/
void show_directory(void)
{
    int i;
    char str[128];
    CELL *cell;
    CELL *set_cell;

    if (show_dir == 0) {
        return;
    }
    if (memcard[Mport].card_present == 0) {
        return;
    }
    if (!currdir) {
        topcell = NULL;
        numadded = 0;
        numrows = 0;
        currentrow = 0;

        if (memcard[Mport].files_on_card > 0) {
            currdir = create_menu("MC LISTING", 1, 1, 1, mcx, mcy, Null_fnc, Null_fnc, Null_fnc, Null_fnc,
                    Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc,
                    Null_fnc, Null_fnc, 0, 0, 0, 640, 0, 256, 0, 20, 20);

            for (i = 0; i < memcard[Mport].files_on_card; i++) {
                strcpy(str, (char const *) memcard[Mport].directory[i].EntryName);
                if (strcmp(str, " ")) {
                    cell = addcell(currdir, view_icon, 0, memcard_positions.icon[i].w, memcard_positions.icon[i].h, 0,
                            0, str, (void *) 118, 4, show_name, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);

                    cell->riff_idx = i;

                    if (numadded == 0) {
                        topcell = cell;
                    }
                    numadded++;
                }
            }

            numrows = numadded / 4;
            if (numadded > 0 && numadded % 4) {
                numrows++;
            }

            set_cell = topcell;
            for (i = 0; i < 16; i++) {
                if (!set_cell) {
                    break;
                }
                set_cell->x = mcx + memcard_positions.icon[i].x;
                set_cell->y = mcy + memcard_positions.icon[i].y;
                set_cell = set_cell->nextcell;
            }
        }
        return;
    }
    process_menu(currdir, 1, &paddata);
    show_scroll_bar();
}

/*
================
read_iconsys

Reads the name and the type of each file of the list: the title from its icon.sys and the type from the file
named like the directory. Always returns 1.
================
*/
int read_iconsys(void)
{
    int ret;
    int fd;
    int i;
    int u;
    int count;
    u_short sj;
    char iconsys_name[256];
    char file_name[256];

    for (i = 0; i < memcard[Mport].files_on_card; i++) {
        sprintf(iconsys_name, "%s/icon.sys", memcard[Mport].directory[i].EntryName);
        ret = sceMcOpen(Mport, Mslot, iconsys_name, 3);
        while (!sceMcSync(0, NULL, &ret)) {
        }
        if (ret < 0) {
            continue;
        }
        fd = ret;
        ret = sceMcRead(fd, &icons[i], sizeof(icons[i]));
        while (!sceMcSync(0, NULL, &ret)) {
        }
        sceMcSync(0, NULL, &ret);
        // BUG: sceMcClose returns 0 when all is well, so the file is closed again until that fails
        while (!sceMcClose(fd)) {
        }
        sceMcSync(0, NULL, &ret);

        sprintf(file_name, "%s/%s", memcard[Mport].directory[i].EntryName, memcard[Mport].directory[i].EntryName);
        ret = sceMcOpen(Mport, Mslot, file_name, 3);
        while (!sceMcSync(0, NULL, &ret)) {
        }
        if (ret < 0) {
            continue;
        }
        fd = ret;
        ret = sceMcRead(fd, &types[i], 4);
        while (!sceMcSync(0, NULL, &ret)) {
        }
        sceMcSync(0, NULL, &ret);
        sceMcClose(fd);
        while (!sceMcSync(0, NULL, &ret)) {
        }

        // the title is Shift-JIS, two bytes a character
        for (u = count = 0; count < strlen((char const *) icons[i].TitleName); u++, count += 2) {
            sj = icons[i].TitleName[count + 1] << 8;
            sj |= icons[i].TitleName[count];
            real_name[i][u] = sjis2asc(sj);
        }
    }

    return 1;
}

/*
================
Get_Append_Position

Returns the row after the last riff of the song.
================
*/
int Get_Append_Position(void)
{
    TRACK_HEADER *th;
    TRACK_COLUMN *tc;
    int maxy = 1;
    int i;

    th = label_track;
    while (th) {
        tc = th->track_column;
        while (tc) {
            for (i = 0; i < 1000; i++) {
                if (tc->riff[i]) {
                    if (tc->riff[i]->length + i > maxy) {
                        maxy = i + tc->riff[i]->length;
                    }
                }
            }
            tc = tc->next_column;
        }
        th = th->next_th;
    }

    return maxy;
}

/*
================
read_file

Loads the chosen file, from the game disc or from the card, as curr_load_type says. Returns 1, or after an
error of the song -1 (a sample can't be loaded), -2 (it is no song) or -3 (it has another time signature than
the song it is added to), with a message, but -4 without one in the jukebox.
================
*/
int read_file(void)
{
    char read_name[128];
    char *buffer;
    char error;
    int append_pos = 0;
    int size;
    int jukebox_video_loaded;

    if (append_flag) {
        append_pos = Get_Append_Position();
    }

    if (JUKEBOX_MODE) {
        clear_all_data(1, 1);
    }
    if (!append_flag) {
        if (curr_load_type == 3) {
            clear_all_data(1, 1);
        } else if (curr_load_type == 1) {
            clear_all_data(1, 0);
        } else if (curr_load_type == 2) {
            clear_all_data(0, 1);
        }
    }

    error = 0;
    if (curr_load_type == 1 || curr_load_type == 3) {
        if (cd_flag) {
            memset(read_name, 0, sizeof(read_name));
            sprintf(read_name, "%s/music", loadstring);
            size = WadPositionFile(read_name);
            if (size > 0) {
                buffer = WadReadAlloc(read_name);
                error = SS_load_song_from_mem(buffer, size, 0, append_pos - 1);
                free(buffer);
            }
        } else {
            memset(read_name, 0, sizeof(read_name));
            sprintf(read_name, "%sM", loadstring);
            MC_opened = 0;
            MC_read = 0;
            // BUG: here and below, nothing checks whether MC_read_file returned NULL
            buffer = MC_read_file(Mport, Mslot, read_name, &size);
            error = SS_load_song_from_mem(buffer, size, 0, append_pos - 1);
            free(buffer);
        }
    }

    jukebox_video_loaded = 0;
    if (curr_load_type == 2 || curr_load_type == 3) {
        if (cd_flag) {
            if (curr_load_type == 2) {
                LoadSaveProgress(25);
            }
            memset(read_name, 0, sizeof(read_name));
            sprintf(read_name, "%s/video", loadstring);
            size = WadPositionFile(read_name);
            if (size > 0) {
                jukebox_video_loaded = 1;
                buffer = WadReadAlloc(read_name);

                if (curr_load_type == 2) {
                    LoadSaveProgress(38);
                }
                render_load_from_mem(buffer, append_pos - 1);
                if (curr_load_type == 2) {
                    LoadSaveProgress(49);
                }
                free(buffer);
                if (curr_load_type == 2) {
                    LoadSaveProgress(75);
                }
            }
        } else {
            if (curr_load_type == 2) {
                LoadSaveProgress(20);
            }
            memset(read_name, 0, sizeof(read_name));
            sprintf(read_name, "%sV", loadstring);
            MC_opened = 0;
            MC_read = 0;
            if (curr_load_type == 2) {
                LoadSaveProgress(38);
            }
            buffer = MC_read_file(Mport, Mslot, read_name, &size);
            if (curr_load_type == 2) {
                LoadSaveProgress(54);
            }
            render_load_from_mem(buffer, append_pos - 1);
            if (curr_load_type == 2) {
                LoadSaveProgress(78);
            }
            free(buffer);
            if (curr_load_type == 2) {
                LoadSaveProgress(90);
            }
        }
    }

    // a jam always comes from the card, whatever cd_flag says
    if (curr_load_type == 4 || curr_load_type == 5) {
        memset(read_name, 0, sizeof(read_name));
        sprintf(read_name, "%sJ", loadstring);
        MC_opened = 0;
        MC_read = 0;
        buffer = MC_read_file(Mport, Mslot, read_name, &size);
        Load_Template((JAM_HEADER *) buffer);
        free(buffer);

        if (curr_load_type == 5) {
            memset(read_name, 0, sizeof(read_name));
            sprintf(read_name, "%sR", loadstring);
            MC_opened = 0;
            MC_read = 0;
            buffer = MC_read_file(Mport, Mslot, read_name, &size);
            Load_Recording((JAM_REC_HEADER *) buffer);
            free(buffer);
        }
    }

    if (mem_card) {
        mem_card->focus = 1;
    }
    if (currdir) {
        currdir->focus = 1;
    }

    kill_message();
    if (JUKEBOX_MODE && error < 0) {
        return -4;
    } else {
        switch (error) {
        case -1:
            BtnMenu->focus = 0;
            show_message(Translate(226), 1, 0, -1, -1, NULL, set_btn_menu_focus);
            return -1;
        case -2:
            BtnMenu->focus = 0;
            show_message(Translate(393), 1, 0, -1, -1, NULL, set_btn_menu_focus);
            return -2;
        case -3:
            BtnMenu->focus = 0;
            show_message(Translate(225), 1, 0, -1, -1, NULL, set_btn_menu_focus);
            return -3;
        }
    }

    if (JUKEBOX_MODE && jukebox_video_loaded == 0) {
        jukebox_auto_genereate_video();
    }
    kill_message();

    SS_calculate_bpm_times();

    if (!append_flag) {
        memset(track_info.songname, 0, sizeof(track_info.songname));
        strcpy(track_info.songname, loadfile);
    }

    return 1;
}

/*
================
write_file

Writes the files of a save into the directory dirname: first the type, then the jam and its recording, or the
song and the video. Always returns 1: an error isn't noticed.
================
*/
int write_file(char *dirname)
{
    int size;
    int len;
    int ret;
    char typefile[256];
    char *save;

    sprintf(typefile, "%s%c%s", dirname, '/', dirname);
    MC_opened = 0;
    MC_written = 0;
    MC_write_file(Mport, Mslot, typefile, (char *) &curr_save_type, 4);

    if (from_jam) {
        save = Save_Template();
        LoadSaveProgress(30);
        size = Get_Template_Save_Size();
        LoadSaveProgress(40);

        MC_opened = 0;
        MC_written = 0;
        sprintf(typefile, "%s/%sJ", dirname, track_info.songname);

        LoadSaveProgress(60);

        MC_write_file(Mport, Mslot, typefile, save, size);
        LoadSaveProgress(70);
        free(save);

        if (curr_save_type == 5) {
            save = Save_Recording();
            size = Get_Record_Save_Size();
            MC_opened = 0;
            MC_written = 0;
            sprintf(typefile, "%s/%sR", dirname, track_info.songname);
            MC_write_file(Mport, Mslot, typefile, save, size);
            free(save);
            LoadSaveProgress(80);
        }
        LoadSaveProgress(100);
    } else if (from_main_track) {
        if (curr_save_type == 1 || curr_save_type == 3) {
            save = SS_save_song_to_mem(&size);
            MC_opened = 0;
            MC_written = 0;
            sprintf(typefile, "%s/%sM", dirname, track_info.songname);
            MC_write_file(Mport, Mslot, typefile, save, size);
            free(save);

            if (curr_save_type == 1) {
                sprintf(typefile, "%s/%sV", dirname, track_info.songname);
                ret = sceMcDelete(Mport, Mslot, typefile);
                while (!sceMcSync(0, &len, &ret)) {
                    continue;
                }
            }
        }

        if (curr_save_type == 2 || curr_save_type == 3) {
            save = render_save_to_mem();
            size = render_get_save_size();
            MC_opened = 0;
            MC_written = 0;
            sprintf(typefile, "%s/%sV", dirname, track_info.songname);
            MC_write_file(Mport, Mslot, typefile, save, size);
            free(save);

            if (curr_save_type == 2) {
                sprintf(typefile, "%s/%sM", dirname, track_info.songname);
                ret = sceMcDelete(Mport, Mslot, typefile);
                while (!sceMcSync(0, &len, &ret)) {
                    continue;
                }
            }
        }

        track_edit_changed = 0;
    }
    return 1;
}

/*
================
create_Dir

Saves under a new name: makes a directory with seven random letters and the song's name as its title, and
writes the files into it. fname is not used. Returns 1.
================
*/
int create_Dir(char *fname)
{
    int count;
    int i;
    int random;
    int len;
    sceMcIconSys icon;
    char dirname[256];
    char filename[128];
    char matching = 1;
    char filename2part[128];
    u_short sj;
    unsigned char *iconName[3] = { "music1.ico", "music1.ico", "music1.ico" };

    LoadSaveProgress(0);

    memset(dirname, 0, sizeof(dirname));
    memset(filename, 0, sizeof(filename));
    memset(filename2part, 0, sizeof(filename2part));

    while (matching) {
        for (i = 0; i < 7; i++) {
            random = rand() % 26;
            random += 'A';
            filename2part[i] = random;
        }

        strcpy(dirname, LICENCE);
        len = strlen(dirname);

        if (from_jam) {
            dirname[len] = 'J';
        } else {
            dirname[len] = 'M';
        }
        len = strlen(dirname);
        memcpy(dirname + len, filename2part, 7);

        matching = 0;
        for (i = 0; i < 99; i++) {
            if (!strcmp(dirname, (char const *) memcard[Mport].directory[i].EntryName)) {
                matching = 1;
            }
        }
    }

    memset(&icon, 0, sizeof(icon));
    strcpy((char *) icon.Head, "PS2D");
    sj = 0;
    for (count = 0, i = 0; i < strlen(track_info.songname) + 1; i++, count += 2) {
        sj = ascii2sjis(track_info.songname[i]);
        icon.TitleName[count + 1] = (sj & 0xFF00) >> 8;
        icon.TitleName[count] = sj;
    }
    icon.OffsLF = 24;
    icon.TransRate = 96;
    memcpy(icon.BgColor, bgcolor, sizeof(icon.BgColor));
    memcpy(icon.LightDir, lightdir, sizeof(icon.LightDir));
    memcpy(icon.LightColor, lightcol, sizeof(icon.LightColor));
    memcpy(icon.Ambient, iambient, sizeof(icon.Ambient));
    strcpy((char *) icon.FnameView, iconName[0]);
    strcpy((char *) icon.FnameCopy, iconName[1]);
    strcpy((char *) icon.FnameDel, iconName[2]);
    LoadSaveProgress(10);
    MC_create_directory(Mport, Mslot, dirname, icon, "mcdata/music1.ico", NULL, NULL);
    LoadSaveProgress(20);

    memset(dirname, 0, sizeof(dirname));
    strcpy(dirname, LICENCE);
    len = strlen(dirname);
    if (from_jam) {
        dirname[len] = 'J';
    } else {
        dirname[len] = 'M';
    }
    len = strlen(dirname);
    memcpy(dirname + len, filename2part, 7);
    if (write_file(dirname)) {
        return 1;
    }
    return 0;
}

/*
================
load_routine

Shows that the game is loading and leaves the load itself to memcard_loop, a few frames later.
================
*/
void load_routine(void)
{
    kill_message();
    if (curr_card == 0) {
        show_message(Translate(281), 0, 0, -1, -1, NULL, NULL);
    } else {
        show_message(Translate(244), 0, 0, -1, -1, NULL, NULL);
    }
    LoadSaveProgress(0);

    wait_frame = 2;
    mem_mode = 14;
    wait_frame_mode = 3;
    cd_flag = curr_card == 0;
}

/*
================
load_questions

Loads the chosen file, but asks first if unsaved work would be lost.
================
*/
void load_questions(void)
{
    if (chosen_file < 0) {
        show_message(Translate(229), 1, 0, -1, -1, NULL, NULL);
        return;
    }
    if (track_edit_changed && !append_flag) {
        if (curr_load_type == 1) {
            show_message(Translate(221), 1, 1, -1, -1, NULL, load_routine);
        } else if (curr_load_type == 2) {
            show_message(Translate(222), 1, 1, -1, -1, NULL, load_routine);
        } else {
            show_message(Translate(223), 1, 1, -1, -1, NULL, load_routine);
        }
        return;
    }
    load_routine();
}

/*
================
load_the_jukebox

Starts to play the jukebox's list from its first file.
================
*/
void load_the_jukebox(void)
{
    JUKEBOX_MODE = 2;
    current_jukebox_file = 0;
    play_next_juke_file();
}

/*
================
load_file

The load button: loads the chosen file, or starts the jukebox.
================
*/
void load_file(MENU *menu)
{
    if (from_options) {
        return;
    }
    if (JUKEBOX_MODE) {
        if (track_edit_changed) {
            if (curr_load_type == 1) {
                show_message(Translate(221), 1, 1, -1, -1, NULL, load_the_jukebox);
            } else if (curr_load_type == 2) {
                show_message(Translate(222), 1, 1, -1, -1, NULL, load_the_jukebox);
            } else {
                show_message(Translate(223), 1, 1, -1, -1, NULL, load_the_jukebox);
            }
        } else {
            load_the_jukebox();
        }
        return;
    }

    SoundFXPlay(15);
    append_flag = 0;
    load_questions();
}

/*
================
append_load_file

The append button: loads the chosen file after the end of the song.
================
*/
void append_load_file(void)
{
    if (JUKEBOX_MODE) {
        return;
    }
    if (from_jam) {
        return;
    }
    if (from_options) {
        return;
    }
    SoundFXPlay(15);
    append_flag = 1;
    load_questions();
}

/*
================
Sort_Into_Order

Reads the titles of the files on the card and sorts the files by them.
================
*/
void Sort_Into_Order(void)
{
    int ret;
    int fd;
    int i;
    int u;
    int count;
    int swaps;
    u_short sj;
    char iconsys_name[256];
    sceMcTblGetDir temp_entry;
    char temp_real_name[128];

    for (i = 0; i < memcard[Mport].files_on_card; i++) {
        sprintf(iconsys_name, "%s/icon.sys", memcard[Mport].directory[i].EntryName);
        ret = sceMcOpen(Mport, Mslot, iconsys_name, 3);
        while (!sceMcSync(0, NULL, &ret)) {
        }
        if (ret < 0) {
            continue;
        }
        fd = ret;
        ret = sceMcRead(fd, &icons[i], sizeof(icons[i]));
        while (!sceMcSync(0, NULL, &ret)) {
        }
        sceMcSync(0, NULL, &ret);
        sceMcClose(fd);
        while (!sceMcSync(0, NULL, &ret)) {
        }

        for (u = count = 0; count < strlen((char const *) icons[i].TitleName); u++, count += 2) {
            sj = icons[i].TitleName[count + 1] << 8;
            sj |= icons[i].TitleName[count];
            real_name[i][u] = sjis2asc(sj);
        }
        real_name[i][u] = '\0';
    }

    while (1) {
        swaps = 0;
        for (i = 0; i < memcard[Mport].files_on_card - 1; i++) {
            if (strcasecmp(real_name[i], real_name[i + 1]) > 0) {
                memcpy(&temp_entry, &memcard[Mport].directory[i], sizeof(temp_entry));
                memcpy(&memcard[Mport].directory[i], &memcard[Mport].directory[i + 1],
                        sizeof(memcard[Mport].directory[i]));
                memcpy(&memcard[Mport].directory[i + 1], &temp_entry, sizeof(memcard[Mport].directory[i + 1]));

                memcpy(temp_real_name, real_name[i], sizeof(temp_real_name));
                memcpy(real_name[i], real_name[i + 1], sizeof(real_name[i]));
                memcpy(real_name[i + 1], temp_real_name, sizeof(real_name[i + 1]));

                swaps++;
            }
        }
        if (swaps == 0) {
            break;
        }
    }
}

/*
================
Get_Directory

Asks for the type and the free space of the card and lists the game's files of the current kind (music, jam or
configuration) on it, sorted by name. Returns 1, or 0 if the card couldn't be read.
================
*/
int Get_Directory()
{
    int i;
    char s[64];

    sceMcGetInfo(Mport, Mslot, &memcard[Mport].type, &memcard[Mport].free_space, &memcard[Mport].format);
    if (!sceMcSync(0, NULL, &memcard[Mport].result)) {
        return 0;
    }

    for (i = 0; i < 99; i++) {
        strcpy((char *) memcard[Mport].directory[i].EntryName, " ");
    }

    memset(s, 0, sizeof(s));
    if (use_debug_licence) {
        strcpy(s, "BESLES-12345");
    } else {
        strcpy(s, LICENCE);
    }
    i = strlen(s);

    if (from_jam) {
        s[i] = 'J';
        i++;
    } else if (from_options) {
        s[i] = 'C';
        i++;
    } else {
        s[i] = 'M';
        i++;
    }
    s[i] = '*';

    sceMcGetDir(Mport, Mslot, s, 0, 99, memcard[Mport].directory);
    sceMcSync(0, NULL, &memcard[Mport].result);

    memcard[Mport].files_on_card = 0;
    if (memcard[Mport].result < 0) {
        return 0;
    }
    memcard[Mport].files_on_card = memcard[Mport].result;

    Sort_Into_Order();

    return 1;
}

/*
================
Check_Memory_Card

Asks what is in the current slot and notes it in memcard[Mport]. For another card than at the last look it
sets mem_mode to 2, so that the files are listed, and to 0 if there is no formatted card. Returns 1 if there
is one.
================
*/
int Check_Memory_Card(void)
{
    int ret;

    ret = sceMcGetInfo(Mport, Mslot, NULL, NULL, &memcard[Mport].format);
    if (ret) {
        return 0;
    }
    if (!sceMcSync(0, NULL, &memcard[Mport].result)) {
        return 0;
    }

    if ((memcard[Mport].format == 0 && memcard[Mport].result == 0) || memcard[Mport].result == -2) {
        clear_card_information();
        memcard[Mport].card_present = 1;
        mem_mode = 0;
        return 0;
    } else if (memcard[Mport].result == 0) {
        memcard[Mport].card_present = 1;
        return 1;
    } else if (memcard[Mport].result == -1) {
        clear_card_information();
        sceMcGetInfo(Mport, Mslot, &memcard[Mport].type, &memcard[Mport].free_space, &memcard[Mport].format);
        if (!sceMcSync(0, NULL, &memcard[Mport].result)) {
            return 0;
        }
        memcard[Mport].card_present = 1;
        mem_mode = 2;
        return 1;
    } else {
        clear_card_information();
        memcard[Mport].card_present = 0;
        mem_mode = 0;
        return 0;
    }
    return 0;    // never reached, but the original has the code
}

/*
================
draw_icon_preview

Draws the turning icon of the chosen file in the preview window.
================
*/
void draw_icon_preview(void)
{
    SetScissor(mcx + memcard_positions.icon_preview.x, mcy + memcard_positions.icon_preview.y,
            mcx + memcard_positions.icon_preview.x + memcard_positions.icon_preview.w,
            mcy + memcard_positions.icon_preview.y + memcard_positions.icon_preview.h);
    icon_loop();
    SetScissor(0, 0, 639, 255);
}

/*
================
draw_load_pop

Draws the screen's window, and the jukebox's mark while files are chosen for it.
================
*/
void draw_load_pop(void)
{
    int x;
    int y;
    int dx = 0;
    int dy = 0;

    x = 320 - loadpop.origw / 2;
    y = 128 - loadpop.origh / 2;
    AlphaSendToVRAM(&loadpop);
    TransTexturedSprite(&loadpop, x << 4, y << 4, loadpop.origw << 4, loadpop.origh << 4, 128, 128, 128, 0, 0,
            loadpop.origw << 4, loadpop.origh << 4, 600);

    if (JUKEBOX_MODE == 1) {
        dx = dy = -30;
        if (currSkin == 2) {
            dx = 53;
            dy = 29;
        }
        if (currSkin == 3) {
            dx = 76;
            dy = 29;
        }
        if (currSkin == 0) {
            dx = 44;
            dy = 73;
        }
        if (currSkin == 8) {
            dx = 58;
            dy = 36;
        }
        if (currSkin == 1) {
            dx = 89;
            dy = 44;
        }
        if (currSkin == 4) {
            dx = 23;
            dy = 32;
        }
        if (currSkin == 9) {
            dx = 75;
            dy = 43;
        }
        if (currSkin == 6) {
            dx = 35;
            dy = 38;
        }
        if (currSkin == 7) {
            dx = 104;
            dy = 49;
        }
        if (currSkin == 5) {
            dx = 19;
            dy = 32;
        }
        AlphaSendToVRAM(&loadjuke);
        TransTexturedSprite(&loadjuke, (x + dx) << 4, (y + dy) << 4, loadjuke.origw << 4, loadjuke.origh << 4, 128, 128,
                128, 0, 0, loadjuke.origw << 4, loadjuke.origh << 4, 601);
        AlphaFreeVRAM(&loadjuke);
    }
    AlphaFreeVRAM(&loadpop);
}

/*
================
exit_memcard

Leaves the screen for the one it was opened from.
================
*/
void exit_memcard(void)
{
    if (draw_icon) {
        freeicon();
        draw_icon = 0;
    }

    mem_pop = 0;

    if (from_main_track) {
        gamemode = menu_loop;
        BtnMenu->focus = 1;
        AnimCancelHold(10, &ai);

        if (message.message_up == 0) {
            update_pointer_pos(main_positions.loadsave.w / 2 + main_positions.loadsave.x,
                    main_positions.loadsave.h / 2 + main_positions.loadsave.y);
        }
    } else if (from_jam) {
        gamemode = jam_loop;
    } else if (from_options) {
        gamemode = options_loop;
        mem_mode = 0;
        update_pointer_pos(sc_button->x + sc_button->w / 2, sc_button->y + sc_button->h);
        BtnMenu->focus = 1;
        option_menu->focus = 1;
    }
}

/*
================
exit_memcard_sfx

The exit button: leaves the screen with a sound.
================
*/
void exit_memcard_sfx(void)
{
    SoundFXPlay(17);
    exit_memcard();
}

/*
================
init_get_file_name

Goes on to the file name entry. A configuration needs no name and is saved at once.
================
*/
void init_get_file_name(void)
{
    if (from_options) {
        paddata.OFFJOYRb = 0;
        mem_mode = 5;
        return;
    }
    if (mem_card) {
        mem_card->focus = 0;
    }
    if (currdir) {
        currdir->focus = 0;
    }
    mem_mode = 7;
    name_changed = 0;
    popup_mode = 9;
    enter_song_name = 1;
    init_label_entry_size(16);
}

/*
================
overwrite_the_file

The OK to overwrite a file.
================
*/
void overwrite_the_file(void)
{
    if (mem_card) {
        mem_card->focus = 1;
    }
    if (currdir) {
        currdir->focus = 1;
    }
    mem_mode = 4;
}

/*
================
wait_for_file_name_entry

Waits for the file name. Then asks whether to overwrite a file of that name, or goes on to the save.
================
*/
void wait_for_file_name_entry(void)
{
    int i;
    char alreadythere;

    if (curr_card == 0) {
        return;
    }

    if (popup_mode == -1 && name_changed == 0) {
        paddata.OFFPADRup = 0;
        if (mem_card) {
            mem_card->focus = 1;
        }
        if (currdir) {
            currdir->focus = 1;
        }
        mem_mode = 0;
    } else if (popup_mode == -1 && name_changed == 1) {
        strcpy(loadfile, track_info.songname);

        alreadythere = 0;
        for (i = 0; i < 99; i++) {
            if (!strcmp(real_name[i], track_info.songname)) {
                alreadythere = 1;
                break;
            }
        }
        if (alreadythere == 1) {
            memset(overwritename, 0, sizeof(overwritename));
            strcpy(overwritename, (char const *) memcard[Mport].directory[i].EntryName);
            show_message(Translate(224), 1, 1, -1, -1, init_get_file_name, overwrite_the_file);
        } else {
            if (mem_card) {
                mem_card->focus = 1;
            }
            if (currdir) {
                currdir->focus = 1;
            }
            mem_mode = 5;
        }
    }
}

/*
================
prepare_to_format

The OK to format: shows a message and leaves the format to memcard_loop, a few frames later.
================
*/
void prepare_to_format(void)
{
    show_message(Translate(241), 0, 0, -1, -1, NULL, NULL);
    message.x = xto;    // the box doesn't slide in

    wait_frame = 2;
    wait_frame_mode = 13;
    mem_mode = 14;
}

/*
================
format_card

Formats the card in the current slot and then goes on to the file name entry.
================
*/
void format_card(void)
{
    int ret;

    // nothing looks at ret, so a format that fails isn't noticed
    sceMcFormat(Mport, Mslot);
    sceMcSync(0, NULL, &ret);
    kill_message();

    sceMcGetInfo(Mport, Mslot, &memcard[Mport].type, &memcard[Mport].free_space, &memcard[Mport].format);
    if (!sceMcSync(0, NULL, &memcard[Mport].result)) {
        return;
    }
    init_get_file_name();
}

/*
================
save_file

The save button: checks that there is something to save, a card to save on and room on it. Offers to format a
card that isn't formatted.
================
*/
void save_file(void)
{
    if (JUKEBOX_MODE) {
        return;
    }
    SoundFXPlay(15);
    paddata.OFFJOYRb = 0;

    if (curr_card == 0) {
        show_message(Translate(228), 1, 0, -1, -1, NULL, NULL);
        return;
    }
    if (memcard[Mport].card_present == 0) {
        show_message(Translate(271), 1, 0, -1, -1, NULL, NULL);
        return;
    }
    if (from_options == 0) {
        if (curr_save_type == 1 && nr_samples == 0) {
            show_message(Translate(231), 1, 0, -1, -1, NULL, NULL);
            return;
        }

        if (curr_save_type == 2 && vid_size == 0) {
            show_message(Translate(232), 1, 0, -1, -1, NULL, NULL);
            return;
        }

        if (curr_save_type == 3 && vid_size == 0 && nr_samples == 0) {
            show_message(Translate(233), 1, 0, -1, -1, NULL, NULL);
            return;
        }

        if (curr_save_type == 3 && nr_samples == 0) {
            show_message(Translate(231), 1, 0, -1, -1, NULL, NULL);
            return;
        }

        if (curr_save_type == 3 && vid_size == 0) {
            show_message(Translate(232), 1, 0, -1, -1, NULL, NULL);
            return;
        }
    }

    if (memcard[Mport].format == 0) {
        show_message(Translate(239), 1, 1, -1, -1, NULL, prepare_to_format);
        return;
    }
    if (!Check_Memcard_Space()) {
        show_message(Translate(227), 1, 0, -1, -1, NULL, NULL);
        return;
    }
    init_get_file_name();
}

/*
================
delete_file

The delete button.
================
*/
void delete_file(void)
{
    if (JUKEBOX_MODE) {
        return;
    }
    if (from_options) {
        return;
    }
    SoundFXPlay(15);

    if (curr_card == 0) {
        show_message(Translate(260), 1, 0, -1, -1, NULL, NULL);
        return;
    }
    if (chosen_file < 0) {
        show_message(Translate(230), 1, 0, -1, -1, NULL, NULL);
        return;
    }
    mem_mode = 6;
}

/*
================
change_card_up

Goes to the next source: the game disc, slot 1, slot 2.
================
*/
void change_card_up(void)
{
    if (COVERMOUNT_DEMO) {
        show_message(Translate(389), 1, 0, 320 - messpop.origw / 2, 128 - messpop.origh / 2, NULL, NULL);
        return;
    }
    SoundFXPlay(15);

    if (curr_card > 1) {
        curr_card = 0;
    } else {
        curr_card++;
    }
    if (from_options && curr_card == 0) {
        curr_card = 1;
    }
    clear_card_information();

    switch (curr_card) {
    case 0:
        mem_mode = 0;
        Mport = 0;
        break;
    case 1:
        mem_mode = 1;
        Mport = 0;
        break;
    case 2:
        mem_mode = 1;
        Mport = 1;
        break;
    }

    mem_frame_count = 0;
}

/*
================
change_card_down

Goes to the source before.
================
*/
void change_card_down(void)
{
    if (COVERMOUNT_DEMO) {
        show_message(Translate(389), 1, 0, 320 - messpop.origw / 2, 128 - messpop.origh / 2, NULL, NULL);
        return;
    }
    SoundFXPlay(15);

    if (curr_card <= 0) {
        curr_card = 2;
    } else {
        curr_card--;
    }
    if (from_options && curr_card == 0) {
        curr_card = 2;
    }
    clear_card_information();

    switch (curr_card) {
    case 0:
        mem_mode = 0;
        Mport = 0;
        break;
    case 1:
        mem_mode = 1;
        Mport = 0;
        break;
    case 2:
        mem_mode = 1;
        Mport = 1;
        break;
    }

    mem_frame_count = 0;
}

/*
================
scroll_file_up

Scrolls the file list up by one row of four.
================
*/
void scroll_file_up(void)
{
    int i;
    int count;
    CELL *set_cell;

    if (!currdir) {
        return;
    }
    if (!topcell) {
        return;
    }
    SoundFXPlay(15);

    set_cell = currdir->cell;
    while (set_cell) {
        set_cell->x = 0;
        set_cell->y = 0;
        set_cell = set_cell->nextcell;
    }

    count = 0;
    while (count < 4) {
        if (!topcell->prevcell) {
            break;
        }
        topcell = topcell->prevcell;
        count++;
    }

    if (count == 4) {
        currentrow--;
        if (currentrow < 0) {
            currentrow = 0;
        }
    }

    set_cell = topcell;
    for (i = 0; i < 16; i++) {
        if (!set_cell) {
            break;
        }
        set_cell->x = mcx + memcard_positions.icon[i].x;
        set_cell->y = mcy + memcard_positions.icon[i].y;
        set_cell->w = 24;
        set_cell->h = 12;
        set_cell = set_cell->nextcell;
    }
}

/*
================
scroll_file_down

Scrolls the file list down by one row of four.
================
*/
void scroll_file_down(void)
{
    int i;
    int count;
    CELL *set_cell;

    if (!currdir) {
        return;
    }
    if (!topcell) {
        return;
    }
    SoundFXPlay(15);

    set_cell = currdir->cell;
    while (set_cell) {
        set_cell->x = 0;
        set_cell->y = 0;
        set_cell = set_cell->nextcell;
    }

    count = 0;
    set_cell = topcell;
    while (set_cell) {
        set_cell = set_cell->nextcell;
        count++;
    }

    if (count > 16) {
        for (i = 0; i < 4; i++) {
            topcell = topcell->nextcell;
        }
        currentrow++;
        if (currentrow >= numrows) {
            currentrow = numrows - 1;
        }
        if (currentrow < 0) {
            currentrow = 0;
        }
    }

    set_cell = topcell;
    for (i = 0; i < 16; i++) {
        if (!set_cell) {
            break;
        }
        set_cell->x = mcx + memcard_positions.icon[i].x;
        set_cell->y = mcy + memcard_positions.icon[i].y;
        set_cell->w = 24;
        set_cell->h = 12;
        set_cell = set_cell->nextcell;
    }
}

/*
================
clear_jukebox_list

Empties the jukebox's list.
================
*/
void clear_jukebox_list(void)
{
    int i;

    for (i = 0; i < 100; i++) {
        jukebox_list[i].empty = 1;
    }
}

/*
================
jukebox_mode

The jukebox button: starts or stops the choice of files for the jukebox.
================
*/
void jukebox_mode(void)
{
    if (from_jam) {
        return;
    }
    if (from_options) {
        return;
    }
    SoundFXPlay(15);

    if (JUKEBOX_MODE == 0) {
        JUKEBOX_MODE = 1;
        clear_jukebox_list();
    } else if (JUKEBOX_MODE == 1) {
        JUKEBOX_MODE = 0;
    }
    chosen_file = -1;
}

/*
================
print_the_file_sizes

Writes the source with its free space, and the type icons and sizes, in kilobytes, of the chosen file and of
what would be saved.
================
*/
void print_the_file_sizes(void)
{
    char s[20];
    int idx = 0;

    FontColour(&mainfont, 128, 128, 128);
    if (currSkin == 3) {
        FontColour(&mainfont, 0, 0, 0);
    }
    if (currSkin == 7) {
        FontColour(&mainfont, 0, 0, 0);
    }
    if (currSkin == 9) {
        FontColour(&mainfont, 0, 0, 0);
    }
    switch (curr_card) {
    case 0:
        strcpy(s, Translate(207));
        break;
    case 1:
        sprintf(s, "%s 1", Translate(95));
        break;
    case 2:
        sprintf(s, "%s 2", Translate(95));
        break;
    }
    FontCentre(&mainfont, s, mcx + memcard_positions.source.x,
            mcx + memcard_positions.source.x + memcard_positions.source.w, mcy + memcard_positions.source.y - 2, 650,
            1.0f, 0);
    sprintf(s, "%d %s", memcard[Mport].free_space, Translate(335));
    FontCentre(&mainfont, s, mcx + memcard_positions.memcard_free.x,
            mcx + memcard_positions.memcard_free.x + memcard_positions.memcard_free.w,
            mcy + memcard_positions.memcard_free.y - 2, 650, 1.0f, 0);

    if (chosen_file >= 0 && JUKEBOX_MODE == 0) {
        switch (curr_load_type) {
        case 1:
            idx = 120;
            sprintf(s, "%d %s", load_song_size / 1024 + 1, Translate(336));
            break;
        case 2:
            idx = 121;
            sprintf(s, "%d %s", load_vid_size / 1024 + 1, Translate(336));
            break;
        case 3:
            idx = 122;
            sprintf(s, "%d %s", load_song_size / 1024 + 2 + load_vid_size / 1024, Translate(336));
            break;
        case 4:
            idx = 118;
            sprintf(s, "%d %s", load_jam_size / 1024 + 1, Translate(336));
            break;
        case 5:
            idx = 119;
            // the jam itself isn't counted
            sprintf(s, "%d %s", load_jamrec_size / 1024 + 1, Translate(336));
            break;
        case 6:
            idx = 117;
            sprintf(s, "%d %s", 1, Translate(336));
            break;
        }
        FontColour(&mainfont, 128, 128, 128);
        if (currSkin == 7) {
            FontColour(&mainfont, 0, 0, 0);
        }
        if (currSkin == 9) {
            FontColour(&mainfont, 0, 0, 0);
        }
        if (currSkin == 3) {
            FontColour(&mainfont, 0, 0, 0);
        }
        FontCentre(&mainfont, s, mcx + memcard_positions.filesize_oncard.x,
                mcx + memcard_positions.filesize_oncard.x + memcard_positions.filesize_oncard.w,
                mcy + memcard_positions.filesize_oncard.y - 2, 650, 1.0f, 0);

        TexturedSpritePacket(FontTex, (mcx + memcard_positions.load_type.x) << 4,
                (mcy + memcard_positions.load_type.y) << 4, memcard_positions.load_type.w << 4,
                memcard_positions.load_type.h << 4, 128, 128, 128, vitems[idx].x << 4, vitems[idx].y << 4,
                (vitems[idx].x + vitems[idx].w) << 4, (vitems[idx].y + vitems[idx].h) << 4, 650);
    }

    if (JUKEBOX_MODE == 0) {
        switch (curr_save_type) {
        case 1:
            idx = 120;
            break;
        case 2:
            idx = 121;
            break;
        case 3:
            idx = 122;
            break;
        case 4:
            idx = 118;
            break;
        case 5:
            idx = 119;
            break;
        case 6:
            idx = 117;
            break;
        }
        sprintf(s, "%d %s", save_size / 1024 + 1, Translate(336));

        FontColour(&mainfont, 128, 128, 128);
        if (currSkin == 7) {
            FontColour(&mainfont, 0, 0, 0);
        }
        if (currSkin == 9) {
            FontColour(&mainfont, 0, 0, 0);
        }
        if (currSkin == 3) {
            FontColour(&mainfont, 0, 0, 0);
        }
        FontCentre(&mainfont, s, mcx + memcard_positions.filesize_tosave.x,
                mcx + memcard_positions.filesize_tosave.x + memcard_positions.filesize_tosave.w,
                mcy + memcard_positions.filesize_tosave.y - 2, 650, 1.0f, 0);

        TexturedSpritePacket(FontTex, (mcx + memcard_positions.save_type.x) << 4,
                (mcy + memcard_positions.save_type.y) << 4, memcard_positions.save_type.w << 4,
                memcard_positions.save_type.h << 4, 128, 128, 128, vitems[idx].x << 4, vitems[idx].y << 4,
                (vitems[idx].x + vitems[idx].w) << 4, (vitems[idx].y + vitems[idx].h) << 4, 650);
    }
}

/*
================
Get_The_Save_Sizes

Counts the samples of the song, picks the save type from what there is, and works out what the save would take
on the card. Three icons are counted, though create_Dir writes one.
================
*/
void Get_The_Save_Sizes(void)
{
    int i;

    song_size = 0;
    vid_size = 0;
    jam_size = 0;
    jam_rec_size = 0;
    save_size = 0;

    nr_samples = 0;
    for (i = 1; i < 99; i++) {
        if (instrument[i].inst_nr > 0) {
            nr_samples++;
        }
    }

    if (from_jam) {
        jam_size = Get_Template_Save_Size();
        jam_rec_size = Get_Record_Save_Size();

        save_size += jam_size;
        save_size += jam_rec_size;

        curr_save_type = 4;
        if (jam_rec_size > 0) {
            curr_save_type = 5;
        }
        // the icons, icon.sys and the type file
        if (save_size > 0) {
            save_size += WadPositionFile("mcdata/music1.ico");
            save_size += WadPositionFile("mcdata/music2.ico");
            save_size += WadPositionFile("mcdata/music3.ico");
            save_size += sizeof(sceMcIconSys) + 4;
        }
    } else {
        song_size = SS_get_song_save_size();
        vid_size = render_get_save_size();

        if (nr_samples > 0 && vid_size > 0) {
            curr_save_type = 3;
            save_size = song_size + vid_size;

            if (save_size > 0) {
                save_size += WadPositionFile("mcdata/music1.ico");
                save_size += WadPositionFile("mcdata/music2.ico");
                save_size += WadPositionFile("mcdata/music3.ico");
                save_size += sizeof(sceMcIconSys) + 4;
            }
        } else if (vid_size > 0) {
            curr_save_type = 2;
            save_size = vid_size;

            if (save_size > 0) {
                save_size += WadPositionFile("mcdata/music1.ico");
                save_size += WadPositionFile("mcdata/music2.ico");
                save_size += WadPositionFile("mcdata/music3.ico");
                save_size += sizeof(sceMcIconSys) + 4;
            }
        } else {
            curr_save_type = 1;
            save_size = song_size;

            if (nr_samples > 0) {
                save_size += WadPositionFile("mcdata/music1.ico");
                save_size += WadPositionFile("mcdata/music2.ico");
                save_size += WadPositionFile("mcdata/music3.ico");
                save_size += sizeof(sceMcIconSys) + 4;
            }
        }
    }
}

/*
================
do_memcard_shortcuts

The direction buttons of the pad: left and right change the source, up and down scroll the list.
================
*/
void do_memcard_shortcuts(void)
{
    if (message.message_up == 0 && popup_mode != 9) {
        if (COVERMOUNT_DEMO == 0) {
            if (paddata.ONPADLleft) {
                change_card_down();
            }
            if (paddata.ONPADLright) {
                change_card_up();
            }
        }

        if (paddata.ONPADLup) {
            scroll_file_up();
        }
        if (paddata.ONPADLdown) {
            scroll_file_down();
        }
    }
}

/*
================
draw_memcard_screen

Draws a frame of the screen over the screen it was opened from, which is darkened. During a load it only
darkens.
================
*/
void draw_memcard_screen(void)
{
    if (from_options) {
        options_loop();
    } else if (from_main_track) {
        Draw_Screen();
        process_track_headers();
        Draw_Track_Border();
    } else {
        jam_loop();
    }

    if (fade < 63) {
        fade += 12;
    }
    RectPacketShaded(0, 0, 10240, 4096, 599, 0, 0, 0, 0, 0, 0, fade, fade);

    if (mem_mode != 3 && wait_frame_mode != 3) {
        draw_load_pop();
        if (draw_icon && message.message_up == 0) {
            draw_icon_preview();
        }
        print_the_file_sizes();
        if (curr_card == 0) {
            show_cd_directory();
        } else {
            show_directory();
        }
    }
}

/*
================
LoadSaveProgress

Shows a bar at this percentage in the message box, over frames of its own, until the box is in place.
================
*/
void LoadSaveProgress(int percent)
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
        draw_memcard_screen();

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

            FontCentre(&mainfont, loadfile, x, x + w, y - 17, 18002, 1.0f, 0);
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
memcard_loop

The screen's frame. Runs the menu and watches the card; mem_mode says what is to be done next.
================
*/
void memcard_loop(void)
{
    int wnk;

    if (demo_running == 0) {
        process_menu(mem_card, 1, &paddata);
        if (gamemode != memcard_loop) {
            return;
        }
        do_memcard_shortcuts();
    }

    draw_memcard_screen();
    update_pointer();

    if (delay_options > 0) {
        delay_options--;
        return;
    }
    if (demo_running == 0) {
        if (popup_mode == 9) {
            if (draw_icon) {
                freeicon();
                draw_icon = 0;
            }
            enter_label();
        } else if (message.message_up == 0) {
            if (mem_frame_count % 50 == 0 && curr_card) {
                Check_Memory_Card();
            }
            mem_frame_count++;
        }

        if (curr_card > 0 && JUKEBOX_MODE != 2) {
            FontColour(&mainfont, 128, 128, 128);
            if (currSkin == 7) {
                FontColour(&mainfont, 0, 0, 0);
            }
            if (currSkin == 9) {
                FontColour(&mainfont, 0, 0, 0);
            }
            if (currSkin == 3) {
                FontColour(&mainfont, 0, 0, 0);
            }
            if (memcard[Mport].type == 1) {
                FontCentre(&mainfont, Translate(209), mcx + memcard_positions.file_name.x,
                        mcx + memcard_positions.file_name.x + memcard_positions.file_name.w,
                        mcy + memcard_positions.file_name.y - 2, 1950, 1.0f, 0);
            } else if (mem_mode == 1 || mem_mode == 2) {
                FontCentre(&mainfont, Translate(259), mcx + memcard_positions.file_name.x,
                        mcx + memcard_positions.file_name.x + memcard_positions.file_name.w,
                        mcy + memcard_positions.file_name.y - 2, 1950, 1.0f, 0);
            } else if (memcard[Mport].card_present == 0) {
                FontCentre(&mainfont, Translate(208), mcx + memcard_positions.file_name.x,
                        mcx + memcard_positions.file_name.x + memcard_positions.file_name.w,
                        mcy + memcard_positions.file_name.y - 2, 1950, 1.0f, 0);
            }
        }
    }
    switch (mem_mode) {
    case 1:    // look at the card
        if (Check_Memory_Card()) {
            mem_mode = 2;
            show_dir = 0;
        }
        break;
    case 2:    // list its files
        // RULE-EXCEPTION: R25, the original passes two arguments that Get_Directory doesn't take
        if (Get_Directory(Mport, Mslot)) {
            mem_mode = 8;
            show_dir = 1;
        }
        break;
    case 8:    // read the files' names and types
        if (read_iconsys()) {
            mem_mode = 0;
        }
        break;
    case 11:    // show the chosen file's icon
        load_anim(chosen_file, (char *) icons[chosen_file].FnameView);
        mem_mode = 0;
        break;
    case 12:    // take the icon away, then show the next one
        if (draw_icon == 0) {
            if (chosen_file >= 0) {
                mem_mode = 11;
            } else {
                mem_mode = 0;
            }
            break;
        }
        freeicon();
        draw_icon = 0;
        break;
    case 13:    // format the card
        format_card();
        break;
    case 7:    // the file name entry
        wait_for_file_name_entry();
        break;
    case 3:    // load
        wnk = read_file();
        exit_memcard();

        if (wnk <= 0) {
            BtnMenu->focus = 0;
        }

        if (JUKEBOX_MODE == 2) {
            if (wnk <= 0) {
                play_next_juke_file();
            } else {
                init_song();
                render_init(1);
                mem_mode = 0;
            }
        } else {
            mem_mode = 0;
        }
        break;
    case 5:    // save the configuration, or save under a new name
        if (from_options) {
            save_configurations();
            break;
        }
        if (message.message_up == 0) {
            show_message(Translate(240), 0, 0, 320 - messpop.origw / 2, 120 - messpop.origh / 2, NULL, NULL);
        } else if (create_Dir(track_info.songname)) {
            kill_message();
            exit_memcard();
        }
        break;
    case 4:    // overwrite a file
        if (message.message_up == 0) {
            show_message(Translate(240), 0, 0, 320 - messpop.origw / 2, 120 - messpop.origh / 2, NULL, NULL);
        } else if (write_file(overwritename)) {
            kill_message();
            exit_memcard();
        }
        break;
    case 6:    // ask before the delete
        delete_chosen_file(currdir);
        break;
    case 9:    // wait for the answer
        break;
    case 14:    // wait some frames
        wait_frame_update();
        break;
    }
}

/*
================
save_type_left

Goes to the save type before, within those of the screen the save comes from.
================
*/
void save_type_left(void)
{
    if (JUKEBOX_MODE) {
        return;
    }
    if (from_options) {
        return;
    }
    SoundFXPlay(15);

    curr_save_type--;
    if (from_main_track && curr_save_type <= 0) {
        curr_save_type = 1;
    }
    if (from_main_track && curr_save_type >= 4) {
        curr_save_type = 3;
    }
    if (from_jam && curr_save_type < 4) {
        curr_save_type = 4;
    }
    if (from_jam && curr_save_type >= 6) {
        curr_save_type = 5;
    }

    save_size = 0;
    switch (curr_save_type) {
    case 1:
        save_size = song_size;
        break;
    case 2:
        save_size = vid_size;
        break;
    case 3:
        save_size = song_size + vid_size;
        break;
    case 4:
        save_size = jam_size;
        break;
    case 5:
        save_size = jam_size + jam_rec_size;
        break;
    }
    if (save_size > 0) {
        save_size += WadPositionFile("mcdata/music1.ico");
        save_size += WadPositionFile("mcdata/music2.ico");
        save_size += WadPositionFile("mcdata/music3.ico");
        save_size += sizeof(sceMcIconSys) + 4;
    }
}

/*
================
save_type_right

Goes to the next save type.
================
*/
void save_type_right(void)
{
    if (JUKEBOX_MODE) {
        return;
    }
    if (from_options) {
        return;
    }
    SoundFXPlay(15);

    curr_save_type++;
    if (from_main_track && curr_save_type <= 0) {
        curr_save_type = 1;
    }
    if (from_main_track && curr_save_type >= 4) {
        curr_save_type = 3;
    }
    if (from_jam && curr_save_type < 4) {
        curr_save_type = 4;
    }
    if (from_jam && curr_save_type >= 6) {
        curr_save_type = 5;
    }

    save_size = 0;
    switch (curr_save_type) {
    case 1:
        save_size = song_size;
        break;
    case 2:
        save_size = vid_size;
        break;
    case 3:
        save_size = song_size + vid_size;
        break;
    case 4:
        save_size = jam_size;
        break;
    case 5:
        save_size = jam_size + jam_rec_size;
        break;
    }
    if (save_size > 0) {
        save_size += WadPositionFile("mcdata/music1.ico");
        save_size += WadPositionFile("mcdata/music2.ico");
        save_size += WadPositionFile("mcdata/music3.ico");
        save_size += sizeof(sceMcIconSys) + 4;
    }
}

/*
================
load_type_left

Goes to the load type before, among what the chosen file holds.
================
*/
void load_type_left(void)
{
    if (JUKEBOX_MODE) {
        return;
    }
    if (from_options) {
        return;
    }
    if (chosen_file < 0) {
        return;
    }

    if (types[chosen_file] == 1 || types[chosen_file] == 2 || types[chosen_file] == 4) {
        curr_load_type = types[chosen_file];
        return;
    }
    SoundFXPlay(15);

    curr_load_type--;
    if (types[chosen_file] == 3 && curr_load_type <= 0) {
        curr_load_type = 1;
    }
    if (types[chosen_file] == 3 && curr_load_type >= 4) {
        curr_load_type = 3;
    }
    if (types[chosen_file] == 5 && curr_load_type < 4) {
        curr_load_type = 4;
    }
    if (types[chosen_file] == 5 && curr_load_type >= 6) {
        curr_load_type = 5;
    }
}

/*
================
load_type_right

Goes to the next load type, among what the chosen file holds.
================
*/
void load_type_right(void)
{
    if (JUKEBOX_MODE) {
        return;
    }
    if (from_options) {
        return;
    }
    if (chosen_file < 0) {
        return;
    }

    if (types[chosen_file] == 1 || types[chosen_file] == 2 || types[chosen_file] == 4) {
        curr_load_type = types[chosen_file];
        return;
    }
    SoundFXPlay(15);

    curr_load_type++;
    if (types[chosen_file] == 3 && curr_load_type <= 0) {
        curr_load_type = 1;
    }
    if (types[chosen_file] == 3 && curr_load_type >= 4) {
        curr_load_type = 3;
    }
    if (types[chosen_file] == 5 && curr_load_type < 4) {
        curr_load_type = 4;
    }
    if (types[chosen_file] == 5 && curr_load_type >= 6) {
        curr_load_type = 5;
    }
}

/*
================
draw_memcard_btn

Draws a button of the screen and sets the hint if the pointer is on it.
================
*/
void draw_memcard_btn(MENU *menu, CELL *cell)
{
    int idx;

    if (cell->dataptr1) {
        idx = (int) cell->dataptr1;
        TexturedSpritePacket(FontTex, cell->x << 4, cell->y << 4, vitems[idx].w << 4, vitems[idx].h << 4, 128, 128, 128,
                vitems[idx].x << 4, vitems[idx].y << 4, (vitems[idx].x + vitems[idx].w) << 4,
                (vitems[idx].y + vitems[idx].h) << 4, 650);
    }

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

    if (popup_mode == -1 && message.message_up == 0) {
        if (cell->action == change_card_up) {
            strcpy(the_hint[0], Translate(299));
        }
        if (cell->action == change_card_down) {
            strcpy(the_hint[0], Translate(299));
        }
        if (cell->action == scroll_file_up && from_options == 0) {
            strcpy(the_hint[0], Translate(300));
        }
        if (cell->action == scroll_file_down && from_options == 0) {
            strcpy(the_hint[0], Translate(300));
        }
        if (cell->action == jukebox_mode && from_jam == 0 && from_options == 0) {
            strcpy(the_hint[0], Translate(179));
        }
        if (cell->action == load_file && JUKEBOX_MODE == 0 && from_options == 0) {
            strcpy(the_hint[0], Translate(175));
        }
        if (cell->action == load_file && JUKEBOX_MODE == 1 && from_options == 0) {
            strcpy(the_hint[0], Translate(180));
        }
        if (JUKEBOX_MODE == 0) {
            if (from_jam == 0 && cell->action == append_load_file && from_options == 0) {
                strcpy(the_hint[0], Translate(176));
            }
            if (cell->action == save_file && from_options == 0) {
                strcpy(the_hint[0], Translate(177));
            }
            if (cell->action == save_file && from_options) {
                strcpy(the_hint[0], Translate(382));
            }
            if (cell->action == delete_file && from_options == 0) {
                strcpy(the_hint[0], Translate(178));
            }
            if (chosen_file >= 0) {
                if (cell->action == load_type_left && from_options == 0) {
                    strcpy(the_hint[0], Translate(301));
                }
                if (cell->action == load_type_right && from_options == 0) {
                    strcpy(the_hint[0], Translate(301));
                }
            }
            if (cell->action == save_type_left && from_options == 0) {
                strcpy(the_hint[0], Translate(302));
            }
            if (cell->action == save_type_right && from_options == 0) {
                strcpy(the_hint[0], Translate(302));
            }
        }
        if (cell->action == exit_memcard_sfx) {
            strcpy(the_hint[0], Translate(41));
        }
    }
}

/*
================
init_memcard

Opens the screen from the main screen, the jam screen or the options: makes its buttons and starts at the
current source.
================
*/
void init_memcard(void)
{
    int i;

    printf("### MEMCARD INIT STARTS\n");

    from_main_track = 0;
    from_jam = 0;
    from_options = 0;
    if (gamemode == menu_loop) {
        from_main_track = 1;
        printf("FROM = MAIN TRACK\n");
    } else if (gamemode == jam_loop) {
        from_jam = 1;
        printf("FROM = JAM SESSION\n");
    } else if (gamemode == options_loop) {
        from_options = 1;
        printf("FROM = OPTIONS\n");
    } else {
        printf("FROM = UNKNOWN\n");
        return;
    }

    if (from_main_track) {
        SoundFXPlay(10);
        AnimPlay(10, 21, &ai);
        BtnMenu->focus = 0;
    }

    use_debug_licence = 0;
    if (from_main_track && paddata.PADselect) {
        use_debug_licence = 1;
    }

    mcx = 320 - loadpop.origw / 2;
    mcy = 128 - loadpop.origh / 2;
    if (mem_card) {
        menu_finish(mem_card);
    }
    mem_card = create_menu("MEMORY CARD", 1, 1, 1, mcx, mcy, Null_fnc, Null_fnc, exit_memcard_sfx,
            load_file, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc,
            Null_fnc, Null_fnc, Null_fnc, 0, 0, 0, 640, 0, 256, 0, 20, 20);
    addcell(mem_card, save_file, 0, memcard_positions.save.w, memcard_positions.save.h, mcx + memcard_positions.save.x,
            mcy + memcard_positions.save.y, NULL, NULL, 4, draw_memcard_btn, NULL, NULL, NULL, NULL, 128, 128, 128, 1,
            0, 2, NULL);
    addcell(mem_card, change_card_up, 0, memcard_positions.source_up.w, memcard_positions.source_up.h,
            mcx + memcard_positions.source_up.x, mcy + memcard_positions.source_up.y, NULL, NULL, 4, draw_memcard_btn,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(mem_card, change_card_down, 0, memcard_positions.source_down.w, memcard_positions.source_down.h,
            mcx + memcard_positions.source_down.x, mcy + memcard_positions.source_down.y, NULL, NULL, 4,
            draw_memcard_btn, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(mem_card, scroll_file_up, 0, memcard_positions.scroll_up.w, memcard_positions.scroll_up.h,
            mcx + memcard_positions.scroll_up.x, mcy + memcard_positions.scroll_up.y, NULL, NULL, 4, draw_memcard_btn,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(mem_card, scroll_file_down, 0, memcard_positions.scroll_down.w, memcard_positions.scroll_down.h,
            mcx + memcard_positions.scroll_down.x, mcy + memcard_positions.scroll_down.y, NULL, NULL, 4,
            draw_memcard_btn, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    if (from_options == 0) {
        addcell(mem_card, load_file, 0, memcard_positions.load.w, memcard_positions.load.h,
                mcx + memcard_positions.load.x, mcy + memcard_positions.load.y, NULL, NULL, 4, draw_memcard_btn, NULL,
                NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
        addcell(mem_card, append_load_file, 0, memcard_positions.append.w, memcard_positions.append.h,
                mcx + memcard_positions.append.x, mcy + memcard_positions.append.y, NULL, NULL, 4, draw_memcard_btn,
                NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
        addcell(mem_card, jukebox_mode, 0, memcard_positions.jukebox.w, memcard_positions.jukebox.h,
                mcx + memcard_positions.jukebox.x, mcy + memcard_positions.jukebox.y, NULL, NULL, 4, draw_memcard_btn,
                NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
        addcell(mem_card, delete_file, 0, memcard_positions.delete.w, memcard_positions.delete.h,
                mcx + memcard_positions.delete.x, mcy + memcard_positions.delete.y, NULL, NULL, 4, draw_memcard_btn,
                NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
        addcell(mem_card, save_type_left, 0, memcard_positions.save_type_left.w, memcard_positions.save_type_left.h,
                mcx + memcard_positions.save_type_left.x, mcy + memcard_positions.save_type_left.y, NULL, NULL, 4,
                draw_memcard_btn, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
        addcell(mem_card, save_type_right, 0, memcard_positions.save_type_right.w, memcard_positions.save_type_right.h,
                mcx + memcard_positions.save_type_right.x, mcy + memcard_positions.save_type_right.y, NULL, NULL, 4,
                draw_memcard_btn, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
        addcell(mem_card, load_type_right, 0, memcard_positions.load_type_right.w, memcard_positions.load_type_right.h,
                mcx + memcard_positions.load_type_right.x, mcy + memcard_positions.load_type_right.y, NULL, NULL, 4,
                draw_memcard_btn, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
        addcell(mem_card, load_type_left, 0, memcard_positions.load_type_left.w, memcard_positions.load_type_left.h,
                mcx + memcard_positions.load_type_left.x, mcy + memcard_positions.load_type_left.y, NULL, NULL, 4,
                draw_memcard_btn, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    }
    addcell(mem_card, exit_memcard_sfx, 0, memcard_positions.cancel.w, memcard_positions.cancel.h,
            mcx + memcard_positions.cancel.x, mcy + memcard_positions.cancel.y, NULL, NULL, 4, draw_memcard_btn, NULL,
            NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);

    clear_undo_and_copy_buffers();

    Mport = 0;
    clear_card_information();
    Mport = 1;
    clear_card_information();
    Get_The_Save_Sizes();
    if (from_main_track) {
        curr_load_type = 3;
    } else if (from_jam) {
        curr_load_type = 5;
        strcpy(track_info.songname, Translate(204));
    } else if (from_options) {
        curr_save_type = 6;
        curr_load_type = 6;
        curr_card = 1;
    }
    if (COVERMOUNT_DEMO) {
        Mport = 0;
        mem_mode = 0;
        curr_card = 0;
    } else if (curr_card == 1) {
        Mport = 0;
        mem_mode = 1;
    } else if (curr_card == 2) {
        Mport = 1;
        mem_mode = 1;
    } else {
        Mport = 0;
        mem_mode = 0;
        curr_card = 0;
    }
    chosen_file = -1;

    if (from_jam) {
        strcpy(the_cd_dir, "jamtemp");
    } else {
        strcpy(the_cd_dir, "songs");
    }
    DirectoryRead(&cddir, the_cd_dir);
    printf("Using CD Directory: %s\n", the_cd_dir);

    JUKEBOX_MODE = 0;
    for (i = 0; i < 100; i++) {
        jukebox_list[i].empty = 1;
    }

    mem_frame_count = 0;
    mem_pop = 1;
    memset(loadstring, 0, sizeof(loadstring));
    fade = 0;
    show_dir = 0;
    delay_options = 35;

    gamemode = memcard_loop;
    update_pointer_pos(mcx + memcard_positions.cancel.x + memcard_positions.cancel.w / 2,
            mcy + memcard_positions.cancel.y + memcard_positions.cancel.h / 2);

    printf("### MEMCARD INIT COMPLETE\n");
}
