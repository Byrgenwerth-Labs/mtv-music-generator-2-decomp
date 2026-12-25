// jfont.c -- the bitmap fonts: loading a font file, sending its texture to VRAM and drawing strings with it

#include "common.h"

u_long128 *sprite_base = NULL;
u_int font_vram_saddr = 0;
sceGifPacket sprite_packet;
u_long128 *sprite_base_ptr;
sceDmaChan *sprite_dma;
sceGifPacket sprite_pkt;
FONTHEADER fh;
FONTDETAIL *fd;

/*
================
FontInit

Gets the buffer for the sprite packets and the GIF DMA channel.
================
*/
void FontInit(void)
{
    sprite_base = memalign(64, 1600);
    sprite_dma = sceDmaGetChan(2);
}

/*
================
FontLoad

Reads a font from the WAD into fontinfo and builds the table from character code to glyph. With flag 0 the glyphs
are '!' and up in order; with flag 1 each glyph says which character it is.
================
*/
void FontLoad(char *filename, FONTINFO *fontinfo, int flag)
{
    int fsize;
    int size;
    int i;
    int j;

    fontinfo->char_info = NULL;
    fontinfo->texture_info = NULL;
    fontinfo->vram_addr = 0;
    fontinfo->r = 127;
    fontinfo->g = 127;
    fontinfo->b = 127;
    fontinfo->a = 127;
    fontinfo->nr_chars = 0;
    fontinfo->texture_w = 0;
    fontinfo->texture_h = 0;
    for (i = 0; i < 256; i++) {
        fontinfo->index[i] = -1;
    }

    fsize = WadPositionFile(filename);
    WadReadFile((char *) &fh, 12);
    if (fh.nr_chars == 0) {
        return;
    }
    fontinfo->nr_chars = fh.nr_chars;
    fontinfo->texture_w = fh.texture_w;
    fontinfo->texture_h = fh.texture_h;

    size = fh.nr_chars * 20;
    fontinfo->char_info = memalign(64, size);
    if (!fontinfo->char_info) {
        return;
    }
    WadReadFile((char *) fontinfo->char_info, size);

    size = fh.texture_w * fh.texture_h * 4;
    fontinfo->texture_info = memalign(64, size);
    if (!fontinfo->texture_info) {
        return;
    }
    WadReadFile((char *) fontinfo->texture_info, size);

    // white, with the alpha of the file
    for (i = 0; i < fh.texture_w * fh.texture_h; i++) {
        fontinfo->texture_info[i] &= ~0xFFFFFF;
        fontinfo->texture_info[i] += 0xFFFFFF;
    }

    // BUG: meant to clear index[i]; j was never set, so one unknown element is written 256 times
    for (i = 0; i < 256; i++) {
        fontinfo->index[j] = 0;
    }

    if (flag == 0) {
        for (i = '!'; i < 256; i++) {
            fontinfo->index[i] = i - '!';
        }
    } else if (flag == 1) {
        for (i = 0; i < fontinfo->nr_chars; i++) {
            j = fontinfo->char_info[i].the_char;
            if (j >= 0 && j < 256) {
                fontinfo->index[j] = i;
            }
        }
    }

    printf("### FONTLOAD: LOADED [%s] CHARS = %d\n", filename, fh.nr_chars);
}

/*
================
FontSelect

Frees the VRAM of the font selected before and sends this font's texture there, in four strips.
================
*/
void FontSelect(FONTINFO *fontinfo)
{
    ALLOCATION *alloc;
    sceGsLoadImage theTexture;
    u_int p;
    u_int i;
    u_int height;

    if (font_vram_saddr) {
        FreeVRAM(font_vram_saddr);
        font_vram_saddr = 0;
    }

    alloc = AllocVRAM(fontinfo->texture_w * fontinfo->texture_h / 64, 5);
    if (!alloc) {
        return;
    }
    fontinfo->vram_addr = alloc->saddr;
    font_vram_saddr = alloc->saddr;

    height = fontinfo->texture_h / 4;
    for (i = 0; i < fontinfo->texture_h; i += height) {
        sceGsSetDefLoadImage(&theTexture, font_vram_saddr, fontinfo->texture_w >> 6, 0, 0, i, fontinfo->texture_w,
                height);
        FlushCache(0);
        p = (u_int) &fontinfo->texture_info[i * fontinfo->texture_w];
        sceGsExecLoadImage(&theTexture, (u_long128 *) p);
        sceGsSyncPath(0, 0);
    }
}

/*
================
FontColour

Sets the colour the font is drawn in, at three quarters of the given values, and full alpha.
================
*/
void FontColour(FONTINFO *fontinfo, int r, int g, int b)
{
    fontinfo->r = r * 0.75;
    fontinfo->g = g * 0.75;
    fontinfo->b = b * 0.75;
    fontinfo->a = 127;
}

/*
================
FontColourAlpha

As FontColour, with the alpha given.
================
*/
void FontColourAlpha(FONTINFO *fontinfo, int r, int g, int b, int a)
{
    fontinfo->r = r * 0.75;
    fontinfo->g = g * 0.75;
    fontinfo->b = b * 0.75;
    fontinfo->a = a;
}

/*
================
FontBackground

Draws a rectangle shaded from one colour at the top to another at the bottom, in screen units of 1/16 pixel.
================
*/
void FontBackground(int x0, int y0, int x1, int y1, int Zval, unsigned char r0, unsigned char g0, unsigned char b0,
        unsigned char r1, unsigned char g1, unsigned char b1, int a0, int a1)
{
    // a GIF tag and GS register values
    sceGifPkInit(&sprite_pkt, sprite_base);
    sceGifPkReset(&sprite_pkt);
    sceGifPkAddGsData(&sprite_pkt, 0xE425800000008001L);
    sceGifPkAddGsData(&sprite_pkt, 0xE4141414141410L);
    sceGifPkAddGsData(&sprite_pkt, 0x4B);
    sceGifPkAddGsData(&sprite_pkt, r0 | ((long) g0 << 8) | ((long) b0 << 16) | ((long) a0 << 24) | 0x3F80000000000000L);
    sceGifPkAddGsData(&sprite_pkt, (x0 + 27648) | ((long) (y0 + 30720) << 16) | ((long) (Zval << 4) << 32));
    sceGifPkAddGsData(&sprite_pkt, r0 | ((long) g0 << 8) | ((long) b0 << 16) | ((long) a0 << 24) | 0x3F80000000000000L);
    sceGifPkAddGsData(&sprite_pkt, (x1 + 27648) | ((long) (y0 + 30720) << 16) | ((long) (Zval << 4) << 32));
    sceGifPkAddGsData(&sprite_pkt, r1 | ((long) g1 << 8) | ((long) b1 << 16) | ((long) a1 << 24) | 0x3F80000000000000L);
    sceGifPkAddGsData(&sprite_pkt, (x0 + 27648) | ((long) (y1 + 30720) << 16) | ((long) (Zval << 4) << 32));
    sceGifPkAddGsData(&sprite_pkt, r1 | ((long) g1 << 8) | ((long) b1 << 16) | ((long) a1 << 24) | 0x3F80000000000000L);
    sceGifPkAddGsData(&sprite_pkt, (x1 + 27648) | ((long) (y1 + 30720) << 16) | ((long) (Zval << 4) << 32));
    sceGifPkAddGsData(&sprite_pkt, r1 | ((long) g1 << 8) | ((long) b1 << 16) | ((long) a1 << 24) | 0x3F80000000000000L);
    sceGifPkAddGsData(&sprite_pkt, (x0 + 27648) | ((long) (y1 + 30720) << 16) | ((long) (Zval << 4) << 32));
    sceGifPkAddGsData(&sprite_pkt, r0 | ((long) g0 << 8) | ((long) b0 << 16) | ((long) a0 << 24) | 0x3F80000000000000L);
    sceGifPkAddGsData(&sprite_pkt, (x1 + 27648) | ((long) (y0 + 30720) << 16) | ((long) (Zval << 4) << 32));
    sceGifPkAddGsData(&sprite_pkt, 0xB0110C5);
    sceGifPkTerminate(&sprite_pkt);
    sceGsSyncPath(0, 0);
    FlushCache(0);
    sceDmaSendN(sprite_dma, (void *) ((int) sprite_pkt.pBase & 0x0FFFFFFF), sceGifPkSize(&sprite_pkt));
}

/*
================
FontSpriteAlpha

Draws one rectangle of the selected font's texture as a sprite. Positions, sizes and texture coordinates are in
sixteenths.
================
*/
void FontSpriteAlpha(FONTINFO *fontinfo, int x, int y, int z, int w, int h, int r, int g, int b, int u0, int v0, int u1,
        int v1, int alpha)
{
    static int storeMode;
    static int width;
    static int height;

    storeMode = 0;
    switch (fontinfo->texture_w) {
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
        break;
    }
    switch (fontinfo->texture_h) {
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
        break;
    }
    // one pixel less in height
    h -= 16;
    v1 -= 16;

    sceGifPkInit(&sprite_pkt, sprite_base);
    sceGifPkReset(&sprite_pkt);
    sceGifPkAddGsData(&sprite_pkt, 0x84EB000000008001L);
    sceGifPkAddGsData(&sprite_pkt, 0x41341360);
    sceGifPkAddGsData(&sprite_pkt, 0x1D6);
    sceGifPkAddGsData(&sprite_pkt, font_vram_saddr | ((long) (fontinfo->texture_w / 64) << 14)
            | ((long) storeMode << 20) | ((long) width << 26) | ((long) height << 30) | 0x2000000400000000L);
    sceGifPkAddGsData(&sprite_pkt, u0 | ((long) v0 << 16));
    sceGifPkAddGsData(&sprite_pkt, r | ((long) g << 8) | ((long) b << 16) | ((long) alpha << 24) | 0x3F80000000000000L);
    sceGifPkAddGsData(&sprite_pkt, (x + 27648) | ((long) (y + 30720) << 16) | ((long) z << 32));
    sceGifPkAddGsData(&sprite_pkt, u1 | ((long) v1 << 16));
    sceGifPkAddGsData(&sprite_pkt, r | ((long) g << 8) | ((long) b << 16) | ((long) alpha << 24) | 0x3F80000000000000L);
    sceGifPkAddGsData(&sprite_pkt, (x + w + 27648) | ((long) (y + h + 30720) << 16) | ((long) z << 32));
    sceGifPkTerminate(&sprite_pkt);

    sceGsSyncPath(0, 0);
    FlushCache(0);
    sceDmaSendN(sprite_dma, (void *) ((int) sprite_pkt.pBase & 0x0FFFFFFF), sceGifPkSize(&sprite_pkt));
}

/*
================
FontPrint

Draws the string at x, y if draw_it is set, and returns its width. A fixedwidth above 0 centres every character
in a cell of that width. A character that the font lacks is a gap, like the space.
================
*/
int FontPrint(FONTINFO *fontinfo, char *the_string, int x, int y, int z, int draw_it, float scale, int fixedwidth)
{
    int i;
    int j;
    int asc;
    int w;
    int h;
    int cx;
    int cy;
    int cw;
    int ch;
    int fontwidth;

    fontwidth = 0;
    for (i = 0; i < strlen(the_string); i++) {
        asc = the_string[i];
        if (asc < 0) {
            asc += 256;
        }
        j = fontinfo->index[asc];

        if (j >= fontinfo->nr_chars || j < 0 || the_string[i] == ' ') {
            x = x + scale * 6.0f;
            fontwidth = fontwidth + scale * 6.0f;
        } else {
            w = fontinfo->char_info[j].w * scale;
            h = fontinfo->char_info[j].h * scale;
            cx = fontinfo->char_info[j].x;
            cy = fontinfo->char_info[j].y;
            cw = fontinfo->char_info[j].w + 1;
            ch = fontinfo->char_info[j].h + 1;

            if (fixedwidth > 0) {
                x += (fixedwidth - w) / 2;
            }

            if (draw_it) {
                FontSpriteAlpha(fontinfo, x << 4, y << 4, z << 4, w << 4, h << 4, fontinfo->r, fontinfo->g,
                        fontinfo->b, cx << 4, cy << 4, (cx + cw) << 4, (cy + ch) << 4, fontinfo->a);
            }

            if (fixedwidth > 0) {
                x += fixedwidth - (fixedwidth - w) / 2 + 1;
                fontwidth += fixedwidth + 1;
            } else {
                x += w + 2;
                fontwidth += w + 2;
            }
        }
    }
    return fontwidth;
}

/*
================
FontDraw

Draws the string and returns its width.
================
*/
int FontDraw(FONTINFO *fontinfo, char *the_string, int x, int y, int z, float scale, int fixedwidth)
{
    return FontPrint(fontinfo, the_string, x, y, z, 1, scale, fixedwidth);
}

/*
================
FontDrawBackGround

Draws the string over a rectangle of the given colour and returns the string's width. yoffset1 and yoffset2 move
the rectangle's top and bottom.
================
*/
int FontDrawBackGround(FONTINFO *fontinfo, char *the_string, int x, int y, int z, float scale, int fixedwidth,
        int backr, int backg, int backb, int backa, int yoffset1, int yoffset2)
{
    int w;
    int h;

    w = FontWidth(fontinfo, the_string, scale, fixedwidth) + 4;
    h = fontinfo->char_info->h;
    FontBackground((x - 2) << 4, (y + yoffset1) << 4, (x - 2 + w) << 4, (y + yoffset2 + h) << 4, z, backr, backg,
            backb, backr, backg, backb, backa, backa);
    return FontPrint(fontinfo, the_string, x, y, z + 1, 1, scale, fixedwidth);
}

/*
================
FontWidth

Returns the width of the string without drawing it.
================
*/
int FontWidth(FONTINFO *fontinfo, char *the_string, float scale, int fixedwidth)
{
    return FontPrint(fontinfo, the_string, 0, 0, 0, 0, scale, fixedwidth);
}

/*
================
FontWordWrap

Draws the string left aligned from x0, broken into lines at spaces where it gets wider than x1 - x0. y1 is not
used.
================
*/
void FontWordWrap(FONTINFO *fontinfo, char *the_string, int x0, int y0, int x1, int y1, int z, float scale,
        int fixedwidth, int line_height)
{
    int w;
    int x;
    int y;
    int last_start;
    int last_space;
    int upto;
    int i;
    char c;
    char temp_string[255];

    strcpy(temp_string, the_string);
    x = x0;
    y = y0;
    last_start = 0;
    last_space = -1;

    for (i = 0; i < strlen(temp_string); i++) {
        c = temp_string[i + 1];
        temp_string[i + 1] = '\0';
        w = FontWidth(fontinfo, temp_string + last_start, scale, fixedwidth);
        temp_string[i + 1] = c;

        if (temp_string[i] == ' ') {
            last_space = i;
        }

        if (w > x1 - x0) {
            if (last_space > last_start) {
                upto = last_space;
            } else {
                upto = i;
            }
            last_space = -1;

            c = temp_string[upto];
            temp_string[upto] = '\0';
            FontPrint(fontinfo, temp_string + last_start, x, y, z, 1, scale, fixedwidth);
            temp_string[upto] = c;

            while (temp_string[i] == ' ' && i < strlen(temp_string)) {
                i++;
            }
            while (temp_string[upto] == ' ' && upto < strlen(temp_string)) {
                upto++;
            }
            if (upto > i) {
                i = upto;
            }
            last_start = upto;

            y += line_height;
        }
    }

    FontPrint(fontinfo, temp_string + last_start, x, y, z, 1, scale, fixedwidth);
}

/*
================
FontCentre

Draws the string centred between minx and maxx and returns its width.
================
*/
int FontCentre(FONTINFO *fontinfo, char *the_string, int minx, int maxx, int y, int z, float scale, int fixedwidth)
{
    int w;
    int x;

    w = FontWidth(fontinfo, the_string, scale, fixedwidth);
    x = minx + (maxx - minx - w) / 2;
    return FontPrint(fontinfo, the_string, x, y, z, 1, scale, fixedwidth);
}

/*
================
FontRJustify

Draws the string so that it ends at x and returns its width.
================
*/
int FontRJustify(FONTINFO *fontinfo, char *the_string, int x, int y, int z, float scale, int fixedwidth)
{
    int w;

    w = FontWidth(fontinfo, the_string, scale, fixedwidth);
    return FontPrint(fontinfo, the_string, x - w, y, z, 1, scale, fixedwidth);
}
