#include "libsdr.h"

#define SDR_CB_INIT 0xe620

/* Clear the sound callbacks and start the EE receiver thread. */
int sceSdRemoteCallbackInit(int priority)
{
    static u_char stack[4096] __attribute__((aligned(16)));
    struct ThreadParam param;
    int id;

    _sce_sdr_gDMA0CB = 0;
    _sce_sdr_gDMA1CB = 0;
    _sce_sdr_gIRQCB = 0;
    _sce_sdr_transIntr0Hdr = 0;
    _sce_sdr_transIntr1Hdr = 0;
    _sce_sdr_spu2IntrHdr = 0;
    _sce_sdr_transIntr0Arg = 0;
    _sce_sdr_transIntr1Arg = 0;
    _sce_sdr_spu2IntrArg = 0;
    sceSdRemote(1, SDR_CB_INIT);
    param.entry = _sdrCBThread;
    param.stack = stack;
    param.stackSize = sizeof(stack);
    param.gpReg = _gp;
    param.initPriority = priority;
    id = CreateThread(&param);
    if (StartThread(id, 0) < 0) {
        printf("Can't start thread for streaming.\n");
        return -1;
    }
    return id;
}
