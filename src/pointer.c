// pointer.c -- the pointer: moving, drawing, its attraction to buttons, and the screen that sets it up

#include "common.h"

// the way to the button that attracts the pointer
float travelx = 0.0f;
float travely = 0.0f;
int freeze_x = 1;
int freeze_y = 0;
int call_draw_pointer = 0;
int pointercount = 0;
// pixels a frame, by how far the stick is pushed
float speeds[] = {
    0.0f, 0.0f, 0.0f, 0.0f, 1.5f, 2.0f, 2.5f, 3.0f, 3.5f, 4.0f, 4.5f, 5.0f, 5.5f, 6.0f, 6.5f, 7.0f, 7.5f, 8.0f
};
POINT pointer;
char the_hint[10][80];
DIRECTORYINFO skindir;
ALPHAINFO old_pointer;
int orig_pointer_posx;
int orig_pointer_posy;
ALPHAINFO pointers[15];
char pointer_file[15][80];
CONTROLER_CONFIG old_config;
int grav_y;
int speed_y;
int type_y;
int area_y;

/*
================
move_to_point

Moves the pointer a part of the way to the button that attracts it, when it is near enough and moves slowly
================
*/
void move_to_point(void)
{
    if (pointer.posy < gravity.y - controler_conf.gravity_area * 256 / 640) {
        return;
    }
    if (pointer.posy > gravity.y + gravity.h + controler_conf.gravity_area * 256 / 640) {
        return;
    }
    if (pointer.posx < gravity.x - controler_conf.gravity_area) {
        return;
    }
    if (pointer.posx > gravity.x + gravity.w + controler_conf.gravity_area) {
        return;
    }

    if (travely != 0.0f) {
        if (pointer.speedy < 3.0f) {
            pointer.remy += travely / ((100 - controler_conf.grav_power) / 16.0f + 1.0f);
            pointer.posy = pointer.remy;
        }
    }

    if (travelx != 0.0f) {
        if (pointer.speedx < 3.0f) {
            pointer.remx += travelx / ((100 - controler_conf.grav_power) / 16.0f + 1.0f);
            pointer.posx = pointer.remx;
        }
    }
}

/*
================
set_gravity_point

Sets the point that attracts the pointer
================
*/
void set_gravity_point(int x, int y)
{
    travelx = 0.0f;
    if (pointer.posx != x) {
        travelx = x - pointer.remx;
    }
    travely = 0.0f;
    if (pointer.posy != y) {
        travely = y - pointer.remy;
    }
}

/*
================
update_pointer_pos

Puts the pointer somewhere
================
*/
void update_pointer_pos(int x, int y)
{
    pointer.posx = x;
    pointer.posy = y;
    pointer.remx = pointer.posx;
    pointer.remy = pointer.posy;
}

/*
================
update_pointer

Has the pointer drawn in this frame
================
*/
void update_pointer(void)
{
    call_draw_pointer = 1;
}

/*
================
draw_pointer

Moves the pointer with the right stick, draws it and the hints below it
================
*/
void draw_pointer(void)
{
    int i;
    int x;
    int y;
    int z = 22000;
    int w;
    int h;
    int ystart;
    int numLines;
    int ow;
    int oh;

    SetScissor(0, 0, 639, 255);

    ow = pointer.graphic.origw;
    oh = pointer.graphic.origh;
    w = ow;
    h = oh;

    if (paddata.phase == 99 && paddata.status == 6) {
        if (paddata.JOYRb) {
            w = ow - 4;
            h = oh - 2;
        }

        if (paddata.JOYRb == 0 || (paddata.JOYRb && freeze_x == 0)) {
            int v;

            v = 128 - paddata.JOYRx;
            v /= 8;
            if (v > 0) {
                pointer.remx -= speeds[v] * ((controler_conf.pointer_speed + 20) / 50.0f);
                pointer.posx = pointer.remx;
            } else {
                pointer.remx += speeds[abs(v)] * ((controler_conf.pointer_speed + 20) / 50.0f);
                pointer.posx = pointer.remx;
            }
            pointer.speedx = abs(v);
        }

        if (freeze_y == 0) {
            int v;

            v = 128 - paddata.JOYRy;
            v /= 8;
            if (v > 0) {
                pointer.remy -= speeds[v] * 256.0f / 640.0f * ((controler_conf.pointer_speed + 20) / 50.0f);
                pointer.posy = pointer.remy;
            } else {
                pointer.remy += speeds[abs(v)] * 256.0f / 640.0f * ((controler_conf.pointer_speed + 20) / 50.0f);
                pointer.posy = pointer.remy;
            }
            pointer.speedy = abs(v);
        }
    } else {
        update_pointer_pos(320, 120);
    }

    // keep it on the screen
    if (640 - w / 2 < pointer.posx) {
        pointer.posx = 640 - w / 2;
        pointer.remx = pointer.posx;
    }
    if (pointer.posx < 0.0f) {
        pointer.posx = 0.0f;
        pointer.remx = pointer.posx;
    }
    if (256 - h / 2 < pointer.posy) {
        pointer.posy = 256 - h / 2;
        pointer.remy = pointer.posy;
    }
    if (pointer.posy < 0.0f) {
        pointer.posy = 0.0f;
        pointer.remy = pointer.posy;
    }

    TransTexturedSprite(&pointer.graphic, pointer.posx * 16.0f, pointer.posy * 16.0f, w << 4, h << 4,
            128, 128, 128, 0, 0, pointer.graphic.origw << 4, pointer.graphic.origh << 4, z);

    if (!run_diamond) {
        // nothing under this test in the release
    }

    // the hints: up to ten lines
    numLines = 0;
    for (i = 9; i >= 0; i--) {
        if (the_hint[i][0]) {
            numLines = i + 1;
            break;
        }
    }

    if (numLines > 0) {
        ystart = pointer.graphic.origh + pointer.posy;
        if (numLines * 13 + ystart >= 241) {
            ystart = 240 - numLines * 13;
        }
        for (i = 0; i < numLines; i++) {
            if (the_hint[i][0] == '\0') {
                continue;
            }
            x = pointer.graphic.origw + pointer.posx;
            w = FontWidth(&mainfont, the_hint[i], 1.0f, 0);
            if (x + w >= 621) {
                x = 620 - w;
            }
            y = ystart + i * 13;
            FontColour(&mainfont, 200, 200, 0);
            FontDrawBackGround(&mainfont, the_hint[i], x, y, z, 1.0f, 0, 0, 0, 0, 127, 1, -2);
        }
    }

    memset(the_hint, 0, sizeof(the_hint));
}

/*
================
init_pointer

Sets the pointer up when the game starts
================
*/
void init_pointer(void)
{
    int i;

    for (i = 0; i < sizeof(speeds) / sizeof(speeds[0]); i++) {
        speeds[i] *= 0.7;
    }

    pointer.data_store = NULL;

    update_pointer_pos(320, 128);

    memset(the_hint, 0, sizeof(the_hint));
}

MENU *pointermenu = NULL;

int PLEFT = 0;

int PWIDTH = 0;

int accel = 0;

int factor = 0;

/*
================
pointer_speed_up

The setting's button is held: one step at first, and from the 20th frame on one each frame
================
*/
void pointer_speed_up(void)
{
    accel++;
    if (accel % 10 == 0) {
        factor++;
    }
    if ((accel == 1 && factor == 0) || factor >= 2) {
        controler_conf.pointer_speed++;
    }
    if (controler_conf.pointer_speed >= 101) {
        controler_conf.pointer_speed = 100;
    }
}

/*
================
pointer_speed_down

The same downwards
================
*/
void pointer_speed_down(void)
{
    accel++;
    if (accel % 10 == 0) {
        factor++;
    }
    if ((accel == 1 && factor == 0) || factor >= 2) {
        controler_conf.pointer_speed--;
    }
    if (controler_conf.pointer_speed <= 0) {
        controler_conf.pointer_speed = 1;
    }
}

/*
================
pointer_gravity_up

The same for the strength of the attraction
================
*/
void pointer_gravity_up(void)
{
    accel++;
    if (accel % 10 == 0) {
        factor++;
    }
    if ((accel == 1 && factor == 0) || factor >= 2) {
        controler_conf.grav_power++;
    }
    if (controler_conf.grav_power >= 101) {
        controler_conf.grav_power = 100;
    }
}

/*
================
pointer_gravity_down

The same downwards
================
*/
void pointer_gravity_down(void)
{
    accel++;
    if (accel % 10 == 0) {
        factor++;
    }
    if ((accel == 1 && factor == 0) || factor >= 2) {
        controler_conf.grav_power--;
    }
    if (controler_conf.grav_power <= 0) {
        controler_conf.grav_power = 1;
    }
}

/*
================
gravity_area_up

The same for the width of the area in which a button attracts the pointer
================
*/
void gravity_area_up(void)
{
    accel++;
    if (accel % 10 == 0) {
        factor++;
    }
    if ((accel == 1 && factor == 0) || factor >= 2) {
        controler_conf.gravity_area++;
    }
    if (controler_conf.gravity_area >= 101) {
        controler_conf.gravity_area = 100;
    }
}

/*
================
gravity_area_down

The same downwards
================
*/
void gravity_area_down(void)
{
    accel++;
    if (accel % 10 == 0) {
        factor++;
    }
    if ((accel == 1 && factor == 0) || factor >= 2) {
        controler_conf.gravity_area--;
    }
    if (controler_conf.gravity_area <= 0) {
        controler_conf.gravity_area = 1;
    }
}

/*
================
pointer_type_up

Takes the next of the skins' pointers
================
*/
void pointer_type_up(void)
{
    if (controler_conf.selected_pointer < pointercount) {
        controler_conf.selected_pointer++;
    }
    memcpy(&pointer.graphic, &pointers[controler_conf.selected_pointer], sizeof(pointer.graphic));
}

/*
================
pointer_type_down

Takes the one before of the skins' pointers
================
*/
void pointer_type_down(void)
{
    if (controler_conf.selected_pointer > 0) {
        controler_conf.selected_pointer--;
    }
    memcpy(&pointer.graphic, &pointers[controler_conf.selected_pointer], sizeof(pointer.graphic));
}

/*
================
cancel_pointer_config_cancel

The player stays in the pointer screen after all
================
*/
void cancel_pointer_config_cancel(void)
{
    pointermenu->focus = 1;
}

/*
================
accept_pointer_config_cancel

Leaves the pointer screen with the settings as they were
================
*/
void accept_pointer_config_cancel(void)
{
    int i;

    freeze_x = 1;
    freeze_y = 0;

    memcpy(&controler_conf, &old_config, sizeof(controler_conf));
    memcpy(&pointer.graphic, &old_pointer, sizeof(pointer.graphic));

    for (i = 0; i <= pointercount; i++) {
        AlphaFreeMainRAM(&pointers[i]);
        AlphaFreeVRAM(&pointers[i]);
    }

    update_pointer_pos(orig_pointer_posx, orig_pointer_posy);
    gamemode = options_loop;
}

/*
================
set_pointer_config_cancel

Leaves the pointer screen. When something was changed, it asks first
================
*/
void set_pointer_config_cancel(void)
{
    if (message.message_up == 1) {
        return;
    }
    if (!memcmp(&old_config, &controler_conf, 80)) {
        accept_pointer_config_cancel();
    } else {
        show_message(Translate(273), 1, 1, -1, -1, cancel_pointer_config_cancel, accept_pointer_config_cancel);
        pointermenu->focus = 0;
    }
}

/*
================
pointer_config_ok

Leaves the pointer screen with the new settings
================
*/
void pointer_config_ok(void)
{
    int i;

    freeze_x = 1;
    freeze_y = 0;

    AlphaFreeMainRAM(&old_pointer);
    AlphaFreeVRAM(&old_pointer);

    memcpy(&pointer.graphic, &pointers[controler_conf.selected_pointer], sizeof(pointer.graphic));

    for (i = 0; i <= pointercount; i++) {
        if (i == controler_conf.selected_pointer) {
            continue;
        }
        AlphaFreeMainRAM(&pointers[i]);
        AlphaFreeVRAM(&pointers[i]);
    }

    AlphaFreeVRAM(&pointer.graphic);
    AlphaSendToVRAM(&pointer.graphic);

    update_pointer_pos(orig_pointer_posx, orig_pointer_posy);
    gamemode = options_loop;
}

/*
================
Draw_pointer_config_Header

Draws the bar with the title and sets the text colour for the skin
================
*/
void Draw_pointer_config_Header(void)
{
    int r;
    int g;
    int b;

    RectPacketShaded((TRACK_LEFT + 2) << 4, (TRACK_TOP - 12) << 4, (TRACK_LEFT + TRACK_WIDTH) << 4, TRACK_TOP << 4, 20,
            0, 0, 0, 0, 0, 0, 127, 127);
    FontColour(&mainfont, 128, 128, 128);
    FontCentre(&mainfont, Translate(354), TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH, TRACK_TOP - 14, 200, 1.0f, 0);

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
}

/*
================
show_pointer_gravity

Draws the bar for the strength of the attraction and sets it when the bar is clicked
================
*/
void show_pointer_gravity(void)
{
    int i;
    char s[80];

    FontCentre(&mainfont, Translate(355), TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH, grav_y - 16, 100, 1.0f, 0);

    RectPacketShaded(PLEFT << 4, grav_y << 4, (PLEFT + PWIDTH) << 4, (grav_y + 12) << 4, 200, 28, 28, 28, 28, 28, 28,
            48, 48);
    for (i = 0; i < 100; i++) {
        if (i < controler_conf.grav_power) {
            TexturedSpritePacket(FontTex, (i * 2 + PLEFT) << 4, grav_y << 4, 32, 192, 128, 128, 128, vitems[106].x << 4,
                    vitems[106].y << 4, (vitems[106].x + vitems[106].w) << 4, (vitems[106].y + vitems[106].h) << 4,
                    650);
        }

        if (message.message_up == 0 && grav_y <= pointer.posy && grav_y + 12 > pointer.posy
                && i * 2 + PLEFT <= pointer.posx && i * 2 + PLEFT + 2 > pointer.posx) {
            if (paddata.JOYRb) {
                controler_conf.grav_power = i + 1;
                freeze_x = 0;
                freeze_y = 1;
            }
            if (controler_conf.grav_power >= 101) {
                controler_conf.grav_power = 100;
            }
            if (controler_conf.grav_power < 0) {
                controler_conf.grav_power = 0;
            }
            check_gravity_against_pointer(pointer.posx, grav_y, 0, 12);
        }
    }

    sprintf(s, "%d%%", controler_conf.grav_power);
    FontCentre(&mainfont, s, TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH, grav_y - 2, 700, 1.0f, 0);
}

/*
================
show_pointer_speed

Draws the bar for the pointer's speed and sets it when the bar is clicked
================
*/
void show_pointer_speed(void)
{
    int i;
    char s[80];

    FontCentre(&mainfont, Translate(357), TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH, speed_y - 16, 100, 1.0f, 0);

    RectPacketShaded(PLEFT << 4, speed_y << 4, (PLEFT + PWIDTH) << 4, (speed_y + 12) << 4, 200, 28, 28, 28, 28, 28, 28,
            48, 48);
    for (i = 0; i < 100; i++) {
        if (i < controler_conf.pointer_speed) {
            TexturedSpritePacket(FontTex, (i * 2 + PLEFT) << 4, speed_y << 4, 32, 192, 128, 128, 128,
                    vitems[106].x << 4, vitems[106].y << 4, (vitems[106].x + vitems[106].w) << 4,
                    (vitems[106].y + vitems[106].h) << 4, 650);
        }

        if (message.message_up == 0 && speed_y <= pointer.posy && speed_y + 12 > pointer.posy
                && i * 2 + PLEFT <= pointer.posx && i * 2 + PLEFT + 2 > pointer.posx) {
            if (paddata.JOYRb) {
                controler_conf.pointer_speed = i + 1;
                freeze_x = 0;
                freeze_y = 1;
            }
            if (controler_conf.pointer_speed >= 101) {
                controler_conf.pointer_speed = 100;
            }
            if (controler_conf.pointer_speed < 0) {
                controler_conf.pointer_speed = 0;
            }
            check_gravity_against_pointer(pointer.posx, speed_y, 0, 12);
        }
    }

    sprintf(s, "%d%%", controler_conf.pointer_speed);
    FontCentre(&mainfont, s, TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH, speed_y - 2, 700, 1.0f, 0);
}

/*
================
show_gravity_area

Draws the bar for the range of the attraction and sets it when the bar is clicked
================
*/
void show_gravity_area(void)
{
    int i;
    char s[80];

    FontCentre(&mainfont, Translate(356), TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH, area_y - 16, 100, 1.0f, 0);

    RectPacketShaded(PLEFT << 4, area_y << 4, (PLEFT + PWIDTH) << 4, (area_y + 12) << 4, 200, 28, 28, 28, 28, 28, 28,
            48, 48);
    for (i = 0; i < 100; i++) {
        if (i < controler_conf.gravity_area) {
            TexturedSpritePacket(FontTex, (i * 2 + PLEFT) << 4, area_y << 4, 32, 192, 128, 128, 128, vitems[106].x << 4,
                    vitems[106].y << 4, (vitems[106].x + vitems[106].w) << 4, (vitems[106].y + vitems[106].h) << 4,
                    650);
        }

        if (message.message_up == 0 && area_y <= pointer.posy && area_y + 12 > pointer.posy
                && i * 2 + PLEFT <= pointer.posx && i * 2 + PLEFT + 2 > pointer.posx) {
            if (paddata.JOYRb) {
                controler_conf.gravity_area = i + 1;
                freeze_x = 0;
                freeze_y = 1;
            }
            if (controler_conf.gravity_area >= 101) {
                controler_conf.gravity_area = 100;
            }
            if (controler_conf.gravity_area <= 0) {
                controler_conf.gravity_area = 0;
            }
            check_gravity_against_pointer(pointer.posx, area_y, 0, 12);
        }
    }

    sprintf(s, "%d%%", controler_conf.gravity_area);
    FontCentre(&mainfont, s, TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH, area_y - 2, 700, 1.0f, 0);
}

/*
================
show_pointer_type

Draws the bar for the choice of pointer. Number 0 is the current skin's own
================
*/
void show_pointer_type(void)
{
    int i;
    int start;
    int finish;
    char s[80];

    FontCentre(&mainfont, Translate(358), TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH, type_y - 16, 100, 1.0f, 0);

    RectPacketShaded(PLEFT << 4, type_y << 4, (PLEFT + PWIDTH) << 4, (type_y + 12) << 4, 200, 28, 28, 28, 28, 28, 28,
            48, 48);
    start = controler_conf.selected_pointer * 100 / (pointercount + 1);
    finish = start + 100 / (pointercount + 1);
    for (i = start; i <= finish; i++) {
        TexturedSpritePacket(FontTex, (i * 2 + PLEFT) << 4, type_y << 4, 32, 192, 128, 128, 128, vitems[106].x << 4,
                vitems[106].y << 4, (vitems[106].x + vitems[106].w) << 4, (vitems[106].y + vitems[106].h) << 4, 650);
    }

    if (controler_conf.selected_pointer == 0) {
        strcpy(s, Translate(359));
    } else {
        sprintf(s, "%d", controler_conf.selected_pointer);
    }
    FontCentre(&mainfont, s, TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH, type_y - 2, 700, 1.0f, 0);
}

/*
================
pointer_config_loop

The pointer screen, once a frame
================
*/
void pointer_config_loop(void)
{
    Draw_Screen();
    pad_icons(TRACK_LEFT, TRACK_TOP, TRACK_WIDTH);
    Draw_pointer_config_Header();
    Draw_Track_Border();
    update_pointer();

    show_pointer_gravity();
    show_pointer_speed();
    show_pointer_type();
    show_gravity_area();

    process_menu(pointermenu, 1, &paddata);

    if (paddata.OFFJOYRb) {
        accel = 0;
        factor = 0;
        freeze_x = 1;
        freeze_y = 0;
    }
}

/*
================
Draw_icon

Draws an icon of the pointer screen, and its hint under the pointer
================
*/
void Draw_icon(MENU *menu, CELL *cell)
{
    int idx;

    idx = (int) cell->dataptr1;
    TexturedSpritePacket(FontTex, cell->x << 4, cell->y << 4, vitems[idx].w << 4, vitems[idx].h << 4, 128, 128, 128,
            vitems[idx].x << 4, vitems[idx].y << 4, (vitems[idx].x + vitems[idx].w) << 4,
            (vitems[idx].y + vitems[idx].h) << 4, 150);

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

    if (cell->action == set_pointer_config_cancel) {
        strcpy(the_hint[0], Translate(41));
    }
    if (cell->action == pointer_config_ok) {
        strcpy(the_hint[0], Translate(40));
    }
}

/*
================
init_pointer_config

Opens the pointer screen and loads the pointers of all skins
================
*/
void init_pointer_config(void)
{
    CELL *jumpto;
    int i;
    char str[80];

    memcpy(&old_pointer, &pointer.graphic, sizeof(old_pointer));
    memcpy(&old_config, &controler_conf, sizeof(old_config));

    PWIDTH = 200;
    PLEFT = TRACK_WIDTH / 2 + TRACK_LEFT - PWIDTH / 2;
    speed_y = TRACK_TOP + 27;
    grav_y = TRACK_TOP + 57;
    area_y = TRACK_TOP + 87;
    type_y = TRACK_TOP + 117;

    if (pointermenu) {
        menu_finish(pointermenu);
    }
    pointermenu =
            create_menu("Pointer Config", 1, 1, 1, 0, 0, Null_fnc, Null_fnc, set_pointer_config_cancel,
            pointer_config_ok, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc,
            Null_fnc, Null_fnc, Null_fnc, 0, 0, 0, 640, 0, 256, 0, 20, 20);

    pointermenu->min_mvy = 0;
    pointermenu->max_mvy = 0;
    pointermenu->min_mvx = 0;
    pointermenu->max_mvx = 0;

    jumpto =
            addcell(pointermenu, set_pointer_config_cancel, 0, 24, 12, TRACK_LEFT, TRACK_TOP, (void *) 45, NULL, 4,
            Draw_icon, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(pointermenu, pointer_config_ok, 0, 24, 12, TRACK_LEFT + vitems[80].w, TRACK_TOP, (void *) 80, NULL, 4,
            Draw_icon, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(pointermenu, pointer_gravity_up, 1, 24, 12, PLEFT + 200, grav_y, (void *) 83, NULL, 4, Draw_icon, NULL,
            NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(pointermenu, pointer_gravity_down, 1, 24, 12, PLEFT - vitems[95].w, grav_y, (void *) 95, NULL, 4,
            Draw_icon, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(pointermenu, pointer_speed_up, 1, 24, 12, PLEFT + 200, speed_y, (void *) 83, NULL, 4, Draw_icon, NULL,
            NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(pointermenu, pointer_speed_down, 1, 24, 12, PLEFT - vitems[95].w, speed_y, (void *) 95, NULL, 4,
            Draw_icon, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(pointermenu, pointer_type_up, 0, 24, 12, PLEFT + 200, type_y, (void *) 83, NULL, 4, Draw_icon, NULL, NULL,
            NULL, NULL, 128, 128, 128, 1, 1, 2, NULL);
    addcell(pointermenu, pointer_type_down, 0, 24, 12, PLEFT - vitems[95].w, type_y, (void *) 95, NULL, 4, Draw_icon,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 1, 2, NULL);
    addcell(pointermenu, gravity_area_up, 1, 24, 12, PLEFT + 200, area_y, (void *) 83, NULL, 4, Draw_icon, NULL, NULL,
            NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(pointermenu, gravity_area_down, 1, 24, 12, PLEFT - vitems[95].w, area_y, (void *) 95, NULL, 4, Draw_icon,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);

    if (currSkin == 1) {
        sprintf(pointer_file[0], "skins/Army Radio/pointer.alp");
    }
    if (currSkin == 2) {
        sprintf(pointer_file[0], "skins/Flashy Hi-Fi/pointer.alp");
    }
    if (currSkin == 3) {
        sprintf(pointer_file[0], "skins/Jester Interactive/pointer.alp");
    }
    if (currSkin == 4) {
        sprintf(pointer_file[0], "skins/Modern Hi-Fi/pointer.alp");
    }
    if (currSkin == 5) {
        sprintf(pointer_file[0], "skins/MTV/pointer.alp");
    }
    if (currSkin == 6) {
        sprintf(pointer_file[0], "skins/Post Apocalyptic/pointer.alp");
    }
    if (currSkin == 7) {
        sprintf(pointer_file[0], "skins/Sci-Fi Radio/pointer.alp");
    }
    if (currSkin == 8) {
        sprintf(pointer_file[0], "skins/Submarine Radio/pointer.alp");
    }
    if (currSkin == 9) {
        sprintf(pointer_file[0], "skins/Walters Radio/pointer.alp");
    }
    if (currSkin == 0) {
        sprintf(pointer_file[0], "skins/50s Radio/pointer.alp");
    }
    AlphaLoad(pointer_file[0], pointers, 2);
    AlphaSendToVRAM(pointers);

    pointercount = 0;
    if (COVERMOUNT_DEMO == 0) {
        DirectoryRead(&skindir, "skins");
        pointercount = DirectoryCount(&skindir);
        for (i = 0; i < pointercount; i++) {
            DirectoryItem(&skindir, i, str);
            sprintf(pointer_file[i + 1], "skins/%s/pointer.alp", str);
            AlphaLoad(pointer_file[i + 1], &pointers[i + 1], 2);
            AlphaSendToVRAM(&pointers[i + 1]);
        }
    }

    orig_pointer_posx = pointer.posx;
    orig_pointer_posy = pointer.posy;

    update_pointer_pos(jumpto->x + (jumpto->w / 2), jumpto->y + (jumpto->h / 2));
    gamemode = pointer_config_loop;
}
