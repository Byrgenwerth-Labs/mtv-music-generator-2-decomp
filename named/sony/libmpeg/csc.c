#include "libmpeg.h"

#define CSC_MAX 1023
extern int AddDmacHandler(int, int (*)(int), int);
extern int RemoveDmacHandler(int, int);
extern int EnableDmac(int);
extern int DisableDmac(int);

/* Convert up to one DMA transfer of macroblocks to RGB32. */
static void _doCSC(sceIpuRGB32 *dest, int count)
{
    sceMpegCbData cb;
    WAIT_WHILE(IPU_CTRL & IPU_BUSY);
    D3_MADR = PHYS(dest);
    D3_QWC = count * MB_RGB_QWC;
    D3_CHCR = DMA_START;
    _sendIpuCommand(IPU_CSC | count);
    cb.type = sceMpegCbBackground;
    _dispatchMpegCallback(_theSceMpeg, &cb);
    WAIT_WHILE((D3_CHCR >> 8) & 1);
    WAIT_WHILE(IPU_CTRL & IPU_BUSY);
}

/* Channel 3 interrupt handler. Start the second batch and re-enable COP0 interrupts. */
static int _ch3dmaCSC(int channel)
{
    D_STAT = 1 << DMA_IPU_FROM;
    if (D3_QWC || (D3_CHCR & DMA_START)) {
        isCSCerror = 1;
        return 0;
    }
    if (!_cscDma.done) {
        D3_MADR = _cscDma.address;
        D3_QWC = _cscDma.qwc;
        D3_CHCR = DMA_START;
        IPU_CMD = IPU_CSC | _cscDma.count;
    }
    _cscDma.done++;
    __asm__("sync" : : : "memory");
    EI();
    return 0;
}

/* Split a large conversion into a short batch and a full second batch. */
static void _doCSC2(sceIpuRGB32 *dest, int count)
{
    sceMpegCbData cb;
    int first = count - CSC_MAX;
    int id;
    _cscDma.done = 0;
    _cscDma.address = PHYS(dest + first);
    _cscDma.qwc = CSC_MAX * MB_RGB_QWC;
    _cscDma.count = CSC_MAX;
    isCSCerror = 0;
    WAIT_WHILE(IPU_CTRL & IPU_BUSY);
    id = AddDmacHandler(DMA_IPU_FROM, _ch3dmaCSC, 0);
    D_STAT = 1 << DMA_IPU_FROM;
    EnableDmac(DMA_IPU_FROM);
    D3_MADR = PHYS(dest);
    D3_QWC = first * MB_RGB_QWC;
    D3_CHCR = DMA_START;
    IPU_CMD = IPU_CSC | first;
    cb.type = sceMpegCbBackground;
    _dispatchMpegCallback(_theSceMpeg, &cb);
    WAIT_WHILE(_cscDma.done < 2);
    if (isCSCerror)
        _Error("CSC handler error\n");
    WAIT_WHILE(IPU_CTRL & IPU_BUSY);
    DisableDmac(DMA_IPU_FROM);
    RemoveDmacHandler(DMA_IPU_FROM, id);
}

/* Temporarily take over the IPU to convert a reference image. */
void _csc_storeRefImage(RefImage *ref)
{
    MpegSystem *sys = MPEG_SYS(_theSceMpeg);
    int blocks = ref->widthMB * ref->heightMB;
    sceMpegCbData cb;
    cb.type = sceMpegCbStopDMA;
    _dispatchMpegCallback(_theSceMpeg, &cb);
    if (IPU_CTRL & IPU_ECD)
        IPU_CTRL = IPU_RESET;
    WAIT_WHILE(IPU_CTRL & IPU_BUSY);
    _sendIpuCommand(IPU_BCLR);
    WAIT_WHILE(IPU_CTRL & IPU_BUSY);
    D4_MADR = PHYS(ref->data);
    D4_QWC = blocks * MB_QWC;
    D4_CHCR = DMA_START | DMA_TO_DEVICE;
    if (blocks <= CSC_MAX)
        _doCSC(sys->output, blocks);
    else
        _doCSC2(sys->output, blocks);
    cb.type = sceMpegCbRestartDMA;
    _dispatchMpegCallback(_theSceMpeg, &cb);
}
