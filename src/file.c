// file.c -- reading files from the disc, with a cache of 60 sectors

#include "common.h"

int file_count = -1;
static u_char cb_stack[8192];
unsigned char toc[2048];
CDFILEINFO fp[10];
sceCdRMode cdmode;
char secbuf[2048];
int age_count;
CDBUFFER cdbuffer[60];
char read_ahead[61440];

/*
================
test_callback

The disc library calls this when a command is done. There is nothing to do
================
*/
void test_callback(int cb_reason)
{
}

/*
================
memcpy128

Copies count bytes with memcpy, not by 16 at a time as its name says
================
*/
int memcpy128(void *ptr, void *src, int count)
{
    memcpy(ptr, src, count);
    return 0;
}

/*
================
memcpy32

Copies count bytes, by words when both addresses are equally far from a word boundary
================
*/
int memcpy32(void *ptr, void *src, int count)
{
    void *end;
    void *nearEnd;

    if (((int) ptr & 3) != ((int) src & 3)) {
        memcpy(ptr, src, count);
        return 0;
    }

    end = ptr + count;
    for (; ((int) ptr & 3) && ptr < end; ptr++, src++) {
        *(u_char *) ptr = *(u_char *) src;
    }

    nearEnd = end - 4;
    while (ptr < nearEnd) {
        *(u_int *) ptr = *(u_int *) src;
        ptr += 4;
        src += 4;
    }

    for (; ptr < end; ptr++, src++) {
        *(u_char *) ptr = *(u_char *) src;
    }
    return 0;
}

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
        printf("Disk Type= IllgalMedia\n");
        break;
    case 0x14:
        printf("Disk Type= PlayStation2 DVD\n");
        break;
    case 0x12:
        printf("Disk Type= PlayStation2 CD\n");
        break;
    case 0x13:
        printf("Disk Type= PlayStation2 CD with CDDA\n");
        break;
    case 0x10:
        printf("Disk Type= PlayStation CD\n");
        break;
    case 0x11:
        printf("Disk Type= PlayStation CD with CDDA\n");
        break;
    case 0xFE:
        printf("Disk Type= DVD video\n");
        break;
    case 0xFD:
        printf("Disk Type= CD-DA\n");
        break;
    case 0x01:
        printf("Working\n");
        break;
    case 0x00:
        printf("Disk Type= No Disc\n");
        break;
    default:
        printf("Disk Type= OTHER DISK\n");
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

/*
================
FileGetFreeFile

Takes a free entry of the list of files. Returns its number, or -1 with a message when all ten are in use
================
*/
int FileGetFreeFile(void)
{
    int i;

    for (i = 0; i < 10; i++) {
        if (fp[i].inuse == 0) {
            fp[i].inuse = 1;
            fp[i].offset = 0;
            return i;
        }
    }
    printf("CDERROR in FILE.C no free handles\n");
    return -1;
}

/*
================
FileOpen

Looks a file up on the disc and returns its number, even if it isn't there: then only a message is printed.
BUG: when all ten entries are in use the number is -1, and what is found is written in front of the list
================
*/
int FileOpen(char *name)
{
    char s[256];
    int ret;    // our name

    memset(s, 0, sizeof(s));
    sprintf(s, "\\%s;1", name);
    printf("opening file %s\n", name);
    sceCdDiskReady(0);
    sceCdSync(0);

    file_count = FileGetFreeFile();

    ret = sceCdSearchFile(&fp[file_count].fp, s);
    if (ret == 0) {
        printf("sceCdSearchFile cmd fail:%d\n", ret);
    }
    return file_count;
}

/*
================
FileSeek

Moves the reading position to offset. In mode 2 it only returns the length
================
*/
int FileSeek(int file, int offset, int mode)
{
    int sec;

    if (mode == 2) {
        return fp[file].fp.size;
    }

    sec = offset / 2048;
    fp[file].offset = offset;
    sceCdDiskReady(0);

    sceCdSeek(fp[file].fp.lsn + sec);
    sceCdSync(0);
    return 0;
}

/*
================
FileGetOldestBuffer

Returns the number of the sector in the cache that came in first
================
*/
int FileGetOldestBuffer(void)
{
    int index;
    int i;
    int old;

    index = 0;
    old = 0x7FFFFFFF;
    for (i = 0; i < 60; i++) {
        if (cdbuffer[i].age < old) {
            old = cdbuffer[i].age;
            index = i;
        }
    }
    return index;
}

/*
================
FileGetCachedSector

Copies a sector from the cache to buffer. Returns 0 if it isn't there
================
*/
int FileGetCachedSector(int sector, char *buffer)
{
    int i;

    for (i = 0; i < 60; i++) {
        if (cdbuffer[i].sector_nr == sector) {
            memcpy(buffer, cdbuffer[i].data, sizeof(cdbuffer[i].data));
            return 1;
        }
    }
    return 0;
}

/*
================
FileCDSector

Reads sectors, from the cache where all of them are there. From the disc, less than 31 are read as a block of 30 that
stays in the cache
================
*/
void FileCDSector(int sector, int nr_to_read, u_int *buffer)
{
    int i;
    int o;
    char *readbuf;
    int tc;

    readbuf = (char *) buffer;

    tc = 0;
    if (nr_to_read < 60) {
        for (i = sector; i < sector + nr_to_read; i++) {
            for (o = 0; o < 60; o++) {
                if (cdbuffer[o].sector_nr == i) {
                    tc++;
                    break;
                }
            }
        }
    }

    if (tc < nr_to_read) {
        int cache_nr;

        if (nr_to_read > 30) {
            sceCdRead(sector, nr_to_read, readbuf, &cdmode);
            sceCdSync(0);

            for (i = sector, o = 0; i < sector + nr_to_read; i++, o++) {
                readbuf = (char *) buffer + o * 2048;
                cache_nr = FileGetOldestBuffer();
                age_count++;
                cdbuffer[cache_nr].age = age_count;
                cdbuffer[cache_nr].sector_nr = i;
                memcpy128(cdbuffer[cache_nr].data, readbuf, 2048);
            }
        } else {
            sceCdRead(sector, 30, read_ahead, &cdmode);
            sceCdSync(0);

            memcpy128(buffer, read_ahead, nr_to_read * 2048);
            for (i = sector, o = 0; i < sector + 30; i++, o++) {
                readbuf = read_ahead + o * 2048;
                cache_nr = FileGetOldestBuffer();
                age_count++;
                cdbuffer[cache_nr].age = age_count;
                cdbuffer[cache_nr].sector_nr = i;
                memcpy128(cdbuffer[cache_nr].data, readbuf, 2048);
            }
        }
    } else {
        for (i = sector, o = 0; i < sector + nr_to_read; i++, o++) {
            int cached;    // our name

            cached = FileGetCachedSector(i, (char *) buffer + o * 2048);
            readbuf = (char *) buffer + o * 2048;
            if (!cached) {
                int cache_nr;

                sceCdRead(i, 1, readbuf, &cdmode);
                sceCdSync(0);
                printf("************* SHOULD NEVER GET HERE ************************\n");
                cache_nr = FileGetOldestBuffer();
                printf("cache nr %d\n", cache_nr);
                age_count++;
                cdbuffer[cache_nr].age = age_count;
                cdbuffer[cache_nr].sector_nr = i;
                memcpy128(cdbuffer[cache_nr].data, readbuf, 2048);
            }
        }
    }
}

/*
================
FileRead

Reads len bytes from the reading position on: the rest of its sector, whole sectors, and the beginning of the last one
================
*/
int FileRead(int file, char *buffer, int len)
{
    int secw;
    int secp;
    int firstsec;
    int firstrem;
    int sector;
    int firstsize;
    char *readbuf;

    readbuf = buffer;

    sceCdDiskReady(0);

    firstsec = fp[file].offset / 2048;
    firstrem = fp[file].offset % 2048;
    sector = fp[file].fp.lsn + firstsec;
    firstsize = 2048 - firstrem;
    firstsize = MIN(len, firstsize);

    FileCDSector(sector, 1, (u_int *) secbuf);
    sector++;
    memcpy128(readbuf, secbuf + firstrem, firstsize);
    readbuf += firstsize;
    fp[file].offset += firstsize;

    secw = (len - firstsize) / 2048;
    secp = (len - firstsize) % 2048;

    if (secw > 0) {
        FileCDSector(sector, secw, (u_int *) readbuf);
        sector += secw;
        readbuf += secw * 2048;
        fp[file].offset += secw * 2048;
    }

    if (secp > 0) {
        FileCDSector(sector, 1, (u_int *) secbuf);
        memcpy128(readbuf, secbuf, secp);
        fp[file].offset += secp;
    }
    return 0;
}

/*
================
FileClose

Gives the entry in the list of files back
================
*/
int FileClose(int file)
{
    fp[file].inuse = 0;
    fp[file].offset = 0;
    return 0;
}

/*
================
FileLength

Returns the length of an open file in bytes, and goes to its start
================
*/
int FileLength(int file)
{
    int len;

    len = FileSeek(file, 0, 2);
    FileSeek(file, 0, 0);
    return len;
}

/*
================
FileReadAlloc

Reads a whole file into new memory. Returns it, or NULL
================
*/
char *FileReadAlloc(char *name)
{
    int f;
    int len;
    char *m;
    int ret;    // our name

    f = FileOpen(name);
    if (f < 0) {
        printf("failed to open file %s\n", name);
        return NULL;
    }
    len = FileSeek(f, 0, 2);
    len += 1023;
    len &= ~1023;
    FileSeek(f, 0, 0);
    m = memalign(16, len);
    ret = FileRead(f, m, len);
    if (ret <= 0) {    // BUG: FileRead always returns 0, so the message appears for every file
        printf("failed to read from file %s\n", name);
    }

    FileClose(f);
    return m;
}

/*
================
FileWrite

Writes to a file on the development host
================
*/
int FileWrite(int file, char *buffer, int len)
{
    return sceWrite(file, buffer, len);
}

/*
================
FileOpenWrite

Opens a new file on the development host for writing
================
*/
int FileOpenWrite(char *name)
{
    char s[256];

    memset(s, 0, sizeof(s));
    sprintf(s, "host0:%s", name);
    return sceOpen(s, 0x603);
}
