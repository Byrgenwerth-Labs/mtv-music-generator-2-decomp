// skins.c -- the skins: loading the pictures and positions of a skin, the track columns, and the menu that picks one

#include "common.h"

CELL *last_skin_cell = NULL;
MENU *skinmenu = NULL;
void (*skinsoldmode)() = NULL;
int currSkin;                   // the skin in use
int TRACK_TOP;
int TRACK_HEIGHT;
int TRACK_LEFT;
int TRACK_WIDTH;
int RIFF_PALETTE;
int VID_PAL;
int TIME_TRACK;
int LABEL_TRACK;
int VOL_TRACK;
int BPM_TRACK;
int SFX_TRACK;
int RHYTHM_TRACK;
int BASS_TRACK;
int MELODY_TRACK;
int VOCALS_TRACK;
int WAVE_TRACK;
int PARTICLE_TRACK;
int DELTAMAP_TRACK;
int PALETTE_TRACK;
int MAX_ROWS_ON_SCREEN;
MAIN_POSITIONS main_positions;
VOLUME_POSITIONS volume_positions;
BPM_POSITIONS bpm_positions;
SFX_POSITIONS sfx_positions;
KEYBOARD_POSITIONS keyboard_positions;
DIAMOND_POSITIONS diamond_positions;
JAM_POSITIONS jam_positions;
MEMCARD_POSITIONS memcard_positions;
ALPHAINFO mainscreen;
ALPHAINFO bpm[4];
ALPHAINFO diamond;
ALPHAINFO keyboard;
ALPHAINFO volpop;
ALPHAINFO bpmpop;
ALPHAINFO sfxpop;
ALPHAINFO thumbnail;
ALPHAINFO loadpop;
ALPHAINFO loadjuke;
ALPHAINFO messpop;
ALPHAINFO messpop2;
ALPHAINFO messpop3;
ALPHAINFO jamcontrol;
ALPHAINFO jammenu;
ALPHAINFO jambpm;
ALPHAINFO jam1;
ALPHAINFO jam2;
ALPHAINFO jam3;
ALPHAINFO jam4;
ALPHAINFO jamplay;
ALPHAINFO jamrec[8];
ALPHAINFO jester_logo;
ALPHAINFO video_popup;
ALPHAINFO video_popup_left;
ALPHAINFO video_popup_right;
ALPHAINFO video_popup_small;
ANIMINFO ai;
FONTINFO mainfont;
FONTINFO jamfont;
TIMINFO FontTex[10];
VITEM vitems[320];
int sb_x;
int sb_y;
int sb_w;
int sb_h;
font_header fontheader[320];
int old_left;
int old_top;
DIRECTORYINFO skins;
int numSkins;
int viewSkin;                   // the skin shown in the skin menu
int do_thumbnail;               // the small picture has to be loaded
char skinname[80];
short sfx_mapping[20];

/*
================
SoundFXPlay

Plays the skin's sound for a button. Nothing is heard while the song plays
================
*/
void SoundFXPlay(int button_nr)
{
    int sfx_nr;
    int i;
    int the_rate;

    if (playing) {
        return;
    }

    for (i = 0; i < 20; i++) {
        sfx_mapping[i] = 1;
    }

    sfx_mapping[15] = 1;
    sfx_mapping[16] = 2;
    sfx_mapping[17] = 3;

    sfx_nr = sfx_mapping[button_nr];
    if (sfx_nr == 0) {
        return;
    }
    the_rate = 44;              // always: the other two rates are never taken

    SS_stop_preview_sample();
    if (the_rate == 44) {
        SS_play_preview_sample(-sfx_nr, 60);
    } else if (the_rate == 22) {
        SS_play_preview_sample(-sfx_nr, 48);
    } else if (the_rate == 11) {
        SS_play_preview_sample(-sfx_nr, 36);
    }
}

/*
================
movetrack

Moves a track on the screen
================
*/
void movetrack(TRACK_HEADER *th, int changex, int changey)
{
    th->start_x += changex;
    th->start_y += changey;
    th->yoffset = th->start_y + th->header_height;
}

/*
================
ResetMenus

Moves every track by as far as the new skin's track window moved, and builds the control panel again
================
*/
void ResetMenus(void)
{
    int diffx;
    int diffy;

    diffx = TRACK_LEFT - old_left;
    diffy = TRACK_TOP - old_top;

    movetrack(riff_palette, diffx, diffy);
    movetrack(video_palette, diffx, diffy);
    movetrack(time_track, diffx, diffy);
    movetrack(label_track, diffx, diffy);
    movetrack(vol_track, diffx, diffy);
    movetrack(bpm_track, diffx, diffy);
    movetrack(sfx_track, diffx, diffy);
    movetrack(rhythm_track, diffx, diffy);
    movetrack(bass_track, diffx, diffy);
    movetrack(melody_track, diffx, diffy);
    movetrack(vocals_track, diffx, diffy);
    movetrack(wave_track, diffx, diffy);
    movetrack(particle_track, diffx, diffy);
    movetrack(deltamap_track, diffx, diffy);
    movetrack(palette_track, diffx, diffy);

    create_control_panel();
}

/*
================
Skin_Ok

Takes the shown skin: keeps a message up while waiting, frees the pictures of the old skin and loads the new ones
================
*/
void Skin_Ok(void)
{
    int out;

    SoundFXPlay(16);

    if (currSkin == viewSkin) {
        update_pointer_pos(main_positions.history.w / 2 + main_positions.history.x,
                main_positions.history.h / 2 + main_positions.history.y);

        gamemode = skinsoldmode;
        return;
    }
    music3procstat = 1;
    out = 0;
    show_message(Translate(280), 0, 0, -1, -1, NULL, NULL);
    while (out == 0) {
        Draw_Screen();
        pad_icons(TRACK_LEFT, TRACK_TOP, TRACK_WIDTH);
        skin_draw_header();
        skinmenu->focus = 0;
        process_menu(skinmenu, 1, &paddata);
        Draw_Track_Border();
        draw_thumbnail();
        out = show_message(message.text, message.okbtn, message.cancbtn, message.x, message.y, NULL, NULL);
        sceGsSyncV(0);
        FrameEnd();
        FrameBegin();
    }
    music3procstat = 0;

    AlphaFreeVRAM(&mainscreen);
    AlphaFreeMainRAM(&mainscreen);
    AlphaFreeVRAM(&pointer.graphic);
    AlphaFreeMainRAM(&pointer.graphic);
    AlphaFreeVRAM(bpm);
    AlphaFreeMainRAM(bpm);
    AlphaFreeVRAM(&bpm[1]);
    AlphaFreeMainRAM(&bpm[1]);
    AlphaFreeVRAM(&bpm[2]);
    AlphaFreeMainRAM(&bpm[2]);
    AlphaFreeVRAM(&bpm[3]);
    AlphaFreeMainRAM(&bpm[3]);
    AlphaFreeVRAM(&diamond);
    AlphaFreeMainRAM(&diamond);
    AlphaFreeVRAM(&keyboard);
    AlphaFreeMainRAM(&keyboard);
    AlphaFreeVRAM(&volpop);
    AlphaFreeMainRAM(&volpop);
    AlphaFreeVRAM(&bpmpop);
    AlphaFreeMainRAM(&bpmpop);
    AlphaFreeVRAM(&sfxpop);
    AlphaFreeMainRAM(&sfxpop);
    AlphaFreeVRAM(&jamcontrol);
    AlphaFreeMainRAM(&jamcontrol);
    AlphaFreeVRAM(&jammenu);
    AlphaFreeMainRAM(&jammenu);
    AlphaFreeVRAM(&jambpm);
    AlphaFreeMainRAM(&jambpm);
    AlphaFreeVRAM(&jam1);
    AlphaFreeMainRAM(&jam1);
    AlphaFreeVRAM(&jam2);
    AlphaFreeMainRAM(&jam2);
    AlphaFreeVRAM(&jam3);
    AlphaFreeMainRAM(&jam3);
    AlphaFreeVRAM(&jam4);
    AlphaFreeMainRAM(&jam4);
    AlphaFreeVRAM(&loadpop);
    AlphaFreeMainRAM(&loadpop);
    AlphaFreeVRAM(&loadjuke);
    AlphaFreeMainRAM(&loadjuke);
    AlphaFreeVRAM(&messpop);
    AlphaFreeMainRAM(&messpop);
    AlphaFreeVRAM(&messpop2);
    AlphaFreeMainRAM(&messpop2);
    AlphaFreeVRAM(&messpop3);
    AlphaFreeMainRAM(&messpop3);
    AlphaFreeVRAM(&thumbnail);
    AlphaFreeMainRAM(&thumbnail);

    AnimFreeVRAM();
    AnimFreeMainRAM(&ai);

    SkinLoad(0);

    kill_message();
    AlphaSendToVRAM(&pointer.graphic);
    update_pointer_pos(320, 120);
    ResetMenus();

    currSkin = viewSkin;
    gamemode = skinsoldmode;
}

/*
================
Skin_Canc

Leaves the skin menu without a change
================
*/
void Skin_Canc(void)
{
    SoundFXPlay(17);

    update_pointer_pos(main_positions.history.w / 2 + main_positions.history.x,
            main_positions.history.h / 2 + main_positions.history.y);

    gamemode = skinsoldmode;
}

/*
================
Skin_Shortcut

Shows the skin of the folder under the pointer
================
*/
void Skin_Shortcut(void)
{
    viewSkin = (pointer.posx - TRACK_LEFT) / 24.0f;
    if (viewSkin >= 3 && allow_jester_skin == 0) {
        viewSkin++;
    }
    do_thumbnail = 1;

    SoundFXPlay(15);
}

/*
================
LoadSkinAnimation

Loads a skin's animation of the screen and starts it
================
*/
void LoadSkinAnimation(int the_skin)
{
    char s[80];
    char anim_skin[80];

    DirectoryItem(&skins, the_skin, anim_skin);

    sprintf(s, "skins/%s/screen.ani", anim_skin);

    AnimLoad(s, &ai);
    AnimPlay(12, 33, &ai);
}

/*
================
SkinLoad

Loads the pictures, positions and sounds of skin viewSkin and lays out the track columns. booting moves the
loading screen on
================
*/
void SkinLoad(int booting)
{
    char curr_skin[80];
    char s[80];
    char str[80];
    int dx;
    int dy;
    int dw;
    int dh;
    int ow;
    int oh;
    int ic;
    int baseperc;
    int i;

    if (COVERMOUNT_DEMO) {
        viewSkin = 0;
    }
    if (viewSkin < 0) {
        return;
    }
    if (viewSkin >= numSkins) {
        return;
    }
    baseperc = 60;

    printf("########################### MEM BEFORE SKINS = %d BYTES\n", get_free_mem());

    DirectoryItem(&skins, viewSkin, curr_skin);

    if (booting) {
        UpdateLoadingScreen(baseperc);
    }

    sprintf(s, "skins/%s/screen.alp", curr_skin);
    AlphaLoad(s, &mainscreen, 2);

    sprintf(s, "skins/%s/screen.pos", curr_skin);
    WadPositionFile(s);
    WadReadFile((char *) &main_positions, sizeof(main_positions));

    if (booting) {
        UpdateLoadingScreen(baseperc + 5);
    }
    LoadSkinAnimation(viewSkin);

    if (booting) {
        UpdateLoadingScreen(baseperc + 10);
    }

    sprintf(s, "skins/%s/bpm1.alp", curr_skin);
    AlphaLoad(s, bpm, 2);
    sprintf(s, "skins/%s/bpm2.alp", curr_skin);
    AlphaLoad(s, &bpm[1], 2);
    sprintf(s, "skins/%s/bpm3.alp", curr_skin);
    AlphaLoad(s, &bpm[2], 2);
    sprintf(s, "skins/%s/bpm4.alp", curr_skin);
    AlphaLoad(s, &bpm[3], 2);

    if (controler_conf.selected_pointer <= 0) {
        sprintf(s, "skins/%s/pointer.alp", curr_skin);
    } else {
        DirectoryItem(&skins, controler_conf.selected_pointer - 1, str);
        sprintf(s, "skins/%s/pointer.alp", str);
    }
    AlphaLoad(s, &pointer.graphic, 2);

    if (booting) {
        UpdateLoadingScreen(baseperc + 15);
    }

    sprintf(s, "skins/%s/diamond.alp", curr_skin);
    AlphaLoad(s, &diamond, 2);

    sprintf(s, "skins/%s/diamond.pos", curr_skin);
    WadPositionFile(s);
    WadReadFile((char *) &diamond_positions, sizeof(diamond_positions));

    sprintf(s, "skins/%s/keyboard.alp", curr_skin);
    AlphaLoad(s, &keyboard, 2);

    sprintf(s, "skins/%s/keyboard.pos", curr_skin);
    WadPositionFile(s);
    WadReadFile((char *) &keyboard_positions, sizeof(keyboard_positions));

    if (booting) {
        UpdateLoadingScreen(baseperc + 20);
    }

    sprintf(s, "skins/%s/volpop.alp", curr_skin);
    AlphaLoad(s, &volpop, 2);

    sprintf(s, "skins/%s/volpop.pos", curr_skin);
    WadPositionFile(s);
    WadReadFile((char *) &volume_positions, sizeof(volume_positions));

    sprintf(s, "skins/%s/bpmpop.alp", curr_skin);
    AlphaLoad(s, &bpmpop, 2);

    sprintf(s, "skins/%s/bpmpop.pos", curr_skin);
    WadPositionFile(s);
    WadReadFile((char *) &bpm_positions, sizeof(bpm_positions));

    sprintf(s, "skins/%s/sfxpop.alp", curr_skin);
    AlphaLoad(s, &sfxpop, 2);

    sprintf(s, "skins/%s/sfxpop.pos", curr_skin);
    WadPositionFile(s);
    WadReadFile((char *) &sfx_positions, sizeof(sfx_positions));

    if (booting) {
        UpdateLoadingScreen(baseperc + 25);
    }

    sprintf(s, "skins/%s/jam.alp", curr_skin);
    AlphaLoad(s, &jamcontrol, 2);

    sprintf(s, "skins/%s/jam.pos", curr_skin);
    WadPositionFile(s);
    WadReadFile((char *) &jam_positions, sizeof(jam_positions));

    sprintf(s, "skins/%s/jam1.alp", curr_skin);
    AlphaLoad(s, &jam1, 2);
    sprintf(s, "skins/%s/jam2.alp", curr_skin);
    AlphaLoad(s, &jam2, 2);
    sprintf(s, "skins/%s/jam3.alp", curr_skin);
    AlphaLoad(s, &jam3, 2);
    sprintf(s, "skins/%s/jam4.alp", curr_skin);
    AlphaLoad(s, &jam4, 2);

    sprintf(s, "skins/%s/jammenu.alp", curr_skin);
    AlphaLoad(s, &jammenu, 2);

    sprintf(s, "skins/%s/jambpm.alp", curr_skin);
    AlphaLoad(s, &jambpm, 2);

    if (booting) {
        UpdateLoadingScreen(baseperc + 30);
    }

    sprintf(s, "skins/%s/loadpop.alp", curr_skin);
    AlphaLoad(s, &loadpop, 2);
    sprintf(s, "skins/%s/loadjuke.alp", curr_skin);
    AlphaLoad(s, &loadjuke, 2);

    sprintf(s, "skins/%s/loadpop.pos", curr_skin);
    WadPositionFile(s);
    WadReadFile((char *) &memcard_positions, sizeof(memcard_positions));
    // a wide first icon is the area of all 16, four by four, and the second is the sb_ rectangle
    if (memcard_positions.icon[0].w > 50) {
        sb_x = memcard_positions.icon[1].x;
        sb_y = memcard_positions.icon[1].y;
        sb_w = memcard_positions.icon[1].w;
        sb_h = memcard_positions.icon[1].h;

        dx = memcard_positions.icon[0].x;
        dy = memcard_positions.icon[0].y;
        dw = memcard_positions.icon[0].w / 4;
        ow = (dw - 24) / 2;
        dh = memcard_positions.icon[0].h / 4;
        oh = (dh - 12) / 2;
        for (ic = 0; ic < 16; ic++) {
            memcard_positions.icon[ic].x = ic % 4 * dw + dx + ow;
            memcard_positions.icon[ic].y = ic / 4 * dh + dy + oh;
            memcard_positions.icon[ic].w = 24;
            memcard_positions.icon[ic].h = 12;
        }
    }

    if (booting) {
        UpdateLoadingScreen(baseperc + 35);
    }

    sprintf(s, "skins/%s/messpop.alp", curr_skin);
    AlphaLoad(s, &messpop, 2);

    sprintf(s, "skins/%s/messpop2.alp", curr_skin);
    AlphaLoad(s, &messpop2, 2);

    sprintf(s, "skins/%s/messpop3.alp", curr_skin);
    AlphaLoad(s, &messpop3, 2);

    SS_clear_effects();
    for (i = 1; i < 11; i++) {
        sprintf(s, "skins/%s/sfx%d.vag", curr_skin, i);
        SS_comms_load_vag(s, -i, 0);
    }

    if (booting) {
        UpdateLoadingScreen(baseperc + 40);
    }
    TRACK_LEFT = main_positions.track_window.x;
    TRACK_WIDTH = main_positions.track_window.w;
    TRACK_TOP = main_positions.track_window.y;
    TRACK_HEIGHT = main_positions.track_window.h;

    TRACK_TOP += 12;
    TRACK_HEIGHT -= 12;

    MAX_ROWS_ON_SCREEN = (TRACK_HEIGHT - 12) / 12 + 2;

    RIFF_PALETTE = TRACK_LEFT;
    VID_PAL = RIFF_PALETTE + 24;
    TIME_TRACK = VID_PAL + 24;
    LABEL_TRACK = TIME_TRACK + 36;
    VOL_TRACK = LABEL_TRACK + 24;
    BPM_TRACK = VOL_TRACK + 24;
    SFX_TRACK = BPM_TRACK + 24;
    RHYTHM_TRACK = SFX_TRACK + 24;
    BASS_TRACK = RHYTHM_TRACK + 24;
    MELODY_TRACK = BASS_TRACK + 24;
    VOCALS_TRACK = MELODY_TRACK + 24;
    WAVE_TRACK = VOCALS_TRACK + 24;
    PARTICLE_TRACK = WAVE_TRACK + 24;
    DELTAMAP_TRACK = PARTICLE_TRACK + 24;
    PALETTE_TRACK = DELTAMAP_TRACK + 24;

    render_set_preview_window(main_positions.videopreview.x, main_positions.videopreview.y,
            main_positions.videopreview.w, main_positions.videopreview.h);

    printf("########################### MEM AFTER  SKINS = %d BYTES\n", get_free_mem());
}

/*
================
Draw_Skin_Icons

Draws an icon of the skin menu and puts its help text, or the name of the skin folder under the pointer, on
the hint line
================
*/
void Draw_Skin_Icons(MENU *menu, CELL *cell)
{
    int i;
    int thecell;

    if (cell->dataptr1) {
        i = (int) cell->dataptr1;
        TexturedSpritePacket(FontTex, cell->x << 4, cell->y << 4, vitems[i].w << 4, vitems[i].h << 4, 128, 128, 128,
                vitems[i].x << 4, vitems[i].y << 4, (vitems[i].x + vitems[i].w) << 4, (vitems[i].y + vitems[i].h) << 4,
                250);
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

    if (cell->action == skin_left) {
        strcpy(the_hint[0], Translate(365));
    }
    if (cell->action == skin_right) {
        strcpy(the_hint[0], Translate(366));
    }
    if (cell->action == Skin_Ok) {
        strcpy(the_hint[0], Translate(44));
    }
    if (cell->action == Skin_Canc) {
        strcpy(the_hint[0], Translate(41));
    }
    if (pointer.posy >= TRACK_TOP && pointer.posy <= TRACK_TOP + 12) {
        thecell = (pointer.posx - TRACK_LEFT) / 24.0f;
        // skin 3, the jester skin, has no folder while it is locked
        if (thecell >= 3 && allow_jester_skin == 0) {
            thecell++;
        }
        if (thecell < numSkins) {
            DirectoryItem(&skins, thecell, the_hint[0]);
        }
    }
}

/*
================
skin_draw_header

Draws the bar over the folders: the skin's name between two arrows
================
*/
void skin_draw_header(void)
{
    FontColour(&mainfont, 128, 128, 128);
    RectPacketShaded(TRACK_LEFT << 4, (TRACK_TOP - 12) << 4, (TRACK_LEFT + TRACK_WIDTH) << 4, TRACK_TOP << 4, 20, 0, 0,
            0, 0, 0, 0, 127, 127);
    FontCentre(&mainfont, skinname, TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH, TRACK_TOP - 14, 50, 1.0f, 0);

    TexturedSpritePacket(FontTex, (TRACK_LEFT + 5) << 4, (TRACK_TOP - 10) << 4, 192, 96, 255, 255, 0,
            vitems[154].x << 4, vitems[154].y << 4, (vitems[154].x + vitems[154].w) << 4,
            (vitems[154].y + vitems[154].h) << 4, 250);
    TexturedSpritePacket(FontTex, (TRACK_LEFT + TRACK_WIDTH - 17) << 4, (TRACK_TOP - 10) << 4, 192, 96, 255, 255, 0,
            (vitems[154].x + vitems[154].w) << 4, vitems[154].y << 4, vitems[154].x << 4,
            (vitems[154].y + vitems[154].h) << 4, 250);
}

/*
================
load_skin_thumbnail

Loads the small picture and the name of the shown skin
================
*/
void load_skin_thumbnail(void)
{
    char s[100];
    char t[100];

    if (ai.animation[9].flags & 8) {
        return;
    }
    DirectoryItem(&skins, viewSkin, t);
    sprintf(s, "skins/%s/thumb.alp", t);

    AlphaFreeVRAM(&thumbnail);
    AlphaFreeMainRAM(&thumbnail);
    AlphaLoad(s, &thumbnail, 2);

    DirectoryItem(&skins, viewSkin, skinname);
    do_thumbnail = 0;
}

/*
================
draw_thumbnail

Draws the small picture of the shown skin in the middle of the track window
================
*/
void draw_thumbnail(void)
{
    int l;
    int t;

    if (do_thumbnail) {
        return;
    }

    l = TRACK_LEFT + (TRACK_WIDTH - 240) / 2;
    t = TRACK_TOP + vitems[80].h + (TRACK_HEIGHT - vitems[80].h - 90) / 2;
    RectPacketShaded((l - 4) << 4, (t - 2) << 4, (l + 4 + 240) << 4, (t + 2 + 90) << 4, 190, 0, 0, 0, 0, 0, 0,
            63, 63);

    AlphaSendToVRAM(&thumbnail);
    TransTexturedSprite(&thumbnail, l << 4, t << 4, 240 << 4, 90 << 4, 128, 128, 128, 0, 0, 240 << 4,
            90 << 4, 200);
    AlphaFreeVRAM(&thumbnail);
}

/*
================
skin_left

Shows the skin before this one, round to the last
================
*/
void skin_left(void)
{
    do_thumbnail = 1;
    viewSkin--;
    if (viewSkin == 3 && allow_jester_skin == 0) {
        viewSkin--;
    }
    if (viewSkin < 0) {
        viewSkin = numSkins - 1;
    }
    SoundFXPlay(15);
}

/*
================
skin_right

Shows the next skin, round to the first
================
*/
void skin_right(void)
{
    do_thumbnail = 1;
    viewSkin++;
    if (viewSkin == 3 && allow_jester_skin == 0) {
        viewSkin++;
    }
    if (viewSkin >= numSkins) {
        viewSkin = 0;
    }
    SoundFXPlay(15);
}

/*
================
highlight_skin_folder

Gives the folder of the shown skin its own picture and all others the plain one
================
*/
void highlight_skin_folder(void)
{
    int i;
    int j;
    CELL *the_cell;

    if (!last_skin_cell) {
        return;
    }
    j = viewSkin;
    if (j >= 3 && allow_jester_skin == 0) {
        j--;
    }
    i = 0;
    the_cell = skinmenu->cell;
    while (the_cell) {
        if (i == j) {
            the_cell->dataptr1 = (void *) 64;
        } else {
            the_cell->dataptr1 = (void *) 65;
        }
        if (the_cell == last_skin_cell) {
            break;
        }
        the_cell = the_cell->nextcell;
        i++;
    }
}

/*
================
skin_loop

One frame of the skin menu
================
*/
void skin_loop(void)
{
    process_menu(skinmenu, 1, &paddata);
    if (gamemode != skin_loop) {
        return;
    }

    Draw_Screen();
    pad_icons(TRACK_LEFT, TRACK_TOP, TRACK_WIDTH);
    highlight_skin_folder();
    skin_draw_header();
    Draw_Track_Border();
    update_pointer();

    if (do_thumbnail) {
        load_skin_thumbnail();
    }
    draw_thumbnail();

    if (paddata.ONPADLleft) {
        skin_left();
    } else if (paddata.ONPADLright) {
        skin_right();
    }
}

/*
================
init_skin_list

Opens the skin menu from the main menu: a folder for each skin, cancel, OK and two arrows
================
*/
void init_skin_list(void)
{
    int x;
    int idx;
    int i;
    CELL *jumpto;

    if (gamemode != menu_loop) {
        return;
    }

    if (COVERMOUNT_DEMO) {
        show_message(Translate(389), 1, 0, 320 - messpop.origw / 2, 128 - messpop.origh / 2, NULL, NULL);
        return;
    }
    SoundFXPlay(5);
    AnimPlay(9, 5, &ai);

    old_left = TRACK_LEFT;
    old_top = TRACK_TOP;

    last_skin_cell = NULL;

    if (skinmenu) {
        menu_finish(skinmenu);
    }
    skinmenu = create_menu("Skin Menu", 1, 1, 1, 0, 0, Null_fnc, Null_fnc, Skin_Canc, Skin_Ok, Null_fnc, Null_fnc,
            Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, 0, 0,
            0, 640, 0, 256, 0, 0, 0);

    skinmenu->min_mvy = 0;
    skinmenu->max_mvy = 0;
    skinmenu->min_mvx = 0;
    skinmenu->max_mvx = 0;

    x = TRACK_LEFT;
    for (i = 0; i < numSkins; i++) {
        if (i == 3 && allow_jester_skin == 0) {
            continue;
        }
        idx = 65;
        last_skin_cell = addcell(skinmenu, Skin_Shortcut, 0, vitems[idx].w, vitems[idx].h, x, TRACK_TOP, (void *) idx,
                NULL, 4, Draw_Skin_Icons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
        x += vitems[idx].w;
    }
    idx = 45;
    jumpto = addcell(skinmenu, Skin_Canc, 0, vitems[idx].w, vitems[idx].h, x, TRACK_TOP, (void *) idx, NULL, 4,
            Draw_Skin_Icons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    x += vitems[idx].w;
    idx = 80;
    addcell(skinmenu, Skin_Ok, 0, vitems[idx].w, vitems[idx].h, x, TRACK_TOP, (void *) idx, NULL, 4, Draw_Skin_Icons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    x += vitems[idx].w;

    addcell(skinmenu, skin_left, 0, 24, 12, TRACK_LEFT, TRACK_TOP - 12, NULL, NULL, 4, Draw_Skin_Icons, NULL, NULL,
            NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(skinmenu, skin_right, 0, 24, 12, TRACK_LEFT + TRACK_WIDTH - 24, TRACK_TOP - 12, NULL, NULL, 4,
            Draw_Skin_Icons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);

    do_thumbnail = 1;

    viewSkin = currSkin;

    update_pointer_pos(jumpto->x + (jumpto->w / 2), jumpto->y + (jumpto->h / 2));

    skinsoldmode = gamemode;
    gamemode = skin_loop;
}

/*
================
SkinInit

At start-up: loads the pictures that all skins share, the fonts and icons and the list of skins, then the
skin of the settings
================
*/
void SkinInit(void)
{
    int i;
    int itemcount;
    int FontCount;

    AlphaLoad("common/jester.alp", &jester_logo, 2);
    AlphaLoad("common/popvid.alp", &video_popup, 2);
    AlphaLoad("common/popvidleft.alp", &video_popup_left, 2);
    AlphaLoad("common/popvidright.alp", &video_popup_right, 2);
    AlphaLoad("common/popvidsmall.alp", &video_popup_small, 2);

    AlphaLoad("common/jam/jamplay.alp", &jamplay, 2);
    AlphaLoad("common/jam/jamrec1.alp", jamrec, 2);
    AlphaLoad("common/jam/jamrec2.alp", &jamrec[1], 2);
    AlphaLoad("common/jam/jamrec3.alp", &jamrec[2], 2);
    AlphaLoad("common/jam/jamrec4.alp", &jamrec[3], 2);
    AlphaLoad("common/jam/jamrec5.alp", &jamrec[4], 2);
    AlphaLoad("common/jam/jamrec6.alp", &jamrec[5], 2);
    AlphaLoad("common/jam/jamrec7.alp", &jamrec[6], 2);
    AlphaLoad("common/jam/jamrec8.alp", &jamrec[7], 2);

    TimLoad("common/icons/icons.tim", FontTex, 2);
    WadPositionFile("common/icons/icons.idx");
    WadReadFile((char *) &FontCount, 4);
    for (i = 0; i <= FontCount; i++) {
        WadReadFile(&fontheader[i].delphi, sizeof(fontheader[i]));
        fontheader[i].colour.r = 128;
        fontheader[i].colour.g = 128;
        fontheader[i].colour.b = 128;
    }
    WadReadFile((char *) &itemcount, 4);
    for (i = 0; i <= itemcount; i++) {
        WadReadFile((char *) &vitems[i], sizeof(vitems[i]));
    }

    DirectoryRead(&skins, "skins");
    numSkins = DirectoryCount(&skins);

    currSkin = controler_conf.selected_skin;
    viewSkin = currSkin;
    SkinLoad(1);
}
