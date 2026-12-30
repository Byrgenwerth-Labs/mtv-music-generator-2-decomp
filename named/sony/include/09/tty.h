#include "ee.h"
#define TTY_CAPACITY 256
#define TTY_HEADER_BYTES 12

/* DECI2 and TTY records. Names ours. Unused fields are guesses. */
typedef struct {
    u_short length, reserved, protocol;
    char source, destination;
    u_int channel;
    char text[TTY_CAPACITY];
} TtyPacket;
typedef struct {
    int socket, length, transferred, busy;
    TtyPacket *packet;
} TtyInfo;
extern int sceDeci2ReqSend(int, int);
extern int sceDeci2Poll(int);
