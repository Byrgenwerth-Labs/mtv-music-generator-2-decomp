#include "libpkt.h"

#define GIF_FLG (3UL << 58)
#define GIF_NREG_SHIFT 60

/* Fill in NLOOP for the open GIF tag and pad to a quadword. */
void sceGifPkCloseGifTag(sceGifPacket *packet)
{
    u_long *tag = packet->pGifTag;
    u_int *next = packet->pCurrent;
    u_long header = *tag;
    u_int nreg = header >> GIF_NREG_SHIFT;
    u_int count = (u_long *)next - tag - 2;

    if (!nreg)
        nreg = 16;
    if (!(header & GIF_FLG))
        count >>= 1;
    *tag = header + (count + nreg - 1) / nreg;
    packet->pGifTag = 0;
    while ((u_int)next & 12)
        *next++ = 0;
    packet->pCurrent = next;
}
