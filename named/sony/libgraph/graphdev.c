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
    PSMZ16S = 58
};

/* Reset the GS through CSR or flush its pipeline. The CSR is a 64-bit port. */
void sceGsResetGraph(short mode, short inter, short omode, short ffmode)
{
    sceGsGParam *param;
    switch (mode) {
    case 0:
        param = sceGsGetGParam();
        DPUT_D(GS_CSR, GS_RESET);
        param->sceGsVersion = (DGET_D(GS_CSR) >> 16) & 0xff;
        param->sceGsInterMode = inter;
        param->sceGsOutMode = omode;
        GsPutIMR(0xff00);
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

/* Encode a main-memory or scratchpad address for D1_MADR. */
static __inline__ u_int dmaAddress(void *p)
{
    u_int address = (u_int)p;
    if ((address & 0x70000000) == 0x70000000)
        return (address & 0x0fffffff) | 0x80000000;
    return address & 0x0fffffff;
}

/* Restore the GS, GIF and VIF1 ports after a stalled readback. */
static __inline__ int abortRead(const char *message)
{
    printf(message);
    DPUT_D(GS_CSR, GS_FLUSH);
    DPUT_D(GS_BUSDIR, 0);
    DPUT_W(GIF_CTRL, 1);
    DPUT_W(VIF1_FBRST, 1);
    return -1;
}

/* Read VRAM via VIF1, with DMA for blocks of eight quadwords and LQ for
 * the FIFO tail. The final SQ sends the VIF command to unmask path 3. */
int sceGsExecStoreImage(sceGsStoreImage *sp, u_long128 *dstaddr)
{
    static u_long128 init_mp3 = 0x06000000;
    u_long128 tail;
    u_int ticks = 0;
    int dma = 0, extra = 0, partial = 0, discard = 0, padded = 0;
    int width = sp->trxreg.RRW, height = sp->trxreg.RRH;
    int psm = sp->bitbltbuf.SPSM;
    int mask, i, bytes;
    switch (psm) {
    case PSMCT32:
    case PSMZ32:
        bytes = width * height * 4;
        dma = (bytes >> 4) & ~7U;
        extra = (bytes >> 4) & 7;
        partial = bytes & 15;
        if (partial) {
            padded = (height + 3) & 0x1ffc;
            discard = (width * padded >> 2) - dma - extra - 1;
        } else {
            padded = height;
            discard = 0;
        }
        break;
    case PSMCT24:
    case PSMZ24:
        bytes = width * height * 3;
        dma = (bytes >> 4) & ~7U;
        extra = (bytes >> 4) & 7;
        partial = bytes & 15;
        if (partial) {
            padded = (height + 15) & 0x1ff0;
            discard = (width * padded * 3 >> 4) - dma - extra - 1;
        } else {
            padded = height;
            discard = 0;
        }
        break;
    case PSMCT16:
    case PSMCT16S:
    case PSMZ16:
    case PSMZ16S:
        bytes = width * height * 2;
        dma = (bytes >> 4) & ~7U;
        extra = (bytes >> 4) & 7;
        partial = bytes & 15;
        if (partial) {
            padded = (height + 7) & ~7U;
            discard = (width * padded >> 3) - dma - extra - 1;
        } else {
            padded = height;
            discard = 0;
        }
        break;
    case PSMT8:
    case PSMT8H:
        bytes = width * height;
        dma = (bytes >> 4) & ~7U;
        extra = (bytes >> 4) & 7;
        partial = bytes & 15;
        if (partial) {
            padded = (height + 7) & ~7U;
            discard = (width * padded >> 4) - dma - extra - 1;
        } else {
            padded = height;
            discard = 0;
        }
        break;
    case PSMT4:
    case PSMT4HL:
    case PSMT4HH:
        bytes = width * height >> 1;
        dma = (bytes >> 4) & ~7U;
        extra = (bytes >> 4) & 7;
        partial = bytes & 15;
        if (partial) {
            padded = (height + 7) & ~7U;
            discard = (width * padded >> 5) - dma - extra - 1;
        } else {
            padded = height;
            discard = 0;
        }
        break;
    }
    if (partial)
        *(u_long *)UNCACHED(&sp->trxreg) = ((u_long)padded << 32) | sp->trxreg.RRW;

    while (DGET_W(D1_CHCR) & DMA_START) {
        if (ticks++ > SYNC_LIMIT) {
            printf("sceGsExecStoreImage: DMA Ch.1 does not terminate\r\n");
            return -1;
        }
    }
    mask = GsPutIMR(GsGetIMR() | IMR_FINISH);
    DPUT_D(GS_CSR, GS_FINISH);
    DPUT_W(D1_QWC, sizeof(*sp) / sizeof(u_long128));
    DPUT_W(D1_MADR, dmaAddress(sp));
    DPUT_W(D1_CHCR, DMA_START | DMA_SEND);
    while (DGET_W(D1_CHCR) & DMA_START) {
        if (ticks++ > SYNC_LIMIT) {
            printf("sceGsExecStoreImage: DMA Ch.1 does not terminate\r\n");
            return -1;
        }
    }
    while (!(DGET_D(GS_CSR) & GS_FINISH)) {
        if (ticks++ > SYNC_LIMIT) {
            printf("sceGsExecStoreImage: GS does not terminate\r\n");
            DPUT_Q(VIF1_FIFO, init_mp3);
            return -1;
        }
    }
    DPUT_W(VIF1_STAT, VIF1_REVERSE);
    DPUT_D(GS_BUSDIR, 1);
    if (dma) {
        DPUT_W(D1_QWC, dma);
        DPUT_W(D1_MADR, dmaAddress(dstaddr));
        DPUT_W(D1_CHCR, DMA_START);
        while (DGET_W(D1_CHCR) & DMA_START)
            if (ticks++ > SYNC_LIMIT)
                return abortRead("sceGsExecStoreImage: DMA Ch.1 (GS->MEM) does not terminate\r\n");
    }
    for (i = 0; i < extra; i++) {
        while (!(DGET_W(VIF1_STAT) & VIF1_COUNT))
            if (ticks++ > SYNC_LIMIT)
                return abortRead("sceGsExecStoreImage: Enough data does not reach VIF1\n");
        dstaddr[dma + i] = DGET_Q(VIF1_FIFO);
    }
    if (partial) {
        while (!(DGET_W(VIF1_STAT) & VIF1_COUNT))
            if (ticks++ > SYNC_LIMIT)
                return abortRead("sceGsExecStoreImage: Enough data does not reach VIF1\n");
        tail = DGET_Q(VIF1_FIFO);
        for (i = 0; i < partial; i++)
            ((u_char *)&dstaddr[dma + extra])[i] = ((u_char *)&tail)[i];
        for (i = 0; i < discard; i++) {
            while (!(DGET_W(VIF1_STAT) & VIF1_COUNT))
                if (ticks++ > SYNC_LIMIT)
                    return abortRead("sceGsExecStoreImage: Enough data does not reach VIF1\n");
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

/* Wait on the five device registers and identify the source of a timeout. */
static __inline__ const char *waitPath(void)
{
    u_int ticks = 0;
    if (DGET_W(D1_CHCR) & DMA_START) {
        do {
            if (ticks++ > SYNC_LIMIT)
                return "sceGsSyncPath: DMA Ch.1 does not terminate\r\n";
        } while (DGET_W(D1_CHCR) & DMA_START);
    }
    if (DGET_W(D2_CHCR) & DMA_START) {
        do {
            if (ticks++ > SYNC_LIMIT)
                return "sceGsSyncPath: DMA Ch.2 does not terminate\r\n";
        } while (DGET_W(D2_CHCR) & DMA_START);
    }
    if (DGET_W(VIF1_STAT) & VIF1_BUSY) {
        do {
            if (ticks++ > SYNC_LIMIT)
                return "sceGsSyncPath: VIF1 does not terminate\r\n";
        } while (DGET_W(VIF1_STAT) & VIF1_BUSY);
    }
    if (vuStatus() & VU1_BUSY) {
        do {
            if (ticks++ > SYNC_LIMIT)
                return "sceGsSyncPath: VU1 does not terminate\r\n";
        } while (vuStatus() & VU1_BUSY);
    }
    if (DGET_W(GIF_STAT) & GIF_BUSY) {
        do {
            if (ticks++ > SYNC_LIMIT)
                return "sceGsSyncPath: GIF does not terminate\r\n";
        } while (DGET_W(GIF_STAT) & GIF_BUSY);
    }
    return NULL;
}

/* Wait for the graphics path or report a five-bit busy mask. VU1 is
 * polled with CFC2. This build has a fixed polling limit. */
int sceGsSyncPath(int mode, u_short timeout)
{
    int busy = 0;
    if (!mode) {
        const char *error = waitPath();
        if (error)
            return pathTimeout(error);
        return 0;
    }
    if (DGET_W(D1_CHCR) & DMA_START) busy |= 1;
    if (DGET_W(D2_CHCR) & DMA_START) busy |= 2;
    if (DGET_W(VIF1_STAT) & VIF1_BUSY) busy |= 4;
    if (vuStatus() & VU1_BUSY) busy |= 8;
    if (DGET_W(GIF_STAT) & GIF_BUSY) busy |= 16;
    return busy;
}
