// jwad.c -- reading files out of the game's archive (WAD.IND is the index, WAD.DAT the data), and a queue of loads

#include "common.h"

ASYNC_LOAD_QUEUE *ASyncQueue = NULL;
int MaxQueueItems = 0;
int ASyncOrderCount = 0;
int close_flag = 0;
INDEXHEADER *wadheader;
NAMETABLE *wadname;
FATTABLE *wadfat;
int wadfile;
void (*ASyncCallBack)();

/*
================
AsyncInit

Makes a queue for MaxItems loads and notes the function to call after each load. Returns 0, or -1 without memory.
================
*/
int AsyncInit(int MaxItems, void (*CallBack)())
{
    ASyncQueue = memalign(64, MaxItems * sizeof(ASYNC_LOAD_QUEUE));
    if (ASyncQueue) {
        close_flag = 0;
        memset(ASyncQueue, 0, MaxItems * sizeof(ASYNC_LOAD_QUEUE));
        MaxQueueItems = MaxItems;
        ASyncCallBack = CallBack;
        return 0;
    } else {
        return -1;
    }
}

/*
================
ASyncFree

Frees the queue. Returns 0, or -1 if there is none.
================
*/
int ASyncFree(void)
{
    if (ASyncQueue) {
        free(ASyncQueue);
        ASyncQueue = NULL;
        return 0;
    } else {
        return -1;
    }
}

/*
================
ASyncClose

Empties the queue and marks it to be freed.
================
*/
int ASyncClose(void)
{
    memset(ASyncQueue, 0, MaxQueueItems * sizeof(ASYNC_LOAD_QUEUE));
    close_flag = 1;
    return 0;
}

/*
================
AsyncAdd

Puts a load into the first free place of the queue. Returns the place, or -1 if the queue is full.
================
*/
int AsyncAdd(int type, int userId, char *filename)
{
    int i;
    ASYNC_LOAD_QUEUE *ASync;

    ASync = ASyncQueue;
    for (i = 0; i < MaxQueueItems; i++) {
        if (ASync->type == 0) {
            ASync->type = type;
            ASync->userId = userId;
            memset(ASync->filename, 0, sizeof(ASync->filename));
            memcpy(ASync->filename, filename, strlen(filename));
            ASync->order = ASyncOrderCount++;
            FlushCache(0);

            return i;
        }
        ASync++;
    }

    return -1;
}

/*
================
ASyncIsEmpty

Returns 0 if there is something in the queue, else 1.
================
*/
int ASyncIsEmpty(void)
{
    int i;
    ASYNC_LOAD_QUEUE *ASync;

    ASync = ASyncQueue;
    // BUG: ASync isn't moved on, so only the first place of the queue is looked at
    for (i = 0; i < MaxQueueItems; i++) {
        if (ASync->type) {
            return 0;
        }
    }
    return 1;
}

/*
================
ASyncProcessQueue

Does the oldest thing in the queue and calls the callback with what came out. Returns -1 if there is nothing to do.
================
*/
int ASyncProcessQueue(void)
{
    int i;
    int lowest;
    int lowval;
    ASYNC_LOAD_QUEUE *ASync;

    if (!ASyncQueue) {
        return -1;
    }

    ASync = ASyncQueue;
    lowval = 0x7FFFFFFF;
    for (i = 0; i < MaxQueueItems; i++) {
        if (ASync->type) {
            if (ASync->order < lowval) {
                lowval = ASync->order;
                lowest = i;
            }
        }
        ASync++;
    }
    // BUG: with an empty queue lowest has no value here, and the place it names is read before the test below
    ASync = &ASyncQueue[lowest];

    if (ASync->type == 0 || lowval == 0x7FFFFFFF) {
        return -1;
    }

    // BUG: each of these returns i, which is MaxQueueItems after the loop, not the place that was done
    if (ASync->type == 1) {
        int riff_nr;

        riff_nr = SS_load_library_riff(ASync->filename, 2);
        ASyncCallBack(ASync->type, ASync->userId, riff_nr, ASync->filename);
        memset(ASync, 0, sizeof(*ASync));
        return i;
    } else if (ASync->type == 2) {
        int sample_nr;

        sample_nr = SS_load_sample(ASync->filename, 0, 1);
        ASyncCallBack(ASync->type, ASync->userId, sample_nr, ASync->filename);
        memset(ASync, 0, sizeof(*ASync));
        return i;
    } else if (ASync->type == 3) {
        void *video_ptr;

        video_ptr = render_load_video_riff(ASync->filename, 1, 0, 0);
        ASyncCallBack(ASync->type, ASync->userId, video_ptr, ASync->filename);
        memset(ASync, 0, sizeof(*ASync));
        return i;
    } else if (ASync->type == 4) {
        SS_unload_jam_key(ASync->userId);
        Check_for_unused_samples();

        memset(ASync, 0, sizeof(*ASync));
        return i;
    }
    // BUG: after ASyncClose every place is empty and the function returns above, so the queue is never freed here
    if (close_flag) {
        ASyncFree();
    }

    return -1;
}

/*
================
WadInit

Reads the index of the archive (the header, the names and the places of the files) and opens the data file.
================
*/
void WadInit(void)
{
    char *p;

    p = FileReadAlloc("MG2DATA\\WAD.IND");

    wadheader = (INDEXHEADER *) p;
    p = (char *) (wadheader + 1);
    wadname = (NAMETABLE *) p;
    p = wadname[wadheader->nrnames].filename;
    wadfat = (FATTABLE *) p;

    wadfile = FileOpen("MG2DATA\\WAD.DAT");
}

/*
================
WadPos

Returns where the first character of s1 is in s2, or 0 if it isn't there.
================
*/
int WadPos(char *s1, char *s2)
{
    int i = 0;

    while (s2[i]) {
        if (s2[i] == *s1) {
            return i;
        }
        i++;
    }
    return 0;
}

/*
================
WadFindFile

Looks a path up in the archive. Returns the number of the file, -2 if a directory of the path doesn't exist, or -1 if
the file doesn't.
================
*/
int WadFindFile(char *name)
{
    int pos;
    int lastpos = 0;
    char dirname[28];
    short pdir;
    short found;
    int i;
    NAMETABLE *p;
    char indexname[28];

    pdir = 0;

    // each '/' is marked '*' while the path is walked, and put back when the file is found
    // BUG: it isn't put back when -1 or -2 is returned
    while ((pos = WadPos("/", name)) != 0) {
        name[pos] = '*';
        memset(dirname, 0, sizeof(dirname));
        memcpy(dirname, name + lastpos, pos - lastpos);
        lastpos = pos + 1;
        p = wadname;
        found = 0;
        for (i = 0; i < wadheader->nrnames; i++, p++) {
            // bit 15 of dirnr marks a directory
            if (p->dirnr == (pdir | ~0x7FFF)) {
                memset(indexname, 0, sizeof(indexname));
                memcpy(indexname, p->filename, sizeof(indexname));
                if (!strcasecmp(dirname, indexname)) {
                    pdir = p->fatentry;
                    found = 1;
                    break;
                }
            }
        }

        if (found == 0) {
            return -2;
        }
    }

    memset(dirname, 0, sizeof(dirname));
    memcpy(dirname, name + lastpos, strlen(name) - lastpos);
    p = wadname;
    for (i = 0; i < wadheader->nrnames; i++, p++) {
        if (p->dirnr == pdir) {
            memset(indexname, 0, sizeof(indexname));
            memcpy(indexname, p->filename, sizeof(indexname));
            if (!strcasecmp(dirname, indexname)) {
                while ((pos = WadPos("*", name)) != 0) {
                    name[pos] = '/';
                }
                return p->fatentry - 1;
                break;    // never reached, but the original has the jump
            }
        }
    }
    return -1;
}

/*
================
WadReadAlloc

Returns a new block with the whole file, or NULL if there is no such file.
================
*/
char *WadReadAlloc(char *name)
{
    char *buffer;
    int len;
    int index;
    FATTABLE *fat;

    index = WadFindFile(name);
    if (index == -1) {
        // nothing under this test in the release
    }
    if (index == -2) {
        // nothing under this test in the release
    }
    if (index < 0) {
        return NULL;
    }
    fat = &wadfat[index];
    len = fat->length;

    FileSeek(wadfile, fat->sector << 11, 0);
    buffer = memalign(64, len);
    FileRead(wadfile, buffer, len);

    return buffer;
}

/*
================
WadPositionFile

Moves the data file to the start of a file, for WadReadFile. Returns the file's length, or 0 if there is no such file.
================
*/
int WadPositionFile(char *name)
{
    int len;
    int index;
    FATTABLE *fat;

    index = WadFindFile(name);
    if (index == -1) {
        // nothing under this test in the release
    }
    if (index == -2) {
        // nothing under this test in the release
    }
    if (index < 0) {
        return 0;
    }
    fat = &wadfat[index];
    len = fat->length;
    FileSeek(wadfile, fat->sector << 11, 0);
    return len;
}

/*
================
WadReadFile

Reads the next bytes of the data file.
================
*/
int WadReadFile(char *buffer, int nrbytes)
{
    return FileRead(wadfile, buffer, nrbytes);
}

/*
================
WadFindFirst

Looks up the directory that a path leads to and sets ff to its first entry. Returns 0 if there is no such directory or
it is empty. The '/' of the path are replaced by spaces.
================
*/
int WadFindFirst(char *name, FINDFILE *ff)
{
    int pos;
    int lastpos = 0;
    int i;
    int foundit;
    char dirname[28];
    char indexname[28];

    ff->pdir = 0;
    while ((pos = WadPos("/", name)) != 0) {
        memset(dirname, 0, sizeof(dirname));
        memcpy(dirname, name + lastpos, pos - lastpos);
        name[pos] = ' ';
        lastpos = pos + 1;
        ff->p = wadname;

        foundit = 0;
        for (i = 0; i < wadheader->nrnames; i++, ff->p++) {
            if ((ff->p->dirnr & 0x8000) && (ff->p->dirnr & 0x7FFF) == ff->pdir) {
                memset(indexname, 0, sizeof(indexname));
                memcpy(indexname, ff->p->filename, sizeof(indexname));
                if (!strcasecmp(dirname, indexname)) {
                    ff->pdir = ff->p->fatentry;
                    foundit = 1;
                    break;
                }
            }
        }

        if (foundit == 0) {
            return 0;
        }
    }
    ff->p = wadname;
    for (i = 0; i < wadheader->nrnames; i++, ff->p++) {
        if ((ff->p->dirnr & 0x7FFF) == ff->pdir) {
            return 1;
        }
    }
    return 0;
}

/*
================
WadFindNext

Moves ff to the next entry of its directory. Returns 0, and stays, at the last one.
================
*/
int WadFindNext(FINDFILE *ff)
{
    ff->p++;
    if ((ff->p->dirnr & 0x7FFF) != ff->pdir) {
        ff->p--;
        return 0;
    }
    return 1;
}

/*
================
WadFindPrev

Moves ff to the entry before. Returns 0, and stays, at the first one.
================
*/
int WadFindPrev(FINDFILE *ff)
{
    if (ff->p == wadname) {
        return 0;
    }
    ff->p--;
    if ((ff->p->dirnr & 0x7FFF) != ff->pdir) {
        ff->p++;
        return 0;
    }
    return 1;
}

/*
================
DirectoryRead

Finds the entries of a directory of the archive and counts them. A directory with the entry EMPTY_DIRECTORY counts
none.
================
*/
void DirectoryRead(DIRECTORYINFO *directoryinfo, char *subdir)
{
    FINDFILE entry;
    char filename[100];

    directoryinfo->top = NULL;
    directoryinfo->entries = 0;

    sprintf(filename, "%s/", subdir);
    if (WadFindFirst(filename, &entry)) {
        directoryinfo->top = entry.p;
        if (!strncmp(entry.p->filename, "EMPTY_DIRECTORY", 15)) {
            return;
        }
        directoryinfo->entries = 1;
        while (WadFindNext(&entry)) {
            directoryinfo->entries++;
        }
    }
}

/*
================
DirectoryCount


================
*/
int DirectoryCount(DIRECTORYINFO *directoryinfo)
{
    return directoryinfo->entries;
}

/*
================
DirectoryItem

Copies the name of an entry to outbuffer.
================
*/
void DirectoryItem(DIRECTORYINFO *directoryinfo, int index, char *outbuffer)
{
    memcpy(outbuffer, directoryinfo->top[index].filename, 28);
}

/*
================
DirectoryGetPath

Writes the path of the directory, each name followed by '/', to outbuffer. It walks up from the directory to the root.
================
*/
void DirectoryGetPath(DIRECTORYINFO *directoryinfo, char *outbuffer)
{
    int parent;
    int i;
    int found;
    NAMETABLE *nt;
    char s[80];

    *outbuffer = '\0';
    if (!directoryinfo->top) {
        return;
    }
    parent = directoryinfo->top->dirnr & 0x7FFF;
    while (parent) {
        nt = wadname;
        found = 0;
        for (i = 0; i < wadheader->nrnames; i++, nt++) {
            if ((nt->dirnr & 0x8000) > 0 && nt->fatentry == parent) {
                parent = nt->dirnr & 0x7FFF;
                sprintf(s, "%s/%s", nt->filename, outbuffer);
                strcpy(outbuffer, s);
                found = 1;
                break;
            }
        }

        if (found == 0) {
            break;
        }
    }
}
