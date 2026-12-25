// jtexture.c -- video memory and pictures: hands out places in the graphics memory, and loads the ALPH pictures, the
// ANIM animations and the TIM pictures and sends them there.
// Places are counted in blocks of 256 bytes (64 pixels of 32 bits).

#include "common.h"

int nr_vramalloc = 0;
u_int fd2[131072];
ALLOCATION vramalloc[100];
int anim_vram_saddr[20];

/*
================
AllocVRAM

Takes the first free stretch of need_size blocks. type says what it is for. Returns NULL if there is no room.
================
*/
ALLOCATION *AllocVRAM(int need_size, int type)
{
    int faddr;
    int ok;
    int i;
    int j;

    if (nr_vramalloc + 1 >= 50) {
        printf("AllocVRAM: Maximum Allocations Reached");
        return NULL;
    }

    // the first entry is the screen buffers, the second marks the end of the memory
    if (nr_vramalloc == 0) {
        vramalloc[0].saddr = 0;
        vramalloc[0].faddr = 7679;
        vramalloc[0].type = 4;

        vramalloc[1].saddr = 0x4000;
        vramalloc[1].faddr = 0x4000;
        vramalloc[1].type = 4;

        nr_vramalloc = 2;
    }

    ok = 0;
    faddr = 0;
    for (i = 0; i < nr_vramalloc; i++) {
        if (need_size <= vramalloc[i].saddr - faddr) {
            ok = 1;
            break;
        }
        faddr = vramalloc[i].faddr + 1;
    }
    if (ok == 0) {
        printf("AllocVRAM: Could Not Allocate VRAM Size %d\n", need_size);
        return NULL;
    }

    for (j = 49; j > i; j--) {
        memcpy(&vramalloc[j], &vramalloc[j - 1], sizeof(vramalloc[j]));
    }

    vramalloc[i].saddr = faddr;
    vramalloc[i].faddr = faddr + need_size - 1;
    vramalloc[i].type = type;
    nr_vramalloc++;

    return &vramalloc[i];
}

/*
================
FreeVRAM

Gives back the stretch that starts at saddr. Stretches of type 4 stay.
================
*/
void FreeVRAM(int saddr)
{
    int i;
    int j;
    int found;

    found = 0;
    for (i = 0; i < 50; i++) {
        if (vramalloc[i].saddr == saddr) {
            found = 1;
            break;
        }
    }

    if (found == 0) {
        printf("FreeVRAM: Could Not Locate Allocation To Delete Starting @ %x\n", saddr);
        return;
    }

    if (vramalloc[i].type == 4) {
        printf("FreeVRAM: Aborting, Asked To Free System Alloc Starting @ %x\n", saddr);
        return;
    }

    for (j = i; j < 49; j++) {
        memcpy(&vramalloc[j], &vramalloc[j + 1], sizeof(vramalloc[j]));
    }
    nr_vramalloc--;
}

/*
================
ListVRAM

Prints the stretches of video memory that are handed out, with what each is for.
================
*/
void ListVRAM(void)
{
    int i;

    printf("VRAM Allocations (%d):\n", nr_vramalloc);
    for (i = 0; i < nr_vramalloc; i++) {
        printf("%04X - %04X ", vramalloc[i].saddr, vramalloc[i].faddr);
        switch (vramalloc[i].type) {
        case 1:
            printf("ALPHA");
            break;
        case 2:
            printf("ANIM");
            break;
        case 3:
            printf("TIM");
            break;
        case 4:
            printf("SYS");
            break;
        case 5:
            printf("FONT");
            break;
        case 6:
            printf("OTHER");
            break;
        default:
            printf("UNKNOWN");
            break;
        }
        printf("\n");
    }
    printf("End Of VRAM Allocations\n");
}

/*
================
AlphaLoad

Loads an ALPH picture from the WAD, widened to sizes that are powers of two. loadtype 1 sends it to video
memory and frees it, 2 keeps it in main memory.
================
*/
void AlphaLoad(char *filename, ALPHAINFO *alphainfo, int loadtype)
{
    FILEHEADER fh;
    int y;

    alphainfo->w = 0;
    alphainfo->h = 0;
    alphainfo->len = 0;
    alphainfo->vram_saddr = 0;
    alphainfo->vram_faddr = 0;
    alphainfo->main_addr = NULL;

    if (loadtype != 1 && loadtype != 2) {
        return;
    }

    alphainfo->len = WadPositionFile(filename);
    if (alphainfo->len <= 0) {
        return;
    }

    memset(&fh, 0, sizeof(fh));
    if (alphainfo->len >= 13U) {
        WadReadFile(fh.filetype, 12);
    }

    if (memcmp(&fh, "ALPH", 4)) {
        printf("### ALPHALOAD ERROR: NOT A VALID ANIMATION FILE [%s]\n", filename);
        return;
    }

    for (alphainfo->w = 1; alphainfo->w < fh.w; alphainfo->w *= 2) {
    }
    for (alphainfo->h = 1; alphainfo->h < fh.h; alphainfo->h *= 2) {
    }
    alphainfo->origw = fh.w;
    alphainfo->origh = fh.h;

    alphainfo->main_addr = memalign(64, alphainfo->w * alphainfo->h * 4);
    if (!alphainfo->main_addr) {
        return;
    }
    WadReadFile((char *) alphainfo->main_addr, alphainfo->origw * alphainfo->origh * 4);
    if (alphainfo->origw != alphainfo->w) {
        // the rows are moved apart to the wider size, the last one first
        for (y = alphainfo->origh - 1; y > -1; y--) {
            memmove(&alphainfo->main_addr[y * alphainfo->w], &alphainfo->main_addr[y * alphainfo->origw],
                    alphainfo->origw * 4);
        }
    }

    if (loadtype == 1) {
        AlphaSendToVRAM(alphainfo);
        free(alphainfo->main_addr);
        alphainfo->main_addr = NULL;
    }

    printf("### ALPHALOAD: LOADED %8d BYTES OK [%s]\n", alphainfo->w * alphainfo->h * 4, filename);
}

/*
================
AlphaSendToVRAM

Finds a place in video memory for the picture and sends it there in four strips.
================
*/
void AlphaSendToVRAM(ALPHAINFO *alphainfo)
{
    sceGsLoadImage theTexture;
    ALLOCATION *alloc;
    u_int height;
    u_int y;
    u_int p;

    if (!alphainfo->main_addr) {
        return;
    }

    alloc = AllocVRAM(alphainfo->w * alphainfo->h / 64, 1);
    if (!alloc) {
        return;
    }
    alphainfo->vram_saddr = alloc->saddr;
    alphainfo->vram_faddr = alloc->faddr;

    height = alphainfo->h / 4;
    for (y = 0; y < alphainfo->h; y += height) {
        sceGsSetDefLoadImage(&theTexture, alphainfo->vram_saddr, alphainfo->w >> 6, 0, 0, y, alphainfo->w, height);
        FlushCache(0);
        p = (u_int) &alphainfo->main_addr[y * alphainfo->w];
        sceGsExecLoadImage(&theTexture, (u_long128 *) p);
        sceGsSyncPath(0, 0);
    }
}

/*
================
AlphaFreeVRAM

Gives back the picture's video memory.
================
*/
void AlphaFreeVRAM(ALPHAINFO *alphainfo)
{
    if (alphainfo->vram_saddr) {
        FreeVRAM(alphainfo->vram_saddr);
        alphainfo->vram_saddr = 0;
        alphainfo->vram_faddr = 0;
    }
}

/*
================
AlphaFreeMainRAM

Frees the picture's copy in main memory.
================
*/
void AlphaFreeMainRAM(ALPHAINFO *alphainfo)
{
    if (alphainfo->main_addr) {
        free(alphainfo->main_addr);
        alphainfo->main_addr = NULL;
    }
}

/*
================
AnimLoad

Loads an ANIM file from the WAD: the table of its animations and the picture with their frames.
================
*/
void AnimLoad(char *filename, ANIMINFO *animinfo)
{
    FILEHEADER fh;
    int i;
    int main_size;

    for (i = 0; i < 20; i++) {
        anim_vram_saddr[i] = 0;
    }

    animinfo->w = 0;
    animinfo->h = 0;
    animinfo->len = 0;
    animinfo->nr_animation = 0;
    animinfo->curr_animation = 0;
    animinfo->vram_saddr = 0;
    animinfo->main_addr = NULL;

    animinfo->len = WadPositionFile(filename);
    if (animinfo->len <= 0) {
        return;
    }

    memset(&fh, 0, sizeof(fh));
    WadReadFile(fh.filetype, 12);

    if (memcmp(&fh, "ANIM", 4)) {
        printf("### ANIMLOAD ERROR: NOT A VALID ANIMATION FILE [%s]\n", filename);
        return;
    }

    WadReadFile((char *) animinfo, sizeof(*animinfo));
    animinfo->w = fh.w;
    animinfo->h = fh.h;
    animinfo->curr_animation = -1;

    main_size = animinfo->w * animinfo->h * 4;
    animinfo->main_addr = memalign(64, main_size);
    if (!animinfo->main_addr) {
        printf("### ANIMLOAD ERROR: COULD NOT ALLOC %d BYTES [%s]\n", main_size, filename);
        return;
    }
    WadReadFile((char *) animinfo->main_addr, main_size);

    for (i = 0; i < animinfo->nr_animation; i++) {
        animinfo->animation[i].flags = 0;
    }

    printf("### ANIMLOAD: LOADED %8d BYTES OK (%d ANIMS) [%s]\n", main_size, animinfo->nr_animation, filename);
}

/*
================
AnimPlay

Starts an animation. flags: 1 runs it forwards, 2 backwards, 0x10 holds it at set frames, 0x20 turns it
round at each end. One that is running is left alone.
================
*/
void AnimPlay(int animation, int flags, ANIMINFO *animinfo)
{
    if (animation < 0) {
        return;
    }
    if (animation >= animinfo->nr_animation) {
        return;
    }

    if (animinfo->animation[animation].flags & 8) {
        return;
    }

    if (currSkin == 6) {
        animinfo->animation[0].frameX[13] = animinfo->animation[0].frameX[10];
        animinfo->animation[0].frameY[13] = animinfo->animation[0].frameY[10];
    }

    animinfo->animation[animation].flags = flags + 8;    // 8: running
    if (flags & 2) {
        animinfo->animation[animation].frame = animinfo->animation[animation].frames - 1;
    } else {
        animinfo->animation[animation].frame = 0;
    }
    // 4, turn round only once, is taken out again at once
    if (animinfo->animation[animation].flags & 4) {
        animinfo->animation[animation].flags -= 4;
    }
}

/*
================
AnimCancelHold

Lets a held animation go on.
================
*/
void AnimCancelHold(int animation, ANIMINFO *animinfo)
{
    if (animation < 0) {
        return;
    }
    if (animation >= animinfo->nr_animation) {
        return;
    }

    if (animinfo->animation[animation].flags & 0x10) {
        animinfo->animation[animation].flags -= 16;
    }
}

/*
================
AnimCheckHoldFrames

Returns 1 if the current animation is to be held and is at the frame where the skin holds it.
================
*/
int AnimCheckHoldFrames(ANIMINFO *animinfo)
{
    int a;
    int f;

    a = animinfo->curr_animation;
    f = animinfo->animation[a].frame;

    if (!(animinfo->animation[a].flags & 0x10)) {
        return 0;
    }
    if (currSkin == 4 && a == 0 && f == 7) {
        return 1;
    }
    if (currSkin == 4 && a == 1 && f == 7) {
        return 1;
    }
    if (currSkin == 4 && a == 2 && f == 7) {
        return 1;
    }
    if (currSkin == 4 && a == 11 && f == 9) {
        return 1;
    }
    if (currSkin == 5 && a == 0 && f == 5) {
        return 1;
    }
    if (currSkin == 5 && a == 1 && f == 5) {
        return 1;
    }
    if (currSkin == 5 && a == 2 && f == 5) {
        return 1;
    }
    if (currSkin == 5 && a == 11 && f == 5) {
        return 1;
    }
    if (currSkin == 3 && a == 0 && f == 5) {
        return 1;
    }
    if (currSkin == 3 && a == 1 && f == 5) {
        return 1;
    }
    if (currSkin == 3 && a == 2 && f == 5) {
        return 1;
    }
    if (currSkin == 3 && a == 11 && f == 5) {
        return 1;
    }
    if (currSkin == 0 && a == 0 && f == 16) {
        return 1;
    }
    if (currSkin == 0 && a == 1 && f == 16) {
        return 1;
    }
    if (currSkin == 0 && a == 2 && f == 16) {
        return 1;
    }
    if (currSkin == 0 && a == 11 && f == 16) {
        return 1;
    }
    if (currSkin == 9 && a == 0 && f == 16) {
        return 1;
    }
    if (currSkin == 9 && a == 1 && f == 16) {
        return 1;
    }
    if (currSkin == 9 && a == 2 && f == 16) {
        return 1;
    }
    if (currSkin == 9 && a == 11 && f == 14) {
        return 1;
    }
    if (currSkin == 8 && a == 0 && f == 1) {
        return 1;
    }
    if (currSkin == 8 && a == 1 && f == 16) {
        return 1;
    }
    if (currSkin == 8 && a == 2 && f == 16) {
        return 1;
    }
    if (currSkin == 8 && a == 11 && f == 16) {
        return 1;
    }
    if (currSkin == 2 && a == 0 && f == 6) {
        return 1;
    }
    if (currSkin == 2 && a == 1 && f == 15) {
        return 1;
    }
    if (currSkin == 2 && a == 2 && f == 15) {
        return 1;
    }
    if (currSkin == 2 && a == 11 && f == 15) {
        return 1;
    }
    if (currSkin == 7 && a == 0 && f == 12) {
        return 1;
    }
    if (currSkin == 7 && a == 1 && f == 12) {
        return 1;
    }
    if (currSkin == 7 && a == 2 && f == 12) {
        return 1;
    }
    if (currSkin == 7 && a == 11 && f == 12) {
        return 1;
    }
    if (currSkin == 1 && a == 0 && f == 16) {
        return 1;
    }
    if (currSkin == 1 && a == 1 && f == 16) {
        return 1;
    }
    if (currSkin == 1 && a == 2 && f == 16) {
        return 1;
    }
    if (currSkin == 1 && a == 11 && f == 16) {
        return 1;
    }
    if (currSkin == 6 && a == 0 && f == 13) {
        return 1;
    }
    if (currSkin == 6 && a == 1 && f == 13) {
        return 1;
    }
    if (currSkin == 6 && a == 2 && f == 13) {
        return 1;
    }
    return 0;
}

/*
================
AnimSend

Sends the current frame of the current animation to video memory, gives its place on the screen and moves on
to the next frame. Returns 0 if there is no room.
================
*/
int AnimSend(ANIMINFO *animinfo, ANIMPOSITION *animposition)
{
    sceGsLoadImage theTexture;
    unsigned long i;
    unsigned long x;
    unsigned long y;
    unsigned long w;
    unsigned long h;
    unsigned long a;
    unsigned long v;
    ALLOCATION *alloc;

    a = animinfo->curr_animation;

    x = animinfo->animation[a].frameX[animinfo->animation[a].frame];
    y = animinfo->animation[a].frameY[animinfo->animation[a].frame];
    w = animinfo->animation[a].w;
    h = animinfo->animation[a].h;

    for (animw = 1; animw < w; animw *= 2) {
    }
    for (animh = 1; animh < h; animh *= 2) {
    }

    for (v = 0; v < 20; v++) {
        if (anim_vram_saddr[v] == 0) {
            alloc = AllocVRAM(animw * 2 * animh / 64, 2);
            if (!alloc) {
                return 0;
            }
            anim_vram_saddr[v] = alloc->saddr;
            break;
        }
    }

    if (v >= 20) {
        return 0;
    }
    animinfo->vram_saddr = anim_vram_saddr[v];

    animposition->x = animinfo->animation[a].x;
    animposition->y = animinfo->animation[a].y;
    animposition->w = animinfo->animation[a].w;
    animposition->h = animinfo->animation[a].h;

    // the frame is put together in fd2 and sent from there
    memset(fd2, 0, animw * animh * 4);
    for (i = 0; i < h; i++) {
        memcpy(&fd2[animw * i], &animinfo->main_addr[animinfo->w * (i + y) + x], w << 2);
    }
    sceGsSetDefLoadImage(&theTexture, anim_vram_saddr[v], animw >> 6, 0, 0, 0, animw, animh);
    FlushCache(0);
    sceGsExecLoadImage(&theTexture, (u_long128 *) fd2);
    sceGsSyncPath(0, 0);

    if (AnimCheckHoldFrames(animinfo)) {
        return 1;
    } else if (animinfo->animation[a].flags & 1) {
        animinfo->animation[a].frame++;
        if (animinfo->animation[a].frame >= animinfo->animation[a].frames) {
            if ((animinfo->animation[a].flags & 4) || (animinfo->animation[a].flags & 0x20)) {
                animinfo->animation[a].frame = animinfo->animation[a].frames - 1;
                if (!(animinfo->animation[a].flags & 0x20)) {
                    animinfo->animation[a].flags -= 4;
                }
                animinfo->animation[a].flags -= 1;
                animinfo->animation[a].flags += 2;
            } else {
                animinfo->animation[a].flags = 0;
            }
        }
    } else if (animinfo->animation[a].flags & 2) {
        animinfo->animation[a].frame--;
        if (animinfo->animation[a].frame < 0) {
            if ((animinfo->animation[a].flags & 4) || (animinfo->animation[a].flags & 0x20)) {
                animinfo->animation[a].frame = 0;
                if (!(animinfo->animation[a].flags & 0x20)) {
                    animinfo->animation[a].flags -= 4;
                }
                animinfo->animation[a].flags -= 2;
                animinfo->animation[a].flags += 1;
            } else {
                animinfo->animation[a].flags = 0;
            }
        }
    }
    return 1;
}

/*
================
AnimGetFrame

Sends the frame of the first running animation, or with search_flag 1 of the next one after the current.
Returns 0 when there is none.
================
*/
int AnimGetFrame(ANIMINFO *animinfo, ANIMPOSITION *animposition, int search_flag)
{
    int s;

    s = 0;
    if (search_flag == 1) {
        s = animinfo->curr_animation + 1;
    }

    for (animinfo->curr_animation = s; animinfo->curr_animation < animinfo->nr_animation; animinfo->curr_animation++) {
        if (animinfo->animation[animinfo->curr_animation].flags & 8) {
            break;
        }
    }

    if (animinfo->curr_animation < 0 || animinfo->curr_animation >= animinfo->nr_animation) {
        return 0;
    }

    return AnimSend(animinfo, animposition);
}

/*
================
AnimFreeVRAM

Gives back the video memory of all frames that were sent.
================
*/
void AnimFreeVRAM(void)
{
    int i;

    for (i = 0; i < 20; i++) {
        if (anim_vram_saddr[i]) {
            FreeVRAM(anim_vram_saddr[i]);
            anim_vram_saddr[i] = 0;
        }
    }
}

/*
================
AnimFreeMainRAM

Frees the animation's picture in main memory.
================
*/
void AnimFreeMainRAM(ANIMINFO *animinfo)
{
    if (animinfo->main_addr) {
        free(animinfo->main_addr);
        animinfo->main_addr = NULL;
    }
}

/*
================
TimLoad

Loads a TIM picture from the WAD. loadtype 1 sends it to video memory and frees it, 2 keeps it in main memory.
================
*/
void TimLoad(char *filename, TIMINFO *timinfo, int loadtype)
{
    int i;
    int storeMode;
    u_int flag;
    u_int timData[40];
    u_long index = 0;
    int maxClut;
    u_int *p;

    timinfo->timX = 0;
    timinfo->timY = 0;
    timinfo->timW = 0;
    timinfo->timH = 0;
    timinfo->timSize = 0;
    timinfo->mode = 0;
    timinfo->clutX = 0;
    timinfo->clutY = 0;
    timinfo->clutW = 0;
    timinfo->clutH = 0;
    timinfo->clutSize = 0;
    timinfo->clutMode = 0;
    timinfo->bClut = 0;
    timinfo->vram_saddr = 0;
    timinfo->vram_faddr = 0;
    timinfo->vram_clut_saddr = 0;
    timinfo->main_addr = NULL;
    timinfo->main_addr_clut16 = NULL;
    timinfo->main_addr_clut32 = NULL;

    if (loadtype != 1 && loadtype != 2) {
        return;
    }

    if (!WadPositionFile(filename)) {
        return;
    }
    WadReadFile((char *) timData, 32);

    index++;
    flag = timData[index++];
    timinfo->mode = flag & 7;
    timinfo->bClut = ((int) flag >> 3) & 1;

    if (timinfo->bClut && timinfo->mode < 2) {
        timinfo->clutMode = 0;
        timinfo->clutSize = timData[index++] - 12;
        timinfo->clutX = timData[index] & 0xFFFF;
        timinfo->clutY = timData[index++] >> 16;
        timinfo->clutW = (timData[index] & 0xFFFF) * 2;
        timinfo->clutH = timData[index++] >> 16;

        // BUG: main_addr_clut16 and main_addr_clut32 are NULL, so a picture with a palette can't be loaded
        WadReadFile((char *) timinfo->main_addr_clut16, timinfo->clutSize);

        if (timinfo->mode == 0) {
            maxClut = 16;
        } else {
            maxClut = 256;
        }
        if (timinfo->clutMode == 0) {
            for (i = 0; i < maxClut >> 1; i++) {
                timinfo->main_addr_clut32[i * 2] = ((timinfo->clutData16[i] & 0x1F) << 3)
                        | ((timinfo->clutData16[i] & 0x3E0) << 6) | ((timinfo->clutData16[i] & 0x7C00) << 9)
                        | ~0xFFFFFF;

                timinfo->main_addr_clut32[i * 2 + 1] = ((timinfo->clutData16[i] & 0x1F0000) >> 13)
                        | ((timinfo->clutData16[i] & 0x3E00000) >> 10) | ((timinfo->clutData16[i] & 0x7C000000) >> 7)
                        | ~0xFFFFFF;
            }
        }

        WadReadFile((char *) &timData[5], 12);
    }

    timinfo->timSize = timData[index++] - 12;
    timinfo->timX = timData[index] & 0xFFFF;
    timinfo->timY = timData[index++] >> 16;
    if (timinfo->bClut) {
        if (timinfo->mode == 0) {
            timinfo->timW = (timData[index] & 0xFFFF) * 4;
        } else {
            timinfo->timW = (timData[index] & 0xFFFF) * 2;
        }
    } else if (timinfo->mode == 3) {
        timinfo->timW = (timData[index] & 0xFFFF) * 2 / 3;
    } else {
        timinfo->timW = timData[index] & 0xFFFF;
    }
    timinfo->timH = timData[index++] >> 16;
    timinfo->main_addr = memalign(64, timinfo->timSize);
    // BUG: with a palette these 12 bytes are the picture block's header, not its first pixels
    memcpy(timinfo->main_addr, &timData[5], 12);
    WadReadFile((char *) (timinfo->main_addr + 3), timinfo->timSize - 12);
    // bits 3 and 4 of each pixel change places, the order the chip keeps a palette of 256 in
    if (timinfo->bClut && timinfo->mode == 1) {
        for (i = 0; i < timinfo->timSize >> 2; i++) {
            timinfo->main_addr[i] = (timinfo->main_addr[i] & ~0x18181818) | ((timinfo->main_addr[i] & 0x08080808) << 1)
                    | ((timinfo->main_addr[i] & 0x10101010) >> 1);
        }
    }

    storeMode = 0;
    switch (timinfo->mode) {
    case 0:
        storeMode = 20;
        break;
    case 1:
        storeMode = 19;
        break;
    case 2:
        storeMode = 2;

        // 16 bits a pixel: black is made see-through, every other colour solid
        for (i = 0; i < timinfo->timSize >> 2; i++) {
            p = &timinfo->main_addr[i];
            if (!(*p & 0x7FFF)) {
                *p &= ~0x8000;
            } else {
                *p |= 0x8000;
            }
            if (!(*p & 0x7FFF0000)) {
                *p &= 0x7FFFFFFF;
            } else {
                *p |= 0x80000000;
            }
        }
        storeMode = 2;
        break;
    case 3:
        storeMode = 1;
        break;
    }

    if (loadtype == 1) {
        TimSendToVRAM(timinfo);
        free(timinfo->main_addr);
        free(timinfo->main_addr_clut16);
        free(timinfo->main_addr_clut32);
        timinfo->main_addr = NULL;
        timinfo->main_addr_clut16 = NULL;
        timinfo->main_addr_clut32 = NULL;
    }
    return;

    // never reached, but the original has the code
    printf("############################\n");
    printf("# Filename:  %s\n", filename);
    printf("# Mode:      ");
    switch (timinfo->mode) {
    case 0:
        printf("PSMT4\n");
        break;
    case 1:
        printf("PSMT8\n");
        break;
    case 2:
        printf("PSMCT16\n");
        break;
    case 3:
        printf("PSMCT24\n");
        break;
    }
    printf("# FileSize:  %d\n", timinfo->timSize);
    printf("# Dimension: %dx%d\n", timinfo->timW, timinfo->timH);
    printf("# Load Type: ");
    switch (loadtype) {
    case 1:
        printf("VRAM (0x%X-0x%X)\n", timinfo->vram_saddr, timinfo->vram_faddr);
        break;
    case 2:
        printf("Main Memory (0x%X)\n", timinfo->main_addr);
        break;
    }
    printf("############################\n");
}

/*
================
TimLoadNew

Like TimLoad, but reads the whole file from the WAD first.
================
*/
void TimLoadNew(char *filename, TIMINFO *timinfo, int loadtype)
{
    int i;
    int maxClut;
    int storeMode = 0;
    u_int flag;
    u_int timData[40];
    u_long index;
    char *filedata;
    int filepos;
    u_int *p;

    index = 0;

    filedata = WadReadAlloc(filename);
    filepos = 0;

    timinfo->timX = 0;
    timinfo->timY = 0;
    timinfo->timW = 0;
    timinfo->timH = 0;
    timinfo->timSize = 0;
    timinfo->mode = 0;
    timinfo->clutX = 0;
    timinfo->clutY = 0;
    timinfo->clutW = 0;
    timinfo->clutH = 0;
    timinfo->clutSize = 0;
    timinfo->clutMode = 0;
    timinfo->bClut = 0;
    timinfo->vram_saddr = 0;
    timinfo->vram_faddr = 0;
    timinfo->vram_clut_saddr = 0;
    timinfo->main_addr = NULL;
    timinfo->main_addr_clut16 = NULL;
    timinfo->main_addr_clut32 = NULL;

    if (loadtype != 1 && loadtype != 2) {
        free(filedata);
        return;
    }

    memcpy(timData, filedata + filepos, 32);
    filepos += 20;

    index++;
    flag = timData[index++];
    timinfo->mode = flag & 7;
    timinfo->bClut = ((int) flag >> 3) & 1;

    if (timinfo->bClut && timinfo->mode < 2) {
        timinfo->clutMode = 0;
        timinfo->clutSize = timData[index++] - 12;
        timinfo->clutX = timData[index] & 0xFFFF;
        timinfo->clutY = timData[index++] >> 16;
        timinfo->clutW = (timData[index] & 0xFFFF) * 2;
        timinfo->clutH = timData[index++] >> 16;
        timinfo->clutData16 = memalign(64, timinfo->clutSize);
        memcpy(timinfo->clutData16, filedata + filepos, timinfo->clutSize);
        filepos += timinfo->clutSize;

        if (timinfo->mode == 0) {
            maxClut = 16;
        } else {
            maxClut = 256;
        }
        if (timinfo->clutMode == 0) {
            timinfo->main_addr_clut32 = memalign(64, maxClut * 4);
            for (i = 0; i < maxClut >> 1; i++) {
                timinfo->main_addr_clut32[i * 2] = ((timinfo->clutData16[i] & 0x1F) << 3)
                        | ((timinfo->clutData16[i] & 0x3E0) << 6) | ((timinfo->clutData16[i] & 0x7C00) << 9)
                        | ~0xFFFFFF;

                timinfo->main_addr_clut32[i * 2 + 1] = ((timinfo->clutData16[i] & 0x1F0000) >> 13)
                        | ((timinfo->clutData16[i] & 0x3E00000) >> 10)
                        | ((timinfo->clutData16[i] & 0x7C000000) >> 7) | ~0xFFFFFF;
            }
        }

        memcpy(&timData[5], filedata + filepos, 12);
        filepos += 12;
    }

    timinfo->timSize = timData[index++] - 12;
    timinfo->timX = timData[index] & 0xFFFF;
    timinfo->timY = timData[index++] >> 16;
    if (timinfo->bClut) {
        if (timinfo->mode == 0) {
            timinfo->timW = (timData[index] & 0xFFFF) * 4;
        } else {
            timinfo->timW = (timData[index] & 0xFFFF) * 2;
        }
    } else if (timinfo->mode == 3) {
        timinfo->timW = (timData[index] & 0xFFFF) * 2 / 3;
    } else {
        timinfo->timW = timData[index] & 0xFFFF;
    }
    timinfo->timH = timData[index++] >> 16;
    timinfo->main_addr = memalign(64, timinfo->timSize);
    // BUG: with a palette these 12 bytes are the picture block's header, not its first pixels
    memcpy(timinfo->main_addr, &timData[5], 12);

    memcpy(timinfo->main_addr + 3, filedata + filepos, timinfo->timSize - 12);
    filepos += timinfo->timSize - 12;

    // bits 3 and 4 of each pixel change places, the order the chip keeps a palette of 256 in
    if (timinfo->bClut && timinfo->mode == 1) {
        for (i = 0; i < timinfo->timSize >> 2; i++) {
            timinfo->main_addr[i] = (timinfo->main_addr[i] & ~0x18181818)
                    | ((timinfo->main_addr[i] & 0x08080808) << 1) | ((timinfo->main_addr[i] & 0x10101010) >> 1);
        }
    }
    storeMode = 0;
    switch (timinfo->mode) {
    case 0:
        storeMode = 20;
        break;
    case 1:
        storeMode = 19;
        break;
    case 2:
        storeMode = 2;

        // 16 bits a pixel: black is made see-through, every other colour solid
        for (i = 0; i < timinfo->timSize >> 2; i++) {
            p = &timinfo->main_addr[i];
            if (!(*p & 0x7FFF)) {
                *p &= ~0x8000;
            } else {
                *p |= 0x8000;
            }
            if (!(*p & 0x7FFF0000)) {
                *p &= 0x7FFFFFFF;
            } else {
                *p |= 0x80000000;
            }
        }
        storeMode = 2;
        break;
    case 3:
        storeMode = 1;
        break;
    }

    if (loadtype == 1) {
        TimSendToVRAM(timinfo);
        free(timinfo->main_addr);
        free(timinfo->main_addr_clut16);
        free(timinfo->main_addr_clut32);
        timinfo->main_addr = NULL;
        timinfo->main_addr_clut16 = NULL;
        timinfo->main_addr_clut32 = NULL;
    }

    free(filedata);
    return;

    // never reached, but the original has the code
    printf("############################\n");
    printf("# Filename:  %s\n", filename);
    printf("# Mode:      ");
    switch (timinfo->mode) {
    case 0:
        printf("PSMT4\n");
        break;
    case 1:
        printf("PSMT8\n");
        break;
    case 2:
        printf("PSMCT16\n");
        break;
    case 3:
        printf("PSMCT24\n");
        break;
    }
    printf("# FileSize:  %d\n", timinfo->timSize);
    printf("# Dimension: %dx%d\n", timinfo->timW, timinfo->timH);
    printf("# Load Type: ");
    switch (loadtype) {
    case 1:
        printf("VRAM (0x%X-0x%X)\n", timinfo->vram_saddr, timinfo->vram_faddr);
        break;
    case 2:
        printf("Main Memory (0x%X)\n", timinfo->main_addr);
        break;
    }
    printf("############################\n");
}

/*
================
TimLoadFile

Like TimLoadNew, for a file that is not in the WAD.
================
*/
void TimLoadFile(char *filename, TIMINFO *timinfo, int loadtype)
{
    int i;
    int maxClut;
    int storeMode = 0;
    u_int flag;
    u_int timData[40];
    u_long index;
    char *filedata;
    int filepos;
    u_int *p;

    index = 0;

    filedata = FileReadAlloc(filename);
    filepos = 0;

    timinfo->timX = 0;
    timinfo->timY = 0;
    timinfo->timW = 0;
    timinfo->timH = 0;
    timinfo->timSize = 0;
    timinfo->mode = 0;
    timinfo->clutX = 0;
    timinfo->clutY = 0;
    timinfo->clutW = 0;
    timinfo->clutH = 0;
    timinfo->clutSize = 0;
    timinfo->clutMode = 0;
    timinfo->bClut = 0;
    timinfo->vram_saddr = 0;
    timinfo->vram_faddr = 0;
    timinfo->vram_clut_saddr = 0;
    timinfo->main_addr = NULL;
    timinfo->main_addr_clut16 = NULL;
    timinfo->main_addr_clut32 = NULL;

    if (loadtype != 1 && loadtype != 2) {
        free(filedata);
        return;
    }

    memcpy(timData, filedata + filepos, 32);
    filepos += 20;

    index++;
    flag = timData[index++];
    timinfo->mode = flag & 7;
    timinfo->bClut = ((int) flag >> 3) & 1;

    if (timinfo->bClut && timinfo->mode < 2) {
        timinfo->clutMode = 0;
        timinfo->clutSize = timData[index++] - 12;
        timinfo->clutX = timData[index] & 0xFFFF;
        timinfo->clutY = timData[index++] >> 16;
        timinfo->clutW = (timData[index] & 0xFFFF) * 2;
        timinfo->clutH = timData[index++] >> 16;
        timinfo->clutData16 = memalign(64, timinfo->clutSize);
        memcpy(timinfo->clutData16, filedata + filepos, timinfo->clutSize);
        filepos += timinfo->clutSize;

        if (timinfo->mode == 0) {
            maxClut = 16;
        } else {
            maxClut = 256;
        }
        if (timinfo->clutMode == 0) {
            timinfo->main_addr_clut32 = memalign(64, maxClut * 4);
            for (i = 0; i < maxClut >> 1; i++) {
                timinfo->main_addr_clut32[i * 2] = ((timinfo->clutData16[i] & 0x1F) << 3)
                        | ((timinfo->clutData16[i] & 0x3E0) << 6) | ((timinfo->clutData16[i] & 0x7C00) << 9)
                        | ~0xFFFFFF;

                timinfo->main_addr_clut32[i * 2 + 1] = ((timinfo->clutData16[i] & 0x1F0000) >> 13)
                        | ((timinfo->clutData16[i] & 0x3E00000) >> 10)
                        | ((timinfo->clutData16[i] & 0x7C000000) >> 7) | ~0xFFFFFF;
            }
        }

        memcpy(&timData[5], filedata + filepos, 12);
        filepos += 12;
    }

    timinfo->timSize = timData[index++] - 12;
    timinfo->timX = timData[index] & 0xFFFF;
    timinfo->timY = timData[index++] >> 16;
    if (timinfo->bClut) {
        if (timinfo->mode == 0) {
            timinfo->timW = (timData[index] & 0xFFFF) * 4;
        } else {
            timinfo->timW = (timData[index] & 0xFFFF) * 2;
        }
    } else if (timinfo->mode == 3) {
        timinfo->timW = (timData[index] & 0xFFFF) * 2 / 3;
    } else {
        timinfo->timW = timData[index] & 0xFFFF;
    }
    timinfo->timH = timData[index++] >> 16;
    timinfo->main_addr = memalign(64, timinfo->timSize);
    // BUG: with a palette these 12 bytes are the picture block's header, not its first pixels
    memcpy(timinfo->main_addr, &timData[5], 12);

    memcpy(timinfo->main_addr + 3, filedata + filepos, timinfo->timSize - 12);
    filepos += timinfo->timSize - 12;

    // bits 3 and 4 of each pixel change places, the order the chip keeps a palette of 256 in
    if (timinfo->bClut && timinfo->mode == 1) {
        for (i = 0; i < timinfo->timSize >> 2; i++) {
            timinfo->main_addr[i] = (timinfo->main_addr[i] & ~0x18181818)
                    | ((timinfo->main_addr[i] & 0x08080808) << 1) | ((timinfo->main_addr[i] & 0x10101010) >> 1);
        }
    }
    storeMode = 0;
    switch (timinfo->mode) {
    case 0:
        storeMode = 20;
        break;
    case 1:
        storeMode = 19;
        break;
    case 2:
        storeMode = 2;

        // 16 bits a pixel: black is made see-through, every other colour solid
        for (i = 0; i < timinfo->timSize >> 2; i++) {
            p = &timinfo->main_addr[i];
            if (!(*p & 0x7FFF)) {
                *p &= ~0x8000;
            } else {
                *p |= 0x8000;
            }
            if (!(*p & 0x7FFF0000)) {
                *p &= 0x7FFFFFFF;
            } else {
                *p |= 0x80000000;
            }
        }
        storeMode = 2;
        break;
    case 3:
        storeMode = 1;
        break;
    }

    if (loadtype == 1) {
        TimSendToVRAM(timinfo);
        free(timinfo->main_addr);
        free(timinfo->main_addr_clut16);
        free(timinfo->main_addr_clut32);
        timinfo->main_addr = NULL;
        timinfo->main_addr_clut16 = NULL;
        timinfo->main_addr_clut32 = NULL;
    }

    free(filedata);
    return;

    // never reached, but the original has the code
    printf("############################\n");
    printf("# Filename:  %s\n", filename);
    printf("# Mode:      ");
    switch (timinfo->mode) {
    case 0:
        printf("PSMT4\n");
        break;
    case 1:
        printf("PSMT8\n");
        break;
    case 2:
        printf("PSMCT16\n");
        break;
    case 3:
        printf("PSMCT24\n");
        break;
    }
    printf("# FileSize:  %d\n", timinfo->timSize);
    printf("# Dimension: %dx%d\n", timinfo->timW, timinfo->timH);
    printf("# Load Type: ");
    switch (loadtype) {
    case 1:
        printf("VRAM (0x%X-0x%X)\n", timinfo->vram_saddr, timinfo->vram_faddr);
        break;
    case 2:
        printf("Main Memory (0x%X)\n", timinfo->main_addr);
        break;
    }
    printf("############################\n");
}

/*
================
TimSendToVRAM

Finds a place in video memory for a TIM picture and sends it and its palette there.
================
*/
void TimSendToVRAM(TIMINFO *timinfo)
{
    ALLOCATION *alloc;
    sceGsLoadImage pTex;
    short storeMode;

    alloc = AllocVRAM(timinfo->timSize >> 8, 3);
    if (!alloc) {
        timinfo->vram_saddr = 0;
        timinfo->vram_faddr = 0;
        return;
    }

    timinfo->vram_saddr = alloc->saddr;
    timinfo->vram_faddr = alloc->faddr;
    timinfo->vram_clut_saddr = 0;

    // BUG: vram_clut_saddr is 0, the start of video memory, and no loader sets clutData32
    if (timinfo->mode < 2 ? timinfo->bClut & 1 : 0) {
        if (timinfo->mode == 0) {
            sceGsSetDefLoadImage(&pTex, timinfo->vram_clut_saddr, 1, timinfo->clutMode, 0, 0, 8, 2);
        } else {
            sceGsSetDefLoadImage(&pTex, timinfo->vram_clut_saddr, 1, timinfo->clutMode, 0, 0, 16, 16);
        }
        FlushCache(0);
        if (timinfo->clutMode == 0) {
            sceGsExecLoadImage(&pTex, (u_long128 *) timinfo->clutData32);
        } else {
            sceGsExecLoadImage(&pTex, (u_long128 *) timinfo->clutData16);
        }
        sceGsSyncPath(0, 0);
    }

    storeMode = 0;
    switch (timinfo->mode) {
    case 0:
        storeMode = 20;
        break;
    case 1:
        storeMode = 19;
        break;
    case 2:
        storeMode = 2;
        break;
    case 3:
        storeMode = 1;
        break;
    }

    sceGsSetDefLoadImage(&pTex, timinfo->vram_saddr, timinfo->timW >> 6, storeMode, 0, 0,
            timinfo->timW, timinfo->timH);
    FlushCache(0);
    sceGsExecLoadImage(&pTex, (u_long128 *) timinfo->main_addr);
    sceGsSyncPath(0, 0);
}

/*
================
TimFreeVRAM

Gives back the picture's video memory.
================
*/
void TimFreeVRAM(TIMINFO *timinfo)
{
    if (timinfo->vram_saddr) {
        FreeVRAM(timinfo->vram_saddr);
        timinfo->vram_saddr = 0;
        timinfo->vram_faddr = 0;
    }
}

/*
================
TimFreeMainRAM

Frees the picture's copy in main memory.
================
*/
void TimFreeMainRAM(TIMINFO *timinfo)
{
    if (timinfo->main_addr) {
        free(timinfo->main_addr);
        timinfo->main_addr = NULL;
    }
}
