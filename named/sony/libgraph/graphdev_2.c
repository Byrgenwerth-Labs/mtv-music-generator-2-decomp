#include "libgraph.h"

#define GS_NTSC 2
#define GS_PAL 3
#define GS_INTERLACE 1
#define GS_PMODE_RC2 0x66
#define GS_DOTS 2560
#define DISPLAY(dx,dy,mag,w,h) \
    (((u_long)(dx) & 0xfff) | (((u_long)(dy) & 0xfff) << 12) | \
     ((u_long)((mag)-1) << 23) | ((u_long)((w)-1) << 32) | ((u_long)((h)-1) << 44))

/* Set the GS read circuit, framebuffer pitch and NTSC/PAL display window. */
void sceGsSetDefDispEnv(sceGsDispEnv *env, short psm, short width, short height,
                        short dx, short dy)
{
    sceGsGParam *gp = sceGsGetGParam();
    int mag;
    *(u_long *)&env->pmode = GS_PMODE_RC2;
    *(u_long *)&env->smode2 = gp->sceGsInterMode ? (gp->sceGsFFMode ? 3 : 1) : 2;
    *(u_long *)&env->dispfb = ((u_long)(psm & 15) << 15) |
                              ((u_long)(((width + 63) >> 6) & 63) << 9);
    switch (gp->sceGsOutMode) {
    case GS_NTSC:
        mag = (GS_DOTS + width - 1) / width;
        if (gp->sceGsInterMode == GS_INTERLACE)
            *(u_long *)&env->display = DISPLAY(636 + dx * mag, 50 + dy, mag, mag * width,
                                                gp->sceGsFFMode ? height * 2 : height);
        else
            *(u_long *)&env->display = DISPLAY(636 + dx * mag, 25 + dy, mag, mag * width, height);
        break;
    case GS_PAL:
        mag = (GS_DOTS + width - 1) / width;
        if (gp->sceGsInterMode == GS_INTERLACE)
            *(u_long *)&env->display = DISPLAY(656 + dx * mag, 72 + dy, mag, mag * width,
                                                gp->sceGsFFMode ? height * 2 : height);
        else
            *(u_long *)&env->display = DISPLAY(656 + dx * mag, 36 + dy, mag, mag * width, height);
        break;
    default:
        printf("sceGsDefDispEnv:Not support displaymode for %d!!\n", gp->sceGsOutMode);
    }
    *(u_long *)&env->bgcolor = 0;
}
