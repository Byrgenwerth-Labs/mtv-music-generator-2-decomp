#include "ee.h"

#define CACHE_LINE(p) ((void *)((u_int)(p) & ~63U))
extern void _sceSDC(void *, void *);
extern void _sceIDC(void *, void *);

/* Synchronize the cache range with COP0 interrupts masked. */
void SyncDCache(void *start, void *end)
{
    int status;
    READ_STATUS(status);
    status &= STATUS_EIE;
    if (status)
        DI();
    _sceSDC(CACHE_LINE(start), CACHE_LINE(end));
    if (status)
        EI();
}

/* Invalidate the cache range with COP0 interrupts masked. */
void InvalidDCache(void *start, void *end)
{
    int status;
    READ_STATUS(status);
    status &= STATUS_EIE;
    if (status)
        DI();
    _sceIDC(CACHE_LINE(start), CACHE_LINE(end));
    if (status)
        EI();
}
