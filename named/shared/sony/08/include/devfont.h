#ifndef DEVFONT_H
#define DEVFONT_H
#include "libgraph.h"

/* Type and field names are ours (guess). Each console cell holds an attribute
 * in the high byte and a character in the low byte. */
typedef struct {
    int x, y;
    u_int scaleX, scaleY, pitch, flags, tick, period;
    u_int color[8];
} DevFont;

typedef struct {
    u_int width, height;
    u_short *cells;
    u_char attr;
    u_int x, y;
    DevFont font;
} DevConsole;

void *chaMemAlloc(u_int size);
void chaMemFree(void *ptr);
void sceDevConsClear(DevConsole *con);
void sceDevFontRefStrN(sceGifPacket *, DevFont *, int, int, u_short *, u_int);
void sceDevConsPut(DevConsole *, int, int);
int sceDevFontKnj2Chr(u_short);
u_short sjis2jis(u_short), euc2jis(u_short);
int vsprintf(char *, const char *, void *);

/* Reconstructed entry points. Signatures without game declarations are guesses. */
void sceDevFontDefault(DevFont *font, int x, int y);
void sceDevFontIdle(DevFont *font, u_int ticks);
void sceDevFontSetColor(DevFont *font, u_int index, u_char r, u_char g, u_char b);
void sceDevConsInit(void);
DevConsole *sceDevConsOpen(int x, int y, u_int width, u_int height);
void sceDevConsClose(DevConsole *con);
void sceDevConsRef(DevConsole *con, sceGifPacket *packet);
void sceDevConsDraw(DevConsole *con);
void sceDevConsDrawS(DevConsole *con);
void sceDevConsSetColor(DevConsole *con, u_char index, u_char r, u_char g, u_char b);
int sceDevConsPrintf(DevConsole *con, const char *format, ...);
void sceDevConsLocate(DevConsole *con, u_int x, u_int y);
#endif
