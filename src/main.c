// main.c -- the start of the program, its two threads and the main loop

#include "common.h"

int que_finished = 0;
void (*gamemode)() = NULL;
void (*prevmode)() = NULL;
void (*myoldmode)() = NULL;
int music3procstat = 0;
int vsyncintr = 0;
int hold_play_position = -1;
int allow_jester_skin = 0;
int video_maths = 0;
int frame_nr = 0;
int last_song_pos = 0;
char dongle_found = 0;
int default_configuration = 1;
char LICENCE[64];
char MOVIEPATH[64];
char MOVIEPATH2[10];
unsigned short demo_language;
unsigned short demo_aspect;
unsigned short demo_playmode;
unsigned short demo_idle_timeout;
unsigned short demo_gameplay_timeout;
PADDATA paddata;
PADDATA paddataB;
PADDATA paddataC;
PADDATA paddataD;
PADDATA paddata2;
PADDATA paddata2B;
PADDATA paddata2C;
PADDATA paddata2D;
int music3threadID;
int COVERMOUNT_DEMO;
int exit_game;
int aSyncThreadID;
char music3stack[32768];
int music3intc;
char aSyncStack[16384];
ALPHAINFO titlescreen;
ALPHAINFO tutorial;
ALPHAINFO splash;
MESSAGE prevmess;
int main_id;
char *realmem32;
LINK_TEST *first_link;

/*
================
get_largest_mem

Finds the largest block of memory that can be allocated, in steps of 1 KB. Switched off: it returns at once
================
*/
int get_largest_mem(void)
{
    int current;
    void *testalloc;

    return 0;    // the rest is never reached

    current = 1;
    while (1) {
        testalloc = memalign(64, current * 1024);
        if (!testalloc) {
            break;
        }
        free(testalloc);
        current++;
    }
    return current * 1024;
}

/*
================
get_free_mem

Counts the free memory in blocks of 8 KB. Switched off, too
================
*/
int get_free_mem(void)
{
    int largest = 0;
    LINK_TEST *link;
    LINK_TEST *next;

    return 0;    // the rest is never reached

    first_link = memalign(64, 8192);
    link = first_link;

    do {
        link->next = memalign(64, 8192);
        next = link->next;

        link = link->next;
        largest++;
    } while (next);

    link = first_link;

    do {
        next = link->next;
        free(link);
        link = next;
    } while (link);

    return largest * 0x2000;
}

/*
================
check_dongle

Looks for the file that marks a developer's card on the memory card in slot 1, again and again until it is there: then
it returns 1. Without a card it asks for one and returns 0. Nothing calls it in the release
================
*/
int check_dongle(void)
{
    static sceMcTblGetDir directory;
    int ret;
    int fd;
    char s[128];

    while (1) {
        sceMcGetInfo(0, 0, NULL, NULL, NULL);
        while (!sceMcSync(0, NULL, &ret)) {
            continue;
        }
        if (ret && ret != -1 && ret != -2) {    // -1 and -2: another card, formatted or not
            break;
        }
        strcpy((char *) directory.EntryName, " ");

        strcpy(s, "Dongle");
        sceMcGetDir(0, 0, s, 0, 1, &directory);
        sceMcSync(0, NULL, &ret);
        if (ret < 0) {
            continue;
        }
        memset(s, 0, sizeof(s));

        ret = sceMcOpen(0, 0, "Dongle/Dongle", 3);
        while (!sceMcSync(0, NULL, &ret)) {
            continue;
        }
        fd = ret;
        ret = sceMcRead(fd, s, 128);
        if (!sceMcSync(0, NULL, &ret)) {
            continue;
        }
        sceMcClose(fd);
        while (!sceMcSync(0, NULL, &ret)) {
            continue;
        }

        if (!strcmp(s, "QSR14B")) {
            return 1;
        }
    }

    FontCentre(&mainfont, "PLEASE INSERT DONGLE MEMORY CARD INTO MEMORY CARD SLOT 1", 0, 640, 114, 50, 1.0f, 0);
    return 0;
}

/*
================
music3wakeupcall

The handler of the vertical blank: gives the processor to the main thread when that waits for the next picture
================
*/
int music3wakeupcall(int val)
{
    if (music3procstat == 0) {
        iSuspendThread(aSyncThreadID);
        iWakeupThread(music3threadID);
        music3procstat = 1;
        vsyncintr = 1;
        EI();
    }
    return 0;
}

/*
================
process_temporary_functions

A place for test code; empty in the release
================
*/
void process_temporary_functions(void)
{
}

/*
================
load_system_fonts

Loads the two fonts and shows "Loading..." in the user's language
================
*/
void load_system_fonts(void)
{
    char s[80];

    FontLoad("common/fonts/cg9win.fnt", &mainfont, 0);
    FontLoad("common/fonts/m2k.fnt", &jamfont, 1);
    FontSelect(&mainfont);

    switch (the_language) {
    case 0:
        strcpy(s, "Loading...");
        break;
    case 1:
        strcpy(s, "Charger...");
        break;
    case 2:
        strcpy(s, "Laden...");
        break;
    case 3:
        strcpy(s, "Caricando...");
        break;
    case 4:
        strcpy(s, "Cargando...");
        break;
    }

    FrameBegin();
    FontColour(&mainfont, 128, 128, 128);
    FontCentre(&mainfont, s, 0, 640, 114, 50, 1.0f, 0);
    FrameEnd();
    FrameBegin();
}

/*
================
LoadLoadingScreen

Loads the picture that UpdateLoadingScreen draws
================
*/
void LoadLoadingScreen(void)
{
    AlphaLoad("common/palload.alp", &titlescreen, 1);
}

/*
================
FreeLoadingScreen

Gives back the video memory of that picture
================
*/
void FreeLoadingScreen(void)
{
    AlphaFreeVRAM(&titlescreen);
}

/*
================
UpdateLoadingScreen

Shows the loading screen with its bar filled to percent
================
*/
void UpdateLoadingScreen(int percent)
{
    int barx;
    int bary;
    int barw;
    int barh;
    int percw;
    int br;
    int bg;
    int bb;
    int fr;
    int fg;
    int fb;
    char s[64];

    FontSelect(&mainfont);

    if (percent < 0) {
        percent = 0;
    }
    if (percent > 100) {
        percent = 100;
    }
    barx = 228;
    bary = 10;
    barw = 365;
    barh = 5;
    percw = barw * percent / 100;

    br = 230;
    bg = 230;
    bb = 230;

    fr = 195;
    fg = 17;
    fb = 0;

    SetAlphaBlend();

    TransTexturedSprite(&titlescreen, 0, 0, titlescreen.origw << 4, titlescreen.origh << 4, 128, 128, 128, 0, 0,
            titlescreen.origw << 4, titlescreen.origh << 4, 200);

    s[0] = '\0';
    switch (the_language) {
    case 0:
        strcpy(s, "Loading...");
        break;
    case 1:
        strcpy(s, "Charger...");
        break;
    case 2:
        strcpy(s, "Laden...");
        break;
    case 3:
        strcpy(s, "Caricando...");
        break;
    case 4:
        strcpy(s, "Cargando...");
        break;
    }
    FontColour(&mainfont, 0, 0, 0);
    FontRJustify(&mainfont, s, 200, 5, 200, 1.0f, 0);

    RectPacketShaded(barx << 4, bary << 4, (barx + barw) << 4, (bary + barh) << 4, 300, (unsigned char) br,
            (unsigned char) bg, (unsigned char) bb, (unsigned char) br, (unsigned char) bg, (unsigned char) bb, 127,
            127);
    RectPacketShaded(barx << 4, bary << 4, (barx + percw) << 4, (bary + barh) << 4, 301, (unsigned char) fr,
            (unsigned char) fg, (unsigned char) fb, (unsigned char) fr, (unsigned char) fg, (unsigned char) fb, 127,
            127);
    sceGsSyncV(0);
    FrameEnd();
    FrameBegin();
}

/*
================
ShowSplashScreen

Shows the advertisement of the demo in the player's language for 750 fields, or until the X button is pressed.
timeout_flag isn't used
================
*/
void ShowSplashScreen(int timeout_flag)
{
    int splashframe;

    myoldmode = gamemode;
    gamemode = NULL;
    music3procstat = 1;

    switch (the_language) {
    case 0:
        AlphaLoad("common/esplash.alp", &splash, 2);
        break;
    case 1:
        AlphaLoad("common/fsplash.alp", &splash, 2);
        break;
    case 2:
        AlphaLoad("common/gsplash.alp", &splash, 2);
        break;
    case 3:
        AlphaLoad("common/isplash.alp", &splash, 2);
        break;
    case 4:
        AlphaLoad("common/ssplash.alp", &splash, 2);
        break;
    default:
        return;
    }

    AlphaSendToVRAM(&splash);

    splashframe = 0;
    while (1) {
        SetAlphaBlend();
        FrameBegin();
        TransTexturedSprite(&splash, 0, 0, splash.origw << 4, splash.origh << 4, 128, 128, 128, 0, 0,
                splash.origw << 4, splash.origh << 4, 21500);
        sceGsSyncV(0);
        FrameEnd();

        splashframe++;
        if (splashframe >= 750) {
            break;
        }

        PadRead(&paddata);
        if (paddata.OFFPADRdown) {
            break;
        }
    }

    AlphaFreeVRAM(&splash);
    AlphaFreeMainRAM(&splash);

    music3procstat = 0;
    gamemode = myoldmode;
}

/*
================
ShowTutorial

Shows the picture with the controls, in the same way
================
*/
void ShowTutorial(void)
{
    int splashframe;

    myoldmode = gamemode;
    gamemode = NULL;
    music3procstat = 1;

    switch (the_language) {
    case 0:
        AlphaLoad("common/tutor/etutor.alp", &tutorial, 2);
        break;
    case 1:
        AlphaLoad("common/tutor/ftutor.alp", &tutorial, 2);
        break;
    case 2:
        AlphaLoad("common/tutor/gtutor.alp", &tutorial, 2);
        break;
    case 3:
        AlphaLoad("common/tutor/itutor.alp", &tutorial, 2);
        break;
    case 4:
        AlphaLoad("common/tutor/stutor.alp", &tutorial, 2);
        break;
    default:
        return;
    }

    AlphaSendToVRAM(&tutorial);

    splashframe = 0;
    while (1) {
        SetAlphaBlend();
        FrameBegin();
        TransTexturedSprite(&tutorial, 0, 0, tutorial.origw << 4, tutorial.origh << 4, 128, 128, 128, 0, 0,
                tutorial.origw << 4, tutorial.origh << 4, 21500);
        sceGsSyncV(0);
        FrameEnd();

        splashframe++;
        if (splashframe >= 750) {
            break;
        }

        PadRead(&paddata);
        if (paddata.OFFPADRdown) {
            break;
        }
    }

    AlphaFreeVRAM(&tutorial);
    AlphaFreeMainRAM(&tutorial);

    music3procstat = 0;
    gamemode = myoldmode;
}

/*
================
music3thread

The main thread: sets everything up, plays the introduction, then runs the main loop, once for each field
================
*/
int music3thread(void)
{
    char s[64];
    char pad_bodge[10];

    M3Init();
    InitSystem();
    InitGraphics();
    sceMcInit();
    PadInit();
    WadInit();
    InitDrawImage();
    FontInit();
    load_system_fonts();
    initialise_controler_graphics();
    SS_comms_init(0);

    gamemode = NULL;
    init_language_select();

    if (COVERMOUNT_DEMO == 0) {
        ChangeThreadPriority(music3threadID, 0);
        sprintf(s, "%sCODIES.PSS%s", MOVIEPATH, MOVIEPATH2);
        PlayFMV(s, 1, 1);
        sprintf(s, "%sJESTER.PSS%s", MOVIEPATH, MOVIEPATH2);
        PlayFMV(s, 1, 1);
        InitGraphics();
        ChangeThreadPriority(music3threadID, 126);
        SS_stop_song();
    }

    FrameBegin();
    FrameEnd();
    FrameBegin();

    music3procstat = 1;
    LoadLoadingScreen();
    UpdateLoadingScreen(0);
    render_init(0);
    init_file_list();
    clear_sample_palette();
    SkinInit();
    FreeLoadingScreen();
    render_alloc_vram();
    music3procstat = 0;

    if (COVERMOUNT_DEMO == 0 || (COVERMOUNT_DEMO && demo_playmode == 0)) {
        ChangeThreadPriority(music3threadID, 0);
        sprintf(s, "%sVJ.PSS%s", MOVIEPATH, MOVIEPATH2);
        PlayFMV(s, 1, 1);
        InitGraphics();
        ChangeThreadPriority(music3threadID, 126);
        SS_stop_song();
    }

    if (default_configuration && demo_playmode == 0) {
        if (COVERMOUNT_DEMO) {
            ShowSplashScreen(0);
        }
        ShowTutorial();
    }

    if (currSkin == 5 && demo_playmode == 0) {
        ChangeThreadPriority(music3threadID, 0);
        sprintf(s, "%sMTV.PSS%s", MOVIEPATH, MOVIEPATH2);
        PlayFMV(s, 1, 0);
        InitGraphics();
        ChangeThreadPriority(music3threadID, 126);
        SS_stop_song();
    }

    music3intc = AddIntcHandler(2, music3wakeupcall, 0);
    EnableIntc(2);

    FontSelect(&mainfont);
    AlphaSendToVRAM(&pointer.graphic);
    TimSendToVRAM(FontTex);

    menu_init();
    SS_set_master_volume(controler_conf.master_volume);
    init_demo_wait();
    gamemode = menu_loop;

    if (COVERMOUNT_DEMO && demo_playmode == 1) {
        idle_frames = demo_idle_timeout * 50;
    }

    exit_game = 0;
    while (exit_game == 0) {
        music3procstat = 1;
        srand(frame_nr);

        init_gravity_against_pointer();

        call_draw_pointer = 0;
        PadReadSpecific(&paddata, 0, 0);
        PadReadSpecific(&paddataB, 0, 1);
        PadReadSpecific(&paddataC, 0, 2);
        PadReadSpecific(&paddataD, 0, 3);
        PadReadSpecific(&paddata2, 1, 0);
        PadReadSpecific(&paddata2B, 1, 1);
        PadReadSpecific(&paddata2C, 1, 2);
        PadReadSpecific(&paddata2D, 1, 3);
        check_demo_wait();

        if (COVERMOUNT_DEMO) {
            if (demo_running == 0 && paddata.PADstart && paddata.PADselect) {
                exit_game = 1;
            }
            if (demo_gameplay_timeout * 50 < gameplay_frames) {
                exit_game = 1;
            }
        }

        FrameBegin();
        calculate_bpm_alpha();

        if (gamemode == obj_loop) {
            render_preview_flag = 0;
            render_loop();
        } else if (gamemode != render_loop) {
            render_preview_flag = 1;
            render_loop();
        }

        SetScissor(0, 0, 639, 239);
        if (gamemode) {
            gamemode();
        }

        if (message.message_up) {
            show_message(message.text, message.okbtn, message.cancbtn, message.x, message.y, NULL, NULL);
            if (message.okbtn == 1 || message.cancbtn == 1) {
                update_pointer();
            }
        }

        // the controller was pulled out: stop everything and ask for it; when it is back, go on where it stopped
        if ((paddata.status != 6 || paddata.phase != 99) && !prevmode) {
            if (sampling) {
                Do_USB_Function(3);
            }

            if (playing) {
                last_song_pos = ss_vb_update.song_position;
                hold_play_position = last_song_pos;
                SS_stop_song();
            }

            if (playing_area) {
                last_song_pos = ss_vb_update.song_position;
                hold_play_position = last_song_pos;
                SS_stop_song();
            }

            if (playing_sample == 1) {
                stop_the_sample_playing();
            }

            if (real_time_rec_mode == 1) {
                SS_stop_preview_riff();
                playing = 0;
            }

            if (play_bar == 1) {
                SS_stop_song();
            }

            if (gamemode == jam_loop) {
                end_recording();
            }

            memcpy(&prevmess, &message, sizeof(prevmess));
            prevmode = gamemode;
            ignore_changes = 1;
            kill_message();
            show_message("pad warning", 0, 0, -1, -1, NULL, NULL);
        } else if (paddata.status == 6 && paddata.phase == 99 && prevmode) {
            prevmode = NULL;
            ignore_changes = 0;

            kill_message();

            if (prevmess.message_up == 1) {
                show_message(prevmess.text, prevmess.okbtn, prevmess.cancbtn, prevmess.x, prevmess.y,
                        prevmess.cancel_action, prevmess.ok_action);
                if (message.cancbtn) {
                    update_pointer_pos(message.x + 24, message.y + messpop.origh);
                } else {
                    update_pointer_pos(message.x, message.y + messpop.origh);
                }
            }
            if (playing) {
                SS_play_song(last_song_pos);
                current_video_track = last_song_pos;
                hold_play_position = -1;
            }

            if (playing_area) {
                SS_play_song(last_song_pos);
                current_video_track = last_song_pos;
                hold_play_position = -1;
                BtnMenu->focus = 0;
            }

            if (real_time_rec_mode == 1) {
                init_play_song(riffmenu);
                hold_play_position = -1;
            }

            if (play_bar == 1) {
                SS_normal_play();
                SS_play_song(create_pos - 1);
            }
        }

        if (prevmode) {
            pad_bodge[0] = '\0';
            if (sceMtapGetConnection(0)) {
                strcpy(pad_bodge, "-A");
            }

            switch (the_language) {
            case 0:
                sprintf(message.text, "Please insert analog controller (DUALSHOCK®2) into controller port 1%s", pad_bodge);
                break;
            case 1:
                sprintf(message.text, "Merci d'insérer la manette analogique (DUALSHOCK®2) dans le port de manette N°1%s", pad_bodge);
                break;
            case 2:
                sprintf(message.text, "Bitte setzen Sie den Analog Controller (DUALSHOCK®2) wieder in Controller-Anschluß 1%s ein", pad_bodge);
                break;
            case 3:
                sprintf(message.text, "Prego inserisce il controller analogico (DUALSHOCK®2) nel ingresso controller 1%s", pad_bodge);
                break;
            case 4:
                sprintf(message.text, "Enchufa el mando analógico (DUALSHOCK®2) en puerto de mando 1%s", pad_bodge);
                break;
            }
        }

        if (!prevmode) {
            apply_gravity();
            if (call_draw_pointer) {
                draw_pointer();
            }
        }

        process_temporary_functions();

        FrameEnd();
        frame_nr++;

        SS_comms_loop();

        ResumeThread(aSyncThreadID);
        music3procstat = 0;
        SleepThread();
        music3procstat = 1;
    }

    SS_stop_song();
    SS_stop_preview_sample();
    SS_stop_preview_riff();

    TerminateThread(music3threadID);
    DeleteThread(music3threadID);
    TerminateThread(aSyncThreadID);
    DeleteThread(aSyncThreadID);
    DisableIntc(2);
    RemoveIntcHandler(2, music3intc);

    ShowSplashScreen(1);

    WakeupThread(main_id);

    return 0;
}

/*
================
aSyncThread

The thread with the lowest priority: reads files from the queue whenever the main thread sleeps
================
*/
int aSyncThread(void)
{
    while (1) {
        que_finished = ASyncProcessQueue() == -1;
    }
    return 0;
}

/*
================
main

Starts the two threads and sleeps until the main thread ends. A demo disc's launcher passes at least 5 arguments
================
*/
int main(int argc, char **argv)
{
    static struct ThreadParam tp;

    Load_irx(0);

    COVERMOUNT_DEMO = argc >= 6;
    if (COVERMOUNT_DEMO == 0) {
        // nothing under this test in the release
    } else {
        // nothing under this test in the release
    }

    memset(LICENCE, 0, sizeof(LICENCE));
    memset(MOVIEPATH, 0, sizeof(MOVIEPATH));
    memset(MOVIEPATH2, 0, sizeof(MOVIEPATH2));

    strcpy(LICENCE, "BESLES-50182");

    strcpy(MOVIEPATH, "cdrom0:\\MG2DATA\\PAL\\");
    strcpy(MOVIEPATH2, ";1");

    controler_conf.dx = 768;
    controler_conf.dy = 45;

    demo_playmode = 0;
    demo_idle_timeout = 30;
    demo_gameplay_timeout = 240;
    the_language = 0;

    if (COVERMOUNT_DEMO) {
        sceeDemoStart(argc, argv, &demo_language, &demo_aspect, &demo_playmode, &demo_idle_timeout,
                &demo_gameplay_timeout);
        switch (demo_language) {
        case 0:
            the_language = 0;
            break;
        case 1:
            the_language = 1;
            break;
        case 2:
            the_language = 2;
            break;
        case 4:
            the_language = 3;
            break;
        case 3:
            the_language = 4;
            break;
        }
    }

    tp.entry = music3thread;
    tp.stack = music3stack;
    tp.stackSize = 0x8000;
    tp.initPriority = 126;
    tp.gpReg = &_gp;
    tp.option = 0;
    tp.attr = 1;
    music3threadID = CreateThread(&tp);
    if (music3threadID < 0) {
        return -1;
    }
    music3procstat = 0;
    StartThread(music3threadID, NULL);

    tp.entry = aSyncThread;
    tp.stack = aSyncStack;
    tp.stackSize = 0x4000;
    tp.initPriority = 127;
    tp.gpReg = &_gp;
    tp.option = 0;
    tp.attr = 1;
    aSyncThreadID = CreateThread(&tp);
    if (aSyncThreadID < 0) {
        return -1;
    }
    StartThread(aSyncThreadID, NULL);
    SuspendThread(aSyncThreadID);

    main_id = GetThreadId();
    SleepThread();

    sceeDemoEnd();
    return 0;
}
