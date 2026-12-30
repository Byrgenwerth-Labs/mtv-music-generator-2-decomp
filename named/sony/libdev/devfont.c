/* devfont.c is recorded in .mdebug. The library directory libdev is our guess. */
#include "devfont.h"

enum {
    CONSOLES = 4, MAX_COLUMNS = 80, MAX_ROWS = 64, WHITE = 7,
    GIF_CHANNEL = 2, LINE_QWORDS = 0x2300, SPR_COLUMNS = 4,
    SPR_BASE = 0x70000000, SPR_HALF = 0x2000, SPR_MASK = 0x3fff,
    DMA_SPR = 0x80000000,
    EE_ARG_REGS = 8, AUTO = 0, SJIS, EUC, JIS, ESCAPE = 27
};
static DevConsole s_Cons[CONSOLES];

/* Set the origin, timing and eight full-intensity palette entries. */
void sceDevFontDefault(DevFont *font, int x, int y)
{
    font->x = x;
    font->y = y;
    font->scaleX = 128;
    font->pitch = 16;
    font->scaleY = 128;
    font->flags = 0;
    font->tick = 0;
    font->period = 60;
    font->color[0] = 0x80000000;
    font->color[1] = 0x80ff0000;
    font->color[2] = 0x800000ff;
    font->color[3] = 0x80ff00ff;
    font->color[4] = 0x8000ff00;
    font->color[5] = 0x80ffff00;
    font->color[6] = 0x8000ffff;
    font->color[7] = 0x80ffffff;
}

/* Advance the font timer, wrapping at the programmed period. */
void sceDevFontIdle(DevFont *font, u_int ticks)
{
    font->tick += ticks;
    while (font->tick >= font->period)
        font->tick -= font->period;
}

/* Set one RGB entry with the standard GS alpha. */
void sceDevFontSetColor(DevFont *font, u_int index, u_char r, u_char g, u_char b)
{
    u_int greenAlpha, redBlue;
    index &= 7;
    redBlue = (b << 16) | r;
    greenAlpha = (g << 8) | 0x80000000;
    font->color[index] = redBlue | greenAlpha;
}

/* Mark every console slot available. */
void sceDevConsInit(void)
{
    u_int i;
    for (i = 0; i < CONSOLES; i++)
        s_Cons[i].cells = NULL;
}

/* Allocate the first free console and initialize its text area. */
DevConsole *sceDevConsOpen(int x, int y, u_int width, u_int height)
{
    DevConsole *con = NULL;
    u_int i;
    if (width > MAX_COLUMNS || height > MAX_ROWS)
        return NULL;
    for (i = 0; i < CONSOLES; i++) {
        if (!s_Cons[i].cells) {
            con = &s_Cons[i];
            break;
        }
    }
    if (!con)
        return NULL;
    con->cells = chaMemAlloc(width * height * sizeof(u_short));
    if (!con->cells)
        return NULL;
    con->width = width;
    con->height = height;
    con->attr = WHITE;
    sceDevFontDefault(&con->font, x, y);
    sceDevConsClear(con);
    return con;
}

/* Return the text storage and release the console slot. */
void sceDevConsClose(DevConsole *con)
{
    chaMemFree(con->cells);
    con->cells = NULL;
    con->height = con->width = 0;
}

/* Reference each row in an existing packet. The cell base stays fixed here. */
void sceDevConsRef(DevConsole *con, sceGifPacket *packet)
{
    u_int width = con->width, height = con->height, row;
    for (row = 0; row < height; row++)
        sceDevFontRefStrN(packet, &con->font, 0, row, con->cells, width);
}

/* Double-buffer one row at a time in main memory. */
void sceDevConsDraw(DevConsole *con)
{
    sceGifPacket packet[2];
    u_long128 storage[2][LINE_QWORDS];
    sceDmaChan *gif;
    u_int width, height, row;
    int current = 0;
    u_short *text;
    gif = sceDmaGetChan(GIF_CHANNEL);
    width = con->width;
    height = con->height;
    text = con->cells;
    sceGifPkInit(&packet[0], storage[0]);
    sceGifPkInit(&packet[1], storage[1]);
    gif->chcr.TTE = 1;
    for (row = 0; row < height; row++) {
        sceGifPkReset(&packet[current]);
        sceDevFontRefStrN(&packet[current], &con->font, 0, row, text, width);
        sceGifPkEnd(&packet[current], 0, 0, 0);
        sceGifPkTerminate(&packet[current]);
        FlushCache(0);
        sceGsSyncPath(0, 0);
        sceDmaSend(gif, packet[current].pBase);
        current ^= 1;
        text += width;
    }
    sceGsSyncPath(0, 0);
}

/* Alternate scratchpad halves, drawing at most four columns per transfer. */
void sceDevConsDrawS(DevConsole *con)
{
    sceGifPacket packet[2];
    sceDmaChan *gif;
    u_int width, height, row, col, count;
    int current = 0;
    u_short *text;
    gif = sceDmaGetChan(GIF_CHANNEL);
    width = con->width;
    height = con->height;
    text = con->cells;
    sceGifPkInit(&packet[0], (u_long128 *)SPR_BASE);
    sceGifPkInit(&packet[1], (u_long128 *)(SPR_BASE + SPR_HALF));
    gif->chcr.TTE = 1;
    for (row = 0; row < height; row++) {
        for (col = 0; col < width; col += count) {
            count = width - col;
            if (count > SPR_COLUMNS)
                count = SPR_COLUMNS;
            sceGifPkReset(&packet[current]);
            sceDevFontRefStrN(&packet[current], &con->font, col, row, text, count);
            sceGifPkEnd(&packet[current], 0, 0, 0);
            sceGifPkTerminate(&packet[current]);
            sceGsSyncPath(0, 0);
            sceDmaSend(gif, (void *)(((u_int)packet[current].pBase & SPR_MASK) | DMA_SPR));
            current ^= 1;
            text += count;
        }
    }
    sceGsSyncPath(0, 0);
}

/* Fill the console with white spaces and home the cursor. */
void sceDevConsClear(DevConsole *con)
{
    u_int count = con->width * con->height;
    u_short *cell = con->cells;
    while (count--)
        *cell++ = (WHITE << 8) | ' ';
    con->y = con->x = 0;
}

/* Change a console palette entry. */
void sceDevConsSetColor(DevConsole *con, u_char index, u_char r, u_char g, u_char b)
{
    sceDevFontSetColor(&con->font, index, r, g, b);
}

/* Format text, consume color and encoding escapes, and count printed cells. */
int sceDevConsPrintf(DevConsole *con, const char *format, ...)
{
    char buffer[1024], *args;
    u_char *text = (u_char *)buffer;
    u_short ch, code;
    int count = 0;
    u_int encoding = AUTO;
    u_char second;
    /* EE va_start for this signature. GCC va-mips.h uses args_info(2)
     * to count the occupied argument slots before the saved varargs. */
    args = (char *)__builtin_next_arg(format) -
           (EE_ARG_REGS - __builtin_args_info(2)) * sizeof(long);
    vsprintf(buffer, format, args);
    while ((ch = *text++) != 0) {
        if (ch == ESCAPE) {
            u_char first = text[0], last = text[1];
            if (!first || !last)
                break;
            switch ((first << 8) | last) {
            case ('$' << 8) | '@':
            case ('$' << 8) | 'B':
                encoding = AUTO;
                text += 2;
                break;
            case ('(' << 8) | '@':
            case ('(' << 8) | 'B':
                encoding = JIS;
                text += 2;
                break;
            }
        } else if (ch == '&') {
            u_char color = *text++;
            if (!color)
                break;
            if (color >= '0' && color <= '7') {
                if (con)
                    con->attr = color - '0';
                continue;
            }
            if (color != ch)
                continue;
        } else if (ch >= 0x80) {
            if (!(second = *text++))
                break;
            code = second | (ch << 8);
            switch (encoding) {
            case AUTO:
                if (ch < 0xa0 || (ch >= 0xe0 && ch < 0xf0 && (code & 255) < 0xa1)) {
                    encoding = SJIS;
                    ch = sjis2jis(code);
                } else if (ch >= 0xe0 && ch < 0xf0) {
                    /* An ambiguous pair leaves detection open for the next one. */
                    encoding = AUTO;
                    ch = euc2jis(code);
                } else {
                    encoding = EUC;
                    ch = euc2jis(code);
                }
                break;
            case SJIS:
                ch = sjis2jis(code);
                break;
            case EUC:
                ch = euc2jis(code);
                break;
            }
        } else if (encoding == JIS) {
            if (!(second = *text++))
                break;
            ch = (ch << 8) | second;
        }
        if (con)
            sceDevConsPut(con, sceDevFontKnj2Chr(ch), con->attr);
        count++;
    }
    return count;
}

/* Clamp the new cursor coordinates to the console. */
void sceDevConsLocate(DevConsole *con, u_int x, u_int y)
{
    con->x = x < con->width ? x : con->width - 1;
    con->y = y < con->height ? y : con->height - 1;
}
