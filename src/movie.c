// movie.c -- the movie player: plays one file and returns when it is over
//
// Three threads take turns: this one reads the file and splits it into picture and sound data, a second one decodes the
// pictures (videodec.c), and a third one does nothing but pass its turn on.

#include "common.h"

// registers of the DMA controller, with the names of Sony's manual
#define D_CTRL ((volatile u_int *) 0x1000E000)
#define D_STAT ((volatile u_int *) 0x1000E010)

static int readMpeg(VideoDec *vd, ReadBuf *rb, StrFile *file);
static int isAudioOK(void);
static void initAll(char *bsfilename);
static void termAll(void);
static void defMain(void);
static int copy2area(u_char *pd0, int d0, u_char *pd1, int d1, u_char *ps0, int s0, u_char *ps1, int s1);

VoBuf voBuf;
MOVIEDATA *moviedata;
MOVIEDATA2 *moviedata2;
u_long128 controller_dma_buf[16];
int videoDecTh;
int defaultTh;
StrFile infile;
VideoDec videoDec;
AudioDec audioDec;
int frd;
u_int controller_val;
int isWithAudio;

/*
================
DmaAddr

Returns an address as the DMA controller takes it
================
*/
inline void *DmaAddr(void *val)
{
    return (void *) ((int) val & 0xFFFFFFF);
}

/*
================
UncAddr

Returns the address where the same memory is reached without the cache
================
*/
inline void *UncAddr(void *val)
{
    return (void *) (((int) val & 0xFFFFFFF) | 0x20000000);
}

/*
================
PlayFMV

Plays the movie name, with sound if play_audio is set. Returns when it is over
================
*/
void PlayFMV(char *name, int play_audio)
{
    printf("MOVIE: Start %s (mem = %d bytes)\n", name, get_free_mem());

    moviedata2 = memalign(64, sizeof(*moviedata2));
    if (!moviedata2) {
        printf("### MOVIE ERROR: CAN'T ALLOCATE %d BYTES FOR MOVIEDATA2\n", sizeof(*moviedata2));
        return;
    }

    moviedata = memalign(64, sizeof(*moviedata));
    if (!moviedata) {
        printf("### MOVIE ERROR: CAN'T ALLOCATE %d BYTES FOR MOVIEDATA\n", sizeof(*moviedata));
        free(moviedata2);
        return;
    }

    sceGsResetGraph(0, 1, 3, 1);    // 3: a PAL picture

    sceGsSetDefDBuff(&db, 0, 640, 240, 0, 0, 1);
    db.disp[0].display.DX = 768;
    db.disp[1].display.DX = 768;

    db.disp[0].display.DY = 80;
    db.disp[1].display.DY = 80;

    FlushCache(0);

    isWithAudio = play_audio;

    playMovie(name);
    free(moviedata);
    free(moviedata2);
    printf("MOVIE: Finished (mem = %d)\n", get_free_mem());
}

/*
================
playMovie

Plays one file, with everything it needs set up before and undone after it
================
*/
void playMovie(char *name)
{
    initAll(name);
    readMpeg(&videoDec, &moviedata2->readBuf, &infile);
    termAll();
}

/*
================
readMpeg

Reads the file and plays it to its end, or until the cross button of the first controller stops it
================
*/
static int readMpeg(VideoDec *vd, ReadBuf *rb, StrFile *file)
{
    u_int ctrlmask = 0x40;    // the cross button alone, so the square button below never pauses the movie
    u_char *put_ptr;
    u_char *get_ptr;
    int putsize;
    int getsize;
    int readrest;
    int writerest;
    int count;
    int proceed;
    int isStarted;
    u_int button_old;
    u_int pushed;
    u_char cdata[32];
    int isPaused;

    readrest = file->size;
    writerest = file->size;

    isStarted = 0;
    button_old = 0;
    pushed = 0;

    isPaused = 0;

    while (isPaused || (writerest > 4 && videoDecGetState(vd) != 3)) {
        // the buttons, 1 for pressed
        if (scePadRead(0, 0, cdata) > 0) {
            controller_val = ((cdata[2] << 8) | cdata[3]) ^ 0xFFFF;
        } else {
            controller_val = 0;
        }

        pushed = (button_old ^ controller_val) & controller_val & ctrlmask;
        button_old = controller_val;
        if (pushed && vd->mpeg.frameCount > 10) {
            if (pushed & 0x80) {
                if (isPaused) {
                    startDisplay(1);
                    if (isWithAudio) {
                        audioDecResume(&audioDec);
                    }
                } else {
                    endDisplay();
                    if (isWithAudio) {
                        audioDecPause(&audioDec);
                    }
                }
                isPaused ^= 1;
            } else if (!isPaused) {
                videoDecAbort(&videoDec);
            }
        }

        // read the next 64 KB
        putsize = readBufBeginPut(rb, &put_ptr);
        if (readrest > 0 && putsize >= 0x10000) {
            count = strFileRead(file, put_ptr, 0x10000);
            readBufEndPut(rb, count);
            readrest -= count;
        }

        switchThread();

        // split what is there; the library calls videoCallback and pcmCallback
        getsize = readBufBeginGet(rb, &get_ptr);
        if (getsize > 0) {
            proceed = sceMpegDemuxPssRing(&vd->mpeg, get_ptr, getsize, rb->data, rb->size);
            readBufEndGet(rb, proceed);
            writerest -= proceed;
        }

        proceedAudio();

        // begin once the buffers are full
        if (isStarted == 0 && voBufIsFull(&voBuf) && isAudioOK()) {
            startDisplay(1);
            if (isWithAudio) {
                audioDecStart(&audioDec);
            }
            isStarted = 1;
        }
    }

    // let the rest play
    while (!videoDecFlush(vd)) {
        switchThread();
    }
    while (!videoDecIsFlushed(vd) && videoDecGetState(vd) != 3) {
        switchThread();
    }

    endDisplay();
    if (isWithAudio) {
        audioDecReset(&audioDec);
    }
    return 1;
}

/*
================
switchThread

Lets the next thread have its turn
================
*/
void switchThread(void)
{
    RotateThreadReadyQueue(0);
}

/*
================
isAudioOK

Tells whether the sound can start. A movie without sound always can
================
*/
static int isAudioOK(void)
{
    return isWithAudio ? audioDecIsPreset(&audioDec) : 1;
}

/*
================
initAll

Sets the buffers, threads and interrupt handlers up and opens the file
================
*/
static void initAll(char *bsfilename)
{
    struct ThreadParam th_param;
    static int isFirst = 1;

    *D_CTRL |= 3;    // turns the DMA controller on
    *D_STAT = 4;     // clears the interrupt flag of channel 2, which goes to the graphics chip

    readBufCreate(&moviedata2->readBuf);

    sceMpegInit();
    videoDecCreate(&videoDec, moviedata->mpegWork, sizeof(moviedata->mpegWork), moviedata2->viBufData,
            moviedata->viBufTag, 256, moviedata2->timeStamp, 512);

    sceSdRemoteInit();
    sceSdRemote(1, 0x8000, 0);
    audioDecCreate(&audioDec, moviedata2->audioBuff, sizeof(moviedata2->audioBuff), 0x6000);

    videoDecSetStream(&videoDec, 0, 0, videoCallback, &moviedata2->readBuf);
    if (isWithAudio) {
        videoDecSetStream(&videoDec, 2, 0, pcmCallback, &moviedata2->readBuf);
    }

    voBufCreate(&voBuf, UncAddr(moviedata2->voBufData), moviedata->voBufTag, 2);

    th_param.entry = defMain;
    th_param.stack = moviedata->defStack;
    th_param.stackSize = sizeof(moviedata->defStack);
    th_param.initPriority = 0;
    th_param.gpReg = &_gp;
    th_param.option = 0;
    defaultTh = CreateThread(&th_param);
    StartThread(defaultTh, NULL);

    th_param.entry = videoDecMain;
    th_param.stack = moviedata2->videoDecStack;
    th_param.stackSize = sizeof(moviedata2->videoDecStack);
    th_param.initPriority = 0;
    th_param.gpReg = &_gp;
    th_param.option = 0;
    videoDecTh = CreateThread(&th_param);
    StartThread(videoDecTh, &videoDec);

    if (isFirst) {
        isFirst = 0;
    }

    while (!strFileOpen(&infile, bsfilename)) {
        printf("Can't Open file %s\n", bsfilename);
    }

    videoDec.hid_vblank = AddIntcHandler(2, vblankHandler, 0);
    EnableIntc(2);

    videoDec.hid_endimage = AddDmacHandler(2, handler_endimage, 0);
    EnableDmac(2);
}

/*
================
termAll

Undoes initAll
================
*/
static void termAll(void)
{
    readBufDelete(&moviedata2->readBuf);
    voBufDelete(&voBuf);

    TerminateThread(videoDecTh);
    DeleteThread(videoDecTh);

    TerminateThread(defaultTh);
    DeleteThread(defaultTh);

    DisableDmac(2);
    RemoveDmacHandler(2, videoDec.hid_endimage);

    DisableIntc(2);
    RemoveIntcHandler(2, videoDec.hid_vblank);

    videoDecDelete(&videoDec);
    audioDecDelete(&audioDec);

    strFileClose(&infile);
}

/*
================
defMain

The thread that only passes its turn on
================
*/
static void defMain(void)
{
    while (1) {
        switchThread();
    }
}

/*
================
ErrMessage

Prints the message of the movie player
================
*/
void ErrMessage(char *message)
{
    printf("[ Error ] %s\n", message);
}

/*
================
proceedAudio

Sends sound data on to the sound hardware
================
*/
void proceedAudio(void)
{
    audioDecSendToIOP(&audioDec);
}

/*
================
videoCallback

Called with a piece of the picture data: copies it to the decoder's buffer and notes its time stamps. Returns 0 when it
has no room
================
*/
int videoCallback(sceMpeg *mp, sceMpegCbDataStr *str, void *data)
{
    ReadBuf *rb = data;
    u_char *ps0 = str->data;
    u_char *ps1 = rb->data;
    int s0 = MIN(str->len, rb->data + rb->size - str->data);
    int s1 = str->len - s0;
    u_char *pd0;
    u_char *pd1;
    u_char *pd0Unc;
    u_char *pd1Unc;
    int d0;
    int d1;
    int len;

    videoDecBeginPut(&videoDec, &pd0, &d0, &pd1, &d1);
    pd0Unc = UncAddr(pd0);
    pd1Unc = UncAddr(pd1);

    len = copy2area(pd0Unc, d0, pd1Unc, d1, ps0, s0, ps1, s1);

    if (len > 0) {
        if (!videoDecPutTs(&videoDec, str->pts, str->dts, pd0, len)) {
            ErrMessage("pts buffer overflow\n");
        }
    }

    videoDecEndPut(&videoDec, len);

    return len > 0;
}

/*
================
pcmCallback

Called with a piece of the sound data: copies it to the sound buffer. Returns 0 when it has no room
================
*/
int pcmCallback(sceMpeg *mp, sceMpegCbDataStr *str, void *data)
{
    ReadBuf *rb = data;
    u_char *ps0 = str->data;
    u_char *ps1 = rb->data;
    int s0;
    int s1;
    u_char *pd0;
    u_char *pd1;
    int d0;
    int d1;
    int len;
    int ret;

    ps0 = str->data + 4;    // behind the number of the stream
    if (ps0 >= rb->data + rb->size) {
        ps0 -= rb->size;
    }
    len = str->len - 4;

    ps1 = rb->data;
    s0 = MIN(len, rb->data + rb->size - ps0);
    s1 = len - s0;

    audioDecBeginPut(&audioDec, &pd0, &d0, &pd1, &d1);
    ret = copy2area(pd0, d0, pd1, d1, ps0, s0, ps1, s1);

    audioDecEndPut(&audioDec, ret);

    return ret > 0;
}

/*
================
copy2area

Copies the areas ps0 and ps1 one after the other into the areas pd0 and pd1. Returns the number of bytes, or 0 when they
don't have room for all
================
*/
static int copy2area(u_char *pd0, int d0, u_char *pd1, int d1, u_char *ps0, int s0, u_char *ps1, int s1)
{
    if (d0 + d1 < s0 + s1) {
        return 0;
    }

    if (s0 >= d0) {
        memcpy(pd0, ps0, d0);
        memcpy(pd1, ps0 + d0, s0 - d0);
        memcpy(pd1 + s0 - d0, ps1, s1);
    } else if (s1 >= d0 - s0) {
        memcpy(pd0, ps0, s0);
        memcpy(pd0 + s0, ps1, d0 - s0);
        memcpy(pd1, ps1 + d0 - s0, s1 - (d0 - s0));
    } else {
        memcpy(pd0, ps0, s0);
        memcpy(pd0 + s0, ps1, s1);
    }

    return s0 + s1;
}
