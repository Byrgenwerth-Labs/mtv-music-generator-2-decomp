// modules.c -- loads the IOP's modules from the disc

#include "common.h"

/*
================
Load_irx

Starts the IOP again with the disc's own image and loads the modules. Ends the program when one of them can't be loaded
================
*/
void Load_irx(int mode)
{
    char host[256];
    char s[256];

    memset(host, 0, sizeof(host));
    memset(s, 0, sizeof(s));

    sprintf(host, "%s", "cdrom0:\\MG2DATA\\");

    sceSifInitRpc(0);
    sprintf(s, "%s%s", host, "IOPRP21.IMG");
    sceCdInit(0);

    while (!sceSifRebootIop(s)) {
    }
    sceSifLoadFileReset();
    while (!sceSifSyncIop()) {
    }
    sceSifInitRpc(0);
    sceSifInitIopHeap();
    FileSystemInit();

    sprintf(s, "%s%s", host, "SIO2MAN.IRX");
    if (sceSifLoadModule(s, 0, NULL) < 0) {
        printf("Can't load module sio2man.irx\n");
        exit(0);
    }

    sprintf(s, "%s%s", host, "MTAPMAN.IRX");
    if (sceSifLoadModule(s, 0, NULL) < 0) {
        printf("Can't load module mtapman.irx\n");
        exit(0);
    }

    sprintf(s, "%s%s", host, "MCMAN.IRX");
    if (sceSifLoadModule(s, 0, NULL) < 0) {
        printf("Can't load module mcman.irx\n");
        exit(0);
    }

    sprintf(s, "%s%s", host, "MCSERV.IRX");
    if (sceSifLoadModule(s, 0, NULL) < 0) {
        printf("Can't load module mcserv.irx\n");
        exit(0);
    }

    sprintf(s, "%s%s", host, "PADMAN.IRX");
    if (sceSifLoadModule(s, 0, NULL) < 0) {
        printf("Can't load module padman.irx\n");
        exit(0);
    }

    sprintf(s, "%s%s", host, "LIBSD.IRX");
    if (sceSifLoadModule(s, 0, NULL) < 0) {
        printf("Can't load module libsd.irx\n");
        exit(0);
    }

    sprintf(s, "%s%s", host, "SDRDRV.IRX");
    if (sceSifLoadModule(s, 0, NULL) < 0) {
        printf("Can't load module sdrdrv.irx\n");
        exit(0);
    }

    sprintf(s, "%s%s", host, "USBD.IRX");
    if (sceSifLoadModule(s, 0, NULL) < 0) {
        printf("Can't load module USBD.irx\n");
        exit(0);
    }

    sprintf(s, "%s%s", host, "MAIN.IRX");
    if (sceSifLoadModule(s, 0, NULL) < 0) {
        printf("Can't load module music3.irx\n");
        exit(0);
    }
}
