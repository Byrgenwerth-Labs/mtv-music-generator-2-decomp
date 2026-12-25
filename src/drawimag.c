// drawimag.c -- starting the graphics hardware and drawing: rectangles, lines, triangles and textured sprites,
// each sent to the graphics chip as a packet of its own through DMA channel 2.
// The register numbers in the comments are those of Sony's GS manual: 0 PRIM, 1 RGBAQ, 2 ST, 3 UV, 5 XYZ2,
// 6 TEX0_1, 0x14 TEX1_1, 0x18 XYOFFSET_1, 0x40 SCISSOR_1, 0x42 ALPHA_1, 0x47 TEST_1, 0x4C FRAME_1, 0x4E ZBUF_1.
// Positions are in 1/16 pixel; adding 27648 and 30720 puts (0, 0) in the corner of the 640 x 256 screen.
// Zval is the depth: the larger value is in front.

#include "common.h"

u_long128 *base_ptr = NULL;
u_long128 *print_buf = NULL;
u_long128 *gif_base_spr = NULL;
sceGsDBuff db;
int frame_cnt;
sceGifPacket gif_pkt_spr;
sceDmaChan *dmaGIF;
int nr_spr_prims;
int animw;
int animh;
sceGifPacket gif_pkt_tri;
int nr_tri_prims;

/*
================
InitSystem

Resets the vector units, their interfaces, the path to the graphics chip and DMA.
================
*/
void InitSystem(void)
{
    sceDevVif0Reset();
    sceDevVif1Reset();
    sceDevVu0Reset();
    sceDevVu1Reset();
    sceGsResetPath();
    sceDmaReset(1);
}

/*
================
InitGraphics

Sets up the double buffer of 640 x 256 pixels, placed as the player's configuration says, cleared to black.
================
*/
void InitGraphics(void)
{
    sceGsResetGraph(0, 0, 3, 1);    // 3: a PAL picture

    sceGsSetDefDBuff(&db, 0, 640, 256, 3, 49, 1);

    db.disp[0].display.DX = controler_conf.dx;
    db.disp[0].display.DY = controler_conf.dy;
    db.disp[1].display.DX = controler_conf.dx;
    db.disp[1].display.DY = controler_conf.dy;

    db.clear0.rgbaq.R = 0;
    db.clear0.rgbaq.G = 0;
    db.clear0.rgbaq.B = 0;
    db.clear0.rgbaq.Q = 1.0f;
    db.clear1.rgbaq.R = 0;
    db.clear1.rgbaq.G = 0;
    db.clear1.rgbaq.B = 0;
    db.clear1.rgbaq.Q = 1.0f;
}

/*
================
InitDrawImage

Gets the buffers for the packets and the debug text and starts a timer that counts screen lines.
================
*/
void InitDrawImage(void)
{
    if ((gif_base_spr = memalign(64, 32000)) == NULL) {
        // surely __LINE__ and __FILE__, here and below
        printf("ERROR: Not enough memory! line:(%d), file:(%s)\n", 78, "drawimag.c");
        exit(0);
    }

    dmaGIF = sceDmaGetChan(2);

    print_buf = (u_long128 *) ((int) memalign(64, 65536) | 0x20000000);
    if (!print_buf) {
        printf("ERROR: Not enough memory! line:(%d), file:(%s)\n", 88, "drawimag.c");
        exit(0);
    }

    FlushCache(0);

    // T0_MODE of the processor's timer 0 (name from Sony's EE manual): counting, one step a screen line
    *(volatile int *) 0x10000010 = 131;

    base_ptr = memalign(64, 800);
    if (!base_ptr) {
        printf("ERROR: Not enough memory! line:(%d), file:(%s)\n", 100, "drawimag.c");
        exit(0);
    }

    // until the odd field
    while (!sceGsSyncV(0)) {
    }
}

/*
================
FntPrint

Draws a line of debug text at (x, y).
================
*/
void FntPrint(char *s, int x, int y)
{
    sceDevFont(print_buf, x + 128, y + 128, -1, s, 0);
    sceDmaSend(dmaGIF, (void *) ((int) print_buf & 0x0FFFFFFF));
    sceGsSyncPath(0, 0);
}

/*
================
DrawRectCol

Draws a rectangle with a colour for each corner.
================
*/
void DrawRectCol(int x0, int y0, int x1, int y1, int Zval, unsigned char r0, unsigned char g0, unsigned char b0,
        unsigned char r1, unsigned char g1, unsigned char b1, unsigned char r2, unsigned char g2, unsigned char b2,
        unsigned char r3, unsigned char g3, unsigned char b3, int a0, int a1)
{
    sceGifPkInit(&gif_pkt_spr, gif_base_spr);
    sceGifPkReset(&gif_pkt_spr);

    // a tag and its list of registers (PRIM, then colour and position six times), then their values. The
    // last value pads the list
    sceGifPkAddGsData(&gif_pkt_spr, 0xE425800000008001L);
    sceGifPkAddGsData(&gif_pkt_spr, 0xE4141414141410L);

    sceGifPkAddGsData(&gif_pkt_spr, 75);    // PRIM: shaded, blended triangles

    sceGifPkAddGsData(&gif_pkt_spr, r0 | ((long) g0 << 8) | ((long) b0 << 16) | ((long) a0 << 24)
            | 0x3F80000000000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x0 + 27648) | ((long) (y0 + 30720) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkAddGsData(&gif_pkt_spr, r1 | ((long) g1 << 8) | ((long) b1 << 16) | ((long) a0 << 24)
            | 0x3F80000000000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x1 + 27648) | ((long) (y0 + 30720) << 16) | ((long) (Zval << 4) << 32));

    // BUG: the corner (x0, y1) has alpha a0 in the first triangle and a1 in the second
    sceGifPkAddGsData(&gif_pkt_spr, r2 | ((long) g2 << 8) | ((long) b2 << 16) | ((long) a0 << 24)
            | 0x3F80000000000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x0 + 27648) | ((long) (y1 + 30720) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkAddGsData(&gif_pkt_spr, r3 | ((long) g3 << 8) | ((long) b3 << 16) | ((long) a0 << 24)
            | 0x3F80000000000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x1 + 27648) | ((long) (y1 + 30720) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkAddGsData(&gif_pkt_spr, r2 | ((long) g2 << 8) | ((long) b2 << 16) | ((long) a1 << 24)
            | 0x3F80000000000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x0 + 27648) | ((long) (y1 + 30720) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkAddGsData(&gif_pkt_spr, r1 | ((long) g1 << 8) | ((long) b1 << 16) | ((long) a0 << 24)
            | 0x3F80000000000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x1 + 27648) | ((long) (y0 + 30720) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkAddGsData(&gif_pkt_spr, 184619205);
    sceGifPkTerminate(&gif_pkt_spr);

    sceGsSyncPath(0, 0);
    FlushCache(0);
    sceDmaSendN(dmaGIF, (void *) ((int) gif_pkt_spr.pBase & 0x0FFFFFFF), sceGifPkSize(&gif_pkt_spr));
}

/*
================
FT3Packet

Draws a textured triangle with a colour for each corner.
================
*/
void FT3Packet(ALLOCATION *alloc, int x0, int y0, int z0, int x1, int y1, int z1, int x2, int y2, int z2, int s0,
        int t0, int s1, int t1, int s2, int t2, int r0, int g0, int b0, int r1, int g1, int b1, int r2, int g2, int b2)
{
    sceGifPkInit(&gif_pkt_spr, gif_base_spr);
    sceGifPkReset(&gif_pkt_spr);

    sceGifPkAddGsData(&gif_pkt_spr, 0xC4AD800000008001L);
    sceGifPkAddGsData(&gif_pkt_spr, 0xE41341341360L);

    sceGifPkAddGsData(&gif_pkt_spr, 347);    // PRIM: a shaded, textured, blended triangle

    sceGifPkAddGsData(&gif_pkt_spr, (u_int) (alloc->saddr | 0x1C208000) | 0x20000001C0000000L);

    sceGifPkAddGsData(&gif_pkt_spr, s0 | ((long) t0 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, r0 | ((long) g0 << 8) | ((long) b0 << 16) | 0x3F8000007F000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x0 + 27648) | ((long) (y0 + 30720) << 16) | ((long) z0 << 32));

    sceGifPkAddGsData(&gif_pkt_spr, s1 | ((long) t1 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, r1 | ((long) g1 << 8) | ((long) b1 << 16) | 0x3F8000007F000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x1 + 27648) | ((long) (y1 + 30720) << 16) | ((long) z1 << 32));

    sceGifPkAddGsData(&gif_pkt_spr, s2 | ((long) t2 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, r2 | ((long) g2 << 8) | ((long) b2 << 16) | 0x3F8000007F000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x2 + 27648) | ((long) (y2 + 30720) << 16) | ((long) z2 << 32));

    sceGifPkAddGsData(&gif_pkt_spr, 184619205);

    sceGifPkTerminate(&gif_pkt_spr);

    FlushCache(0);
    sceDmaSendN(dmaGIF, (void *) ((int) gif_pkt_spr.pBase & 0x0FFFFFFF), sceGifPkSize(&gif_pkt_spr));
}

/*
================
G4Packet

Draws a shaded quadrilateral as two triangles.
================
*/
void G4Packet(int x0, int y0, int z0, int x1, int y1, int z1, int x2, int y2, int z2, int x3, int y3, int z3, int r0,
        int g0, int b0, int r1, int g1, int b1, int r2, int g2, int b2, int r3, int g3, int b3)
{
    sceGifPkInit(&gif_pkt_spr, gif_base_spr);
    sceGifPkReset(&gif_pkt_spr);

    sceGifPkAddGsData(&gif_pkt_spr, 0xE425800000008001L);
    sceGifPkAddGsData(&gif_pkt_spr, 0xE4141414141410L);

    sceGifPkAddGsData(&gif_pkt_spr, 75);

    sceGifPkAddGsData(&gif_pkt_spr, r0 | ((long) g0 << 8) | ((long) b0 << 16) | 0x3F8000007F000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x0 + 27648) | ((long) (y0 + 30720) << 16) | ((long) z0 << 32));

    sceGifPkAddGsData(&gif_pkt_spr, r1 | ((long) g1 << 8) | ((long) b1 << 16) | 0x3F8000007F000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x1 + 27648) | ((long) (y1 + 30720) << 16) | ((long) z1 << 32));

    sceGifPkAddGsData(&gif_pkt_spr, r2 | ((long) g2 << 8) | ((long) b2 << 16) | 0x3F8000007F000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x2 + 27648) | ((long) (y2 + 30720) << 16) | ((long) z2 << 32));

    sceGifPkAddGsData(&gif_pkt_spr, r2 | ((long) g2 << 8) | ((long) b2 << 16) | 0x3F8000007F000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x2 + 27648) | ((long) (y2 + 30720) << 16) | ((long) z2 << 32));

    sceGifPkAddGsData(&gif_pkt_spr, r3 | ((long) g3 << 8) | ((long) b3 << 16) | 0x3F8000007F000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x3 + 27648) | ((long) (y3 + 30720) << 16) | ((long) z3 << 32));

    sceGifPkAddGsData(&gif_pkt_spr, r1 | ((long) g1 << 8) | ((long) b1 << 16) | 0x3F8000007F000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x1 + 27648) | ((long) (y1 + 30720) << 16) | ((long) z1 << 32));

    sceGifPkAddGsData(&gif_pkt_spr, 184619205);

    sceGifPkTerminate(&gif_pkt_spr);

    FlushCache(0);
    sceDmaSendN(dmaGIF, (void *) ((int) gif_pkt_spr.pBase & 0x0FFFFFFF), sceGifPkSize(&gif_pkt_spr));
}

/*
================
FrameBegin

Shows the frame that was drawn and gets ready to draw the next one.
================
*/
void FrameBegin(void)
{
    static int vbwait = 0;

    sceGsSyncPath(0, 0);

    if (vbwait == 0) {
        sceGsSyncV(0);
        vbwait = 1;
    }
    if (frame_cnt & 1) {
        sceGsSetHalfOffset(&db.draw1, 2048, 2048, 0);
    } else {
        sceGsSetHalfOffset(&db.draw0, 2048, 2048, 0);
    }

    FlushCache(0);
    sceGsSwapDBuff(&db, frame_cnt);
    *(volatile int *) 0x10000000 = 0;    // T0_COUNT: the count of screen lines starts again

    SetAlphaBlend(0);
    frame_cnt++;

    nr_spr_prims = 0;
    nr_tri_prims = 0;
}

/*
================
CDdebug

Shows a line of debug text. With pause, it also waits until the cross button is pressed, and uses that press up.
================
*/
void CDdebug(char *debug_text, int pause)
{
    FrameEnd();
    FrameBegin();
    FntPrint(debug_text, 27904, 31120);
    if (pause) {
        FntPrint("Press X To Continue...", 27904, 31320);
    }
    FrameEnd();
    FrameBegin();

    if (pause) {
        while (!paddata.ONPADRdown) {
            PadRead(&paddata);
        }
        paddata.ONPADRdown = 0;
    }
}

/*
================
FrameEnd

Waits until everything sent has been drawn.
================
*/
void FrameEnd(void)
{
    sceGsSyncPath(0, 0);
}

/*
================
AnimTexturedSprite

Draws a textured rectangle of an animation, whose size is in animw and animh.
================
*/
void AnimTexturedSprite(ANIMINFO *anim, int x, int y, int w, int h, unsigned char r, unsigned char g, unsigned char b,
        int u0, int v0, int u1, int v1, int Zval)
{
    int width;
    int height;

    u1++;
    v1++;

    switch (animw) {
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
    case 8:
        width = 3;
        break;
    default:
        width = 8;
        break;
    }
    switch (animh) {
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
    case 8:
        height = 3;
        break;
    default:
        height = 8;
        break;
    }

    sceGifPkInit(&gif_pkt_spr, gif_base_spr);
    sceGifPkReset(&gif_pkt_spr);
    sceGifPkAddGsData(&gif_pkt_spr, 0x84EB000000008001L);
    sceGifPkAddGsData(&gif_pkt_spr, 1093931872);
    sceGifPkAddGsData(&gif_pkt_spr, 470);    // PRIM: a textured, blended sprite with smoothed edges
    sceGifPkAddGsData(&gif_pkt_spr, anim->vram_saddr | ((long) (animw / 64) << 14) | ((long) width << 26)
            | ((long) height << 30) | 0x2000000400000000L);

    sceGifPkAddGsData(&gif_pkt_spr, u0 | ((long) v0 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | 0x3F8000007F000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x + 27648) | ((long) (y + 30720) << 16) | ((long) (Zval << 4) << 32));
    sceGifPkAddGsData(&gif_pkt_spr, u1 | ((long) v1 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | 0x3F8000007F000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x + w + 27648) | ((long) (y + h + 30720) << 16) | ((long) (Zval << 4) << 32));
    sceGifPkTerminate(&gif_pkt_spr);

    sceGsSyncPath(0, 0);
    FlushCache(0);
    sceDmaSendN(dmaGIF, (void *) ((int) gif_pkt_spr.pBase & 0x0FFFFFFF), sceGifPkSize(&gif_pkt_spr));
    nr_spr_prims++;
}

/*
================
TransTexturedSprite

Draws a see-through textured rectangle.
================
*/
void TransTexturedSprite(ALPHAINFO *alpha, int x, int y, int w, int h, unsigned char r, unsigned char g,
        unsigned char b, int u0, int v0, int u1, int v1, int Zval)
{
    int width;
    int height;

    u1++;
    v1++;

    switch (alpha->w) {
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
    case 8:
        width = 3;
        break;
    default:
        width = 8;
        break;
    }
    switch (alpha->h) {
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
    case 8:
        height = 3;
        break;
    default:
        height = 8;
        break;
    }

    sceGifPkInit(&gif_pkt_spr, gif_base_spr);
    sceGifPkReset(&gif_pkt_spr);
    sceGifPkAddGsData(&gif_pkt_spr, 0x84EB000000008001L);
    sceGifPkAddGsData(&gif_pkt_spr, 1093931872);
    sceGifPkAddGsData(&gif_pkt_spr, 470);    // PRIM: a textured, blended sprite with smoothed edges
    sceGifPkAddGsData(&gif_pkt_spr, alpha->vram_saddr | ((long) (alpha->w / 64) << 14) | ((long) width << 26)
            | ((long) height << 30) | 0x2000000400000000L);

    sceGifPkAddGsData(&gif_pkt_spr, u0 | ((long) v0 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | 0x3F80000080000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x + 27648) | ((long) (y + 30720) << 16) | ((long) (Zval << 4) << 32));
    sceGifPkAddGsData(&gif_pkt_spr, u1 | ((long) v1 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | 0x3F80000080000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x + w + 27648) | ((long) (y + h + 30720) << 16) | ((long) (Zval << 4) << 32));
    sceGifPkTerminate(&gif_pkt_spr);

    sceGsSyncPath(0, 0);
    FlushCache(0);
    sceDmaSendN(dmaGIF, (void *) ((int) gif_pkt_spr.pBase & 0x0FFFFFFF), sceGifPkSize(&gif_pkt_spr));
    nr_spr_prims++;
}

/*
================
TransTexturedSpriteAlpha

Draws a textured rectangle with the given alpha.
================
*/
void TransTexturedSpriteAlpha(ALPHAINFO *alpha, int x, int y, int w, int h, unsigned char r, unsigned char g,
        unsigned char b, int u0, int v0, int u1, int v1, int Zval, int alphaval)
{
    int width;
    int height;

    u1++;
    v1++;

    switch (alpha->w) {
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
    case 8:
        width = 3;
        break;
    default:
        width = 8;
        break;
    }
    switch (alpha->h) {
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
    case 8:
        height = 3;
        break;
    default:
        height = 8;
        break;
    }

    sceGifPkInit(&gif_pkt_spr, gif_base_spr);
    sceGifPkReset(&gif_pkt_spr);
    sceGifPkAddGsData(&gif_pkt_spr, 0x84EB000000008001L);
    sceGifPkAddGsData(&gif_pkt_spr, 1093931872);
    sceGifPkAddGsData(&gif_pkt_spr, 470);    // PRIM: a textured, blended sprite with smoothed edges
    sceGifPkAddGsData(&gif_pkt_spr, alpha->vram_saddr | ((long) (alpha->w / 64) << 14) | ((long) width << 26)
            | ((long) height << 30) | 0x2000000400000000L);

    sceGifPkAddGsData(&gif_pkt_spr, u0 | ((long) v0 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | ((long) alphaval << 24)
            | 0x3F80000000000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x + 27648) | ((long) (y + 30720) << 16) | ((long) (Zval << 4) << 32));
    sceGifPkAddGsData(&gif_pkt_spr, u1 | ((long) v1 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | ((long) alphaval << 24)
            | 0x3F80000000000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x + w + 27648) | ((long) (y + h + 30720) << 16) | ((long) (Zval << 4) << 32));
    sceGifPkTerminate(&gif_pkt_spr);

    sceGsSyncPath(0, 0);
    FlushCache(0);
    sceDmaSendN(dmaGIF, (void *) ((int) gif_pkt_spr.pBase & 0x0FFFFFFF), sceGifPkSize(&gif_pkt_spr));
    nr_spr_prims++;
}

/*
================
TextureFlush

Makes the graphics chip forget the texture data it has buffered.
================
*/
void TextureFlush(void)
{
    sceGifPkInit(&gif_pkt_spr, gif_base_spr);
    sceGifPkReset(&gif_pkt_spr);

    sceGifPkAddGsData(&gif_pkt_spr, 0x1000000000008001L);
    sceGifPkAddGsData(&gif_pkt_spr, 14);

    sceGifPkAddGsData(&gif_pkt_spr, 1);
    sceGifPkAddGsData(&gif_pkt_spr, 63);    // TEXFLUSH
    sceGifPkTerminate(&gif_pkt_spr);

    sceGsSyncPath(0, 0);
    FlushCache(0);
    sceDmaSendN(dmaGIF, (void *) ((int) gif_pkt_spr.pBase & 0x0FFFFFFF), sceGifPkSize(&gif_pkt_spr));
}

/*
================
TransTexturedSprite24

Like TransTexturedSpriteAlpha, for a texture without alpha of its own.
================
*/
void TransTexturedSprite24(ALPHAINFO *alpha, int x, int y, int w, int h, unsigned char r, unsigned char g,
        unsigned char b, int u0, int v0, int u1, int v1, int Zval, int alphavalue)
{
    int width;
    int height;

    u1++;
    v1++;

    switch (alpha->w) {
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
    switch (alpha->h) {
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

    sceGifPkInit(&gif_pkt_spr, gif_base_spr);
    sceGifPkReset(&gif_pkt_spr);
    sceGifPkAddGsData(&gif_pkt_spr, 0x84EB000000008001L);
    sceGifPkAddGsData(&gif_pkt_spr, 1093931872);
    sceGifPkAddGsData(&gif_pkt_spr, 470);    // PRIM: a textured, blended sprite with smoothed edges
    sceGifPkAddGsData(&gif_pkt_spr, alpha->vram_saddr | ((long) (alpha->w / 64) << 14) | ((long) width << 26)
            | ((long) height << 30) | 0x2000000000000000L);

    sceGifPkAddGsData(&gif_pkt_spr, u0 | ((long) v0 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | ((long) alphavalue << 24)
            | 0x3F80000000000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x + 27648) | ((long) (y + 30720) << 16) | ((long) (Zval << 4) << 32));
    sceGifPkAddGsData(&gif_pkt_spr, u1 | ((long) v1 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | ((long) alphavalue << 24)
            | 0x3F80000000000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x + w + 27648) | ((long) (y + h + 30720) << 16) | ((long) (Zval << 4) << 32));
    sceGifPkTerminate(&gif_pkt_spr);

    sceGsSyncPath(0, 0);
    FlushCache(0);
    sceDmaSendN(dmaGIF, (void *) ((int) gif_pkt_spr.pBase & 0x0FFFFFFF), sceGifPkSize(&gif_pkt_spr));
    nr_spr_prims++;
}

/*
================
TexturedSpritePacketOld

Draws a rectangle of a TIM picture.
================
*/
void TexturedSpritePacketOld(TIMINFO *tim, int x, int y, int w, int h, unsigned char r, unsigned char g,
        unsigned char b, int u0, int v0, int u1, int v1, int Zval)
{
    static TIMINFO *timmy = NULL;
    static int storeMode;
    static int width;
    static int height;

    if (timmy != tim) {
        switch (tim->mode) {
        case 0:
            storeMode = 20;
            break;
        case 1:
            storeMode = 19;
            break;
        case 2:
            storeMode = 2;
            break;
        case 3:
            storeMode = 1;
            break;
        }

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
        default:
            width = 8;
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
        default:
            height = 8;
        }
    }
    timmy = tim;

    sceGifPkInit(&gif_pkt_spr, gif_base_spr);
    sceGifPkReset(&gif_pkt_spr);

    sceGifPkAddGsData(&gif_pkt_spr, 0x84EB000000008001L);
    sceGifPkAddGsData(&gif_pkt_spr, 1093931872);

    sceGifPkAddGsData(&gif_pkt_spr, 406);    // PRIM: a textured sprite with smoothed edges, not blended

    sceGifPkAddGsData(&gif_pkt_spr, tim->vram_saddr | ((long) (tim->timW >> 6) << 14) | ((long) storeMode << 20)
            | ((long) width << 26) | ((long) height << 30) | 0x400000000L | ((long) tim->vram_clut_saddr << 37)
            | ((long) tim->clutMode << 51) | 0x2000000000000000L);

    sceGifPkAddGsData(&gif_pkt_spr, u0 | ((long) v0 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | 0x3F8000007F000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x + 27648) | ((long) (y + 30720) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkAddGsData(&gif_pkt_spr, u1 | ((long) v1 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | 0x3F8000007F000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x + w + 27648) | ((long) (y + h + 30720) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkTerminate(&gif_pkt_spr);

    sceGsSyncPath(0, 0);
    FlushCache(0);
    sceDmaSendN(dmaGIF, (void *) ((int) gif_pkt_spr.pBase & 0x0FFFFFFF), sceGifPkSize(&gif_pkt_spr));
}

/*
================
TexturedSpritePacket

Draws a rectangle of a TIM picture as two triangles. The packet draws it a second time, the same way.
================
*/
void TexturedSpritePacket(TIMINFO *tim, int x, int y, int w, int h, unsigned char r, unsigned char g, unsigned char b,
        int u0, int v0, int u1, int v1, int Zval)
{
    static TIMINFO *timmy = NULL;
    static int storeMode;
    static int width;
    static int height;

    u1++;
    v1++;

    if (timmy != tim) {
        switch (tim->mode) {
        case 0:
            storeMode = 20;
            break;
        case 1:
            storeMode = 19;
            break;
        case 2:
            storeMode = 2;
            break;
        case 3:
            storeMode = 1;
            break;
        }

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
        default:
            width = 8;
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
        default:
            height = 8;
        }
    }
    timmy = tim;

    // BUG: u1 and v1 were already raised above
    u1++;
    v1++;

    sceGifPkInit(&gif_pkt_spr, gif_base_spr);
    sceGifPkReset(&gif_pkt_spr);

    sceGifPkAddGsData(&gif_pkt_spr, 0xC4E9800000008002L);
    sceGifPkAddGsData(&gif_pkt_spr, 0xE41341341360L);

    sceGifPkAddGsData(&gif_pkt_spr, 275);    // PRIM: a textured triangle, not blended

    sceGifPkAddGsData(&gif_pkt_spr, tim->vram_saddr | ((long) (tim->timW >> 6) << 14)
            | ((long) storeMode << 20) | ((long) width << 26) | ((long) height << 30) | 0x400000000L
            | ((long) tim->vram_clut_saddr << 37) | ((long) tim->clutMode << 51) | 0x2000000000000000L);

    sceGifPkAddGsData(&gif_pkt_spr, u0 | ((long) v0 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | 0x3F8000007F000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x + 27648) | ((long) (y + 30720) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkAddGsData(&gif_pkt_spr, u1 | ((long) v1 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | 0x3F8000007F000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x + w + 27648) | ((long) (y + h + 30720) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkAddGsData(&gif_pkt_spr, u1 | ((long) v0 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | 0x3F8000007F000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x + w + 27648) | ((long) (y + 30720) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkAddGsData(&gif_pkt_spr, 184619205);

    sceGifPkAddGsData(&gif_pkt_spr, 275);    // PRIM: a textured triangle, not blended

    sceGifPkAddGsData(&gif_pkt_spr, tim->vram_saddr | ((long) (tim->timW >> 6) << 14) | ((long) storeMode << 20)
            | ((long) width << 26) | ((long) height << 30) | 0x400000000L | ((long) tim->vram_clut_saddr << 37)
            | ((long) tim->clutMode << 51) | 0x2000000000000000L);

    sceGifPkAddGsData(&gif_pkt_spr, u0 | ((long) v0 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | 0x3F8000007F000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x + 27648) | ((long) (y + 30720) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkAddGsData(&gif_pkt_spr, u1 | ((long) v1 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | 0x3F8000007F000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x + w + 27648) | ((long) (y + h + 30720) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkAddGsData(&gif_pkt_spr, u0 | ((long) v1 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | 0x3F8000007F000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x + 27648) | ((long) (y + h + 30720) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkAddGsData(&gif_pkt_spr, 184619205);

    sceGifPkTerminate(&gif_pkt_spr);

    sceGsSyncPath(0, 0);
    FlushCache(0);
    sceDmaSendN(dmaGIF, (void *) ((int) gif_pkt_spr.pBase & 0x0FFFFFFF), sceGifPkSize(&gif_pkt_spr));
}

/*
================
LinePacketShaded

Draws a line from colour and alpha 0 to colour and alpha 1.
================
*/
void LinePacketShaded(int x0, int y0, int x1, int y1, int Zval, unsigned char r0, unsigned char g0, unsigned char b0,
        unsigned char r1, unsigned char g1, unsigned char b1, int a0, int a1)
{
    sceGifPkInit(&gif_pkt_spr, gif_base_spr);
    sceGifPkReset(&gif_pkt_spr);

    sceGifPkAddGsData(&gif_pkt_spr, 0x6444800000008001L);
    sceGifPkAddGsData(&gif_pkt_spr, 14947344);

    sceGifPkAddGsData(&gif_pkt_spr, 73);    // PRIM: a shaded, blended line

    sceGifPkAddGsData(&gif_pkt_spr, r0 | ((long) g0 << 8) | ((long) b0 << 16) | ((long) a0 << 24)
            | 0x3F80000000000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x0 + 27648) | ((long) (y0 + 30720) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkAddGsData(&gif_pkt_spr, r1 | ((long) g1 << 8) | ((long) b1 << 16) | ((long) a1 << 24)
            | 0x3F80000000000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x1 + 27648) | ((long) (y1 + 30720) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkAddGsData(&gif_pkt_spr, 184619205);
    sceGifPkTerminate(&gif_pkt_spr);

    sceGsSyncPath(0, 0);
    FlushCache(0);
    sceDmaSendN(dmaGIF, (void *) ((int) gif_pkt_spr.pBase & 0x0FFFFFFF), sceGifPkSize(&gif_pkt_spr));
}

/*
================
Draw_Line_Box

Draws the outline of a rectangle. The corners are in pixels.
================
*/
void Draw_Line_Box(int x0, int y0, int x1, int y1, int Zval, unsigned char r, unsigned char g, unsigned char b, int a)
{
    LinePacketShaded(x0 << 4, y0 << 4, x1 << 4, y0 << 4, Zval, r, g, b, r, g, b, a, a);
    LinePacketShaded(x1 << 4, y0 << 4, x1 << 4, y1 << 4, Zval, r, g, b, r, g, b, a, a);
    LinePacketShaded(x0 << 4, y1 << 4, x1 << 4, y1 << 4, Zval, r, g, b, r, g, b, a, a);
    LinePacketShaded(x0 << 4, y0 << 4, x0 << 4, y1 << 4, Zval, r, g, b, r, g, b, a, a);
}

/*
================
DrawImage

Draws a TIM picture. y and h are in pixels, x and w in steps of two pixels.
================
*/
void DrawImage(TIMINFO *tim, int x, int y, int w, int h, int r, int g, int b)
{
    // BUG: u0 and v0 are the far corner like u1 and v1, so the rectangle is filled from one texel
    TexturedSpritePacket(tim, x << 5, y << 4, w << 5, h << 4, r, g, b, tim->timW << 4, tim->timH << 4, tim->timW << 4,
            tim->timH << 4, 100000);
}

/*
================
DrawRect

Does nothing.
================
*/
void DrawRect(int x, int y, int w, int h, int r0, int g0, int b0)
{
}

/*
================
DrawLine

Does nothing.
================
*/
void DrawLine(int x0, int y0, int x1, int y1, int r0, int g0, int b0, int r1, int g1, int b1)
{
}

/*
================
SetAlphaBlend

Sets how drawing is blended with the screen, and the pixel tests. pixel is the value of the chip's PABE register.
================
*/
void SetAlphaBlend(int pixel)
{
    sceGifPacket a_pkt;

    sceGifPkInit(&a_pkt, base_ptr);
    sceGifPkReset(&a_pkt);

    sceGifPkAddGsData(&a_pkt, 0x1000000000008005L);
    sceGifPkAddGsData(&a_pkt, 14);

    // each pair is a value and the number of the register it goes to
    sceGifPkAddGsData(&a_pkt, 68);    // blend by the source's alpha
    sceGifPkAddGsData(&a_pkt, 66);    // ALPHA_1

    sceGifPkAddGsData(&a_pkt, pixel);
    sceGifPkAddGsData(&a_pkt, 73);    // PABE

    sceGifPkAddGsData(&a_pkt, 1);
    sceGifPkAddGsData(&a_pkt, 74);    // FBA_1

    sceGifPkAddGsData(&a_pkt, 0x7F00008000L);
    sceGifPkAddGsData(&a_pkt, 59);    // TEXA

    sceGifPkAddGsData(&a_pkt, 327709);    // alpha above 1, depth greater or equal
    sceGifPkAddGsData(&a_pkt, 71);        // TEST_1

    sceGifPkTerminate(&a_pkt);

    FlushCache(0);
    sceDmaSendN(dmaGIF, (void *) ((int) a_pkt.pBase & 0x0FFFFFFF), sceGifPkSize(&a_pkt));
    sceGsSyncPath(0, 0);
}

/*
================
wipeScreen

Clears the screen to black, and the depth buffer with it.
================
*/
void wipeScreen(void)
{
    sceGifPacket a_pkt;

    sceGifPkInit(&a_pkt, base_ptr);
    sceGifPkReset(&a_pkt);
    sceGifPkAddGsData(&a_pkt, 0x1000000000008001L);
    sceGifPkAddGsData(&a_pkt, 14);
    // the depth test always passes, so that the rectangle resets the depth buffer; SetAlphaBlend sets it back
    sceGifPkAddGsData(&a_pkt, 196637);
    sceGifPkAddGsData(&a_pkt, 71);    // TEST_1
    sceGifPkTerminate(&a_pkt);
    FlushCache(0);
    sceDmaSendN(dmaGIF, (void *) ((int) a_pkt.pBase & 0x0FFFFFFF), sceGifPkSize(&a_pkt));
    sceGsSyncPath(0, 0);

    RectPacketShaded(0, 0, 10240, 0x1000, 1, 0, 0, 0, 0, 0, 0, 127, 127);

    SetAlphaBlend(0);
}

/*
================
SetScissor

Limits drawing to a rectangle of the screen.
================
*/
void SetScissor(int x1, int y1, int x2, int y2)
{
    sceGifPkInit(&gif_pkt_spr, gif_base_spr);
    sceGifPkReset(&gif_pkt_spr);
    sceGifPkAddGsData(&gif_pkt_spr, 0x1000000000008001L);
    sceGifPkAddGsData(&gif_pkt_spr, 14);
    sceGifPkAddGsData(&gif_pkt_spr, x1 | ((long) x2 << 16) | ((long) y1 << 32) | ((long) y2 << 48));
    sceGifPkAddGsData(&gif_pkt_spr, 64);    // SCISSOR_1
    sceGifPkTerminate(&gif_pkt_spr);
    sceGsSyncPath(0, 0);
    FlushCache(0);
    sceDmaSendN(dmaGIF, (void *) ((int) gif_pkt_spr.pBase & 0x0FFFFFFF), sceGifPkSize(&gif_pkt_spr));
}

/*
================
RectPacketShaded

Draws a rectangle shaded from colour 0 at the top to colour 1 at the bottom.
================
*/
void RectPacketShaded(int x0, int y0, int x1, int y1, int Zval, unsigned char r0, unsigned char g0, unsigned char b0,
        unsigned char r1, unsigned char g1, unsigned char b1, int a0, int a1)
{
    sceGifPkInit(&gif_pkt_spr, gif_base_spr);
    sceGifPkReset(&gif_pkt_spr);

    sceGifPkAddGsData(&gif_pkt_spr, 0xE425800000008001L);
    sceGifPkAddGsData(&gif_pkt_spr, 0xE4141414141410L);

    sceGifPkAddGsData(&gif_pkt_spr, 75);

    sceGifPkAddGsData(&gif_pkt_spr, r0 | ((long) g0 << 8) | ((long) b0 << 16) | ((long) a0 << 24)
            | 0x3F80000000000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x0 + 27648) | ((long) (y0 + 30720) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkAddGsData(&gif_pkt_spr, r0 | ((long) g0 << 8) | ((long) b0 << 16) | ((long) a0 << 24)
            | 0x3F80000000000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x1 + 27648) | ((long) (y0 + 30720) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkAddGsData(&gif_pkt_spr, r1 | ((long) g1 << 8) | ((long) b1 << 16) | ((long) a1 << 24)
            | 0x3F80000000000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x0 + 27648) | ((long) (y1 + 30720) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkAddGsData(&gif_pkt_spr, r1 | ((long) g1 << 8) | ((long) b1 << 16) | ((long) a1 << 24)
            | 0x3F80000000000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x1 + 27648) | ((long) (y1 + 30720) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkAddGsData(&gif_pkt_spr, r1 | ((long) g1 << 8) | ((long) b1 << 16) | ((long) a1 << 24)
            | 0x3F80000000000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x0 + 27648) | ((long) (y1 + 30720) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkAddGsData(&gif_pkt_spr, r0 | ((long) g0 << 8) | ((long) b0 << 16) | ((long) a0 << 24)
            | 0x3F80000000000000L);
    sceGifPkAddGsData(&gif_pkt_spr, (x1 + 27648) | ((long) (y0 + 30720) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkAddGsData(&gif_pkt_spr, 184619205);
    sceGifPkTerminate(&gif_pkt_spr);

    sceGsSyncPath(0, 0);
    FlushCache(0);
    sceDmaSendN(dmaGIF, (void *) ((int) gif_pkt_spr.pBase & 0x0FFFFFFF), sceGifPkSize(&gif_pkt_spr));
}

/*
================
GrabVRAM

Writes what the graphics memory holds at the screen's place to the file test.raw, three bytes a pixel.
================
*/
void GrabVRAM(void)
{
    sceGsStoreImage pTex;
    int file;
    u_long128 *pic;
    PSXCOL *psx;
    PSPCOL *psp;
    int i;

    pic = memalign(16, 1048576);

    FlushCache(0);
    sceGsSetDefStoreImage(&pTex, 2560, 10, 0, 0, 0, 640, 256);
    FlushCache(0);
    sceGsExecStoreImage(&pTex, pic);
    sceGsSyncPath(0, 0);

    psp = (PSPCOL *) pic;
    psx = (PSXCOL *) pic;
    // BUG: converts and writes 0x40000 pixels, more than the 640 x 256 that were read
    for (i = 0; i < 0x40000; i++) {
        psp->r = psx->r;
        psp->g = psx->g;
        psp->b = psx->b;

        psp++;
        psx++;
    }

    file = FileOpenWrite("test.raw");
    FileWrite(file, (char *) pic, 0xC0000);
    FileClose(file);
    FlushCache(0);

    free(pic);
}
