// memcard.c -- the load and save screen: the memory cards and the songs of the game disc, the jukebox, and the
// files on a card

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
int ignore_changes = 0;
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
char show_dir = 0;
char draw_icon = 0;
int load_song_size = 0;
int load_vid_size = 0;
int load_jam_size = 0;
int load_jamrec_size = 0;
// what a file holds: 1 music, 2 video, 3 both, 4 jam, 5 jam and recording, 6 configuration
int curr_save_type = 3;
int curr_load_type = 3;
MEMCARD memcard[2];
JUKEBOX jukebox_list[100];
int current_jukebox_file;
int juke_orig_timing;
int chosen_file;
char loadfile[128];
char mem_mode;    // what memcard_loop does next, 0 is nothing
int mcx;
int mcy;
char JUKEBOX_MODE;    // 1 while files are chosen for the jukebox, 2 while it plays
int skip_jukebox_file;
int force_full_check;
sceMcTblGetDir filesize[99];
sceMcIconSys icons[99];
char real_name[99][128];
int types[99];
int directory_delay;
sceMcIconSys the_iconsys;
int card_changed;
char the_cd_dir[80];
char samples_before_load[100];
int previous_result[2];
int use_debug_licence;
int fade;
int mem_frame_count;
DIRECTORYINFO cddir;
CELL *topcell;
int numadded;
int numrows;
int currentrow;
int load_size;
int load_files;
int song_size;
int vid_size;
int jam_size;
int jam_rec_size;
int conf_size;
int save_size;
int save_files;
char loadstring[128];
char overwritename[128];
int cd_flag;
int append_flag;

/*
================
create_card_string

Writes the name of a memory card slot, in the chosen language, to buffer.
================
*/
void create_card_string(int port, char *buffer)
{
    char pad_bodge[10];

    pad_bodge[0] = '\0';
    if (sceMtapGetConnection(port)) {
        strcpy(pad_bodge, "-A");
    }
    switch (the_language) {
    case 0:
        sprintf(buffer, "MEMORY CARD slot %d%s", port + 1, pad_bodge);
        break;
    case 1:
        sprintf(buffer, "fente pour MEMORY CARD (carte mémoire) Nº %d%s", port + 1, pad_bodge);
        break;
    case 2:
        sprintf(buffer, "MEMORY CARD-Steckplatz %d%s", port + 1, pad_bodge);
        break;
    case 3:
        sprintf(buffer, "ingresso MEMORY CARD %d%s", port + 1, pad_bodge);
        break;
    case 4:
        sprintf(buffer, "ranura para MEMORY CARD (tarjeta de memoria) %d%s", port + 1, pad_bodge);
        break;
    }
}

/*
================
create_card_string2

Writes to buffer that the memory card was removed from this slot.
================
*/
void create_card_string2(int port, char *buffer)
{
    char pad_bodge[10];

    pad_bodge[0] = '\0';
    if (sceMtapGetConnection(port)) {
        strcpy(pad_bodge, "-A");
    }
    switch (the_language) {
    case 0:
        sprintf(buffer, "memory card (PS2) removed from MEMORY CARD slot %d%s", port + 1, pad_bodge);
        break;
    case 1:
        sprintf(buffer, "memory card (PS2) retirée de la fente pour MEMORY CARD (carte mémoire) N° %d%s", port + 1,
                pad_bodge);
        break;
    case 2:
        sprintf(buffer, "memory card (PS2) aus MEMORY CARD-Steckplatz %d%s entnommen", port + 1, pad_bodge);
        break;
    case 3:
        sprintf(buffer, "memory card (PS2) rimossa dall'ingresso MEMORY CARD %d%s", port + 1, pad_bodge);
        break;
    case 4:
        sprintf(buffer, "memory card (PS2) retirada de la ranura para MEMORY CARD (tarjeta de memoria) %d%s", port + 1,
                pad_bodge);
        break;
    }
}

/*
================
set_memcard_menu_focus

The OK of the screen's messages: card changes are looked at again.
================
*/
void set_memcard_menu_focus(void)
{
    ignore_changes = 0;
}

/*
================
round_to_cluster

Rounds a size up to whole clusters of 1024 bytes.
================
*/
int round_to_cluster(int the_size)
{
    int clusters;

    clusters = (the_size + 1023) / 1024;
    return clusters * 1024;
}

/*
================
play_next_juke_file

Stops the song and loads the next file of the jukebox's list. After the last one the jukebox ends and the game goes
back to the menu.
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
            } else if (current_jukebox_file != 999) {
                show_message(Translate(261), 1, 0, -1, -1, NULL, NULL);
            }
            gamemode = menu_loop;
            set_current_time_signature(juke_orig_timing);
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
show_jukebox_error

Shows for 150 frames that a file of the jukebox couldn't be loaded and is skipped. A failed load, -2, has a message of
its own.
================
*/
void show_jukebox_error(int error_flag)
{
    int out;
    int juke_error_frame;

    music3procstat = 1;

    kill_message();

    if (error_flag == -2) {
        show_message(Translate(430), 0, 0, -1, -1, NULL, NULL);
    } else {
        show_message(Translate(429), 0, 0, -1, -1, NULL, NULL);
    }
    juke_error_frame = 0;
    while (1) {
        Draw_Screen();
        process_track_headers();
        Draw_Track_Border();

        if (message.message_up) {
            out = show_message(message.text, message.okbtn, message.cancbtn, message.x, message.y, NULL, NULL);
        } else {
            out = 1;
        }
        sceGsSyncV(0);
        FrameEnd();
        FrameBegin();

        if (out) {
            juke_error_frame++;
        }
        if (juke_error_frame >= 150) {
            break;
        }
    }
    music3procstat = 0;
}

/*
================
Check_Memcard_Space

Returns 1 if a save of this size fits on the card. A configuration that is replaced, or else the chosen file, counts as
free space.
================
*/
int Check_Memcard_Space(int the_save_size)
{
    int space_available;
    int space_needed;
    int there;

    space_needed = the_save_size / 1024;

    there = file_already_there("Configuration");
    if (from_options && there) {
        space_available = memcard[Mport].free_space + space_needed;
    } else if (chosen_file >= 0) {
        // BUG: a save under a new name leaves the chosen file on the card, so its space isn't free
        space_available = memcard[Mport].free_space + load_size / 1024;
    } else {
        space_available = memcard[Mport].free_space;
    }
    if (space_needed > space_available) {
        return 0;
    }
    return 1;
}

/*
================
in_jukebox_list

Returns 1 if this file of this card is in the jukebox's list.
================
*/
int in_jukebox_list(int card, int idx)
{
    int i;

    for (i = 0; i < 100; i++) {
        if (jukebox_list[i].empty) {
            continue;
        }
        if (jukebox_list[i].curr_card == card && jukebox_list[i].idx == idx) {
            return 1;
        }
    }
    return 0;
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

            if (jukebox_list[i].loadstring[0] == '\0') {
                // nothing under this test in the release
            }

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
    if (MC_delete_dir(Mport, Mslot, (char *) memcard[Mport].directory[chosen_file].EntryName)) {
        show_dir = 0;
        mem_mode = 1;
        clear_card_information();
        return 1;
    }

    return 0;
}

/*
================
load_anim

Loads the game's memory card icon from the archive and starts to show it in the preview window.
================
*/
void load_anim(void)
{
    char *s;    // the icon file, which freeicon frees
    char filename[128];
    int filesize;

    memset(&the_iconsys, 0, sizeof(the_iconsys));
    strcpy((char *) the_iconsys.Head, "PS2D");
    the_iconsys.OffsLF = 24;
    the_iconsys.TransRate = 96;
    memcpy(the_iconsys.BgColor, bgcolor, sizeof(the_iconsys.BgColor));
    memcpy(the_iconsys.LightDir, lightdir, sizeof(the_iconsys.LightDir));
    memcpy(the_iconsys.LightColor, lightcol, sizeof(the_iconsys.LightColor));
    memcpy(the_iconsys.Ambient, iambient, sizeof(the_iconsys.Ambient));
    strcpy((char *) the_iconsys.FnameView, "Music1.ico");
    strcpy((char *) the_iconsys.FnameCopy, "Music1.ico");
    strcpy((char *) the_iconsys.FnameDel, "Music1.ico");

    memset(filename, 0, sizeof(filename));
    strcpy(filename, "mcdata/Music1.ico");

    filesize = WadPositionFile(filename);
    s = memalign(64, filesize);
    WadReadFile(s, filesize);

    IconRead(s, (char *) &the_iconsys);
    anim_icon_init(memcard_positions.icon_preview.w / 2 + memcard_positions.icon_preview.x + mcx,
            memcard_positions.icon_preview.h / 2 + memcard_positions.icon_preview.y + mcy - 6);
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
    show_dir = 0;
    mem_mode = 1;
    force_full_check = 1;
}

/*
================
delete_chosen_file_reject

The delete was called off: looks at the card again.
================
*/
void delete_chosen_file_reject(void)
{
    show_dir = 0;
    mem_mode = 1;
    force_full_check = 1;
}

/*
================
delete_chosen_file

Asks whether the chosen file is really to be deleted, with its icon turning beside the question.
================
*/
void delete_chosen_file(void)
{
    if (from_options) {
        return;
    }
    if (draw_icon) {
        freeicon();
        draw_icon = 0;
    }
    load_anim();

    show_message(Translate(220), 1, 1, -1, -1, delete_chosen_file_reject, delete_chosen_file_accept);
    mem_mode = 0;
}

/*
================
view_cd_icon

A song of the game disc was clicked: chooses it, or unchooses the chosen one. Finds which files it has, what can be
loaded from it and how large that is.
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
    char jam_found;
    char jamrec_found;

    if (from_options) {
        return;
    }
    SoundFXPlay(15);

    memset(loadstring, 0, sizeof(loadstring));
    memset(loadfile, 0, sizeof(loadfile));
    if (draw_icon) {
        freeicon();
        draw_icon = 0;
    }

    if ((JUKEBOX_MODE == 0 && menu->Present_cell->riff_idx == chosen_file)
            || (JUKEBOX_MODE && in_jukebox_list(curr_card, menu->Present_cell->riff_idx))) {
        chosen_file = -1;
    } else {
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
        load_jam_size = 0;
        load_jamrec_size = 0;
        song_found = 0;
        vid_found = 0;
        jam_found = 0;
        jamrec_found = 0;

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
            } else if (!strcmp(compname, "jam")) {
                memset(the_path, 0, sizeof(the_path));
                sprintf(the_path, "%s%s", directoryname, compname);
                load_jam_size = WadPositionFile(the_path);
                jam_found = 1;
            } else if (!strcmp(compname, "jamrec")) {
                memset(the_path, 0, sizeof(the_path));
                sprintf(the_path, "%s%s", directoryname, compname);
                load_jamrec_size = WadPositionFile(the_path);
                jamrec_found = 1;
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
        } else if (from_main_track) {
            curr_load_type = 1;
        } else if (from_jam) {
            curr_load_type = 4;
        }

        load_size = 0;
        load_files = 0;
        switch (curr_load_type) {
        case 4:
            load_size = load_jam_size;
            load_files = 1;
            break;
        case 5:
            load_size = load_jam_size + load_jamrec_size;
            load_files = 2;
            break;
        case 1:
            load_size = load_song_size;
            load_files = 1;
            break;
        case 2:
            load_size = load_vid_size;
            load_files = 1;
            break;
        case 3:
            load_size = load_song_size + load_vid_size;
            load_files = 2;
            break;
        }

        if (load_size > 0) {
            load_size += round_to_cluster(WadPositionFile("mcdata/music1.ico"));
            load_size += round_to_cluster(sizeof(sceMcIconSys));
            load_size += round_to_cluster(4);
            load_files += 3;

            load_size += round_to_cluster(1) * 2;
            load_size += (load_files + 1) / 2 * round_to_cluster(1);
        }

        if (JUKEBOX_MODE == 0) {
            load_anim();
        }
    }
    if (JUKEBOX_MODE == 1) {
        add_jukebox_choice(menu->Present_cell->riff_idx);
    }
}

/*
================
view_icon

view_cd_icon for a file on a memory card.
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
    SoundFXPlay(15);

    memset(loadstring, 0, sizeof(loadstring));
    memset(loadfile, 0, sizeof(loadfile));
    if (draw_icon) {
        freeicon();
        draw_icon = 0;
    }

    if ((JUKEBOX_MODE == 0 && menu->Present_cell->riff_idx == chosen_file)
            || (JUKEBOX_MODE && in_jukebox_list(curr_card, menu->Present_cell->riff_idx))) {
        chosen_file = -1;
    } else {
        chosen_file = menu->Present_cell->riff_idx;

        memset(filesize, 0, sizeof(filesize));
        memset(directoryname, 0, sizeof(directoryname));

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
        load_jam_size = 0;
        load_jamrec_size = 0;
        song_found = 0;
        vid_found = 0;
        jam_found = 0;
        jamrec_found = 0;

        for (i = 0; i < 99; i++) {
            memset(comp_name, 0, sizeof(comp_name));
            sprintf(comp_name, "%sM", real_name[chosen_file]);
            if (!strcmp((char const *) &filesize[i].EntryName, comp_name)) {
                song_found = 1;
                load_song_size = round_to_cluster(filesize[i].FileSizeByte);
            }

            memset(comp_name, 0, sizeof(comp_name));
            sprintf(comp_name, "%sV", real_name[chosen_file]);
            if (!strcmp((char const *) &filesize[i].EntryName, comp_name)) {
                vid_found = 1;
                load_vid_size = round_to_cluster(filesize[i].FileSizeByte);
            }

            memset(comp_name, 0, sizeof(comp_name));
            sprintf(comp_name, "%sJ", real_name[chosen_file]);
            if (!strcmp((char const *) &filesize[i].EntryName, comp_name)) {
                jam_found = 1;
                load_jam_size = round_to_cluster(filesize[i].FileSizeByte);
            }

            memset(comp_name, 0, sizeof(comp_name));
            sprintf(comp_name, "%sR", real_name[chosen_file]);
            if (!strcmp((char const *) &filesize[i].EntryName, comp_name)) {
                jamrec_found = 1;
                load_jamrec_size = round_to_cluster(filesize[i].FileSizeByte);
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
        } else if (from_main_track) {
            curr_load_type = 1;
        } else if (from_jam) {
            curr_load_type = 4;
        }

        load_size = 0;
        load_files = 0;
        switch (curr_load_type) {
        case 4:
            load_size = load_jam_size;
            load_files = 1;
            break;
        case 5:
            load_size = load_jam_size + load_jamrec_size;
            load_files = 2;
            break;
        case 1:
            load_size = load_song_size;
            load_files = 1;
            break;
        case 2:
            load_size = load_vid_size;
            load_files = 1;
            break;
        case 3:
            load_size = load_song_size + load_vid_size;
            load_files = 2;
            break;
        }

        if (load_size > 0) {
            load_size += round_to_cluster(WadPositionFile("mcdata/music1.ico"));
            load_size += round_to_cluster(sizeof(sceMcIconSys));
            load_size += round_to_cluster(4);
            load_files += 3;

            load_size += round_to_cluster(1) * 2;
            load_size += (load_files + 1) / 2 * round_to_cluster(1);
        }

        sceMcChdir(Mport, Mslot, "..", NULL);
        sceMcSync(0, NULL, &ret);
        if (ret) {
            return;
        }
        sprintf(loadstring, "%s/%s", memcard[Mport].directory[chosen_file].EntryName, real_name[chosen_file]);
        strcpy(loadfile, real_name[chosen_file]);

        if (JUKEBOX_MODE == 0) {
            load_anim();
        }
    }
    if (JUKEBOX_MODE == 1) {
        add_jukebox_choice(menu->Present_cell->riff_idx);
    }
}

/*
================
draw_directory_icon

Draws a file of the list: the icon of its type, red if it is chosen. Writes the name of the chosen file, or of the one
under the pointer, and sets the hint.
================
*/
void draw_directory_icon(MENU *menu, CELL *cell)
{
    int idx;
    int r;
    int g;
    int b;
    char str[128];

    if (memcard[Mport].type == 1) {
        return;
    }
    if (cell->x == 0 && cell->y == 0) {
        return;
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
            sprintf(the_hint[0], Translate(299));
        } else if (cell->x <= pointer.posx && cell->x + cell->w >= pointer.posx && cell->y <= pointer.posy
                && cell->y + cell->h >= pointer.posy) {
            sprintf(the_hint[0], "%s: %s", Translate(298), str);
        }
    }

    r = 128;
    g = 128;
    b = 128;
    if (JUKEBOX_MODE && in_jukebox_list(curr_card, cell->riff_idx)) {
        r = 200;
        g = 64;
        b = 64;
    } else if (JUKEBOX_MODE == 0 && chosen_file == cell->riff_idx) {
        r = 200;
        g = 64;
        b = 64;
    }

    idx = (int) cell->dataptr2;
    if (from_options) {
        idx = 119;
    } else {
        switch (types[cell->riff_idx]) {
        case 1:
            idx = 122;
            break;
        case 2:
            idx = 123;
            break;
        case 3:
            idx = 124;
            break;
        case 4:
            idx = 120;
            break;
        case 5:
            idx = 121;
            break;
        case 6:
            idx = 119;
            break;
        }
    }
    TexturedSpritePacket(FontTex, cell->x << 4, cell->y << 4, cell->w << 4, cell->h << 4, r,
            g, b, vitems[idx].x << 4, vitems[idx].y << 4,
            (vitems[idx].x + vitems[idx].w) << 4, (vitems[idx].y + vitems[idx].h) << 4, 650);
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

Makes the list of the game disc's songs once directory_delay is over, then runs it.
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
        if (directory_delay == 0) {
            filecount = DirectoryCount(&cddir);
            numadded = 0;
            numrows = 0;
            currentrow = 0;

            if (filecount > 0) {
                if (currdir) {
                    menu_finish(currdir);
                }
                currdir = create_menu("CD LISTING", 1, 1, 1, mcx, mcy, Null_fnc, Null_fnc, Null_fnc,
                        Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc,
                        Null_fnc, Null_fnc, Null_fnc, Null_fnc, 0, 0, 0, 640, 0, 240, 0, 20, 20);

                for (i = 0; i < filecount; i++) {
                    DirectoryItem(&cddir, i, str2);
                    sprintf(str, "%s/%s/type", the_cd_dir, str2);
                    WadPositionFile(str);
                    WadReadFile((char *) &r, 4);
                    types[i] = r;

                    // str is the path of the type file, so this is always true
                    if (strcmp(str, "          ")) {
                        cell = addcell(currdir, view_cd_icon, 0, memcard_positions.icon[i].w,
                                memcard_positions.icon[i].h, 0, 0, str, (void *) 120, 4, draw_directory_icon, NULL,
                                NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);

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
        }
        if (directory_delay > 0) {
            directory_delay--;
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
            currdir = create_menu("MC LISTING", 1, 1, 1, mcx, mcy, Null_fnc, Null_fnc, Null_fnc,
                    Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc,
                    Null_fnc, Null_fnc, Null_fnc, 0, 0, 0, 640, 0, 240, 0, 20, 20);

            for (i = 0; i < memcard[Mport].files_on_card; i++) {
                strcpy(str, (char const *) memcard[Mport].directory[i].EntryName);
                if (strcmp(str, " ")) {
                    cell = addcell(currdir, view_icon, 0, memcard_positions.icon[i].w, memcard_positions.icon[i].h, 0,
                            0, str, (void *) 120, 4, draw_directory_icon, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0,
                            2, NULL);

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

Reads the name and the type of each file of the list: the title from its icon.sys, without "MTV MG2", and the type
from the file named like the directory.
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
    char temp[256];

    for (i = 0; i < memcard[Mport].files_on_card; i++) {
        memset(real_name[i], 0, sizeof(real_name[i]));
        if (from_jam) {
            types[i] = 4;
        } else if (from_main_track) {
            types[i] = 1;
        } else if (from_options) {
            types[i] = 6;
        }

        sprintf(iconsys_name, "%s/icon.sys", memcard[Mport].directory[i].EntryName);

        ret = sceMcOpen(Mport, Mslot, iconsys_name, 3);
        if (ret) {
            continue;
        }
        while (!sceMcSync(0, NULL, &ret)) {
        }
        if (ret < 0) {
            continue;
        }
        fd = ret;

        // BUG: a file that can't be read is left open
        ret = sceMcRead(fd, &icons[i], sizeof(icons[i]));
        if (ret) {
            continue;
        }
        while (!sceMcSync(0, NULL, &ret)) {
        }
        if (ret < 0) {
            continue;
        }
        ret = sceMcClose(fd);
        if (ret) {
            continue;
        }
        while (!sceMcSync(0, NULL, &ret)) {
        }
        if (ret < 0) {
            continue;
        }

        sprintf(file_name, "%s/%s", memcard[Mport].directory[i].EntryName, memcard[Mport].directory[i].EntryName);

        ret = sceMcOpen(Mport, Mslot, file_name, 3);
        if (ret) {
            continue;
        }
        while (!sceMcSync(0, NULL, &ret)) {
        }
        if (ret < 0) {
            continue;
        }
        fd = ret;

        ret = sceMcRead(fd, &types[i], 4);
        if (ret) {
            continue;
        }
        while (!sceMcSync(0, NULL, &ret)) {
        }
        if (ret < 0) {
            continue;
        }
        ret = sceMcClose(fd);
        if (ret) {
            continue;
        }
        while (!sceMcSync(0, NULL, &ret)) {
        }
        if (ret < 0) {
            continue;
        }

        // the title is Shift-JIS, two bytes a character
        for (u = count = 0; count < strlen((char const *) icons[i].TitleName); u++, count += 2) {
            sj = icons[i].TitleName[count + 1] << 8;
            sj |= icons[i].TitleName[count];
            real_name[i][u] = sjis2asc(sj);
        }

        if (!memcmp(real_name[i], "MTV MG2", strlen("MTV MG2"))) {
            strcpy(temp, real_name[i] + strlen("MTV MG2"));
            strcpy(real_name[i], temp);
        }
    }

    return 1;
}

/*
================
Get_Append_Position

Returns the column after the last riff of the song.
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

Loads the chosen file, from the game disc or from the card, as curr_load_type says. Returns 1, or after an error -1 (not
enough memory), -2 (the load failed), -3, -4 (in the jukebox, the card can't be read) with a message, except in the
jukebox.
================
*/
int read_file(void)
{
    char read_name[128];
    char *buffer;
    char s[256];
    char t[256];
    char t2[256];
    char t3[128];
    int error;
    int ret;
    int append_pos;
    int size;
    int jukebox_video_loaded;
    int i;
    int load_result;
    int removed;
    int f;

    jukebox_video_loaded = 0;

    append_pos = 0;
    if (append_flag) {
        append_pos = Get_Append_Position();
    }

    if (append_pos >= 999) {
        kill_message();
        BtnMenu->focus = 0;
        create_card_string(Mport, t);
        show_message(Translate(226), 1, 0, -1, -1, NULL, set_memcard_menu_focus);
        ignore_changes = 1;
        return -2;
    }

    LoadSaveProgress(0);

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

    for (i = 0; i < 100; i++) {
        samples_before_load[i] = instrument[i].inst_nr != -1;
    }

    error = 0;
    if (!cd_flag && JUKEBOX_MODE) {
        ret = sceMcGetInfo(Mport, Mslot, NULL, NULL, NULL);
        if (ret) {
            error = -4;
        }
        while (!sceMcSync(0, NULL, &load_result)) {
        }
        if (load_result < -9) {
            error = -4;
        }
    }

    if (error == 0) {
        if (curr_load_type == 1 || curr_load_type == 3) {
            if (error == 0) {
                if (cd_flag) {
                    memset(read_name, 0, sizeof(read_name));
                    sprintf(read_name, "%s/music", loadstring);
                    size = WadPositionFile(read_name);
                    if (size > 0) {
                        buffer = WadReadAlloc(read_name);
                        error = SS_load_song_from_mem(buffer, size, 0, append_pos - 1);
                        free(buffer);
                    } else {
                        error = -2;
                    }
                } else {
                    memset(read_name, 0, sizeof(read_name));
                    sprintf(read_name, "%sM", loadstring);
                    buffer = MC_read_file(Mport, Mslot, read_name, &size);
                    if (size > 0) {
                        error = SS_load_song_from_mem(buffer, size, 0, append_pos - 1);
                        free(buffer);
                    } else {
                        error = -2;
                    }
                }
            }
        }

        jukebox_video_loaded = 0;
        if (curr_load_type == 2 || curr_load_type == 3) {
            if (error == 0) {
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
                    } else {
                        error = -2;
                    }
                } else {
                    if (curr_load_type == 2) {
                        LoadSaveProgress(20);
                    }
                    memset(read_name, 0, sizeof(read_name));
                    sprintf(read_name, "%sV", loadstring);
                    if (curr_load_type == 2) {
                        LoadSaveProgress(38);
                    }
                    buffer = MC_read_file(Mport, Mslot, read_name, &size);
                    if (curr_load_type == 2) {
                        LoadSaveProgress(54);
                    }
                    if (size > 0) {
                        jukebox_video_loaded = 1;
                        render_load_from_mem(buffer, append_pos - 1);
                        if (curr_load_type == 2) {
                            LoadSaveProgress(78);
                        }
                        free(buffer);
                        if (curr_load_type == 2) {
                            LoadSaveProgress(90);
                        }
                    } else {
                        error = -2;
                    }
                }
            }
        }

        if (curr_load_type == 4 || curr_load_type == 5) {
            if (cd_flag) {
                memset(read_name, 0, sizeof(read_name));
                sprintf(read_name, "%s/jam", loadstring);
                size = WadPositionFile(read_name);
                if (size > 0) {
                    buffer = WadReadAlloc(read_name);
                    Load_Template((JAM_HEADER *) buffer);
                    free(buffer);
                } else {
                    error = -2;
                }
            } else {
                memset(read_name, 0, sizeof(read_name));
                sprintf(read_name, "%sJ", loadstring);
                buffer = MC_read_file(Mport, Mslot, read_name, &size);
                if (size > 0) {
                    Load_Template((JAM_HEADER *) buffer);
                    free(buffer);
                } else {
                    error = -2;
                }
            }

            if (curr_load_type == 5) {
                memset(read_name, 0, sizeof(read_name));
                sprintf(read_name, "%sR", loadstring);
                buffer = MC_read_file(Mport, Mslot, read_name, &size);
                if (size > 0) {
                    Load_Recording((JAM_REC_HEADER *) buffer);
                    free(buffer);
                } else {
                    error = -2;
                }
            }
        }
    }

    if (mem_card) {
        mem_card->focus = 1;
    }
    if (currdir) {
        currdir->focus = 1;
    }

    finish_track_resizing();

    kill_message();
    if (JUKEBOX_MODE && error < 0) {
        return error;
    } else {
        if (error < 0 && !append_flag) {
            if (curr_load_type == 3) {
                clear_all_data(1, 1);
                init_default_riffs();
            } else if (curr_load_type == 1) {
                clear_all_data(1, 0);
                init_default_riffs();
            } else if (curr_load_type == 2) {
                clear_all_data(0, 1);
            }
        }
        switch (error) {
        case -1:
            BtnMenu->focus = 0;
            show_message(Translate(226), 1, 0, -1, -1, NULL, set_memcard_menu_focus);
            for (i = 99; i > 0; i--) {
                if (instrument[i].inst_nr != -1 && samples_before_load[i] == '\0') {
                    SS_delete_sample(i);
                    instrument[i].inst_nr = -1;
                }
            }
            ignore_changes = 1;
            return -1;
        case -4:
        case -2:
            BtnMenu->focus = 0;
            create_card_string(Mport, t);
            create_card_string2(Mport, t2);
            strcpy(t3, Translate(434));

            removed = 0;
            ret = sceMcGetInfo(Mport, Mslot, NULL, NULL, NULL);
            if (ret) {
                removed = 1;
            }
            while (!sceMcSync(0, NULL, &load_result)) {
            }
            if (load_result < -9) {
                removed = 1;
            }
            if (removed == 0) {
                sprintf(s, "%s, %s", t3, t);
            } else {
                for (f = 0; f < strlen(t3); f++) {
                    if (t3[f] == ',') {
                        t3[f] = '\0';
                        break;
                    }
                }

                sprintf(s, "%s, %s", t3, t2);
            }

            show_message(s, 1, 0, -1, -1, NULL, set_memcard_menu_focus);
            ignore_changes = 1;
            return -2;
        case -3:
            BtnMenu->focus = 0;
            show_message(Translate(225), 1, 0, -1, -1, NULL, set_memcard_menu_focus);
            ignore_changes = 1;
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

Writes the files of a save into the directory dirname: first the type, then the jam and its recording, or the song and
the video. Returns 1, or 0 if a file couldn't be written.
================
*/
int write_file(char *dirname)
{
    int size;
    int len;
    int ret;
    int ok_flag;
    char typefile[256];
    char *save;

    LoadSaveProgress(20);

    sprintf(typefile, "%s%c%s", dirname, '/', dirname);
    ok_flag = MC_write_file(Mport, Mslot, typefile, (char *) &curr_save_type, 4);
    if (!ok_flag) {
        return 0;
    }
    if (from_jam) {
        save = Save_Template();
        LoadSaveProgress(30);
        size = Get_Template_Save_Size();
        LoadSaveProgress(40);
        sprintf(typefile, "%s/%sJ", dirname, track_info.songname);
        LoadSaveProgress(60);
        ok_flag = MC_write_file(Mport, Mslot, typefile, save, size);
        LoadSaveProgress(70);
        free(save);
        if (!ok_flag) {
            return 0;
        }
        if (curr_save_type == 5) {
            save = Save_Recording();
            size = Get_Record_Save_Size();
            sprintf(typefile, "%s/%sR", dirname, track_info.songname);
            ok_flag = MC_write_file(Mport, Mslot, typefile, save, size);
            free(save);
            if (!ok_flag) {
                return 0;
            }
            LoadSaveProgress(80);
            Rec_Saved = 1;
        }

        LoadSaveProgress(100);
        LoadSaveProgress(100);
    } else if (from_main_track) {
        if (curr_save_type == 1 || curr_save_type == 3) {
            save = SS_save_song_to_mem(&size);
            sprintf(typefile, "%s/%sM", dirname, track_info.songname);
            ok_flag = MC_write_file(Mport, Mslot, typefile, save, size);
            free(save);
            if (!ok_flag) {
                return 0;
            }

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
            sprintf(typefile, "%s/%sV", dirname, track_info.songname);
            ok_flag = MC_write_file(Mport, Mslot, typefile, save, size);
            free(save);
            if (!ok_flag) {
                return 0;
            }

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
create_dir

Saves under a new name: makes a directory with seven random letters and the song's name as its title, and writes the
files into it. Returns 1 if all was written.
================
*/
int create_dir(char *fname)
{
    char dirname[256];
    char filename[128];
    char filename2part[128];
    int count;
    int i;
    int random;
    int len;
    int pre;
    int matching;
    int ok_flag;
    sceMcIconSys icon;
    u_short sj;
    unsigned char *iconName[3] = { "music1.ico", "music1.ico", "music1.ico" };

    kill_message();
    show_message(Translate(240), 0, 0, -1, -1, NULL, NULL);

    LoadSaveProgress(0);

    memset(dirname, 0, sizeof(dirname));
    memset(filename, 0, sizeof(filename));
    memset(filename2part, 0, sizeof(filename2part));

    matching = 1;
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
    icon.TransRate = 96;
    memcpy(icon.BgColor, bgcolor, sizeof(icon.BgColor));
    memcpy(icon.LightDir, lightdir, sizeof(icon.LightDir));
    memcpy(icon.LightColor, lightcol, sizeof(icon.LightColor));
    memcpy(icon.Ambient, iambient, sizeof(icon.Ambient));
    strcpy((char *) icon.FnameView, iconName[0]);
    strcpy((char *) icon.FnameCopy, iconName[1]);
    strcpy((char *) icon.FnameDel, iconName[2]);

    for (i = pre = 0; i < strlen("MTV MG2"); i++, pre += 2) {
        sj = ascii2sjis((unsigned char) "MTV MG2"[i]);
        icon.TitleName[pre + 1] = (sj & 0xFF00) >> 8;
        icon.TitleName[pre] = sj;
    }

    for (count = pre, i = 0; i < strlen(track_info.songname) + 1; i++, count += 2) {
        sj = ascii2sjis(track_info.songname[i]);
        icon.TitleName[count + 1] = (sj & 0xFF00) >> 8;
        icon.TitleName[count] = sj;
    }

    icon.OffsLF = strlen("MTV MG2") * 2;

    LoadSaveProgress(10);
    ok_flag = MC_create_directory(Mport, Mslot, dirname, icon, "mcdata/music1.ico", NULL, NULL);
    if (!ok_flag) {
        return 0;
    }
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

    return write_file(dirname);
}

/*
================
format_card

Formats the card in the current slot and then goes on to the save.
================
*/
void format_card(void)
{
    int out;
    int ret;
    char s[256];
    char t[128];

    kill_message();
    switch (the_language) {
    case 0:
        strcpy(s, "Formatting... Please do NOT remove the memory card (PS2) or turn the power off");
        break;
    case 1:
        strcpy(s, "Formatage... Veuillez NE PAS retirer la memory card (PS2) ou éteindre la console");
        break;
    case 2:
        strcpy(s, "Formatierung... Bitte memory card (PS2) NICHT entfernen und Strom NICHT abschalten.");
        break;
    case 3:
        strcpy(s, "Formattazione... NON rimuovere la memory card (PS2) né spegnere la console.");
        break;
    case 4:
        strcpy(s, "Formato... NO retires la memory card (PS2) ni apagues la consola.");
        break;
    }
    show_message(s, 0, 0, -1, -1, NULL, NULL);

    music3procstat = 1;
    out = 0;
    while (out == 0) {
        draw_memcard_screen();
        out = show_message(message.text, message.okbtn, message.cancbtn, message.x, message.y, NULL, NULL);
        sceGsSyncV(0);
        FrameEnd();
        FrameBegin();
    }
    music3procstat = 0;

    sceMcFormat(Mport, Mslot);
    // BUG: here and after sceMcGetInfo below, ret isn't set from the call: what is tested is what was in it before
    if (ret) {
        create_card_string(Mport, t);
        sprintf(s, "%s, %s", Translate(441), t);
        kill_message();
        show_message(s, 1, 0, -1, -1, NULL, set_memcard_menu_focus);

        mem_mode = 0;
        ignore_changes = 1;
    } else {
        while (!sceMcSync(0, NULL, &ret)) {
        }
        if (ret < 0) {
            create_card_string(Mport, t);
            sprintf(s, "%s, %s", Translate(441), t);
            kill_message();
            show_message(s, 1, 0, -1, -1, NULL, set_memcard_menu_focus);
            mem_mode = 0;
            ignore_changes = 1;
        } else {
            sceMcGetInfo(Mport, Mslot, &memcard[Mport].type, &memcard[Mport].free_space, &memcard[Mport].format);
            if (ret) {
                create_card_string(Mport, t);
                sprintf(s, "%s, %s", Translate(441), t);
                kill_message();
                show_message(s, 1, 0, -1, -1, NULL, set_memcard_menu_focus);
                mem_mode = 0;
                ignore_changes = 1;
            } else {
                while (!sceMcSync(0, NULL, &ret)) {
                }
                if (ret < 0) {
                    create_card_string(Mport, t);
                    sprintf(s, "%s, %s", Translate(441), t);
                    kill_message();
                    show_message(s, 1, 0, -1, -1, NULL, set_memcard_menu_focus);
                    mem_mode = 0;
                    ignore_changes = 1;
                } else {
                    memcard[Mport].result = ret;

                    kill_message();
                    mem_mode = 6;
                }
            }
        }
    }
}

/*
================
proceed_to_save

The OK of the question before a save.
================
*/
void proceed_to_save(void)
{
    mem_mode = 6;
}

/*
================
check_format

Asks before a save: whether to format an unformatted card, else whether to save.
================
*/
void check_format(void)
{
    kill_message();

    if (memcard[Mport].format == 0) {
        show_message(Translate(239), 1, 1, -1, -1, NULL, format_card);
    } else {
        show_message(Translate(437), 1, 1, -1, -1, NULL, proceed_to_save);
    }
    mem_mode = 0;
}

/*
================
load_routine

Shows that the game is loading and leaves the load itself to memcard_loop.
================
*/
void load_routine(void)
{
    kill_message();
    if (curr_card == 0) {
        show_message(Translate(282), 0, 0, -1, -1, NULL, NULL);
    } else {
        show_message(Translate(244), 0, 0, -1, -1, NULL, NULL);
    }

    cd_flag = curr_card == 0;
    mem_mode = 3;
}

/*
================
load_questions

Asks whether to load the chosen file, with a warning if unsaved work would be lost.
================
*/
void load_questions(void)
{
    if (chosen_file < 0) {
        show_message(Translate(229), 1, 0, -1, -1, NULL, NULL);
    } else {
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

        if (from_jam && (first_session[curr_recording] || curr_recording > 0) && Rec_Saved == 0) {
            show_message(Translate(221), 1, 1, -1, -1, NULL, load_routine);
            return;
        }

        show_message(Translate(436), 1, 1, -1, -1, NULL, load_routine);
    }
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
    juke_orig_timing = get_current_time_signature();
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

Lists the game's files of the current kind (music, jam or configuration) on the card, sorted by name. Returns 1, or 0 if
the card couldn't be read.
================
*/
int Get_Directory()
{
    int i;
    int ret;
    char s[64];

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

    memcard[Mport].files_on_card = 0;
    ret = sceMcGetDir(Mport, Mslot, s, 0, 99, memcard[Mport].directory);
    if (ret) {
        return 0;
    }
    while (!sceMcSync(0, NULL, &ret)) {
    }
    if (ret < 0) {
        return 0;
    }
    memcard[Mport].files_on_card = ret;

    Sort_Into_Order();

    return 1;
}

/*
================
Check_Memory_Card

Asks what is in the current slot and notes it in memcard[Mport]. Sets card_changed if the card isn't the one of the
last look. Returns 1 if there is a formatted card.
================
*/
int Check_Memory_Card(void)
{
    int ret;

    card_changed = 0;

    if (force_full_check) {
        ret = sceMcGetInfo(Mport, Mslot, &memcard[Mport].type, &memcard[Mport].free_space, &memcard[Mport].format);
    } else {
        ret = sceMcGetInfo(Mport, Mslot, NULL, NULL, &memcard[Mport].format);
    }
    force_full_check = 0;
    if (ret) {
        return 0;
    }
    while (!sceMcSync(0, NULL, &memcard[Mport].result)) {
    }

    if (memcard[Mport].result != previous_result[Mport] && memcard[Mport].result) {
        card_changed = 1;
    }
    previous_result[Mport] = memcard[Mport].result;

    if (memcard[Mport].result == 0) {
        memcard[Mport].card_present = 1;
        return 1;
    } else if (memcard[Mport].result == -1) {
        clear_card_information();
        sceMcGetInfo(Mport, Mslot, &memcard[Mport].type, &memcard[Mport].free_space, &memcard[Mport].format);
        if (!sceMcSync(0, NULL, &memcard[Mport].result)) {
            return 0;
        }
        memcard[Mport].card_present = 1;
        mem_mode = 1;
        show_dir = 0;
        return 1;
    } else if (memcard[Mport].result == -2) {
        clear_card_information();
        memcard[Mport].card_present = 1;
        return 0;
    } else {
        clear_card_information();
        memcard[Mport].card_present = 0;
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
    SetScissor(0, 0, 639, 239);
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

    x = mcx;
    y = mcy;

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
            dy = 41;
        }
        if (currSkin == 5) {
            dx = 19;
            dy = 32;
        }
        AlphaSendToVRAM(&loadjuke);
        TransTexturedSprite(&loadjuke, (x + dx) << 4, (y + dy) << 4, loadjuke.origw << 4, loadjuke.origh << 4, 128,
                128, 128, 0, 0, loadjuke.origw << 4, loadjuke.origh << 4, 601);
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
        return;
    }
    if (from_jam) {
        gamemode = jam_loop;
    } else if (from_options) {
        gamemode = options_loop;
        mem_mode = 0;
        update_pointer_pos(sc_button->x + (sc_button->w / 2), sc_button->y + sc_button->h);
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

Goes on to the file name entry. A configuration needs no name.
================
*/
void init_get_file_name(void)
{
    if (mem_card) {
        mem_card->focus = 0;
    }
    if (currdir) {
        currdir->focus = 0;
    }
    mem_mode = 8;

    if (from_options == 0) {
        name_changed = 0;
        popup_mode = 9;
        enter_song_name = 1;
        init_label_entry_size(16);
    }
}

/*
================
re_enter_file_name

The file is not to be overwritten: asks for the name again, or goes back to the screen if a file is chosen.
================
*/
void re_enter_file_name(void)
{
    if (chosen_file >= 0) {
        paddata.OFFPADRup = 0;
        if (mem_card) {
            mem_card->focus = 1;
        }
        if (currdir) {
            currdir->focus = 1;
        }
        mem_mode = 0;
    } else {
        init_get_file_name();
    }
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
overwrite_the_config

The OK to overwrite the configuration.
================
*/
void overwrite_the_config(void)
{
    if (mem_card) {
        mem_card->focus = 1;
    }
    if (currdir) {
        currdir->focus = 1;
    }
    mem_mode = 5;
}

/*
================
file_already_there

Returns 1 if a file of the card has this name, and copies its directory's name to overwritename.
================
*/
int file_already_there(char *fname)
{
    int i;

    memset(overwritename, 0, sizeof(overwritename));

    for (i = 0; i < 99; i++) {
        if (!strcmp(real_name[i], fname)) {
            strcpy(overwritename, (char const *) memcard[Mport].directory[i].EntryName);
            return 1;
        }
    }
    return 0;
}

/*
================
wait_for_file_name_entry

Waits for the file name. Then asks whether to overwrite a file of that name, or goes on to the save.
================
*/
void wait_for_file_name_entry(void)
{
    int there;

    if (curr_card == 0) {
        return;
    }
    if (from_options) {
        there = file_already_there("Configuration");
        if (there == 1) {
            show_message(Translate(389), 1, 1, -1, -1, NULL, overwrite_the_config);
            mem_mode = 0;
        } else {
            if (mem_card) {
                mem_card->focus = 1;
            }
            if (currdir) {
                currdir->focus = 1;
            }
            mem_mode = 5;
        }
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

        there = file_already_there(track_info.songname);
        if (there) {
            show_message(Translate(224), 1, 1, -1, -1, re_enter_file_name, overwrite_the_file);
            mem_mode = 0;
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
save_file

The save button: checks that there is something to save, a card to save on and room on it.
================
*/
void save_file(void)
{
    char s[256];

    if (JUKEBOX_MODE) {
        return;
    }
    SoundFXPlay(15);
    paddata.OFFJOYRb = 0;

    if (COVERMOUNT_DEMO) {
        show_message(Translate(390), 1, 0, -1, -1, NULL, NULL);
    } else if (curr_card == 0) {
        switch (the_language) {
        case 0:
            strcpy(s, "You cannot save your work to the GAME DISC");
            break;
        case 1:
            strcpy(s, "Vous ne pouvez pas sauvegarder votre travail sur le DISQUE DE JEU");
            break;
        case 2:
            strcpy(s, "Du kannst deine Arbeit nicht auf der SPIELE-DVD/CD-ROM speichern");
            break;
        case 3:
            strcpy(s, "Non puoi salvare il tuo lavoro sul DISCO GIOCO");
            break;
        case 4:
            strcpy(s, "No puedes guardar tu creación en el DISCO DEL JUEGO");
            break;
        }


        show_message(s, 1, 0, -1, -1, NULL, NULL);
    } else if (memcard[Mport].card_present == 0) {
        show_message(Translate(271), 1, 0, -1, -1, NULL, NULL);
    } else {
        if (from_options == 0) {
            if (curr_save_type == 1 && song_size == 0) {
                show_message(Translate(231), 1, 0, -1, -1, NULL, NULL);
                return;
            }

            if (curr_save_type == 2 && vid_size == 0) {
                show_message(Translate(232), 1, 0, -1, -1, NULL, NULL);
                return;
            }

            if (curr_save_type == 3 && vid_size == 0 && song_size == 0) {
                show_message(Translate(233), 1, 0, -1, -1, NULL, NULL);
                return;
            }

            if (curr_save_type == 3 && song_size == 0) {
                show_message(Translate(231), 1, 0, -1, -1, NULL, NULL);
                return;
            }

            if (curr_save_type == 3 && vid_size == 0) {
                show_message(Translate(232), 1, 0, -1, -1, NULL, NULL);
                return;
            }

            if (curr_save_type == 5 && !Get_Record_Save_Size()) {
                show_message(Translate(231), 1, 0, -1, -1, NULL, NULL);
                return;
            }
        }

        if (!Check_Memcard_Space(save_size) && memcard[Mport].format == 1) {
            show_message(Translate(227), 1, 0, -1, -1, NULL, NULL);
        } else {
            init_get_file_name();
        }
    }
}

/*
================
delete_file

The delete button.
================
*/
void delete_file(void)
{
    char s[256];

    if (JUKEBOX_MODE) {
        return;
    }
    if (from_options) {
        return;
    }
    SoundFXPlay(15);

    if (curr_card == 0) {
        switch (the_language) {
        case 0:
            strcpy(s, "You cannot delete files off the GAME DISC");
            break;
        case 1:
            strcpy(s, "Vous ne pouvez pas supprimer de fichiers du DISQUE DE JEU");
            break;
        case 2:
            strcpy(s, "Du kannst keine Dateien von der SPIELE-DVD/CD-ROM löschen");
            break;
        case 3:
            strcpy(s, "Impossibile eliminare file dal DISCO GIOCO");
            break;
        case 4:
            strcpy(s, "No puedes eliminar archivos del DISCO DEL JUEGO");
            break;
        }


        show_message(s, 1, 0, -1, -1, NULL, NULL);
    } else if (chosen_file < 0) {
        show_message(Translate(230), 1, 0, -1, -1, NULL, NULL);
    } else {
        mem_mode = 7;
    }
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
        show_message(Translate(390), 1, 0, -1, -1, NULL, NULL);
    } else {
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
            directory_delay = 2;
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

        show_dir = 0;
        force_full_check = 1;
        card_changed = 0;
    }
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
        show_message(Translate(390), 1, 0, -1, -1, NULL, NULL);
    } else {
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
            directory_delay = 2;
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

        show_dir = 0;
        force_full_check = 1;
        card_changed = 0;
    }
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
    if (draw_icon) {
        freeicon();
        draw_icon = 0;
    }
    chosen_file = -1;
}

/*
================
print_the_file_sizes

Writes the source with its free space, and the type icons and sizes of the chosen file and of what would be saved.
================
*/
void print_the_file_sizes(void)
{
    char s[256];
    char t[50];
    int idx;
    int ydiff;

    idx = 0;

    if (curr_card == 0) {
        switch (the_language) {
        case 0:
            strcpy(s, "GAME DISC");
            break;
        case 1:
            strcpy(s, "DISQUE DE JEU");
            break;
        case 2:
            strcpy(s, "SPIELE-DVD/CD-ROM");
            break;
        case 3:
            strcpy(s, "DISCO GIOCO");
            break;
        case 4:
            strcpy(s, "DISCO DEL JUEGO");
            break;
        }
    } else {
        create_card_string(Mport, s);
        if (memcard[Mport].card_present == 1 && memcard[Mport].format) {
            sprintf(t, ", %d%s", memcard[Mport].free_space, Translate(336));
            strcat(s, t);
        }
    }

    FontSelect(&jamfont);
    FontColour(&jamfont, 128, 128, 128);
    if (currSkin == 3) {
        FontColour(&jamfont, 0, 0, 0);
    }
    if (currSkin == 7) {
        FontColour(&jamfont, 0, 0, 0);
    }
    if (currSkin == 9) {
        FontColour(&jamfont, 0, 0, 0);
    }
    ydiff = -1;
    if (currSkin == 4) {
        ydiff = -2;
    }
    if (currSkin == 1) {
        ydiff = -2;
    }
    FontBodge(&jamfont, s, mcx + memcard_positions.source.x, mcy + ydiff + memcard_positions.source.y,
            mcx + memcard_positions.memcard_free.x + memcard_positions.memcard_free.w,
            mcy + ydiff + memcard_positions.source.y - 2, 650, 1.0f, 0, 6);

    TextureFlush();
    FontSelect(&mainfont);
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

    if (chosen_file >= 0 && JUKEBOX_MODE == 0) {
        switch (curr_load_type) {
        case 1:
            idx = 122;
            break;
        case 2:
            idx = 123;
            break;
        case 3:
            idx = 124;
            break;
        case 4:
            idx = 120;
            break;
        case 5:
            idx = 121;
            break;
        case 6:
            idx = 119;
            break;
        }
        TexturedSpritePacket(FontTex, (mcx + memcard_positions.load_type.x) << 4,
                (mcy + memcard_positions.load_type.y) << 4, memcard_positions.load_type.w << 4,
                memcard_positions.load_type.h << 4, 128, 128, 128, vitems[idx].x << 4, vitems[idx].y << 4,
                (vitems[idx].x + vitems[idx].w) << 4, (vitems[idx].y + vitems[idx].h) << 4, 650);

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
        sprintf(s, "%d %s", load_size / 1024, Translate(337));
        FontCentre(&mainfont, s, mcx + memcard_positions.filesize_oncard.x,
                mcx + memcard_positions.filesize_oncard.x + memcard_positions.filesize_oncard.w,
                mcy + memcard_positions.filesize_oncard.y - 2, 650, 1.0f, 0);
    }

    if (JUKEBOX_MODE == 0) {
        switch (curr_save_type) {
        case 1:
            idx = 122;
            break;
        case 2:
            idx = 123;
            break;
        case 3:
            idx = 124;
            break;
        case 4:
            idx = 120;
            break;
        case 5:
            idx = 121;
            break;
        case 6:
            idx = 119;
            break;
        }
        TexturedSpritePacket(FontTex, (mcx + memcard_positions.save_type.x) << 4,
                (mcy + memcard_positions.save_type.y) << 4, memcard_positions.save_type.w << 4,
                memcard_positions.save_type.h << 4, 128, 128, 128, vitems[idx].x << 4, vitems[idx].y << 4,
                (vitems[idx].x + vitems[idx].w) << 4, (vitems[idx].y + vitems[idx].h) << 4, 650);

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
        sprintf(s, "%d %s", save_size / 1024, Translate(337));
        FontCentre(&mainfont, s, mcx + memcard_positions.filesize_tosave.x,
                mcx + memcard_positions.filesize_tosave.x + memcard_positions.filesize_tosave.w,
                mcy + memcard_positions.filesize_tosave.y - 2, 650, 1.0f, 0);
    }
}

/*
================
Get_The_Save_Sizes

Works out what a save would take on the card. With auto_set_save it also picks the save type from what there is.
================
*/
void Get_The_Save_Sizes(int auto_set_save)
{
    int s;
    int i;
    int loaded_samples;

    song_size = 0;
    vid_size = 0;
    jam_size = 0;
    jam_rec_size = 0;
    conf_size = 0;
    save_size = 0;
    save_files = 0;

    if (from_jam) {
        jam_size = round_to_cluster(Get_Template_Save_Size());
        jam_rec_size = round_to_cluster(Get_Record_Save_Size());

        if (auto_set_save) {
            if (jam_size > 0 && jam_rec_size > 0) {
                curr_save_type = 5;
            } else {
                curr_save_type = 4;
            }
        }
    } else if (from_options) {
        conf_size = round_to_cluster(sizeof(controler_conf));

        if (auto_set_save) {
            curr_save_type = 6;
        }
    } else if (from_main_track) {
        s = SS_get_song_save_size();

        // guess: 948 bytes is a song with nothing in it
        if (s == 948) {
            s = 0;
        }
        loaded_samples = 0;
        for (i = 0; i < 100; i++) {
            if (instrument[i].inst_nr != -1) {
                loaded_samples++;
            }
        }
        if (loaded_samples == 0) {
            s = 0;
        }
        song_size = round_to_cluster(s);
        vid_size = round_to_cluster(render_get_save_size());

        if (auto_set_save) {
            if (song_size > 0 && vid_size > 0) {
                curr_save_type = 3;
            } else if (song_size > 0 && vid_size == 0) {
                curr_save_type = 1;
            } else if (song_size == 0 && vid_size > 0) {
                curr_save_type = 2;
            } else {
                curr_save_type = 1;
            }
        }
    }
    switch (curr_save_type) {
    case 4:
        save_size = jam_size;
        save_files = 1;
        break;
    case 5:
        save_size = jam_size + jam_rec_size;
        save_files = 2;
        break;
    case 1:
        save_size = song_size;
        save_files = 1;
        break;
    case 2:
        save_size = vid_size;
        save_files = 1;
        break;
    case 3:
        save_size = song_size + vid_size;
        save_files = 2;
        break;
    case 6:
        save_size = conf_size;
        save_files = 1;
        break;
    }
    if (save_size > 0) {
        save_size += round_to_cluster(WadPositionFile("mcdata/music1.ico"));
        save_size += round_to_cluster(sizeof(sceMcIconSys));
        if (curr_save_type != 6) {
            save_size += round_to_cluster(4);
            save_files += 3;
        } else {
            save_files += 2;
        }

        save_size += round_to_cluster(1) * 2;
        save_size += (save_files + 1) / 2 * round_to_cluster(1);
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
    Get_The_Save_Sizes(0);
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
    Get_The_Save_Sizes(0);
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
        SoundFXPlay(17);
    } else {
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
        SoundFXPlay(17);
    } else {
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
        TexturedSpritePacket(FontTex, cell->x << 4, cell->y << 4, vitems[idx].w << 4, vitems[idx].h << 4, 128, 128,
                128, vitems[idx].x << 4, vitems[idx].y << 4, (vitems[idx].x + vitems[idx].w) << 4,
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
            strcpy(the_hint[0], Translate(300));
        }
        if (cell->action == change_card_down) {
            strcpy(the_hint[0], Translate(300));
        }
        if (cell->action == scroll_file_up && from_options == 0) {
            strcpy(the_hint[0], Translate(301));
        }
        if (cell->action == scroll_file_down && from_options == 0) {
            strcpy(the_hint[0], Translate(301));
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
                strcpy(the_hint[0], Translate(383));
            }
            if (cell->action == delete_file && from_options == 0) {
                strcpy(the_hint[0], Translate(178));
            }
            if (chosen_file >= 0) {
                if (cell->action == load_type_left && from_options == 0) {
                    strcpy(the_hint[0], Translate(302));
                }
                if (cell->action == load_type_right && from_options == 0) {
                    strcpy(the_hint[0], Translate(302));
                }
            }
            if (cell->action == save_type_left && from_options == 0) {
                strcpy(the_hint[0], Translate(303));
            }
            if (cell->action == save_type_right && from_options == 0) {
                strcpy(the_hint[0], Translate(303));
            }
        }
        if (cell->action == exit_memcard_sfx) {
            strcpy(the_hint[0], Translate(41));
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

Draws a frame of the screen over the screen it was opened from, which is darkened.
================
*/
void draw_memcard_screen(void)
{
    char s[128];

    if (from_options) {
        options_loop();
    } else if (from_main_track) {
        Draw_Screen();
        process_track_headers();
        Draw_Track_Border();
    } else {
        jam_loop();
    }
    if (JUKEBOX_MODE != 2) {
        if (fade < 63) {
            fade += 12;
        }
        RectPacketShaded(0, 0, 10240, 3840, 599, 0, 0, 0, 0, 0, 0, fade, fade);

        draw_load_pop();
        print_the_file_sizes();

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

        if (curr_card > 0 && JUKEBOX_MODE != 2) {
            if (mem_mode == 1 || mem_mode == 2 || mem_mode == 9) {
                FontCentre(&mainfont, Translate(259), mcx + memcard_positions.file_name.x,
                        mcx + memcard_positions.file_name.x + memcard_positions.file_name.w,
                        mcy + memcard_positions.file_name.y - 2, 1950, 1.0f, 0);
            } else if (memcard[Mport].card_present == 0) {
                FontSelect(&jamfont);
                TextureFlush();


                switch (the_language) {
                case 0:
                    strcpy(s, "insert a memory card (PS2)");
                    break;
                case 1:
                    strcpy(s, "insérer une memory card (PS2)");
                    break;
                case 2:
                    strcpy(s, "legen Sie eine memory card (PS2)");
                    break;
                case 3:
                    strcpy(s, "inserire una memory card (PS2)");
                    break;
                case 4:
                    strcpy(s, "Inserta una memory card (PS2)");
                    break;
                }

                FontBodge(&jamfont, s, mcx + memcard_positions.file_name.x, mcy - 1 + memcard_positions.file_name.y,
                        mcx + memcard_positions.file_name.x + memcard_positions.file_name.w,
                        mcy + memcard_positions.file_name.y - 2, 650, 1.0f, 0, 6);
                FontSelect(&mainfont);
                TextureFlush();
            } else if (memcard[Mport].format == 0) {
                FontSelect(&jamfont);
                TextureFlush();


                switch (the_language) {
                case 0:
                    strcpy(s, "unformatted memory card (PS2)");
                    break;
                case 1:
                    strcpy(s, "memory card (PS2) non formatée");
                    break;
                case 2:
                    strcpy(s, "die memory card (PS2) ist nicht formatiert");
                    break;
                case 3:
                    strcpy(s, "memory card (PS2) non formattata");
                    break;
                case 4:
                    strcpy(s, "memory card (PS2) no formateada");
                    break;
                }

                FontBodge(&jamfont, s, mcx + memcard_positions.file_name.x, mcy - 1 + memcard_positions.file_name.y,
                        mcx + memcard_positions.file_name.x + memcard_positions.file_name.w,
                        mcy + memcard_positions.file_name.y - 2, 650, 1.0f, 0, 6);
                FontSelect(&mainfont);
                TextureFlush();
            }
        }
        if (curr_card == 0 && (directory_delay > 0 || !currdir)) {
            FontCentre(&mainfont, Translate(259), mcx + memcard_positions.file_name.x,
                    mcx + memcard_positions.file_name.x + memcard_positions.file_name.w,
                    mcy + memcard_positions.file_name.y - 2, 1950, 1.0f, 0);
        }

        if (draw_icon && message.message_up == 0 && popup_mode != 9) {
            draw_icon_preview();
        }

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

Shows a bar at this percentage in the message box, for one frame.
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
    int removed;
    int ret;
    int save_result;
    char s[256];
    char t[256];
    char t2[256];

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
    } else {
        if (demo_running == 0) {
            card_changed = 0;
            mem_frame_count++;
            if (mem_frame_count % 50 == 0 && curr_card) {
                Check_Memory_Card();
            }
            if (ignore_changes == 0) {
                if (card_changed && message.message_up == 1) {
                    kill_message();
                    SoundFXPlay(17);
                    mem_mode = 0;
                }

                if (card_changed && popup_mode == 9) {
                    exit_label();
                    if (mem_card) {
                        mem_card->focus = 1;
                    }
                    if (currdir) {
                        currdir->focus = 1;
                    }
                    mem_mode = 0;
                }
            }

            if (popup_mode == 9) {
                enter_label();
            }
        }

        switch (mem_mode) {
        case 1:    // look at the card
            if (Check_Memory_Card()) {
                mem_mode = 2;
            } else {
                mem_mode = 0;
            }
            break;
        case 2:    // list its files
            // RULE-EXCEPTION: R25, the original passes two arguments that Get_Directory doesn't take
            if (Get_Directory(Mport, Mslot)) {
                mem_mode = 9;
                show_dir = 1;
            } else {
                mem_mode = 0;
            }
            break;
        case 9:    // read the files' names and types
            read_iconsys();
            mem_mode = 0;
            break;
        case 8:    // the file name entry
            wait_for_file_name_entry();
            break;
        case 3:    // load
            wnk = read_file();

            if (wnk == 1) {
                kill_message();
                exit_memcard();
            }
            mem_mode = 0;

            if (JUKEBOX_MODE == 2) {
                exit_memcard();
                if (wnk <= 0) {
                    show_jukebox_error(wnk);
                    play_next_juke_file();
                } else {
                    skip_jukebox_file = 0;
                    init_song();
                    render_init(1);
                    mem_mode = 0;
                    if (skip_jukebox_file) {
                        play_next_juke_file();
                    }
                }
            }
            break;
        case 5:    // ask before the save
            check_format();
            break;
        case 6:    // save under a new name
            if (from_options) {
                gamemode = options_loop;
                mem_pop = 0;

                save_config(Mport);
                exit_memcard();
                break;
            }

            wnk = create_dir(track_info.songname);
            kill_message();
            if (wnk == 1) {
                exit_memcard();
            }
            mem_mode = 0;

            if (wnk == 0) {
                create_card_string(Mport, t);
                create_card_string2(Mport, t2);

                removed = 0;
                ret = sceMcGetInfo(Mport, Mslot, NULL, NULL, NULL);
                if (ret) {
                    removed = 1;
                }
                while (!sceMcSync(0, NULL, &save_result)) {
                }
                if (save_result < -9) {
                    removed = 1;
                }
                if (removed == 0) {
                    sprintf(s, "%s, %s", Translate(435), t);
                } else {
                    sprintf(s, "%s, %s", Translate(435), t2);
                }
                show_message(s, 1, 0, -1, -1, NULL, set_memcard_menu_focus);
                ignore_changes = 1;
            }
            break;
        case 4:    // overwrite a file
            kill_message();
            show_message(Translate(240), 0, 0, -1, -1, NULL, NULL);

            wnk = write_file(overwritename);
            kill_message();
            if (wnk == 1) {
                exit_memcard();
            }
            mem_mode = 0;

            if (wnk == 0) {
                create_card_string(Mport, t);
                create_card_string2(Mport, t2);

                removed = 0;
                ret = sceMcGetInfo(Mport, Mslot, NULL, NULL, NULL);
                if (ret) {
                    removed = 1;
                }
                while (!sceMcSync(0, NULL, &save_result)) {
                }
                if (save_result < -9) {
                    removed = 1;
                }
                if (removed == 0) {
                    sprintf(s, "%s, %s", Translate(435), t);
                } else {
                    sprintf(s, "%s, %s", Translate(435), t2);
                }
                show_message(s, 1, 0, -1, -1, NULL, set_memcard_menu_focus);
                ignore_changes = 1;
            }
            break;
        case 7:    // ask before the delete
            delete_chosen_file();
            break;
        }
    }
}

/*
================
init_memcard

Opens the screen from the main screen, the jam screen or the options: makes its buttons and starts at the current
source.
================
*/
void init_memcard(void)
{
    int i;

    from_main_track = 0;
    from_jam = 0;
    from_options = 0;
    if (gamemode == menu_loop) {
        from_main_track = 1;
    } else if (gamemode == jam_loop) {
        from_jam = 1;
    } else if (gamemode == options_loop) {
        from_options = 1;
    } else {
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
    mcy = 120 - loadpop.origh / 2;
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

    clear_undo_buffers(1, 1);
    FreeMultiRiff();
    reinstate_pointer_data_store();
    finish_track_resizing();

    Mport = 0;
    clear_card_information();
    Mport = 1;
    clear_card_information();

    if (from_jam) {
        strcpy(track_info.songname, Translate(204));
    } else if (from_options) {
        curr_card = 1;
    }
    Get_The_Save_Sizes(1);

    Mslot = 0;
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

    previous_result[0] = 0;
    previous_result[1] = 0;

    force_full_check = 1;
    card_changed = 0;
    ignore_changes = 0;
    directory_delay = 2;

    gamemode = memcard_loop;
    update_pointer_pos(mcx + memcard_positions.cancel.x + memcard_positions.cancel.w / 2,
            mcy + memcard_positions.cancel.y + memcard_positions.cancel.h / 2);
}
