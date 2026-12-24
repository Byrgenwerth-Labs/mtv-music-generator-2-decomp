// FileSystemInit, of file.c: open. 30 of 83 instructions differ.
// The original still compares the kind of disc with ten numbers (0, 1, 0x10 to 0x14, 0xFD, 0xFE, 0xFF). With nothing but `break;`
// under them the compiler drops the comparisons. They come back when each case stores something that nobody reads, such as
// `i = 1;`: then 11 instructions still differ. That would be invented code, so it isn't written here. Tried under the cases, without
// effect: `;`, `{ }`, `do { } while (0);`, `if (0) { }`.

#include "common.h"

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
    // the kinds of disc of libcdvd.h. The original has ten cases here; what stood under them is gone
    switch (disk_type) {
    case 0x00:
        break;
    case 0x01:
        break;
    case 0x10:
        break;
    case 0x11:
        break;
    case 0x12:
        break;
    case 0x13:
        break;
    case 0x14:
        break;
    case 0xFD:
        break;
    case 0xFE:
        break;
    case 0xFF:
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
