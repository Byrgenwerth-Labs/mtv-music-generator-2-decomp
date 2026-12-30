#include "libipu.h"

/* Stop input, drain the output FIFO and save IPU state. setChannelControl uses COP0 DI/EI. */
void sceIpuStopDMA(sceIpuDmaEnv *env)
{
    setChannelControl(&D4_CHCR, DMA_TO_DEVICE);
    env->d4madr = D4_MADR;
    env->d4tadr = D4_TADR;
    env->d4qwc = D4_QWC;
    env->d4chcr = D4_CHCR;
    WAIT_WHILE(IPU_CTRL & IPU_OF_COUNT);
    setChannelControl(&D3_CHCR, 0);
    env->d3madr = D3_MADR;
    env->d3qwc = D3_QWC;
    env->d3chcr = D3_CHCR;
    env->ipubp = IPU_BP;
    env->ipuctrl = IPU_CTRL;
}

/* Rewind the input by the buffered quadwords and restore both channels.
 * Channel restarts use the COP0-protected channel setup. */
void sceIpuRestartDMA(sceIpuDmaEnv *env)
{
    u_int bp = env->ipubp & IPU_BP_MASK;
    u_int buffered = ((env->ipubp >> 16) & 3) + ((env->ipubp >> 8) & 15);
    u_int count = env->d4qwc + buffered;
    u_int address = env->d4madr - buffered * 16;
    u_int control;
    if (env->d3madr && env->d3qwc) {
        D3_MADR = env->d3madr;
        D3_QWC = env->d3qwc;
        control = env->d3chcr | DMA_START;
        setChannelControl(&D3_CHCR, control);
    }
    WAIT_IPU();
    IPU_CMD = IPU_BCLR | bp;
    WAIT_IPU();
    if (address && count) {
        D4_MADR = address;
        D4_TADR = env->d4tadr;
        D4_QWC = count;
        control = env->d4chcr | DMA_START;
        setChannelControl(&D4_CHCR, control);
    }
}
