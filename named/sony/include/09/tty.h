#include "ee.h"
/* DECI2 and TTY records. Names ours, unused fields uncertain. */
typedef struct {
    u_short length, reserved, protocol;
    char source, destination;
    u_int channel;
    char text[256];
} TtyPacket;
typedef struct {
    int socket, length, transferred, busy;
    TtyPacket *packet;
} TtyInfo;
extern int sceDeci2ReqSend(int, int);
extern int sceDeci2Poll(int);
