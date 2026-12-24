// menutest.c -- the main screen: its buttons and hints, the popups for volume, tempo and effect riffs, the on-screen
// keyboard, scrolling between the screen's parts and the riffs a new song starts with

#include "common.h"

MENU *BtnMenu = NULL;
MENU *labelbtns = NULL;
MENU *volbtns = NULL;
MENU *bpmbtns = NULL;
MENU *sfxbtns = NULL;
char name_changed = 0;
char enter_song_name = 0;
int cursor_count = 0;
int fadeval = 0;
int popup_riff_created = 0;
int ignore_start = 0;
int m_accel = 0;
int m_factor = 0;
RIFF *popup_riff;
int show_video;
char name[512];
int MAXCHAR;
int char_count;
int line_count;
int caps;
int line_length[10];
int ramp_type;
int volL;
int volR;
int bpmL;
int bpmR;
int sfx_type;
int sfx_depthL;
int sfx_depthR;
int sfx_delayL;
int sfx_delayR;
int sfx_fbackL;
int sfx_fbackR;
int orig_popup_posx;
int orig_popup_posy;
int labx;
int laby;
int labxto;
int popx;
int popy;
int popyto;

/*
================
do_full_screen

Shows the video over the whole screen, from the main screen or during playback
================
*/
void do_full_screen(void)
{
    if (gamemode != menu_loop && gamemode != play_song) {
        return;
    }
    render_init(1);
}

/*
================
do_full_scr

Like do_full_screen, with a click and with no video track selected
================
*/
void do_full_scr(void)
{
    SoundFXPlay(14);
    current_video_track = -1;
    do_full_screen();
}

/*
================
get_sfx_type

Writes the name of the effect type (0 to 9) into buffer
================
*/
void get_sfx_type(int type, char *buffer)
{
    switch (type) {
    case 0:
        strcpy(buffer, Translate(80));
        break;
    case 1:
        strcpy(buffer, Translate(81));
        break;
    case 2:
        strcpy(buffer, Translate(82));
        break;
    case 3:
        strcpy(buffer, Translate(83));
        break;
    case 4:
        strcpy(buffer, Translate(84));
        break;
    case 5:
        strcpy(buffer, Translate(85));
        break;
    case 6:
        strcpy(buffer, Translate(86));
        break;
    case 7:
        strcpy(buffer, Translate(87));
        break;
    case 8:
        strcpy(buffer, Translate(88));
        break;
    case 9:
        strcpy(buffer, Translate(89));
        break;
    }
}

/*
================
get_sfx_riff_name

Writes the name of an effect riff, "<effect>: <type>", into buffer
================
*/
void get_sfx_riff_name(int type, char *buffer)
{
    char the_type[20];

    get_sfx_type(type, the_type);
    sprintf(buffer, "%s: %s", Translate(10), the_type);
}

/*
================
exit_sfx

Cancels the effect popup. A riff that was made for the popup is deleted
================
*/
void exit_sfx(void)
{
    SoundFXPlay(17);

    if (popup_riff_created) {
        delete_riff(startheader, startcolumn, startriff, 0, 0);
        startcolumn->riff[startriff] = NULL;
    }

    popup_riff_created = 0;
    popup_mode = -1;
    BtnMenu->focus = 1;

    update_pointer_pos(orig_popup_posx, orig_popup_posy);
}

/*
================
exit_sfx_ok

Takes the popup's settings: saves the undo step, names the riff after the effect and sets the effect on
the riff's range
================
*/
void exit_sfx_ok(void)
{
    char buffer[50];

    SoundFXPlay(16);

    SS_get_bpm_vol_sfx_tracks((int) &SS_te);

    if (popup_riff_created == 0) {
        create_undo_hist(changed_cryteria, sfx_track, sfx_track->track_column,
                sfx_track->track_column->riff[startriff], startriff, NULL);
        memcpy(&last_sfx, &SS_te.sfx_track[startriff - 1], sizeof(last_sfx));
    }

    get_sfx_riff_name(sfx_type, buffer);
    free(popup_riff->name);
    popup_riff->name = memalign(64, strlen(buffer) + 1);
    memset(popup_riff->name, 0, strlen(buffer) + 1);
    strncpy(popup_riff->name, buffer, strlen(buffer));

    SS_new_fx_track_env(startriff - 1, endriff + 1 - startriff, sfx_delayL, sfx_delayR, sfx_depthL * 327,
            sfx_depthR * 327, sfx_fbackL, sfx_fbackR, sfx_type);
    SS_get_bpm_vol_sfx_tracks((int) &SS_te);

    if (popup_riff_created) {
        create_undo_hist(paste_riff, sfx_track, sfx_track->track_column, sfx_track->track_column->riff[startriff],
                startriff, NULL);
    }

    popup_riff_created = 0;
    popup_mode = -1;
    BtnMenu->focus = 1;

    update_pointer_pos(orig_popup_posx, orig_popup_posy);
}

/*
================
draw_sfx_buttons

Sets the hint for the effect popup button under the pointer
================
*/
void draw_sfx_buttons(MENU *menu, CELL *cell)
{
    char buffer[80];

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

    if (!strcmp(cell->dataptr1, "OK")) {
        strcpy(the_hint[0], Translate(40));
    } else if (!strcmp(cell->dataptr1, "CANCEL")) {
        strcpy(the_hint[0], Translate(41));
    } else if (!strcmp(cell->dataptr1, "FXLEFT")) {
        strcpy(the_hint[0], Translate(292));
    } else if (!strcmp(cell->dataptr1, "FXRIGHT")) {
        strcpy(the_hint[0], Translate(292));
    } else if (!strcmp(cell->dataptr1, "LEFTGAP1")) {
        strcpy(the_hint[0], Translate(339));
    } else if (!strcmp(cell->dataptr1, "RIGHTGAP1")) {
        strcpy(the_hint[0], Translate(340));
    } else if (!strcmp(cell->dataptr1, "LEFTGAP2")) {
        strcpy(the_hint[0], Translate(341));
    } else if (!strcmp(cell->dataptr1, "RIGHTGAP2")) {
        strcpy(the_hint[0], Translate(342));
    } else if (!strcmp(cell->dataptr1, "LEFTGAP3")) {
        strcpy(the_hint[0], Translate(343));
    } else if (!strcmp(cell->dataptr1, "RIGHTGAP3")) {
        strcpy(the_hint[0], Translate(344));
    } else {
        memcpy(buffer, cell->dataptr1, 10);
        if (buffer[6] == 'H' && buffer[7] == 'U') {
            strcpy(the_hint[0], "+100");
        }
        if (buffer[6] == 'H' && buffer[7] == 'D') {
            strcpy(the_hint[0], "-100");
        }
        if (buffer[6] == 'T' && buffer[7] == 'U') {
            strcpy(the_hint[0], "+10");
        }
        if (buffer[6] == 'T' && buffer[7] == 'D') {
            strcpy(the_hint[0], "-10");
        }
        if (buffer[6] == 'U' && buffer[7] == 'U') {
            strcpy(the_hint[0], "+1");
        }
        if (buffer[6] == 'U' && buffer[7] == 'D') {
            strcpy(the_hint[0], "-1");
        }
    }
}

/*
================
check_sfx_limits

Keeps depth, delay and feedback of both ends within 1 to 100
================
*/
void check_sfx_limits(void)
{
    if (sfx_depthL > 100) {
        sfx_depthL = 100;
    }
    if (sfx_depthL <= 0) {
        sfx_depthL = 1;
    }
    if (sfx_delayL > 100) {
        sfx_delayL = 100;
    }
    if (sfx_delayL <= 0) {
        sfx_delayL = 1;
    }
    if (sfx_fbackL > 100) {
        sfx_fbackL = 100;
    }
    if (sfx_fbackL <= 0) {
        sfx_fbackL = 1;
    }
    if (sfx_depthR > 100) {
        sfx_depthR = 100;
    }
    if (sfx_depthR <= 0) {
        sfx_depthR = 1;
    }
    if (sfx_delayR > 100) {
        sfx_delayR = 100;
    }
    if (sfx_delayR <= 0) {
        sfx_delayR = 1;
    }
    if (sfx_fbackR > 100) {
        sfx_fbackR = 100;
    }
    if (sfx_fbackR <= 0) {
        sfx_fbackR = 1;
    }
}

/*
================
init_sfx_entry

Opens the effect popup for the riff at startriff: makes its buttons, reads the riff's settings and puts the
pointer on Cancel
================
*/
void init_sfx_entry(void)
{
    int x;
    int y;

    BtnMenu->focus = 0;

    SoundFXPlay(15);

    if (sfxbtns) {
        menu_finish(sfxbtns);
    }
    sfxbtns = create_menu("sfx", 1, 1, 1, 0, 0, Null_fnc, Null_fnc, exit_sfx, exit_sfx_ok, Null_fnc, Null_fnc,
            Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, process_sfx, Null_fnc, 0,
            0, 0, 640, 0, 200, 0, 20, 20);

    sfxbtns->min_mvy = 0;
    sfxbtns->max_mvy = 0;
    sfxbtns->min_mvx = 0;
    sfxbtns->max_mvx = 0;

    x = (640 - sfxpop.origw) / 2;
    y = (200 - sfxpop.origh) / 2;

    if (currSkin == 7) {
        y -= 13;
    }

    popx = x;
    popy = y;
    popyto = y;
    if (currSkin == 5) {
        popy = -sfxpop.origh;
    }
    addcell(sfxbtns, NULL, 1, sfx_positions.left11up.w, sfx_positions.left11up.h, x + sfx_positions.left11up.x,
            y + sfx_positions.left11up.y, "LDEPTHHUP", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.left12up.w, sfx_positions.left12up.h, x + sfx_positions.left12up.x,
            y + sfx_positions.left12up.y, "LDEPTHTUP", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.left13up.w, sfx_positions.left13up.h, x + sfx_positions.left13up.x,
            y + sfx_positions.left13up.y, "LDEPTHUUP", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.left21up.w, sfx_positions.left21up.h, x + sfx_positions.left21up.x,
            y + sfx_positions.left21up.y, "LDELAYHUP", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.left22up.w, sfx_positions.left22up.h, x + sfx_positions.left22up.x,
            y + sfx_positions.left22up.y, "LDELAYTUP", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.left23up.w, sfx_positions.left23up.h, x + sfx_positions.left23up.x,
            y + sfx_positions.left23up.y, "LDELAYUUP", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.left31up.w, sfx_positions.left31up.h, x + sfx_positions.left31up.x,
            y + sfx_positions.left31up.y, "LFBACKHUP", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.left32up.w, sfx_positions.left32up.h, x + sfx_positions.left32up.x,
            y + sfx_positions.left32up.y, "LFBACKTUP", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.left33up.w, sfx_positions.left33up.h, x + sfx_positions.left33up.x,
            y + sfx_positions.left33up.y, "LFBACKUUP", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.left11down.w, sfx_positions.left11down.h, x + sfx_positions.left11down.x,
            y + sfx_positions.left11down.y, "LDEPTHHDN", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.left12down.w, sfx_positions.left12down.h, x + sfx_positions.left12down.x,
            y + sfx_positions.left12down.y, "LDEPTHTDN", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.left13down.w, sfx_positions.left13down.h, x + sfx_positions.left13down.x,
            y + sfx_positions.left13down.y, "LDEPTHUDN", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.left21down.w, sfx_positions.left21down.h, x + sfx_positions.left21down.x,
            y + sfx_positions.left21down.y, "LDELAYHDN", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.left22down.w, sfx_positions.left22down.h, x + sfx_positions.left22down.x,
            y + sfx_positions.left22down.y, "LDELAYTDN", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.left23down.w, sfx_positions.left23down.h, x + sfx_positions.left23down.x,
            y + sfx_positions.left23down.y, "LDELAYUDN", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.left31down.w, sfx_positions.left31down.h, x + sfx_positions.left31down.x,
            y + sfx_positions.left31down.y, "LFBACKHDN", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.left32down.w, sfx_positions.left32down.h, x + sfx_positions.left32down.x,
            y + sfx_positions.left32down.y, "LFBACKTDN", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.left33down.w, sfx_positions.left33down.h, x + sfx_positions.left33down.x,
            y + sfx_positions.left33down.y, "LFBACKUDN", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.right11up.w, sfx_positions.right11up.h, x + sfx_positions.right11up.x,
            y + sfx_positions.right11up.y, "RDEPTHHUP", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.right12up.w, sfx_positions.right12up.h, x + sfx_positions.right12up.x,
            y + sfx_positions.right12up.y, "RDEPTHTUP", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.right13up.w, sfx_positions.right13up.h, x + sfx_positions.right13up.x,
            y + sfx_positions.right13up.y, "RDEPTHUUP", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.right21up.w, sfx_positions.right21up.h, x + sfx_positions.right21up.x,
            y + sfx_positions.right21up.y, "RDELAYHUP", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.right22up.w, sfx_positions.right22up.h, x + sfx_positions.right22up.x,
            y + sfx_positions.right22up.y, "RDELAYTUP", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.right23up.w, sfx_positions.right23up.h, x + sfx_positions.right23up.x,
            y + sfx_positions.right23up.y, "RDELAYUUP", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.right31up.w, sfx_positions.right31up.h, x + sfx_positions.right31up.x,
            y + sfx_positions.right31up.y, "RFBACKHUP", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.right32up.w, sfx_positions.right32up.h, x + sfx_positions.right32up.x,
            y + sfx_positions.right32up.y, "RFBACKTUP", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.right33up.w, sfx_positions.right33up.h, x + sfx_positions.right33up.x,
            y + sfx_positions.right33up.y, "RFBACKUUP", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.right11down.w, sfx_positions.right11down.h,
            x + sfx_positions.right11down.x, y + sfx_positions.right11down.y, "RDEPTHHDN", NULL, 4, draw_sfx_buttons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.right12down.w, sfx_positions.right12down.h,
            x + sfx_positions.right12down.x, y + sfx_positions.right12down.y, "RDEPTHTDN", NULL, 4, draw_sfx_buttons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.right13down.w, sfx_positions.right13down.h,
            x + sfx_positions.right13down.x, y + sfx_positions.right13down.y, "RDEPTHUDN", NULL, 4, draw_sfx_buttons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.right21down.w, sfx_positions.right21down.h,
            x + sfx_positions.right21down.x, y + sfx_positions.right21down.y, "RDELAYHDN", NULL, 4, draw_sfx_buttons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.right22down.w, sfx_positions.right22down.h,
            x + sfx_positions.right22down.x, y + sfx_positions.right22down.y, "RDELAYTDN", NULL, 4, draw_sfx_buttons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.right23down.w, sfx_positions.right23down.h,
            x + sfx_positions.right23down.x, y + sfx_positions.right23down.y, "RDELAYUDN", NULL, 4, draw_sfx_buttons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.right31down.w, sfx_positions.right31down.h,
            x + sfx_positions.right31down.x, y + sfx_positions.right31down.y, "RFBACKHDN", NULL, 4, draw_sfx_buttons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.right32down.w, sfx_positions.right32down.h,
            x + sfx_positions.right32down.x, y + sfx_positions.right32down.y, "RFBACKTDN", NULL, 4, draw_sfx_buttons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 1, sfx_positions.right33down.w, sfx_positions.right33down.h,
            x + sfx_positions.right33down.x, y + sfx_positions.right33down.y, "RFBACKUDN", NULL, 4, draw_sfx_buttons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);

    addcell(sfxbtns, NULL, 0, sfx_positions.effectl.w, sfx_positions.effectl.h, x + sfx_positions.effectl.x,
            y + sfx_positions.effectl.y, "FXLEFT", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1,
            0, 2, NULL);
    addcell(sfxbtns, NULL, 0, sfx_positions.effectr.w, sfx_positions.effectr.h, x + sfx_positions.effectr.x,
            y + sfx_positions.effectr.y, "FXRIGHT", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128, 128,
            1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 0, sfx_positions.ok.w, sfx_positions.ok.h, x + sfx_positions.ok.x, y + sfx_positions.ok.y,
            "OK", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 0, sfx_positions.cancel.w, sfx_positions.cancel.h, x + sfx_positions.cancel.x,
            y + sfx_positions.cancel.y, "CANCEL", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1,
            0, 2, NULL);

    addcell(sfxbtns, NULL, 0, sfx_positions.leftgap1.w, sfx_positions.leftgap1.h, x + sfx_positions.leftgap1.x,
            y + sfx_positions.leftgap1.y, "LEFTGAP1", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128, 128,
            1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 0, sfx_positions.leftgap2.w, sfx_positions.leftgap2.h, x + sfx_positions.leftgap2.x,
            y + sfx_positions.leftgap2.y, "LEFTGAP2", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128, 128,
            1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 0, sfx_positions.leftgap3.w, sfx_positions.leftgap3.h, x + sfx_positions.leftgap3.x,
            y + sfx_positions.leftgap3.y, "LEFTGAP3", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128, 128,
            1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 0, sfx_positions.rightgap1.w, sfx_positions.rightgap1.h, x + sfx_positions.rightgap1.x,
            y + sfx_positions.rightgap1.y, "RIGHTGAP1", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 0, sfx_positions.rightgap2.w, sfx_positions.rightgap2.h, x + sfx_positions.rightgap2.x,
            y + sfx_positions.rightgap2.y, "RIGHTGAP2", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(sfxbtns, NULL, 0, sfx_positions.rightgap3.w, sfx_positions.rightgap3.h, x + sfx_positions.rightgap3.x,
            y + sfx_positions.rightgap3.y, "RIGHTGAP3", NULL, 4, draw_sfx_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);

    SS_get_bpm_vol_sfx_tracks((int) &SS_te);
    sfx_depthL = (unsigned short) (SS_te.sfx_track[startriff - 1].from_depth / 327);
    sfx_depthR = (unsigned short) (SS_te.sfx_track[startriff - 1].to_depth / 327);
    sfx_delayL = SS_te.sfx_track[startriff - 1].from_delay;
    sfx_delayR = SS_te.sfx_track[startriff - 1].to_delay;
    sfx_fbackL = SS_te.sfx_track[startriff - 1].from_feedback;
    sfx_fbackR = SS_te.sfx_track[startriff - 1].to_feedback;
    sfx_type = SS_te.sfx_track[startriff - 1].reverb_type;

    check_sfx_limits();

    m_accel = 0;
    m_factor = 0;

    orig_popup_posx = pointer.posx;
    orig_popup_posy = pointer.posy;
    update_pointer_pos(x + sfx_positions.cancel.x + sfx_positions.cancel.w / 2,
            y + sfx_positions.cancel.y + sfx_positions.cancel.h / 2);
}

/*
================
enter_sfx

Draws the effect popup for one frame and reads the pad. Left and right on the d-pad change the effect type
================
*/
void enter_sfx(void)
{
    char s[50];
    int show_depth;
    int x;
    int y;
    int wincr;
    int show_delay_feedback;

    if (fadeval < 63) {
        fadeval += 12;
    }
    RectPacketShaded(0, 0, 10240, 3200, 599, 0, 0, 0, 0, 0, 0, fadeval, fadeval);

    if (popy < popyto) {
        popy += 12;
        if (popy > popyto) {
            popy = popyto;
        }
    }
    x = popx;
    y = popy;

    AlphaSendToVRAM(&sfxpop);
    TransTexturedSprite(&sfxpop, x << 4, y << 4, sfxpop.origw << 4, sfxpop.origh << 4, 128, 128, 128, 0, 0,
            sfxpop.origw << 4, sfxpop.origh << 4, 600);
    AlphaFreeVRAM(&sfxpop);

    show_depth = sfx_type != 0;
    show_delay_feedback = sfx_type >= 7 && sfx_type < 9;

    get_sfx_type(sfx_type, s);
    FontColour(&mainfont, 128, 128, 128);
    if (currSkin == 3) {
        FontColour(&mainfont, 0, 0, 0);
    }
    if (currSkin == 9) {
        FontColour(&mainfont, 0, 0, 0);
    }
    FontCentre(&mainfont, s, x + sfx_positions.effectgap.x, x + sfx_positions.effectgap.x + sfx_positions.effectgap.w,
            y + sfx_positions.effectgap.y - 2, 610, 1.0f, 7);

    if (show_depth) {
        FontColour(&mainfont, 255, 255, 0);
        if (currSkin == 6) {
            FontColour(&mainfont, 0, 0, 0);
        }
        if (currSkin == 9) {
            FontColour(&mainfont, 0, 0, 0);
        }
    } else {
        FontColour(&mainfont, 40, 40, 40);
    }
    wincr = sfx_positions.leftgap1.w / 3;
    sprintf(s, "%03d", sfx_depthL);
    FontDraw(&mainfont, s, x + sfx_positions.leftgap1.x, y + sfx_positions.leftgap1.y - 2, 610, 1.0f, wincr);
    wincr = sfx_positions.rightgap1.w / 3;
    sprintf(s, "%03d", sfx_depthR);
    FontDraw(&mainfont, s, x + sfx_positions.rightgap1.x, y + sfx_positions.rightgap1.y - 2, 610, 1.0f, wincr);

    if (show_delay_feedback) {
        FontColour(&mainfont, 255, 255, 0);
        if (currSkin == 6) {
            FontColour(&mainfont, 0, 0, 0);
        }
        if (currSkin == 9) {
            FontColour(&mainfont, 0, 0, 0);
        }
    } else {
        FontColour(&mainfont, 40, 40, 40);
    }
    wincr = sfx_positions.leftgap2.w / 3;
    sprintf(s, "%03d", sfx_delayL);
    FontDraw(&mainfont, s, x + sfx_positions.leftgap2.x, y + sfx_positions.leftgap2.y - 2, 610, 1.0f, wincr);
    wincr = sfx_positions.leftgap2.w / 3;
    sprintf(s, "%03d", sfx_delayR);
    FontDraw(&mainfont, s, x + sfx_positions.rightgap2.x, y + sfx_positions.rightgap2.y - 2, 610, 1.0f, wincr);

    if (show_delay_feedback) {
        FontColour(&mainfont, 255, 255, 0);
        if (currSkin == 6) {
            FontColour(&mainfont, 0, 0, 0);
        }
        if (currSkin == 9) {
            FontColour(&mainfont, 0, 0, 0);
        }
    } else {
        FontColour(&mainfont, 40, 40, 40);
    }
    wincr = sfx_positions.leftgap3.w / 3;
    sprintf(s, "%03d", sfx_fbackL);
    FontDraw(&mainfont, s, x + sfx_positions.leftgap3.x, y + sfx_positions.leftgap3.y - 2, 610, 1.0f, wincr);
    wincr = sfx_positions.rightgap3.w / 3;
    sprintf(s, "%03d", sfx_fbackR);
    FontDraw(&mainfont, s, x + sfx_positions.rightgap3.x, y + sfx_positions.rightgap3.y - 2, 610, 1.0f, wincr);

    if (paddata.ONPADLleft) {
        SoundFXPlay(15);
        sfx_type--;
        if (sfx_type < 0) {
            sfx_type = 9;
        }
    } else if (paddata.ONPADLright) {
        SoundFXPlay(15);
        sfx_type++;
        if (sfx_type >= 10) {
            sfx_type = 0;
        }
    }
    process_menu(sfxbtns, 1, &paddata);
    if (paddata.OFFJOYRb) {
        m_accel = 0;
        m_factor = 0;
    }
}

/*
================
process_sfx

Acts on the effect popup button that was pressed. A held arrow button repeats
================
*/
void process_sfx(void)
{
    int show_depth;
    int show_delay_feedback;
    int depth_pressed;
    int other_pressed;

    if (!strcmp(sfxbtns->Present_cell->dataptr1, "OK")) {
        exit_sfx_ok();
        return;
    } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "CANCEL")) {
        exit_sfx();
        return;
    }

    show_delay_feedback = sfx_type >= 7 && sfx_type < 9;
    show_depth = sfx_type != 0;

    if (paddata.JOYRb) {
        m_accel++;
        if (m_accel % 10 == 0) {
            m_factor++;
        }
    }
    // on the first frame of the press, then every sixth frame
    if ((m_accel == 1 && m_factor == 0) || (m_accel % 6 == 0 && m_accel > 10)) {
        depth_pressed = show_depth;
        other_pressed = show_delay_feedback;

        if (show_depth) {
            if (!strcmp(sfxbtns->Present_cell->dataptr1, "LDEPTHHUP")) {
                sfx_depthL += 100;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "LDEPTHTUP")) {
                sfx_depthL += 10;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "LDEPTHUUP")) {
                sfx_depthL++;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "LDEPTHHDN")) {
                sfx_depthL -= 100;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "LDEPTHTDN")) {
                sfx_depthL -= 10;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "LDEPTHUDN")) {
                sfx_depthL--;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "RDEPTHHUP")) {
                sfx_depthR += 100;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "RDEPTHTUP")) {
                sfx_depthR += 10;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "RDEPTHUUP")) {
                sfx_depthR++;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "RDEPTHHDN")) {
                sfx_depthR -= 100;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "RDEPTHTDN")) {
                sfx_depthR -= 10;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "RDEPTHUDN")) {
                sfx_depthR--;
            } else {
                depth_pressed = 0;
            }
        }
        if (show_delay_feedback) {
            if (!strcmp(sfxbtns->Present_cell->dataptr1, "LDELAYHUP")) {
                sfx_delayL += 100;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "LDELAYTUP")) {
                sfx_delayL += 10;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "LDELAYUUP")) {
                sfx_delayL++;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "LDELAYHDN")) {
                sfx_delayL -= 100;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "LDELAYTDN")) {
                sfx_delayL -= 10;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "LDELAYUDN")) {
                sfx_delayL--;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "RDELAYHUP")) {
                sfx_delayR += 100;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "RDELAYTUP")) {
                sfx_delayR += 10;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "RDELAYUUP")) {
                sfx_delayR++;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "RDELAYHDN")) {
                sfx_delayR -= 100;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "RDELAYTDN")) {
                sfx_delayR -= 10;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "RDELAYUDN")) {
                sfx_delayR--;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "LFBACKHUP")) {
                sfx_fbackL += 100;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "LFBACKTUP")) {
                sfx_fbackL += 10;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "LFBACKUUP")) {
                sfx_fbackL++;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "LFBACKHDN")) {
                sfx_fbackL -= 100;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "LFBACKTDN")) {
                sfx_fbackL -= 10;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "LFBACKUDN")) {
                sfx_fbackL--;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "RFBACKHUP")) {
                sfx_fbackR += 100;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "RFBACKTUP")) {
                sfx_fbackR += 10;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "RFBACKUUP")) {
                sfx_fbackR++;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "RFBACKHDN")) {
                sfx_fbackR -= 100;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "RFBACKTDN")) {
                sfx_fbackR -= 10;
            } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "RFBACKUDN")) {
                sfx_fbackR--;
            } else {
                other_pressed = 0;
            }
        }
        if (depth_pressed || other_pressed) {
            SoundFXPlay(15);
        }
    }

    if (!strcmp(sfxbtns->Present_cell->dataptr1, "FXLEFT")) {
        sfx_type--;
        if (sfx_type < 0) {
            sfx_type = 9;
        }
        SoundFXPlay(15);
    } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "FXRIGHT")) {
        sfx_type++;
        if (sfx_type >= 10) {
            sfx_type = 0;
        }
        SoundFXPlay(15);
    } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "LEFTGAP1") && show_depth) {
        sfx_depthR = sfx_depthL;
        SoundFXPlay(15);
    } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "LEFTGAP2") && show_delay_feedback) {
        sfx_delayR = sfx_delayL;
        SoundFXPlay(15);
    } else if (!strcmp(sfxbtns->Present_cell->dataptr1, "LEFTGAP3") && show_delay_feedback) {
        sfx_fbackR = sfx_fbackL;
        SoundFXPlay(15);
    }
    check_sfx_limits();
}

/*
================
LeeToPaulRamp

Turns a ramp id of the sound code (1 to 6) into the popup's ramp shape (0 to 2)
================
*/
int LeeToPaulRamp(int ramp)
{
    if (ramp == 1) {
        return 0;
    }
    if (ramp == 3) {
        return 1;
    }
    if (ramp == 4) {
        return 2;
    }
    if (ramp == 2) {
        return 0;
    }
    if (ramp == 5) {
        return 1;
    }
    if (ramp == 6) {
        return 2;
    }
    return 0;
}

/*
================
PaulToLeeRamp

Turns the popup's ramp shape into the sound code's ramp id, which also depends on whether the value rises
or falls
================
*/
int PaulToLeeRamp(int ramp, int from, int to)
{
    if (from < to && ramp == 0) {
        return 1;
    }
    if (from < to && ramp == 1) {
        return 3;
    }
    if (from < to && ramp == 2) {
        return 4;
    }
    if (from > to && ramp == 0) {
        return 2;
    }
    if (from > to && ramp == 1) {
        return 5;
    }
    if (from > to && ramp == 2) {
        return 6;
    }
    return 1;
}

/*
================
get_bpm_riff_name

Writes the name of a tempo riff, "<tempo>: from - to", into buffer
================
*/
void get_bpm_riff_name(int from, int to, char *buffer)
{
    sprintf(buffer, "%s: %03d - %03d", Translate(8), from, to);
}

/*
================
exit_bpm

Cancels the tempo popup. A riff that was made for the popup is deleted
================
*/
void exit_bpm(void)
{
    SoundFXPlay(17);

    if (popup_riff_created) {
        delete_riff(startheader, startcolumn, startriff, 0, 0);
        startcolumn->riff[startriff] = NULL;
    }

    popup_riff_created = 0;
    popup_mode = -1;
    BtnMenu->focus = 1;

    update_pointer_pos(orig_popup_posx, orig_popup_posy);
}

/*
================
exit_bpm_ok

Takes the popup's settings: saves the undo step, names the riff and sets the tempo ramp on its range
================
*/
void exit_bpm_ok(void)
{
    char buffer[50];

    SoundFXPlay(16);

    SS_get_bpm_vol_sfx_tracks((int) &SS_te);
    if (popup_riff_created == 0) {
        create_undo_hist(changed_cryteria, bpm_track, bpm_track->track_column,
                bpm_track->track_column->riff[startriff], startriff, NULL);
        memcpy(&last_bpm, &SS_te.bpm_track[startriff - 1], sizeof(last_bpm));
    }

    get_bpm_riff_name(bpmL, bpmR, buffer);
    free(popup_riff->name);
    popup_riff->name = memalign(64, strlen(buffer) + 1);
    memset(popup_riff->name, 0, strlen(buffer) + 1);
    strncpy(popup_riff->name, buffer, strlen(buffer));

    SS_new_bpm_track_env(startriff - 1, endriff + 1 - startriff, bpmL, bpmR, PaulToLeeRamp(ramp_type, bpmL, bpmR));
    SS_get_bpm_vol_sfx_tracks((int) &SS_te);

    if (popup_riff_created) {
        create_undo_hist(paste_riff, bpm_track, bpm_track->track_column, bpm_track->track_column->riff[startriff],
                startriff, NULL);
    }

    popup_riff_created = 0;
    popup_mode = -1;
    BtnMenu->focus = 1;

    update_pointer_pos(orig_popup_posx, orig_popup_posy);
}

/*
================
draw_bpm_buttons

Sets the hint for the tempo popup button under the pointer
================
*/
void draw_bpm_buttons(MENU *menu, CELL *cell)
{
    char buffer[80];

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

    if (!strcmp(cell->dataptr1, "OKAY")) {
        strcpy(the_hint[0], Translate(40));
    } else if (!strcmp(cell->dataptr1, "CANCEL")) {
        strcpy(the_hint[0], Translate(41));
    } else if (!strcmp(cell->dataptr1, "RAMP")) {
        strcpy(the_hint[0], Translate(293));
    } else if (!strcmp(cell->dataptr1, "LEFTGAP")) {
        strcpy(the_hint[0], Translate(347));
    } else if (!strcmp(cell->dataptr1, "RIGHTGAP")) {
        strcpy(the_hint[0], Translate(348));
    } else {
        memcpy(buffer, cell->dataptr1, 10);
        if (buffer[1] == 'H' && buffer[4] == 'U') {
            strcpy(the_hint[0], "+100");
        }
        if (buffer[1] == 'H' && buffer[4] == 'D') {
            strcpy(the_hint[0], "-100");
        }
        if (buffer[1] == 'T' && buffer[4] == 'U') {
            strcpy(the_hint[0], "+10");
        }
        if (buffer[1] == 'T' && buffer[4] == 'D') {
            strcpy(the_hint[0], "-10");
        }
        if (buffer[1] == 'U' && buffer[4] == 'U') {
            strcpy(the_hint[0], "+1");
        }
        if (buffer[1] == 'U' && buffer[4] == 'D') {
            strcpy(the_hint[0], "-1");
        }
    }
}

/*
================
init_bpm_entry

Opens the tempo popup for the riff at startriff. A riff without a ramp starts from the ramps next to it
================
*/
void init_bpm_entry(void)
{
    int x;
    int y;
    int getprevious;
    int getnext;

    BtnMenu->focus = 0;

    SoundFXPlay(15);

    if (bpmbtns) {
        menu_finish(bpmbtns);
    }
    bpmbtns = create_menu("BPM", 1, 1, 1, 0, 0, Null_fnc, Null_fnc, exit_bpm, exit_bpm_ok, Null_fnc, Null_fnc,
            Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, process_bpm, Null_fnc, 0,
            0, 0, 640, 0, 200, 0, 20, 20);

    bpmbtns->min_mvy = 0;
    bpmbtns->max_mvy = 0;
    bpmbtns->min_mvx = 0;
    bpmbtns->max_mvx = 0;

    x = (640 - bpmpop.origw) / 2;
    y = (200 - bpmpop.origh) / 2;
    popx = x;
    popy = y;
    popyto = y;
    if (currSkin == 5) {
        popy = -bpmpop.origh;
    }
    addcell(bpmbtns, NULL, 1, bpm_positions.left1up.w, bpm_positions.left1up.h, x + bpm_positions.left1up.x,
            y + bpm_positions.left1up.y, "LHUNUP", NULL, 4, draw_bpm_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1,
            0, 2, NULL);
    addcell(bpmbtns, NULL, 1, bpm_positions.left2up.w, bpm_positions.left2up.h, x + bpm_positions.left2up.x,
            y + bpm_positions.left2up.y, "LTENUP", NULL, 4, draw_bpm_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1,
            0, 2, NULL);
    addcell(bpmbtns, NULL, 1, bpm_positions.left3up.w, bpm_positions.left3up.h, x + bpm_positions.left3up.x,
            y + bpm_positions.left3up.y, "LUNTUP", NULL, 4, draw_bpm_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1,
            0, 2, NULL);
    addcell(bpmbtns, NULL, 1, bpm_positions.right1up.w, bpm_positions.right1up.h, x + bpm_positions.right1up.x,
            y + bpm_positions.right1up.y, "RHUNUP", NULL, 4, draw_bpm_buttons, NULL, NULL, NULL, NULL, 128, 128, 128,
            1, 0, 2, NULL);
    addcell(bpmbtns, NULL, 1, bpm_positions.right2up.w, bpm_positions.right2up.h, x + bpm_positions.right2up.x,
            y + bpm_positions.right2up.y, "RTENUP", NULL, 4, draw_bpm_buttons, NULL, NULL, NULL, NULL, 128, 128, 128,
            1, 0, 2, NULL);
    addcell(bpmbtns, NULL, 1, bpm_positions.right3up.w, bpm_positions.right3up.h, x + bpm_positions.right3up.x,
            y + bpm_positions.right3up.y, "RUNTUP", NULL, 4, draw_bpm_buttons, NULL, NULL, NULL, NULL, 128, 128, 128,
            1, 0, 2, NULL);
    addcell(bpmbtns, NULL, 1, bpm_positions.left1down.w, bpm_positions.left1down.h, x + bpm_positions.left1down.x,
            y + bpm_positions.left1down.y, "LHUNDN", NULL, 4, draw_bpm_buttons, NULL, NULL, NULL, NULL, 128, 128, 128,
            1, 0, 2, NULL);
    addcell(bpmbtns, NULL, 1, bpm_positions.left2down.w, bpm_positions.left2down.h, x + bpm_positions.left2down.x,
            y + bpm_positions.left2down.y, "LTENDN", NULL, 4, draw_bpm_buttons, NULL, NULL, NULL, NULL, 128, 128, 128,
            1, 0, 2, NULL);
    addcell(bpmbtns, NULL, 1, bpm_positions.left3down.w, bpm_positions.left3down.h, x + bpm_positions.left3down.x,
            y + bpm_positions.left3down.y, "LUNTDN", NULL, 4, draw_bpm_buttons, NULL, NULL, NULL, NULL, 128, 128, 128,
            1, 0, 2, NULL);
    addcell(bpmbtns, NULL, 1, bpm_positions.right1down.w, bpm_positions.right1down.h, x + bpm_positions.right1down.x,
            y + bpm_positions.right1down.y, "RHUNDN", NULL, 4, draw_bpm_buttons, NULL, NULL, NULL, NULL, 128, 128, 128,
            1, 0, 2, NULL);
    addcell(bpmbtns, NULL, 1, bpm_positions.right2down.w, bpm_positions.right2down.h, x + bpm_positions.right2down.x,
            y + bpm_positions.right2down.y, "RTENDN", NULL, 4, draw_bpm_buttons, NULL, NULL, NULL, NULL, 128, 128, 128,
            1, 0, 2, NULL);
    addcell(bpmbtns, NULL, 1, bpm_positions.right3down.w, bpm_positions.right3down.h, x + bpm_positions.right3down.x,
            y + bpm_positions.right3down.y, "RUNTDN", NULL, 4, draw_bpm_buttons, NULL, NULL, NULL, NULL, 128, 128, 128,
            1, 0, 2, NULL);

    addcell(bpmbtns, NULL, 0, bpm_positions.rampselect.w, bpm_positions.rampselect.h, x + bpm_positions.rampselect.x,
            y + bpm_positions.rampselect.y, "RAMP", NULL, 4, draw_bpm_buttons, NULL, NULL, NULL, NULL, 128, 128, 128,
            1, 0, 2, NULL);
    addcell(bpmbtns, NULL, 0, bpm_positions.ok.w, bpm_positions.ok.h, x + bpm_positions.ok.x, y + bpm_positions.ok.y,
            "OKAY", NULL, 4, draw_bpm_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(bpmbtns, NULL, 0, bpm_positions.cancel.w, bpm_positions.cancel.h, x + bpm_positions.cancel.x,
            y + bpm_positions.cancel.y, "CANCEL", NULL, 4, draw_bpm_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1,
            0, 2, NULL);

    addcell(bpmbtns, NULL, 0, bpm_positions.leftgap.w, bpm_positions.leftgap.h, x + bpm_positions.leftgap.x,
            y + bpm_positions.leftgap.y, "LEFTGAP", NULL, 4, draw_bpm_buttons, NULL, NULL, NULL, NULL, 128, 128, 128,
            1, 0, 2, NULL);
    addcell(bpmbtns, NULL, 0, bpm_positions.rightgap.w, bpm_positions.rightgap.h, x + bpm_positions.rightgap.x,
            y + bpm_positions.rightgap.y, "RIGHTGAP", NULL, 4, draw_bpm_buttons, NULL, NULL, NULL, NULL, 128, 128, 128,
            1, 0, 2, NULL);

    SS_get_bpm_vol_sfx_tracks((int) &SS_te);

    if (SS_te.bpm_track[startriff - 1].ramp_id) {
        bpmL = SS_te.bpm_track[startriff - 1].from;
        bpmR = SS_te.bpm_track[startriff - 1].to;
        ramp_type = LeeToPaulRamp(SS_te.bpm_track[startriff - 1].ramp_id);
    } else {
        getprevious = startriff - 1;
        while (SS_te.bpm_track[getprevious].ramp_id == 0) {
            getprevious--;
            if (getprevious < 0) {
                getprevious = startriff - 1;
                break;
            }
        }
        getnext = startriff - 1;
        while (SS_te.bpm_track[getnext].ramp_id == 0) {
            getnext++;
            if (getnext >= 999) {
                getnext = startriff - 1;
                break;
            }
        }
        if (getprevious == startriff - 1) {
            bpmL = 130;
        } else {
            bpmL = SS_te.bpm_track[getprevious].to;
        }
        if (getnext == startriff - 1) {
            bpmR = bpmL;
        } else {
            bpmR = SS_te.bpm_track[getnext].from;
        }
        if (bpmL < bpmR) {
            ramp_type = LeeToPaulRamp(1);
        } else {
            ramp_type = LeeToPaulRamp(2);
        }
    }
    m_accel = 0;
    m_factor = 0;

    orig_popup_posx = (int) pointer.posx;
    orig_popup_posy = (int) pointer.posy;
    update_pointer_pos(x + bpm_positions.cancel.x + bpm_positions.cancel.w / 2,
            y + bpm_positions.cancel.y + bpm_positions.cancel.h / 2);
}

/*
================
enter_bpm

Draws the tempo popup for one frame and reads the pad
================
*/
void enter_bpm(void)
{
    char s[10];
    short tempbpm;
    short count;
    int x;
    int y;
    int wincr;
    int idx;

    if (fadeval < 63) {
        fadeval += 12;
    }
    RectPacketShaded(0, 0, 10240, 3200, 599, 0, 0, 0, 0, 0, 0, fadeval, fadeval);

    if (popy < popyto) {
        popy += 12;
        if (popy > popyto) {
            popy = popyto;
        }
    }
    x = popx;
    y = popy;

    AlphaSendToVRAM(&bpmpop);
    TransTexturedSprite(&bpmpop, x << 4, y << 4, bpmpop.origw << 4, bpmpop.origh << 4, 128, 128, 128, 0, 0,
            bpmpop.origw << 4, bpmpop.origh << 4, 600);
    AlphaFreeVRAM(&bpmpop);

    // the picture of the ramp; 136 is for no change
    idx = 136;
    if (bpmL < bpmR && ramp_type == 0) {
        idx = 137;
    } else if (bpmL < bpmR && ramp_type == 1) {
        idx = 135;
    } else if (bpmL < bpmR && ramp_type == 2) {
        idx = 133;
    } else if (bpmL > bpmR && ramp_type == 0) {
        idx = 131;
    } else if (bpmL > bpmR && ramp_type == 1) {
        idx = 134;
    } else if (bpmL > bpmR && ramp_type == 2) {
        idx = 132;
    }
    TexturedSpritePacket(FontTex, (x + bpm_positions.rampwindow.x) << 4, (y + bpm_positions.rampwindow.y) << 4,
            vitems[idx].w << 4, vitems[idx].h << 4, 128, 128, 128, vitems[idx].x << 4, vitems[idx].y << 4,
            (vitems[idx].x + vitems[idx].w) << 4, (vitems[idx].y + vitems[idx].h) << 4, 601);

    FontColour(&mainfont, 128, 128, 128);
    if (currSkin == 6) {
        FontColour(&mainfont, 255, 255, 0);
    }
    if (currSkin == 9) {
        FontColour(&mainfont, 0, 0, 0);
    }
    if (currSkin == 3) {
        FontColour(&mainfont, 0, 0, 0);
    }
    // three digits, the last one first
    wincr = bpm_positions.leftgap.w / 3;
    tempbpm = bpmL;
    for (count = 2; count >= 0; count--) {
        sprintf(s, "%d", tempbpm % 10);
        FontDraw(&mainfont, s, x + bpm_positions.leftgap.x + count * wincr, y + bpm_positions.leftgap.y - 2, 610, 1.0f,
                wincr);
        tempbpm /= 10;
    }
    wincr = bpm_positions.rightgap.w / 3;
    tempbpm = bpmR;
    for (count = 2; count >= 0; count--) {
        sprintf(s, "%d", tempbpm % 10);
        FontDraw(&mainfont, s, x + bpm_positions.rightgap.x + count * wincr, y + bpm_positions.rightgap.y - 2, 610,
                1.0f, wincr);
        tempbpm /= 10;
    }

    process_menu(bpmbtns, 1, &paddata);
    if (paddata.OFFJOYRb) {
        m_accel = 0;
        m_factor = 0;
    }
}

/*
================
process_bpm

Acts on the tempo popup button that was pressed. A held arrow button repeats. The tempo stays within
40 to 500
================
*/
void process_bpm(void)
{
    if (!strcmp(bpmbtns->Present_cell->dataptr1, "OKAY")) {
        exit_bpm_ok();
        return;
    } else if (!strcmp(bpmbtns->Present_cell->dataptr1, "CANCEL")) {
        exit_bpm();
        return;
    }

    if (paddata.JOYRb) {
        m_accel++;
        if (m_accel % 10 == 0) {
            m_factor++;
        }
    }
    if ((m_accel == 1 && m_factor == 0) || (m_accel % 6 == 0 && m_accel > 10)) {
        if (!strcmp(bpmbtns->Present_cell->dataptr1, "LHUNUP")) {
            bpmL += 100;
        } else if (!strcmp(bpmbtns->Present_cell->dataptr1, "LTENUP")) {
            bpmL += 10;
        } else if (!strcmp(bpmbtns->Present_cell->dataptr1, "LUNTUP")) {
            bpmL++;
        } else if (!strcmp(bpmbtns->Present_cell->dataptr1, "LHUNDN")) {
            bpmL -= 100;
        } else if (!strcmp(bpmbtns->Present_cell->dataptr1, "LTENDN")) {
            bpmL -= 10;
        } else if (!strcmp(bpmbtns->Present_cell->dataptr1, "LUNTDN")) {
            bpmL--;
        } else if (!strcmp(bpmbtns->Present_cell->dataptr1, "RHUNUP")) {
            bpmR += 100;
        } else if (!strcmp(bpmbtns->Present_cell->dataptr1, "RTENUP")) {
            bpmR += 10;
        } else if (!strcmp(bpmbtns->Present_cell->dataptr1, "RUNTUP")) {
            bpmR++;
        } else if (!strcmp(bpmbtns->Present_cell->dataptr1, "RHUNDN")) {
            bpmR -= 100;
        } else if (!strcmp(bpmbtns->Present_cell->dataptr1, "RTENDN")) {
            bpmR -= 10;
        } else if (!strcmp(bpmbtns->Present_cell->dataptr1, "RUNTDN")) {
            bpmR--;
        }
        SoundFXPlay(15);
    }

    if (!strcmp(bpmbtns->Present_cell->dataptr1, "RAMP")) {
        ramp_type = (ramp_type + 1) % 3;
        SoundFXPlay(15);
    } else if (!strcmp(bpmbtns->Present_cell->dataptr1, "LEFTGAP")) {
        bpmR = bpmL;
        SoundFXPlay(15);
    }
    if (bpmL > 500) {
        bpmL = 500;
    }
    if (bpmL < 40) {
        bpmL = 40;
    }
    if (bpmR > 500) {
        bpmR = 500;
    }
    if (bpmR < 40) {
        bpmR = 40;
    }
}

/*
================
get_vol_riff_name

Writes the name of a volume riff, "<volume>: from - to", into buffer
================
*/
void get_vol_riff_name(int from, int to, char *buffer)
{
    sprintf(buffer, "%s: %03d - %03d", Translate(6), from, to);
}

/*
================
exit_vol

Cancels the volume popup. A riff that was made for the popup is deleted
================
*/
void exit_vol(void)
{
    SoundFXPlay(17);

    if (popup_riff_created) {
        delete_riff(startheader, startcolumn, startriff, 0, 0);
        startcolumn->riff[startriff] = NULL;
    }

    popup_riff_created = 0;
    popup_mode = -1;
    BtnMenu->focus = 1;

    update_pointer_pos(orig_popup_posx, orig_popup_posy);
}

/*
================
exit_vol_ok

Takes the popup's settings: saves the undo step, names the riff and sets the volume ramp on its range
================
*/
void exit_vol_ok(void)
{
    char buffer[50];

    SoundFXPlay(16);

    SS_get_bpm_vol_sfx_tracks((int) &SS_te);
    if (popup_riff_created == 0) {
        create_undo_hist(changed_cryteria, vol_track, vol_track->track_column,
                vol_track->track_column->riff[startriff], startriff, NULL);
        memcpy(&last_volume, &SS_te.vol_track[startriff - 1], sizeof(last_volume));
    }

    get_vol_riff_name(volL, volR, buffer);
    free(popup_riff->name);
    popup_riff->name = memalign(64, strlen(buffer) + 1);
    memset(popup_riff->name, 0, strlen(buffer) + 1);
    strncpy(popup_riff->name, buffer, strlen(buffer));

    SS_new_vol_track_env(startriff - 1, endriff + 1 - startriff, volL * 40, volR * 40,
            PaulToLeeRamp(ramp_type, volL, volR));
    SS_get_bpm_vol_sfx_tracks((int) &SS_te);

    if (popup_riff_created) {
        create_undo_hist(paste_riff, vol_track, vol_track->track_column, vol_track->track_column->riff[startriff],
                startriff, NULL);
    }

    popup_riff_created = 0;
    popup_mode = -1;
    BtnMenu->focus = 1;

    update_pointer_pos(orig_popup_posx, orig_popup_posy);
}

/*
================
draw_volume_buttons

Sets the hint for the volume popup button under the pointer
================
*/
void draw_volume_buttons(MENU *menu, CELL *cell)
{
    char buffer[80];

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

    if (!strcmp(cell->dataptr1, "OKAY")) {
        strcpy(the_hint[0], Translate(40));
    } else if (!strcmp(cell->dataptr1, "CANCEL")) {
        strcpy(the_hint[0], Translate(41));
    } else if (!strcmp(cell->dataptr1, "RAMP")) {
        strcpy(the_hint[0], Translate(293));
    } else if (!strcmp(cell->dataptr1, "LEFTGAP")) {
        strcpy(the_hint[0], Translate(345));
    } else if (!strcmp(cell->dataptr1, "RIGHTGAP")) {
        strcpy(the_hint[0], Translate(346));
    } else {
        memcpy(buffer, cell->dataptr1, 10);
        if (buffer[1] == 'H' && buffer[4] == 'U') {
            strcpy(the_hint[0], "+100");
        }
        if (buffer[1] == 'H' && buffer[4] == 'D') {
            strcpy(the_hint[0], "-100");
        }
        if (buffer[1] == 'T' && buffer[4] == 'U') {
            strcpy(the_hint[0], "+10");
        }
        if (buffer[1] == 'T' && buffer[4] == 'D') {
            strcpy(the_hint[0], "-10");
        }
        if (buffer[1] == 'U' && buffer[4] == 'U') {
            strcpy(the_hint[0], "+1");
        }
        if (buffer[1] == 'U' && buffer[4] == 'D') {
            strcpy(the_hint[0], "-1");
        }
    }
}

/*
================
init_volume_entry

Opens the volume popup for the riff at startriff. A riff without a ramp starts from the ramps next to it.
The popup shows 0 to 100, the sound code stores 40 times that
================
*/
void init_volume_entry(void)
{
    int x;
    int y;
    int getprevious;
    int getnext;

    BtnMenu->focus = 0;

    SoundFXPlay(15);

    if (volbtns) {
        menu_finish(volbtns);
    }
    volbtns = create_menu("VOLUME", 1, 1, 1, 0, 0, Null_fnc, Null_fnc, exit_vol, exit_vol_ok, Null_fnc, Null_fnc,
            Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, process_volume, Null_fnc,
            0, 0, 0, 640, 0, 200, 0, 20, 20);

    volbtns->min_mvy = 0;
    volbtns->max_mvy = 0;
    volbtns->min_mvx = 0;
    volbtns->max_mvx = 0;

    x = (640 - volpop.origw) / 2;
    y = (200 - volpop.origh) / 2;
    popx = x;
    popy = y;
    popyto = y;
    if (currSkin == 5) {
        popy = -volpop.origh;
    }
    addcell(volbtns, NULL, 1, volume_positions.left1up.w, volume_positions.left1up.h, x + volume_positions.left1up.x,
            y + volume_positions.left1up.y, "LHUNUP", NULL, 4, draw_volume_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(volbtns, NULL, 1, volume_positions.left2up.w, volume_positions.left2up.h, x + volume_positions.left2up.x,
            y + volume_positions.left2up.y, "LTENUP", NULL, 4, draw_volume_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(volbtns, NULL, 1, volume_positions.left3up.w, volume_positions.left3up.h, x + volume_positions.left3up.x,
            y + volume_positions.left3up.y, "LUNTUP", NULL, 4, draw_volume_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(volbtns, NULL, 1, volume_positions.right1up.w, volume_positions.right1up.h,
            x + volume_positions.right1up.x, y + volume_positions.right1up.y, "RHUNUP", NULL, 4, draw_volume_buttons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(volbtns, NULL, 1, volume_positions.right2up.w, volume_positions.right2up.h,
            x + volume_positions.right2up.x, y + volume_positions.right2up.y, "RTENUP", NULL, 4, draw_volume_buttons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(volbtns, NULL, 1, volume_positions.right3up.w, volume_positions.right3up.h,
            x + volume_positions.right3up.x, y + volume_positions.right3up.y, "RUNTUP", NULL, 4, draw_volume_buttons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(volbtns, NULL, 1, volume_positions.left1down.w, volume_positions.left1down.h,
            x + volume_positions.left1down.x, y + volume_positions.left1down.y, "LHUNDN", NULL, 4, draw_volume_buttons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(volbtns, NULL, 1, volume_positions.left2down.w, volume_positions.left2down.h,
            x + volume_positions.left2down.x, y + volume_positions.left2down.y, "LTENDN", NULL, 4, draw_volume_buttons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(volbtns, NULL, 1, volume_positions.left3down.w, volume_positions.left3down.h,
            x + volume_positions.left3down.x, y + volume_positions.left3down.y, "LUNTDN", NULL, 4, draw_volume_buttons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(volbtns, NULL, 1, volume_positions.right1down.w, volume_positions.right1down.h,
            x + volume_positions.right1down.x, y + volume_positions.right1down.y, "RHUNDN", NULL, 4,
            draw_volume_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(volbtns, NULL, 1, volume_positions.right2down.w, volume_positions.right2down.h,
            x + volume_positions.right2down.x, y + volume_positions.right2down.y, "RTENDN", NULL, 4,
            draw_volume_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(volbtns, NULL, 1, volume_positions.right3down.w, volume_positions.right3down.h,
            x + volume_positions.right3down.x, y + volume_positions.right3down.y, "RUNTDN", NULL, 4,
            draw_volume_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);

    addcell(volbtns, NULL, 0, volume_positions.rampselect.w, volume_positions.rampselect.h,
            x + volume_positions.rampselect.x, y + volume_positions.rampselect.y, "RAMP", NULL, 4, draw_volume_buttons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(volbtns, NULL, 0, volume_positions.ok.w, volume_positions.ok.h, x + volume_positions.ok.x,
            y + volume_positions.ok.y, "OKAY", NULL, 4, draw_volume_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1,
            0, 2, NULL);
    addcell(volbtns, NULL, 0, volume_positions.cancel.w, volume_positions.cancel.h, x + volume_positions.cancel.x,
            y + volume_positions.cancel.y, "CANCEL", NULL, 4, draw_volume_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);

    addcell(volbtns, NULL, 0, volume_positions.leftgap.w, volume_positions.leftgap.h, x + volume_positions.leftgap.x,
            y + volume_positions.leftgap.y, "LEFTGAP", NULL, 4, draw_volume_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(volbtns, NULL, 0, volume_positions.rightgap.w, volume_positions.rightgap.h,
            x + volume_positions.rightgap.x, y + volume_positions.rightgap.y, "RIGHTGAP", NULL, 4, draw_volume_buttons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);

    SS_get_bpm_vol_sfx_tracks((int) &SS_te);

    if (SS_te.vol_track[startriff - 1].ramp_id) {
        volL = (unsigned short) ((unsigned int) SS_te.vol_track[startriff - 1].from / 40);
        volR = (unsigned short) ((unsigned int) SS_te.vol_track[startriff - 1].to / 40);
        ramp_type = LeeToPaulRamp(SS_te.vol_track[startriff - 1].ramp_id);
    } else {
        getprevious = startriff - 1;
        while (SS_te.vol_track[getprevious].ramp_id == 0) {
            getprevious--;
            if (getprevious < 0) {
                getprevious = startriff - 1;
                break;
            }
        }
        getnext = startriff - 1;
        while (SS_te.vol_track[getnext].ramp_id == 0) {
            getnext++;
            if (getnext >= 999) {
                getnext = startriff - 1;
                break;
            }
        }
        if (getprevious == startriff - 1) {
            volL = 100;
        } else {
            volL = (unsigned short) ((unsigned int) SS_te.vol_track[getprevious].to / 40);
        }
        if (getnext == startriff - 1) {
            volR = volL;
        } else {
            volR = (unsigned short) ((unsigned int) SS_te.vol_track[getnext].from / 40);
        }
        if (volL < volR) {
            ramp_type = LeeToPaulRamp(1);
        } else {
            ramp_type = LeeToPaulRamp(2);
        }
    }
    m_accel = 0;
    m_factor = 0;

    orig_popup_posx = (int) pointer.posx;
    orig_popup_posy = (int) pointer.posy;
    update_pointer_pos(x + volume_positions.cancel.x + volume_positions.cancel.w / 2,
            y + volume_positions.cancel.y + volume_positions.cancel.h / 2);
}

/*
================
enter_volume

Draws the volume popup for one frame and reads the pad
================
*/
void enter_volume(void)
{
    char s[10];
    short tempvol;
    short count;
    int x;
    int y;
    int wincr;
    int idx;

    if (fadeval < 63) {
        fadeval += 12;
    }
    RectPacketShaded(0, 0, 10240, 3200, 599, 0, 0, 0, 0, 0, 0, fadeval, fadeval);

    if (popy < popyto) {
        popy += 12;
        if (popy > popyto) {
            popy = popyto;
        }
    }
    x = popx;
    y = popy;

    AlphaSendToVRAM(&volpop);
    TransTexturedSprite(&volpop, x << 4, y << 4, volpop.origw << 4, volpop.origh << 4, 128, 128, 128, 0, 0,
            volpop.origw << 4, volpop.origh << 4, 600);
    AlphaFreeVRAM(&volpop);

    idx = 136;
    if (volL < volR && ramp_type == 0) {
        idx = 137;
    } else if (volL < volR && ramp_type == 1) {
        idx = 135;
    } else if (volL < volR && ramp_type == 2) {
        idx = 133;
    } else if (volL > volR && ramp_type == 0) {
        idx = 131;
    } else if (volL > volR && ramp_type == 1) {
        idx = 134;
    } else if (volL > volR && ramp_type == 2) {
        idx = 132;
    }
    TexturedSpritePacket(FontTex, (x + volume_positions.rampwindow.x) << 4, (y + volume_positions.rampwindow.y) << 4,
            vitems[idx].w << 4, vitems[idx].h << 4, 128, 128, 128, vitems[idx].x << 4, vitems[idx].y << 4,
            (vitems[idx].x + vitems[idx].w) << 4, (vitems[idx].y + vitems[idx].h) << 4, 601);

    FontColour(&mainfont, 128, 128, 128);
    if (currSkin == 6) {
        FontColour(&mainfont, 255, 255, 0);
    }
    if (currSkin == 9) {
        FontColour(&mainfont, 0, 0, 0);
    }
    if (currSkin == 3) {
        FontColour(&mainfont, 0, 0, 0);
    }
    if (currSkin == 4) {
        FontColour(&mainfont, 0, 0, 0);
    }
    wincr = volume_positions.leftgap.w / 3;
    tempvol = volL;
    for (count = 2; count >= 0; count--) {
        sprintf(s, "%d", tempvol % 10);
        FontDraw(&mainfont, s, x + volume_positions.leftgap.x + count * wincr, y + volume_positions.leftgap.y - 2, 610,
                1.0f, wincr);
        tempvol /= 10;
    }
    wincr = volume_positions.rightgap.w / 3;
    tempvol = volR;
    for (count = 2; count >= 0; count--) {
        sprintf(s, "%d", tempvol % 10);
        FontDraw(&mainfont, s, x + volume_positions.rightgap.x + count * wincr, y + volume_positions.rightgap.y - 2,
                610, 1.0f, wincr);
        tempvol /= 10;
    }

    process_menu(volbtns, 1, &paddata);
    if (paddata.OFFJOYRb) {
        m_accel = 0;
        m_factor = 0;
    }
}

/*
================
process_volume

Acts on the volume popup button that was pressed. A held arrow button repeats
================
*/
void process_volume(void)
{
    if (!strcmp(volbtns->Present_cell->dataptr1, "OKAY")) {
        exit_vol_ok();
        return;
    } else if (!strcmp(volbtns->Present_cell->dataptr1, "CANCEL")) {
        exit_vol();
        return;
    }

    if (paddata.JOYRb) {
        m_accel++;
        if (m_accel % 10 == 0) {
            m_factor++;
        }
    }
    if ((m_accel == 1 && m_factor == 0) || (m_accel % 6 == 0 && m_accel > 10)) {
        if (!strcmp(volbtns->Present_cell->dataptr1, "LHUNUP")) {
            volL += 100;
        } else if (!strcmp(volbtns->Present_cell->dataptr1, "LTENUP")) {
            volL += 10;
        } else if (!strcmp(volbtns->Present_cell->dataptr1, "LUNTUP")) {
            volL++;
        } else if (!strcmp(volbtns->Present_cell->dataptr1, "LHUNDN")) {
            volL -= 100;
        } else if (!strcmp(volbtns->Present_cell->dataptr1, "LTENDN")) {
            volL -= 10;
        } else if (!strcmp(volbtns->Present_cell->dataptr1, "LUNTDN")) {
            volL--;
        } else if (!strcmp(volbtns->Present_cell->dataptr1, "RHUNUP")) {
            volR += 100;
        } else if (!strcmp(volbtns->Present_cell->dataptr1, "RTENUP")) {
            volR += 10;
        } else if (!strcmp(volbtns->Present_cell->dataptr1, "RUNTUP")) {
            volR++;
        } else if (!strcmp(volbtns->Present_cell->dataptr1, "RHUNDN")) {
            volR -= 100;
        } else if (!strcmp(volbtns->Present_cell->dataptr1, "RTENDN")) {
            volR -= 10;
        } else if (!strcmp(volbtns->Present_cell->dataptr1, "RUNTDN")) {
            volR--;
        }
        SoundFXPlay(15);
    }

    if (!strcmp(volbtns->Present_cell->dataptr1, "RAMP")) {
        ramp_type = (ramp_type + 1) % 3;
        SoundFXPlay(15);
    } else if (!strcmp(volbtns->Present_cell->dataptr1, "LEFTGAP")) {
        volR = volL;
        SoundFXPlay(15);
    }
    if (volL > 100) {
        volL = 100;
    }
    if (volL < 0) {
        volL = 0;
    }
    if (volR > 100) {
        volR = 100;
    }
    if (volR < 0) {
        volR = 0;
    }
}

/*
================
exit_label

Cancels the keyboard. A riff that was made for it is deleted
================
*/
void exit_label(void)
{
    SoundFXPlay(17);

    if (popup_riff_created) {
        delete_riff(startheader, startcolumn, startriff, 0, 0);
        startcolumn->riff[startriff] = NULL;
    }

    enter_riff_name = 0;
    enter_song_name = 0;
    enter_sample_name = 0;
    name_changed = 0;

    popup_riff_created = 0;
    popup_mode = -1;
    if (mem_pop == 0) {
        BtnMenu->focus = 1;
    }

    update_pointer_pos(orig_popup_posx, orig_popup_posy);
}

/*
================
exit_label_ok

Gives the typed text to what the keyboard was opened for: a riff's name, a sample's, the song's or a new
label. An empty text becomes a default
================
*/
void exit_label_ok(void)
{
    SoundFXPlay(16);

    if (char_count == 0) {
        strcpy(name, Translate(204));
        char_count = strlen(Translate(204));
    }

    name[char_count] = '\0';

    if (enter_riff_name == 2) {
        memset(edit_riff_name, 0, sizeof(edit_riff_name));
        memcpy(edit_riff_name, name, char_count);

        free(popup_riff->name);
        popup_riff->name = memalign(64, strlen(edit_riff_name) + 1);
        memset(popup_riff->name, 0, strlen(edit_riff_name) + 1);
        strncpy(popup_riff->name, edit_riff_name, strlen(edit_riff_name));
    } else if (enter_riff_name == 1) {
        create_riff_hist(change_riff_name, 0, 0, 0, -1, NULL, 0);
        memset(undo_riff.name, 0, sizeof(undo_riff.name));
        strcpy(undo_riff.name, edit_riff_name);

        memset(edit_riff_name, 0, sizeof(edit_riff_name));
        memcpy(edit_riff_name, name, char_count + 1);
    } else if (enter_sample_name == 1) {
        memset(over_inst->name, 0, sizeof(over_inst->name));
        memcpy(over_inst->name, name, char_count);
    } else if (enter_song_name == 1) {
        create_undo_hist(song_name_change, NULL, NULL, NULL, 0, track_info.songname);
        memset(track_info.songname, 0, sizeof(track_info.songname));
        memcpy(track_info.songname, name, char_count + 1);
    } else {
        if (popup_riff_created == 0) {
            create_undo_hist(changed_cryteria, label_track, label_track->track_column,
                    label_track->track_column->riff[startriff], startriff, NULL);

            strcpy(oldname, label_track->track_column->riff[startriff]->name);
            oldlength = label_track->track_column->riff[startriff]->length;
        } else {
            create_undo_hist(paste_riff, label_track, label_track->track_column,
                    label_track->track_column->riff[startriff], startriff, NULL);
        }

        free(popup_riff->name);
        popup_riff->name = memalign(64, char_count + 1);
        memset(popup_riff->name, 0, char_count + 1);
        memcpy(popup_riff->name, name, char_count);

        // two names that switch on hidden things when typed on the last position
        if (startriff == 999 && !strcmp(popup_riff->name, "JESTER")) {
            allow_jester_skin = 1;
        }

        if (startriff == 999 && !strcmp(popup_riff->name, "MATHS")) {
            video_maths = 1;
        }
    }
    enter_riff_name = 0;
    enter_song_name = 0;
    enter_sample_name = 0;
    name_changed = 1;

    popup_riff_created = 0;
    popup_mode = -1;

    if (mem_pop == 0) {
        BtnMenu->focus = 1;
    }

    update_pointer_pos(orig_popup_posx, orig_popup_posy);
}

/*
================
draw_label_buttons

Sets the hint for the keyboard's special keys
================
*/
void draw_label_buttons(MENU *menu, CELL *cell)
{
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

    if (!strcmp(cell->dataptr1, "OK")) {
        strcpy(the_hint[0], Translate(40));
    }
    if (!strcmp(cell->dataptr1, "CANCEL")) {
        strcpy(the_hint[0], Translate(41));
    }
    if (!strcmp(cell->dataptr1, "<")) {
        strcpy(the_hint[0], Translate(294));
    }
    if (!strcmp(cell->dataptr1, "CAPS") && caps == 0) {
        strcpy(the_hint[0], Translate(295));
    }
    if (!strcmp(cell->dataptr1, "CAPS") && caps) {
        strcpy(the_hint[0], Translate(296));
    }
    if (!strcmp(cell->dataptr1, "ENTER")) {
        strcpy(the_hint[0], Translate(297));
    }
}

/*
================
init_label_entry_size

Opens the keyboard for a text of up to maxchar characters and starts it with the present name
================
*/
void init_label_entry_size(int maxchar)
{
    int i;
    int x;
    int y;
    int bombout;

    MAXCHAR = maxchar;
    BtnMenu->focus = 0;

    SoundFXPlay(15);

    if (labelbtns) {
        menu_finish(labelbtns);
    }
    labelbtns = create_menu("labelbtns", 1, 1, 1, 0, 0, Null_fnc, Null_fnc, exit_label, exit_label_ok, Null_fnc,
            Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, process_label,
            Null_fnc, 0, 0, 0, 640, 0, 200, 0, 20, 20);

    labelbtns->min_mvy = 0;
    labelbtns->max_mvy = 0;
    labelbtns->min_mvx = 0;
    labelbtns->max_mvx = 0;

    x = (640 - keyboard.origw) / 2;
    y = (200 - keyboard.origh) / 2;

    if (currSkin == 0) {
        y -= 15;
    }
    if (currSkin == 8) {
        y -= 15;
    }
    labx = x;
    laby = y;
    labxto = x;

    if (currSkin == 5) {
        x = 640 - keyboard.origw;
        y = (200 - keyboard.origh) / 2;
        labx = 640;
        laby = y;
        labxto = x;
    }

    addcell(labelbtns, NULL, 0, keyboard_positions.num1.w, keyboard_positions.num1.h, x + keyboard_positions.num1.x,
            y + keyboard_positions.num1.y, "1", "1", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1,
            0, 2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.num2.w, keyboard_positions.num2.h, x + keyboard_positions.num2.x,
            y + keyboard_positions.num2.y, "2", "2", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1,
            0, 2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.num3.w, keyboard_positions.num3.h, x + keyboard_positions.num3.x,
            y + keyboard_positions.num3.y, "3", "3", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1,
            0, 2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.num4.w, keyboard_positions.num4.h, x + keyboard_positions.num4.x,
            y + keyboard_positions.num4.y, "4", "4", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1,
            0, 2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.num5.w, keyboard_positions.num5.h, x + keyboard_positions.num5.x,
            y + keyboard_positions.num5.y, "5", "5", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1,
            0, 2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.num6.w, keyboard_positions.num6.h, x + keyboard_positions.num6.x,
            y + keyboard_positions.num6.y, "6", "6", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1,
            0, 2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.num7.w, keyboard_positions.num7.h, x + keyboard_positions.num7.x,
            y + keyboard_positions.num7.y, "7", "7", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1,
            0, 2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.num8.w, keyboard_positions.num8.h, x + keyboard_positions.num8.x,
            y + keyboard_positions.num8.y, "8", "8", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1,
            0, 2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.num9.w, keyboard_positions.num9.h, x + keyboard_positions.num9.x,
            y + keyboard_positions.num9.y, "9", "9", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1,
            0, 2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.num0.w, keyboard_positions.num0.h, x + keyboard_positions.num0.x,
            y + keyboard_positions.num0.y, "0", "0", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1,
            0, 2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.q.w, keyboard_positions.q.h, x + keyboard_positions.q.x,
            y + keyboard_positions.q.y, "Q", "q", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0,
            2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.w.w, keyboard_positions.w.h, x + keyboard_positions.w.x,
            y + keyboard_positions.w.y, "W", "w", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0,
            2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.e.w, keyboard_positions.e.h, x + keyboard_positions.e.x,
            y + keyboard_positions.e.y, "E", "e", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0,
            2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.r.w, keyboard_positions.r.h, x + keyboard_positions.r.x,
            y + keyboard_positions.r.y, "R", "r", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0,
            2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.t.w, keyboard_positions.t.h, x + keyboard_positions.t.x,
            y + keyboard_positions.t.y, "T", "t", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0,
            2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.y.w, keyboard_positions.y.h, x + keyboard_positions.y.x,
            y + keyboard_positions.y.y, "Y", "y", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0,
            2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.u.w, keyboard_positions.u.h, x + keyboard_positions.u.x,
            y + keyboard_positions.u.y, "U", "u", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0,
            2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.i.w, keyboard_positions.i.h, x + keyboard_positions.i.x,
            y + keyboard_positions.i.y, "I", "i", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0,
            2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.o.w, keyboard_positions.o.h, x + keyboard_positions.o.x,
            y + keyboard_positions.o.y, "O", "o", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0,
            2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.p.w, keyboard_positions.p.h, x + keyboard_positions.p.x,
            y + keyboard_positions.p.y, "P", "p", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0,
            2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.a.w, keyboard_positions.a.h, x + keyboard_positions.a.x,
            y + keyboard_positions.a.y, "A", "a", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0,
            2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.s.w, keyboard_positions.s.h, x + keyboard_positions.s.x,
            y + keyboard_positions.s.y, "S", "s", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0,
            2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.d.w, keyboard_positions.d.h, x + keyboard_positions.d.x,
            y + keyboard_positions.d.y, "D", "d", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0,
            2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.f.w, keyboard_positions.f.h, x + keyboard_positions.f.x,
            y + keyboard_positions.f.y, "F", "f", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0,
            2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.g.w, keyboard_positions.g.h, x + keyboard_positions.g.x,
            y + keyboard_positions.g.y, "G", "g", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0,
            2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.h.w, keyboard_positions.h.h, x + keyboard_positions.h.x,
            y + keyboard_positions.h.y, "H", "h", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0,
            2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.j.w, keyboard_positions.j.h, x + keyboard_positions.j.x,
            y + keyboard_positions.j.y, "J", "j", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0,
            2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.k.w, keyboard_positions.k.h, x + keyboard_positions.k.x,
            y + keyboard_positions.k.y, "K", "k", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0,
            2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.l.w, keyboard_positions.l.h, x + keyboard_positions.l.x,
            y + keyboard_positions.l.y, "L", "l", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0,
            2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.z.w, keyboard_positions.z.h, x + keyboard_positions.z.x,
            y + keyboard_positions.z.y, "Z", "z", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0,
            2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.x.w, keyboard_positions.x.h, x + keyboard_positions.x.x,
            y + keyboard_positions.x.y, "X", "x", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0,
            2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.c.w, keyboard_positions.c.h, x + keyboard_positions.c.x,
            y + keyboard_positions.c.y, "C", "c", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0,
            2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.v.w, keyboard_positions.v.h, x + keyboard_positions.v.x,
            y + keyboard_positions.v.y, "V", "v", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0,
            2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.b.w, keyboard_positions.b.h, x + keyboard_positions.b.x,
            y + keyboard_positions.b.y, "B", "b", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0,
            2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.n.w, keyboard_positions.n.h, x + keyboard_positions.n.x,
            y + keyboard_positions.n.y, "N", "n", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0,
            2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.m.w, keyboard_positions.m.h, x + keyboard_positions.m.x,
            y + keyboard_positions.m.y, "M", "m", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0,
            2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.exclamation.w, keyboard_positions.exclamation.h,
            x + keyboard_positions.exclamation.x, y + keyboard_positions.exclamation.y, "!", "!", 4,
            draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.comma.w, keyboard_positions.comma.h, x + keyboard_positions.comma.x,
            y + keyboard_positions.comma.y, ",", ",", 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1,
            0, 2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.fullstop.w, keyboard_positions.fullstop.h,
            x + keyboard_positions.fullstop.x, y + keyboard_positions.fullstop.y, ".", ".", 4, draw_label_buttons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.caps.w, keyboard_positions.caps.h, x + keyboard_positions.caps.x,
            y + keyboard_positions.caps.y, "CAPS", NULL, 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128,
            1, 0, 2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.enter.w, keyboard_positions.enter.h, x + keyboard_positions.enter.x,
            y + keyboard_positions.enter.y, "ENTER", NULL, 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.space.w, keyboard_positions.space.h, x + keyboard_positions.space.x,
            y + keyboard_positions.space.y, "SPACE", NULL, 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.ok.w, keyboard_positions.ok.h, x + keyboard_positions.ok.x,
            y + keyboard_positions.ok.y, "OK", NULL, 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1,
            0, 2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.cancel.w, keyboard_positions.cancel.h,
            x + keyboard_positions.cancel.x, y + keyboard_positions.cancel.y, "CANCEL", NULL, 4, draw_label_buttons,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(labelbtns, NULL, 0, keyboard_positions.del.w, keyboard_positions.del.h, x + keyboard_positions.del.x,
            y + keyboard_positions.del.y, "<", NULL, 4, draw_label_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1,
            0, 2, NULL);

    memset(name, 0, sizeof(name));
    char_count = 0;
    line_count = 0;
    caps = 1;

    // on the memory card screen a chosen file's name is taken and confirmed at once
    bombout = 0;

    if (enter_song_name == 1) {
        if (gamemode == memcard_loop && JUKEBOX_MODE == 0 && chosen_file >= 0) {
            memcpy(name, loadfile, strlen(loadfile));
            bombout = 1;
        } else {
            memcpy(name, track_info.songname, strlen(track_info.songname));
        }
        char_count = strlen(name);
    } else if (enter_riff_name == 1) {
        memcpy(name, edit_riff_name, strlen(edit_riff_name));
        char_count = strlen(name);
    } else if (enter_sample_name == 1) {
        memcpy(name, over_inst->name, strlen(over_inst->name));
        char_count = strlen(name);
    } else if (popup_riff) {
        memcpy(name, popup_riff->name, strlen(popup_riff->name));
        for (i = 0; i < strlen(popup_riff->name); i++) {
            if (popup_riff->name[i] == '~') {
                line_count++;
            }
            char_count++;
        }
    }
    paddata.OFFJOYRb = 0;
    orig_popup_posx = pointer.posx;
    orig_popup_posy = pointer.posy;

    update_pointer_pos(x + keyboard_positions.cancel.x + keyboard_positions.cancel.w / 2,
            y + keyboard_positions.cancel.y + keyboard_positions.cancel.h / 2);

    if (bombout) {
        exit_label_ok();
    }
}

/*
================
enter_label

Draws the keyboard and the typed text for one frame and reads the pad. '~' in the text starts a new line
================
*/
void enter_label(void)
{
    int count = 0;
    int x;
    int y;
    int i;
    int pos;
    char labelp[255];

    if (gamemode != memcard_loop) {
        if (fadeval < 63) {
            fadeval += 12;
        }
        RectPacketShaded(0, 0, 10240, 3200, 599, 0, 0, 0, 0, 0, 0, fadeval, fadeval);
    }

    if (paddata.ONPADselect) {
        caps = !caps;
    }
    if (paddata.ONPADRleft && char_count > 0) {
        name[char_count] = '\0';
        char_count--;
        if (name[char_count] == '~') {
            name[char_count] = '\0';
            char_count--;
            if (line_count > 0) {
                line_count--;
            }
        }
        name[char_count] = '\0';
        SoundFXPlay(15);
    }

    x = labx;
    y = laby;
    if (labx > labxto) {
        labx -= 24;
        if (labx < labxto) {
            labx = labxto;
        }
    }
    AlphaSendToVRAM(&keyboard);
    TransTexturedSprite(&keyboard, x << 4, y << 4, keyboard.origw << 4, keyboard.origh << 4, 128, 128, 128, 0, 0,
            keyboard.origw << 4, keyboard.origh << 4, 1000);
    AlphaFreeVRAM(&keyboard);

    FontColour(&mainfont, 0, 0, 0);
    if (currSkin == 2) {
        FontColour(&mainfont, 128, 128, 128);
    }
    if (currSkin == 6) {
        FontColour(&mainfont, 0, 0, 0);
    }
    if (currSkin == 5) {
        FontColour(&mainfont, 128, 128, 128);
    }
    memset(labelp, 0, sizeof(labelp));
    for (i = pos = 0; i < char_count; i++, pos++) {
        if (name[i] == '~') {
            line_length[count] = FontDraw(&mainfont, labelp, x + keyboard_positions.display.x,
                    y + keyboard_positions.display.y + count * 10, 1010, 1.0f, 0);
            memset(labelp, 0, sizeof(labelp));
            pos = -1;
            count++;
        } else {
            labelp[pos] = name[i];
        }
    }

    cursor_count++;
    if (!((cursor_count / 20) & 1) && caps) {
        labelp[pos] = '*';
    } else if (!((cursor_count / 20) & 1) && caps == 0) {
        labelp[pos] = '_';
    } else {
        labelp[pos] = ' ';
    }

    line_length[count] = FontDraw(&mainfont, labelp, x + keyboard_positions.display.x,
            y + keyboard_positions.display.y + count * 10, 1010, 1.0f, 0);

    process_menu(labelbtns, 1, &paddata);
}

/*
================
process_label

Acts on the key that was pressed. A line that gets too wide is broken at its last space, or before the new
character. A label has up to four lines
================
*/
void process_label(void)
{
    int i;
    int j;
    int len;

    if (!strcmp(labelbtns->Present_cell->dataptr1, "OK")) {
        exit_label_ok();
        return;
    } else if (!strcmp(labelbtns->Present_cell->dataptr1, "CANCEL")) {
        exit_label();
        return;
    }

    if (!strcmp(labelbtns->Present_cell->dataptr1, "CAPS")) {
        caps = caps == 0;
        SoundFXPlay(15);
    } else {
        if (!strcmp(labelbtns->Present_cell->dataptr1, "<")) {
            if (char_count > 0) {
                name[char_count] = '\0';
                char_count--;
                if (name[char_count] == '~') {
                    name[char_count] = '\0';
                    line_count--;
                } else {
                    name[char_count] = '\0';
                }
                SoundFXPlay(15);
            } else {
                SoundFXPlay(17);
            }
            return;
        }

        if (!strcmp(labelbtns->Present_cell->dataptr1, "ENTER")) {
            if (line_count + 1 < 4 && enter_riff_name == 0 && enter_song_name == 0 && enter_sample_name == 0) {
                name[char_count] = '~';
                char_count++;
                line_count++;
                SoundFXPlay(15);
            } else {
                SoundFXPlay(17);
            }
            return;
        }

        if (!strcmp(labelbtns->Present_cell->dataptr1, "SPACE")) {
            if (char_count < MAXCHAR) {
                name[char_count] = ' ';
                char_count++;
                SoundFXPlay(15);
            } else {
                SoundFXPlay(17);
            }
            return;
        }

        if (char_count < MAXCHAR) {
            if (enter_song_name && *(char *) labelbtns->Present_cell->dataptr1 == '!') {
                SoundFXPlay(17);
            } else {
                if (caps) {
                    name[char_count] = *(char *) labelbtns->Present_cell->dataptr1;
                } else {
                    name[char_count] = *(char *) labelbtns->Present_cell->dataptr2;
                }

                i = char_count;
                while (i > 0 && name[i] != '~') {
                    i--;
                }
                if (i) {
                    i++;
                }
                len = FontWidth(&mainfont, name + i, 1.0f, 0);
                j = char_count;
                while (j > 0 && name[j] != ' ') {
                    j--;
                }

                // no room on the fourth line: the new character replaces the last one
                if (len >= keyboard_positions.display.w && line_count == 3) {
                    name[char_count] = '\0';
                    if (caps) {
                        name[char_count - 1] = *(char *) labelbtns->Present_cell->dataptr1;
                    } else {
                        name[char_count - 1] = *(char *) labelbtns->Present_cell->dataptr2;
                    }
                    return;
                } else if (len >= keyboard_positions.display.w && j > i) {
                    name[j] = '~';
                    line_count++;
                } else if (len >= keyboard_positions.display.w) {
                    name[char_count] = '~';
                    char_count++;
                    if (caps) {
                        name[char_count] = *(char *) labelbtns->Present_cell->dataptr1;
                    } else {
                        name[char_count] = *(char *) labelbtns->Present_cell->dataptr2;
                    }
                    line_count++;
                }
                char_count++;
                SoundFXPlay(15);
            }
        }
    }
}

/*
================
REW_track

The rewind button. Holding cross on it counts as holding up on the d-pad
================
*/
void REW_track(void)
{
    if (run_diamond) {
        return;
    }

    if (paddata.ONJOYRb || paddata.ONPADLup) {
        if (playing == 0 && paddata.ONJOYRb) {
            SoundFXPlay(1);
        }
        AnimPlay(1, 21, &ai);
    }

    if (paddata.JOYRb && pointer.posx >= main_positions.rw.x
            && pointer.posx <= main_positions.rw.x + main_positions.rw.w && pointer.posy >= main_positions.rw.y
            && pointer.posy <= main_positions.rw.y + main_positions.rw.h) {
        paddata.PADLup = 255;
        paddata.OFFPADLup = 0;
    }

    if (paddata.OFFJOYRb || paddata.OFFPADLup) {
        AnimCancelHold(1, &ai);
    }
}

/*
================
FFW_track

The fast forward button. Holding cross on it counts as holding down on the d-pad
================
*/
void FFW_track(void)
{
    if (run_diamond) {
        return;
    }

    if (paddata.ONJOYRb || paddata.ONPADLdown) {
        if (playing == 0 && paddata.ONJOYRb) {
            SoundFXPlay(3);
        }
        AnimPlay(2, 21, &ai);
    }

    if (paddata.JOYRb && pointer.posx >= main_positions.ff.x
            && pointer.posx <= main_positions.ff.x + main_positions.ff.w && pointer.posy >= main_positions.ff.y
            && pointer.posy <= main_positions.ff.y + main_positions.ff.h) {
        paddata.PADLdown = 255;
        paddata.OFFPADLdown = 0;
    }

    if (paddata.OFFJOYRb || paddata.OFFPADLdown) {
        AnimCancelHold(2, &ai);
    }
}

/*
================
take_to_start

Goes back to the start: of the song, of the playback or of the riff that is edited
================
*/
void take_to_start(void)
{
    TRACK_HEADER *th;

    AnimCancelHold(1, &ai);

    if (gamemode == menu_loop) {
        th = time_track;
        while (th) {
            th->topriff = 0;
            th->scroll_y = 0;
            th = th->next_th;
        }

        SoundFXPlay(0);
        AnimPlay(3, 5, &ai);
    } else if (gamemode == play_song) {
        SS_stop_song();
        riff_gap = 0;
        SS_normal_play();
        SS_play_song(0);
        AnimPlay(3, 5, &ai);
    } else if (gamemode == riff_loop) {
        riff_edit->top_key = 0;
        SoundFXPlay(0);
        AnimPlay(3, 5, &ai);
    }
}

/*
================
take_to_end

Goes to the end: the last riff of the song or the last note of the riff that is edited
================
*/
void take_to_end(void)
{
    TRACK_HEADER *th;
    TRACK_COLUMN *tc;
    int maxy = 1;
    int i;
    int y;
    char found;

    found = 0;

    AnimCancelHold(2, &ai);

    if (gamemode == menu_loop) {
        th = label_track;
        while (th) {
            tc = th->track_column;
            while (tc) {
                for (i = 0; i < 1000; i++) {
                    if (tc->riff[i]) {
                        if (i > maxy) {
                            maxy = i;
                        }
                    }
                }
                tc = tc->next_column;
            }
            th = th->next_th;
        }

        // the tracks' positions count from 0, a column's riffs from 1
        th = time_track;
        while (th) {
            th->topriff = maxy - 1;
            th->scroll_y = 0;
            th = th->next_th;
        }

        SoundFXPlay(4);
        AnimPlay(4, 5, &ai);
    } else if (gamemode == play_song) {
        th = rhythm_track;
        while (th) {
            tc = th->track_column;
            while (tc) {
                for (i = 0; i < 1000; i++) {
                    if (tc->riff[i]) {
                        if (i > maxy) {
                            maxy = i;
                        }
                    }
                }
                tc = tc->next_column;
            }
            th = th->next_th;
        }

        SS_stop_song();
        riff_gap = 0;
        SS_normal_play();
        SS_play_song(maxy - 1);
        AnimPlay(4, 5, &ai);
    } else if (gamemode == riff_loop) {
        maxy = 0;
        found = 0;
        for (y = controler_conf.time_signature * 4 * RIFF_LENGTH - 1; y >= 0; y--) {
            for (i = 0; i < 73; i++) {
                if (riff_edit->keys[i].notes[y].ON == 1 && y > maxy) {
                    maxy = y;
                }
            }
        }
        riff_edit->top_key = maxy;

        SoundFXPlay(4);
        AnimPlay(4, 5, &ai);
    }
}

int diffx = 0;

/*
================
scroll_to_song

The game mode that scrolls the tracks back to the song, a step each frame
================
*/
void scroll_to_song(void)
{
    TRACK_HEADER *th;

    th = vol_track;
    while (th) {
        if (th->scroll_x < 0) {
            scroll_track_left(th, 512);
        } else {
            gamemode = menu_loop;
        }
        th = th->next_th;
    }

    if (paddata.ONPADLleft || paddata.ONPADLright) {
        gamemode = menu_loop;
    }

    menu_loop();
}

/*
================
take_to_song

Starts scroll_to_song
================
*/
void take_to_song(void)
{
    if (gamemode != menu_loop) {
        return;
    }
    SoundFXPlay(9);
    AnimPlay(5, 5, &ai);
    gamemode = scroll_to_song;
}

/*
================
scroll_to_video

The game mode that scrolls the tracks to the video tracks, a step each frame, until they have moved by diffx
================
*/
void scroll_to_video(void)
{
    TRACK_HEADER *th;

    th = vol_track;

    while (th) {
        scroll_track_right(th, 512);

        if (abs(th->scroll_x) > abs(diffx)) {
            th->scroll_x = -diffx;
        }

        if (th->type == 7) {
            if (abs(th->scroll_x) == abs(diffx)) {
                gamemode = menu_loop;
                diffx = 0;
            }
        }
        th = th->next_th;
    }

    if (paddata.ONPADLleft || paddata.ONPADLright) {
        gamemode = menu_loop;
        diffx = 0;
    }
    menu_loop();
}

/*
================
take_to_video

Adds up in diffx the width of the tracks before the first of type 4 and starts scroll_to_video
================
*/
void take_to_video(void)
{
    TRACK_HEADER *th;

    if (gamemode != menu_loop) {
        return;
    }

    th = vol_track;
    while (th->type != 4) {
        diffx += th->col_width * th->col_count;
        th = th->next_th;
    }

    SoundFXPlay(8);

    if (currSkin == 8) {
        AnimPlay(5, 5, &ai);
    } else {
        AnimPlay(6, 5, &ai);
    }
    gamemode = scroll_to_video;
}

/*
================
Draw_Screen

Draws the part of the main screen picture around the track window
================
*/
void Draw_Screen(void)
{
    int x;
    int y;
    int w;
    int h;
    int subx;
    int suby;

    x = main_positions.track_window.x;
    y = main_positions.track_window.y;
    w = main_positions.track_window.w;
    h = main_positions.track_window.h;

    subx = 10;
    if (subx > x) {
        subx = x;
    }
    x -= subx;
    w += subx * 2;
    if (w > 640) {
        w = 640;
    }

    if (currSkin == 6) {
        x -= 15;
        w += 15;
    }

    suby = 5;
    if (suby > y) {
        suby = y;
    }
    y -= suby;
    h += suby * 2;
    if (h > 200) {
        h = 200;
    }

    SetScissor(0, 0, 639, 199);
    AlphaSendToVRAM(&mainscreen);
    TransTexturedSprite24(&mainscreen, x << 4, y << 4, w << 4, h << 4, 128, 128, 128, x << 4, y << 4, (x + w - 1) << 4,
            (y + h - 1) << 4, 1, 127);
}

/*
================
Draw_Track_Border

Draws the main screen picture, the button animations and, during playback, the tempo light at the place the
skin has for it
================
*/
void Draw_Track_Border(void)
{
    int an;
    ANIMPOSITION ap;
    int x;
    int y;
    int b;
    ALPHAINFO *this_bpm;

    SetScissor(0, 0, 639, 199);

    TransTexturedSprite(&mainscreen, 0, 0, 10240, 3200, 128, 128, 128, 0, 0, 10240, 3200, 598);

    if (show_video == 0 || calc_video_pos == -1) {
        TransTexturedSprite24(&mainscreen, main_positions.videopreview.x << 4, main_positions.videopreview.y << 4,
                main_positions.videopreview.w << 4, main_positions.videopreview.h << 4, 128, 128, 128,
                main_positions.videopreview.x << 4, main_positions.videopreview.y << 4,
                (main_positions.videopreview.x + main_positions.videopreview.w) << 4,
                (main_positions.videopreview.y + main_positions.videopreview.h) << 4, 599, 127);
    }
    AlphaFreeVRAM(&mainscreen);

    AnimFreeVRAM();
    an = AnimGetFrame(&ai, &ap, 0);
    while (an) {
        AnimTexturedSprite(&ai, ap.x << 4, ap.y << 4, ap.w << 4, ap.h << 4, 128, 128, 128, 0, 0, ap.w << 4, ap.h << 4,
                599);
        an = AnimGetFrame(&ai, &ap, 1);
    }

    if (playing) {
        x = -100;
        y = 10;

        b = last_bpm_value;
        if (b < 0) {
            b = 0;
        }
        if (b > 3) {
            b = 3;
        }
        this_bpm = &bpm[b];

        if (currSkin == 0) {
            x = 187;
            y = 180;
        }
        if (currSkin == 1) {
            x = 109;
            y = 13;
        }
        if (currSkin == 2) {
            x = 302;
            y = 167;
        }
        if (currSkin == 3) {
            x = 336;
            y = 22;
        }
        if (currSkin == 4) {
            x = 15;
            y = 13;
        }
        if (currSkin == 5) {
            x = 612;
            y = 162;
        }
        if (currSkin == 6) {
            x = 81;
            y = 165;
        }
        if (currSkin == 7) {
            x = 579;
            y = 9;
        }
        if (currSkin == 8) {
            x = 311;
            y = 25;
        }
        if (currSkin == 9) {
            x = 513;
            y = 8;
        }

        AlphaSendToVRAM(this_bpm);
        TransTexturedSpriteAlpha(this_bpm, x << 4, y << 4, this_bpm->origw << 4, this_bpm->origh << 4, 128, 128, 128,
                0, 0, this_bpm->origw << 4, this_bpm->origh << 4, 599, bpm_alpha);
        AlphaFreeVRAM(this_bpm);
    }

    TextureFlush();
}

/*
================
reinstate_pointer_data_store

Gives the pointer back the riff it carried before a selection, if that riff is still in one of the palettes
================
*/
void reinstate_pointer_data_store(void)
{
    int i;
    int foundit;

    if (!pre_selection_data_store) {
        pointer.data_store = NULL;
        return;
    }
    foundit = 0;
    for (i = 0; i < 1000; i++) {
        if (riff_palette->track_column->riff[i] == pre_selection_data_store) {
            foundit = 1;
        }
    }
    for (i = 0; i < 1000; i++) {
        if (video_palette->track_column->riff[i] == pre_selection_data_store) {
            foundit = 1;
        }
    }
    if (foundit) {
        pointer.data_store = pre_selection_data_store;
    } else {
        pointer.data_store = NULL;
    }
}

/*
================
menu_loop

The game mode of the main screen, one frame: buttons and start shortcuts, the tracks, the open popup and the
shoulder button shortcuts
================
*/
void menu_loop(void)
{
    process_menu(BtnMenu, 1, &paddata);

    if (gamemode == jam_loop) {
        return;
    }

    if (paddata.PADstart && playing == 0 && playing_area == 0 && message.message_up == 0) {
        if (paddata.OFFPADLup) {
            take_to_start();
            ignore_start = 1;
        }
        if (paddata.OFFPADLdown) {
            take_to_end();
            ignore_start = 1;
        }
    }

    if (paddata.PADstart == 0) {
        if (paddata.PADLup || paddata.OFFPADLup) {
            REW_track();
        }
        if (paddata.PADLdown || paddata.OFFPADLdown) {
            FFW_track();
        }
    }

    if (message.message_up == 0 && (paddata.OFFPADRup || paddata.OFFPADselect)
            && (pointer.data_store == multi_riff && multi_riff_count > 0)) {
        reinstate_pointer_data_store();
        if (paddata.OFFPADselect) {
            paddata.OFFPADselect = 0;
        }
    }

    if (pointer.data_store != multi_riff && multi_riff_count > 0) {
        FreeMultiRiff();
    }

    Draw_Screen();
    SetScissor(TRACK_LEFT, TRACK_TOP, TRACK_LEFT + TRACK_WIDTH, TRACK_TOP + TRACK_HEIGHT);
    pad_icons(TRACK_LEFT, TRACK_TOP, TRACK_WIDTH);
    process_track_headers();
    Draw_Track_Border();
    update_pointer();

    if (gamemode != menu_loop) {
        return;
    }

    if (run_diamond == 1) {
        process_diamond();
    } else if (popup_mode == 9 && letgo) {
        enter_label();
    } else if (popup_mode == 11 && letgo) {
        enter_bpm();
    } else if (popup_mode == 10 && letgo) {
        enter_volume();
    } else if (popup_mode == 12 && letgo) {
        enter_sfx();
    } else if (popup_mode == 100) {
        draw_box();
    }

    if (popup_mode == -1 && run_diamond == 0 && fadeval > 0) {
        if (fadeval > 0) {
            fadeval -= 12;
        }
        if (fadeval < 0) {
            fadeval = 0;
        }
        RectPacketShaded(0, 0, 10240, 3200, 599, 0, 0, 0, 0, 0, 0, fadeval, fadeval);
    }

    if (popup_mode != -1 && popup_mode != 100) {
        return;
    }
    if (run_diamond == 0) {
        if (paddata.ONPADL1) {
            play_shortcut(0);
        } else if (paddata.ONPADL2) {
            play_shortcut(1);
        } else if (paddata.ONPADR1) {
            play_shortcut(2);
        } else if (paddata.ONPADR2) {
            play_shortcut(3);
        }
    }
}

/*
================
draw_buttons

Sets the hint for the main screen button under the pointer. For undo and redo it names the step
================
*/
void draw_buttons(MENU *menu, CELL *cell)
{
    UNDO_TRACK_HIST *a;
    UNDO_RIFF_HIST *b;
    char s[10];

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
    if (run_diamond) {
        return;
    }
    if (message.message_up) {
        return;
    }
    if (popup_mode != -1) {
        return;
    }

    if (gamemode == menu_loop || gamemode == play_song || gamemode == riff_loop || gamemode == play_riff_mode) {
        if (cell->action == FFW_track) {
            strcpy(the_hint[0], Translate(91));
        }
        if (cell->action == REW_track) {
            strcpy(the_hint[0], Translate(92));
        }
        if (cell->action == take_to_start) {
            strcpy(the_hint[0], "Go To Start");
        }

        if (cell->action == take_to_end) {
            strcpy(the_hint[0], "Go To End");
        }

        if (cell->action == init_play_song && playing == 0) {
            strcpy(the_hint[0], Translate(93));
        }
        if (cell->action == init_play_song && playing) {
            strcpy(the_hint[0], Translate(94));
        }
    }

    if (gamemode == menu_loop || gamemode == play_song) {
        if (cell->action == do_full_screen) {
            strcpy(the_hint[0], Translate(307));
        }
        if (playing == 0) {
            if (cell->action == take_to_song) {
                strcpy(the_hint[0], "Go To Song");
            }

            if (cell->action == take_to_video) {
                strcpy(the_hint[0], "Go To Video");
            }

            if (cell->action == init_memcard) {
                strcpy(the_hint[0], Translate(404));
            }
            if (cell->action == init_skin_list) {
                strcpy(the_hint[0], Translate(167));
            }
            if (cell->action == init_jam_mode) {
                strcpy(the_hint[0], Translate(105));
            }
            if (cell->action == init_media_player) {
                strcpy(the_hint[0], Translate(106));
            }
            if (cell->action == init_options) {
                strcpy(the_hint[0], Translate(104));
            }
        }
    }

    if ((cell->action == undo_last_move || cell->action == Redo_last_move) && gamemode == envelope_loop) {
        if (cell->action == undo_last_move) {
            strcpy(the_hint[0], Translate(101));
            if (envelope_undo_available == 1) {
                strcpy(the_hint[0], Translate(100));
            }
        } else {
            strcpy(the_hint[0], Translate(103));
            if (envelope_undo_available == 2) {
                strcpy(the_hint[0], Translate(102));
            }
        }
    }

    if ((cell->action == undo_last_move || cell->action == Redo_last_move) && gamemode == menu_loop) {
        if (cell->action == undo_last_move) {
            strcpy(the_hint[0], Translate(101));
            strcpy(s, Translate(100));
            a = &undo;
        } else {
            strcpy(the_hint[0], Translate(103));
            strcpy(s, Translate(102));
            a = &redo;
        }

        if (cell->action == undo_last_move && undo.undone) {
            strcpy(the_hint[0], Translate(101));
        } else if (cell->action == Redo_last_move && undo.undone == 0) {
            strcpy(the_hint[0], Translate(103));
        } else if (a->action == remove_all_vol) {
            sprintf(the_hint[0], "%s : %s", s, Translate(139));
        } else if (a->action == remove_all_bpm) {
            sprintf(the_hint[0], "%s : %s", s, Translate(140));
        } else if (a->action == remove_all_sfx) {
            sprintf(the_hint[0], "%s : %s", s, Translate(141));
        } else if (a->action == change_riff_name) {
            sprintf(the_hint[0], "%s : %s", s, Translate(155));
        } else if (a->action == paste_riff_selection) {
            sprintf(the_hint[0], "%s : %s", s, Translate(168));
        } else if (a->action == delete_riff_selection) {
            sprintf(the_hint[0], "%s : %s", s, Translate(134));
        } else if (a->action == cut_riff_selection) {
            sprintf(the_hint[0], "%s : %s", s, Translate(133));
        } else if (a->action == paste_riff) {
            sprintf(the_hint[0], "%s : %s", s, Translate(174));
        } else if (a->action == delete_riff) {
            sprintf(the_hint[0], "%s : %s", s, Translate(148));
        } else if (a->action == song_name_change) {
            sprintf(the_hint[0], "%s : %s", s, Translate(23));
        } else if (a->action == diamond_replace_single_riff) {
            sprintf(the_hint[0], "%s : %s", s, Translate(72));
        } else if (a->action == diamond_replace_all_riffs) {
            sprintf(the_hint[0], "%s : %s", s, Translate(73));
        } else if (a->action == diamond_clone_riff) {
            sprintf(the_hint[0], "%s : %s", s, Translate(149));
        } else if (a->action == changed_cryteria) {
            switch (a->header->type) {
            case 10:
                sprintf(the_hint[0], "%s : %s", s, Translate(170));
                break;
            case 9:
                sprintf(the_hint[0], "%s : %s", s, Translate(169));
                break;
            case 12:
                sprintf(the_hint[0], "%s : %s", s, Translate(172));
                break;
            case 11:
                sprintf(the_hint[0], "%s : %s", s, Translate(171));
                break;
            }
        }
    }

    if (cell->action != undo_last_move && cell->action != Redo_last_move) {
        return;
    }
    if (gamemode == riff_loop) {
        if (cell->action == undo_last_move) {
            strcpy(the_hint[0], Translate(101));
            strcpy(s, Translate(100));
            b = &undo_riff;
        } else {
            strcpy(the_hint[0], Translate(103));
            strcpy(s, Translate(102));
            b = &redo_riff;
        }

        if (cell->action == undo_last_move && undo_riff.undone) {
            strcpy(the_hint[0], Translate(101));
        } else if (cell->action == Redo_last_move && undo_riff.undone == 0) {
            strcpy(the_hint[0], Translate(103));
        } else if (b->action == paste_note) {
            sprintf(the_hint[0], "%s : %s", s, Translate(173));
        } else if (b->action == delete_note) {
            sprintf(the_hint[0], "%s : %s", s, Translate(131));
        } else if (b->action == change_riff_name) {
            sprintf(the_hint[0], "%s : %s", s, Translate(27));
        } else if (b->action == cut_selection) {
            sprintf(the_hint[0], "%s : %s", s, Translate(147));
        } else if (b->action == paste_selection) {
            sprintf(the_hint[0], "%s : %s", s, Translate(168));
        } else if (b->action == paste_arpegiator) {
            sprintf(the_hint[0], "%s : %s", s, Translate(349));
        } else if (b->action == delete_note_selection_from_diamond) {
            sprintf(the_hint[0], "%s : %s", s, Translate(134));
        } else if (b->action == replace_note) {
            sprintf(the_hint[0], "%s : %s", s, Translate(173));
        }
    }
}

/*
================
create_control_panel

Makes the buttons of the main screen
================
*/
void create_control_panel(void)
{
    if (BtnMenu) {
        menu_finish(BtnMenu);
    }
    BtnMenu = create_menu("Btn Menu", 1, 1, 1, 0, 0, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc,
            Null_fnc, Null_fnc, Null_fnc, init_play_song, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc,
            0, 0, 0, 640, 0, 256, 0, 0, 0);

    BtnMenu->min_mvy = 0;
    BtnMenu->max_mvy = 0;
    BtnMenu->min_mvx = 0;
    BtnMenu->max_mvx = 0;

    addcell(BtnMenu, FFW_track, 1, main_positions.ff.w, main_positions.ff.h, main_positions.ff.x, main_positions.ff.y,
            NULL, NULL, 4, draw_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(BtnMenu, REW_track, 1, main_positions.rw.w, main_positions.rw.h, main_positions.rw.x, main_positions.rw.y,
            NULL, NULL, 4, draw_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(BtnMenu, init_play_song, 0, main_positions.play.w, main_positions.play.h, main_positions.play.x,
            main_positions.play.y, NULL, NULL, 4, draw_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(BtnMenu, init_memcard, 0, main_positions.loadsave.w, main_positions.loadsave.h, main_positions.loadsave.x,
            main_positions.loadsave.y, NULL, NULL, 4, draw_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2,
            NULL);
    addcell(BtnMenu, take_to_start, 0, main_positions.start.w, main_positions.start.h, main_positions.start.x,
            main_positions.start.y, NULL, NULL, 4, draw_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(BtnMenu, take_to_end, 0, main_positions.end.w, main_positions.end.h, main_positions.end.x,
            main_positions.end.y, NULL, NULL, 4, draw_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(BtnMenu, take_to_song, 0, main_positions.music.w, main_positions.music.h, main_positions.music.x,
            main_positions.music.y, NULL, NULL, 4, draw_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(BtnMenu, take_to_video, 0, main_positions.video.w, main_positions.video.h, main_positions.video.x,
            main_positions.video.y, NULL, NULL, 4, draw_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(BtnMenu, undo_last_move, 0, main_positions.undo.w, main_positions.undo.h, main_positions.undo.x,
            main_positions.undo.y, NULL, NULL, 4, draw_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(BtnMenu, Redo_last_move, 0, main_positions.redo.w, main_positions.redo.h, main_positions.redo.x,
            main_positions.redo.y, NULL, NULL, 4, draw_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(BtnMenu, init_skin_list, 0, main_positions.history.w, main_positions.history.h, main_positions.history.x,
            main_positions.history.y, NULL, NULL, 4, draw_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2,
            NULL);
    addcell(BtnMenu, init_options, 0, main_positions.options.w, main_positions.options.h, main_positions.options.x,
            main_positions.options.y, NULL, NULL, 4, draw_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2,
            NULL);
    addcell(BtnMenu, init_jam_mode, 0, main_positions.jam.w, main_positions.jam.h, main_positions.jam.x,
            main_positions.jam.y, NULL, NULL, 4, draw_buttons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(BtnMenu, do_full_screen, 0, main_positions.videopreview.w, main_positions.videopreview.h,
            main_positions.videopreview.x, main_positions.videopreview.y, NULL, NULL, 4, draw_buttons, NULL, NULL,
            NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
}

/*
================
init_default_label

Puts the first label on the label track of a new song
================
*/
void init_default_label(void)
{
    char s[50];

    sprintf(s, "%s: %s", Translate(202), Translate(203));
    label_track->track_column->riff[1] = create_riff(9, 1, 99, 48, 94, (void *) 2, (void *) 1, NULL, s);
}

/*
================
init_default_vol

Puts a volume riff at full volume on the first position of a new song
================
*/
void init_default_vol(void)
{
    char s[50];

    SS_new_vol_track_env(0, 1, 4000, 4000, 1);
    get_vol_riff_name(100, 100, s);
    vol_track->track_column->riff[1] = create_riff(10, 1, 216, 140, 2, (void *) 2, (void *) 1, NULL, s);
    vol_track->track_column->riff[1]->parent = vol_track->track_column->riff[1];

    SS_get_bpm_vol_sfx_tracks((int) &SS_te);
}

/*
================
init_default_bpm

Puts a tempo riff of 130 on the first position of a new song
================
*/
void init_default_bpm(void)
{
    char s[50];

    SS_new_bpm_track_env(0, 1, 130, 130, 1);
    get_bpm_riff_name(130, 130, s);
    bpm_track->track_column->riff[1] = create_riff(11, 1, 63, 96, 117, (void *) 2, (void *) 1, NULL, s);
    bpm_track->track_column->riff[1]->parent = bpm_track->track_column->riff[1];

    SS_get_bpm_vol_sfx_tracks((int) &SS_te);
}

/*
================
init_default_sfx

Puts an effect riff on the first position of a new song
================
*/
void init_default_sfx(void)
{
    char s[50];

    SS_new_fx_track_env(0, 1, 1, 1, 6540, 6540, 1, 1, 5);
    get_sfx_riff_name(5, s);
    sfx_track->track_column->riff[1] = create_riff(12, 1, 221, 204, 107, (void *) 2, (void *) 1, NULL, s);
    sfx_track->track_column->riff[1]->parent = sfx_track->track_column->riff[1];

    SS_get_bpm_vol_sfx_tracks((int) &SS_te);
}

/*
================
init_default_riffs

Puts the first riffs of a new song on the label, volume, tempo and effect tracks
================
*/
void init_default_riffs(void)
{
    init_default_label();
    init_default_vol();
    init_default_bpm();
    init_default_sfx();
}

/*
================
menu_init

Sets up the main screen for a new song
================
*/
void menu_init(void)
{
    create_control_panel();
    init_music_track();
    init_default_riffs();
    init_pointer();
}

/*
================
pad_icons

Draws a bar w wide: a left end, a repeated middle and a right end
================
*/
void pad_icons(int x, int y, int w)
{
    int dispx = 0;

    TexturedSpritePacket(FontTex, x << 4, y << 4, vitems[61].w << 4, vitems[61].h << 4, 128, 128, 128,
            vitems[61].x << 4, vitems[61].y << 4, (vitems[61].x + vitems[61].w) << 4,
            (vitems[61].y + vitems[61].h) << 4, 2);
    for (dispx = x + vitems[61].w; dispx < x + w - vitems[59].w; dispx += vitems[60].w) {
        TexturedSpritePacket(FontTex, dispx << 4, y << 4, vitems[60].w << 4, vitems[60].h << 4, 128, 128, 128,
                vitems[60].x << 4, vitems[60].y << 4, (vitems[60].x + vitems[60].w) << 4,
                (vitems[60].y + vitems[60].h) << 4, 2);
    }
    TexturedSpritePacket(FontTex, (x + w - vitems[59].w) << 4, y << 4, vitems[59].w << 4, vitems[59].h << 4, 128, 128,
            128, vitems[59].x << 4, vitems[59].y << 4, (vitems[59].x + vitems[59].w) << 4,
            (vitems[59].y + vitems[59].h) << 4, 2);
}

/*
================
pad_icons_rgb

pad_icons in a colour
================
*/
void pad_icons_rgb(int x, int y, int w, int r, int g, int b)
{
    int dispx = 0;

    TexturedSpritePacket(FontTex, x << 4, y << 4, vitems[61].w << 4, vitems[61].h << 4, r, g, b, vitems[61].x << 4,
            vitems[61].y << 4, (vitems[61].x + vitems[61].w) << 4, (vitems[61].y + vitems[61].h) << 4, 2);
    for (dispx = x + vitems[61].w; dispx < x + w - vitems[59].w; dispx += vitems[60].w) {
        TexturedSpritePacket(FontTex, dispx << 4, y << 4, vitems[60].w << 4, vitems[60].h << 4, r, g, b,
                vitems[60].x << 4, vitems[60].y << 4, (vitems[60].x + vitems[60].w) << 4,
                (vitems[60].y + vitems[60].h) << 4, 2);
    }
    TexturedSpritePacket(FontTex, (x + w - vitems[59].w) << 4, y << 4, vitems[59].w << 4, vitems[59].h << 4, r, g, b,
            vitems[59].x << 4, vitems[59].y << 4, (vitems[59].x + vitems[59].w) << 4,
            (vitems[59].y + vitems[59].h) << 4, 2);
}
