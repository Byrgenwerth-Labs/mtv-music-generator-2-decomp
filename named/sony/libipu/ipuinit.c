#include "libipu.h"

/* Version record from the ipuinit.c data segment. */
static char __ps2_libinfo__[16] = "PsIIlibipu  2100";

/* Default intra matrix in scan order, followed by one flat row of quadword data. */
static u_char iqval[80] __attribute__((aligned(16))) = {
     8,16,16,19,16,19,22,22,22,22,22,22,26,24,26,27,
    27,27,26,26,26,26,27,27,27,29,29,29,34,34,34,29,
    29,29,27,27,29,29,32,32,34,34,37,38,37,35,35,34,
    35,38,38,40,40,40,48,48,46,46,56,56,58,69,69,83,
    16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16
};
static u_short vqval[16] __attribute__((aligned(16))) = {
    0,1057,2114,992,4228,5285,6342,7399,
    31,9513,10570,31744,12684,13741,32767,14798
};

/* Each quadword is a separate write to the FIFO. */
static __inline__ void pushFIFO(u_long128 value)
{
    IPU_IN_FIFO = value;
}

/* Reset IPU input and load both quantization matrices, the VQ table and thresholds.
 * setChannelControl uses COP0 interrupt control to stop DMA safely. */
void sceIpuInit(void)
{
    u_long128 *iq = (u_long128 *)iqval;
    u_long128 *vq = (u_long128 *)vqval;
    setChannelControl(&D4_CHCR, DMA_TO_DEVICE);
    IPU_CTRL = IPU_RESET;
    WAIT_IPU();
    IPU_CMD = IPU_BCLR;
    WAIT_IPU();
    pushFIFO(iq[0]);
    pushFIFO(iq[1]);
    pushFIFO(iq[2]);
    pushFIFO(iq[3]);
    pushFIFO(iq[4]);
    pushFIFO(iq[4]);
    pushFIFO(iq[4]);
    pushFIFO(iq[4]);
    IPU_CMD = IPU_SETIQ;
    WAIT_IPU();
    IPU_CMD = IPU_SETNIQ;
    WAIT_IPU();
    pushFIFO(vq[0]);
    pushFIFO(vq[1]);
    IPU_CMD = IPU_SETVQ;
    WAIT_IPU();
    IPU_CMD = IPU_SETH;
    WAIT_IPU();
    IPU_CTRL = IPU_RESET;
    WAIT_IPU();
    IPU_CMD = IPU_BCLR;
    WAIT_IPU();
}
