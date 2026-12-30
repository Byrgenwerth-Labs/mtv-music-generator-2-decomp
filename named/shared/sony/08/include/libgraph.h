#ifndef LIBGRAPH_H
#define LIBGRAPH_H
/* Public layouts from the game project (types.h, SLES_501.82). */
#include "libdma.h"
typedef struct {
    unsigned long NLOOP : 15;
    unsigned long EOP : 1;
    unsigned long pad16 : 16;
    unsigned long id : 14;
    unsigned long PRE : 1;
    unsigned long PRIM : 11;
    unsigned long FLG : 2;
    unsigned long NREG : 4;
    unsigned long REGS0 : 4;
    unsigned long REGS1 : 4;
    unsigned long REGS2 : 4;
    unsigned long REGS3 : 4;
    unsigned long REGS4 : 4;
    unsigned long REGS5 : 4;
    unsigned long REGS6 : 4;
    unsigned long REGS7 : 4;
    unsigned long REGS8 : 4;
    unsigned long REGS9 : 4;
    unsigned long REGS10 : 4;
    unsigned long REGS11 : 4;
    unsigned long REGS12 : 4;
    unsigned long REGS13 : 4;
    unsigned long REGS14 : 4;
    unsigned long REGS15 : 4;
} sceGifTag;
typedef struct {
    unsigned long SBP : 14;
    unsigned long pad14 : 2;
    unsigned long SBW : 6;
    unsigned long pad22 : 2;
    unsigned long SPSM : 6;
    unsigned long pad30 : 2;
    unsigned long DBP : 14;
    unsigned long pad46 : 2;
    unsigned long DBW : 6;
    unsigned long pad54 : 2;
    unsigned long DPSM : 6;
    unsigned long pad62 : 2;
} sceGsBitbltbuf;
typedef struct {
    unsigned long pad00;
} sceGsFinish;
typedef struct {
    unsigned long XDR : 2;
    unsigned long pad02 : 62;
} sceGsTrxdir;
typedef struct {
    unsigned long SSAX : 11;
    unsigned long pad11 : 5;
    unsigned long SSAY : 11;
    unsigned long pad27 : 5;
    unsigned long DSAX : 11;
    unsigned long pad43 : 5;
    unsigned long DSAY : 11;
    unsigned long DIR : 2;
    unsigned long pad61 : 3;
} sceGsTrxpos;
typedef struct {
    unsigned long RRW : 12;
    unsigned long pad12 : 20;
    unsigned long RRH : 12;
    unsigned long pad44 : 20;
} sceGsTrxreg;
typedef struct {
    u_int vifcode[4];
    sceGifTag giftag;
    sceGsBitbltbuf bitbltbuf;
    long bitbltbufaddr;
    sceGsTrxpos trxpos;
    long trxposaddr;
    sceGsTrxreg trxreg;
    long trxregaddr;
    sceGsFinish finish;
    long finishaddr;
    sceGsTrxdir trxdir;
    long trxdiraddr;
} sceGsStoreImage;
typedef struct {
    short sceGsInterMode;
    short sceGsOutMode;
    short sceGsFFMode;
    short sceGsVersion;
    int (*sceGsVSCfunc)();
    int sceGsVSCid;
} sceGsGParam;
typedef struct {
    u_int *pCurrent;
    u_long128 *pBase;
    u_long128 *pDmaTag;
    u_long *pGifTag;
} sceGifPacket;
void sceGsResetGraph(short mode, short inter, short omode, short ffmode);
int sceGsSyncPath(int mode, unsigned short timeout);
int sceGsExecStoreImage(sceGsStoreImage *sp, u_long128 *dstaddr);
void sceGifPkInit(sceGifPacket *packet, u_long128 *base);
void sceGifPkReset(sceGifPacket *packet);
void sceGifPkTerminate(sceGifPacket *packet);
void sceGifPkEnd(sceGifPacket *packet, unsigned int word0, unsigned int word1, unsigned int flag);
sceGsGParam *sceGsGetGParam(void);
void SetGsCrt(int, int, int);
int GsGetIMR(void);
int GsPutIMR(int);
#endif
