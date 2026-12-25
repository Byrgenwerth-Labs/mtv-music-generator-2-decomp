// FileOpen, of file.c: open. 6 of 35 instructions differ, and the code is the same as in the American release.
// The original computes the address of file_count behind the call of sprintf and reuses the register of `name` for it (s0). It also saves
// s1, which it never uses. Here the address is computed at the start, in s1. Music 3000 prints "opening file %s\n" behind sprintf, and under
// `if (ret == 0)` "sceCdSearchFile cmd fail:%d\n" at the end, so s1 is probably the trace of the first message.
// A test of a variable that has no value yet, with dead statements in both arms, in that place leaves 2 instructions: the closest, but
// nobody would write it. Tried: the American project's 17 forms, 60 forms by hand and about 1,150 random ones.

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
