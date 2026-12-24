// menu.c -- menus: lists of cells, each a rectangle on the screen that the pointer can click

#include "common.h"

GRAVITY_POINTS gravity;
CELL *work_cell;

/*
================
Null_fnc

Stands for a button without a function
================
*/
void Null_fnc(struct _MENU_ *menu)
{
}

/*
================
menu_finish

Frees a menu and its cells
================
*/
void menu_finish(MENU *menu)
{
    CELL *cell;
    CELL *lastcell;

    if (menu) {
        cell = menu->cell;
        while (cell) {
            lastcell = cell;
            cell = cell->nextcell;
            free(lastcell);
        }

        if (menu->header) {
            free(menu->header);
        }
        free(menu);
    }
}

/*
================
addcell

Adds a cell at the end of a menu. Returns the cell, or NULL when there is no memory
================
*/
CELL *addcell(MENU *menu, void (*action)(), char Pad, int w, int h, int x, int y, void *dataptr1, void *dataptr2,
        int status, void (*on_draw_cell)(), void (*on_up)(), void (*on_down)(), void (*on_left)(), void (*on_right)(),
        short r, short g, short b, short curr_track, char ONOFFpad, char action_btn, void *soundfx)
{
    CELL *cell;
    CELL *newcell;

    if (!menu->cell) {
        cell = memalign(64, 80);
        if (!cell) {
            return NULL;
        }
        memset(cell, 0, sizeof(*cell));
        menu->cell = cell;

        cell->action_btn = action_btn;

        cell->r = r;
        cell->g = g;
        cell->b = b;
        cell->w = w;
        cell->h = h;
        cell->x = x;
        cell->y = y;

        cell->ONOFFpad = ONOFFpad;
        cell->Pad = Pad;

        cell->status |= status;
        cell->action = action;
        cell->dataptr1 = dataptr1;
        cell->dataptr2 = dataptr2;
        cell->on_draw_cell = on_draw_cell;
        cell->nextcell = NULL;
        cell->prevcell = NULL;
        cell->on_up = on_up;
        cell->on_down = on_down;
        cell->on_left = on_left;
        cell->on_right = on_right;

        cell->soundfx = soundfx;

        menu->width += x + w;
        menu->height += y + h;

        menu->last_cell = cell;

        return cell;
    } else {
        cell = menu->last_cell;

        newcell = memalign(64, 80);
        if (!newcell) {
            return NULL;
        }
        memset(newcell, 0, sizeof(*newcell));

        newcell->action_btn = action_btn;

        newcell->r = r;
        newcell->g = g;
        newcell->b = b;
        newcell->w = w;
        newcell->h = h;
        newcell->x = x;
        newcell->y = y;
        newcell->Pad = Pad;

        newcell->status |= status;
        newcell->action = action;
        newcell->dataptr1 = dataptr1;
        newcell->dataptr2 = dataptr2;
        newcell->on_draw_cell = on_draw_cell;
        newcell->on_up = on_up;
        newcell->on_down = on_down;
        newcell->on_left = on_left;
        newcell->on_right = on_right;
        newcell->nextcell = NULL;
        newcell->ONOFFpad = ONOFFpad;
        newcell->soundfx = soundfx;

        cell->nextcell = newcell;
        newcell->prevcell = cell;

        if (x + w > menu->width) {
            menu->width = x + w;
        }

        // BUG: compares with the width
        if (y + h > menu->width) {
            menu->height = y + h;
        }

        menu->last_cell = newcell;

        return newcell;
    }
}

/*
================
create_menu

Makes a menu without cells. The on_ functions are called for the pad's buttons, whatever cell is under the pointer.
Returns NULL when there is no memory
================
*/
MENU *create_menu(char *header, char enabled, char focus, char visible, short x, short y, void (*on_cross)(),
        void (*on_square)(), void (*on_triangle)(), void (*on_circle)(), void (*on_L1)(), void (*on_L2)(),
        void (*on_R1)(), void (*on_R2)(), void (*on_select)(), void (*on_start)(), void (*on_up)(), void (*on_down)(),
        void (*on_left)(), void (*on_right)(), void (*on_RJBTN)(), void (*on_LJBTN)(), short headersize,
        char sbHorizontal, char sbVerticle, short max_x, short min_x, short max_y, short min_y, char cell_height,
        char cell_width)
{
    MENU *menu;
    int len;

    menu = memalign(64, 200);
    if (!menu) {
        return NULL;
    }
    len = strlen(header) + 1;
    menu->header = memalign(64, len);
    if (!menu->header) {
        return NULL;
    }
    memcpy(menu->header, header, len - 1);
    menu->header[len - 1] = '\0';

    menu->scroll_count = 0;
    menu->prev_y = 0;
    menu->prev_x = 0;

    menu->cell = NULL;
    menu->Present_cell = NULL;
    menu->last_cell = NULL;
    menu->onscreen_h = 0.0;
    menu->onscreen_w = 0.0;
    menu->scroll_up = 0;
    menu->scroll_down = 0;
    menu->scroll_left = 0;
    menu->scroll_right = 0;
    menu->dist = 0;

    menu->header[len - 1] = '\0';
    menu->enabled = enabled;
    menu->focus = focus;
    menu->visible = visible;
    menu->x = x;
    menu->y = y;
    menu->cell = NULL;
    menu->current = 0;
    menu->headersize = headersize;
    menu->max_x = max_x;
    menu->min_x = min_x;
    menu->max_y = max_y;
    menu->min_y = min_y;
    menu->cell_height = cell_height;
    menu->cell_width = cell_width;

    menu->scroll_x = 0;
    menu->scroll_y = 0;

    menu->scrolling_UD = 0;
    menu->scrolling_LR = 0;

    menu->onscreen_w = max_x - min_x;
    menu->onscreen_h = max_y - min_y;
    menu->sbHorizontal = sbHorizontal;
    menu->sbVerticle = sbVerticle;
    menu->width = 0;
    menu->height = 0;
    menu->Present_cell = NULL;
    menu->on_cross = on_cross;
    menu->on_square = on_square;
    menu->on_triangle = on_triangle;
    menu->on_circle = on_circle;
    menu->on_L1 = on_L1;
    menu->on_L2 = on_L2;
    menu->on_R1 = on_R1;
    menu->on_R2 = on_R2;
    menu->on_select = on_select;
    menu->on_start = on_start;
    menu->on_up = on_up;
    menu->on_down = on_down;
    menu->on_left = on_left;
    menu->on_right = on_right;
    menu->on_RJBTN = on_RJBTN;
    menu->on_LJBTN = on_LJBTN;

    menu->free = menu_finish;

    return menu;
}

/*
================
Delete_cell

Takes a cell out of a menu and frees it
================
*/
void Delete_cell(struct _MENU_ *menu, CELL *del_cell)
{
    CELL *cellprev;
    CELL *cellnext;

    if (del_cell == menu->cell) {
        menu->cell = del_cell->nextcell;
    }

    if (del_cell == menu->last_cell) {
        menu->last_cell = del_cell->prevcell;
    }

    cellprev = del_cell->prevcell;

    if (del_cell->nextcell) {
        cellnext = del_cell->nextcell;
        cellprev->nextcell = cellnext;
    } else {
        cellprev->nextcell = NULL;
    }

    // BUG: cellnext has no value when the last cell is deleted, and cellprev is NULL for the first
    cellnext->prevcell = cellprev;

    if (del_cell) {
        free(del_cell);
        del_cell = NULL;
    }
}

/*
================
Check_Cell_Against_Pointer

Lets a cell attract the pointer. The buttons of the main screen do that only on that screen
================
*/
void Check_Cell_Against_Pointer(MENU *menu, CELL *cell)
{
    if (gamemode != scroll_to_song && gamemode != scroll_to_video) {
        if (cell->action == init_skin_list && gamemode != menu_loop) {
            return;
        }
        if (cell->action == init_options && gamemode != menu_loop) {
            return;
        }
        if (cell->action == init_jam_mode && gamemode != menu_loop) {
            return;
        }
        if (cell->action == init_memcard && gamemode != menu_loop) {
            return;
        }
        if (cell->action == take_to_song && gamemode != menu_loop) {
            return;
        }
        if (cell->action == take_to_video && gamemode != menu_loop) {
            return;
        }
        if (cell->action == do_full_screen && gamemode != menu_loop && gamemode != play_song) {
            return;
        }
    }
    if (cell->status == 4) {
        check_gravity_against_pointer(cell->x, cell->y, cell->w, cell->h);
    }
}

/*
================
Move_Up

Scrolls a menu with the pad
================
*/
void Move_Up(struct _MENU_ *menu, PADDATA *pad_used)
{
    menu->scroll_y += pad_used->PADLup >> 5;

    menu->scroll_y = MAX(menu->max_mvy, menu->scroll_y);
    menu->scroll_y = MIN(menu->min_mvy, menu->scroll_y);

    menu->scroll_up = 1;
    menu->scroll_down = 0;
    menu->scrolling_UD = 1;
}

/*
================
Move_Down

Scrolls a menu with the pad
================
*/
void Move_Down(struct _MENU_ *menu, PADDATA *pad_used)
{
    menu->scroll_y -= pad_used->PADLdown >> 5;

    menu->scroll_y = MAX(menu->max_mvy, menu->scroll_y);
    menu->scroll_y = MIN(menu->min_mvy, menu->scroll_y);

    menu->scroll_down = 1;
    menu->scroll_up = 0;
    menu->scrolling_UD = 1;
}

/*
================
Move_Left

Scrolls a menu with the pad
================
*/
void Move_Left(struct _MENU_ *menu, PADDATA *pad_used)
{
    menu->scroll_x += pad_used->PADLleft >> 4;

    menu->scroll_x = MAX(menu->max_mvx, menu->scroll_x);
    menu->scroll_x = MIN(menu->min_mvx, menu->scroll_x);

    menu->scroll_left = 1;
    menu->scroll_right = 0;
    menu->scrolling_LR = 1;
}

/*
================
Move_Right

Scrolls a menu with the pad
================
*/
void Move_Right(struct _MENU_ *menu, PADDATA *pad_used)
{
    menu->scroll_x -= pad_used->PADLright >> 4;

    menu->scroll_x = MAX(menu->max_mvx, menu->scroll_x);
    menu->scroll_x = MIN(menu->min_mvx, menu->scroll_x);

    menu->scroll_right = 1;
    menu->scroll_left = 0;
    menu->scrolling_LR = 1;
}

/*
================
scroll_menu

Lets a menu that isn't scrolled any more slide on until a cell is in place
================
*/
void scroll_menu(MENU *menu)
{
    int xp;
    int yp;
    int celly;
    int cellx;

    celly = abs(menu->scroll_y) / menu->cell_height;
    cellx = abs(menu->scroll_x) / menu->cell_width;

    xp = menu->cell_width - abs(menu->scroll_x) % menu->cell_width;
    yp = menu->cell_height - abs(menu->scroll_y) % menu->cell_height;

    if (menu->scroll_y == menu->prev_y) {
        if (yp != menu->cell_height) {
            if (menu->scroll_down == 1) {
                menu->dist = (celly + 1) * menu->cell_height - abs(menu->scroll_y);
                if (menu->dist < 4) {
                    menu->scroll_y--;
                } else {
                    menu->scroll_y -= menu->dist / 4;
                }
            }

            if (menu->scroll_up == 1) {
                menu->dist = abs(menu->scroll_y) - menu->cell_height * celly;
                if (menu->dist < 4) {
                    menu->scroll_y++;
                } else {
                    menu->scroll_y += menu->dist / 4;
                }
            }
            menu->scroll_y = MAX(menu->max_mvy, menu->scroll_y);
            menu->scroll_y = MIN(menu->min_mvy, menu->scroll_y);
        }
    }

    if (menu->scroll_x == menu->prev_x) {
        if (xp != menu->cell_width) {
            if (menu->scroll_left == 1) {
                menu->dist = abs(menu->scroll_x) - menu->cell_width * cellx;
                if (menu->dist < 3) {
                    menu->scroll_x++;
                } else {
                    menu->scroll_x += menu->dist / 3;
                }
            }

            if (menu->scroll_right == 1) {
                menu->dist = (cellx + 1) * menu->cell_width - abs(menu->scroll_x);
                if (menu->dist < 3) {
                    menu->scroll_x--;
                } else {
                    menu->scroll_x -= menu->dist / 3;
                }
            }
            menu->scroll_x = MAX(menu->max_mvx, menu->scroll_x);
            menu->scroll_x = MIN(menu->min_mvx, menu->scroll_x);
        }
    }

    if (menu->prev_y == menu->scroll_y) {
        menu->scroll_up = 0;
        menu->scroll_down = 0;
        menu->scrolling_UD = 0;
    }
    if (menu->prev_x == menu->scroll_x) {
        menu->scroll_left = 0;
        menu->scroll_right = 0;
        menu->scrolling_LR = 0;
    }

    menu->prev_y = menu->scroll_y;
    menu->prev_x = menu->scroll_x;
}

/*
================
Check_Pad

Calls the functions of the menu and of the cell under the pointer for the pad's buttons. A cell with Pad set acts as long
as the button is held, one with ONOFFpad when it goes down, and the others when it is let go. action_btn is the button: 1
for the left analogue stick's, 2 for the right one's
================
*/
void Check_Pad(MENU *menu, CELL *cell, PADDATA *pad_used)
{
    if (pad_used->OFFPADRdown && menu->on_cross != Null_fnc) {
        menu->on_cross(menu);
    } else if (pad_used->OFFPADRleft && menu->on_square != Null_fnc) {
        menu->on_square(menu);
    } else if (pad_used->OFFPADRup && menu->on_triangle != Null_fnc) {
        menu->on_triangle(menu);
    } else if (pad_used->OFFPADL1 && menu->on_L1 != Null_fnc) {
        menu->on_L1(menu);
    } else if (pad_used->OFFPADL2 && menu->on_L2 != Null_fnc) {
        menu->on_L2(menu);
    } else if (pad_used->OFFPADR1 && menu->on_R1 != Null_fnc) {
        menu->on_R1(menu);
    } else if (pad_used->OFFPADR2 && menu->on_R2 != Null_fnc) {
        menu->on_R2(menu);
    } else if (pad_used->OFFPADselect && menu->on_select != Null_fnc) {
        menu->on_select(menu);
    } else if (pad_used->OFFPADstart && menu->on_start != Null_fnc) {
        menu->on_start(menu);
    }
    if (!menu->Present_cell) {
        return;
    }

    if (cell->Pad == 1 && cell->ONOFFpad == 0) {
        if (cell->action_btn == 2 && pad_used->JOYRb) {
            if (menu->on_RJBTN != Null_fnc) {
                menu->on_RJBTN(menu);
            } else if (menu->Present_cell->action) {
                menu->Present_cell->action(menu);
            }
            return;
        }

        if (cell->action_btn == 1 && pad_used->JOYLb) {
            if (menu->on_LJBTN != Null_fnc) {
                menu->on_LJBTN(menu);
            } else if (menu->Present_cell->action) {
                menu->Present_cell->action(menu);
            }
            return;
        }
    }

    if (cell->ONOFFpad == 1) {
        if (cell->action_btn == 2 && pad_used->ONJOYRb) {
            if (menu->on_RJBTN != Null_fnc) {
                menu->on_RJBTN(menu);
            } else if (menu->Present_cell->action) {
                menu->Present_cell->action(menu);
            }
            return;
        }

        if (cell->action_btn == 1 && pad_used->ONJOYLb) {
            if (menu->on_LJBTN != Null_fnc) {
                menu->on_LJBTN(menu);
            } else if (menu->Present_cell->action) {
                menu->Present_cell->action(menu);
            }
            return;
        }
    } else {
        if (cell->action_btn == 1 && pad_used->OFFJOYLb) {
            if (menu->on_LJBTN != Null_fnc) {
                menu->on_LJBTN(menu);
            } else if (menu->Present_cell->action) {
                menu->Present_cell->action(menu);
            }
            return;
        }

        if (cell->action_btn == 2 && pad_used->OFFJOYRb) {
            if (menu->on_RJBTN != Null_fnc) {
                menu->on_RJBTN(menu);
            } else if (menu->Present_cell->action) {
                menu->Present_cell->action(menu);
            }
            return;
        }
    }

    if (pad_used->PADLup) {
        menu->on_up(menu);
        if (menu->Present_cell->on_up) {
            menu->Present_cell->on_up(menu->Present_cell);
        }
    }
    if (pad_used->PADLdown) {
        menu->on_down(menu);
        if (menu->Present_cell->on_down) {
            menu->Present_cell->on_down(menu->Present_cell);
        }
    }
    if (pad_used->PADLleft) {
        menu->on_left(menu);
        if (menu->Present_cell->on_left) {
            menu->Present_cell->on_left(menu->Present_cell);
        }
    }
    if (pad_used->PADLright) {
        menu->on_right(menu);
        if (menu->Present_cell->on_right) {
            menu->Present_cell->on_right(menu->Present_cell);
        }
    }
}

/*
================
process_menu

Draws a menu's cells, finds the one under the pointer and handles the pad
================
*/
void process_menu(MENU *menu, char pointer_used, PADDATA *pad_used)
{
    CELL *cell;
    CELL *pointer_cell;
    int cell_test_x;
    int cell_test_y;

    pointer_cell = NULL;
    work_cell = NULL;

    cell = menu->cell;
    while (cell) {
        cell_test_y = menu->scroll_y + cell->y;

        if (cell->h + cell_test_y <= menu->max_y && menu->min_y <= cell_test_y) {
            cell_test_x = menu->scroll_x + cell->x;

            if (cell->w + cell_test_x <= menu->max_x && menu->min_x <= cell_test_x) {
                if (cell->on_draw_cell) {
                    cell->on_draw_cell(menu, cell);
                }

                if (cell->x - 2 + menu->scroll_x < pointer.posx && cell->x + cell->w + 2 + menu->scroll_x > pointer.posx
                        && cell->y - 2 + menu->scroll_y < pointer.posy
                        && cell->y + cell->h + 2 + menu->scroll_y > pointer.posy) {
                    pointer_cell = cell;
                }
                if (menu->focus) {
                    Check_Cell_Against_Pointer(menu, cell);
                }
            }
        }

        cell = cell->nextcell;
    }

    if (pointer_used == 0 && menu->Present_cell) {
        Check_Pad(menu, menu->Present_cell, pad_used);
    }
    if (menu->focus == 0) {
        return;
    }

    if (pointer_cell != menu->Present_cell) {
        if (menu->Present_cell) {
            if (menu->Present_cell->on_move_off) {
                menu->Present_cell->on_move_off(pointer_cell);
            }
        }
        if (pointer_cell) {
            if (pointer_cell->on_move_over) {
                // BUG: calls the function of the cell that was left, which can be NULL
                menu->Present_cell->on_move_over(pointer_cell);
                pointer_cell->status &= ~2;
            }
        }
        menu->Present_cell = pointer_cell;
    }

    if (work_cell && gravity.dclosest < controler_conf.gravity_area) {
        pointer_cell = work_cell;
    }

    if (menu->focus) {
        Check_Pad(menu, menu->Present_cell, pad_used);
    }
    if (menu->scrolling_UD != 1 && menu->scrolling_LR != 1) {
        return;
    }
    scroll_menu(menu);
}
