// jpad.c -- the controllers: sets them up, reads them each frame and turns the data into PADDATA, with the buttons
// remapped as the controller settings say

#include "common.h"

long idle_frames = 0;
long gameplay_frames = 0;
static unsigned char *statetext[] = { "DISCONNECT", "FINDPAD", "FINDCTP1", "", "", "EXECCMD", "STABLE", "ERROR" };
int phase[2][4];
u_long128 pad_dma_buf[2][4][16];

/*
================
PadInit

Starts the pad library and opens the four slots of both ports
================
*/
void PadInit(void)
{
    int p;
    int s;

    sceMtapInit();
    sceMtapPortOpen(0);
    sceMtapPortOpen(1);
    sceMtapPortOpen(2);
    sceMtapPortOpen(3);
    sceMcInit();
    scePadInit(0);

    for (p = 0; p < 2; p++) {
        for (s = 0; s < 4; s++) {
            scePadPortOpen(p, s, pad_dma_buf[p][s]);
            phase[p][s] = 0;
        }
    }
}

/*
================
PadRead

Reads the first controller into p
================
*/
void PadRead(PADDATA *p)
{
    PadReadSpecific(p, 0, 0);
}

/*
================
PadReadSpecific

Reads one controller into p. A new controller is first set up over several frames: analog mode and, where it
has it, pressure mode. phase holds the step
================
*/
void PadReadSpecific(PADDATA *p, int port, int slot)
{
    int padstate;
    int id;
    int exid;

    padstate = scePadGetState(port, slot);
    if (padstate == 0) {
        memset(p, 0, sizeof(*p));
        phase[port][slot] = 0;
    }

    // 0: look at the controller's kind; 40 to 42: switch to analog; 70 to 77: switch pressure on; 99: ready
    switch (phase[port][slot]) {
    case 0:
        if (padstate != 6 && padstate != 2) {
            break;
        }
        id = scePadInfoMode(port, slot, 1, 0);
        if (id == 0) {
            break;
        }
        exid = scePadInfoMode(port, slot, 2, 0);
        if (exid > 0) {
            id = exid;
        }
        // 4 is a digital controller, 7 a DualShock
        switch (id) {
        case 4:
            phase[port][slot] = 40;
            break;
        case 7:
            phase[port][slot] = 70;
            break;
        default:
            phase[port][slot] = 99;
            break;
        }
        break;
    case 40:
        if (!scePadInfoMode(port, slot, 4, -1)) {
            phase[port][slot] = 99;
            break;
        }

        phase[port][slot]++;
        // fall through
    case 41:
        if (scePadSetMainMode(port, slot, 1, 3) == 1) {
            phase[port][slot]++;
        }
        break;
    case 42:
        if (scePadGetReqState(port, slot) == 1) {
            phase[port][slot]--;
        }
        if (!scePadGetReqState(port, slot)) {
            phase[port][slot] = 0;
        }
        break;
    case 70:
        if (scePadInfoPressMode(port, slot) == 1) {
            phase[port][slot] = 76;
        } else {
            phase[port][slot] = 99;
        }
        break;
    case 76:
        if (scePadEnterPressMode(port, slot) == 1) {
            phase[port][slot]++;
        }
        break;
    case 77:
        if (scePadGetReqState(port, slot) == 1) {
            phase[port][slot]--;
        }
        if (!scePadGetReqState(port, slot)) {
            phase[port][slot] = 99;
        }
        break;
    default:
        if (padstate == 6 || padstate == 2) {
            PadCheck(p, port, slot);
        }
        break;
    }

    p->statustext[0] = '\0';
    if (padstate >= 0 && padstate < 8) {
        strcpy(p->statustext, statetext[padstate]);
    }
    p->status = padstate;
    p->phase = phase[port][slot];
}

/*
================
PadCheck

Reads the buttons and sticks and marks what was just pressed (ON...) and released (OFF...) against the last
data in p. Outside jam mode the buttons are remapped. Input resets the demo's idle count
================
*/
void PadCheck(PADDATA *p, int port, int slot)
{
    u_char rdata[32];
    u_int data;
    u_int i;
    u_int v;
    u_int *or;
    int lvalue;
    int uvalue;
    PADDATA new;
    PADDATA orig;

    // BUG: if the read fails, the sticks and pressures below come from an rdata that was never filled
    data = 0;
    if (scePadRead(port, slot, rdata) > 0) {
        data = ((rdata[2] << 8) | rdata[3]) ^ 0xFFFF;
    }

    new.PADLleft = rdata[9];
    new.PADLright = rdata[8];
    new.PADLup = rdata[10];
    new.PADLdown = rdata[11];
    new.PADL1 = rdata[16];
    new.PADL2 = rdata[18];
    new.PADRleft = rdata[15];
    new.PADRright = rdata[13];
    new.PADRup = rdata[12];
    new.PADRdown = rdata[14];
    new.PADR1 = rdata[17];
    new.PADR2 = rdata[19];
    new.PADselect = (data & 0x100) != 0;
    new.PADstart = (data & 0x800) != 0;

    new.JOYLx = rdata[6];
    new.JOYLy = rdata[7];
    // the stick buttons; a 0 bit is pressed
    new.JOYLb = (rdata[2] & 2) == 0;
    new.JOYRx = rdata[4];
    new.JOYRy = rdata[5];
    new.JOYRb = (rdata[2] & 4) == 0;

    if (gamemode != jam_loop && gamemode) {
        orig = new;

        new.PADLleft = 0;
        new.PADLright = 0;
        new.PADLup = 0;
        new.PADLdown = 0;
        new.JOYLx = 127;
        new.JOYLy = 127;
        new.JOYLb = 0;
        new.PADRleft = 0;
        new.PADRright = 0;
        new.PADRup = 0;
        new.PADRdown = 0;
        new.JOYRx = 127;
        new.JOYRy = 127;
        new.JOYRb = 0;

        // what moves the pointer (the right stick's values): 1 the d-pad, 2 the left stick, 3 the right stick
        switch (controler_conf.pointer) {
        case 1:
            new.JOYRx = (orig.PADLright >> 1) + 128 - (orig.PADLleft >> 1);
            new.JOYRy = (orig.PADLdown >> 1) + 128 - (orig.PADLup >> 1);
            break;
        case 2:
            new.JOYRx = orig.JOYLx;
            new.JOYRy = orig.JOYLy;
            break;
        case 3:
            new.JOYRx = orig.JOYRx;
            new.JOYRy = orig.JOYRy;
            break;
        }

        // what scrolls (the d-pad's values): 1 the d-pad, 2 the left stick, 3 the right stick; 96 to 160 is dead
        lvalue = 96;
        uvalue = 160;
        switch (controler_conf.scroll) {
        case 1:
            new.PADLleft = orig.PADLleft;
            new.PADLright = orig.PADLright;
            new.PADLup = orig.PADLup;
            new.PADLdown = orig.PADLdown;
            break;
        case 2:
            if (orig.JOYLx <= lvalue) {
                new.PADLleft = abs(lvalue - orig.JOYLx) * 2;
            }
            if (orig.JOYLx >= uvalue) {
                new.PADLright = abs(orig.JOYLx - uvalue) * 2;
            }
            if (orig.JOYLy <= lvalue) {
                new.PADLup = abs(lvalue - orig.JOYLy) * 2;
            }
            if (orig.JOYLy >= uvalue) {
                new.PADLdown = abs(orig.JOYLy - uvalue) * 2;
            }
            break;
        case 3:
            if (orig.JOYRx <= lvalue) {
                new.PADLleft = abs(lvalue - orig.JOYRx) * 2;
            }
            if (orig.JOYRx >= uvalue) {
                new.PADLright = abs(orig.JOYRx - uvalue) * 2;
            }
            if (orig.JOYRy <= lvalue) {
                new.PADLup = abs(lvalue - orig.JOYRy) * 2;
            }
            if (orig.JOYRy >= uvalue) {
                new.PADLdown = abs(orig.JOYRy - uvalue) * 2;
            }
            break;
        }

        // the five functions, each on its button: 4 to 7 square, circle, triangle, cross; 8 and 9 the stick buttons
        for (i = 0; i < 5; i++) {
            switch (i) {
            case 0:
                v = controler_conf.action;
                or = &new.JOYRb;
                break;
            case 1:
                v = controler_conf.menu;
                or = &new.PADRdown;
                break;
            case 2:
                v = controler_conf.accept;
                or = &new.PADRright;
                break;
            case 3:
                v = controler_conf.cancel;
                or = &new.PADRup;
                break;
            case 4:
                v = controler_conf.delete;
                or = &new.PADRleft;
                break;
            }

            switch (v) {
            case 8:
                *or = orig.JOYLb;
                break;
            case 9:
                *or = orig.JOYRb;
                break;
            case 4:
                *or = orig.PADRleft;
                break;
            case 5:
                *or = orig.PADRright;
                break;
            case 6:
                *or = orig.PADRup;
                break;
            case 7:
                *or = orig.PADRdown;
                break;
            }
        }
        if (new.JOYRb) {
            new.JOYRb = 1;
        }
        if (new.JOYLb) {
            new.JOYLb = 1;
        }
    }

    new.ONPADLleft = new.PADLleft && !p->PADLleft;
    new.ONPADLright = new.PADLright && !p->PADLright;
    new.ONPADLup = new.PADLup && !p->PADLup;
    new.ONPADLdown = new.PADLdown && !p->PADLdown;
    new.ONPADL1 = new.PADL1 && !p->PADL1;
    new.ONPADL2 = new.PADL2 && !p->PADL2;
    new.ONPADRleft = new.PADRleft && !p->PADRleft;
    new.ONPADRright = new.PADRright && !p->PADRright;
    new.ONPADRup = new.PADRup && !p->PADRup;
    new.ONPADRdown = new.PADRdown && !p->PADRdown;
    new.ONPADR1 = new.PADR1 && !p->PADR1;
    new.ONPADR2 = new.PADR2 && !p->PADR2;
    new.ONPADselect = new.PADselect && !p->PADselect;
    new.ONPADstart = new.PADstart && !p->PADstart;
    new.ONJOYLb = new.JOYLb & ~p->JOYLb;
    new.ONJOYRb = new.JOYRb & ~p->JOYRb;

    new.OFFPADLleft = !new.PADLleft && p->PADLleft;
    new.OFFPADLright = !new.PADLright && p->PADLright;
    new.OFFPADLup = !new.PADLup && p->PADLup;
    new.OFFPADLdown = !new.PADLdown && p->PADLdown;
    new.OFFPADL1 = !new.PADL1 && p->PADL1;
    new.OFFPADL2 = !new.PADL2 && p->PADL2;
    new.OFFPADRleft = !new.PADRleft && p->PADRleft;
    new.OFFPADRright = !new.PADRright && p->PADRright;
    new.OFFPADRup = !new.PADRup && p->PADRup;
    new.OFFPADRdown = !new.PADRdown && p->PADRdown;
    new.OFFPADR1 = !new.PADR1 && p->PADR1;
    new.OFFPADR2 = !new.PADR2 && p->PADR2;
    new.OFFPADselect = !new.PADselect && p->PADselect;
    new.OFFPADstart = !new.PADstart && p->PADstart;
    new.OFFJOYLb = ~new.JOYLb & p->JOYLb;
    new.OFFJOYRb = ~new.JOYRb & p->JOYRb;

    if (new.ONPADLleft || new.ONPADLright || new.ONPADLup || new.ONPADLdown || new.ONPADL1 || new.ONPADL2
            || new.ONPADRleft || new.ONPADRright || new.ONPADRup || new.ONPADRdown || new.ONPADR1 || new.ONPADR2
            || new.ONPADselect || new.ONPADstart || new.ONJOYLb || new.ONJOYRb || new.JOYLx < 50 || new.JOYLx >= 207
            || new.JOYLy < 50 || new.JOYLy >= 207 || new.JOYRx < 50 || new.JOYRx >= 207 || new.JOYRy < 50
            || new.JOYRy >= 207) {
        idle_frames = 0;
        if (COVERMOUNT_DEMO == 0) {
            allow_demo = 0;
        }
    }

    memcpy(p, &new, sizeof(*p));
}
