// FileReadAlloc, of file.c: open. 11 of 38 instructions differ.
// All of them differ by their register: f is in s1 and m in s2 in the original (the debug info says so too), here the other way
// round. Tried: 16 forms, among them `len` rounded in one statement, m set to NULL at its declaration, and nested tests.

#include "common.h"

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
    FileRead(f, m, len);

    FileClose(f);
    return m;
}
