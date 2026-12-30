#include "tty.h"
static TtyInfo tinfo;
static TtyPacket wbuf __attribute__((aligned(64)));

/* Send one DECI2 packet with CRLF expansion. Protect the queue with COP0 DI/EI. */
int sceTtyWrite(const char *src, int length)
{
    int size = 0, used = 0;
    TtyPacket *packet;
    char *dst;
    if (tinfo.busy)
        return -1;
    DI();
    packet = (TtyPacket *)((u_int)&wbuf | UNCACHED);
    tinfo.packet = packet;
    tinfo.busy = 1;
    dst = packet->text;
    while (length--) {
        if (*src == '\n') {
            *dst++ = '\r';
            if (++size >= TTY_CAPACITY)
                break;
        }
        *dst++ = *src++;
        used++;
        if (++size >= TTY_CAPACITY)
            break;
    }
    tinfo.length = size + TTY_HEADER_BYTES;
    packet->length = tinfo.length;
    if (sceDeci2ReqSend(tinfo.socket, packet->destination) < 0) {
        tinfo.busy = 0;
        EI();
        return -1;
    }
    /* The DECI2 callback releases the queue when the send completes. */
    while (tinfo.busy) {
        sceDeci2Poll(tinfo.socket);
    }
    EI();
    return used;
}
