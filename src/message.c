// message.c -- the message box with its OK and cancel buttons

#include "common.h"

MENU *mssg_menu = NULL;
MESSAGE message;
int message_tx;
int message_ty;
int message_tw;
int message_th;
int xto;
int fadevalue;
int showbtn;
int overlay1x;
int overlay1y;
int overlay2x;
int overlay2y;
int okx;
int oky;
int cancx;
int cancy;
int tr;
int tg;
int tb;
int message_posx;
int message_posy;

/*
================
kill_message

Takes the message down, clears the buttons that closed it and gives the focus back to the menu of the screen.
================
*/
void kill_message(void)
{
    memset(message.text, 0, sizeof(message.text));
    message.message_up = 0;
    message.okbtn = 0;
    message.cancbtn = 0;

    paddata.OFFPADRup = 0;
    paddata.OFFPADRright = 0;
    paddata.OFFJOYRb = 0;

    the_hint[0][0] = '\0';

    if (gamemode == memcard_loop) {
        if (mem_card) {
            mem_card->focus = 1;
        }
        if (currdir) {
            currdir->focus = 1;
        }
        return;
    }
    if (gamemode == riff_loop) {
        if (riffmenu) {
            riffmenu->focus = 1;
        }
        return;
    }
    if (BtnMenu) {
        BtnMenu->focus = 1;
    }
}

/*
================
mess_ok

The OK button: takes the message down, puts the pointer back and runs ok_action.
================
*/
void mess_ok(void)
{
    if (message.okbtn) {
        kill_message();
        SoundFXPlay(16);

        update_pointer_pos(message_posx, message_posy);
        if (message.ok_action) {
            message.ok_action();
        }
    }
}

/*
================
mess_canc

The cancel button: takes the message down, puts the pointer back and runs cancel_action. In a message with only an
OK button it does what OK does.
================
*/
void mess_canc(void)
{
    if (message.cancbtn) {
        kill_message();
        SoundFXPlay(17);

        update_pointer_pos(message_posx, message_posy);
        if (message.cancel_action) {
            message.cancel_action();
        }
        return;
    }

    if (message.cancbtn == 0 && message.okbtn) {
        mess_ok();
    }
}

/*
================
Draw_mess_Btns

Draws a button of the message box, if the skin has them drawn, and sets the hint while the pointer is on it.
================
*/
void Draw_mess_Btns(MENU *menu, CELL *cell)
{
    int idx;

    if (cell && showbtn) {
        idx = (int) cell->dataptr1;
        TexturedSpritePacket(FontTex, cell->x << 4, cell->y << 4, vitems[idx].w << 4, vitems[idx].h << 4, 128, 128,
                128, vitems[idx].x << 4, vitems[idx].y << 4, (vitems[idx].x + vitems[idx].w) << 4,
                (vitems[idx].y + vitems[idx].h) << 4, 17300);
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

    if (message.okbtn && message.cancbtn) {
        if (cell->action == mess_ok) {
            strcpy(the_hint[0], Translate(194));
        }
        if (cell->action == mess_canc) {
            strcpy(the_hint[0], Translate(195));
        }
        return;
    }

    if (cell->action == mess_ok) {
        strcpy(the_hint[0], Translate(40));
    }
    if (cell->action == mess_canc) {
        strcpy(the_hint[0], Translate(41));
    }
}

/*
================
create_message_menu

Makes the menu with the buttons the message has.
================
*/
void create_message_menu(void)
{
    if (mssg_menu) {
        menu_finish(mssg_menu);
    }
    mssg_menu = create_menu("mssg menu", 1, 1, 1, 0, 0, Null_fnc, Null_fnc, mess_canc, mess_ok, Null_fnc, Null_fnc,
            Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, 0, 0,
            0, 640, 0, 200, 0, 0, 0);

    mssg_menu->min_mvy = 0;
    mssg_menu->max_mvy = 0;
    mssg_menu->min_mvx = 0;
    mssg_menu->max_mvx = 0;

    if (message.okbtn) {
        addcell(mssg_menu, mess_ok, 0, 24, 12, okx, oky, (void *) 82, NULL, 4, Draw_mess_Btns, NULL, NULL, NULL, NULL,
                128, 128, 128, 1, 0, 2, NULL);
    }
    if (message.cancbtn) {
        addcell(mssg_menu, mess_canc, 0, 24, 12, cancx, cancy, (void *) 46, NULL, 4, Draw_mess_Btns, NULL, NULL, NULL,
                NULL, 128, 128, 128, 1, 0, 2, NULL);
    }
}

/*
================
get_message_position

Gives the place of the message box: the middle of the top of the screen, or the right edge with skin 5.
================
*/
void get_message_position(int *x, int *y)
{
    *x = 320 - messpop.origw / 2;
    *y = 100 - messpop.origh / 2;
    if (currSkin == 5) {
        *x = 640 - messpop.origw;
    }
}

/*
================
show_message

Shows a message box with the given buttons. The first call sets it up and takes the focus from the other menus;
every later call draws one frame of it. Returns 1 once the box is in place and the screen behind it is dark.
dx and dy are not used.
================
*/
int show_message(char *text, char okbtn, char cancbtn, int dx, int dy, void *cancel_action, void *ok_action)
{
    int zval;
    int fade_done;

    if (message.message_up == 0) {
        message_posx = (int) pointer.posx;
        message_posy = (int) pointer.posy;

        message.cancel_action = cancel_action;
        message.ok_action = ok_action;
        message.display_fn = NULL;
        message.message_up = 1;
        message.okbtn = okbtn;
        message.cancbtn = cancbtn;

        memset(message.text, 0, sizeof(message.text));
        // a text that ends in a letter or digit gets a full stop
        if (isalnum(text[strlen(text) - 1])) {
            sprintf(message.text, "%s.", text);
        } else {
            strcpy(message.text, text);
        }

        get_message_position(&message.x, &message.y);

        overlay1x = 0;
        overlay1y = 0;
        overlay2x = 0;
        overlay2y = 0;
        message_tx = 0;
        message_ty = 0;
        message_tw = 320;
        message_th = 80;
        tr = 128;
        tg = 128;
        tb = 128;

        // the places of the buttons and, for every skin, of the overlay with the buttons and of the text
        okx = message.x;
        oky = message.y + messpop.origh;
        cancx = message.x + 24;
        cancy = message.y + messpop.origh;

        showbtn = 1;

        if (currSkin == 3) {
            overlay1x = 150;
            overlay1y = 115;
            overlay2x = 150;
            overlay2y = 115;
            message_tx = 68;
            message_ty = 35;
            message_tw = 300;
            message_th = 80;
            tr = 0;
            tg = 0;
            tb = 0;
            showbtn = 0;

            okx = message.x + 205;
            oky = message.y + 128;
            if (message.okbtn && message.cancbtn) {
                okx = message.x + 230;
                oky = message.y + 128;
                cancx = message.x + 178;
                cancy = message.y + 128;
            }
        }

        if (currSkin == 4) {
            overlay1x = 9;
            overlay1y = 45;
            overlay2x = 9;
            overlay2y = 45;
            message_tx = 68;
            message_ty = 22;
            message_tw = 300;
            message_th = 80;
            tr = 128;
            tg = 128;
            tb = 128;
            showbtn = 0;

            okx = message.x + 15;
            oky = message.y + 69;
            if (message.okbtn && message.cancbtn) {
                okx = message.x + 15;
                oky = message.y + 69;
                cancx = message.x + 15;
                cancy = message.y + 52;
            }
        }

        if (currSkin == 6) {
            overlay1x = 150;
            overlay1y = 157;
            overlay2x = 150;
            overlay2y = 157;
            message_tx = 50;
            message_ty = 64;
            tr = 128;
            tg = 128;
            tb = 128;
            showbtn = 0;

            okx = message.x + 203;
            oky = message.y + 165;
            if (message.okbtn && message.cancbtn) {
                okx = message.x + 233;
                oky = message.y + 165;
                cancx = message.x + 173;
                cancy = message.y + 165;
            }
        }

        if (currSkin == 2) {
            overlay1x = 177;
            overlay1y = 103;
            overlay2x = 177;
            overlay2y = 103;
            message_tx = 77;
            message_ty = 15;
            message_tw = 310;
            tr = 0;
            tg = 0;
            tb = 0;
            showbtn = 0;

            okx = message.x + 217;
            oky = message.y + 107;
            if (message.okbtn && message.cancbtn) {
                okx = message.x + 249;
                oky = message.y + 107;
                cancx = message.x + 187;
                cancy = message.y + 107;
            }
        }

        if (currSkin == 1) {
            overlay1x = 399;
            overlay1y = 77;
            overlay2x = 404;
            overlay2y = 76;
            message_tx = 80;
            message_ty = 95;
            message_tw = 290;
            tr = 128;
            tg = 128;
            tb = 128;
            showbtn = 0;

            okx = message.x + 525;
            oky = message.y + 180;
            if (message.okbtn && message.cancbtn) {
                okx = message.x + 525;
                oky = message.y + 180;
                cancx = message.x + 424;
                cancy = message.y + 180;
            }
        }

        if (currSkin == 0) {
            overlay1x = 115;
            overlay1y = 106;
            overlay2x = 105;
            overlay2y = 106;
            message_tx = 117;
            message_ty = 20;
            message_tw = 290;
            tr = 128;
            tg = 128;
            tb = 128;
            showbtn = 0;

            okx = message.x + 180;
            oky = message.y + 109;
            if (message.okbtn && message.cancbtn) {
                okx = message.x + 180;
                oky = message.y + 109;
                cancx = message.x + 114;
                cancy = message.y + 109;
            }
        }

        if (currSkin == 8) {
            overlay1x = 333;
            overlay1y = 103;
            overlay2x = 333;
            overlay2y = 103;
            message_tx = 55;
            message_ty = 24;
            message_tw = 250;
            tr = 128;
            tg = 128;
            tb = 128;
            showbtn = 0;

            okx = message.x + 392;
            oky = message.y + 113;
            if (message.okbtn && message.cancbtn) {
                okx = message.x + 424;
                oky = message.y + 113;
                cancx = message.x + 358;
                cancy = message.y + 113;
            }
        }

        if (currSkin == 7) {
            overlay1x = 433;
            overlay1y = 28;
            overlay2x = 439;
            overlay2y = 28;
            message_tx = 118;
            message_ty = 37;
            message_tw = 310;
            tr = 128;
            tg = 128;
            tb = 128;
            showbtn = 0;

            okx = message.x + 470;
            oky = message.y + 107;
            if (message.okbtn && message.cancbtn) {
                okx = message.x + 470;
                oky = message.y + 105;
                cancx = message.x + 470;
                cancy = message.y + 73;
            }
        }

        if (currSkin == 9) {
            overlay1x = 133;
            overlay1y = 98;
            overlay2x = 133;
            overlay2y = 98;
            message_tx = 43;
            message_ty = 16;
            message_tw = 310;
            tr = 0;
            tg = 0;
            tb = 0;
            showbtn = 0;

            okx = message.x + 185;
            oky = message.y + 105;
            if (message.okbtn && message.cancbtn) {
                okx = message.x + 217;
                oky = message.y + 105;
                cancx = message.x + 155;
                cancy = message.y + 105;
            }
        }

        if (currSkin == 5) {
            overlay1x = 355;
            overlay1y = 54;
            overlay2x = 355;
            overlay2y = 54;
            message_tx = 21;
            message_ty = 10;
            tr = 128;
            tg = 128;
            tb = 128;
            showbtn = 0;

            okx = message.x + 379;
            oky = message.y + 65;
            if (message.okbtn && message.cancbtn) {
                okx = message.x + 445;
                oky = message.y + 65;
                cancx = message.x + 379;
                cancy = message.y + 65;
            }
        }

        if (gamemode == memcard_loop) {
            if (mem_card) {
                mem_card->focus = 0;
            }
            if (currdir) {
                currdir->focus = 0;
            }
        } else if (gamemode == riff_loop) {
            if (riffmenu) {
                riffmenu->focus = 0;
            }
        }
        if (BtnMenu) {
            BtnMenu->focus = 0;
        }

        while (paddata.PADRright || paddata.PADRup || paddata.JOYRb) {
            PadRead(&paddata);
        }
        paddata.OFFPADRright = 0;
        paddata.OFFPADRup = 0;
        paddata.OFFJOYRb = 0;

        if (message.okbtn || message.cancbtn) {
            SoundFXPlay(17);
        }

        fadevalue = 0;
        create_message_menu();

        if (message.cancbtn) {
            update_pointer_pos(cancx, cancy);
        } else {
            update_pointer_pos(okx, oky);
        }
        // with skin 5 the box slides in from the right
        xto = message.x;
        if (currSkin == 5) {
            message.x = 640;
        }
        return message.x == xto;
    }

    SetScissor(0, 0, 639, 199);

    zval = 599;
    if (gamemode == obj_loop) {
        zval = 652500;
    }
    if (gamemode == render_loop) {
        zval = 70000;
    }

    fade_done = 0;

    if (popup_mode == -1 && mem_pop == 0) {
        if (fadevalue < 63) {
            fadevalue += 12;
        }
        if (fadevalue >= 63) {
            fadevalue = 63;
            fade_done = 1;
        }
        RectPacketShaded(0, 0, 10240, 3200, zval, 0, 0, 0, 0, 0, 0, fadevalue, fadevalue);
    } else {
        fade_done = 1;
    }

    if (message.x > xto) {
        message.x -= 24;
        if (message.x < xto) {
            message.x = xto;
        }
    }
    zval = 17250;
    if (gamemode == obj_loop) {
        zval = 652500;
    }
    if (gamemode == render_loop) {
        zval = 70001;
    }

    AlphaSendToVRAM(&messpop);
    TransTexturedSprite(&messpop, message.x << 4, message.y << 4, messpop.origw << 4, messpop.origh << 4, 128, 128,
            128, 0, 0, messpop.origw << 4, messpop.origh << 4, zval);
    AlphaFreeVRAM(&messpop);

    if (message.okbtn && message.cancbtn == 0) {
        AlphaSendToVRAM(&messpop2);
        TransTexturedSprite(&messpop2, (message.x + overlay1x) << 4, (message.y + overlay1y) << 4, messpop2.origw << 4,
                messpop2.origh << 4, 128, 128, 128, 0, 0, messpop2.origw << 4, messpop2.origh << 4, zval + 1);
        AlphaFreeVRAM(&messpop2);
    } else if (message.okbtn && message.cancbtn) {
        AlphaSendToVRAM(&messpop3);
        TransTexturedSprite(&messpop3, (message.x + overlay2x) << 4, (message.y + overlay2y) << 4, messpop3.origw << 4,
                messpop3.origh << 4, 128, 128, 128, 0, 0, messpop3.origw << 4, messpop3.origh << 4, zval + 1);
        AlphaFreeVRAM(&messpop3);
    }

    if (showbtn) {
        RectPacketShaded((message.x + message_tx) << 4, (message.y + message_ty) << 4,
                (message.x + message_tx + message_tw) << 4, (message.y + message_ty + message_th) << 4, zval + 2, 0, 0,
                0, 0, 0, 0, 63, 63);
    }

    FontColour(&mainfont, tr, tg, tb);
    FontWordWrap(&mainfont, text, message.x + message_tx, message.y + message_ty, message.x + message_tx + message_tw,
            message.y + message_ty + message_th, zval + 3, 1.0f, 0, 12, 0);

    if (message.display_fn) {
        message.display_fn();
    }

    if (mssg_menu) {
        process_menu(mssg_menu, 1, &paddata);
    }

    return message.x == xto && fade_done;
}
