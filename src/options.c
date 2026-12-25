// options.c -- the options menu: clearing data, time signature, master volume, screen position and the song's figures

#include "common.h"

MENU *option_menu = NULL;
void (*optionsoldmode)() = NULL;
int LEFT = 0;                   // x of the volume bar
char centre_screen_on = 0;
OPTIONS options;
CELL *sc_button;
CONTROLER_CONFIG orig_conf;
int ok_change_time;
int time_to_change_to;
int left_margin;
int right_margin;
int move;
int fact;

/*
================
get_current_time_signature

Returns the beats in a bar of the settings
================
*/
int get_current_time_signature(void)
{
    return controler_conf.time_signature;
}

/*
================
set_current_time_signature

Sets the beats in a bar, in the settings and in the sound system
================
*/
void set_current_time_signature(int the_timing)
{
    controler_conf.time_signature = the_timing;
    SS_set_timing(controler_conf.time_signature);
}

/*
================
activate_options_menu

Lets the menu work again after a message
================
*/
void activate_options_menu(void)
{
    option_menu->focus = 1;
}

/*
================
init_register

Shows the message about registering the game
================
*/
void init_register(void)
{
    show_message(Translate(431), 1, 0, -1, -1, NULL, activate_options_menu);
    option_menu->focus = 0;
}

/*
================
count_riffs_samples_etc

Counts the loaded samples and the music and video riffs, for the figures of the menu
================
*/
void count_riffs_samples_etc(void)
{
    int i;

    options.sample_count = 0;
    options.Mriff_count = 0;
    options.Vriff_count = 0;
    for (i = 1; i < 99; i++) {
        if (instrument[i].inst_nr != -1) {
            options.sample_count++;
        }
    }
    for (i = 1; i < 1000; i++) {
        if (riff_palette->track_column->riff[i]) {
            options.Mriff_count++;
        }
    }
    for (i = 1; i < 1000; i++) {
        if (video_palette->track_column->riff[i]) {
            options.Vriff_count++;
        }
    }
}

/*
================
exit_options_cancel

Leaves the menu and takes back the changes of the volume and the auto locate
================
*/
void exit_options_cancel(void)
{
    controler_conf.master_volume = orig_conf.master_volume;
    SS_set_master_volume(controler_conf.master_volume);

    controler_conf.note_auto_locate = orig_conf.note_auto_locate;

    SoundFXPlay(17);
    AnimCancelHold(11, &ai);
    freeze_x = 1;
    freeze_y = 0;
    gamemode = optionsoldmode;
    update_pointer_pos(main_positions.options.w / 2 + main_positions.options.x,
            main_positions.options.h / 2 + main_positions.options.y);
}

/*
================
exit_options_ok

Leaves the menu and keeps the settings
================
*/
void exit_options_ok(void)
{
    SS_set_master_volume(controler_conf.master_volume);
    SS_set_timing(controler_conf.time_signature);

    SoundFXPlay(16);
    AnimCancelHold(11, &ai);
    freeze_x = 1;
    freeze_y = 0;
    gamemode = optionsoldmode;
    update_pointer_pos(main_positions.options.w / 2 + main_positions.options.x,
            main_positions.options.h / 2 + main_positions.options.y);
}

/*
================
centre_screen

Starts moving the screen: move_screen takes over until a button
================
*/
void centre_screen(void)
{
    centre_screen_on = 1;
    option_menu->focus = 0;
    paddata.OFFJOYRb = 0;
    SoundFXPlay(15);
}

/*
================
move_screen

Draws the corner marks and the button help and moves the picture with the right stick. One button keeps the
new position and the other goes back to the old one
================
*/
void move_screen(void)
{
    int idx;
    int trix;
    int y;
    int dx;
    int dy;
    int dw;
    int dh;

    dx = 20;
    dy = dx / 2;

    dw = 40;
    dh = dw / 2;

    RectPacketShaded(0, 0, 10240, 3840, 900, 0, 0, 0, 0, 0, 0, 127, 127);

    LinePacketShaded(dx << 4, dy << 4, (dx + dw) << 4, dy << 4, 1000, 255, 0, 0, 255, 0, 0, 128, 128);
    LinePacketShaded(dx << 4, dy << 4, dx << 4, (dy + dh) << 4, 1000, 255, 0, 0, 255, 0, 0, 128, 128);
    LinePacketShaded(dx << 4, dy << 4, (dx + dw + dw) << 4, (dy + dh + dh) << 4, 1000, 255, 0, 0, 255, 0, 0, 128, 128);

    LinePacketShaded((639 - dx) << 4, dy << 4, (639 - dx - dw) << 4, dy << 4, 1000, 255, 0, 0, 255, 0, 0, 128, 128);
    LinePacketShaded((639 - dx) << 4, dy << 4, (639 - dx) << 4, (dy + dh) << 4, 1000, 255, 0, 0, 255, 0, 0, 128, 128);
    LinePacketShaded((639 - dx) << 4, dy << 4, (639 - dx - dw - dw) << 4, (dy + dh + dh) << 4, 1000, 255, 0, 0, 255, 0,
            0, 128, 128);

    LinePacketShaded(dx << 4, (239 - dy) << 4, (dx + dw) << 4, (239 - dy) << 4, 1000, 255, 0, 0, 255, 0, 0, 128, 128);
    LinePacketShaded(dx << 4, (239 - dy) << 4, dx << 4, (239 - dy - dh) << 4, 1000, 255, 0, 0, 255, 0, 0, 128, 128);
    LinePacketShaded(dx << 4, (239 - dy) << 4, (dx + dw + dw) << 4, (239 - dy - dh - dh) << 4, 1000, 255, 0, 0, 255, 0,
            0, 128, 128);

    LinePacketShaded((639 - dx) << 4, (239 - dy) << 4, (639 - dx - dw) << 4, (239 - dy) << 4, 1000, 255, 0, 0, 255, 0,
            0, 128, 128);
    LinePacketShaded((639 - dx) << 4, (239 - dy) << 4, (639 - dx) << 4, (239 - dy - dh) << 4, 1000, 255, 0, 0, 255, 0,
            0, 128, 128);
    LinePacketShaded((639 - dx) << 4, (239 - dy) << 4, (639 - dx - dw - dw) << 4, (239 - dy - dh - dh) << 4, 1000, 255,
            0, 0, 255, 0, 0, 128, 128);

    if (paddata.status == 6 && paddata.phase == 99) {
        if (db.disp[0].display.DX > 640 && paddata.JOYRx < 90) {
            db.disp[0].display.DX -= (128 - paddata.JOYRx) >> 4;
            db.disp[1].display.DX -= (128 - paddata.JOYRx) >> 4;
        }
        if (db.disp[0].display.DX < 960 && paddata.JOYRx >= 167) {
            db.disp[0].display.DX += (paddata.JOYRx - 128) >> 4;
            db.disp[1].display.DX += (paddata.JOYRx - 128) >> 4;
        }
        if (db.disp[0].display.DY > 10 && paddata.JOYRy < 90) {
            db.disp[0].display.DY -= (128 - paddata.JOYRy) >> 6;
            db.disp[1].display.DY -= (128 - paddata.JOYRy) >> 6;
        }
        if (db.disp[0].display.DY < 70 && paddata.JOYRy >= 167) {
            db.disp[0].display.DY += (paddata.JOYRy - 128) >> 6;
            db.disp[1].display.DY += (paddata.JOYRy - 128) >> 6;
        }
    }

    FontColour(&mainfont, 128, 128, 128);
    y = 105;
    switch (the_language) {
    case 0:
        FontCentre(&mainfont, "     button = cancel", 0, 640, y, 1000, 1.0f, 0);
        trix = 245;
        break;
    case 1:
        FontCentre(&mainfont, "touche      = annuler", 0, 640, y, 1000, 1.0f, 0);
        trix = 298;
        break;
    case 2:
        FontCentre(&mainfont, "    -Taste = abbrechen", 0, 640, y, 1000, 1.0f, 0);
        trix = 234;
        break;
    case 3:
        FontCentre(&mainfont, "tasto      = annulla", 0, 640, y, 1000, 1.0f, 0);
        trix = 293;
        break;
    case 4:
        FontCentre(&mainfont, "botón      = cancelar", 0, 640, y, 1000, 1.0f, 0);
        trix = 290;
        break;
    }
    idx = controler_conf.cancel;
    AlphaSendToVRAM(&buttons[idx]);
    TransTexturedSprite(&buttons[idx], trix << 4, (y + 2) << 4, buttons[idx].origw << 4, buttons[idx].origh << 4, 128,
            128, 128, 0, 0, buttons[idx].origw << 4, buttons[idx].origh << 4, 1000);
    AlphaFreeVRAM(&buttons[idx]);

    FontColour(&mainfont, 128, 128, 128);
    y = 120;
    switch (the_language) {
    case 0:
        FontCentre(&mainfont, "     button = accept", 0, 640, y, 1000, 1.0f, 0);
        trix = 245;
        break;
    case 1:
        FontCentre(&mainfont, "touche      = accepter", 0, 640, y, 1000, 1.0f, 0);
        trix = 291;
        break;
    case 2:
        FontCentre(&mainfont, "    -Taste = OK", 0, 640, y, 1000, 1.0f, 0);
        trix = 263;
        break;
    case 3:
        FontCentre(&mainfont, "tasto      = accetta", 0, 640, y, 1000, 1.0f, 0);
        trix = 291;
        break;
    case 4:
        FontCentre(&mainfont, "botón      = aceptar", 0, 640, y, 1000, 1.0f, 0);
        trix = 293;
        break;
    }
    idx = controler_conf.action;
    AlphaSendToVRAM(&buttons[idx]);
    TransTexturedSprite(&buttons[idx], trix << 4, (y + 2) << 4, buttons[idx].origw << 4, buttons[idx].origh << 4, 128,
            128, 128, 0, 0, buttons[idx].origw << 4, buttons[idx].origh << 4, 1000);
    AlphaFreeVRAM(&buttons[idx]);

    if (paddata.OFFJOYRb) {
        controler_conf.dx = db.disp[0].display.DX;
        controler_conf.dy = db.disp[0].display.DY;

        centre_screen_on = 0;
        paddata.OFFJOYRb = 0;
        option_menu->focus = 1;

        SoundFXPlay(16);
    } else if (paddata.OFFPADRup) {
        db.disp[0].display.DX = controler_conf.dx;
        db.disp[0].display.DY = controler_conf.dy;
        db.disp[1].display.DX = controler_conf.dx;
        db.disp[1].display.DY = controler_conf.dy;

        centre_screen_on = 0;
        paddata.OFFPADRup = 0;
        option_menu->focus = 1;

        SoundFXPlay(17);
    }
    TextureFlush();
}

/*
================
cancel_time_signature

The player doesn't want a new time signature
================
*/
void cancel_time_signature(void)
{
    option_menu->focus = 1;
}

/*
================
accept_time_signature

Sets the time signature chosen and clears everything
================
*/
void accept_time_signature(void)
{
    option_menu->focus = 1;
    ok_change_time = 1;

    if (time_to_change_to == 33) {
        controler_conf.time_signature = 2;
    } else if (time_to_change_to == 34) {
        controler_conf.time_signature = 3;
    } else if (time_to_change_to == 35) {
        controler_conf.time_signature = 4;
    } else if (time_to_change_to == 36) {
        controler_conf.time_signature = 5;
    } else if (time_to_change_to == 37) {
        controler_conf.time_signature = 6;
    } else if (time_to_change_to == 38) {
        controler_conf.time_signature = 7;
    }
    SS_set_timing(controler_conf.time_signature);

    accept_clear_all();
}

/*
================
set_time_signature

A time signature button. Asks before the first change, as the change clears everything
================
*/
void set_time_signature(void)
{
    if (message.message_up == 1) {
        return;
    }
    time_to_change_to = (int) option_menu->Present_cell->dataptr2;
    if (ok_change_time == 0) {
        show_message(Translate(234), 1, 1, -1, -1, cancel_time_signature, accept_time_signature);
        option_menu->focus = 0;
        return;
    }
    accept_time_signature();
}

/*
================
cancel_clear_all

The player doesn't want to clear everything
================
*/
void cancel_clear_all(void)
{
    option_menu->focus = 1;
}

/*
================
accept_clear_all

Clears everything and sets the figures back
================
*/
void accept_clear_all(void)
{
    clear_all_data(1, 1);
    init_default_riffs();

    options.Mriff_count = 0;
    options.Vriff_count = 0;
    options.note_count = 0;
    options.sample_count = 0;
    options.sram_avail = 100;

    option_menu->focus = 1;
}

/*
================
set_clear_all

Asks if everything shall be cleared
================
*/
void set_clear_all(void)
{
    if (message.message_up == 1) {
        return;
    }
    show_message(Translate(248), 1, 1, -1, -1, cancel_clear_all, accept_clear_all);
    option_menu->focus = 0;
}

/*
================
cancel_clear_song

The player doesn't want to clear the song
================
*/
void cancel_clear_song(void)
{
    option_menu->focus = 1;
}

/*
================
accept_clear_song

Clears the music and sets its figures back
================
*/
void accept_clear_song(void)
{
    clear_all_data(1, 0);
    init_default_riffs();

    options.Mriff_count = 0;
    options.note_count = 0;
    options.sample_count = 0;
    options.sram_avail = 100;

    option_menu->focus = 1;
}

/*
================
set_clear_song

Asks if the music shall be cleared
================
*/
void set_clear_song(void)
{
    if (message.message_up == 1) {
        return;
    }
    show_message(Translate(246), 1, 1, -1, -1, cancel_clear_song, accept_clear_song);
    option_menu->focus = 0;
}

/*
================
cancel_clear_video

The player doesn't want to clear the video
================
*/
void cancel_clear_video(void)
{
    option_menu->focus = 1;
}

/*
================
accept_clear_video

Clears the video
================
*/
void accept_clear_video(void)
{
    clear_all_data(0, 1);

    options.Vriff_count = 0;
    option_menu->focus = 1;
}

/*
================
set_clear_video

Asks if the video shall be cleared
================
*/
void set_clear_video(void)
{
    if (message.message_up == 1) {
        return;
    }
    show_message(Translate(247), 1, 1, -1, -1, cancel_clear_video, accept_clear_video);
    option_menu->focus = 0;
}

/*
================
show_auto_locate

Draws the auto locate setting at height y and switches it when it is clicked
================
*/
void show_auto_locate(int y)
{
    char s[128];

    FontDraw(&mainfont, Translate(354), left_margin, y, 100, 1.0f, 0);

    FontColour(&mainfont, 200, 200, 0);

    if (message.message_up == 0 && pointer.posx > right_margin - 10 && pointer.posx < right_margin + 30
            && pointer.posy > y && pointer.posy < y + 12) {
        check_gravity_against_pointer(right_margin, y, 20, 12);

        if (paddata.ONJOYRb && mem_pop == 0) {
            controler_conf.note_auto_locate = !controler_conf.note_auto_locate;
        }
    }

    if (controler_conf.note_auto_locate == 1) {
        sprintf(s, Translate(194));
    } else {
        sprintf(s, Translate(195));
    }

    FontDraw(&mainfont, s, right_margin, y, 100, 1.0f, 0);
}

/*
================
master_volume_up

The button above the volume bar, called while it is held: one step at once, then after a wait a step a call
================
*/
void master_volume_up(void)
{
    move++;
    if (move % 10 == 0) {
        fact++;
    }
    if ((move == 1 && fact == 0) || fact > 1) {
        controler_conf.master_volume++;
        if (controler_conf.master_volume > 100) {
            controler_conf.master_volume = 100;
        }
        SS_set_master_volume(controler_conf.master_volume);
        SoundFXPlay(15);
    }
}

/*
================
master_volume_down

The same downwards. The volume stays at 1 or more
================
*/
void master_volume_down(void)
{
    move++;
    if (move % 10 == 0) {
        fact++;
    }
    if ((move == 1 && fact == 0) || fact > 1) {
        controler_conf.master_volume--;
        if (controler_conf.master_volume <= 0) {
            controler_conf.master_volume = 1;
        }
        SS_set_master_volume(controler_conf.master_volume);
        SoundFXPlay(15);
    }
}

/*
================
show_master_volume

Draws the volume bar and its number. The volume is set by holding the button on the bar
================
*/
void show_master_volume(void)
{
    int i;
    char s[32];

    FontCentre(&mainfont, Translate(201), TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH, TRACK_TOP + 14, 100, 1.0f, 0);
    sprintf(s, "%d%%", controler_conf.master_volume);

    RectPacketShaded(LEFT << 4, (TRACK_TOP + 29) << 4, (LEFT + 200) << 4, (TRACK_TOP + 41) << 4, 100, 28, 28, 28, 28,
            28, 28, 48, 48);

    for (i = 0; i < 100; i++) {
        if (i <= controler_conf.master_volume) {
            TexturedSpritePacket(FontTex, (i * 2 + LEFT) << 4, (TRACK_TOP + 29) << 4, 32, 192, 128, 128, 128,
                    vitems[108].x << 4, vitems[108].y << 4, (vitems[108].x + vitems[108].w) << 4,
                    (vitems[108].y + vitems[108].h) << 4, 150);
        }

        if (message.message_up == 0 && pointer.posy >= TRACK_TOP + 29 && pointer.posy < TRACK_TOP + 41
                && pointer.posx >= i * 2 + LEFT - 1 && pointer.posx < i * 2 + LEFT + 4) {
            if (paddata.JOYRb && mem_pop == 0) {
                freeze_x = 0;
                freeze_y = 1;
                controler_conf.master_volume = i + 1;
                if (controler_conf.master_volume > 100) {
                    controler_conf.master_volume = 100;
                }
                if (controler_conf.master_volume <= 0) {
                    controler_conf.master_volume = 1;
                }
            }
            if (mem_pop == 0) {
                check_gravity_against_pointer(pointer.posx, TRACK_TOP + 29, 0, 12);
            }
        }
    }
    FontCentre(&mainfont, s, TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH, TRACK_TOP + 27, 150, 1.0f, 0);

    if (paddata.OFFJOYRb) {
        freeze_x = 1;
        freeze_y = 0;
        SS_set_master_volume(controler_conf.master_volume);
        SoundFXPlay(15);
    }
}

/*
================
draw_the_stats

Draws the volume bar, the figures of the song and the auto locate setting
================
*/
void draw_the_stats(void)
{
    int r;
    int g;
    int b;
    int y;
    int h;
    char s[128];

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
    FontColour(&mainfont, r, g, b);

    show_master_volume();

    y = TRACK_TOP + 67;

    h = 11;

    FontDraw(&mainfont, Translate(196), left_margin, y, 100, 1.0f, 0);
    sprintf(s, "%d", options.Mriff_count);
    FontDraw(&mainfont, s, right_margin, y, 100, 1.0f, 0);

    y += h;

    FontDraw(&mainfont, Translate(197), left_margin, y, 100, 1.0f, 0);
    sprintf(s, "%d", options.Vriff_count);
    FontDraw(&mainfont, s, right_margin, y, 100, 1.0f, 0);

    y += h;

    FontDraw(&mainfont, Translate(198), left_margin, y, 100, 1.0f, 0);
    sprintf(s, "%d", options.sample_count);
    FontDraw(&mainfont, s, right_margin, y, 100, 1.0f, 0);

    y += h;

    FontDraw(&mainfont, Translate(199), left_margin, y, 100, 1.0f, 0);
    sprintf(s, "%d", options.note_count);
    FontDraw(&mainfont, s, right_margin, y, 100, 1.0f, 0);

    y += h;

    FontDraw(&mainfont, Translate(288), left_margin, y, 100, 1.0f, 0);
    sprintf(s, "%d%%", options.sram_avail);
    FontDraw(&mainfont, s, right_margin, y, 100, 1.0f, 0);

    y += h;

    show_auto_locate(y);
}

/*
================
draw_the_header

Draws the title bar of the menu
================
*/
void draw_the_header(void)
{
    RectPacketShaded(TRACK_LEFT << 4, (TRACK_TOP - 12) << 4, (TRACK_LEFT + TRACK_WIDTH) << 4, TRACK_TOP << 4, 20, 0, 0,
            0, 0, 0, 0, 127, 127);
    FontColour(&mainfont, 128, 128, 128);
    FontCentre(&mainfont, Translate(104), TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH, TRACK_TOP - 14, 200, 1.0f, 0);
}

/*
================
options_loop

One frame of the options menu
================
*/
void options_loop(void)
{
    process_menu(option_menu, 1, &paddata);

    Draw_Screen();
    pad_icons(TRACK_LEFT, TRACK_TOP, TRACK_WIDTH);
    draw_the_header();
    draw_the_stats();
    Draw_Track_Border();

    if (centre_screen_on) {
        move_screen();
    } else {
        update_pointer();
    }
    if (paddata.OFFJOYRb) {
        move = 0;
        fact = 0;
    }
}

/*
================
draw_time_signature

Draws a time signature button, darkened unless it is the one set
================
*/
void draw_time_signature(MENU *menu, CELL *cell)
{
    int idx;
    int a;

    a = 63;

    if (cell->dataptr2 == (void *) 33 && controler_conf.time_signature == 2) {
        a = 0;
    } else if (cell->dataptr2 == (void *) 34 && controler_conf.time_signature == 3) {
        a = 0;
    } else if (cell->dataptr2 == (void *) 35 && controler_conf.time_signature == 4) {
        a = 0;
    } else if (cell->dataptr2 == (void *) 36 && controler_conf.time_signature == 5) {
        a = 0;
    } else if (cell->dataptr2 == (void *) 37 && controler_conf.time_signature == 6) {
        a = 0;
    } else if (cell->dataptr2 == (void *) 38 && controler_conf.time_signature == 7) {
        a = 0;
    }
    if (cell == option_menu->Present_cell && message.message_up == 0) {
        sprintf(the_hint[0], "%s: %s", Translate(200), cell->dataptr1);
    }
    idx = (int) cell->dataptr2;
    RectPacketShaded(cell->x << 4, cell->y << 4, (cell->x + vitems[idx].w) << 4, (cell->y + vitems[idx].h) << 4, 150,
            0, 0, 0, 0, 0, 0, 127, 127);
    TexturedSpritePacket(FontTex, cell->x << 4, cell->y << 4, vitems[idx].w << 4, vitems[idx].h << 4, 128, 128, 128,
            vitems[idx].x << 4, vitems[idx].y << 4, (vitems[idx].x + vitems[idx].w) << 4,
            (vitems[idx].y + vitems[idx].h) << 4, 151);
    RectPacketShaded(cell->x << 4, cell->y << 4, (cell->x + vitems[idx].w) << 4, (cell->y + vitems[idx].h) << 4, 152,
            0, 0, 0, 0, 0, 0, a, a);
}

/*
================
Draw_icon_option

Draws an icon of the menu and puts its name on the hint line
================
*/
void Draw_icon_option(MENU *menu, CELL *cell)
{
    int idx;

    idx = (int) cell->dataptr2;
    TexturedSpritePacket(FontTex, cell->x << 4, cell->y << 4, vitems[idx].w << 4, vitems[idx].h << 4, 128, 128, 128,
            vitems[idx].x << 4, vitems[idx].y << 4, (vitems[idx].x + vitems[idx].w) << 4,
            (vitems[idx].y + vitems[idx].h) << 4, 250);

    if (menu->focus == 0) {
        return;
    }
    if (message.message_up == 1) {
        return;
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

    if (cell == option_menu->Present_cell) {
        strcpy(the_hint[0], cell->dataptr1);
    }
}

/*
================
Video_viewer

Opens the video viewer
================
*/
void Video_viewer(void)
{
    if (COVERMOUNT_DEMO) {
        show_message(Translate(390), 1, 0, 0, 0, NULL, activate_options_menu);
        option_menu->focus = 0;
        return;
    }
    init_media_player();
}

/*
================
SaveProgress

Shows a bar at this percentage in the message box, over the options screen, until the box is in its place. Without a
message it only draws a frame. memcard.c has the same over its own screen, LoadSaveProgress
================
*/
void SaveProgress(int percent)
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
        Draw_Screen();
        pad_icons(TRACK_LEFT, TRACK_TOP, TRACK_WIDTH);
        draw_the_header();
        draw_the_stats();
        Draw_Track_Border();
        process_menu(option_menu, 1, &paddata);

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
set_save_options

Opens the memory card screen
================
*/
void set_save_options(void)
{
    if (message.message_up == 1) {
        return;
    }

    if (COVERMOUNT_DEMO) {
        show_message(Translate(390), 1, 0, 0, 0, NULL, activate_options_menu);
        option_menu->focus = 0;
        return;
    }
    option_menu->focus = 0;
    init_memcard();
}

/*
================
init_options

Opens the options menu from the main menu
================
*/
void init_options(void)
{
    CELL *jumpto;

    if (gamemode != menu_loop) {
        return;
    }
    if (playing) {
        return;
    }
    LEFT = TRACK_WIDTH / 2 + TRACK_LEFT - 100;

    SoundFXPlay(11);

    if (currSkin == 8) {
        AnimPlay(9, 21, &ai);
    } else {
        AnimPlay(11, 21, &ai);
    }

    memcpy(&orig_conf, &controler_conf, sizeof(orig_conf));

    options.note_count = SS_get_notes_used();
    options.sram_avail = SS_get_sram_used();
    controler_conf.master_volume = SS_get_master_volume();
    count_riffs_samples_etc();

    ok_change_time = 0;
    centre_screen_on = 0;
    move = 0;
    fact = 0;

    left_margin = LEFT - vitems[97].w - 20;
    right_margin = LEFT + 200;

    if (option_menu) {
        menu_finish(option_menu);
    }
    option_menu = create_menu("Game Options", 1, 1, 1, 0, 0, Null_fnc, Null_fnc, exit_options_cancel, exit_options_ok,
            Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc,
            Null_fnc, Null_fnc, 0, 0, 0, 640, 0, 240, 0, 20, 20);

    option_menu->min_mvy = 0;
    option_menu->max_mvy = 0;
    option_menu->min_mvx = 0;
    option_menu->max_mvx = 0;

    addcell(option_menu, set_clear_song, 0, 24, 12, TRACK_LEFT, TRACK_TOP, Translate(163), (void *) 49, 4,
            Draw_icon_option, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(option_menu, set_clear_video, 0, 24, 12, TRACK_LEFT + 24, TRACK_TOP, Translate(164), (void *) 51, 4,
            Draw_icon_option, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(option_menu, set_clear_all, 0, 24, 12, TRACK_LEFT + 48, TRACK_TOP, Translate(165), (void *) 50, 4,
            Draw_icon_option, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);

    addcell(option_menu, centre_screen, 0, 24, 12, TRACK_LEFT + 72, TRACK_TOP, Translate(166), (void *) 48, 4,
            Draw_icon_option, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);

    addcell(option_menu, init_controler_config, 0, 24, 12, TRACK_LEFT + 96, TRACK_TOP, Translate(324), (void *) 47, 4,
            Draw_icon_option, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(option_menu, init_pointer_config, 0, 24, 12, TRACK_LEFT + 120, TRACK_TOP, Translate(355), (void *) 84, 4,
            Draw_icon_option, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    sc_button = addcell(option_menu, set_save_options, 0, 24, 12, TRACK_LEFT + 144, TRACK_TOP, Translate(383),
            (void *) 91, 4, Draw_icon_option, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(option_menu, Video_viewer, 0, 24, 12, TRACK_LEFT + 168, TRACK_TOP, Translate(335), (void *) 111, 4,
            Draw_icon_option, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(option_menu, init_legal, 0, 24, 12, TRACK_LEFT + 192, TRACK_TOP, Translate(432), (void *) 72, 4,
            Draw_icon_option, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(option_menu, init_register, 0, 24, 12, TRACK_LEFT + 216, TRACK_TOP, Translate(433), (void *) 93, 4,
            Draw_icon_option, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(option_menu, ShowTutorial, 0, 24, 12, TRACK_LEFT + 240, TRACK_TOP, Translate(396), (void *) 100, 4,
            Draw_icon_option, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(option_menu, exit_options_cancel, 0, 24, 12, TRACK_LEFT + 264, TRACK_TOP, Translate(41), (void *) 46, 4,
            Draw_icon_option, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    jumpto = addcell(option_menu, exit_options_ok, 0, 24, 12, TRACK_LEFT + 288, TRACK_TOP, Translate(40), (void *) 82,
            4, Draw_icon_option, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);

    addcell(option_menu, set_time_signature, 0, 24, 12, TRACK_WIDTH / 2 + TRACK_LEFT - 72, TRACK_TOP + 45, "2/4",
            (void *) 33, 4, draw_time_signature, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 1, 2, NULL);
    addcell(option_menu, set_time_signature, 0, 24, 12, TRACK_WIDTH / 2 + TRACK_LEFT - 48, TRACK_TOP + 45, "3/4",
            (void *) 34, 4, draw_time_signature, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 1, 2, NULL);
    addcell(option_menu, set_time_signature, 0, 24, 12, TRACK_WIDTH / 2 + TRACK_LEFT - 24, TRACK_TOP + 45, "4/4",
            (void *) 35, 4, draw_time_signature, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 1, 2, NULL);
    addcell(option_menu, set_time_signature, 0, 24, 12, TRACK_WIDTH / 2 + TRACK_LEFT, TRACK_TOP + 45, "5/4",
            (void *) 36, 4, draw_time_signature, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 1, 2, NULL);
    addcell(option_menu, set_time_signature, 0, 24, 12, TRACK_WIDTH / 2 + TRACK_LEFT + 24, TRACK_TOP + 45, "6/4",
            (void *) 37, 4, draw_time_signature, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 1, 2, NULL);
    addcell(option_menu, set_time_signature, 0, 24, 12, TRACK_WIDTH / 2 + TRACK_LEFT + 48, TRACK_TOP + 45, "7/4",
            (void *) 38, 4, draw_time_signature, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 1, 2, NULL);

    addcell(option_menu, master_volume_up, 1, 24, 12, LEFT + 200, TRACK_TOP + 29, "", (void *) 85, 4, Draw_icon_option,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(option_menu, master_volume_down, 1, 24, 12, LEFT - vitems[97].w, TRACK_TOP + 29, "", (void *) 97, 4,
            Draw_icon_option, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);

    if (jumpto) {
        update_pointer_pos(jumpto->x + (jumpto->w / 2), jumpto->y + (jumpto->h / 2));
    }
    optionsoldmode = gamemode;
    gamemode = options_loop;
}
