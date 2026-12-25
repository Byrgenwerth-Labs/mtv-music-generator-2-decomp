// cconfig.c -- the screen on which the player chooses which controller button does what, and saving that choice to the
// memory card. A button is stored as the number of its picture: 1 direction pad, 2 and 3 the sticks, 4 to 7 square,
// circle, triangle and cross, 8 and 9 L3 and R3, 10 to 13 the shoulder buttons, 14 start, 15 select.

#include "common.h"

MENU *confmenu = NULL;
int wait_a_frame = 0;
GLOW_POS glow_pos[] = {
    { 0, 0 },
    { 27, 14 },
    { 60, 30 },
    { 124, 30 },
    { 149, 19 },
    { 186, 19 },
    { 168, 11 },
    { 168, 27 },
    { 60, 30 },
    { 124, 30 },
    { 26, 2 },
    { 26, 2 },
    { 156, 2 },
    { 156, 2 },
    { 123, 19 },
    { 83, 19 }
};
GRID_POS grid_pos[] = {
    { -13, 76, 0, 0 },
    { 82, 76, 0, 0 },
    { -13, 76, 0, 0 },
    { 114, 76, 0, 0 },
    { 212, 76, 0, 0 },
    { 244, 76, 0, 0 },
    { -13, 146, 0, 0 },
    { -13, 90, 0, 0 },
    { -13, 104, 0, 0 },
    { -13, 118, 0, 0 },
    { -13, 132, 0, 0 }
};
char memory_card_present = 0;
char reset = 0;
int default_configuration;
ALPHAINFO buttons[16];
CONTROLER_CONFIG controler_conf;
CELL *pointer_cell;
CELL *scroll_cell;
CELL *action_cell;
CELL *menu_cell;
CELL *accept_cell;
CELL *cancel_cell;
CELL *delete_cell;
CELL *play_cell;
CELL *selection_cell;
CELL *hotkey_cell;
CONTROLER_CONFIG new_conf;
char btn_used[16];
ALPHAINFO controler;
ALPHAINFO analog;
ALPHAINFO analogclick;
ALPHAINFO dpad;
ALPHAINFO select;
ALPHAINFO should;
ALPHAINFO start;
ALPHAINFO symbol;
int conf_posx;
int conf_posy;
float value;
int Glow;
int CONTROLER_X;
int CONTROLER_Y;

/*
================
add_hint

Copies the name of the function that is on a shortcut button into buffer. Nothing is copied if the button
has none.
================
*/
void add_hint(int shortcut_key, char *buffer)
{
    if (get_shortcut(shortcut_key) == -1) {
        return;
    }
    switch (get_shortcut(shortcut_key)) {
    case 0:
        strcpy(buffer, Translate(146));
        break;
    case 1:
        strcpy(buffer, Translate(147));
        break;
    case 2:
        strcpy(buffer, Translate(148));
        break;
    case 3:
        strcpy(buffer, Translate(149));
        break;
    case 4:
        strcpy(buffer, Translate(150));
        break;
    case 5:
        strcpy(buffer, Translate(72));
        break;
    case 6:
        strcpy(buffer, Translate(73));
        break;
    case 7:
        strcpy(buffer, Translate(71));
        break;
    case 8:
        strcpy(buffer, Translate(154));
        break;
    case 9:
        strcpy(buffer, Translate(155));
        break;
    case 10:
        strcpy(buffer, Translate(132));
        break;
    case 11:
        strcpy(buffer, Translate(133));
        break;
    case 12:
        strcpy(buffer, Translate(134));
        break;
    case 13:
        strcpy(buffer, Translate(317));
        break;
    case 14:
        strcpy(buffer, Translate(129));
        break;
    case 15:
        strcpy(buffer, Translate(130));
        break;
    case 16:
        strcpy(buffer, Translate(131));
        break;
    case 17:
        strcpy(buffer, Translate(28));
        break;
    case 18:
        strcpy(buffer, Translate(29));
        break;
    case 19:
        strcpy(buffer, Translate(30));
        break;
    case 20:
        strcpy(buffer, Translate(33));
        break;
    case 21:
        strcpy(buffer, Translate(158));
        break;
    case 22:
        strcpy(buffer, Translate(161));
        break;
    case 23:
        strcpy(buffer, Translate(162));
        break;
    case 24:
        strcpy(buffer, Translate(123));
        break;
    case 25:
        strcpy(buffer, Translate(313));
        break;
    case 26:
        strcpy(buffer, Translate(132));
        break;
    case 27:
        strcpy(buffer, Translate(133));
        break;
    case 28:
        strcpy(buffer, Translate(134));
        break;
    case 29:
        strcpy(buffer, Translate(160));
        break;
    case 30:
        strcpy(buffer, Translate(318));
        break;
    case 31:
        strcpy(buffer, Translate(159));
        break;
    case 32:
        strcpy(buffer, Translate(70));
        break;
    case 33:
        strcpy(buffer, Translate(136));
        break;
    case 34:
        strcpy(buffer, Translate(137));
        break;
    case 35:
        strcpy(buffer, Translate(138));
        break;
    case 36:
        strcpy(buffer, Translate(316));
        break;
    case 37:
        strcpy(buffer, Translate(305));
        break;
    case 38:
        strcpy(buffer, Translate(75));
        break;
    case 39:
        strcpy(buffer, Translate(77));
        break;
    case 40:
        strcpy(buffer, Translate(79));
        break;
    case 41:
        strcpy(buffer, Translate(139));
        break;
    case 42:
        strcpy(buffer, Translate(140));
        break;
    case 43:
        strcpy(buffer, Translate(141));
        break;
    case 44:
        strcpy(buffer, Translate(315));
        break;
    case 45:
        strcpy(buffer, Translate(306));
        break;
    case 46:
        strcpy(buffer, Translate(164));
        break;
    case 47:
        strcpy(buffer, Translate(304));
        break;
    case 48:
        strcpy(buffer, Translate(314));
        break;
    case 49:
        strcpy(buffer, Translate(163));
        break;
    case 50:
        strcpy(buffer, Translate(303));
        break;
    default:
        strcpy(buffer, "?");
        break;
    }
}

/*
================
Set_conf_Focus

Gives the screen's menu the focus again after a message.
================
*/
void Set_conf_Focus(void)
{
    confmenu->focus = 1;
}

/*
================
Apply_changes

Takes the new choice into use, unless two functions are on the same button.
================
*/
void Apply_changes(void)
{
    CELL *cell = pointer_cell;
    CELL *cell_comp;
    char duplicates_found = 0;

    while (cell) {
        cell_comp = cell->nextcell;
        while (cell_comp) {
            if (cell->dataptr2 == cell_comp->dataptr2) {
                duplicates_found = 1;
                break;
            }
            cell_comp = cell_comp->nextcell;
        }
        cell = cell->nextcell;
    }

    if (duplicates_found) {
        show_message(Translate(266), 1, 0, -1, -1, NULL, Set_conf_Focus);
        confmenu->focus = 0;
        return;
    }
    memcpy(&controler_conf, &new_conf, sizeof(controler_conf));
}

/*
================
Draw_The_Buttons

Draws every function's label with the picture of its button.
================
*/
void Draw_The_Buttons(void)
{
    CELL *cell;
    int idx;

    cell = pointer_cell;

    while (cell) {
        idx = (int) cell->dataptr2;

        FontColour(&mainfont, 0, 0, 0);
        pad_icons(cell->x, cell->y, cell->w);
        FontCentre(&mainfont, cell->dataptr1, cell->x + 2, cell->x + cell->w, cell->y - 2, 260, 1.0f, 0);
        FontColour(&mainfont, 128, 128, 128);
        TransTexturedSpriteAlpha(&buttons[idx], (cell->x + cell->w + 7) << 4, (cell->y + 1) << 4,
                buttons[idx].origw << 4, buttons[idx].origh << 4, 128, 128, 128, 0, 0, buttons[idx].origw << 4,
                buttons[idx].origh << 4, 200, 128);
        cell = cell->nextcell;
    }
}

/*
================
free_vram_alphas

Takes the pictures of this screen out of video memory.
================
*/
void free_vram_alphas(void)
{
    AlphaFreeVRAM(&controler);
    AlphaFreeVRAM(&analog);
    AlphaFreeVRAM(&analogclick);
    AlphaFreeVRAM(&dpad);
    AlphaFreeVRAM(&select);
    AlphaFreeVRAM(&should);
    AlphaFreeVRAM(&start);
    AlphaFreeVRAM(&symbol);
    AlphaFreeVRAM(&buttons[1]);
    AlphaFreeVRAM(&buttons[2]);
    AlphaFreeVRAM(&buttons[3]);
    AlphaFreeVRAM(&buttons[4]);
    AlphaFreeVRAM(&buttons[5]);
    AlphaFreeVRAM(&buttons[6]);
    AlphaFreeVRAM(&buttons[7]);
    AlphaFreeVRAM(&buttons[14]);
    AlphaFreeVRAM(&buttons[15]);
    AlphaFreeVRAM(&buttons[10]);
    AlphaFreeVRAM(&buttons[11]);
    AlphaFreeVRAM(&buttons[8]);
    AlphaFreeVRAM(&buttons[12]);
    AlphaFreeVRAM(&buttons[13]);
    AlphaFreeVRAM(&buttons[9]);
}

/*
================
update_menu

Shows the buttons of the configuration in use on the screen's cells.
================
*/
void update_menu(void)
{
    pointer_cell->dataptr2 = (void *) controler_conf.pointer;
    scroll_cell->dataptr2 = (void *) controler_conf.scroll;
    action_cell->dataptr2 = (void *) controler_conf.action;
    menu_cell->dataptr2 = (void *) controler_conf.menu;
    accept_cell->dataptr2 = (void *) controler_conf.accept;
    cancel_cell->dataptr2 = (void *) controler_conf.cancel;
    delete_cell->dataptr2 = (void *) controler_conf.delete;
    play_cell->dataptr2 = (void *) controler_conf.playsong;
    selection_cell->dataptr2 = (void *) controler_conf.area_select;
}

/*
================
what_is_cancel

Returns the button that cancels.
================
*/
int what_is_cancel(void)
{
    return controler_conf.cancel;
}

/*
================
what_is_action

Returns the button that does the action.
================
*/
int what_is_action(void)
{
    return controler_conf.action;
}

/*
================
apply_default_conf

Sets the configuration in use and the one being edited to the default buttons.
================
*/
void apply_default_conf(void)
{
    int i;

    controler_conf.pointer = 2;
    controler_conf.scroll = 1;
    controler_conf.action = 7;
    controler_conf.menu = 5;
    controler_conf.accept = 9;
    controler_conf.cancel = 6;
    controler_conf.delete = 4;
    controler_conf.playsong = 14;
    controler_conf.area_select = 15;
    controler_conf.hot_keys = 10;

    for (i = 0; i < 16; i++) {
        btn_used[i] = 0;
    }
    btn_used[2] = 1;
    btn_used[1] = 1;
    btn_used[7] = 1;
    btn_used[5] = 1;
    btn_used[9] = 1;
    btn_used[6] = 1;
    btn_used[4] = 1;
    btn_used[14] = 1;
    btn_used[15] = 1;
    btn_used[10] = 1;
    btn_used[11] = 1;
    btn_used[12] = 1;
    btn_used[13] = 1;

    reset = 1;
    new_conf.pointer = controler_conf.pointer;
    new_conf.scroll = controler_conf.scroll;
    new_conf.action = controler_conf.action;
    new_conf.menu = controler_conf.menu;
    new_conf.accept = controler_conf.accept;
    new_conf.cancel = controler_conf.cancel;
    new_conf.delete = controler_conf.delete;
    new_conf.playsong = controler_conf.playsong;
    new_conf.area_select = controler_conf.area_select;
    new_conf.hot_keys = controler_conf.hot_keys;
}

/*
================
reset_to_default_conf

Goes back to the default buttons and shows them.
================
*/
void reset_to_default_conf(void)
{
    apply_default_conf();
    update_menu();
}

/*
================
Draw_the_controler

Draws the picture of the controller in the middle of the track area.
================
*/
void Draw_the_controler(void)
{
    CONTROLER_X = TRACK_LEFT + (TRACK_WIDTH / 2 - controler.origw / 2);
    CONTROLER_Y = TRACK_TOP + vitems[80].h;

    AlphaSendToVRAM(&controler);
    TransTexturedSprite(&controler, CONTROLER_X << 4, CONTROLER_Y << 4, controler.origw << 4, controler.origh << 4,
            128, 128, 128, 0, 0, controler.origw << 4, controler.origh << 4, 200);
    AlphaFreeVRAM(&controler);
}

/*
================
Show_Lanalog_glow

Lights up the left stick on the picture.
================
*/
void Show_Lanalog_glow(void)
{
    TransTexturedSpriteAlpha(&analog, (CONTROLER_X + glow_pos[2].x) << 4, (CONTROLER_Y + glow_pos[2].y) << 4,
            (analog.origw / 2) << 4, (analog.origh / 2) << 4, (unsigned char) Glow, 0, 0, 0, 0, analog.origw << 4,
            analog.origh << 4, 200, Glow);
}

/*
================
Show_Ranalog_glow

Lights up the right stick on the picture.
================
*/
void Show_Ranalog_glow(void)
{
    TransTexturedSpriteAlpha(&analog, (CONTROLER_X + glow_pos[3].x) << 4, (CONTROLER_Y + glow_pos[3].y) << 4,
            (analog.origw / 2) << 4, (analog.origh / 2) << 4, (unsigned char) Glow, 0, 0, 0, 0, analog.origw << 4,
            analog.origh << 4, 200, Glow);
}

/*
================
Show_Ranalogclick_glow

Lights up the right stick's click (R3).
================
*/
void Show_Ranalogclick_glow(void)
{
    TransTexturedSpriteAlpha(&analogclick, (CONTROLER_X + glow_pos[9].x) << 4, (CONTROLER_Y + glow_pos[9].y) << 4,
            (analogclick.origw / 2) << 4, (analogclick.origh / 2) << 4, (unsigned char) Glow, 0, 0, 0, 0,
            analogclick.origw << 4, analogclick.origh << 4, 200, Glow);
}

/*
================
Show_Lanalogclick_glow

Lights up the left stick's click (L3).
================
*/
void Show_Lanalogclick_glow(void)
{
    TransTexturedSpriteAlpha(&analogclick, (CONTROLER_X + glow_pos[8].x) << 4, (CONTROLER_Y + glow_pos[8].y) << 4,
            (analogclick.origw / 2) << 4, (analogclick.origh / 2) << 4, (unsigned char) Glow, 0, 0, 0, 0,
            analogclick.origw << 4, analogclick.origh << 4, 200, Glow);
}

/*
================
Show_dpad_glow

Lights up the direction pad.
================
*/
void Show_dpad_glow(void)
{
    TransTexturedSpriteAlpha(&dpad, (CONTROLER_X + glow_pos[1].x) << 4, (CONTROLER_Y + glow_pos[1].y) << 4,
            (dpad.origw / 2) << 4, (dpad.origh / 2) << 4, (unsigned char) Glow, 0, 0, 0, 0, dpad.origw << 4,
            dpad.origh << 4, 200, Glow);
}

/*
================
Show_select_glow

Lights up the select button.
================
*/
void Show_select_glow(void)
{
    TransTexturedSpriteAlpha(&select, (CONTROLER_X + glow_pos[15].x) << 4, (CONTROLER_Y + glow_pos[15].y) << 4,
            (select.origw / 2) << 4, (select.origh / 2) << 4, (unsigned char) Glow, 0, 0, 0, 0, select.origw << 4,
            select.origh << 4, 200, Glow);
}

/*
================
Show_start_glow

Lights up the start button.
================
*/
void Show_start_glow(void)
{
    TransTexturedSpriteAlpha(&start, (CONTROLER_X + glow_pos[14].x) << 4, (CONTROLER_Y + glow_pos[14].y) << 4,
            (start.origw / 2) << 4, (start.origh / 2) << 4, (unsigned char) Glow, 0, 0, 0, 0, start.origw << 4,
            start.origh << 4, 200, Glow);
}

/*
================
Show_Lshould_glow

Lights up the left shoulder buttons.
================
*/
void Show_Lshould_glow(void)
{
    TransTexturedSpriteAlpha(&should, (CONTROLER_X + glow_pos[10].x) << 4, (CONTROLER_Y + glow_pos[10].y) << 4,
            should.origw << 4, should.origh << 4, (unsigned char) Glow, 0, 0, 0, 0, should.origw << 4,
            should.origh << 4, 200, Glow);
}

/*
================
Show_Rshould_glow

Lights up the right shoulder buttons.
================
*/
void Show_Rshould_glow(void)
{
    TransTexturedSpriteAlpha(&should, (CONTROLER_X + glow_pos[12].x) << 4, (CONTROLER_Y + glow_pos[12].y) << 4,
            should.origw << 4, should.origh << 4, (unsigned char) Glow, 0, 0, 0, 0, should.origw << 4,
            should.origh << 4, 200, Glow);
}

/*
================
Show_cross_glow

Lights up the cross button.
================
*/
void Show_cross_glow(void)
{
    TransTexturedSpriteAlpha(&symbol, (CONTROLER_X + glow_pos[7].x) << 4, (CONTROLER_Y + glow_pos[7].y) << 4,
            (symbol.origw / 2) << 4, (symbol.origh / 2) << 4, (unsigned char) Glow, 0, 0, 0, 0, symbol.origw << 4,
            symbol.origh << 4, 200, Glow);
}

/*
================
Show_triangle_glow

Lights up the triangle button.
================
*/
void Show_triangle_glow(void)
{
    TransTexturedSpriteAlpha(&symbol, (CONTROLER_X + glow_pos[6].x) << 4, (CONTROLER_Y + glow_pos[6].y) << 4,
            (symbol.origw / 2) << 4, (symbol.origh / 2) << 4, (unsigned char) Glow, 0, 0, 0, 0, symbol.origw << 4,
            symbol.origh << 4, 200, Glow);
}

/*
================
Show_square_glow

Lights up the square button.
================
*/
void Show_square_glow(void)
{
    TransTexturedSpriteAlpha(&symbol, (CONTROLER_X + glow_pos[4].x) << 4, (CONTROLER_Y + glow_pos[4].y) << 4,
            (symbol.origw / 2) << 4, (symbol.origh / 2) << 4, (unsigned char) Glow, 0, 0, 0, 0, symbol.origw << 4,
            symbol.origh << 4, 200, Glow);
}

/*
================
Show_circle_glow

Lights up the circle button.
================
*/
void Show_circle_glow(void)
{
    TransTexturedSpriteAlpha(&symbol, (CONTROLER_X + glow_pos[5].x) << 4, (CONTROLER_Y + glow_pos[5].y) << 4,
            (symbol.origw / 2) << 4, (symbol.origh / 2) << 4, (unsigned char) Glow, 0, 0, 0, 0, symbol.origw << 4,
            symbol.origh << 4, 200, Glow);
}

/*
================
Get_Free_Button

Returns the first button from start to finish that no function uses, or -1.
================
*/
int Get_Free_Button(int start, int finish)
{
    int i;

    for (i = start; i <= finish; i++) {
        if (!btn_used[i]) {
            return i;
        }
    }
    return -1;
}

/*
================
set_pointer

Moves the pointer's control to the next of the direction pad and the two sticks.
================
*/
void set_pointer(MENU *menu)
{
    int free_btn;

    btn_used[new_conf.pointer] = 0;

    switch ((int) menu->Present_cell->dataptr2) {
    case 1:
        menu->Present_cell->dataptr2 = (void *) 2;
        break;
    case 2:
        menu->Present_cell->dataptr2 = (void *) 3;
        break;
    case 3:
        menu->Present_cell->dataptr2 = (void *) 1;
        break;
    }
    if (btn_used[(int) menu->Present_cell->dataptr2] == 1) {
        // BUG: free_btn is never used, so a button that another function has stays chosen
        free_btn = Get_Free_Button(1, 3);
    }
    new_conf.pointer = (int) menu->Present_cell->dataptr2;
    btn_used[(int) menu->Present_cell->dataptr2] = 1;
}

/*
================
set_scroll

Moves scrolling to the next of the direction pad and the two sticks.
================
*/
void set_scroll(MENU *menu)
{
    int free_btn;

    btn_used[new_conf.scroll] = 0;

    switch ((int) menu->Present_cell->dataptr2) {
    case 1:
        menu->Present_cell->dataptr2 = (void *) 2;
        break;
    case 2:
        menu->Present_cell->dataptr2 = (void *) 3;
        break;
    case 3:
        menu->Present_cell->dataptr2 = (void *) 1;
        break;
    }
    if (btn_used[(int) menu->Present_cell->dataptr2] == 1) {
        // BUG: free_btn is never used, so a button that another function has stays chosen
        free_btn = Get_Free_Button(1, 3);
    }
    new_conf.scroll = (int) menu->Present_cell->dataptr2;
    btn_used[(int) menu->Present_cell->dataptr2] = 1;
}

/*
================
set_action

Moves the action function to the next of the buttons 4 to 9.
================
*/
void set_action(MENU *menu)
{
    int free_btn;

    btn_used[new_conf.action] = 0;

    switch ((int) menu->Present_cell->dataptr2) {
    case 4:
        menu->Present_cell->dataptr2 = (void *) 9;
        break;
    case 5:
        menu->Present_cell->dataptr2 = (void *) 4;
        break;
    case 6:
        menu->Present_cell->dataptr2 = (void *) 5;
        break;
    case 7:
        menu->Present_cell->dataptr2 = (void *) 6;
        break;
    case 8:
        menu->Present_cell->dataptr2 = (void *) 7;
        break;
    case 9:
        menu->Present_cell->dataptr2 = (void *) 8;
        break;
    }
    if (btn_used[(int) menu->Present_cell->dataptr2] == 1) {
        // BUG: free_btn is never used, so a button that another function has stays chosen
        free_btn = Get_Free_Button(4, 9);
    }
    new_conf.action = (int) menu->Present_cell->dataptr2;
    btn_used[(int) menu->Present_cell->dataptr2] = 1;
}

/*
================
set_options

Moves the menu function to the next of the buttons 4 to 9.
================
*/
void set_options(MENU *menu)
{
    int free_btn;

    btn_used[new_conf.menu] = 0;

    switch ((int) menu->Present_cell->dataptr2) {
    case 4:
        menu->Present_cell->dataptr2 = (void *) 9;
        break;
    case 5:
        menu->Present_cell->dataptr2 = (void *) 4;
        break;
    case 6:
        menu->Present_cell->dataptr2 = (void *) 5;
        break;
    case 7:
        menu->Present_cell->dataptr2 = (void *) 6;
        break;
    case 8:
        menu->Present_cell->dataptr2 = (void *) 7;
        break;
    case 9:
        menu->Present_cell->dataptr2 = (void *) 8;
        break;
    }
    if (btn_used[(int) menu->Present_cell->dataptr2] == 1) {
        // BUG: free_btn is never used, so a button that another function has stays chosen
        free_btn = Get_Free_Button(4, 9);
    }
    new_conf.menu = (int) menu->Present_cell->dataptr2;
    btn_used[(int) menu->Present_cell->dataptr2] = 1;
}

/*
================
set_accept

Moves the accept function to the next of the buttons 4 to 9.
================
*/
void set_accept(MENU *menu)
{
    int free_btn;

    btn_used[new_conf.accept] = 0;

    switch ((int) menu->Present_cell->dataptr2) {
    case 4:
        menu->Present_cell->dataptr2 = (void *) 9;
        break;
    case 5:
        menu->Present_cell->dataptr2 = (void *) 4;
        break;
    case 6:
        menu->Present_cell->dataptr2 = (void *) 5;
        break;
    case 7:
        menu->Present_cell->dataptr2 = (void *) 6;
        break;
    case 8:
        menu->Present_cell->dataptr2 = (void *) 7;
        break;
    case 9:
        menu->Present_cell->dataptr2 = (void *) 8;
        break;
    }
    if (btn_used[(int) menu->Present_cell->dataptr2] == 1) {
        // BUG: free_btn is never used, so a button that another function has stays chosen
        free_btn = Get_Free_Button(4, 9);
    }
    new_conf.accept = (int) menu->Present_cell->dataptr2;
    btn_used[(int) menu->Present_cell->dataptr2] = 1;
}

/*
================
set_cancel

Moves the cancel function to the next of the buttons 4 to 9.
================
*/
void set_cancel(MENU *menu)
{
    int free_btn;

    btn_used[new_conf.cancel] = 0;

    switch ((int) menu->Present_cell->dataptr2) {
    case 4:
        menu->Present_cell->dataptr2 = (void *) 9;
        break;
    case 5:
        menu->Present_cell->dataptr2 = (void *) 4;
        break;
    case 6:
        menu->Present_cell->dataptr2 = (void *) 5;
        break;
    case 7:
        menu->Present_cell->dataptr2 = (void *) 6;
        break;
    case 8:
        menu->Present_cell->dataptr2 = (void *) 7;
        break;
    case 9:
        menu->Present_cell->dataptr2 = (void *) 8;
        break;
    }
    if (btn_used[(int) menu->Present_cell->dataptr2] == 1) {
        // BUG: free_btn is never used, so a button that another function has stays chosen
        free_btn = Get_Free_Button(4, 9);
    }
    new_conf.cancel = (int) menu->Present_cell->dataptr2;
    btn_used[(int) menu->Present_cell->dataptr2] = 1;
}

/*
================
set_delete

Moves the delete function to the next of the buttons 4 to 9.
================
*/
void set_delete(MENU *menu)
{
    int free_btn;

    btn_used[new_conf.delete] = 0;

    switch ((int) menu->Present_cell->dataptr2) {
    case 4:
        menu->Present_cell->dataptr2 = (void *) 9;
        break;
    case 5:
        menu->Present_cell->dataptr2 = (void *) 4;
        break;
    case 6:
        menu->Present_cell->dataptr2 = (void *) 5;
        break;
    case 7:
        menu->Present_cell->dataptr2 = (void *) 6;
        break;
    case 8:
        menu->Present_cell->dataptr2 = (void *) 7;
        break;
    case 9:
        menu->Present_cell->dataptr2 = (void *) 8;
        break;
    }
    if (btn_used[(int) menu->Present_cell->dataptr2] == 1) {
        // BUG: free_btn is never used, so a button that another function has stays chosen
        free_btn = Get_Free_Button(4, 9);
    }
    new_conf.delete = (int) menu->Present_cell->dataptr2;
    btn_used[(int) menu->Present_cell->dataptr2] = 1;
}

/*
================
set_play

The play button can't be changed.
================
*/
void set_play(void)
{
}

/*
================
set_area

The area select button can't be changed.
================
*/
void set_area(void)
{
}

/*
================
shortcut

Moves a function to the next of the four shoulder buttons.
================
*/
void shortcut(MENU *menu)
{
    switch ((int) menu->Present_cell->dataptr2) {
    case 10:
        menu->Present_cell->dataptr2 = (void *) 11;
        break;
    case 11:
        menu->Present_cell->dataptr2 = (void *) 12;
        break;
    case 12:
        menu->Present_cell->dataptr2 = (void *) 13;
        break;
    case 13:
        menu->Present_cell->dataptr2 = (void *) 10;
        break;
    }
}

/*
================
Draw_config_Header

Draws the title bar of the screen.
================
*/
void Draw_config_Header(void)
{
    RectPacketShaded((TRACK_LEFT + 2) << 4, (TRACK_TOP - 12) << 4, (TRACK_LEFT + TRACK_WIDTH) << 4, TRACK_TOP << 4, 20,
            0, 0, 0, 0, 0, 0, 127, 127);
    FontColour(&mainfont, 128, 128, 128);
    FontCentre(&mainfont, Translate(323), TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH, TRACK_TOP - 14, 200, 1.0f, 0);
}

/*
================
exit_and_cancel

Goes back to the options screen.
================
*/
void exit_and_cancel(void)
{
    update_pointer_pos(conf_posx, conf_posy);
    gamemode = options_loop;
    free_vram_alphas();
}

/*
================
exit_cconf_cancel

Leaves without keeping the changes, after asking if there are any.
================
*/
void exit_cconf_cancel(void)
{
    if (!memcmp(&new_conf, &controler_conf, sizeof(new_conf)) && !reset) {
        exit_and_cancel();
    } else {
        confmenu->focus = 0;
        show_message(Translate(268), 1, 1, -1, -1, Set_conf_Focus, exit_and_cancel);
    }
}

/*
================
exit_cconf_ok

Takes the new choice into use and leaves, unless two functions are on the same button.
================
*/
void exit_cconf_ok(void)
{
    CELL *cell;
    CELL *cell_comp;
    char duplicates_found;

    duplicates_found = 0;
    cell = pointer_cell;
    while (cell) {
        cell_comp = cell->nextcell;
        while (cell_comp) {
            if (cell->dataptr2 == cell_comp->dataptr2) {
                duplicates_found = 1;
                break;
            }
            cell_comp = cell_comp->nextcell;
        }
        cell = cell->nextcell;
    }

    if (duplicates_found) {
        show_message(Translate(266), 1, 0, -1, -1, NULL, Set_conf_Focus);
        confmenu->focus = 0;
        return;
    }

    memcpy(&controler_conf, &new_conf, sizeof(controler_conf));
    free_vram_alphas();

    update_pointer_pos(conf_posx, conf_posy);
    gamemode = options_loop;
}

/*
================
Draw_Button_type

Draws one function's label and button. Under the pointer, the button also lights up on the picture of the
controller.
================
*/
void Draw_Button_type(MENU *menu, CELL *cell)
{
    int idx = (int) cell->dataptr2;

    if (idx == 14 || idx == 15 || idx == 10 || idx == 11 || idx == 12 || idx == 13) {
        pad_icons_rgb(cell->x, cell->y, cell->w, 80, 80, 80);
        FontColour(&mainfont, 80, 80, 80);
    } else {
        pad_icons(cell->x, cell->y, cell->w);
        FontColour(&mainfont, 0, 0, 0);
    }

    FontCentre(&mainfont, cell->dataptr1, cell->x + 2, cell->x + cell->w, cell->y - 2, 260, 1.0f, 0);

    TransTexturedSpriteAlpha(&buttons[idx], (cell->x + cell->w + 7) << 4, (cell->y + 1) << 4, buttons[idx].origw << 4,
            buttons[idx].origh << 4, 128, 128, 128, 0, 0, buttons[idx].origw << 4, buttons[idx].origh << 4, 200, 128);

    if (cell == menu->Present_cell) {
        switch (idx) {
        case 1:
            Show_dpad_glow();
            break;
        case 2:
            Show_Lanalog_glow();
            break;
        case 3:
            Show_Ranalog_glow();
            break;
        case 4:
            Show_square_glow();
            break;
        case 5:
            Show_circle_glow();
            break;
        case 6:
            Show_triangle_glow();
            break;
        case 7:
            Show_cross_glow();
            break;
        case 8:
            Show_Lanalogclick_glow();
            break;
        case 9:
            Show_Ranalogclick_glow();
            break;
        case 14:
            Show_start_glow();
            break;
        case 15:
            Show_select_glow();
            break;
        case 10:
        case 11:
        case 12:
        case 13:
            Show_Lshould_glow();
            Show_Rshould_glow();
            break;
        }
    }
}

/*
================
Draw_iconss

Draws a button of the top row and, while the pointer is on it, sets its label as the hint.
================
*/
void Draw_iconss(MENU *menu, CELL *cell)
{
    int idx;
    char s[128];

    idx = (int) cell->dataptr2;
    TexturedSpritePacket(FontTex, cell->x << 4, cell->y << 4, vitems[idx].w << 4, vitems[idx].h << 4, 128, 128, 128,
            vitems[idx].x << 4, vitems[idx].y << 4, (vitems[idx].x + vitems[idx].w) << 4,
            (vitems[idx].y + vitems[idx].h) << 4, 150);

    if (menu->focus == 0) {
        return;
    }
    if (cell == menu->Present_cell) {
        sprintf(s, "%s", cell->dataptr1);
        strcpy(the_hint[0], s);
    }
}

/*
================
controler_config_loop

One frame of the screen.
================
*/
void controler_config_loop(void)
{
    // the lit button pulses between 64 and 128
    Glow = (int) (sin(value) * 32.0) + 96;
    value += 0.25;

    Draw_Screen();
    pad_icons(TRACK_LEFT, TRACK_TOP, TRACK_WIDTH);
    Draw_Track_Border();
    Draw_config_Header();
    Draw_the_controler();
    update_pointer();

    process_menu(confmenu, 1, &paddata);
}

/*
================
init_controler_config

Opens the screen with a menu of the nine functions and their buttons.
================
*/
void init_controler_config(void)
{
    int y;
    int lpos;
    int rpos;
    int w;
    CELL *jumpto;

    AlphaSendToVRAM(&buttons[1]);
    AlphaSendToVRAM(&buttons[2]);
    AlphaSendToVRAM(&buttons[3]);
    AlphaSendToVRAM(&buttons[4]);
    AlphaSendToVRAM(&buttons[5]);
    AlphaSendToVRAM(&buttons[6]);
    AlphaSendToVRAM(&buttons[7]);
    AlphaSendToVRAM(&buttons[14]);
    AlphaSendToVRAM(&buttons[15]);
    AlphaSendToVRAM(&buttons[10]);
    AlphaSendToVRAM(&buttons[11]);
    AlphaSendToVRAM(&buttons[8]);
    AlphaSendToVRAM(&buttons[12]);
    AlphaSendToVRAM(&buttons[13]);
    AlphaSendToVRAM(&buttons[9]);
    AlphaSendToVRAM(&analog);
    AlphaSendToVRAM(&analogclick);
    AlphaSendToVRAM(&dpad);
    AlphaSendToVRAM(&select);
    AlphaSendToVRAM(&should);
    AlphaSendToVRAM(&start);
    AlphaSendToVRAM(&symbol);

    if (confmenu) {
        menu_finish(confmenu);
    }
    confmenu = create_menu("CONTROLER CONFIGURATION", 1, 1, 1, 0, 0, Null_fnc, Null_fnc, exit_cconf_cancel,
            exit_cconf_ok, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc,
            Null_fnc, Null_fnc, Null_fnc, 0, 0, 0, 640, 0, 256, 0, 20, 20);
    jumpto = addcell(confmenu, exit_cconf_cancel, 0, 24, 12, TRACK_LEFT, TRACK_TOP, Translate(41), (void *) 45, 4,
            Draw_iconss, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(confmenu, exit_cconf_ok, 0, 24, 12, TRACK_LEFT + vitems[80].w, TRACK_TOP, Translate(40), (void *) 80, 4,
            Draw_iconss, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(confmenu, Apply_changes, 0, 24, 12, vitems[80].w * 2 + TRACK_LEFT, TRACK_TOP, Translate(324), (void *) 40,
            4, Draw_iconss, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(confmenu, reset_to_default_conf, 0, 24, 12, vitems[80].w * 3 + TRACK_LEFT, TRACK_TOP, Translate(325),
            (void *) 56, 4, Draw_iconss, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);

    w = 92;
    lpos = TRACK_WIDTH / 2 + TRACK_LEFT - 130;
    rpos = TRACK_WIDTH / 2 + TRACK_LEFT + 5;

    y = TRACK_TOP + controler.origh + vitems[80].h;
    pointer_cell = addcell(confmenu, set_pointer, 0, w, 14, lpos, y, Translate(331), (void *) controler_conf.pointer,
            4, Draw_Button_type, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    y += vitems[80].h;
    scroll_cell = addcell(confmenu, set_scroll, 0, w, 14, lpos, y, Translate(330), (void *) controler_conf.scroll, 4,
            Draw_Button_type, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    y += vitems[80].h;
    action_cell = addcell(confmenu, set_action, 0, w, 14, lpos, y, Translate(329), (void *) controler_conf.action, 4,
            Draw_Button_type, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    y += vitems[80].h;
    menu_cell = addcell(confmenu, set_options, 0, w, 14, lpos, y, Translate(328), (void *) controler_conf.menu, 4,
            Draw_Button_type, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    y += vitems[80].h;
    accept_cell = addcell(confmenu, set_accept, 0, w, 14, lpos, y, Translate(40), (void *) controler_conf.accept, 4,
            Draw_Button_type, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);

    y = TRACK_TOP + controler.origh + vitems[80].h;
    cancel_cell = addcell(confmenu, set_cancel, 0, w, 14, rpos, y, Translate(41), (void *) controler_conf.cancel, 4,
            Draw_Button_type, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    y += vitems[80].h;
    delete_cell = addcell(confmenu, set_delete, 0, w, 14, rpos, y, Translate(178), (void *) controler_conf.delete, 4,
            Draw_Button_type, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    y += vitems[80].h;
    play_cell = addcell(confmenu, set_play, 0, w, 14, rpos, y, Translate(93), (void *) controler_conf.playsong, 4,
            Draw_Button_type, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    y += vitems[80].h;
    selection_cell = addcell(confmenu, set_area, 0, w, 14, rpos, y, Translate(326),
            (void *) controler_conf.area_select, 4, Draw_Button_type, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2,
            NULL);

    reset = 0;
    memcpy(&new_conf, &controler_conf, sizeof(new_conf));
    update_menu();
    confmenu->focus = 1;

    conf_posx = (int) pointer.posx;
    conf_posy = (int) pointer.posy;

    update_pointer_pos(jumpto->x + (jumpto->w / 2), jumpto->y + (jumpto->h / 2));

    gamemode = controler_config_loop;
}

/*
================
initialise_controler_graphics

Loads the pictures of the buttons and of the controller.
================
*/
void initialise_controler_graphics(void)
{
    AlphaLoad("cconfig/dpad.alp", &buttons[1], 2);
    AlphaLoad("cconfig/joypadl.alp", &buttons[2], 2);
    AlphaLoad("cconfig/joypadr.alp", &buttons[3], 2);
    AlphaLoad("cconfig/square.alp", &buttons[4], 2);
    AlphaLoad("cconfig/circle.alp", &buttons[5], 2);
    AlphaLoad("cconfig/triangle.alp", &buttons[6], 2);
    AlphaLoad("cconfig/cross.alp", &buttons[7], 2);
    AlphaLoad("cconfig/start.alp", &buttons[14], 2);
    AlphaLoad("cconfig/select.alp", &buttons[15], 2);
    AlphaLoad("cconfig/l1.alp", &buttons[10], 2);
    AlphaLoad("cconfig/l2.alp", &buttons[11], 2);
    AlphaLoad("cconfig/l3.alp", &buttons[8], 2);
    AlphaLoad("cconfig/r1.alp", &buttons[12], 2);
    AlphaLoad("cconfig/r2.alp", &buttons[13], 2);
    AlphaLoad("cconfig/r3.alp", &buttons[9], 2);
    AlphaLoad("cconfig/control/control.alp", &controler, 2);
    AlphaLoad("cconfig/control/analog.alp", &analog, 2);
    AlphaLoad("cconfig/control/analogclick.alp", &analogclick, 2);
    AlphaLoad("cconfig/control/dpad.alp", &dpad, 2);
    AlphaLoad("cconfig/control/select.alp", &select, 2);
    AlphaLoad("cconfig/control/should.alp", &should, 2);
    AlphaLoad("cconfig/control/start.alp", &start, 2);
    AlphaLoad("cconfig/control/symbol.alp", &symbol, 2);
}

/*
================
save_config

Saves the controller configuration and the skin to the memory card in the given port. Always returns 1.
================
*/
int save_config(int port)
{
    int count;
    int i;
    sceMcIconSys icon;
    int slot = 0;
    u_short sj;
    char s[128];
    unsigned char *iconName[3] = { "music1.ico", "music1.ico", "music1.ico" };
    char the_name[32];
    char *data;

    printf("saving config to memort port %d\n", port);

    memset(the_name, 0, sizeof(the_name));
    sprintf(the_name, "MTV MG2 Configuration");

    kill_message();

    controler_conf.selected_skin = currSkin;

    SaveProgress(25);
    show_message(Translate(269), 0, 0, -1, -1, NULL, NULL);
    SaveProgress(25);

    sprintf(s, "%s%s", LICENCE, "CCONFI3");
    MC_delete_dir(port, slot, s);

    // the title on the card, two bytes a character
    memset(&icon, 0, sizeof(icon));
    strcpy((char *) &icon, "PS2D");
    sj = 0;
    for (count = 0, i = 0; i < strlen(the_name) + 1; i++, count += 2) {
        sj = ascii2sjis((unsigned char) the_name[i]);
        icon.TitleName[count + 1] = (sj & 0xFF00) >> 8;
        icon.TitleName[count] = sj;
    }

    icon.OffsLF = 14;    // the second line begins behind "MTV MG2"
    icon.TransRate = 96;

    SaveProgress(33);

    memcpy(icon.BgColor, bgcolor, sizeof(icon.BgColor));
    memcpy(icon.LightDir, lightdir, sizeof(icon.LightDir));
    memcpy(icon.LightColor, lightcol, sizeof(icon.LightColor));
    memcpy(icon.Ambient, iambient, sizeof(icon.Ambient));
    strcpy((char *) &icon.FnameView, iconName[0]);
    strcpy((char *) &icon.FnameCopy, iconName[1]);
    strcpy((char *) &icon.FnameDel, iconName[2]);

    SaveProgress(50);

    // BUG: what MC_create_directory and MC_write_file return isn't looked at, so 1 is returned when they fail, too
    MC_create_directory(port, slot, s, icon, "mcdata/music1.ico", NULL, NULL);

    sprintf(s, "%s%s/%s%s", LICENCE, "CCONFI3", LICENCE, "CCONFI3");

    // BUG: the buffer is never freed
    data = memalign(64, sizeof(controler_conf));
    memcpy(data, &controler_conf, sizeof(controler_conf));
    SaveProgress(88);

    MC_opened = 0;
    MC_written = 0;
    MC_read = 0;
    MC_write_file(port, slot, s, data, sizeof(controler_conf));

    SaveProgress(100);
    kill_message();

    BtnMenu->focus = 1;
    option_menu->focus = 1;

    return 1;
}

/*
================
print_config

Meant to print the configuration; it returns at once.
================
*/
void print_config(void)
{
    return;    // nothing below is printed

    printf("\nCONFIGURATION IS:\n\n");
    printf("auto locate %d\n", controler_conf.note_auto_locate);
    printf("time sig    %d\n", controler_conf.time_signature);
    printf("master vol  %d\n", controler_conf.master_volume);
    printf("grav power  %d\n", controler_conf.grav_power);
    printf("ptr speed   %d\n", controler_conf.pointer_speed);
    printf("grav area   %d\n", controler_conf.gravity_area);
    printf("sel pointer %d\n", controler_conf.selected_pointer);
    printf("sel skin    %d\n", controler_conf.selected_skin);
    printf("dx          %d\n", controler_conf.dx);
    printf("dy          %d\n", controler_conf.dy);
    printf("jester skin %d\n", allow_jester_skin);
    printf("\n");
}

/*
================
initialise_config

Sets the default configuration and reads the saved one from the memory card if there is any, but not when the
program runs as a cover disc demo. The time signature always starts at 4.
================
*/
void initialise_config(void)
{
    char s[128];
    char *data;
    int i;
    int size;
    int port;
    int slot;

    controler_conf.note_auto_locate = 1;
    controler_conf.time_signature = 4;
    controler_conf.master_volume = 100;
    controler_conf.grav_power = 50;
    controler_conf.pointer_speed = 45;
    controler_conf.gravity_area = 70;
    controler_conf.selected_pointer = 0;
    controler_conf.selected_skin = 5;
    apply_default_conf();
    print_config();

    video_maths = 0;
    allow_jester_skin = 0;
    default_configuration = 1;

    if (COVERMOUNT_DEMO == 0) {
        MC_opened = 0;
        MC_written = 0;
        MC_read = 0;
        port = 0;
        slot = 0;

        // the first port with a card
        memory_card_present = 1;
        while (!MC_Check_memory_Card(port, slot)) {
            port++;
            if (port >= 2) {
                memory_card_present = 0;
                break;
            }
        }

        if (memory_card_present == 1) {
            sprintf(s, "%s%s/%s%s", LICENCE, "CCONFI3", LICENCE, "CCONFI3");
            data = MC_read_file(port, slot, s, &size);
            if (data) {
                if (size > 0) {
                    memcpy(&controler_conf, data, sizeof(controler_conf));
                    for (i = 0; i < 16; i++) {
                        btn_used[i] = 0;
                    }
                    btn_used[controler_conf.pointer] = 1;
                    btn_used[controler_conf.scroll] = 1;
                    btn_used[controler_conf.action] = 1;
                    btn_used[controler_conf.menu] = 1;
                    btn_used[controler_conf.accept] = 1;
                    btn_used[controler_conf.cancel] = 1;
                    btn_used[controler_conf.delete] = 1;
                    btn_used[controler_conf.playsong] = 1;
                    btn_used[controler_conf.area_select] = 1;
                    btn_used[10] = 1;
                    btn_used[11] = 1;
                    btn_used[12] = 1;
                    btn_used[13] = 1;
                    print_config();
                    default_configuration = 0;
                }
                free(data);
            }
        }
    }

    controler_conf.time_signature = 4;
    if (controler_conf.selected_skin == 3) {
        allow_jester_skin = 1;
    }
    SS_set_master_volume(controler_conf.master_volume);
}
