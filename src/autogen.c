// autogen.c -- the automatic video: loads random video files into the palette and fills the video tracks with them,
// and the box that asks how many of each to load

#include "common.h"

MENU *autogeneratemenu = NULL;
int numobjects = 0;
int numlights = 0;
int numeffects = 0;
int numcameras = 0;
char *objectnames[500];
char *lightnames[500];
char *effectnames[500];
char *cameranames[500];
int max_load_objects;
int max_load_lights;
int max_load_effects;
int max_load_cameras;
int object_inst;
int light_inst;
int dve_inst;
int camera_inst;
int gen_accel;
int gen_factor;
int auto_generate_end_position;

/*
================
load_video_riff

Loads a video file as a riff of the type (4 object, 5 light, 6 effect, 7 camera), adds it to the
video palette under a numbered name and hangs it on the pointer. Returns the riff's data, or NULL
================
*/
void *load_video_riff(char *filename, int type)
{
    RIFF *video_riff;
    void *data_ptr;
    char s[80];

    switch (type) {
    case 4:
        sprintf(s, "%s %03d", Translate(308), object_inst);
        object_inst++;
        break;
    case 5:
        sprintf(s, "%s %03d", Translate(309), light_inst);
        light_inst++;
        break;
    case 6:
        sprintf(s, "%s %03d", Translate(310), dve_inst);
        dve_inst++;
        break;
    case 7:
        sprintf(s, "%s %03d", Translate(311), camera_inst);
        camera_inst++;
        break;
    }

    data_ptr = render_load_video_riff(filename, type, 0, 0);
    if (!data_ptr) {
        return NULL;
    }

    video_riff = add_to_video_palette(0, 1, s, type);
    // BUG: data_ptr is lost when the palette takes no more riffs
    if (!video_riff) {
        return NULL;
    }
    video_riff->data = data_ptr;

    pointer.data_store = video_riff;

    return data_ptr;
}

/*
================
GenerateFileList

Fills store with the paths of the files of a directory, 500 at most, and counts them into num
================
*/
void GenerateFileList(char *path, int *num, char **store)
{
    DIRECTORYINFO dir;
    char filename[128];
    char file[128];
    int i;
    int numdir;

    for (i = 0; i < 500; i++) {
        store[i] = NULL;
    }
    DirectoryRead(&dir, path);
    numdir = DirectoryCount(&dir);

    for (i = 0; i < numdir; i++) {
        DirectoryItem(&dir, i, file);
        sprintf(filename, "%s/%s", path, file);

        store[*num] = malloc(strlen(filename) + 1);
        if (!store[*num]) {
            break;
        }
        memset(store[*num], 0, strlen(filename) + 1);
        memcpy(store[*num], filename, strlen(filename));
        *num += 1;

        if (*num >= 500) {
            break;
        }
    }
}

/*
================
auto_generate_calculate_end

Finds the last row the music reaches, into auto_generate_end_position
================
*/
void auto_generate_calculate_end(void)
{
    TRACK_HEADER *th;
    TRACK_COLUMN *tc;
    int i;

    auto_generate_end_position = 0;
    th = rhythm_track;
    while (th) {
        if (th == wave_track) {
            break;
        }
        tc = th->track_column;
        while (tc) {
            for (i = 0; i < 1000; i++) {
                if (tc->riff[i]) {
                    if (auto_generate_end_position < tc->riff[i]->length + i) {
                        auto_generate_end_position = tc->riff[i]->length + i - 1;
                    }
                }
            }
            tc = tc->next_column;
        }
        th = th->next_th;
    }
}

/*
================
auto_generate_progress_bar

Draws the message box that is up with a bar filled to percent, over frames of the main menu,
and returns once no message is up
================
*/
void auto_generate_progress_bar(int percent)
{
    int w;
    int h;
    int x;
    int y;
    int w2;
    int out;
    char s[20];

    if (percent < 0) {
        percent = 0;
    }
    if (percent > 100) {
        percent = 100;
    }
    sprintf(s, "%d%%", percent);

    music3procstat = 1;

    out = 0;
    while (out == 0) {
        menu_loop();

        if (message.message_up) {
            out = show_message(message.text, message.okbtn, message.cancbtn, message.x, message.y, NULL, NULL);

            w = message_tw - 20;
            h = 12;
            x = message.x + message_tx + 10;
            y = message.y + message_ty + message_th - 5 - h;
            RectPacketShaded(x << 4, y << 4, (x + w) << 4, (y + h) << 4, 18000, 0, 0, 0, 0, 0, 0, 31, 31);

            w2 = w * percent / 100;
            RectPacketShaded(x << 4, y << 4, (x + w2) << 4, (y + h) << 4, 18001, 225, 0, 0, 225, 0, 0, 127, 127);

            FontCentre(&mainfont, s, x, x + w, y - 3, 18002, 1.0f, 0);
        } else {
            out = 1;
        }
        sceGsSyncV(0);
        FrameEnd();
        FrameBegin();
    }

    music3procstat = 0;
}

/*
================
auto_generate_video_go

Makes the video: loads max_load_objects and so on of different random files into the video palette,
then puts a random one of each kind on every row up to the end of the music
================
*/
void auto_generate_video_go(void)
{
    int i;
    int r;
    int numr;
    int objects_offset;
    int lights_offset;
    int effects_offset;
    int cameras_offset;
    char random_mask[100];
    void *data_ptr;
    TRACK_HEADER *th;

    if (auto_generate_end_position == 0) {
        return;
    }
    printf("### AUTO-GENERATE VIDEO STARTS...\n");

    riff_palette->topriff = 0;
    riff_palette->scroll_y = 0;
    video_palette->topriff = 0;
    video_palette->scroll_y = 0;
    pointer.data_store = NULL;

    objects_offset = 1;
    lights_offset = objects_offset + max_load_objects;
    effects_offset = lights_offset + max_load_lights;
    cameras_offset = effects_offset + max_load_effects;

    srand(frame_cnt);

    kill_message();
    auto_generate_progress_bar(0);
    show_message(Translate(315), 0, 0, -1, -1, NULL, NULL);
    auto_generate_progress_bar(0);

    printf("### loading objects...\n");
    // BUG: random_mask has 100 entries, the file lists up to 500
    for (i = 0; i < 100; i++) {
        random_mask[i] = 0;
    }
    numr = 0;
    while (numr < max_load_objects) {
        r = rand() % numobjects;
        if (random_mask[r] == 1) {
            continue;
        }
        data_ptr = load_video_riff(objectnames[r], 4);
        random_mask[r] = 1;
        numr++;
    }

    auto_generate_progress_bar(20);

    printf("### loading lights...\n");
    for (i = 0; i < 100; i++) {
        random_mask[i] = 0;
    }
    numr = 0;
    while (numr < max_load_lights) {
        r = rand() % numlights;
        if (random_mask[r] == 1) {
            continue;
        }
        data_ptr = load_video_riff(lightnames[r], 5);
        random_mask[r] = 1;
        numr++;
    }

    auto_generate_progress_bar(40);

    printf("### loading effects...\n");
    for (i = 0; i < 100; i++) {
        random_mask[i] = 0;
    }
    numr = 0;
    while (numr < max_load_effects) {
        r = rand() % numeffects;
        if (random_mask[r] == 1) {
            continue;
        }
        data_ptr = load_video_riff(effectnames[r], 6);
        random_mask[r] = 1;
        numr++;
    }

    auto_generate_progress_bar(60);

    printf("### loading cameras...\n");
    for (i = 0; i < 100; i++) {
        random_mask[i] = 0;
    }
    numr = 0;
    while (numr < max_load_cameras) {
        r = rand() % numcameras;
        if (random_mask[r] == 1) {
            continue;
        }
        // BUG: the cameras are loaded with the names of the effects, not with cameranames
        data_ptr = load_video_riff(effectnames[r], 7);
        random_mask[r] = 1;
        numr++;
    }

    auto_generate_progress_bar(80);

    // wave_track has two columns of objects; particle_track holds the lights, deltamap_track the effects
    // and palette_track the cameras
    for (i = 1; i <= auto_generate_end_position; i++) {
        r = rand() % max_load_objects;
        paste_riff(wave_track, wave_track->track_column, 0, i, video_palette->track_column->riff[objects_offset + r],
                0, 0);

        r = rand() % max_load_objects;
        paste_riff(wave_track, wave_track->track_column->next_column, 0, i,
                video_palette->track_column->riff[objects_offset + r], 0, 0);

        r = rand() % max_load_lights;
        paste_riff(particle_track, particle_track->track_column, 0, i, video_palette->track_column->riff[lights_offset
                + r], 0, 0);

        r = rand() % max_load_effects;
        paste_riff(deltamap_track, deltamap_track->track_column, 0, i, video_palette->track_column->riff[effects_offset
                + r], 0, 0);

        r = rand() % max_load_cameras;
        paste_riff(palette_track, palette_track->track_column, 0, i, video_palette->track_column->riff[cameras_offset
                + r], 0, 0);
    }

    auto_generate_progress_bar(100);
    kill_message();

    riff_palette->topriff = 0;
    riff_palette->scroll_y = 0;
    video_palette->topriff = 0;
    video_palette->scroll_y = 0;
    pointer.data_store = NULL;

    th = time_track;
    while (th) {
        th->topriff = 0;
        th->scroll_y = 0;
        th = th->next_th;
    }

    printf("### AUTO-GENERATE VIDEO ENDS\n");
}

/*
================
auto_generate_video_accept

Clears the old video and makes a new one
================
*/
void auto_generate_video_accept(void)
{
    clear_all_data(0, 1);
    auto_generate_video_go();
}

/*
================
auto_generate_video_display_fn

Draws the box that asks for the numbers of objects, lights, effects and cameras and runs its arrows
================
*/
void auto_generate_video_display_fn(void)
{
    char s[128];

    if (the_language == 4) {
        FontWordWrap(&mainfont, Translate(264), message.x + message_tx, message.y + message_ty - 3,
                message.x + message_tx + message_tw, message.y + message_ty + message_th, 19000, 1.0f, 0, 14, 0);
    } else {
        FontCentre(&mainfont, Translate(264), message.x + message_tx, message.x + message_tx + message_tw,
                message.y + message_ty, 19000, 1.0f, 0);
    }

    sprintf(s, "%d %s", max_load_objects, Translate(320));
    FontCentre(&mainfont, s, message.x + message_tx, message.x + message_tx + message_tw, message.y + message_ty + 23,
            19000, 1.0f, 0);
    sprintf(s, "%d %s", max_load_lights, Translate(321));
    FontCentre(&mainfont, s, message.x + message_tx, message.x + message_tx + message_tw, message.y + message_ty + 36,
            19000, 1.0f, 0);
    sprintf(s, "%d %s", max_load_effects, Translate(322));
    FontCentre(&mainfont, s, message.x + message_tx, message.x + message_tx + message_tw, message.y + message_ty + 49,
            19000, 1.0f, 0);
    sprintf(s, "%d %s", max_load_cameras, Translate(323));
    FontCentre(&mainfont, s, message.x + message_tx, message.x + message_tx + message_tw, message.y + message_ty + 62,
            19000, 1.0f, 0);

    process_menu(autogeneratemenu, 1, &paddata);

    if (paddata.OFFJOYRb) {
        gen_accel = 0;
        gen_factor = 0;
    }
}

/*
================
Draw_Auto_Generate_Icons

Draws an arrow of the box, once the box has reached its place
================
*/
void Draw_Auto_Generate_Icons(MENU *menu, CELL *cell)
{
    int x;
    int y;
    int i;

    get_message_position(&x, &y);
    if (message.x != x) {
        return;
    }

    i = (int) cell->dataptr1;
    TexturedSpritePacket(FontTex, cell->x << 4, cell->y << 4, vitems[i].w << 4, vitems[i].h << 4, 128, 128, 128,
            vitems[i].x << 4, vitems[i].y << 4, (vitems[i].x + vitems[i].w) << 4, (vitems[i].y + vitems[i].h) << 4,
            19000);
}

/*
================
dec_objects

One object less to load, 2 at least
================
*/
void dec_objects(void)
{
    gen_accel++;   // frames the button is down
    if (gen_accel % 10 == 0) {
        gen_factor++;
    }
    // one step at the press, then one each frame from the 20th on
    if (((gen_accel == 1 && gen_factor == 0) || gen_factor > 1) && max_load_objects >= 3) {
        max_load_objects--;
        SoundFXPlay(15);
    }

    if (max_load_objects < 2) {
        max_load_objects = 2;
    }
}

/*
================
inc_objects

One object more to load, as many as there are files at most
================
*/
void inc_objects(void)
{
    gen_accel++;
    if (gen_accel % 10 == 0) {
        gen_factor++;
    }
    if (((gen_accel == 1 && gen_factor == 0) || gen_factor > 1) && max_load_objects < numobjects) {
        max_load_objects++;
        SoundFXPlay(15);
    }
    if (max_load_objects > numobjects) {
        max_load_objects = numobjects;
    }
}

/*
================
dec_lights

One light less to load, 2 at least
================
*/
void dec_lights(void)
{
    gen_accel++;
    if (gen_accel % 10 == 0) {
        gen_factor++;
    }
    if (((gen_accel == 1 && gen_factor == 0) || gen_factor > 1) && max_load_lights >= 3) {
        max_load_lights--;
        SoundFXPlay(15);
    }
    if (max_load_lights < 2) {
        max_load_lights = 2;
    }
}

/*
================
inc_lights

One light more to load
================
*/
void inc_lights(void)
{
    gen_accel++;
    if (gen_accel % 10 == 0) {
        gen_factor++;
    }
    if (((gen_accel == 1 && gen_factor == 0) || gen_factor > 1) && max_load_lights < numlights) {
        max_load_lights++;
        SoundFXPlay(15);
    }
    if (max_load_lights > numlights) {
        max_load_lights = numlights;
    }
}

/*
================
dec_effects

One effect less to load, 2 at least
================
*/
void dec_effects(void)
{
    gen_accel++;
    if (gen_accel % 10 == 0) {
        gen_factor++;
    }
    if (((gen_accel == 1 && gen_factor == 0) || gen_factor > 1) && max_load_effects >= 3) {
        max_load_effects--;
        SoundFXPlay(15);
    }
    if (max_load_effects < 2) {
        max_load_effects = 2;
    }
}

/*
================
inc_effects

One effect more to load
================
*/
void inc_effects(void)
{
    gen_accel++;
    if (gen_accel % 10 == 0) {
        gen_factor++;
    }
    if (((gen_accel == 1 && gen_factor == 0) || gen_factor > 1) && max_load_effects < numeffects) {
        max_load_effects++;
        SoundFXPlay(15);
    }

    if (max_load_effects > numeffects) {
        max_load_effects = numeffects;
    }
}

/*
================
dec_cameras

One camera less to load, 2 at least
================
*/
void dec_cameras(void)
{
    gen_accel++;
    if (gen_accel % 10 == 0) {
        gen_factor++;
    }
    if (((gen_accel == 1 && gen_factor == 0) || gen_factor > 1) && max_load_cameras >= 3) {
        max_load_cameras--;
        SoundFXPlay(15);
    }
    if (max_load_cameras < 2) {
        max_load_cameras = 2;
    }
}

/*
================
inc_cameras

One camera more to load
================
*/
void inc_cameras(void)
{
    gen_accel++;
    if (gen_accel % 10 == 0) {
        gen_factor++;
    }
    if (((gen_accel == 1 && gen_factor == 0) || gen_factor > 1) && max_load_cameras < numcameras) {
        max_load_cameras++;
        SoundFXPlay(15);
    }

    if (max_load_cameras > numcameras) {
        max_load_cameras = numcameras;
    }
}

/*
================
jukebox_auto_genereate_video

Makes a video for the jukebox without asking, from half of the files of each kind
================
*/
void jukebox_auto_genereate_video(void)
{
    auto_generate_calculate_end();
    if (auto_generate_end_position == 0) {
        return;
    }
    max_load_objects = numobjects / 2;
    max_load_lights = numlights / 2;
    max_load_effects = numeffects / 2;
    max_load_cameras = numcameras / 2;
    auto_generate_video_go();
}

/*
================
init_auto_generate_video

Opens the box with the numbers, 5 of each to start with
================
*/
void init_auto_generate_video(void)
{
    int x;
    int y;

    auto_generate_calculate_end();

    if (auto_generate_end_position == 0) {
        show_message(Translate(265), 1, 0, -1, -1, NULL, NULL);
        return;
    }
    finish_track_resizing();

    max_load_objects = 5;
    max_load_lights = 5;
    max_load_effects = 5;
    max_load_cameras = 5;

    object_inst = 1;
    light_inst = 1;
    dve_inst = 1;
    camera_inst = 1;

    show_message(" ", 1, 1, -1, -1, NULL, auto_generate_video_accept);
    message.display_fn = auto_generate_video_display_fn;

    if (autogeneratemenu) {
        menu_finish(autogeneratemenu);
    }
    autogeneratemenu = create_menu("Auto Generate Menu", 1, 1, 1, 0, 0, Null_fnc, Null_fnc, Null_fnc, Null_fnc,
            Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc,
            Null_fnc, Null_fnc, 0, 0, 0, 640, 0, 256, 0, 0, 0);

    autogeneratemenu->min_mvy = 0;
    autogeneratemenu->max_mvy = 0;
    autogeneratemenu->min_mvx = 0;
    autogeneratemenu->max_mvx = 0;

    get_message_position(&x, &y);
    addcell(autogeneratemenu, dec_objects, 1, 24, 12, x + message_tx + 40, y + message_ty + 25, (void *) 97, NULL, 4,
            Draw_Auto_Generate_Icons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(autogeneratemenu, inc_objects, 1, 24, 12, x + message_tx + message_tw - 64, y + message_ty + 25,
            (void *) 85, NULL, 4, Draw_Auto_Generate_Icons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(autogeneratemenu, dec_lights, 1, 24, 12, x + message_tx + 40, y + message_ty + 38, (void *) 97, NULL, 4,
            Draw_Auto_Generate_Icons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(autogeneratemenu, inc_lights, 1, 24, 12, x + message_tx + message_tw - 64, y + message_ty + 38,
            (void *) 85, NULL, 4, Draw_Auto_Generate_Icons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(autogeneratemenu, dec_effects, 1, 24, 12, x + message_tx + 40, y + message_ty + 51, (void *) 97, NULL, 4,
            Draw_Auto_Generate_Icons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(autogeneratemenu, inc_effects, 1, 24, 12, x + message_tx + message_tw - 64, y + message_ty + 51,
            (void *) 85, NULL, 4, Draw_Auto_Generate_Icons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(autogeneratemenu, dec_cameras, 1, 24, 12, x + message_tx + 40, y + message_ty + 64, (void *) 97, NULL, 4,
            Draw_Auto_Generate_Icons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(autogeneratemenu, inc_cameras, 1, 24, 12, x + message_tx + message_tw - 64, y + message_ty + 64,
            (void *) 85, NULL, 4, Draw_Auto_Generate_Icons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);

    gen_accel = 0;
    gen_factor = 0;
}

/*
================
init_file_list

Lists the video files of the four kinds
================
*/
void init_file_list(void)
{
    GenerateFileList("objects", &numobjects, objectnames);
    GenerateFileList("lights", &numlights, lightnames);
    GenerateFileList("effects", &numeffects, effectnames);
    GenerateFileList("cameras", &numcameras, cameranames);
}
