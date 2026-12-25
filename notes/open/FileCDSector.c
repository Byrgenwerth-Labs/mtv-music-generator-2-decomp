// FileCDSector, of file.c: open. 26 of 198 instructions differ, all in the third loop.
// The shape is that of Music 3000 and Funkmaster Flex, the studio's later games with the same file.c: a number of its own for the place in
// the cache, and `o` counting the sectors. With it the first two loops match, and `buffer` and `readbuf` have the original's registers. (The
// American project's version is at 57.) In the third loop the original computes the addresses of `age` and `sector_nr` anew each time, here one of them
// is computed once: the original has no register left for it, because s2 isn't free, though nothing uses it. Music 3000 prints two
// messages there, so this is probably the trace of them. Tried there: six forms of the trace, and four of the loop.

#include "common.h"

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
        if (nr_to_read > 30) {
            sceCdRead(sector, nr_to_read, readbuf, &cdmode);
            sceCdSync(0);

            for (i = sector, o = 0; i < sector + nr_to_read; i++, o++) {
                int cache_nr;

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
                int cache_nr;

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
                cache_nr = FileGetOldestBuffer();
                age_count++;
                cdbuffer[cache_nr].age = age_count;
                cdbuffer[cache_nr].sector_nr = i;
                memcpy128(cdbuffer[cache_nr].data, readbuf, 2048);
            }
        }
    }
}
