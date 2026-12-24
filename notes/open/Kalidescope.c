// Kalidescope, of render.c: open. 9 of 309 instructions differ.
// The nine are in one statement, the corner in the middle: the original adds 30720 to `py0 << 4` when the function runs, here the
// whole value is a constant. w, h, sides, r, g, b, a and Zval aren't in the debug info, and their names are ours: the original
// doesn't fold their values, so they were variables. Tried: about 60 forms.

#include "common.h"

/*
================
Kalidescope

Fills the screen with the same slice of the picture eight times, each second one mirrored: triangles from the middle
to the edge
================
*/
void Kalidescope(void)
{
    static float spin = 0.0f;
    int px0;
    int py0;
    int px1;
    int py1;
    int px2;
    int py2;
    int ppx = 0;
    int ppy = 0;
    float x;
    int i;
    int px;
    int py;
    int vaddr;
    int w = 320;    // this and the next seven are not in the debug info, but the code has them as variables
    int h = 100;
    int sides = 8;
    int r = 128;
    int g = 128;
    int b = 128;
    int a = 127;
    int Zval = 60000;
    int u0 = 0;
    int v0 = 0;
    int u1 = 0;
    int v1 = 0;
    int u2 = 0;
    int v2 = 0;

    vaddr = (frame_cnt & 1) ? 2560 : 0;

    copy_screen(vaddr, render_vram_alloc->saddr);

    vaddr = render_vram_alloc->saddr;

    x = spin;
    for (i = 0; i <= sides; i++) {
        x = x + 6.284 / sides;

        px = sin(x) * w;
        py = cos(x) * h;

        px0 = w;
        py0 = h;

        // each corner is moved out to the edge of the screen
        px1 = px0 + px;
        py1 = py0 + py;
        if (px1 < px0) {
            px1 = 0;
        }
        if (px1 > px0) {
            px1 = 639;
        }
        if (py1 < py0) {
            py1 = 0;
        }
        if (py1 > py0) {
            py1 = 199;
        }

        px2 = px0 + ppx;
        py2 = py0 + ppy;
        if (px2 < px0) {
            px2 = 0;
        }
        if (px2 > px0) {
            px2 = 639;
        }
        if (py2 < py0) {
            py2 = 0;
        }
        if (py2 > py0) {
            py2 = 199;
        }

        if (i == 1) {
            u0 = px0 << 4;
            v0 = py0 << 4;
            u1 = px1 << 4;
            v1 = py1 << 4;
            u2 = px2 << 4;
            v2 = py2 << 4;
        } else if (i != 0) {
            sceGifPkInit(&gif_pkt_spr, gif_base_spr);
            sceGifPkReset(&gif_pkt_spr);
            sceGifPkAddGsData(&gif_pkt_spr, 0xC4E9800000008001L);
            sceGifPkAddGsData(&gif_pkt_spr, 0xE41341341360L);
            sceGifPkAddGsData(&gif_pkt_spr, 339);    // PRIM: a textured, blended triangle
            sceGifPkAddGsData(&gif_pkt_spr, vaddr | (10 << 14) | (10 << 26) | (10L << 30) | 0x400000000L
            | 0x2000000000000000L);

            sceGifPkAddGsData(&gif_pkt_spr, u0 | ((long) v0 << 16));
            sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | ((long) a << 24)
                    | (0x3F800000L << 32));
            sceGifPkAddGsData(&gif_pkt_spr, ((px0 << 4) + 27648) | ((long) ((py0 << 4) + 30720) << 16)
                    | ((long) (Zval << 4) << 32));

            if (i & 1) {
                sceGifPkAddGsData(&gif_pkt_spr, u1 | ((long) v1 << 16));
                sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | ((long) a << 24)
                        | (0x3F800000L << 32));
                sceGifPkAddGsData(&gif_pkt_spr, ((px1 << 4) + 27648) | ((long) ((py1 << 4) + 30720) << 16)
                        | ((long) (Zval << 4) << 32));

                sceGifPkAddGsData(&gif_pkt_spr, u2 | ((long) v2 << 16));
                sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | ((long) a << 24)
                        | (0x3F800000L << 32));
                sceGifPkAddGsData(&gif_pkt_spr, ((px2 << 4) + 27648) | ((long) ((py2 << 4) + 30720) << 16)
                        | ((long) (Zval << 4) << 32));
            } else {
                sceGifPkAddGsData(&gif_pkt_spr, u1 | ((long) v1 << 16));
                sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | ((long) a << 24)
                        | (0x3F800000L << 32));
                sceGifPkAddGsData(&gif_pkt_spr, ((px2 << 4) + 27648) | ((long) ((py2 << 4) + 30720) << 16)
                        | ((long) (Zval << 4) << 32));

                sceGifPkAddGsData(&gif_pkt_spr, u2 | ((long) v2 << 16));
                sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | ((long) a << 24)
                        | (0x3F800000L << 32));
                sceGifPkAddGsData(&gif_pkt_spr, ((px1 << 4) + 27648) | ((long) ((py1 << 4) + 30720) << 16)
                        | ((long) (Zval << 4) << 32));
            }

            sceGifPkAddGsData(&gif_pkt_spr, 0x0B0110C5);
            sceGsSyncPath(0, 0);
            FlushCache(0);
            sceDmaSendN(dmaGIF, (void *) ((int) gif_pkt_spr.pBase & 0x0FFFFFFF), sceGifPkSize(&gif_pkt_spr));
        }

        ppx = px;
        ppy = py;
    }
}
