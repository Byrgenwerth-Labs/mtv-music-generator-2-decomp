#ifndef LIBSCEEDEMO_H
#define LIBSCEEDEMO_H
/* Header name is ours. The entry points follow the game's library.h. */
#include "kernel.h"

void sceeDemoStart(int argc, char **argv, u_short *language, u_short *aspect,
                   u_short *playmode, u_short *idle_timeout, u_short *gameplay_timeout);
void sceeDemoEnd(void);
#endif
