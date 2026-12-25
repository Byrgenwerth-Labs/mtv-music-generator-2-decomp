// disp.c -- shows a movie's pictures: the interrupt handler that sends a decoded frame to the graphics chip, by fields
//
// The numbers in sceGifPkAddGsAD(&packet, NUMBER, value) are those of the graphics chip's registers in Sony's manual:
// 0 PRIM, 1 RGBAQ, 3 UV, 5 XYZ2, 6 TEX0_1, 20 TEX1_1, 63 TEXFLUSH, 80 BITBLTBUF, 81 TRXPOS, 82 TRXREG, 83 TRXDIR.

#include "common.h"

// a register of the graphics chip, with the name of Sony's manual
#define GS_CSR ((volatile u_long *) 0x12001000)

int isCountVblank = 0;
int vblankCount = 0;
int isFrameEnd = 0;
volatile int oddeven = 0;    // volatile: loaded as a word where only a short is needed, and set in an interrupt handler
int handler_error = 0;

/*
================
clearGsMem

Fills the graphics memory of both frames with a colour
================
*/
void clearGsMem(int r, int g, int b, int disp_width, int disp_height)
{
    u_long giftag_clear[2] = { 0x1000000000008000L, 14 };    // one register, by address and data; the last one
    sceGifPacket packet;
    u_long128 *packetBase;
    sceDmaChan *dmaGif;

    packetBase = memalign(96, 16);

    dmaGif = sceDmaGetChan(2);

    *(u_long128 *) &db.giftag0 = 0;
    db.giftag0.NLOOP = 8;
    db.giftag0.EOP = 1;
    db.giftag0.NREG = 1;
    db.giftag0.REGS0 = 14;

    sceGsSetDefDrawEnv(&db.draw0, 0, (short) disp_width, ((disp_height / 2 + 31) / 32 + (disp_height + 31) / 32) * 64,
            0, 0);

    *(u_long *) &db.draw0.xyoffset1 = 0;

    FlushCache(0);
    sceGsSyncPath(0, 0);
    sceGsPutDrawEnv(&db.giftag0);

    sceGifPkInit(&packet, packetBase);
    sceGifPkReset(&packet);

    sceGifPkEnd(&packet, 0, 0, 0);

    sceGifPkOpenGifTag(&packet, *(u_long128 *) giftag_clear);
    sceGifPkAddGsAD(&packet, 0, 6);

    sceGifPkAddGsAD(&packet, 1, r | (long) g << 8 | (long) b << 16);
    sceGifPkAddGsAD(&packet, 5, 0);

    sceGifPkAddGsAD(&packet, 5, (long) (640 << 4) | (long) (2400 << 4) << 16);

    sceGifPkCloseGifTag(&packet);

    sceGifPkTerminate(&packet);

    FlushCache(0);
    sceGsSyncPath(0, 0);
    sceDmaSend(dmaGif, packet.pBase);
    sceGsSyncPath(0, 0);

    free(packetBase);
}

/*
================
setImageTag

Makes the DMA tags that show a field of a decoded frame: index 0 sends the frame to the graphics memory, in blocks of
16 by 16 pixels, and draws the first field; index 1 draws the second field
================
*/
void setImageTag(u_int *tags, void *image, int index, int image_w, int image_h)
{
    u_int dbp;
    u_int dbw;
    u_int dpsm;
    u_int dir;
    u_int dsax;
    u_int dsay;
    u_int rrw;
    u_int rrh;
    u_int xdir;
    int mbx = image_w >> 4;
    int mby = image_h >> 4;
    int i;
    int j;
    Rect tex;
    Rect poly;
    sceGifPacket packet;
    u_long giftag[2] = { 0x1000000000000000L, 14 };
    u_long giftag_eop[2] = { 0x1000000000008000L, 14 };
    u_long *tag;

    sceGifPkInit(&packet, UncAddr(tags));
    sceGifPkReset(&packet);

    if (index == 0) {
        dbp = 0x1400;
        dbw = 10;
        dpsm = 0;

        dir = 0;
        dsax = 0;
        dsay = 0;

        rrw = 16;
        rrh = 16;

        xdir = 0;

        sceGifPkCnt(&packet, 0, 0, 0);

        sceGifPkOpenGifTag(&packet, *(u_long128 *) giftag);
        sceGifPkAddGsAD(&packet, 80, (long) dbp << 32 | (long) dbw << 48 | (long) dpsm << 56);

        sceGifPkAddGsAD(&packet, 82, rrw | (long) rrh << 32);
        sceGifPkCloseGifTag(&packet);

        for (i = 0; i < mbx; i++) {
            for (j = 0; j < mby; j++) {
                sceGifPkCnt(&packet, 0, 0, 0);

                sceGifPkOpenGifTag(&packet, *(u_long128 *) giftag);
                sceGifPkAddGsAD(&packet, 81,
                        (long) (i * 16 + dsax) << 32 | (long) (j * 16 + dsay) << 48);

                sceGifPkAddGsAD(&packet, 83, xdir);
                sceGifPkCloseGifTag(&packet);

                tag = (u_long *) sceGifPkReserve(&packet, 4);
                *tag = 0x800000000000040L;
                tag[1] = 0;

                sceGifPkRef(&packet, DmaAddr(image), 64, 0, 0, 0);
                image = (char *) image + 16 * 16 * 4;
            }
        }
    }

    tex.x = 8;
    tex.y = 8;
    tex.w = image_w << 4;
    tex.h = image_h << 4;

    poly.x = (2048 - 320) << 4;    // in 16ths of a pixel; 2048 is the middle of the screen
    poly.y = (2048 - 120) << 4;
    poly.w = 640 << 4;
    poly.h = 240 << 4;

    sceGifPkEnd(&packet, 0, 0, 0);

    sceGifPkOpenGifTag(&packet, *(u_long128 *) giftag_eop);
    sceGifPkAddGsAD(&packet, 63, 0);
    sceGifPkAddGsAD(&packet, 20, 96);

    // where the frame is: 640 pixels wide
    sceGifPkAddGsAD(&packet, 6, 0x1400L | 10L << 14 | 10L << 26 | 10L << 30 | 1L << 35);

    sceGifPkAddGsAD(&packet, 0, 278);

    sceGifPkAddGsAD(&packet, 3, tex.x | (long) tex.y << 16);
    sceGifPkAddGsAD(&packet, 5, poly.x | (long) poly.y << 16);
    sceGifPkAddGsAD(&packet, 3, (tex.x + tex.w) | (long) (tex.y + tex.h) << 16);

    sceGifPkAddGsAD(&packet, 5, (poly.x + poly.w) | (long) (poly.y + poly.h) << 16);

    sceGifPkCloseGifTag(&packet);

    sceGifPkTerminate(&packet);
}

/*
================
vblankHandler

Runs at each vertical blank. Shows the first field of the oldest frame when an even field starts and its second field
when an odd one starts
================
*/
int vblankHandler(int val)
{
    sceDmaChan *dmaGif_loadimage = sceDmaGetChan(2);

    oddeven = *GS_CSR >> 13 & 1;    // the field

    if (isCountVblank) {
        VoTag *tag;

        vblankCount++;

        handler_error = sceGsSyncPath(1, 0);
        if (handler_error == 0) {
            tag = voBufGetTag(&voBuf);
            if (!tag) {
                frd++;    // no frame is ready
                EI();
                return 0;
            }

            sceGsSetHalfOffset(oddeven & 1 ? UncAddr(&db.draw1) : UncAddr(&db.draw0), 2048, 2048, oddeven ^ 1);

            if (oddeven == 0 && tag->status == 2) {
                sceGsSwapDBuff(&db, 0);

                sceGsSyncPath(0, 0);
                sceDmaSend(dmaGif_loadimage, &tag->v);

                tag->status = 1;
            } else if (oddeven == 1 && tag->status == 1) {
                sceGsSwapDBuff(&db, 1);

                sceGsSyncPath(0, 0);
                sceDmaSend(dmaGif_loadimage, &tag->v[1]);

                tag->status = 0;

                isFrameEnd = 1;
            }
        }
    }
    ExitHandler();
    return 0;
}

/*
================
handler_endimage

Runs when a transfer to the graphics chip ends. After a frame's second field, takes the frame off the queue
================
*/
int handler_endimage(int val)
{
    if (isFrameEnd) {
        voBufDecCount(&voBuf);
        isFrameEnd = 0;
    }
    ExitHandler();
    return 0;
}

/*
================
startDisplay

Lets vblankHandler show frames, from the next field of the other kind than waitEven on
================
*/
void startDisplay(int waitEven)
{
    while (sceGsSyncV(0) == waitEven) {
    }

    frd = 0;
    isCountVblank = 1;
    vblankCount = 0;
}

/*
================
endDisplay

Stops vblankHandler from showing frames, and sets the count of the missing ones back to 0
================
*/
void endDisplay(void)
{
    isCountVblank = 0;
    frd = 0;
}
