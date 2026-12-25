// demomode.c -- the demo: after a time without input it plays one of the songs on the disc

#include "common.h"

int demo_song = 0;
int songcount = 0;
int randsong = 0;
int allow_demo = 0;
int demo_running = 0;
DIRECTORYINFO songdir;

/*
================
check_demo_wait

Called each frame: counts the frames and, when the pad has been idle for demo_idle_timeout seconds, puts a
random song in the jukebox and plays it. With COVERMOUNT_DEMO the songs are played in order
================
*/
void check_demo_wait(void)
{
    char directoryname[128];
    char the_path[128];

    idle_frames++;
    gameplay_frames++;

    if (allow_demo == 0) {
        return;
    }

    if (idle_frames < demo_idle_timeout * 50) {
        return;
    }

    allow_demo = 0;
    demo_running = 1;
    kill_message();

    randsong = rand() % songcount;
    if (COVERMOUNT_DEMO) {
        popup_mode = -1;
        randsong = demo_song;
        demo_song = (demo_song + 1) % songcount;
    }

    memset(directoryname, 0, sizeof(directoryname));
    DirectoryItem(&songdir, randsong, the_path);
    sprintf(directoryname, "songs/%s", the_path);

    clear_jukebox_list();
    jukebox_list[0].empty = 0;
    jukebox_list[0].curr_card = 0;
    jukebox_list[0].idx = randsong;
    jukebox_list[0].load_type = 3;
    strcpy(jukebox_list[0].loadstring, directoryname);
    strcpy(jukebox_list[0].loadfile, the_path);

    printf("### running demo mode with song %d : %s\n", randsong, directoryname);
    from_main_track = 1;
    from_jam = 0;
    JUKEBOX_MODE = 2;
    current_jukebox_file = 0;
    play_next_juke_file();
}

/*
================
init_demo_wait

Starts the wait for the demo and counts the songs on the disc
================
*/
void init_demo_wait(void)
{
    gameplay_frames = 0;
    idle_frames = 0;
    allow_demo = 1;
    demo_running = 0;

    DirectoryRead(&songdir, "songs");
    songcount = DirectoryCount(&songdir);
    printf("### demo mode wait started (%d songs to choose from)\n", songcount);
}
