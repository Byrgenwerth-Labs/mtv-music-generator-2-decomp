// fxeditor.c -- the filter effect of the sample editor: a curve of the cutoff or centre frequency over the marked part

#include "common.h"

int fx_frame_count = 0;
MENU *fxmenu = NULL;
void (*fxoldmode)() = NULL;
int fx_type;
FX_POINT fx_point[32];          // the first half is one curve, the second half the other
int fxgrid_t;
int fxgrid_b;
int fxgrid_l;
int fxgrid_r;
int selected_fx_point;
int fx_move_point;
int fx_fine_tune;
int nr_fx_points;
int fx_y_axis_offset;
int fx_min_move_x;
int fx_max_move_x;
int fx_min_move_y;
int fx_max_move_y;
int fxoldfreeze_x;
int other_point;
int maintainy;
int ydiff;

/*
================
ADD_FX_POINT

Adds a point next to the selected one, on both curves, which have the same number of points. At most 32 in all
================
*/
void ADD_FX_POINT(void)
{
    int after1;
    int after2;
    int avx;
    int avy;
    int i;
    int halfp;
    int was_selected;

    was_selected = selected_fx_point;

    if (nr_fx_points + 2 > 32) {
        return;
    }
    SoundFXPlay(15);

    halfp = nr_fx_points / 2;

    // the last point of a curve: the new one goes before it
    if (selected_fx_point == halfp - 1) {
        selected_fx_point--;
    } else if (selected_fx_point == nr_fx_points - 1) {
        selected_fx_point--;
    }
    after1 = selected_fx_point;
    if (after1 >= halfp) {
        after1 -= halfp;
    }
    after2 = after1 + halfp + 1;

    for (i = 31; i > after1; i--) {
        memcpy(&fx_point[i], &fx_point[i - 1], sizeof(fx_point[i]));
    }
    for (i = 31; i > after2; i--) {
        memcpy(&fx_point[i], &fx_point[i - 1], sizeof(fx_point[i]));
    }

    avx = (fx_point[after1].x + fx_point[after1 + 2].x) / 2;
    avy = (fx_point[after1].y + fx_point[after1 + 2].y) / 2;
    fx_point[after1 + 1].x = avx;
    fx_point[after1 + 1].y = avy;
    fx_point[after1 + 1].allow_del = 1;
    fx_point[after1 + 1].allow_x_move = 1;
    fx_point[after1 + 1].allow_y_move = 1;
    nr_fx_points++;

    avx = (fx_point[after2].x + fx_point[after2 + 2].x) / 2;
    avy = (fx_point[after2].y + fx_point[after2 + 2].y) / 2;
    fx_point[after2 + 1].x = avx;
    fx_point[after2 + 1].y = avy;
    fx_point[after2 + 1].allow_del = 1;
    fx_point[after2 + 1].allow_x_move = 1;
    fx_point[after2 + 1].allow_y_move = 1;
    nr_fx_points++;

    if (was_selected < halfp) {
        selected_fx_point = was_selected + 1;
    } else {
        selected_fx_point = was_selected + 2;
    }
}

/*
================
DELETE_FX_POINT

Takes the selected point and its partner on the other curve out, if it may be deleted
================
*/
void DELETE_FX_POINT(void)
{
    int i;
    int halfp;
    int del1;
    int del2;
    int was_selected;

    was_selected = selected_fx_point;

    if (fx_point[selected_fx_point].allow_del == 0) {
        return;
    }
    SoundFXPlay(15);

    halfp = nr_fx_points / 2;
    del1 = selected_fx_point;
    if (del1 >= halfp) {
        del1 -= halfp;
    }
    del2 = del1 + halfp - 1;

    for (i = 0; i < 31; i++) {
        if (i >= del1) {
            memcpy(&fx_point[i], &fx_point[i + 1], sizeof(fx_point[i]));
        }
    }
    for (i = 0; i < 31; i++) {
        if (i >= del2) {
            memcpy(&fx_point[i], &fx_point[i + 1], sizeof(fx_point[i]));
        }
    }
    nr_fx_points -= 2;

    if (was_selected < halfp) {
        selected_fx_point = was_selected;
    } else {
        selected_fx_point = was_selected - 1;
    }
}

/*
================
Reset_FX

Makes both curves flat lines again
================
*/
void Reset_FX(void)
{
    nr_fx_points = 4;

    fx_point[0].x = 0;
    fx_point[0].y = 128;
    fx_point[0].allow_del = 0;
    fx_point[0].allow_x_move = 0;
    fx_point[0].allow_y_move = 1;
    fx_point[1].x = 255;
    fx_point[1].y = 128;
    fx_point[1].allow_del = 0;
    fx_point[1].allow_x_move = 0;
    fx_point[1].allow_y_move = 1;

    fx_point[2].x = 0;
    fx_point[2].y = 158;
    fx_point[2].allow_del = 0;
    fx_point[2].allow_x_move = 0;
    fx_point[2].allow_y_move = 1;
    fx_point[3].x = 255;
    fx_point[3].y = 158;
    fx_point[3].allow_del = 0;
    fx_point[3].allow_x_move = 0;
    fx_point[3].allow_y_move = 1;

    selected_fx_point = 0;
    SoundFXPlay(15);
}

/*
================
FX_Ok

Filters the marked part of the sample along the curve and goes back to the sample editor. fx_type 0 is a
band-pass, 1 a high-pass and 2 a low-pass filter
================
*/
void FX_Ok(void)
{
    int i;
    int xperc;
    int lastxperc;
    int j;
    int p2;
    short outputsample;
    short bufx[2];
    short bufy[2];
    float a[3];
    float b[3];
    float c;
    float d;
    float bandwidth;
    float centerfreq;
    float cutofffreq;
    float perc;
    float ydiff;
    float scalefact;
    float thefreq;

    printf("### FX EDITOR EXIT STARTS...\n");
    printf("### OVER_INST       %p\n", over_inst);
    if (over_inst) {
        printf("### OVER_INST->RATE %dKHZ\n", over_inst->sample_rate);
    }

    SoundFXPlay(16);

    // BUG: thefreq and scalefact are never set for an instrument with another sample_rate
    if (!over_inst) {
        thefreq = 44100.0f;
        scalefact = thefreq / 2.0f / 255.0f;
    } else {
        switch (over_inst->sample_rate) {
        case 11:
            thefreq = 11025.0f;
            scalefact = thefreq / 2.0f / 255.0f;
            break;
        case 22:
            thefreq = 22050.0f;
            scalefact = thefreq / 2.0f / 255.0f;
            break;
        case 44:
            thefreq = 44100.0f;
            scalefact = thefreq / 2.0f / 255.0f;
            break;
        }
    }
    p2 = nr_fx_points / 2;
    lastxperc = -1;
    bandwidth = 0.0f;
    centerfreq = 0.0f;
    cutofffreq = 0.0f;

    // BUG: bufx and bufy, the last samples in and out, start with whatever was on the stack
    for (i = edit_start; i <= edit_finish; i++) {
        if (i == edit_finish) {
            xperc = 255;
        } else {
            xperc = (i - edit_start) * 255 / (edit_finish - edit_start);
        }
        if (xperc != lastxperc) {
            for (j = 0; j < p2; j++) {
                if (fx_point[j].x == xperc) {
                    centerfreq = fx_point[j].y;
                    bandwidth = abs(fx_point[j + p2].y - centerfreq) * 2;
                    centerfreq *= scalefact;
                    cutofffreq = centerfreq;
                    bandwidth *= scalefact;
                    break;
                } else if (fx_point[j].x > xperc) {
                    perc = (float) (xperc - fx_point[j - 1].x) / (fx_point[j].x - fx_point[j - 1].x);

                    ydiff = fx_point[j].y - fx_point[j - 1].y;
                    centerfreq = fx_point[j - 1].y + ydiff * perc;

                    ydiff = fx_point[j + p2].y - fx_point[j + p2 - 1].y;
                    bandwidth = abs(fx_point[j + p2 - 1].y + ydiff * perc - centerfreq) * 2;
                    centerfreq *= scalefact;
                    cutofffreq = centerfreq;
                    bandwidth *= scalefact;
                    break;
                }
            }

            if (fx_type == 0) {
                c = 1.0 / tan(bandwidth * 3.14159265359 / thefreq);
                d = 2.0 * cos(centerfreq * 6.28318530718 / thefreq);
                a[0] = 1.0 / (c + 1.0);
                a[1] = 0.0f;
                a[2] = -a[0];
                b[0] = -c * d * a[0];
                b[1] = (c - 1.0) * a[0];
            } else if (fx_type == 1) {
                c = tan(cutofffreq * 3.14159265359 / thefreq);
                a[0] = 1.0 / (sqrt(2.0) * c + 1.0 + c * c);
                a[1] = a[0] * -2.0;
                a[2] = a[0];
                b[0] = 2.0 * (c * c - 1.0) * a[0];
                b[1] = (1.0 - sqrt(2.0) * c + c * c) * a[0];
            } else if (fx_type == 2) {
                c = 1.0 / tan(cutofffreq * 3.14159265359 / thefreq);
                a[0] = 1.0 / (sqrt(2.0) * c + 1.0 + c * c);
                a[1] = 2.0 * a[0];
                a[2] = a[0];
                b[0] = 2.0 * (1.0 - c * c) * a[0];
                b[1] = (1.0 - sqrt(2.0) * c + c * c) * a[0];
            }
        }
        lastxperc = xperc;

        outputsample = the_sample[i] * a[0] + bufx[0] * a[1] + bufx[1] * a[2] - bufy[0] * b[0] - bufy[1] * b[1];
        bufx[1] = bufx[0];
        bufx[0] = the_sample[i];
        bufy[1] = bufy[0];
        bufy[0] = outputsample;
        the_sample[i] = outputsample;
    }

    freeze_x = fxoldfreeze_x;
    gamemode = fxoldmode;
    Compute_Sample_Editor_Graph();
    printf("### FX EDITOR EXIT COMPLETE\n");
}

/*
================
FX_Cancel

Goes back to the sample editor without a change to the sample
================
*/
void FX_Cancel(void)
{
    SoundFXPlay(17);

    freeze_x = fxoldfreeze_x;
    gamemode = fxoldmode;
}

/*
================
Draw_FX_Icons

Draws an icon of the filter menu and puts its help text on the hint line while the pointer is on it
================
*/
void Draw_FX_Icons(MENU *menu, CELL *cell)
{
    int i;

    i = (int) cell->dataptr1;
    TexturedSpritePacket(FontTex, cell->x << 4, cell->y << 4, vitems[i].w << 4, vitems[i].h << 4, 128, 128, 128,
            vitems[i].x << 4, vitems[i].y << 4, (vitems[i].x + vitems[i].w) << 4, (vitems[i].y + vitems[i].h) << 4,
            250);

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

    if (cell->action == ADD_FX_POINT) {
        strcpy(the_hint[0], Translate(36));
    }
    if (cell->action == DELETE_FX_POINT) {
        strcpy(the_hint[0], Translate(37));
    }
    if (cell->action == Reset_FX) {
        strcpy(the_hint[0], Translate(128));
    }
    if (cell->action == FX_Ok) {
        strcpy(the_hint[0], Translate(40));
    }
    if (cell->action == FX_Cancel) {
        strcpy(the_hint[0], Translate(41));
    }
}

/*
================
Draw_FX_Grid

Draws the title, the grid and the line over it: the sample position and the frequency of the selected point
================
*/
void Draw_FX_Grid(void)
{
    int fxgrid_x;
    int fxgrid_y;
    int x;
    int y;
    int temp;
    int scalefact;
    int p1;
    int p2;
    int y1;
    int y2;
    int space_avail;
    int space_used;
    int shift_by;
    int halfp;
    char s[255];

    FontColour(&mainfont, 128, 128, 128);
    RectPacketShaded(TRACK_LEFT << 4, (TRACK_TOP - 12) << 4, (TRACK_LEFT + TRACK_WIDTH) << 4, TRACK_TOP << 4, 20, 0, 0,
            0, 0, 0, 0, 127, 127);
    s[0] = '\0';
    switch (fx_type) {
    case 0:
        strcpy(s, Translate(125));
        break;
    case 1:
        strcpy(s, Translate(126));
        break;
    case 2:
        strcpy(s, Translate(127));
        break;
    default:
        return;
    }
    FontCentre(&mainfont, s, TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH, TRACK_TOP - 14, 50, 1.0f, 0);

    temp = 15 - (TRACK_WIDTH - 40) % 15;
    fxgrid_l = TRACK_LEFT;
    fxgrid_r = TRACK_WIDTH - 40 + fxgrid_l + temp;
    fxgrid_x = (fxgrid_r - fxgrid_l) / 15;
    temp = 2;
    fxgrid_t = TRACK_TOP + vitems[80].h;
    fxgrid_b = fxgrid_t + 70 + temp;
    fxgrid_y = (fxgrid_b - fxgrid_t) / 4;

    space_avail = TRACK_HEIGHT - vitems[80].h;
    space_used = fxgrid_b - fxgrid_t;
    shift_by = (space_avail - space_used) / 2;
    fxgrid_t += shift_by;
    fxgrid_b += shift_by;

    space_avail = TRACK_WIDTH;
    space_used = fxgrid_r - fxgrid_l;
    shift_by = (space_avail - space_used) / 2;
    fxgrid_l += shift_by;
    fxgrid_r += shift_by;

    RectPacketShaded((fxgrid_l - 2) << 4, (fxgrid_t - 1) << 4, (fxgrid_r + 3) << 4, (fxgrid_b + 2) << 4, 20, 0, 0, 0,
            0, 0, 0, 41, 41);
    for (y = fxgrid_t; y <= fxgrid_b; y += fxgrid_y) {
        LinePacketShaded(fxgrid_l << 4, y << 4, fxgrid_r << 4, y << 4, 20, 63, 128, 32, 63, 128, 32, 41, 41);
    }
    for (x = fxgrid_l; x <= fxgrid_r; x += fxgrid_x) {
        LinePacketShaded(x << 4, fxgrid_t << 4, x << 4, fxgrid_b << 4, 20, 63, 128, 32, 63, 128, 32, 41, 41);
    }

    // BUG: for an instrument the line shows twice the frequencies that FX_Ok filters with: scalefact is the
    // sample rate here and half of it there. It is never set for another sample_rate
    if (!over_inst) {
        scalefact = 22050;
    } else {
        switch (over_inst->sample_rate) {
        case 11:
            scalefact = 11025;
            break;
        case 22:
            scalefact = 22050;
            break;
        case 44:
            scalefact = 44100;
            break;
        }
    }

    x = fx_point[selected_fx_point].x * (edit_finish - edit_start) / 255;
    x += edit_start;
    if (x < edit_start) {
        x = edit_start;
    }
    if (x > edit_finish) {
        x = edit_finish;
    }
    halfp = nr_fx_points / 2;

    if (fx_type) {
        y = fx_point[selected_fx_point].y * scalefact / 255;
        if (y < 0) {
            y = 0;
        }
        if (y > scalefact) {
            y = scalefact;
        }
        sprintf(s, "%s %d @ %dHz", Translate(124), x, y);
    } else {
        if (selected_fx_point < halfp) {
            p1 = selected_fx_point;
            p2 = p1 + halfp;
        } else {
            p2 = selected_fx_point;
            p1 = p2 - halfp;
        }
        y1 = fx_point[p1].y * scalefact / 255;
        if (y1 < 0) {
            y1 = 0;
        }
        if (y1 > scalefact) {
            y1 = scalefact;
        }
        y2 = fx_point[p2].y * scalefact / 255;
        if (y2 < 0) {
            y2 = 0;
        }
        if (y2 > scalefact) {
            y2 = scalefact;
        }
        sprintf(s, "%s %d @ %dHz (%dHz)", Translate(124), x, y1, y2 - y1);
    }

    RectPacketShaded((fxgrid_l - 2) << 4, (fxgrid_t - 14) << 4, (fxgrid_r + 3) << 4, (fxgrid_t - 2) << 4, 20, 0, 0, 0,
            0, 0, 0, 63, 63);
    FontColour(&mainfont, 128, 128, 128);
    FontDraw(&mainfont, s, fxgrid_l, fxgrid_t - 16, 50, 1.0f, 0);
}

/*
================
calc_max_min

Sets how far the selected point may be moved, and for a band-pass which point of the other curve goes with it
================
*/
void calc_max_min(void)
{
    int halfp;
    int diffy;

    halfp = nr_fx_points / 2;

    if (fx_type == 0) {
        fx_min_move_y = 0;
        fx_max_move_y = 255;
        if (selected_fx_point == 0 || selected_fx_point == halfp) {
            fx_min_move_x = 0;
        } else {
            fx_min_move_x = fx_point[selected_fx_point - 1].x;
        }
        if (selected_fx_point == nr_fx_points - 1 || selected_fx_point == halfp - 1) {
            fx_max_move_x = 255;
        } else {
            fx_max_move_x = fx_point[selected_fx_point + 1].x;
        }

        if (selected_fx_point < halfp) {
            diffy = fx_point[selected_fx_point].y
                    - (fx_point[selected_fx_point + halfp].y - fx_point[selected_fx_point].y);
            fx_min_move_y = fx_point[selected_fx_point].y - diffy;

            diffy = 255 - fx_point[selected_fx_point + halfp].y;
            fx_max_move_y = fx_point[selected_fx_point].y + diffy;
        } else {
            fx_min_move_y = fx_point[selected_fx_point - halfp].y;
            fx_max_move_y = 255;
            if (fx_max_move_y > fx_min_move_y * 2) {
                fx_max_move_y = fx_min_move_y * 2;
            }
        }

        if (selected_fx_point >= nr_fx_points / 2) {
            other_point = selected_fx_point - nr_fx_points / 2;
            maintainy = 0;
        } else {
            other_point = selected_fx_point + nr_fx_points / 2;
            maintainy = 1;
            ydiff = fx_point[selected_fx_point].y - fx_point[other_point].y;
        }
        return;
    }
    fx_min_move_y = 0;
    fx_max_move_y = 255;
    if (selected_fx_point == 0) {
        fx_min_move_x = 0;
    } else {
        fx_min_move_x = fx_point[selected_fx_point - 1].x;
    }
    if (selected_fx_point == halfp - 1) {
        fx_max_move_x = 255;
    } else {
        fx_max_move_x = fx_point[selected_fx_point + 1].x;
    }
}

/*
================
Draw_FX_Line

Draws the points and lines of the curves. The band-pass also shows its second curve, and that curve's mirror
image under the first. A point near the pointer pulls it and is selected
================
*/
void Draw_FX_Line(void)
{
    int i;
    int x = 0;
    int y = 0;
    int w;
    int h;
    int lastx;
    int lasty;
    int dx;
    int dy;
    int r;
    int g;
    int b;
    int l;
    int mind;
    int gravx;
    int gravy;
    int grav;
    int tempy;
    int liner;
    int lineg;
    int lineb;

    liner = 200;
    lineg = 20;
    lineb = 20;

    w = fxgrid_r - fxgrid_l;
    h = fxgrid_b - fxgrid_t;
    lastx = fxgrid_l;
    lasty = fxgrid_b;

    mind = 9999;

    for (i = 0; i < nr_fx_points; i++) {
        if (i >= nr_fx_points / 2) {
            if (fx_type) {
                break;
            }
            liner = 63;
            lineg = 188;
            lineb = 32;
        }

        x = fxgrid_l + fx_point[i].x * w / 255;
        y = fxgrid_b - fx_point[i].y * h / 255;
        if (selected_fx_point == i && !((fx_frame_count / 10) & 1)) {
            r = 128;
            g = 128;
            b = 255;
        } else {
            r = 255;
            g = 255;
            b = 255;
        }
        LinePacketShaded((x - 2) << 4, (y - 1) << 4, (x + 2) << 4, (y - 1) << 4, 41, r, g, b, r, g, b, 127, 127);
        LinePacketShaded((x + 2) << 4, (y - 1) << 4, (x + 2) << 4, (y + 1) << 4, 41, r, g, b, r, g, b, 127, 127);
        LinePacketShaded((x + 2) << 4, (y + 1) << 4, (x - 2) << 4, (y + 1) << 4, 41, r, g, b, r, g, b, 127, 127);
        LinePacketShaded((x - 2) << 4, (y + 1) << 4, (x - 2) << 4, (y - 1) << 4, 41, r, g, b, r, g, b, 127, 127);

        if (paddata.JOYRb == 0) {
            dx = abs(pointer.posx - x);
            dy = abs(pointer.posy - y);
            l = sqrt(dx * dx + dy * dy);
            if (l <= mind) {
                mind = l;
                gravx = x;
                gravy = y;
                grav = i;
            }
        }

        if (i > 0 && i != nr_fx_points / 2) {
            LinePacketShaded(lastx << 4, lasty << 4, x << 4, y << 4, 40, liner, lineg, lineb, liner, lineg, lineb, 127,
                    127);
        }

        lastx = x;
        lasty = y;
    }

    if (fx_type == 0) {
        for (i = 0; i < nr_fx_points / 2; i++) {
            x = fxgrid_l + fx_point[i].x * w / 255;
            tempy = fx_point[i].y;
            tempy += tempy - fx_point[nr_fx_points / 2 + i].y;
            y = fxgrid_b - tempy * h / 255;

            if (i > 0) {
                LinePacketShaded(lastx << 4, lasty << 4, x << 4, y << 4, 40, liner, lineg, lineb, liner, lineg, lineb,
                        127, 127);
            }
            lastx = x;
            lasty = y;
        }
    }

    if (fx_move_point == 0 && fx_fine_tune == 0 && mind < 16) {
        check_gravity_against_pointer(gravx - 6, gravy - 3, 12, 6);
        selected_fx_point = grav;
    }
}

/*
================
fx_loop

One frame of the filter editor: draws it and moves the selected point with the pointer or the d-pad
================
*/
void fx_loop(void)
{
    int x;
    int y;
    int w;
    int h;

    fx_frame_count++;

    process_menu(fxmenu, 1, &paddata);
    if (gamemode != fx_loop) {
        return;
    }
    Draw_Screen();
    pad_icons(TRACK_LEFT, TRACK_TOP, TRACK_WIDTH);
    Draw_FX_Grid();
    Draw_FX_Line();
    Draw_Track_Border();
    update_pointer();

    if (paddata.JOYRb == 0) {
        fx_move_point = 0;
    }
    if (fx_move_point == 0 && fx_fine_tune == 0 && paddata.ONJOYRb && pointer.posx >= fxgrid_l - 4
            && pointer.posx <= fxgrid_r + 4 && pointer.posy >= fxgrid_t - 2 && pointer.posy <= fxgrid_b + 2) {
        fx_move_point = 1;
        calc_max_min();
    }
    if (fx_move_point) {
        if (pointer.posy < fxgrid_t) {
            update_pointer_pos(pointer.posx, fxgrid_t);
        }
        if (pointer.posy > fxgrid_b) {
            update_pointer_pos(pointer.posx, fxgrid_b);
        }
        if (pointer.posx < fxgrid_l) {
            update_pointer_pos(fxgrid_l, pointer.posy);
        }
        if (pointer.posx > fxgrid_r) {
            update_pointer_pos(fxgrid_r, pointer.posy);
        }
        w = fxgrid_r - fxgrid_l;
        h = fxgrid_b - fxgrid_t;
        x = pointer.posx - fxgrid_l;
        x = x * 255 / w;
        y = h - (pointer.posy - fxgrid_t);
        y = y * 255 / h;

        if (x < fx_min_move_x) {
            x = fx_min_move_x;
        }
        if (x > fx_max_move_x) {
            x = fx_max_move_x;
        }
        if (y < fx_min_move_y) {
            y = fx_min_move_y;
        }
        if (y > fx_max_move_y) {
            y = fx_max_move_y;
        }
        if (fx_point[selected_fx_point].allow_x_move) {
            fx_point[selected_fx_point].x = x;
        }
        if (fx_point[selected_fx_point].allow_y_move) {
            fx_point[selected_fx_point].y = y;
        }
        if (fx_type == 0) {
            fx_point[other_point].x = fx_point[selected_fx_point].x;
            if (maintainy) {
                fx_point[other_point].y = fx_point[selected_fx_point].y - ydiff;
            }
        }
    }

    if (paddata.PADLup == 0 && paddata.PADLdown == 0 && paddata.PADLleft == 0 && paddata.PADLright == 0) {
        fx_fine_tune = 0;
    }
    if (fx_move_point == 0 && fx_fine_tune == 0 && (paddata.PADLup || paddata.PADLdown || paddata.PADLleft
            || paddata.PADLright)) {
        fx_fine_tune = 1;
        calc_max_min();
    }
    if (fx_fine_tune) {
        x = fx_point[selected_fx_point].x;
        y = fx_point[selected_fx_point].y;

        if (fx_point[selected_fx_point].allow_y_move) {
            if (paddata.PADLup) {
                y += 2;
            } else if (paddata.PADLdown) {
                y -= 2;
            }
        }
        if (fx_point[selected_fx_point].allow_x_move) {
            if (paddata.PADLright) {
                x++;
            } else if (paddata.PADLleft) {
                x--;
            }
        }
        if (x < fx_min_move_x) {
            x = fx_min_move_x;
        }
        if (x > fx_max_move_x) {
            x = fx_max_move_x;
        }
        if (y < fx_min_move_y) {
            y = fx_min_move_y;
        }
        if (y > fx_max_move_y) {
            y = fx_max_move_y;
        }
        fx_point[selected_fx_point].x = x;
        fx_point[selected_fx_point].y = y;

        if (fx_type == 0) {
            fx_point[other_point].x = fx_point[selected_fx_point].x;
            if (maintainy) {
                fx_point[other_point].y = fx_point[selected_fx_point].y - ydiff;
            }
        }
    }
}

/*
================
fx_editor

Opens the filter editor with flat curves, over the sample editor
================
*/
void fx_editor(void)
{
    int x;
    int y;
    CELL *jumpto;

    if (fxmenu) {
        menu_finish(fxmenu);
    }
    fxmenu = create_menu("FX Menu", 1, 1, 1, 0, 0, Null_fnc, DELETE_FX_POINT, FX_Cancel, FX_Ok, Null_fnc, Null_fnc,
            Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, 0, 0,
            0, 640, 0, 256, 0, 0, 0);

    fxmenu->min_mvy = 0;
    fxmenu->max_mvy = 0;
    fxmenu->min_mvx = 0;
    fxmenu->max_mvx = 0;

    x = TRACK_LEFT;
    y = TRACK_TOP;
    addcell(fxmenu, ADD_FX_POINT, 0, 24, 12, x, y, (void *) 83, NULL, 4, Draw_FX_Icons, NULL, NULL, NULL, NULL, 128,
            128, 128, 1, 0, 2, NULL);
    update_icon_pos(&x, &y);
    addcell(fxmenu, DELETE_FX_POINT, 0, 24, 12, x, y, (void *) 95, NULL, 4, Draw_FX_Icons, NULL, NULL, NULL, NULL, 128,
            128, 128, 1, 0, 2, NULL);
    update_icon_pos(&x, &y);
    addcell(fxmenu, Reset_FX, 0, 24, 12, x, y, (void *) 85, NULL, 4, Draw_FX_Icons, NULL, NULL, NULL, NULL, 128, 128,
            128, 1, 0, 2, NULL);
    update_icon_pos(&x, &y);
    jumpto = addcell(fxmenu, FX_Cancel, 0, 24, 12, x, y, (void *) 45, NULL, 4, Draw_FX_Icons, NULL, NULL, NULL, NULL,
            128, 128, 128, 1, 0, 2, NULL);
    update_icon_pos(&x, &y);
    addcell(fxmenu, FX_Ok, 0, 24, 12, x, y, (void *) 80, NULL, 4, Draw_FX_Icons, NULL, NULL, NULL, NULL, 128, 128, 128,
            1, 0, 2, NULL);

    fx_y_axis_offset = 127;
    Reset_FX();
    fx_move_point = 0;
    fx_fine_tune = 0;
    fx_frame_count = 0;

    update_pointer_pos(jumpto->x + (jumpto->w / 2), jumpto->y + (jumpto->h / 2));
    fxoldfreeze_x = freeze_x;
    freeze_x = 0;
    fxoldmode = gamemode;
    gamemode = fx_loop;
}
