// FileOpen, of file.c: open. 6 of 35 instructions differ.
// The original computes the address of file_count behind the call of sprintf and reuses the register of `name` for it (s0). Here it
// is computed at the start, in s1. Tried: 17 forms, among them a local for the number or for the result of sceCdSearchFile.

#include "common.h"

/*
================
FileOpen

Looks a file up on the disc. Returns its number
================
*/
int FileOpen(char *name)
{
    char s[256];

    memset(s, 0, sizeof(s));
    sprintf(s, "\\%s;1", name);

    sceCdDiskReady(0);
    sceCdSync(0);

    file_count = FileGetFreeFile();
    sceCdSearchFile(&fp[file_count].fp, s);
    return file_count;
}
