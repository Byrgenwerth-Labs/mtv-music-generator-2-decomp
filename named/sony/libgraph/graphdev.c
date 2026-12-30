/* .mdebug lists graphdev.c separately for each of these entry points. */
#include "libgraph.h"
#include "eeio.h"

enum {
    GS_RESET = 0x200, GS_FLUSH = 0x100, GS_FINISH = 2, IMR_FINISH = 0x200,
    VBLANK_START = 2, DMA_START = 0x100, DMA_SEND = 1, VIF1_REVERSE = 0x800000,
    VIF1_COUNT = 0x1f000000, VIF1_BUSY = VIF1_COUNT | 3,
    VU1_BUSY = 0x100, GIF_BUSY = 0xc00, SYNC_LIMIT = 0x1000000,
    PSMCT32 = 0, PSMCT24, PSMCT16, PSMCT16S = 10, PSMT8 = 19, PSMT4,
    PSMT8H = 27, PSMT4HL = 36, PSMT4HH = 44, PSMZ32 = 48, PSMZ24, PSMZ16,
    PSMZ16S = 58, RESET_PORT = 1,
    GS_MASK_INTERRUPTS = 0xff00, SCRATCHPAD = 0x70000000,
    DMA_ADDRESS_MASK = 0x0fffffff, DMA_SCRATCHPAD = 0x80000000
};

#define VIF_UNMASK_PATH3 0x06000000

/* Reset the GS through CSR or flush its pipeline. The CSR is a 64-bit port. */
void sceGsResetGraph(short mode, short inter, short omode, short ffmode)
{
    sceGsGParam *param;
    switch (mode) {
    case 0:
        param = sceGsGetGParam();
        DPUT_D(GS_CSR, GS_RESET);
        param->sceGsInterMode = inter;
        param->sceGsOutMode = omode;
        param->sceGsVersion = (DGET_D(GS_CSR) >> 16) & 0xff;
        GsPutIMR(GS_MASK_INTERRUPTS);
        param->sceGsFFMode = ffmode != 0;
        if (param->sceGsVSCfunc) {
            DisableIntc(VBLANK_START);
            RemoveIntcHandler(VBLANK_START, param->sceGsVSCid);
            param->sceGsVSCfunc = NULL;
            param->sceGsVSCid = 0;
        }
        SetGsCrt(inter & 1, omode & 0xff, ffmode & 1);
        break;
    case 1:
        DPUT_D(GS_CSR, GS_FLUSH);
        break;
    }
}

/* Write a main-memory or scratchpad address to the D1_MADR port. */
static __inline__ void setMadr(const void *p)
{
    u_int address = (u_int)p;
    if ((address & SCRATCHPAD) == SCRATCHPAD)
        DPUT_W(D1_MADR, (address & DMA_ADDRESS_MASK) | DMA_SCRATCHPAD);
    else
        DPUT_W(D1_MADR, address & DMA_ADDRESS_MASK);
}

/* Restore the GS, GIF and VIF1 ports after a stalled readback. */
static __inline__ int abortRead(const char *message)
{
    printf(message);
    DPUT_D(GS_CSR, GS_FLUSH);
    DPUT_D(GS_BUSDIR, 0);
    DPUT_W(GIF_CTRL, RESET_PORT);
    DPUT_W(VIF1_FBRST, RESET_PORT);
    return -1;
}

/* Test for an idle channel before sending the packet and again after launch. */
#define WAIT_D1_SEND(ticks) \
    if (DGET_W(D1_CHCR) & DMA_START) { \
        do { \
            if ((ticks)++ > SYNC_LIMIT) { \
                printf("sceGsExecStoreImage: DMA Ch.1 does not terminate\r\n"); \
                return -1; \
            } \
        } while (DGET_W(D1_CHCR) & DMA_START); \
    }

/* FIFO reads consume data. Check FQC before popping each quadword. */
#define WAIT_VIF1_DATA(ticks) \
    if (!(DGET_W(VIF1_STAT) & VIF1_COUNT)) { \
        do { \
            if ((ticks)++ > SYNC_LIMIT) \
                return abortRead("sceGsExecStoreImage: Enough data does not reach VIF1\n"); \
        } while (!(DGET_W(VIF1_STAT) & VIF1_COUNT)); \
    }

/* Read VRAM via VIF1, with DMA for blocks of eight quadwords and LQ for
 * the FIFO tail. The final SQ sends the VIF command to unmask path 3. */
int sceGsExecStoreImage(sceGsStoreImage *sp, u_long128 *dstaddr)
{
    static u_long128 init_mp3 = VIF_UNMASK_PATH3;
    u_long128 tail;
    u_int ticks = 0;
    int dma = 0, extra = 0, partial = 0, discard = 0, padded = 0;
    int width = sp->trxreg.RRW, height = sp->trxreg.RRH;
    int psm = sp->bitbltbuf.SPSM;
    int mask, i, bytes, qwords;

    /* DMA takes sets of eight quadwords. For a short tail, request whole
     * rows and drain the surplus from the FIFO after copying the last bytes. */
    switch (psm) {
    case PSMCT32:
    case PSMZ32:
        bytes = width * height * 4;
        partial = bytes & 15;
        extra = (bytes >> 4) & 7;
        dma = (bytes >> 4) & ~7U;
        if (!partial) {
            padded = height;
            discard = 0;
        } else {
            padded = (height + 3) & ~3U;
            qwords = width * padded >> 2;
            discard = qwords - dma - extra - 1;
        }
        break;
    case PSMCT24:
    case PSMZ24:
        bytes = width * height * 3;
        partial = bytes & 15;
        extra = (bytes >> 4) & 7;
        dma = (bytes >> 4) & ~7U;
        if (!partial) {
            padded = height;
            discard = 0;
        } else {
            padded = (height + 15) & ~15U;
            qwords = width * padded * 3 >> 4;
            discard = qwords - dma - extra - 1;
        }
        break;
    case PSMCT16:
    case PSMCT16S:
    case PSMZ16:
    case PSMZ16S:
        bytes = width * height * 2;
        partial = bytes & 15;
        extra = (bytes >> 4) & 7;
        dma = (bytes >> 4) & ~7U;
        if (!partial) {
            padded = height;
            discard = 0;
        } else {
            padded = (height + 7) & ~7U;
            qwords = width * padded >> 3;
            discard = qwords - dma - extra - 1;
        }
        break;
    case PSMT8:
    case PSMT8H:
        bytes = width * height;
        partial = bytes & 15;
        extra = (bytes >> 4) & 7;
        dma = (bytes >> 4) & ~7U;
        if (!partial) {
            padded = height;
            discard = 0;
        } else {
            padded = (height + 7) & ~7U;
            qwords = width * padded >> 4;
            discard = qwords - dma - extra - 1;
        }
        break;
    case PSMT4:
    case PSMT4HL:
    case PSMT4HH:
        bytes = width * height >> 1;
        partial = bytes & 15;
        extra = (bytes >> 4) & 7;
        dma = (bytes >> 4) & ~7U;
        if (!partial) {
            padded = height;
            discard = 0;
        } else {
            padded = (height + 7) & ~7U;
            qwords = width * padded >> 5;
            discard = qwords - dma - extra - 1;
        }
        break;
    }
    if (partial)
        *(u_long *)UNCACHED(&sp->trxreg) = sp->trxreg.RRW | ((u_long)padded << 32);

    WAIT_D1_SEND(ticks);
    mask = GsPutIMR(GsGetIMR() | IMR_FINISH);
    DPUT_D(GS_CSR, GS_FINISH);
    DPUT_W(D1_QWC, sizeof(*sp) / sizeof(u_long128));
    setMadr(sp);
    DPUT_W(D1_CHCR, DMA_START | DMA_SEND);
    WAIT_D1_SEND(ticks);
    if (!(DGET_D(GS_CSR) & GS_FINISH)) {
        do {
            if (ticks++ > SYNC_LIMIT) {
                printf("sceGsExecStoreImage: GS does not terminate\r\n");
                DPUT_Q(VIF1_FIFO, init_mp3);
                return -1;
            }
        } while (!(DGET_D(GS_CSR) & GS_FINISH));
    }
    DPUT_W(VIF1_STAT, VIF1_REVERSE);
    DPUT_D(GS_BUSDIR, 1);
    if (dma) {
        DPUT_W(D1_QWC, dma);
        setMadr(dstaddr);
        DPUT_W(D1_CHCR, DMA_START);
        if (DGET_W(D1_CHCR) & DMA_START) {
            do {
                if (ticks++ > SYNC_LIMIT)
                    return abortRead("sceGsExecStoreImage: DMA Ch.1 (GS->MEM) does not terminate\r\n");
            } while (DGET_W(D1_CHCR) & DMA_START);
        }
    }
    for (i = 0; i < extra; i++) {
        WAIT_VIF1_DATA(ticks);
        dstaddr[dma + i] = DGET_Q(VIF1_FIFO);
    }
    if (partial) {
        WAIT_VIF1_DATA(ticks);
        tail = DGET_Q(VIF1_FIFO);
        for (i = 0; i < partial; i++)
            ((u_char *)&dstaddr[dma + extra])[i] = ((u_char *)&tail)[i];
        for (i = 0; i < discard; i++) {
            WAIT_VIF1_DATA(ticks);
            /* Pop each surplus quadword into the same staging area. */
            tail = DGET_Q(VIF1_FIFO);
        }
    }
    DPUT_W(VIF1_STAT, 0);
    DPUT_D(GS_BUSDIR, 0);
    GsPutIMR(mask);
    DPUT_D(GS_CSR, GS_FINISH);
    DPUT_Q(VIF1_FIFO, init_mp3);
    return 0;
}

/* Read VU execution status through COP2's VPU-STAT register. */
static __inline__ u_int vuStatus(void)
{
    u_int status;
    __asm__ volatile("cfc2 %0,$vi29" : "=r"(status));
    return status;
}

/* Print the hardware state after a path timeout. */
static __inline__ int pathTimeout(const char *message)
{
    printf(message);
    printf("\t<D1_CHCR=%08x:", DGET_W(D1_CHCR));
    printf("D1_TADR=%08x:", DGET_W(D1_TADR));
    printf("D1_MADR=%08x:", DGET_W(D1_MADR));
    printf("D1_QWC=%08x>\r\n", DGET_W(D1_QWC));
    printf("\t<D2_CHCR=%08x:", DGET_W(D2_CHCR));
    printf("D2_TADR=%08x:", DGET_W(D2_TADR));
    printf("D2_MADR=%08x:", DGET_W(D2_MADR));
    printf("D2_QWC=%08x>\r\n", DGET_W(D2_QWC));
    printf("\t<VIF1_STAT=%08x:", DGET_W(VIF1_STAT));
    printf("GIF_STAT=%08x>\r\n", DGET_W(GIF_STAT));
    return -1;
}

enum { BUSY_DMA1 = 1, BUSY_DMA2 = 2, BUSY_VIF1 = 4, BUSY_VU1 = 8, BUSY_GIF = 16 };

/* Wait for each stage, or report a bit for each busy stage in poll mode.
 * VU1 status reads use COP2. This version ignores timeout and uses SYNC_LIMIT. */
int sceGsSyncPath(int mode, u_short timeout)
{
    u_int ticks = 0;
    int busy = 0;
    u_int status, vu, dma1, dma2, vif, gif;

    if (!mode) {
        status = DGET_W(D1_CHCR);
        while (status & DMA_START) {
            if (ticks++ > SYNC_LIMIT)
                return pathTimeout("sceGsSyncPath: DMA Ch.1 does not terminate\r\n");
            status = DGET_W(D1_CHCR);
        }
        status = DGET_W(D2_CHCR);
        while (status & DMA_START) {
            if (ticks++ > SYNC_LIMIT)
                return pathTimeout("sceGsSyncPath: DMA Ch.2 does not terminate\r\n");
            status = DGET_W(D2_CHCR);
        }
        status = DGET_W(VIF1_STAT);
        while (status & VIF1_BUSY) {
            if (ticks++ > SYNC_LIMIT)
                return pathTimeout("sceGsSyncPath: VIF1 does not terminate\r\n");
            status = DGET_W(VIF1_STAT);
        }
        vu = vuStatus();
        while (vu & VU1_BUSY) {
            if (ticks++ > SYNC_LIMIT)
                return pathTimeout("sceGsSyncPath: VU1 does not terminate\r\n");
            vu = vuStatus();
        }
        status = DGET_W(GIF_STAT);
        while (status & GIF_BUSY) {
            if (ticks++ > SYNC_LIMIT)
                return pathTimeout("sceGsSyncPath: GIF does not terminate\r\n");
            status = DGET_W(GIF_STAT);
        }
        return 0;
    }
    /* In poll mode sample each port once, in pipeline order. */
    dma1 = DGET_W(D1_CHCR);
    dma2 = DGET_W(D2_CHCR);
    vif = DGET_W(VIF1_STAT);
    vu = vuStatus();
    gif = DGET_W(GIF_STAT);
    if (dma1 & DMA_START) busy |= BUSY_DMA1;
    if (dma2 & DMA_START) busy |= BUSY_DMA2;
    if (vif & VIF1_BUSY) busy |= BUSY_VIF1;
    if (vu & VU1_BUSY) busy |= BUSY_VU1;
    if (gif & GIF_BUSY) busy |= BUSY_GIF;
    return busy;
}
