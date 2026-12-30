#include "libdev.h"

#define WHITE 7
#define BLANK_CELL ((WHITE << 8) | ' ')
#define MESSAGE_HEIGHT 3
#define POOL_WORDS (80 * 64 * 2)
#define POOL_UNINITIALIZED 0x0fffffff
enum { POOL_FREE, POOL_USED, POOL_END = 3 };
enum { FRAME_TL = 0xf9, FRAME_TR = 0xf5, FRAME_BL = 0xfa, FRAME_BR = 0xf6,
       FRAME_H = 0xfc, FRAME_V = 0xf3 };
#define FONT_XYZ(x,y) ((u_int)(x) | ((u_long)(y) << 16) | 0xffffffff00000000UL)
#define FONT_RGBA 0x80ffffff
#define FONT_TAG 0xc400000000008000UL
#define FONT_PRIM 0xc2
#define GIF_DIRECT 0x50000000
#define JIS_HIRAGANA 0x2421
#define JIS_LAST 0x2473
#define FONT_HIRAGANA 0x80
#define FONT_UNKNOWN 0x7f
#define FONT_PIXEL_STEP 12
#define FONT_CELL_WIDTH 128
#define FONT_CELL_HEIGHT 96
#define FONT_BORDER_BASE 0xf0

static PoolWord s_Pool[POOL_WORDS] = { { POOL_UNINITIALIZED, 15 } };

static void chaGifPkOpenGifTag2(sceGifPacket *, u_long, u_long);
static void sceDevConsPutc(DevCons *, int, int, u_short);
static u_short sceDevConsGetc(DevCons *, int, int);
static void sceDevConsPiece(DevCons *, int, int, u_char, u_char);

/* Write a printable character, handle line controls and scroll if necessary. */
void sceDevConsPut(DevCons *cons, u_char ch, u_char attr)
{
    if (ch >= ' ') {
        sceDevConsPutc(cons, cons->x, cons->y, ch | (attr << 8));
        cons->x++;
    } else {
        if (ch == '\n') {
            cons->x = 0;
            cons->y++;
        }
        if (ch == '\r')
            cons->x = 0;
    }
    if (cons->x >= cons->width) {
        cons->x = 0;
        cons->y++;
    }
    if (cons->y >= cons->height) {
        sceDevConsRollup(cons, cons->y - cons->height + 1);
        cons->y = cons->height - 1;
    }
}

/* Read the cell at the cursor and advance to the next position. */
u_short sceDevConsGet(DevCons *cons)
{
    u_short cell = sceDevConsGetc(cons, cons->x, cons->y);
    if (++cons->x >= cons->width) {
        if (cons->y >= cons->height) {
            cons->x = cons->width;
            cons->y = cons->height;
        } else {
            cons->x = 0;
            cons->y++;
        }
    }
    return cell;
}

/* Change the current text attribute. */
void sceDevConsAttribute(DevCons *cons, u_char attr)
{
    cons->attribute = attr;
}

/* Fill a rectangle with white spaces. */
void sceDevConsClearBox(DevCons *cons, int x, int y, u_int width, u_int height)
{
    u_int row, col;
    for (row = 0; row < height; row++)
        for (col = 0; col < width; col++)
            sceDevConsPutc(cons, x + col, y + row, BLANK_CELL);
}

/* Copy a console rectangle in overlap order. The original reverse path has
 * an unconditional back edge and never leaves the last row. Guess: the
 * original tested an unsigned column for nonnegative. */
void sceDevConsMove(DevCons *cons, int dx, int dy, int sx, int sy, u_int width, u_int height)
{
    u_int row, col;
    if (dy < sy || (dy == sy && dx < sx)) {
        for (row = 0; row < height; row++)
            for (col = 0; col < width; col++) {
                sceDevConsPutc(cons, dx + col, dy + row,
                               sceDevConsGetc(cons, sx + col, sy + row));
            }
    } else {
        row = height - 1;
        for (col = width - 1; ; col--)
            sceDevConsPutc(cons, dx + col, dy + row,
                           sceDevConsGetc(cons, sx + col, sy + row));
    }
}

/* Scroll the console upward and clear the vacated lines. */
void sceDevConsRollup(DevCons *cons, u_int lines)
{
    u_int height = cons->height, width = cons->width;
    if (lines < height) {
        u_int remain = height - lines;
        sceDevConsMove(cons, 0, 0, 0, lines, width, remain);
        sceDevConsClearBox(cons, 0, remain, width, lines);
    } else {
        sceDevConsClearBox(cons, 0, 0, width, height);
    }
}

/* Draw a single-line message in a new or existing console. */
void sceDevConsMessage(DevCons *cons, int x, int y, const char *text)
{
    int length = sceDevConsPrintf(0, text);
    if (!cons) {
        cons = sceDevConsOpen(x, y, length + 2, MESSAGE_HEIGHT);
        if (cons) {
            sceDevConsFrame(cons, 0, 0, length + 2, MESSAGE_HEIGHT);
            sceDevConsLocate(cons, 1, 1);
            sceDevConsPrintf(cons, text);
        }
    } else {
        sceDevConsFrame(cons, x - 1, y - 1, length + 2, MESSAGE_HEIGHT);
        sceDevConsLocate(cons, x, y);
        sceDevConsPrintf(cons, text);
    }
}

/* Compose a rectangular border from corner and line glyphs. */
void sceDevConsFrame(DevCons *cons, u_int x, u_int y, u_int width, u_int height)
{
    u_int right, bottom, i;
    width--;
    height--;
    right = x + width;
    bottom = y + height;
    sceDevConsPiece(cons, x, y, FRAME_TL, WHITE);
    sceDevConsPiece(cons, right, y, FRAME_TR, WHITE);
    sceDevConsPiece(cons, x, bottom, FRAME_BL, WHITE);
    sceDevConsPiece(cons, right, bottom, FRAME_BR, WHITE);
    for (i = x + 1; i < right; i++) {
        sceDevConsPiece(cons, i, y, FRAME_H, WHITE);
        sceDevConsPiece(cons, i, bottom, FRAME_H, WHITE);
    }
    for (i = y + 1; i < bottom; i++) {
        sceDevConsPiece(cons, x, i, FRAME_V, WHITE);
        sceDevConsPiece(cons, right, i, FRAME_V, WHITE);
    }
}

/* Toggle the two EUC high bits to obtain a JIS pair. */
static u_short euc2jis(u_short code)
{
    return code ^ 0x8080;
}

/* Convert a Shift-JIS lead and trail byte into row and cell. */
static u_short sjis2jis(u_short code)
{
    u_char row = code >> 8, cell = code;
    row -= row < 0xa0 ? 0x71 : 0xb1;
    row = row * 2 + 1;
    if (cell >= 0x80)
        cell--;
    if (cell >= 0x9e) {
        cell -= 0x7d;
        row++;
    } else {
        cell -= 0x1f;
    }
    return (row << 8) | cell;
}

/* Emit a GIF register list for each nonempty scanline of an 8 by 8 glyph. */
static void sceDevFontRefDirectImage(sceGifPacket *packet, u_long xyz, u_int step,
                                     u_int rgba, u_long image, u_int context)
{
    u_int row;
    if (image) {
        step <<= 16;
        xyz -= step + (4 << 16);
        for (row = 8; row--;) {
            u_char mask = image & 0xff;
            xyz += step;
            image >>= 8;
            if (mask) {
                chaGifPkOpenGifTag2(packet, FONT_TAG, fontMask[mask]);
                sceGifPkAddGsData(packet, FONT_PRIM | ((u_long)context << 9));
                sceGifPkAddGsData(packet, rgba);
                sceGifPkAddGsData(packet, xyz);
                sceGifPkAddGsData(packet, xyz + 16);
                sceGifPkAddGsData(packet, xyz + 32);
                sceGifPkAddGsData(packet, xyz + 48);
                sceGifPkAddGsData(packet, xyz + 64);
                sceGifPkAddGsData(packet, xyz + 80);
                sceGifPkAddGsData(packet, xyz + 96);
                sceGifPkAddGsData(packet, xyz + 112);
                sceGifPkAddGsData(packet, xyz + 128);
                sceGifPkAddGsData(packet, xyz + 144);
                sceGifPkCloseGifTag(packet);
            }
        }
    }
}

/* Emit up to count attributed characters, stopping at a zero glyph. */
static int sceDevFontRefStrN(sceGifPacket *packet, DevFont *font, int col, int row,
                              u_short *text, u_int count)
{
    u_int advance = font->advance, step = font->lineStep;
    u_int x = font->x + col * advance, y = font->y + row * font->height;
    int used = 0;
    sceGifPkCnt(packet, 0, 0, 0);
    while (count--) {
        u_short cell = *text++;
        u_char ch = cell;
        u_int attr = cell >> 8;
        if (!ch)
            break;
        sceDevFontRefDirectImage(packet, FONT_XYZ(x, y), step, font->colors[attr & 7],
                                 sceFont8[ch], font->context);
        x += advance;
        used++;
    }
    return used;
}

/* Store one cell if both coordinates are in bounds. */
static void sceDevConsPutc(DevCons *cons, int x, int y, u_short cell)
{
    if (x >= 0 && x < cons->width && y >= 0 && y < cons->height)
        cons->cells[y * cons->width + x] = cell;
}

/* Return a blank cell for coordinates outside the console. */
static u_short sceDevConsGetc(DevCons *cons, int x, int y)
{
    if (x < 0 || x >= cons->width)
        return BLANK_CELL;
    if (y < 0 || y >= cons->height)
        return BLANK_CELL;
    return cons->cells[y * cons->width + x];
}

/* Merge intersecting border segments into a single glyph. */
static void sceDevConsPiece(DevCons *cons, int x, int y, u_char piece, u_char attr)
{
    if (x >= 0 && x < cons->width && y >= 0 && y < cons->height) {
        u_char old = cons->cells[y * cons->width + x];
        if (old > FONT_BORDER_BASE)
            piece = old | piece;
        cons->cells[y * cons->width + x] = piece | (attr << 8);
    }
}

/* Map JIS hiragana into the upper half of the font. */
static u_char sceDevFontKnj2Chr(u_short code)
{
    if (code & 0xff00) {
        if (code >= JIS_HIRAGANA && code <= JIS_LAST)
            code -= JIS_HIRAGANA - FONT_HIRAGANA;
        else
            code = FONT_UNKNOWN;
    }
    return code;
}

/* Append the tag and register list, retaining the open tag address. */
static void chaGifPkOpenGifTag2(sceGifPacket *packet, u_long tag, u_long regs)
{
    u_long *next = (u_long *)packet->pCurrent;
    *next = tag;
    packet->pGifTag = next++;
    *next++ = regs;
    packet->pCurrent = (u_int *)next;
}

/* Find a free extent in the console pool, splitting off any unused words. */
static void *chaMemAlloc(u_int request)
{
    u_int index;
    void *result = 0;
    if (s_Pool[0].words == POOL_UNINITIALIZED) {
        s_Pool[0].words = POOL_WORDS - 2;
        s_Pool[0].state = POOL_FREE;
        s_Pool[POOL_WORDS - 1].words = 0;
        s_Pool[POOL_WORDS - 1].state = POOL_END;
    }
    request = (request + 3) >> 2;
    index = 0;
    while (s_Pool[index].state != POOL_END) {
        u_int size = s_Pool[index].words;
        if (s_Pool[index].state == POOL_FREE && size >= request) {
            if (request != size) {
                u_int next = index + 1 + request;
                s_Pool[next].words = size - request - 1;
                s_Pool[next].state = POOL_FREE;
                s_Pool[index].words = request;
            }
            s_Pool[index].state = POOL_USED;
            result = &s_Pool[index + 1];
            break;
        }
        index += 1 + size;
    }
    return result;
}

/* Release an extent and coalesce adjacent free blocks. */
static void chaMemFree(void *ptr)
{
    u_int prev, index;
    if (s_Pool[0].words == POOL_UNINITIALIZED || !ptr)
        return;
    index = prev = 0;
    while (s_Pool[index].state != POOL_END) {
        u_int size = s_Pool[index].words + 1;
        u_int next = index + size;
        if (ptr == &s_Pool[index + 1]) {
            if (s_Pool[next].state == POOL_FREE)
                s_Pool[index].words = size + s_Pool[next].words;
            if (s_Pool[prev].state == POOL_FREE)
                s_Pool[prev].words += s_Pool[index].words + 1;
            else
                s_Pool[index].state = POOL_FREE;
            return;
        }
        prev = index;
        index = next;
    }
}

/* Build a direct GIF packet for a zero-terminated 8-bit string.
 * The fourth argument is unused. Its interpretation as an attribute is a guess. */
u_int *sceDevFont(u_long128 *base, u_int start, u_int top, u_int attr, u_char *text, u_int context)
{
    sceGifPacket packet;
    u_int *direct;
    u_int x = start, y = top;
    u_char ch;
    u_long glyph;
    sceGifPkInit(&packet, base);
    sceGifPkCnt(&packet, 0, 0, 0);
    direct = packet.pCurrent - 1;
    while ((ch = *text++) != 0) {
        if (ch == '\n') {
            x = start;
            y += FONT_CELL_HEIGHT;
        }
        glyph = sceFont8[ch];
        sceDevFontRefDirectImage(&packet, FONT_XYZ(x, y), FONT_PIXEL_STEP, FONT_RGBA, glyph, context);
        x += FONT_CELL_WIDTH;
    }
    *direct = GIF_DIRECT | ((u_int)(packet.pCurrent - (direct + 1)) >> 2);
    sceGifPkEnd(&packet, 0, 0, 0);
    return packet.pCurrent - 4;
}
