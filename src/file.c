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

Copies count bytes. By its name it once did that by 16 at a time; in the release it is memcpy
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
FileGetFreeFile

Takes a free entry of the list of files. Returns its number, or -1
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
    return -1;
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

// What is left of a message that the release doesn't have: it gives no code, but the compiler gave out the registers with something here.
// Our name, and our form: what the original had isn't known. Only for FileReadAlloc
static inline void message_gone(void)
{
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

    f = FileOpen(name);
    if (f < 0) {
        return NULL;
    }
    len = FileSeek(f, 0, 2);
    len += 1023;
    len &= ~1023;
    FileSeek(f, 0, 0);
    m = memalign(16, len);
    if (FileRead(f, m, len) <= 0) {
        message_gone();    // Music 3000 prints "failed to read from file %s\n"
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
