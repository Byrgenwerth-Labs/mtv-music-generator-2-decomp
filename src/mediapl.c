// mediapl.c -- the media player: the list of the movies on the disc

#include "common.h"

void (*mediaoldmode)() = NULL;
int last_pad_UD = 0;
int list_height = 0;
DIRECTORYINFO Fmvdir;
MENU *mediamenu;
int filecount;
char filenames[50][32];
char the_path[128];
int top_cell;
int on_screen;
int media_posx;
int media_posy;

/*
================
scroll_bar

Draws the scroll bar at the right: the part of the list that is on the screen
================
*/
void scroll_bar(void)
{
    int l;
    int l1;
    int l2;

    l = TRACK_HEIGHT - vitems[80].h;

    top_cell = abs(mediamenu->scroll_y) / mediamenu->cell->h;

    if ((TRACK_HEIGHT - vitems[80].h) / mediamenu->cell->h > filecount) {
        l1 = 0;
        l2 = l;
    } else {
        l1 = l * top_cell / (filecount - 1);
        l2 = ((TRACK_HEIGHT - vitems[80].h) / mediamenu->cell->h + top_cell) * l / (filecount - 1);
        if (l2 > l) {
            l2 = l;
        }
    }
    RectPacketShaded((TRACK_LEFT + TRACK_WIDTH - 12) << 4, TRACK_TOP << 4, (TRACK_LEFT + TRACK_WIDTH) << 4,
            (TRACK_TOP + TRACK_HEIGHT) << 4, 50, 0, 0, 0, 0, 0, 0, 63, 63);

    RectPacketShaded((TRACK_LEFT + TRACK_WIDTH - 12) << 4, (TRACK_TOP + vitems[80].h + l1) << 4,
            (TRACK_LEFT + TRACK_WIDTH) << 4, (TRACK_TOP + vitems[80].h + l2) << 4, 100, 0, 150, 0, 0, 150, 0, 127, 127);
}

/*
================
exit_mediapl

Goes back to the screen that the media player was opened from
================
*/
void exit_mediapl(void)
{
    gamemode = mediaoldmode;
    menu_finish(mediamenu);    // BUG: Check_Pad, which called this function, still reads the menu afterwards
    LoadSkinAnimation(currSkin);

    update_pointer_pos(media_posx, media_posy);
}

/*
================
scroll_files_up

Moves the list towards its start. speed is in 32nds of a line
================
*/
void scroll_files_up(int speed)
{
    int trackspeed;
    int pixelspeed;

    if (mediamenu->scroll_y > 0) {
        last_pad_UD = 0;
        return;
    }
    speed &= ~1;
    trackspeed = (speed >> 5) / mediamenu->cell->h;
    pixelspeed = (speed >> 5) % mediamenu->cell->h;

    mediamenu->scroll_y += pixelspeed;
    mediamenu->scroll_count -= trackspeed;
    mediamenu->scroll_count -= mediamenu->scroll_y / mediamenu->cell->h;

    if (mediamenu->scroll_y > 0) {
        mediamenu->scroll_count = 0;
        mediamenu->scroll_y = 0;
        last_pad_UD = 0;
    }
}

/*
================
scroll_files_down

Moves the list towards its end
================
*/
void scroll_files_down(int speed)
{
    int trackspeed;
    int pixelspeed;

    if (abs(mediamenu->scroll_y) > list_height - TRACK_HEIGHT) {
        last_pad_UD = 0;
        return;
    }
    speed &= ~1;
    trackspeed = (speed >> 5) / mediamenu->cell->h;
    pixelspeed = (speed >> 5) % mediamenu->cell->h;

    mediamenu->scroll_y -= pixelspeed;
    mediamenu->scroll_count += trackspeed;
    mediamenu->scroll_count -= mediamenu->scroll_y / mediamenu->cell->h;

    if (abs(mediamenu->scroll_y) > list_height - TRACK_HEIGHT) {
        mediamenu->scroll_y = TRACK_HEIGHT - list_height;
        last_pad_UD = 0;
    }
}

/*
================
check_media_pad

Scrolls the list with the pad. After the button is let go, it scrolls on until a line is in place
================
*/
void check_media_pad(void)
{
    if (paddata.PADLup) {
        scroll_files_up(paddata.PADLup);
        last_pad_UD = 2;
    } else if (paddata.PADLdown) {
        scroll_files_down(paddata.PADLdown);
        last_pad_UD = 1;
    }

    switch (last_pad_UD) {
    case 2:
        if (mediamenu->scroll_y % mediamenu->cell->h != 0) {
            scroll_files_up(32);
        } else {
            last_pad_UD = 0;
        }
        break;
    case 1:
        if (mediamenu->scroll_y % mediamenu->cell->h != 0) {
            scroll_files_down(32);
        } else {
            last_pad_UD = 0;
        }
        break;
    }
}

/*
================
Draw_Media_Header

Draws the bar with the title
================
*/
void Draw_Media_Header(void)
{
    RectPacketShaded(TRACK_LEFT << 4, (TRACK_TOP - 12) << 4, (TRACK_LEFT + TRACK_WIDTH) << 4, TRACK_TOP << 4, 20, 0, 0,
            0, 0, 0, 0, 127, 127);
    FontColour(&mainfont, 128, 128, 128);
    FontCentre(&mainfont, Translate(334), TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH, TRACK_TOP - 14, 200, 1.0f, 0);
}

/*
================
Draw_Icon

Draws the OK icon and leaves the screen when it is clicked
================
*/
void Draw_Icon(void)
{
    TexturedSpritePacket(FontTex, TRACK_LEFT << 4, TRACK_TOP << 4, vitems[80].w << 4, vitems[80].h << 4, 128, 128, 128,
            vitems[80].x << 4, vitems[80].y << 4, (vitems[80].x + vitems[80].w) << 4,
            (vitems[80].y + vitems[80].h) << 4, 250);

    if (TRACK_LEFT < pointer.posx && TRACK_LEFT + vitems[80].w > pointer.posx && TRACK_TOP < pointer.posy
            && TRACK_TOP + vitems[80].h > pointer.posy) {
        check_gravity_against_pointer(TRACK_LEFT, TRACK_TOP, vitems[80].w, vitems[80].h);
        strcpy(the_hint[0], Translate(40));
        if (paddata.OFFJOYRb) {
            exit_mediapl();
        }
    }
}

/*
================
media_player_loop

The media player, once a frame
================
*/
void media_player_loop(void)
{
    Draw_Screen();
    pad_icons(TRACK_LEFT, TRACK_TOP, TRACK_WIDTH);
    Draw_Media_Header();
    Draw_Track_Border();
    update_pointer();

    check_media_pad();
    Draw_Icon();
    SetScissor(TRACK_LEFT, TRACK_TOP + 12, TRACK_LEFT + TRACK_WIDTH, TRACK_TOP + TRACK_HEIGHT);
    scroll_bar();
    SetScissor(0, 0, 640, 256);

    process_menu(mediamenu, 1, &paddata);
}

/*
================
Draw_Listing

Draws a line of the list: black on the light skins, yellow under the pointer
================
*/
void Draw_Listing(MENU *menu, CELL *cell)
{
    int r;
    int g;
    int b;

    r = 128;
    g = 128;
    b = 128;
    if (currSkin == 0) {
        r = 0;
        g = 0;
        b = 0;
    }
    if (currSkin == 1) {
        r = 0;
        g = 0;
        b = 0;
    }
    if (currSkin == 2) {
        r = 128;
        g = 128;
        b = 128;
    }
    if (currSkin == 3) {
        r = 128;
        g = 128;
        b = 128;
    }
    if (currSkin == 4) {
        r = 128;
        g = 128;
        b = 128;
    }
    if (currSkin == 5) {
        r = 0;
        g = 0;
        b = 0;
    }
    if (currSkin == 6) {
        r = 128;
        g = 128;
        b = 128;
    }
    if (currSkin == 7) {
        r = 128;
        g = 128;
        b = 128;
    }
    if (currSkin == 8) {
        r = 128;
        g = 128;
        b = 128;
    }
    if (currSkin == 9) {
        r = 0;
        g = 0;
        b = 0;
    }
    if (cell == menu->Present_cell) {
        r = 200;
        g = 200;
        b = 0;
    }
    FontColour(&mainfont, r, g, b);
    FontCentre(&mainfont, filenames[cell->riff_idx], TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH, cell->y + menu->scroll_y, 20,
            1.0f, 0);
}

/*
================
File_Select

Plays the movie of the line that was clicked. The file of that name holds the movie's name
================
*/
void File_Select(MENU *menu)
{
    char the_movie[256];
    char the_file[256];
    char the_fmv[256];
    int i;

    the_movie[0] = '\0';

    sprintf(the_file, "%s/%s", the_path, filenames[menu->Present_cell->riff_idx]);
    WadPositionFile(the_file);
    WadReadFile(the_movie, 256);
    for (i = 0; i < 256; i++) {
        if (the_movie[i] == '\r') {
            the_movie[i] = '\0';
        }
    }
    // takes off whatever else stands behind this name
    if (!strncasecmp(the_movie, "VJPAL.PSS", 9)) {
        strcpy(the_movie, "VJPAL.PSS");

        printf("USING PROPER VJ FMV\n");
    }

    music3procstat = 1;
    ChangeThreadPriority(music3threadID, 0);

    // always from the disc, never from the developers' computer
    if (1) {
        sprintf(the_fmv, "cdrom0:\\MG2DATA\\%s;1", the_movie);
    } else {
        sprintf(the_fmv, "host0:%s", the_movie);
    }
    PlayFMV(the_fmv, 1);
    InitGraphics();
    ChangeThreadPriority(music3threadID, 126);
    SS_stop_song();
    music3procstat = 0;

    EnableIntc(2);

    printf("setting master volume to %d\n", controler_conf.master_volume);
    SS_set_master_volume(controler_conf.master_volume);
    FontSelect(&mainfont);
}

/*
================
init_media_player

Opens the media player from the options screen, with the movies for the player's language
================
*/
void init_media_player(void)
{
    int i;
    CELL *cell;

    if (gamemode != options_loop) {
        return;
    }
    mediaoldmode = gamemode;
    gamemode = media_player_loop;

    memset(filenames, 0, sizeof(filenames));

    switch (the_language) {
    case 0:
        strcpy(the_path, "movies/english");
        break;
    case 1:
        strcpy(the_path, "movies/french");
        break;
    case 2:
        strcpy(the_path, "movies/german");
        break;
    case 3:
        strcpy(the_path, "movies/italian");
        break;
    case 4:
        strcpy(the_path, "movies/spanish");
        break;
    }
    DirectoryRead(&Fmvdir, the_path);
    filecount = DirectoryCount(&Fmvdir);

    mediamenu =
            create_menu("FMV LISTING", 1, 1, 1, 0, 0, Null_fnc, Null_fnc, exit_mediapl, Null_fnc, Null_fnc, Null_fnc,
            Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, 0, 0, 0,
            640, 0, 256, 0, 20, 20);

    mediamenu->max_mvy = 100000;
    mediamenu->min_mvy = 100000;

    list_height = 0;
    mediamenu->scroll_y = 0;
    for (i = 0; i < filecount; i++) {
        DirectoryItem(&Fmvdir, i, filenames[i]);
        cell = addcell(mediamenu, File_Select, 0, FontWidth(&mainfont, filenames[i], 1.0f, 0), 12,
                TRACK_WIDTH / 2 + TRACK_LEFT - FontWidth(&mainfont, filenames[i], 1.0f, 0) / 2,
                TRACK_TOP + 12 + i * 12 - 3, NULL, NULL, 4, Draw_Listing, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0,
                2, NULL);
        cell->riff_idx = i;
        list_height += cell->h;
    }
    list_height += cell->h;

    AnimCancelHold(11, &ai);
    AnimFreeVRAM();
    AnimFreeMainRAM(&ai);
    printf("VIDEO VIEWER: free mem = %d bytes, largest block = %d bytes\n", get_free_mem(), get_largest_mem());

    media_posx = pointer.posx;
    media_posy = pointer.posy;
    update_pointer_pos(TRACK_LEFT + 12, TRACK_TOP + 6);
}
