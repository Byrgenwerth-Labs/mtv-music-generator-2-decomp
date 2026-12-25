// FileSystemInit, of file.c: open. 11 of 83 instructions differ, all by one register: disk_type is in a0 in the original and in v1 here.
// The original still compares the kind of disc with ten numbers. Music 3000, the studio's later game with the same file.c, prints a
// message under each; its texts stand beside the cases. With nothing under the cases the comparisons go (30 instructions). With a call
// that the compiler may drop, as here, all of them come back. An empty inline function gives the same, but only without `default`.
// What is missing: in the original `i` is in v1 and holds a value during the switch, so disk_type can't have that register. So the
// trace isn't quite this statement. See NOTES.md, "The trace of the removed messages".

#include "common.h"

extern int message_gone(void) __attribute__((const));    // our name; what the original had isn't known

/*
================
FileSystemInit

Starts the disc library for the kind of disc in the drive, and empties the list of files and the cache
================
*/
int FileSystemInit(void)
{
    int disk_type;
    int i;

    sceCdInit(0);

    disk_type = sceCdGetDiskType();
    switch (disk_type) {
    case 0xFF:
        message_gone();    // Music 3000 prints "Disk Type= IllgalMedia\n"
        break;
    case 0x14:
        message_gone();    // Music 3000 prints "Disk Type= PlayStation2 DVD\n"
        break;
    case 0x12:
        message_gone();    // Music 3000 prints "Disk Type= PlayStation2 CD\n"
        break;
    case 0x13:
        message_gone();    // Music 3000 prints "Disk Type= PlayStation2 CD with CDDA\n"
        break;
    case 0x10:
        message_gone();    // Music 3000 prints "Disk Type= PlayStation CD\n"
        break;
    case 0x11:
        message_gone();    // Music 3000 prints "Disk Type= PlayStation CD with CDDA\n"
        break;
    case 0xFE:
        message_gone();    // Music 3000 prints "Disk Type= DVD video\n"
        break;
    case 0xFD:
        message_gone();    // Music 3000 prints "Disk Type= CD-DA\n"
        break;
    case 0x01:
        message_gone();    // Music 3000 prints "Working\n"
        break;
    case 0x00:
        message_gone();    // Music 3000 prints "Disk Type= No Disc\n"
        break;
    default:
        message_gone();    // Music 3000 prints "Disk Type= OTHER DISK\n"
        break;
    }

    if (disk_type == 0x14) {
        sceCdMmode(2);
    } else {
        sceCdMmode(1);
    }
    sceCdInitEeCB(0, cb_stack, sizeof(cb_stack));
    sceFsReset();
    sceCdCallback(test_callback);
    sceCdDiskReady(0);

    cdmode.trycount = 0;
    cdmode.spindlctrl = 1;
    cdmode.datapattern = 0;

    for (i = 0; i < 10; i++) {
        fp[i].inuse = 0;
    }

    for (i = 0; i < 60; i++) {
        cdbuffer[i].age = 0;
        cdbuffer[i].sector_nr = -1;
    }
    return 0;
}
