// rendfunc.c -- helpers of the video part: repeated buttons, wave forms, and packets for the graphics chip

#include "common.h"

PAD_SET pad_read;
PAD_SET pad_delay_count;
int render_ot_size;
int render_ot_count;
char *render_data_start[2];
RENDER_OT render_ot;
int rend_s;
int rend_e;
RENDER_TAG *last_tag;
int last_render_type;

/*
================
process_pad_delay

Repeats a button that is held: read_pad gets the pressure once at first, then again each time delay_count has run
down. The harder the button is pressed, the shorter the delay
================
*/
void process_pad_delay(u_int source_pad, int *delay_count, u_int *read_pad)
{
    int pad_d;

    pad_d = (255 - source_pad) / 4;

    if (source_pad == 0) {
        *delay_count = 0;
        *read_pad = 0;
        return;
    }

    if (*delay_count == 0) {
        *read_pad = source_pad;
        *delay_count = pad_d;
    } else if (*delay_count > 0) {
        *delay_count -= source_pad / 8;
        *read_pad = 0;
    } else {
        *read_pad = source_pad;
        *delay_count = pad_d;
    }
}

/*
================
process_pad_repeat

Fills pad_read with the buttons of this frame, repeats included
================
*/
int process_pad_repeat(void)
{
    process_pad_delay(paddata.PADLright, &pad_delay_count.PADLright, &pad_read.PADLright);
    process_pad_delay(paddata.PADLleft, &pad_delay_count.PADLleft, &pad_read.PADLleft);
    process_pad_delay(paddata.PADLup, &pad_delay_count.PADLup, &pad_read.PADLup);
    process_pad_delay(paddata.PADLdown, &pad_delay_count.PADLdown, &pad_read.PADLdown);
    process_pad_delay(paddata.PADL1, &pad_delay_count.PADL1, &pad_read.PADL1);
    process_pad_delay(paddata.PADL2, &pad_delay_count.PADL2, &pad_read.PADL2);
    process_pad_delay(paddata.PADRleft, &pad_delay_count.PADRleft, &pad_read.PADRleft);
    process_pad_delay(paddata.PADRright, &pad_delay_count.PADRright, &pad_read.PADRright);
    process_pad_delay(paddata.PADRup, &pad_delay_count.PADRup, &pad_read.PADRup);
    process_pad_delay(paddata.PADRdown, &pad_delay_count.PADRdown, &pad_read.PADRdown);
    process_pad_delay(paddata.PADR1, &pad_delay_count.PADR1, &pad_read.PADR1);
    process_pad_delay(paddata.PADR2, &pad_delay_count.PADR2, &pad_read.PADR2);
    return 0;
}

/*
================
getsine

The wave forms: x is an angle in radians, the result is between -1 and 1. The "half" ones have 0 in place of what is
negative, the "co" ones are a quarter of a turn ahead
================
*/
inline float getsine(float v)
{
    return sinf(v);
}

/*
================
gethalfsine

A sine with 0 in place of what is negative
================
*/
inline float gethalfsine(float v)
{
    float ret;

    ret = sinf(v);
    if (ret < 0.0f) {
        ret = 0.0f;
    }
    return ret;
}

/*
================
getcos

A sine a quarter of a turn ahead
================
*/
inline float getcos(float v)
{
    return cosf(v);
}

/*
================
gethalfcos

A cosine with 0 in place of what is negative
================
*/
inline float gethalfcos(float v)
{
    float ret;

    ret = cosf(v);
    if (ret < 0.0f) {
        ret = 0.0f;
    }
    return ret;
}

/*
================
gettri

A triangle: up from 0 to 1, down to 0 and on to -1, and up to 0 again
================
*/
inline float gettri(float x)
{
    int quad;
    float section;

    quad = x / 1.570796327;
    section = x - quad * 1.570796327;
    section = section / 1.570796327;
    quad = quad % 4;

    switch (quad) {
    case 0:
        return section;
    case 1:
        return 1.0f - section;
    case 2:
        return -section;
    case 3:
        return -1.0f + section;
    }
    return 0.0f;
}

/*
================
gethalftri

As gettri, with 0 in place of what is negative
================
*/
inline float gethalftri(float x)
{
    float r;

    r = gettri(x);
    if (r < 0.0f) {
        return 0.0f;
    }
    return r;
}

/*
================
getcotri

As gettri, a quarter of a turn ahead
================
*/
inline float getcotri(float x)
{
    int quad;
    float section;

    x += 1.570796327;
    quad = x / 1.570796327;
    section = x - quad * 1.570796327;
    section = section / 1.570796327;
    quad = quad % 4;

    switch (quad) {
    case 0:
        return section;
    case 1:
        return 1.0f - section;
    case 2:
        return -section;
    case 3:
        return -1.0f + section;
    }
    return 0.0f;
}

/*
================
gethalfcotri

As getcotri, with 0 in place of what is negative
================
*/
inline float gethalfcotri(float x)
{
    float r;

    r = getcotri(x);
    if (r < 0.0f) {
        return 0.0f;
    }
    return r;
}

/*
================
getramp

A saw tooth: up from 0 to 1 in the first half, then up from -1 to 0
================
*/
inline float getramp(float x)
{
    int quad;
    float section;

    quad = x / 1.570796327;
    section = x - quad * 1.570796327;
    section = section / 1.570796327;
    quad = quad % 4;

    switch (quad) {
    case 0:
        return section * 0.5f;
    case 1:
        return 0.5 + section * 0.5f;
    case 2:
        return -1.0f + section * 0.5f;
    case 3:
        return -0.5 + section * 0.5f;
    }
    return 0.0f;
}

/*
================
gethalframp

As getramp, with 0 in place of what is negative
================
*/
inline float gethalframp(float x)
{
    float r;

    r = getramp(x);
    if (r < 0.0f) {
        return 0.0f;
    }
    return r;
}

/*
================
getcoramp

As getramp, a quarter of a turn ahead
================
*/
inline float getcoramp(float x)
{
    int quad;
    float section;

    x += 1.570796327;
    quad = x / 1.570796327;
    section = x - quad * 1.570796327;
    section = section / 1.570796327;
    quad = quad % 4;

    switch (quad) {
    case 0:
        return section * 0.5f;
    case 1:
        return 0.5 + section * 0.5f;
    case 2:
        return -1.0f + section * 0.5f;
    case 3:
        return -0.5 + section * 0.5f;
    }
    return 0.0f;
}

/*
================
gethalfcoramp

As getcoramp, with 0 in place of what is negative
================
*/
inline float gethalfcoramp(float x)
{
    float r;

    r = getcoramp(x);
    if (r < 0.0f) {
        return 0.0f;
    }
    return r;
}

/*
================
getsquare

1 for the first half, -1 for the second
================
*/
inline float getsquare(float x)
{
    int quad;

    quad = x / 1.570796327;
    x = x - quad * 1.570796327;
    x = x / 1.570796327;
    quad = quad % 4;

    switch (quad) {
    case 0:
        return 1.0f;
    case 1:
        return 1.0f;
    case 2:
        return -1.0f;
    case 3:
        return -1.0f;
    }
    return 0.0f;
}

/*
================
gethalfsquare

As getsquare, with 0 in place of what is negative
================
*/
inline float gethalfsquare(float x)
{
    float r;

    r = getsquare(x);
    if (r < 0.0f) {
        return 0.0f;
    }
    return r;
}

/*
================
getcosquare

As getsquare, a quarter of a turn ahead
================
*/
inline float getcosquare(float x)
{
    int quad;

    x += 1.570796327;
    quad = x / 1.570796327;
    x = x - quad * 1.570796327;
    x = x / 1.570796327;
    quad = quad % 4;

    switch (quad) {
    case 0:
        return 1.0f;
    case 1:
        return 1.0f;
    case 2:
        return -1.0f;
    case 3:
        return -1.0f;
    }
    return 0.0f;
}

/*
================
gethalfcosquare

As getcosquare, with 0 in place of what is negative
================
*/
inline float gethalfcosquare(float x)
{
    float r;

    r = getcosquare(x);
    if (r < 0.0f) {
        return 0.0f;
    }
    return r;
}

/*
================
getpulse25

High for a quarter of the time
================
*/
inline float getpulse25(float x)
{
    int quad;

    quad = x / 1.570796327;
    x = x - quad * 1.570796327;
    x = x / 1.570796327;
    quad = quad % 4;

    switch (quad) {
    case 0:
        return 1.0f;
    case 1:
        return -1.0f;
    case 2:
        return -1.0f;
    case 3:
        return -1.0f;
    }
    return 0.0f;
}

/*
================
gethalfpulse25

As getpulse25, with 0 in place of what is negative
================
*/
inline float gethalfpulse25(float x)
{
    float r;

    r = getpulse25(x);
    if (r < 0.0f) {
        return 0.0f;
    }
    return r;
}

/*
================
getcopulse25

As getpulse25, a quarter of a turn ahead
================
*/
inline float getcopulse25(float x)
{
    int quad;

    x += 1.570796327;
    quad = x / 1.570796327;
    x = x - quad * 1.570796327;
    x = x / 1.570796327;
    quad = quad % 4;

    switch (quad) {
    case 0:
        return 1.0f;
    case 1:
        return -1.0f;
    case 2:
        return -1.0f;
    case 3:
        return -1.0f;
    }
    return 0.0f;
}

/*
================
gethalfcopulse25

As getcopulse25, with 0 in place of what is negative
================
*/
inline float gethalfcopulse25(float x)
{
    float r;

    r = getcopulse25(x);
    if (r < 0.0f) {
        return 0.0f;
    }
    return r;
}

/*
================
getpulse75

High for three quarters of the time
================
*/
inline float getpulse75(float x)
{
    int quad;

    quad = x / 1.570796327;
    x = x - quad * 1.570796327;
    x = x / 1.570796327;
    quad = quad % 4;

    switch (quad) {
    case 0:
        return 1.0f;
    case 1:
        return 1.0f;
    case 2:
        return 1.0f;
    case 3:
        return -1.0f;
    }
    return 0.0f;
}

/*
================
gethalfpulse75

As getpulse75, with 0 in place of what is negative
================
*/
inline float gethalfpulse75(float x)
{
    float r;

    r = getpulse75(x);
    if (r < 0.0f) {
        return 0.0f;
    }
    return r;
}

/*
================
getcopulse75

As getpulse75, a quarter of a turn ahead
================
*/
inline float getcopulse75(float x)
{
    int quad;

    x += 1.570796327;
    quad = x / 1.570796327;
    x = x - quad * 1.570796327;
    x = x / 1.570796327;
    quad = quad % 4;

    switch (quad) {
    case 0:
        return 1.0f;
    case 1:
        return 1.0f;
    case 2:
        return 1.0f;
    case 3:
        return -1.0f;
    }
    return 0.0f;
}

/*
================
gethalfcopulse75

As getcopulse75, with 0 in place of what is negative
================
*/
inline float gethalfcopulse75(float x)
{
    float r;

    r = getcopulse75(x);
    if (r < 0.0f) {
        return 0.0f;
    }
    return r;
}

/*
================
getnoise

A random number from 0 to 1; x isn't used
================
*/
inline float getnoise(float x)
{
    float r;

    r = rand() % 1000000;
    return r / 1000000.0f;
}

/*
================
CheckRenderPkt

Sends render_pkt off and starts it again if nr_regs more registers don't fit in the scratchpad
================
*/
void CheckRenderPkt(int nr_regs)
{
    if ((int) render_pkt.pCurrent + nr_regs * 8 > 0x70003E80) {
        sceGifPkTerminate(&render_pkt);

        sceGsSyncPath(0, 0);
        FlushCache(0);
        sceDmaSendN(dmaGIF, (void *) ((int) render_pkt.pBase | 0x80000000), sceGifPkSize(&render_pkt));
        sceGsSyncPath(0, 0);
        sceGifPkInit(&render_pkt, render_base);
        sceGifPkReset(&render_pkt);
    }
}

static int oktest = 0;

int current_render = 0;

/*
================
render_gif_init

Starts a new list of packets in the current one of the two buffers
================
*/
void render_gif_init(void)
{
    nr_prims = 0;
    oktest = 1;
    render_ot.tag = (RENDER_TAG *) render_data_start[current_render];
    render_ot_count = 0;

    rend_s = *T0_COUNT;
    last_tag = NULL;
    last_render_type = 0;
}

/*
================
render_gif_finish

Sends the list of packets to the graphics chip and changes to the other buffer. With flag 0 it starts a new list
================
*/
void render_gif_finish(int flag)
{
    u_int addr;

    if (nr_prims) {
        if (oktest != 1) {
            printf("PROBLEM HERE\n");
        } else {
            addr = (u_int) render_data_start[current_render];
            addr |= 0x80000000;    // the scratchpad, for the DMA controller

            sceDmaSendN(dmaGIF, (void *) addr, render_ot_count);

            current_render = (current_render + 1) & 1;
            render_ot.tag = (RENDER_TAG *) render_data_start[current_render];
            render_ot_count = 0;
        }

        if (flag == 0) {
            render_gif_init();
        }
    }
}

/*
================
CheckOTLen

Sends the list of packets off when it has more than 500 units of 16 bytes
================
*/
void CheckOTLen(void)
{
    if (render_ot_count > 500) {
        render_gif_finish(0);
    }
}

/*
================
G3Packet

A triangle of three points of obj_transform in one colour. The clipping tests leave out what is off the screen as a
whole
================
*/
inline void G3Packet(void)
{
    int a;
    int b;
    int c;

    a = scratch_params->a;
    b = scratch_params->b;
    c = scratch_params->c;

    CheckOTLen();

    if (obj_transform[a].screen[2] < 0) {
        return;
    }
    if (obj_transform[b].screen[2] < 0) {
        return;
    }
    if (obj_transform[c].screen[2] < 0) {
        return;
    }

    if (obj_transform[a].screen[2] > clip_planeH) {
        return;
    }
    if (obj_transform[b].screen[2] > clip_planeH) {
        return;
    }
    if (obj_transform[c].screen[2] > clip_planeH) {
        return;
    }

    if (obj_transform[a].screen[0] < 0x6C00 && obj_transform[b].screen[0] < 0x6C00
            && obj_transform[c].screen[0] < 0x6C00) {
        return;
    }
    if (obj_transform[a].screen[1] < 0x7800 && obj_transform[b].screen[1] < 0x7800
            && obj_transform[c].screen[1] < 0x7800) {
        return;
    }
    if (obj_transform[a].screen[0] > 0x9400 && obj_transform[b].screen[0] > 0x9400
            && obj_transform[c].screen[0] > 0x9400) {
        return;
    }
    if (obj_transform[a].screen[1] > 0x8800 && obj_transform[b].screen[1] > 0x8800
            && obj_transform[c].screen[1] > 0x8800) {
        return;
    }

    nr_prims++;

    render_ot.g3->tag = 0x6400000000008001L;
    render_ot.g3->order = 0xE41440;
    render_ot.g3->prim = 0x43;
    render_ot.g3->xyz0.x = obj_transform[a].screen[0];
    render_ot.g3->xyz0.y = obj_transform[a].screen[1];
    render_ot.g3->xyz0.z = obj_transform[a].screen[2];

    render_ot.g3->xyz1.x = obj_transform[b].screen[0];
    render_ot.g3->xyz1.y = obj_transform[b].screen[1];
    render_ot.g3->xyz1.z = obj_transform[b].screen[2];

    render_ot.g3->rgb2.r = scratch_params->polycol[2][0];
    render_ot.g3->rgb2.g = scratch_params->polycol[2][1];
    render_ot.g3->rgb2.b = scratch_params->polycol[2][2];
    render_ot.g3->rgb2.a = scratch_params->alpha;
    render_ot.g3->rgb2.q = 0x3F800000;
    render_ot.g3->xyz2.x = obj_transform[c].screen[0];
    render_ot.g3->xyz2.y = obj_transform[c].screen[1];
    render_ot.g3->xyz2.z = obj_transform[c].screen[2];
    render_ot.g3->end = 0x0B0110C5;
    render_ot.g3++;

    render_ot_count += 4;
}

/*
================
RenderSetTexture

Puts a change of texture into the list of packets
================
*/
inline void RenderSetTexture(TIMINFO *tim)
{
    int storeMode = 0;
    int width;
    int height;

    CheckOTLen();

    switch (tim->timW) {
    case 1024:
        width = 10;
        break;
    case 512:
        width = 9;
        break;
    case 256:
        width = 8;
        break;
    case 128:
        width = 7;
        break;
    case 64:
        width = 6;
        break;
    case 32:
        width = 5;
        break;
    case 16:
        width = 4;
        break;
    default:
        width = 8;
        break;
    }

    switch (tim->timH) {
    case 1024:
        height = 10;
        break;
    case 512:
        height = 9;
        break;
    case 256:
        height = 8;
        break;
    case 128:
        height = 7;
        break;
    case 64:
        height = 6;
        break;
    case 32:
        height = 5;
        break;
    case 16:
        height = 4;
        break;
    default:
        height = 8;
        break;
    }

    switch (tim->mode) {
    case 0:
        storeMode = 0x14;
        break;
    case 1:
        storeMode = 0x13;
        break;
    case 2:
        storeMode = 2;
        break;
    case 3:
        storeMode = 1;
        break;
    }

    render_ot.settex->tag = 0x2400000000008001L;
    render_ot.settex->order = 0xE6;

    render_ot.settex->tex.tbp = tim->vram_saddr;
    render_ot.settex->tex.tbw = tim->timW / 64;
    render_ot.settex->tex.psm = storeMode;
    render_ot.settex->tex.tw = width;
    render_ot.settex->tex.th = height;
    render_ot.settex->tex.tcc = 1;
    render_ot.settex->tex.tfx = 0;
    render_ot.settex->tex.cbp = tim->vram_clut_saddr;
    render_ot.settex->tex.cpsm = tim->clutMode;
    render_ot.settex->tex.csm = 0;
    render_ot.settex->tex.csa = 0;
    render_ot.settex->tex.cld = 1;

    render_ot.settex++;
    render_ot_count += 2;
}

/*
================
GT3Packet

As G3Packet, with a texture
================
*/
inline void GT3Packet(void)
{
    int a;
    int b;
    int c;

    a = scratch_params->a;
    b = scratch_params->b;
    c = scratch_params->c;

    CheckOTLen();

    if (obj_transform[a].screen[2] < 0) {
        return;
    }
    if (obj_transform[b].screen[2] < 0) {
        return;
    }
    if (obj_transform[c].screen[2] < 0) {
        return;
    }

    if (obj_transform[a].screen[2] > clip_planeH) {
        return;
    }
    if (obj_transform[b].screen[2] > clip_planeH) {
        return;
    }
    if (obj_transform[c].screen[2] > clip_planeH) {
        return;
    }

    if (obj_transform[a].screen[0] < 0x6C00 && obj_transform[b].screen[0] < 0x6C00
            && obj_transform[c].screen[0] < 0x6C00) {
        return;
    }
    if (obj_transform[a].screen[1] < 0x7800 && obj_transform[b].screen[1] < 0x7800
            && obj_transform[c].screen[1] < 0x7800) {
        return;
    }
    if (obj_transform[a].screen[0] > 0x9400 && obj_transform[b].screen[0] > 0x9400
            && obj_transform[c].screen[0] > 0x9400) {
        return;
    }
    if (obj_transform[a].screen[1] > 0x8800 && obj_transform[b].screen[1] > 0x8800
            && obj_transform[c].screen[1] > 0x8800) {
        return;
    }

    nr_prims++;

    render_ot.gt3->tag = 0x8400000000008001L;
    render_ot.gt3->order = 0x42142420;
    render_ot.gt3->prim = 0x53;

    render_ot.gt3->st0.s = scratch_params->s2;
    render_ot.gt3->st0.t = scratch_params->t2;
    render_ot.gt3->xyz0.x = obj_transform[c].screen[0];
    render_ot.gt3->xyz0.y = obj_transform[c].screen[1];
    render_ot.gt3->xyz0.z = obj_transform[c].screen[2];
    render_ot.gt3->st1.s = scratch_params->s1;
    render_ot.gt3->st1.t = scratch_params->t1;
    render_ot.gt3->xyz1.x = obj_transform[b].screen[0];
    render_ot.gt3->xyz1.y = obj_transform[b].screen[1];
    render_ot.gt3->xyz1.z = obj_transform[b].screen[2];
    render_ot.gt3->rgb2.r = scratch_params->polycol[2][0];
    render_ot.gt3->rgb2.g = scratch_params->polycol[2][1];
    render_ot.gt3->rgb2.b = scratch_params->polycol[2][2];
    render_ot.gt3->rgb2.a = scratch_params->alpha;
    render_ot.gt3->rgb2.q = 0x3F800000;
    render_ot.gt3->st2.s = scratch_params->s0;
    render_ot.gt3->st2.t = scratch_params->t0;
    render_ot.gt3->xyz2.x = obj_transform[a].screen[0];
    render_ot.gt3->xyz2.y = obj_transform[a].screen[1];
    render_ot.gt3->xyz2.z = obj_transform[a].screen[2];
    render_ot.gt3++;

    render_ot_count += 5;
}

/*
================
G3Line3

The outline of a triangle
================
*/
inline void G3Line3(void)
{
    int a;
    int b;
    int c;

    a = scratch_params->a;
    b = scratch_params->b;
    c = scratch_params->c;

    CheckOTLen();

    if (obj_transform[a].screen[2] < 0) {
        return;
    }
    if (obj_transform[b].screen[2] < 0) {
        return;
    }
    if (obj_transform[c].screen[2] < 0) {
        return;
    }

    if (obj_transform[a].screen[2] > clip_planeH) {
        return;
    }
    if (obj_transform[b].screen[2] > clip_planeH) {
        return;
    }
    if (obj_transform[c].screen[2] > clip_planeH) {
        return;
    }

    if (obj_transform[a].screen[0] < 0x6C00 && obj_transform[b].screen[0] < 0x6C00
            && obj_transform[c].screen[0] < 0x6C00) {
        return;
    }
    if (obj_transform[a].screen[1] < 0x7800 && obj_transform[b].screen[1] < 0x7800
            && obj_transform[c].screen[1] < 0x7800) {
        return;
    }
    if (obj_transform[a].screen[0] > 0x9400 && obj_transform[b].screen[0] > 0x9400
            && obj_transform[c].screen[0] > 0x9400) {
        return;
    }
    if (obj_transform[a].screen[1] > 0x8800 && obj_transform[b].screen[1] > 0x8800
            && obj_transform[c].screen[1] > 0x8800) {
        return;
    }

    nr_prims++;
    render_ot.g3l3->tag = 0x64A5000000008001L;
    render_ot.g3l3->order = 0x414440;
    render_ot.g3l3->prim = 0x14A;
    render_ot.g3l3->xyz0.x = obj_transform[a].screen[0];
    render_ot.g3l3->xyz0.y = obj_transform[a].screen[1];
    render_ot.g3l3->xyz0.z = obj_transform[a].screen[2];
    render_ot.g3l3->xyz1.x = obj_transform[b].screen[0];
    render_ot.g3l3->xyz1.y = obj_transform[b].screen[1];
    render_ot.g3l3->xyz1.z = obj_transform[b].screen[2];
    render_ot.g3l3->xyz2.x = obj_transform[c].screen[0];
    render_ot.g3l3->xyz2.y = obj_transform[c].screen[1];
    render_ot.g3l3->xyz2.z = obj_transform[c].screen[2];
    render_ot.g3l3->rgb3.r = scratch_params->polycol[0][0];
    render_ot.g3l3->rgb3.g = scratch_params->polycol[0][1];
    render_ot.g3l3->rgb3.b = scratch_params->polycol[0][2];
    render_ot.g3l3->rgb3.a = scratch_params->alpha;
    render_ot.g3l3->rgb3.q = 0x3F800000;
    render_ot.g3l3->xyz3.x = obj_transform[a].screen[0];
    render_ot.g3l3->xyz3.y = obj_transform[a].screen[1];
    render_ot.g3l3->xyz3.z = obj_transform[a].screen[2];
    render_ot.g3l3++;

    render_ot_count += 4;
}

/*
================
GLine

A line between two points of obj_transform, in the flat colour of the second
================
*/
void GLine(void)
{
    int a;
    int b;

    a = scratch_params->a;
    b = scratch_params->b;

    CheckOTLen();

    if (obj_transform[a].screen[2] < 0) {
        return;
    }
    if (obj_transform[b].screen[2] < 0) {
        return;
    }

    if (obj_transform[a].screen[2] > clip_planeH) {
        return;
    }
    if (obj_transform[b].screen[2] > clip_planeH) {
        return;
    }

    if (obj_transform[a].screen[0] < 0x6C00 && obj_transform[b].screen[0] < 0x6C00) {
        return;
    }
    if (obj_transform[a].screen[1] < 0x7800 && obj_transform[b].screen[1] < 0x7800) {
        return;
    }
    if (obj_transform[a].screen[0] > 0x9400 && obj_transform[b].screen[0] > 0x9400) {
        return;
    }
    if (obj_transform[a].screen[1] > 0x8800 && obj_transform[b].screen[1] > 0x8800) {
        return;
    }

    nr_prims++;

    render_ot.g2line->tag = 0x4400000000008001L;
    render_ot.g2line->order = 0x4140;
    render_ot.g2line->prim = 0x149;
    render_ot.g2line->xyz0.x = obj_transform[a].screen[0];
    render_ot.g2line->xyz0.y = obj_transform[a].screen[1];
    render_ot.g2line->xyz0.z = obj_transform[a].screen[2];
    render_ot.g2line->rgb1.r = scratch_params->polycol[1][0];
    render_ot.g2line->rgb1.g = scratch_params->polycol[1][1];
    render_ot.g2line->rgb1.b = scratch_params->polycol[1][2];
    render_ot.g2line->rgb1.a = scratch_params->alpha;
    render_ot.g2line->rgb1.q = 0x3F800000;
    render_ot.g2line->xyz1.x = obj_transform[b].screen[0];
    render_ot.g2line->xyz1.y = obj_transform[b].screen[1];
    render_ot.g2line->xyz1.z = obj_transform[b].screen[2];

    render_ot.g2line++;
    render_ot_count += 3;
}

/*
================
dist0

The distance of a point from the origin
================
*/
float dist0(float fx, float fy, float fz)
{
    float t;
    float ix;    // the debug info lists these three; the code doesn't use them
    float iy;    // not used
    float iz;    // not used

    if (fx < 0.0f) {
        fx = -fx;
    }
    if (fy < 0.0f) {
        fy = -fy;
    }
    if (fz < 0.0f) {
        fz = -fz;
    }

    t = fx * fx + fy * fy + fz * fz;
    t = sqrt(t);
    return t;
}

/*
================
render_func_init

Empties the state of the buttons and sets up the two buffers for packets in the scratchpad
================
*/
void render_func_init(void)
{
    memset(&pad_delay_count, 0, sizeof(pad_delay_count));
    memset(&pad_read, 0, sizeof(pad_read));

    render_ot_size = 0x2000;

    render_data_start[0] = (char *) 0x70000000;
    render_data_start[1] = (char *) 0x70002000;
    memset(render_data_start[0], 0, render_ot_size);
    memset(render_data_start[1], 0, render_ot_size);
    current_render = 0;

    render_ot.tag = (RENDER_TAG *) render_data_start[current_render];

    render_ot_count = 0;
}
