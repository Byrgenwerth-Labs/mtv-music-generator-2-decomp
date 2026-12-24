// FileCDSector, of file.c: open. 57 of 198 instructions differ.
// The original keeps `buffer` (s5) and `readbuf` (s3) apart from the start, and reads into `readbuf` in the first case; here the two
// are one register. The debug info has these registers. In the third loop the original computes the addresses of `age` and
// `sector_nr` anew each time, here they are computed once. Each loop has a free line behind its brace, so it probably sets
// `readbuf` first. Tried: about 20 forms.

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

            for (i = sector; i < sector + nr_to_read; i++) {
                readbuf = (char *) buffer + (i - sector) * 2048;
                o = FileGetOldestBuffer();
                age_count++;
                cdbuffer[o].age = age_count;
                cdbuffer[o].sector_nr = i;
                memcpy128(cdbuffer[o].data, readbuf, 2048);
            }
        } else {
            sceCdRead(sector, 30, read_ahead, &cdmode);
            sceCdSync(0);

            memcpy128(readbuf, read_ahead, nr_to_read * 2048);
            for (i = sector; i < sector + 30; i++) {
                readbuf = read_ahead + (i - sector) * 2048;
                o = FileGetOldestBuffer();
                age_count++;
                cdbuffer[o].age = age_count;
                cdbuffer[o].sector_nr = i;
                memcpy128(cdbuffer[o].data, readbuf, 2048);
            }
        }
    } else {
        for (i = sector; i < sector + nr_to_read; i++) {
            readbuf = (char *) buffer + (i - sector) * 2048;
            if (!FileGetCachedSector(i, readbuf)) {
                sceCdRead(i, 1, readbuf, &cdmode);
                sceCdSync(0);

                o = FileGetOldestBuffer();
                age_count++;
                cdbuffer[o].age = age_count;
                cdbuffer[o].sector_nr = i;
                memcpy128(cdbuffer[o].data, readbuf, 2048);
            }
        }
    }
}
