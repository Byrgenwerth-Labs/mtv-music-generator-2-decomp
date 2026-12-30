#include "libpkt.h"

/* Console, font and allocator types and field names ours, inferred from
 * sceDevConsOpen, sceDevFontDefault and the pool traversal. */
typedef struct {
    u_int x, y, advance, height, lineStep, context;
    u_int unknown, rate;
    u_int colors[8];
} DevFont;
typedef struct {
    u_int width, height;
    u_short *cells;
    u_char attribute;
    u_int x, y;
    DevFont font;
} DevCons;
typedef struct {
    u_int words : 28;
    u_int state : 4;
} PoolWord;

extern u_long sceFont8[256], fontMask[256];
extern DevCons *sceDevConsOpen(int, int, u_int, u_int);
extern void sceDevConsLocate(DevCons *, u_int, u_int);
extern int sceDevConsPrintf(DevCons *, const char *, ...);
void sceDevConsRollup(DevCons *, u_int);
void sceDevConsFrame(DevCons *, u_int, u_int, u_int, u_int);
