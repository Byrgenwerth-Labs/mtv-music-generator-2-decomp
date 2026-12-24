// jammode.c -- the jam mode: up to four players trigger riffs, samples and video effects with their pads, and record,
// play back, load and save what they played

#include "common.h"

char memfull = 0;
int curr_jam_rec_size = 0;
int menu_out = 0;
int bpm1 = 0;
int bpm2 = 0;
int last_beat = 0;
MENU *Jam_options_menu = NULL;
int jam_current_object = 0;
void *jam_current_data_ptr = NULL;
char Rec_Saved = 0;
JAM_HEADER jam_header;
JAM_REC_HEADER jam_rec_header;
char filename[8][100];
int curr_recording;
JAM_RECORD_SESSION *first_session[8];
int orig_timing;
POS controller_position[4];
int maxw;
JAM_PAD jam_pad[4];
JAM_RIFF jam_riff[128];
PADDATA jampaddata[8];
char options_used;
int options_topbottom;
int the_option;
int top_option;
int iconalpha;
float siny;
char record_mode;
int the_frame;
JAM_RECORD_SESSION *last_session[8];
JAM_RECORD_SESSION *recording_session[8];
JAM_RECORD_SESSION *playback_sess[8];
JAM_COMMS *jam_mem;
int frame_count;
char show_riff_lib[8];
int player;
int JAM_BPM;
char jam_message[5][2];
int jam_mess_type[5][2];

/*
================
Check_for_unused_samples

Deletes the loaded samples that no track uses and that are on no button of a pad.
================
*/
void Check_for_unused_samples(void)
{
    int i;
    int x;
    int y;
    int z;
    char used_as_sample;

    used_as_sample = 0;

    for (i = 1; i < 100; i++) {
        if (instrument[i].inst_nr != -1) {
            if (!SS_is_sample_used(i)) {
                used_as_sample = 0;
                for (x = 0; x < 4; x++) {
                    for (y = 0; y < 8; y++) {
                        for (z = 0; z < 8; z++) {
                            if (jam_pad[x].button[y].genre[z].riff.nr == i
                                    && jam_pad[x].button[y].genre[z].riff.item_id == 2) {
                                used_as_sample = 1;
                            }
                        }
                    }
                }

                if (used_as_sample == 0) {
                    SS_delete_sample(i);
                    instrument[i].inst_nr = -1;
                }
            }
        }
    }
}

/*
================
Stop_All_Buttons

Stops what every button of the four pads has assigned and takes the locks off. While recording, the stops are
recorded.
================
*/
void Stop_All_Buttons(void)
{
    int i;
    int y;
    int z;
    int add_to_recording;

    add_to_recording = 0;

    if (record_mode == 3) {
        add_to_recording = 1;
    }
    for (i = 0; i < 4; i++) {
        for (y = 0; y < 8; y++) {
            for (z = 0; z < 8; z++) {
                if (jam_pad[i].button[y].genre[z].riff.nr >= 0) {
                    if (jam_pad[i].button[y].genre[z].on == 1 || jam_pad[i].button[y].genre[z].locked == 1) {
                        play_riff(jam_pad[i].button[y].genre[z].riff.nr, jam_pad[i].button[y].genre[z].button_id, 0,
                                jam_pad[i].button[y].genre[z].riff.item_id, add_to_recording);
                    } else if (record_mode == 4 || record_mode == 3) {
                        play_riff(jam_pad[i].button[y].genre[z].riff.nr, jam_pad[i].button[y].genre[z].button_id, 0,
                                jam_pad[i].button[y].genre[z].riff.item_id, add_to_recording);
                    }
                    jam_pad[i].button[y].genre[z].locked = 0;
                    jam_pad[i].button[y].genre[z].locked_frame = 0;
                    jam_pad[i].button[y].genre[z].locked_strength = 0;
                    jam_pad[i].button[y].genre[z].on = 0;
                }
            }
        }
    }
}

/*
================
Draw_message

Draws the message box of a player, over the top menu (pos 1) or the bottom menu (pos 2), and closes it when the
player presses the stick button of that side.
================
*/
void Draw_message(int player_nr, int type, int pos)
{
    int x;
    int y;

    FontColour(&mainfont, 0, 0, 0);
    if (currSkin == 2) {
        FontColour(&mainfont, 128, 128, 128);
    }

    if (player_nr == 0 || player_nr == 2) {
        x = 0;
    } else {
        x = 320;
    }
    if (pos == 2) {
        x += jammenu.origw;
    }
    if (player_nr == 0 || player_nr == 1) {
        y = 0;
    } else {
        y = 200 - jammenu.origh;
    }
    SetScissor(x, y, x + jammenu.origw, y + jammenu.origh);
    TransTexturedSprite(&jammenu, x << 4, y << 4, jammenu.origw << 4, jammenu.origh << 4, 128, 128, 128, 0, 0,
            jammenu.origw << 4, jammenu.origh << 4, 152);

    if (type == 1) {
        FontBodge(&mainfont, Translate(391), x + 8, y + 5, x + jammenu.origw - 8, y + jammenu.origh - 5, 155, 1.0f, 0,
                12);
    } else {
        FontBodge(&mainfont, Translate(392), x + 8, y + 5, x + jammenu.origw - 8, y + jammenu.origh - 5, 155, 1.0f, 0,
                12);
    }

    RectPacketShaded((x + 6) << 4, (y + jammenu.origh - 20) << 4, (x + jammenu.origw - 6) << 4,
            (y + jammenu.origh - 5) << 4, 155, 0, 0, 0, 0, 0, 0, 47, 47);
    FontCentre(&mainfont, Translate(397), x + 5, x + jammenu.origw - 5, y + jammenu.origh - 20, 155, 1.0f, 0);

    if (pos == 1 && jam_pad[player_nr].pad->OFFJOYLb) {
        jam_message[player_nr][1] = '\0';
        jam_mess_type[player_nr][1] = -1;
        jam_pad[player_nr].pad->OFFJOYLb = 0;
    }
    if (pos == 2 && jam_pad[player_nr].pad->OFFJOYRb) {
        // BUG: [2] is past the end of [5][2]: what is written is [player_nr + 1][0] of jam_message
        // and of jam_mess_type
        jam_message[player_nr][2] = '\0';
        jam_mess_type[player_nr][2] = -1;
        jam_pad[player_nr].pad->OFFJOYRb = 0;
    }
    SetScissor(0, 0, 640, 200);
}

/*
================
Show_jam_message

Puts up a message for the side of the pad that has the button, and closes the menu there if it is out.
================
*/
void Show_jam_message(int player_nr, int button_nr, int type)
{
    switch (button_nr) {
    case 0:
    case 1:
    case 2:
    case 3:
        if (jam_pad[player_nr].menu_top_out) {
            Free_Library(jam_pad[player_nr].top_lib_idx);
            show_riff_lib[jam_pad[player_nr].top_lib_idx] = '\0';
            jam_pad[player_nr].pad->OFFPADL2 = 1;
            jam_pad[player_nr].top_menu_sliding = 1;
        }

        jam_message[player_nr][1] = 1;
        jam_mess_type[player_nr][1] = type;
        break;
    case 4:
    case 5:
    case 6:
    case 7:
        if (jam_pad[player_nr].menu_bot_out) {
            Free_Library(jam_pad[player_nr].bot_lib_idx);
            show_riff_lib[jam_pad[player_nr].bot_lib_idx] = '\0';
            // BUG: sets the button of the top menu; the bottom menu's is OFFPADR2
            jam_pad[player_nr].pad->OFFPADL2 = 1;
            jam_pad[player_nr].bot_menu_sliding = 1;
        }

        // BUG: [2] is past the end of [5][2]: what is written is [player_nr + 1][0] of jam_message
        // and of jam_mess_type
        jam_message[player_nr][2] = 1;
        jam_mess_type[player_nr][2] = type;
        break;
    }
}

/*
================
set_jam_bpm

The BPM entry of the options menu. Does nothing: draw_the_menu changes the value.
================
*/
void set_jam_bpm(MENU *menu)
{
}

/*
================
jam_change_object

Steps through the video objects, wrapping round, and asks for the new one to be loaded.
================
*/
void jam_change_object(int change_value)
{
    jam_current_object += change_value;
    if (jam_current_object < 0) {
        jam_current_object += numobjects;
    }
    if (jam_current_object >= numobjects) {
        jam_current_object -= numobjects;
    }

    AsyncAdd(3, 0, objectnames[jam_current_object]);
}

/*
================
video_event

Applies a button of a video genre to the picture: 4 objects, 5 colours, 6 effects, 7 wallpaper. firston is set on
the frame the button goes down.
================
*/
void video_event(int firston, int button_nr, int genre, int button_pressure)
{
    if (genre == 4) {
        switch (button_nr) {
        case 4:
            if (firston) {
                jam_change_object(1);
            }
            break;
        case 5:
            render_jam.alpha_all_obj = 127;
            if (button_pressure > 0) {
                render_jam.alpha_all_obj = 127 - button_pressure / 2;
            }
            break;
        case 6:
            if (firston) {
                render_jam.object_spu_var_used++;
            }
            break;
        case 7:
            if (firston) {
                render_jam.object_target_variable++;
            }
            break;
        case 0:
            if (firston) {
                jam_change_object(1);
            }
            break;
        case 1:
            render_jam.alpha_all_obj = 127;
            if (button_pressure > 0) {
                render_jam.alpha_all_obj = 127 - button_pressure / 2;
            }
            break;
        case 2:
            if (firston) {
                render_jam.object_spu_var_used++;
            }
            break;
        case 3:
            if (firston) {
                render_jam.object_target_variable++;
            }
            break;
        }
    }
    if (genre == 7) {
        switch (button_nr) {
        case 4:
            if (firston) {
                render_jam.wallpaper_nr++;
            }
            break;
        case 5:
            render_jam.wallpaper_alpha = 127;
            if (button_pressure > 0) {
                render_jam.wallpaper_alpha = 127 - button_pressure / 2;
            }
            break;
        case 6:
            if (firston) {
                render_jam.wallpaper_spu_var_used++;
            }
            break;
        case 7:
            if (firston) {
                render_jam.wall_target_variable++;
            }
            break;
        case 0:
            if (firston) {
                render_jam.wallpaper_nr++;
            }
            break;
        case 1:
            render_jam.wallpaper_alpha = 127;
            if (button_pressure > 0) {
                render_jam.wallpaper_alpha = 127 - button_pressure / 2;
            }
            break;
        case 2:
            if (firston) {
                render_jam.wallpaper_spu_var_used++;
            }
            break;
        case 3:
            if (firston) {
                render_jam.wall_target_variable++;
            }
            break;
        }
    }
    if (genre == 5) {
        switch (button_nr) {
        case 4:
            if (firston) {
                render_jam.colour_spu_var_used++;
            }
            break;
        case 5:
            if (firston) {
                render_jam.colour_cycle_nr++;
            }
            break;
        case 6:
            render_jam.path_speed = button_pressure;
            break;
        case 7:
            if (firston) {
                render_jam.colour_path++;
            }
            break;
        case 0:
            if (firston) {
                render_jam.colour_spu_var_used++;
            }
            break;
        case 1:
            if (firston) {
                render_jam.colour_cycle_nr++;
            }
            break;
        case 2:
            render_jam.path_speed = button_pressure;
            break;
        case 3:
            if (firston) {
                render_jam.colour_path++;
            }
            break;
        }
    }
    if (genre == 6) {
        switch (button_nr) {
        case 4:
            render_jam.feedback_on = button_pressure;
            break;
        case 5:
            render_jam.kalidescope = button_pressure;
            break;
        case 6:
            render_jam.feedback_enlarge = button_pressure;
            break;
        case 7:
            render_jam.pop_art = button_pressure;
            break;
        case 0:
            render_jam.feedback_on = button_pressure;
            break;
        case 1:
            render_jam.kalidescope = button_pressure;
            break;
        case 2:
            render_jam.feedback_enlarge = button_pressure;
            break;
        case 3:
            render_jam.pop_art = button_pressure;
            break;
        }
    }
    if (record_mode == 3) {
        // nothing under this test in the release
    }
}

/*
================
Get_Record_Save_Size

Returns the bytes Save_Recording needs, 0 if there is nothing to save.
================
*/
int Get_Record_Save_Size(void)
{
    JAM_RECORD_SESSION *sess;
    int size;
    int i;

    if (curr_recording <= 0) {
        return 0;
    }

    size = 0;
    for (i = 0; i < curr_recording; i++) {
        sess = first_session[i];
        while (sess) {
            size += sizeof(JAM_REC_HEADER);
            sess = sess->next_session;
        }
    }

    if (size == 0) {
        return 0;
    }

    size += sizeof(JAM_REC_HEADER);

    return size;
}

/*
================
Save_Recording

Writes the events of all tracks into a new buffer, one record each and an end record, and returns it.
================
*/
char *Save_Recording(void)
{
    JAM_REC_HEADER *jam_save;
    JAM_REC_HEADER *return_jam_save;
    JAM_RECORD_SESSION *sess;
    int i;

    jam_save = memalign(64, Get_Record_Save_Size());
    return_jam_save = jam_save;

    for (i = 0; i < curr_recording; i++) {
        sess = first_session[i];
        while (sess) {
            jam_save->nr_of_tracks = curr_recording;
            jam_save->this_track = i;
            memcpy(&jam_save->jam_rec, sess, sizeof(jam_save->jam_rec));

            jam_save++;
            sess = sess->next_session;
        }
    }

    jam_save->nr_of_tracks = 999;
    jam_save->this_track = 999;

    return (char *) return_jam_save;
}

/*
================
Load_Recording

Builds the tracks from the records Save_Recording wrote, giving each event the riff that is on its button now.
================
*/
void Load_Recording(JAM_REC_HEADER *info)
{
    JAM_RECORD_SESSION *sess;
    JAM_RECORD_SESSION *last_sess;
    int i;
    int x;
    int y;
    int z;

    curr_jam_rec_size = 0;
    curr_recording = info->nr_of_tracks;

    for (i = 0; i < curr_recording; i++) {
        sess = memalign(64, sizeof(*sess));
        if (!sess) {
            return;
        }
        curr_jam_rec_size += sizeof(*sess);

        first_session[i] = sess;
        last_session[i] = sess;
        memcpy(sess, &info->jam_rec, sizeof(*sess));

        // BUG: genres 4 to 7 have button_id 0, so events of button_id 0 take their riff_nr, which is -1
        for (x = 0; x < 4; x++) {
            for (y = 0; y < 8; y++) {
                for (z = 0; z < 8; z++) {
                    if (jam_pad[x].button[y].genre[z].button_id == sess->btn_id
                            && jam_pad[x].button[y].genre[z].riff.nr != sess->riff_nr) {
                        sess->riff_nr = jam_pad[x].button[y].genre[z].riff.nr;
                    }
                }
            }
        }

        sess->next_session = NULL;
        last_sess = sess;
        info++;

        while (i == info->this_track) {
            sess = memalign(64, sizeof(*sess));
            if (!sess) {
                return;
            }
            curr_jam_rec_size += sizeof(*sess);

            last_sess->next_session = sess;
            last_sess = sess;
            memcpy(sess, &info->jam_rec, sizeof(*sess));

            for (x = 0; x < 4; x++) {
                for (y = 0; y < 8; y++) {
                    for (z = 0; z < 8; z++) {
                        if (jam_pad[x].button[y].genre[z].button_id == sess->btn_id
                                && jam_pad[x].button[y].genre[z].riff.nr != sess->riff_nr) {
                            sess->riff_nr = jam_pad[x].button[y].genre[z].riff.nr;
                        }
                    }
                }
            }

            last_session[i] = sess;
            last_session[i]->next_session = NULL;
            info++;
        }
    }

    // the recording is limited to 1 MB
    if (curr_jam_rec_size + 3360 > 1048575U) {
        memfull = 1;
    }

    Rec_Saved = 1;
}

/*
================
Get_Template_Save_Size

Returns the bytes Save_Template takes: a record for every button and genre of the four pads, and one more.
================
*/
int Get_Template_Save_Size(void)
{
    int size;
    int i;
    int y;
    int z;

    size = 0;

    for (i = 0; i < 4; i++) {
        for (y = 0; y < 8; y++) {
            for (z = 0; z < 8; z++) {
                size += sizeof(JAM_HEADER);
            }
        }
    }
    size += sizeof(JAM_HEADER);

    return size;
}

/*
================
Save_Template

Writes what is on the buttons of the four pads into a new buffer and returns it.
================
*/
char *Save_Template(void)
{
    int i;
    int y;
    int z;
    int size = 0;
    JAM_HEADER *jam_header;
    JAM_HEADER *jam_header1;

    size = Get_Template_Save_Size();

    jam_header = memalign(64, size);
    memset(jam_header, 0, size);
    jam_header1 = jam_header;

    for (i = 0; i < 4; i++) {
        for (y = 0; y < 8; y++) {
            for (z = 0; z < 8; z++) {
                jam_header->nr_of_players = 4;
                memcpy(&jam_header->jam_riff, &jam_pad[i].button[y].genre[z].riff, sizeof(jam_header->jam_riff));
                jam_header++;
            }
        }
    }

    return (char *) jam_header1;
}

/*
================
Load_Template

Restarts the jam mode sound and loads the riffs and samples of a saved template onto the pads.
================
*/
void Load_Template(JAM_HEADER *info)
{
    int x;
    int i;
    int y;
    int z;
    JAM_HEADER jam_head;

    clear_recording();
    ASyncClose();
    SS_close_jam_mode();
    memset(jam_mem, 0, 1024);
    clear_all_data(1, 0);
    init_default_riffs();
    SS_open_jam_mode((int) jam_mem);
    AsyncInit(256, MyTempCallBack);

    LoadSaveProgress(10);

    for (x = 0; x < 4; x++) {
        for (y = 0; y < 8; y++) {
            for (z = 0; z < 8; z++) {
                jam_pad[x].button[y].genre[z].status = 0;
                jam_pad[x].button[y].genre[z].prev_status = 0;
            }
        }
    }

    LoadSaveProgress(20);

    for (i = 0; i < 4; i++) {
        for (y = 0; y < 8; y++) {
            for (z = 0; z < 8; z++) {
                memcpy(&jam_head, info, sizeof(jam_head));
                memcpy(&jam_pad[i].button[y].genre[z].riff, &jam_head.jam_riff,
                        sizeof(jam_pad[i].button[y].genre[z].riff));

                if (jam_pad[i].button[y].genre[z].riff.nr > 0) {
                    play_riff(0, jam_pad[i].button[y].genre[z].button_id, 0, 0, 0);

                    if (jam_pad[i].button[y].genre[z].riff.item_id == 1) {
                        jam_pad[i].button[y].genre[z].riff.nr =
                                SS_load_library_riff(jam_pad[i].button[y].genre[z].riff.riff_name, 2);
                    } else {
                        jam_pad[i].button[y].genre[z].riff.nr =
                                SS_load_sample(jam_pad[i].button[y].genre[z].riff.riff_name, 0, 1);
                    }

                    if (jam_pad[i].button[y].genre[z].riff.nr > 0) {
                        jam_pad[i].button[y].genre[z].status = 2;
                        jam_pad[i].button[y].genre[z].prev_status = jam_pad[i].button[y].genre[z].status;
                    } else {
                        // nothing under this test in the release
                    }
                }

                info++;
            }
        }

        LoadSaveProgress(i * 20 + 40);
    }
}

/*
================
set_btn_positions

Gives the screen place of button i on the pad picture of the current player: 0 to 3 are the left hand, 4 to 7 the
right.
================
*/
void set_btn_positions(int i, int *x, int *y)
{
    switch (i) {
    case 0:
        *x = controller_position[player].x + jam_positions.tt.x;
        *y = controller_position[player].y + jam_positions.tt.y;
        break;
    case 1:
        *x = controller_position[player].x + jam_positions.tb.x;
        *y = controller_position[player].y + jam_positions.tb.y;
        break;
    case 2:
        *x = controller_position[player].x + jam_positions.tl.x;
        *y = controller_position[player].y + jam_positions.tl.y;
        break;
    case 3:
        *x = controller_position[player].x + jam_positions.tr.x;
        *y = controller_position[player].y + jam_positions.tr.y;
        break;
    case 4:
        *x = controller_position[player].x + jam_positions.bt.x;
        *y = controller_position[player].y + jam_positions.bt.y;
        break;
    case 5:
        *x = controller_position[player].x + jam_positions.bb.x;
        *y = controller_position[player].y + jam_positions.bb.y;
        break;
    case 6:
        *x = controller_position[player].x + jam_positions.bl.x;
        *y = controller_position[player].y + jam_positions.bl.y;
        break;
    case 7:
        *x = controller_position[player].x + jam_positions.br.x;
        *y = controller_position[player].y + jam_positions.br.y;
        break;
    }
}

/*
================
create_jam_recording

Adds an event at the current frame to the track being recorded. Stops recording when memory is full.
================
*/
void create_jam_recording(int riff_nr, int btn_id, int strength, int item_id)
{
    JAM_RECORD_SESSION *jam_sess = NULL;
    JAM_RECORD_SESSION *newjam_sess = NULL;

    if (curr_recording < 0) {
        return;
    }
    if (curr_recording >= 8) {
        return;
    }
    // BUG: at the memory limit the block just taken is neither used nor freed
    if (!first_session[curr_recording]) {
        jam_sess = memalign(64, sizeof(*jam_sess));
        curr_jam_rec_size += sizeof(*jam_sess);
        if ((!jam_sess || curr_jam_rec_size + 3360 > 1048575U) && memfull == 0) {
            memfull = 1;

            end_recording();
            record_mode = 0;
            return;
        }

        memset(jam_sess, 0, sizeof(*jam_sess));
        jam_sess->item_id = item_id;
        jam_sess->riff_nr = riff_nr;
        jam_sess->btn_id = btn_id;
        jam_sess->strength = strength;
        jam_sess->timing = the_frame;

        first_session[curr_recording] = jam_sess;
        last_session[curr_recording] = jam_sess;
    } else {
        newjam_sess = memalign(64, sizeof(*newjam_sess));
        curr_jam_rec_size += sizeof(*newjam_sess);
        if ((!newjam_sess || curr_jam_rec_size + 3360 > 1048575U) && memfull == 0) {
            memfull = 1;

            end_recording();
            record_mode = 0;
            return;
        }

        memset(newjam_sess, 0, sizeof(*newjam_sess));
        newjam_sess->item_id = item_id;
        newjam_sess->riff_nr = riff_nr;
        newjam_sess->btn_id = btn_id;
        newjam_sess->strength = strength;
        newjam_sess->timing = the_frame;

        last_session[curr_recording]->next_session = newjam_sess;
        last_session[curr_recording] = newjam_sess;
    }
}

/*
================
play_riff

Writes the command of a button for the sound system: what to play and how loud, 0 to stop. Records it too if
add_to_recording is set.
================
*/
void play_riff(int riff_nr, int btn_id, int strength, int item_id, int add_to_recording)
{
    JAM_COMMS *jam;

    jam = &jam_mem[btn_id];
    jam->id_nr = riff_nr;
    jam->id_type = item_id;
    jam->volume_level = strength;

    if (record_mode == 3 && add_to_recording) {
        create_jam_recording(riff_nr, btn_id, strength, item_id);
    }
}

/*
================
draw_jam_btns

Draws the coloured lights of the four genres on the eight buttons of the current player's pad, and repeats the
locked riffs and video effects.
================
*/
void draw_jam_btns(void)
{
    int i;
    int e;
    int y;
    int x;
    int a;
    int r;
    int g;
    int b;
    int strength;
    static float siny;

    strength = (int) (sin(siny) * 16.0) + 112;
    siny += 0.35;

    for (i = 0; i < 8; i++) {
        set_btn_positions(i, &x, &y);

        for (e = 0; e < 4; e++) {
            a = 0;
            r = g = b = 0;

            if ((i < 4 && jam_pad[player].Lmusic_video == 1) || (i >= 4 && jam_pad[player].Rmusic_video == 1)) {
                if (jam_pad[player].button[i].genre[e].status == 2 && jam_pad[player].button[i].genre[e].locked > 0) {
                    play_riff(jam_pad[player].button[i].genre[e].riff.nr, jam_pad[player].button[i].genre[e].button_id,
                            jam_pad[player].button[i].genre[e].locked_strength,
                            jam_pad[player].button[i].genre[e].riff.item_id, 1);
                }

                if (e == 0) {
                    r = 255;
                    g = 0;
                    b = 0;
                } else if (e == 1) {
                    r = 0;
                    g = 0;
                    b = 255;
                } else if (e == 2) {
                    r = 0;
                    g = 255;
                    b = 0;
                } else if (e == 3) {
                    r = 255;
                    g = 255;
                    b = 0;
                }
                if (jam_pad[player].button[i].genre[e].locked > 0 && jam_pad[player].button[i].genre[e].status == 2) {
                    a = strength;
                } else if (jam_pad[player].button[i].genre[e].status == 2
                        && jam_pad[player].button[i].genre[e].on > 0) {
                    a = jam_pad[player].button[i].genre[e].curr_strength;
                } else if (jam_pad[player].button[i].genre[e].status == 2) {
                    a = 64;
                }
            } else if ((i < 4 && jam_pad[player].Lmusic_video == 2) || (i >= 4 && jam_pad[player].Rmusic_video == 2)) {
                if (jam_pad[player].button[i].genre[e + 4].on > 0 || jam_pad[player].button[i].genre[e + 4].locked
                        > 0) {
                    if (jam_pad[player].button[i].genre[e + 4].locked > 0) {
                        video_event(0, i, e + 4, jam_pad[player].button[i].genre[e + 4].locked_strength);
                    }
                    if (e + 4 == 4) {
                        r = 255;
                        g = 0;
                        b = 0;
                    } else if (e + 4 == 5) {
                        r = 0;
                        g = 0;
                        b = 255;
                    } else if (e + 4 == 6) {
                        r = 0;
                        g = 255;
                        b = 0;
                    } else if (e + 4 == 7) {
                        r = 255;
                        g = 255;
                        b = 0;
                    }
                    if (jam_pad[player].button[i].genre[e + 4].locked > 0) {
                        a = strength;
                    } else if (jam_pad[player].button[i].genre[e + 4].status != 2) {
                        a = 64;
                    } else {
                        a = jam_pad[player].button[i].genre[e + 4].curr_strength;
                    }
                }
            }

            if (r == 0 && g == 0 && b == 0) {
                continue;
            }

            switch (e) {
            case 0:
                TransTexturedSpriteAlpha(&jam1, (x - 1) << 4, y << 4, jam1.origw << 4, jam1.origh << 4, r, g, b, 0, 0,
                        jam1.origw << 4, jam1.origh << 4, 51, a);
                break;
            case 1:
                TransTexturedSpriteAlpha(&jam3, (x - 1) << 4, y << 4, jam3.origw << 4, jam3.origh << 4, r, g, b, 0, 0,
                        jam3.origw << 4, jam3.origh << 4, 51, a);
                break;
            case 2:
                TransTexturedSpriteAlpha(&jam4, (x - 1) << 4, y << 4, jam4.origw << 4, jam4.origh << 4, r, g, b, 0, 0,
                        jam4.origw << 4, jam4.origh << 4, 51, a);
                break;
            case 3:
                TransTexturedSpriteAlpha(&jam2, (x - 1) << 4, y << 4, jam2.origw << 4, jam2.origh << 4, r, g, b, 0, 0,
                        jam2.origw << 4, jam2.origh << 4, 51, a);
                break;
            }
        }
    }
}

/*
================
draw_record_icon

Draws the record picture with the number of the track in the middle of the screen.
================
*/
void draw_record_icon(void)
{
    AlphaSendToVRAM(&jamrec[curr_recording]);
    TransTexturedSpriteAlpha(&jamrec[curr_recording], ((640 - jamrec[curr_recording].origw) / 2) << 4,
            ((200 - jamrec[curr_recording].origh) / 2) << 4, jamrec[curr_recording].origw << 4,
            jamrec[curr_recording].origh << 4, 128, 128, 128, 0, 0, jamrec[curr_recording].origw << 4,
            jamrec[curr_recording].origh << 4, 200, 127);
    AlphaFreeVRAM(&jamrec[curr_recording]);
}

/*
================
draw_playback_icon

Draws the playback picture in the middle of the screen.
================
*/
void draw_playback_icon(void)
{
    AlphaSendToVRAM(&jamplay);
    TransTexturedSpriteAlpha(&jamplay, ((640 - jamplay.origw) / 2) << 4, ((200 - jamplay.origh) / 2) << 4,
            jamplay.origw << 4, jamplay.origh << 4, 128, 128, 128, 0, 0, jamplay.origw << 4, jamplay.origh << 4, 200,
            127);
    AlphaFreeVRAM(&jamplay);
}

/*
================
draw_the_menu

Draws one entry of a pad menu or the options menu, grey if it can't be used now. On the BPM entry the left stick
changes the tempo.
================
*/
void draw_the_menu(MENU *menu, CELL *cell)
{
    int y0;
    int y1;
    int x0;
    int x1;
    int nr_cells;
    int yoffset;
    int p;
    CELL *count_cells;
    char s[80];

    if (mem_pop == 1) {
        return;
    }
    nr_cells = 0;
    count_cells = menu->cell;
    while (count_cells) {
        nr_cells++;
        count_cells = count_cells->nextcell;
    }

    yoffset = (jammenu.origh - nr_cells * 12) / 2;

    if (player == 0 || player == 2) {
        x0 = 0;
    } else {
        x0 = 320;
    }
    if (!memcmp(menu->header, "BOTTOM", 6)) {
        x0 += 160;
    }
    if (player == 0 || player == 1) {
        y0 = 0;
    } else {
        y0 = 200 - jammenu.origh;
    }
    x1 = x0 + 160;
    y1 = y0 + 100;

    y0 += yoffset;
    y1 += yoffset;

    if (cell == menu->Present_cell) {
        RectPacketShaded((x0 + 6) << 4, (cell->y * 12 + y0 + menu->scroll_y) << 4, (x1 - 6) << 4,
                (cell->y * 12 + y0 + menu->scroll_y + 12) << 4, 53, 0, 0, 0, 0, 0, 0, 47, 47);
    }

    for (p = 0; p < 4; p++) {
        if (jam_pad[p].curr_top_menu == jam_pad[p].topmenu) {
            menu_out = 1;
        }
        if (jam_pad[p].curr_bottom_menu == jam_pad[p].botmenu) {
            menu_out = 1;
        }
    }

    if (cell->action == init_recording && memfull) {
        FontColour(&mainfont, 64, 64, 64);
    } else if ((cell->action == init_playback || cell->action == init_recording || cell->action == memory_card
            || cell->action == quit_jammin) && (que_finished == 0 || !ASyncIsEmpty())) {
        FontColour(&mainfont, 64, 64, 64);
    } else if (cell->action == init_recording && curr_recording >= 8) {
        FontColour(&mainfont, 64, 64, 64);
    } else if ((cell->action == init_playback || cell->action == ask_to_clear_recording
            || cell->action == ask_to_delete_last_recording) && curr_recording == 0) {
        FontColour(&mainfont, 64, 64, 64);
    } else if ((cell->action == init_recording || cell->action == init_playback) && menu_out) {
        FontColour(&mainfont, 64, 64, 64);
    } else {
        FontColour(&mainfont, 0, 0, 0);
        if (currSkin == 2) {
            FontColour(&mainfont, 128, 128, 128);
        }
    }
    strcpy(s, cell->dataptr1);
    if (cell->action == set_jam_bpm) {
        sprintf(s, "%s: %d", Translate(8), JAM_BPM);
    }
    FontCentre(&mainfont, s, x0, x1, cell->y * 12 + y0 + menu->scroll_y - 2, 54, 1.0f, 0);

    if (cell == menu->Present_cell && cell->action == set_jam_bpm) {
        if (jam_pad[player].pad->JOYLx > 200) {
            JAM_BPM++;
        }
        if (jam_pad[player].pad->JOYLx < 56) {
            JAM_BPM--;
        }
        if (JAM_BPM > 500) {
            JAM_BPM = 500;
        }
        if (JAM_BPM < 40) {
            JAM_BPM = 40;
        }
        SS_set_bpm(JAM_BPM);
    }
}

/*
================
draw_menu

Draws the background of the top menu (pos 1) or bottom menu (pos 2) of the current player, as far as it is out.
================
*/
void draw_menu(int pos)
{
    int x;
    int y;
    int l;

    if (pos == 1) {
        l = jam_pad[player].top_menu_w;
    } else {
        l = jam_pad[player].bot_menu_w;
    }
    if (player == 0 || player == 2) {
        x = 0;
    } else {
        x = 320;
    }
    if (pos == 2) {
        x += 160;
    }
    if (player == 0 || player == 1) {
        y = 0;
    } else {
        y = 200 - l;
    }
    SetScissor(x, y, x + jammenu.origw, y + l);

    TransTexturedSprite(&jammenu, x << 4, y << 4, jammenu.origw << 4, l << 4, 128, 128, 128, 0, 0, jammenu.origw << 4,
            l << 4, 52);
}

/*
================
draw_jam_pad

Draws the pad of the current player with its genre icons, beat lights and button lights, and runs its menus.
================
*/
void draw_jam_pad()
{
    int idx;
    int u0;
    int v0;
    int u1;
    int v1;
    int bpmr;
    int bpmg;
    int bpmb;

    u0 = 0;
    v0 = 0;
    u1 = jamcontrol.origw;
    v1 = jamcontrol.origh;
    TransTexturedSprite(&jamcontrol, controller_position[player].x << 4, controller_position[player].y << 4,
            jamcontrol.origw << 4, jamcontrol.origh << 4, 128, 128, 128, u0 << 4, v0 << 4, u1 << 4, v1 << 4, 50);

    switch (jam_pad[player].Lgenre) {
    case 1:
        idx = 43;
        break;
    case 2:
        idx = 75;
        break;
    case 0:
        idx = 89;
        break;
    case 3:
        idx = 106;
        break;
    case 4:
        idx = 105;
        break;
    case 5:
        idx = 104;
        break;
    case 6:
        idx = 103;
        break;
    case 7:
        idx = 102;
        break;
    default:
        idx = 46;
        break;
    }
    TexturedSpritePacket(FontTex, (controller_position[player].x + jam_positions.ticon.x) << 4,
            (controller_position[player].y + jam_positions.ticon.y) << 4, vitems[idx].w << 4, vitems[idx].h << 4, 128,
            128, 128, vitems[idx].x << 4, vitems[idx].y << 4, (vitems[idx].x + vitems[idx].w) << 4,
            (vitems[idx].y + vitems[idx].h) << 4, 52);

    switch (jam_pad[player].Rgenre) {
    case 1:
        idx = 43;
        break;
    case 2:
        idx = 75;
        break;
    case 0:
        idx = 89;
        break;
    case 3:
        idx = 106;
        break;
    case 4:
        idx = 105;
        break;
    case 5:
        idx = 104;
        break;
    case 6:
        idx = 103;
        break;
    case 7:
        idx = 102;
        break;
    default:
        idx = 46;
        break;
    }
    TexturedSpritePacket(FontTex, (controller_position[player].x + jam_positions.bicon.x) << 4,
            (controller_position[player].y + jam_positions.bicon.y) << 4, vitems[idx].w << 4, vitems[idx].h << 4, 128,
            128, 128, vitems[idx].x << 4, vitems[idx].y << 4, (vitems[idx].x + vitems[idx].w) << 4,
            (vitems[idx].y + vitems[idx].h) << 4, 51);

    bpmr = 0;
    bpmg = 222;
    bpmb = 222;
    if (currSkin == 5) {
        bpmr = 193;
        bpmg = 191;
        bpmb = 10;
    }
    TransTexturedSpriteAlpha(&jambpm, (controller_position[player].x + jam_positions.led1.x) << 4,
            (controller_position[player].y + jam_positions.led1.y) << 4, jambpm.origw << 4, jambpm.origh << 4,
            bpmr, bpmg, bpmb, 0, 0, jambpm.origw << 4,
            jambpm.origh << 4, 51, bpm1);
    TransTexturedSpriteAlpha(&jambpm, (controller_position[player].x + jam_positions.led2.x) << 4,
            (controller_position[player].y + jam_positions.led2.y) << 4, jambpm.origw << 4, jambpm.origh << 4,
            bpmr, bpmg, bpmb, 0, 0, jambpm.origw << 4,
            jambpm.origh << 4, 51, bpm2);

    draw_jam_btns();

    if (jam_pad[player].curr_top_menu && jam_message[player][1] == '\0') {
        draw_menu(1);
        if (show_riff_lib[jam_pad[player].top_lib_idx] == '\0') {
            process_menu(jam_pad[player].curr_top_menu, 0, jam_pad[player].pad);
        }
        SetScissor(0, 0, 640, 200);
    }
    if (jam_pad[player].curr_bottom_menu && jam_message[player][2] == '\0') {
        draw_menu(2);
        if (show_riff_lib[jam_pad[player].bot_lib_idx] == '\0') {
            process_menu(jam_pad[player].curr_bottom_menu, 0, jam_pad[player].pad);
        }
        SetScissor(0, 0, 640, 200);
    }
}

/*
================
end_recording

Stops all buttons and, if something was recorded, keeps the track.
================
*/
void end_recording(void)
{
    Stop_All_Buttons();
    if (record_mode == 3 && first_session[curr_recording]) {
        curr_recording++;
    }
    record_mode = 0;
}

/*
================
init_recording

Starts recording the next track from frame 0, with the earlier tracks playing along.
================
*/
void init_recording(MENU *menu)
{
    int i;

    if (que_finished == 0) {
        return;
    }
    if (menu_out) {
        return;
    }
    if (curr_recording >= 8) {
        return;
    }
    if (memfull == 1) {
        return;
    }
    Rec_Saved = 0;

    record_mode = 3;
    the_frame = 0;
    SS_reset_jam_timing();

    for (i = 0; i < curr_recording; i++) {
        playback_sess[i] = first_session[i];
    }

    if (options_topbottom == 1) {
        jam_pad[0].top_menu_sliding = 1;
    }
    if (options_topbottom == 2) {
        jam_pad[0].bot_menu_sliding = 1;
    }
}

/*
================
playback_jam

Plays the events of all tracks that fall on the current frame, and ends playback when none are left.
================
*/
void playback_jam(void)
{
    JAM_RECORD_SESSION *sess;
    int i;
    int anything_left;

    anything_left = 0;
    for (i = 0; i < curr_recording; i++) {
        if (mem_pop) {
            break;
        }
        sess = playback_sess[i];
        while (sess) {
            if (sess->timing > the_frame) {
                break;
            }
            if (sess->timing == the_frame) {
                play_riff(sess->riff_nr, sess->btn_id, sess->strength, sess->item_id, 0);
            }
            sess = sess->next_session;

            if (mem_pop) {
                record_mode = 0;
                Stop_All_Buttons();
                break;
            }
        }

        playback_sess[i] = sess;

        if (playback_sess[i]) {
            anything_left = 1;
        }
    }

    if (record_mode == 4 && anything_left == 0) {
        Stop_All_Buttons();
        record_mode = 0;
    }
}

/*
================
init_playback

Starts playing back the recorded tracks.
================
*/
void init_playback(MENU *menu)
{
    int i;

    if (que_finished == 0) {
        return;
    }
    if (menu_out) {
        return;
    }
    if (curr_recording == 0) {
        return;
    }

    Stop_All_Buttons();
    record_mode = 4;
    the_frame = 0;
    SS_reset_jam_timing();

    for (i = 0; i < curr_recording; i++) {
        playback_sess[i] = first_session[i];
    }

    if (options_topbottom == 1) {
        jam_pad[0].top_menu_sliding = 1;
    }
    if (options_topbottom == 2) {
        jam_pad[0].bot_menu_sliding = 1;
    }
}

/*
================
clear_recording

Frees all tracks.
================
*/
void clear_recording(void)
{
    JAM_RECORD_SESSION *this_session;
    JAM_RECORD_SESSION *free_session;
    int i;

    if (curr_recording == 0) {
        return;
    }

    Stop_All_Buttons();
    for (i = 0; i < 8; i++) {
        this_session = first_session[i];

        while (this_session) {
            free_session = this_session;
            this_session = this_session->next_session;
            free(free_session);
        }

        first_session[i] = NULL;
        last_session[i] = NULL;
        recording_session[i] = NULL;
        playback_sess[i] = NULL;
    }

    curr_recording = 0;
    record_mode = 0;
    curr_jam_rec_size = 0;
    memfull = 0;

    if (options_topbottom == 1) {
        jam_pad[0].top_menu_sliding = 1;
    }
    if (options_topbottom == 2) {
        jam_pad[0].bot_menu_sliding = 1;
    }
}

/*
================
ask_to_clear_recording

Asks before clearing all tracks.
================
*/
void ask_to_clear_recording(void)
{
    if (curr_recording > 0) {
        show_message(Translate(399), 1, 1, -1, -1, NULL, clear_recording);
    }
}

/*
================
delete_last_recording

Frees the last track.
================
*/
void delete_last_recording(void)
{
    JAM_RECORD_SESSION *this_session;
    JAM_RECORD_SESSION *free_session;

    if (curr_recording == 0) {
        return;
    }

    Stop_All_Buttons();
    curr_recording--;
    record_mode = 0;

    this_session = first_session[curr_recording];
    while (this_session) {
        free_session = this_session;
        this_session = this_session->next_session;
        free(free_session);
        curr_jam_rec_size -= sizeof(*free_session);
    }

    first_session[curr_recording] = NULL;
    last_session[curr_recording] = NULL;
    recording_session[curr_recording] = NULL;
    playback_sess[curr_recording] = NULL;
    memfull = 0;

    if (options_topbottom == 1) {
        jam_pad[0].top_menu_sliding = 1;
    }
    if (options_topbottom == 2) {
        jam_pad[0].bot_menu_sliding = 1;
    }
}

/*
================
ask_to_delete_last_recording

Asks before deleting the last track.
================
*/
void ask_to_delete_last_recording(void)
{
    if (curr_recording > 0) {
        show_message(Translate(400), 1, 1, -1, -1, NULL, delete_last_recording);
    }
}

/*
================
memory_card

Stops everything and opens the memory card screen.
================
*/
void memory_card(MENU *menu)
{
    if (que_finished == 0) {
        return;
    }
    record_mode = 0;
    Stop_All_Buttons();
    init_memcard();

    if (options_topbottom == 1) {
        jam_pad[0].top_menu_sliding = 1;
    }
    if (options_topbottom == 2) {
        jam_pad[0].bot_menu_sliding = 1;
    }
}

/*
================
Quit_Jam_mode

Leaves the jam mode for the main menu and frees what it used.
================
*/
void Quit_Jam_mode(void)
{
    int i;

    if (que_finished == 0) {
        return;
    }
    if (!ASyncIsEmpty()) {
        return;
    }
    BtnMenu->focus = 1;
    gamemode = menu_loop;

    clear_recording();

    ASyncClose();

    SS_close_jam_mode();

    free(jam_mem);

    for (i = 0; i < 8; i++) {
        if (show_riff_lib[i] == 1) {
            Free_Library(i);
        }
    }
    render_free_pos(0);
    render_jam.render_jam_on = 0;

    set_current_time_signature(orig_timing);

    for (i = 0; i < 4; i++) {
        menu_finish(jam_pad[i].topmenu);
        menu_finish(jam_pad[i].botmenu);
    }

    render_set_preview_window(main_positions.videopreview.x, main_positions.videopreview.y,
            main_positions.videopreview.w, main_positions.videopreview.h);

    clear_all_data(1, 1);
    init_default_riffs();
    curr_jam_rec_size = 0;
}

/*
================
quit_jammin

The quit entry of the options menu: asks first if there is a recording that is not saved.
================
*/
void quit_jammin(MENU *menu)
{
    if (que_finished == 0) {
        return;
    }
    if (!ASyncIsEmpty()) {
        return;
    }
    // BUG: with all 8 tracks recorded this reads first_session[8], past the end of the array
    if ((first_session[curr_recording] || curr_recording > 0) && Rec_Saved == 0) {
        show_message(Translate(401), 1, 1, -1, -1, NULL, Quit_Jam_mode);
        return;
    }

    Quit_Jam_mode();
}

/*
================
clear_button

Empties the button whose menu is open and unloads what was on it.
================
*/
void clear_button(MENU *menu)
{
    jam_pad[player].pad->OFFJOYLb = 0;
    jam_pad[player].pad->OFFJOYRb = 0;

    if (menu == jam_pad[player].curr_top_menu) {
        play_riff(0, jam_pad[player].button[jam_pad[player].button_nr_top].genre[jam_pad[player].Lgenre].button_id, 0,
                0, 0);

        AsyncAdd(4, jam_pad[player].button[jam_pad[player].button_nr_top].genre[jam_pad[player].Lgenre].button_id,
                "UNLOAD");

        jam_pad[player].pad->OFFPADL2 = 1;
        jam_pad[player].top_menu_sliding = 1;
        jam_pad[player].button[jam_pad[player].button_nr_top].genre[jam_pad[player].Lgenre].status = 0;
        jam_pad[player].button[jam_pad[player].button_nr_top].genre[jam_pad[player].Lgenre].prev_status = 0;

        jam_pad[player].button[jam_pad[player].button_nr_top].genre[jam_pad[player].Lgenre].riff.nr = -1;
        jam_pad[player].button[jam_pad[player].button_nr_top].genre[jam_pad[player].Lgenre].riff.genre = -1;
        jam_pad[player].button[jam_pad[player].button_nr_top].genre[jam_pad[player].Lgenre].riff.item_id = -1;
        memset(jam_pad[player].button[jam_pad[player].button_nr_top].genre[jam_pad[player].Lgenre].riff.riff_name, 0,
                sizeof(jam_pad[player].button[jam_pad[player].button_nr_top]
                .genre[jam_pad[player].Lgenre].riff.riff_name));
    } else if (menu == jam_pad[player].curr_bottom_menu) {
        play_riff(0, jam_pad[player].button[jam_pad[player].button_nr_bottom].genre[jam_pad[player].Rgenre].button_id,
                0, 0, 0);

        AsyncAdd(4, jam_pad[player].button[jam_pad[player].button_nr_bottom].genre[jam_pad[player].Rgenre].button_id,
                "UNLOAD");

        jam_pad[player].pad->OFFPADR2 = 1;
        jam_pad[player].bot_menu_sliding = 1;
        jam_pad[player].button[jam_pad[player].button_nr_bottom].genre[jam_pad[player].Rgenre].status = 0;
        jam_pad[player].button[jam_pad[player].button_nr_bottom].genre[jam_pad[player].Rgenre].prev_status = 0;

        jam_pad[player].button[jam_pad[player].button_nr_bottom].genre[jam_pad[player].Rgenre].riff.nr = -1;
        jam_pad[player].button[jam_pad[player].button_nr_bottom].genre[jam_pad[player].Rgenre].riff.genre = -1;
        jam_pad[player].button[jam_pad[player].button_nr_bottom].genre[jam_pad[player].Rgenre].riff.item_id = -1;
        memset(jam_pad[player].button[jam_pad[player].button_nr_bottom]
                .genre[jam_pad[player].Rgenre].riff.riff_name, 0,
                sizeof(jam_pad[player].button[jam_pad[player].button_nr_bottom]
                .genre[jam_pad[player].Rgenre].riff.riff_name));
    }
}

/*
================
init_riff_lib

Opens the riff library of the current genre in the menu it was chosen from.
================
*/
void init_riff_lib(MENU *menu)
{
    if (menu == jam_pad[player].curr_top_menu) {
        the_sample_type = jam_pad[player].Lgenre;
        show_riff_lib[jam_pad[player].top_lib_idx] = 1;
        Read_Library(jam_pad[player].top_lib_idx, jam_pad[player].Lgenre, &mainfont);
        jam_pad[player].item_type_top = 1;
    } else if (menu == jam_pad[player].curr_bottom_menu) {
        the_sample_type = jam_pad[player].Rgenre;
        show_riff_lib[jam_pad[player].bot_lib_idx] = 1;
        Read_Library(jam_pad[player].bot_lib_idx, jam_pad[player].Rgenre, &mainfont);
        jam_pad[player].item_type_bottom = 1;
    }
    jam_pad[player].pad->OFFJOYLb = 0;
    jam_pad[player].pad->OFFJOYRb = 0;
}

/*
================
init_sample_lib

Opens the sample library in the menu it was chosen from.
================
*/
void init_sample_lib(MENU *menu)
{
    if (menu == jam_pad[player].curr_top_menu) {
        the_sample_type = jam_pad[player].Lgenre;
        show_riff_lib[jam_pad[player].top_lib_idx] = 1;
        Read_Library(jam_pad[player].top_lib_idx, 999, &mainfont);
        jam_pad[player].item_type_top = 2;
    } else if (menu == jam_pad[player].curr_bottom_menu) {
        the_sample_type = jam_pad[player].Rgenre;
        show_riff_lib[jam_pad[player].bot_lib_idx] = 1;
        Read_Library(jam_pad[player].bot_lib_idx, 999, &mainfont);
        jam_pad[player].item_type_bottom = 2;
    }
    jam_pad[player].pad->OFFJOYLb = 0;
    jam_pad[player].pad->OFFJOYRb = 0;
}

/*
================
create_library_menu

Makes the menu of one side of a pad: riff library, sample library and clear.
================
*/
MENU *create_library_menu(char *position, char pos)
{
    MENU *JAM_PAD_MENU;

    JAM_PAD_MENU = create_menu(position, 1, 0, 1, 0, 0, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc,
            Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, 0, 0,
            0, 640, 0, 200, 0, 0, 0);

    JAM_PAD_MENU->min_mvy = 0;
    JAM_PAD_MENU->max_mvy = 0;
    JAM_PAD_MENU->min_mvx = 0;
    JAM_PAD_MENU->max_mvx = 0;

    addcell(JAM_PAD_MENU, init_riff_lib, 0, 120, 8, 10, 0, Translate(117), (void *) 1, 4, draw_the_menu, NULL, NULL,
            NULL, NULL, 128, 128, 128, 1, 0, pos, NULL);
    addcell(JAM_PAD_MENU, init_sample_lib, 0, 120, 8, 10, 1, Translate(118), (void *) 2, 4, draw_the_menu, NULL, NULL,
            NULL, NULL, 128, 128, 128, 1, 0, pos, NULL);
    addcell(JAM_PAD_MENU, clear_button, 0, 120, 8, 10, 2, Translate(398), (void *) 3, 4, draw_the_menu, NULL, NULL,
            NULL, NULL, 128, 128, 128, 1, 0, pos, NULL);

    return JAM_PAD_MENU;
}

/*
================
create_options_menu

Makes the options menu: tempo, record, play back, clear, delete the last track, memory card and quit.
================
*/
void create_options_menu(void)
{
    if (Jam_options_menu) {
        menu_finish(Jam_options_menu);
    }
    Jam_options_menu = create_menu("JAM OPTIONS", 1, 0, 1, 0, 0, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc,
            Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc,
            Null_fnc, 0, 0, 0, 640, 0, 200, 0, 0, 0);

    Jam_options_menu->min_mvy = 0;
    Jam_options_menu->max_mvy = 0;
    Jam_options_menu->min_mvx = 0;
    Jam_options_menu->max_mvx = 0;

    addcell(Jam_options_menu, set_jam_bpm, 0, 120, 8, 10, 0, Translate(108), (void *) 1, 4, draw_the_menu, NULL, NULL,
            NULL, NULL, 128, 128, 128, 1, 0, 1, NULL);
    addcell(Jam_options_menu, init_recording, 0, 120, 8, 10, 1, Translate(109), (void *) 2, 4, draw_the_menu, NULL,
            NULL, NULL, NULL, 128, 128, 128, 1, 0, 1, NULL);
    addcell(Jam_options_menu, init_playback, 0, 120, 8, 10, 2, Translate(93), (void *) 3, 4, draw_the_menu, NULL, NULL,
            NULL, NULL, 128, 128, 128, 1, 0, 1, NULL);
    addcell(Jam_options_menu, ask_to_clear_recording, 0, 120, 8, 10, 3, Translate(110), (void *) 4, 4, draw_the_menu,
            NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 1, NULL);
    addcell(Jam_options_menu, ask_to_delete_last_recording, 0, 120, 8, 10, 4, Translate(111), (void *) 5, 4,
            draw_the_menu, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 1, NULL);
    if (the_language == 1) {
        addcell(Jam_options_menu, memory_card, 0, 120, 8, 10, 5, "Charger/Sauver", (void *) 8, 4, draw_the_menu, NULL,
                NULL, NULL, NULL, 128, 128, 128, 1, 0, 1, NULL);
    } else {
        addcell(Jam_options_menu, memory_card, 0, 120, 8, 10, 5, Translate(404), (void *) 8, 4, draw_the_menu, NULL,
                NULL, NULL, NULL, 128, 128, 128, 1, 0, 1, NULL);
    }
    addcell(Jam_options_menu, quit_jammin, 0, 120, 8, 10, 6, Translate(116), (void *) 9, 4, draw_the_menu, NULL, NULL,
            NULL, NULL, 128, 128, 128, 1, 0, 1, NULL);
}

/*
================
check_riff_triggers

Plays, locks and stops what is on the eight buttons as the current player presses and releases them. With L1 or
R1 held, a button stays locked on.
================
*/
void check_riff_triggers(void)
{
    if (jam_pad[player].pad->OFFPADRdown) {
        jam_pad[player].button[5].genre[jam_pad[player].Rgenre].on = 0;
        if (jam_pad[player].Rmusic_video == 2) {
            video_event(0, 5, jam_pad[player].Rgenre, 0);
        } else if (jam_pad[player].button[5].genre[jam_pad[player].Rgenre].status == 2) {
            play_riff(jam_pad[player].button[5].genre[jam_pad[player].Rgenre].riff.nr,
                    jam_pad[player].button[5].genre[jam_pad[player].Rgenre].button_id, 0,
                    jam_pad[player].button[5].genre[jam_pad[player].Rgenre].riff.item_id, 1);
        }
    }
    if (jam_pad[player].pad->OFFPADRleft) {
        jam_pad[player].button[6].genre[jam_pad[player].Rgenre].on = 0;
        if (jam_pad[player].Rmusic_video == 2) {
            video_event(0, 6, jam_pad[player].Rgenre, 0);
        } else if (jam_pad[player].button[6].genre[jam_pad[player].Rgenre].status == 2) {
            play_riff(jam_pad[player].button[6].genre[jam_pad[player].Rgenre].riff.nr,
                    jam_pad[player].button[6].genre[jam_pad[player].Rgenre].button_id, 0,
                    jam_pad[player].button[6].genre[jam_pad[player].Rgenre].riff.item_id, 1);
        }
    }
    if (jam_pad[player].pad->OFFPADRup) {
        jam_pad[player].button[4].genre[jam_pad[player].Rgenre].on = 0;
        if (jam_pad[player].Rmusic_video == 2) {
            video_event(0, 4, jam_pad[player].Rgenre, 0);
        } else if (jam_pad[player].button[4].genre[jam_pad[player].Rgenre].status == 2) {
            play_riff(jam_pad[player].button[4].genre[jam_pad[player].Rgenre].riff.nr,
                    jam_pad[player].button[4].genre[jam_pad[player].Rgenre].button_id, 0,
                    jam_pad[player].button[4].genre[jam_pad[player].Rgenre].riff.item_id, 1);
        }
    }
    if (jam_pad[player].pad->OFFPADRright) {
        jam_pad[player].button[7].genre[jam_pad[player].Rgenre].on = 0;
        if (jam_pad[player].Rmusic_video == 2) {
            video_event(0, 7, jam_pad[player].Rgenre, 0);
        } else if (jam_pad[player].button[7].genre[jam_pad[player].Rgenre].status == 2) {
            play_riff(jam_pad[player].button[7].genre[jam_pad[player].Rgenre].riff.nr,
                    jam_pad[player].button[7].genre[jam_pad[player].Rgenre].button_id, 0,
                    jam_pad[player].button[7].genre[jam_pad[player].Rgenre].riff.item_id, 1);
        }
    }
    if (jam_pad[player].pad->OFFPADLup) {
        jam_pad[player].button[0].genre[jam_pad[player].Lgenre].on = 0;
        if (jam_pad[player].Lmusic_video == 2) {
            video_event(0, 0, jam_pad[player].Lgenre, 0);
        } else if (jam_pad[player].button[0].genre[jam_pad[player].Lgenre].status == 2) {
            play_riff(jam_pad[player].button[0].genre[jam_pad[player].Lgenre].riff.nr,
                    jam_pad[player].button[0].genre[jam_pad[player].Lgenre].button_id, 0,
                    jam_pad[player].button[0].genre[jam_pad[player].Lgenre].riff.item_id, 1);
        }
    }
    if (jam_pad[player].pad->OFFPADLdown) {
        jam_pad[player].button[1].genre[jam_pad[player].Lgenre].on = 0;
        if (jam_pad[player].Lmusic_video == 2) {
            video_event(0, 1, jam_pad[player].Lgenre, 0);
        } else if (jam_pad[player].button[1].genre[jam_pad[player].Lgenre].status == 2) {
            play_riff(jam_pad[player].button[1].genre[jam_pad[player].Lgenre].riff.nr,
                    jam_pad[player].button[1].genre[jam_pad[player].Lgenre].button_id, 0,
                    jam_pad[player].button[1].genre[jam_pad[player].Lgenre].riff.item_id, 1);
        }
    }
    if (jam_pad[player].pad->OFFPADLleft) {
        jam_pad[player].button[2].genre[jam_pad[player].Lgenre].on = 0;
        if (jam_pad[player].Lmusic_video == 2) {
            video_event(0, 2, jam_pad[player].Lgenre, 0);
        } else if (jam_pad[player].button[2].genre[jam_pad[player].Lgenre].status == 2) {
            play_riff(jam_pad[player].button[2].genre[jam_pad[player].Lgenre].riff.nr,
                    jam_pad[player].button[2].genre[jam_pad[player].Lgenre].button_id, 0,
                    jam_pad[player].button[2].genre[jam_pad[player].Lgenre].riff.item_id, 1);
        }
    }
    if (jam_pad[player].pad->OFFPADLright) {
        jam_pad[player].button[3].genre[jam_pad[player].Lgenre].on = 0;
        if (jam_pad[player].Lmusic_video == 2) {
            video_event(0, 3, jam_pad[player].Lgenre, 0);
        } else if (jam_pad[player].button[3].genre[jam_pad[player].Lgenre].status == 2) {
            play_riff(jam_pad[player].button[3].genre[jam_pad[player].Lgenre].riff.nr,
                    jam_pad[player].button[3].genre[jam_pad[player].Lgenre].button_id, 0,
                    jam_pad[player].button[3].genre[jam_pad[player].Lgenre].riff.item_id, 1);
        }
    }

    if (jam_pad[player].pad->ONPADRup) {
        jam_pad[player].button[4].genre[jam_pad[player].Rgenre].locked = 0;
        jam_pad[player].button[4].genre[jam_pad[player].Rgenre].locked_strength = 0;
    }
    if (jam_pad[player].pad->ONPADRdown) {
        jam_pad[player].button[5].genre[jam_pad[player].Rgenre].locked = 0;
        jam_pad[player].button[5].genre[jam_pad[player].Rgenre].locked_strength = 0;
    }
    if (jam_pad[player].pad->ONPADRleft) {
        jam_pad[player].button[6].genre[jam_pad[player].Rgenre].locked = 0;
        jam_pad[player].button[6].genre[jam_pad[player].Rgenre].locked_strength = 0;
    }
    if (jam_pad[player].pad->ONPADRright) {
        jam_pad[player].button[7].genre[jam_pad[player].Rgenre].locked = 0;
        jam_pad[player].button[7].genre[jam_pad[player].Rgenre].locked_strength = 0;
    }
    if (jam_pad[player].pad->ONPADLup) {
        jam_pad[player].button[0].genre[jam_pad[player].Lgenre].locked = 0;
        jam_pad[player].button[0].genre[jam_pad[player].Lgenre].locked_strength = 0;
    }
    if (jam_pad[player].pad->ONPADLdown) {
        jam_pad[player].button[1].genre[jam_pad[player].Lgenre].locked = 0;
        jam_pad[player].button[1].genre[jam_pad[player].Lgenre].locked_strength = 0;
    }
    if (jam_pad[player].pad->ONPADLleft) {
        jam_pad[player].button[2].genre[jam_pad[player].Lgenre].locked = 0;
        jam_pad[player].button[2].genre[jam_pad[player].Lgenre].locked_strength = 0;
    }
    if (jam_pad[player].pad->ONPADLright) {
        jam_pad[player].button[3].genre[jam_pad[player].Lgenre].locked = 0;
        jam_pad[player].button[3].genre[jam_pad[player].Lgenre].locked_strength = 0;
    }

    if (jam_pad[player].menu_bot_out == 0) {
        if (jam_pad[player].pad->PADRdown) {
            if (jam_pad[player].pad->PADR1) {
                jam_pad[player].button[5].genre[jam_pad[player].Rgenre].locked = 1;
                jam_pad[player].button[5].genre[jam_pad[player].Rgenre].locked_strength = jam_pad[player].pad->PADRdown;
            }
            if (jam_pad[player].Rmusic_video == 2) {
                jam_pad[player].button[5].genre[jam_pad[player].Rgenre].curr_strength = jam_pad[player].pad->PADRdown;
                video_event(jam_pad[player].pad->ONPADRdown, 5, jam_pad[player].Rgenre, jam_pad[player].pad->PADRdown);
            } else if (jam_pad[player].button[5].genre[jam_pad[player].Rgenre].status == 2) {
                jam_pad[player].button[5].genre[jam_pad[player].Rgenre].curr_strength = jam_pad[player].pad->PADRdown;
                play_riff(jam_pad[player].button[5].genre[jam_pad[player].Rgenre].riff.nr,
                        jam_pad[player].button[5].genre[jam_pad[player].Rgenre].button_id,
                        jam_pad[player].pad->PADRdown,
                        jam_pad[player].button[5].genre[jam_pad[player].Rgenre].riff.item_id, 1);
            }

            jam_pad[player].button[5].genre[jam_pad[player].Rgenre].on = 1;
        }

        if (jam_pad[player].pad->PADRleft) {
            if (jam_pad[player].pad->PADR1) {
                jam_pad[player].button[6].genre[jam_pad[player].Rgenre].locked = 1;
                jam_pad[player].button[6].genre[jam_pad[player].Rgenre].locked_strength = jam_pad[player].pad->PADRleft;
            }
            if (jam_pad[player].Rmusic_video == 2) {
                jam_pad[player].button[6].genre[jam_pad[player].Rgenre].curr_strength = jam_pad[player].pad->PADRleft;
                video_event(jam_pad[player].pad->ONPADRleft, 6, jam_pad[player].Rgenre, jam_pad[player].pad->PADRleft);
            } else if (jam_pad[player].button[6].genre[jam_pad[player].Rgenre].status == 2) {
                jam_pad[player].button[6].genre[jam_pad[player].Rgenre].curr_strength = jam_pad[player].pad->PADRleft;
                play_riff(jam_pad[player].button[6].genre[jam_pad[player].Rgenre].riff.nr,
                        jam_pad[player].button[6].genre[jam_pad[player].Rgenre].button_id,
                        jam_pad[player].pad->PADRleft,
                        jam_pad[player].button[6].genre[jam_pad[player].Rgenre].riff.item_id, 1);
            }

            jam_pad[player].button[6].genre[jam_pad[player].Rgenre].on = 1;
        }

        if (jam_pad[player].pad->PADRup) {
            if (jam_pad[player].pad->PADR1) {
                jam_pad[player].button[4].genre[jam_pad[player].Rgenre].locked = 1;
                jam_pad[player].button[4].genre[jam_pad[player].Rgenre].locked_strength = jam_pad[player].pad->PADRup;
            }
            if (jam_pad[player].Rmusic_video == 2) {
                jam_pad[player].button[4].genre[jam_pad[player].Rgenre].curr_strength = jam_pad[player].pad->PADRup;
                video_event(jam_pad[player].pad->ONPADRup, 4, jam_pad[player].Rgenre, jam_pad[player].pad->PADRup);
            } else if (jam_pad[player].button[4].genre[jam_pad[player].Rgenre].status == 2) {
                jam_pad[player].button[4].genre[jam_pad[player].Rgenre].curr_strength = jam_pad[player].pad->PADRup;
                play_riff(jam_pad[player].button[4].genre[jam_pad[player].Rgenre].riff.nr,
                        jam_pad[player].button[4].genre[jam_pad[player].Rgenre].button_id, jam_pad[player].pad->PADRup,
                        jam_pad[player].button[4].genre[jam_pad[player].Rgenre].riff.item_id, 1);
            }

            jam_pad[player].button[4].genre[jam_pad[player].Rgenre].on = 1;
        }

        if (jam_pad[player].pad->PADRright) {
            if (jam_pad[player].pad->PADR1) {
                jam_pad[player].button[7].genre[jam_pad[player].Rgenre].locked = 1;
                jam_pad[player].button[7].genre[jam_pad[player].Rgenre].locked_strength =
                        jam_pad[player].pad->PADRright;
            }
            if (jam_pad[player].Rmusic_video == 2) {
                jam_pad[player].button[7].genre[jam_pad[player].Rgenre].curr_strength = jam_pad[player].pad->PADRright;
                video_event(jam_pad[player].pad->ONPADRright, 7, jam_pad[player].Rgenre,
                        jam_pad[player].pad->PADRright);
            } else if (jam_pad[player].button[7].genre[jam_pad[player].Rgenre].status == 2) {
                jam_pad[player].button[7].genre[jam_pad[player].Rgenre].curr_strength = jam_pad[player].pad->PADRright;
                play_riff(jam_pad[player].button[7].genre[jam_pad[player].Rgenre].riff.nr,
                        jam_pad[player].button[7].genre[jam_pad[player].Rgenre].button_id,
                        jam_pad[player].pad->PADRright,
                        jam_pad[player].button[7].genre[jam_pad[player].Rgenre].riff.item_id, 1);
            }

            jam_pad[player].button[7].genre[jam_pad[player].Rgenre].on = 1;
        }
    }

    if (jam_pad[player].menu_top_out == 0) {
        if (jam_pad[player].pad->PADLup) {
            if (jam_pad[player].pad->PADL1) {
                jam_pad[player].button[0].genre[jam_pad[player].Lgenre].locked = 1;
                jam_pad[player].button[0].genre[jam_pad[player].Lgenre].locked_strength = jam_pad[player].pad->PADLup;
            }
            if (jam_pad[player].Lmusic_video == 2) {
                jam_pad[player].button[0].genre[jam_pad[player].Lgenre].curr_strength = jam_pad[player].pad->PADLup;
                video_event(jam_pad[player].pad->ONPADLup, 0, jam_pad[player].Lgenre, jam_pad[player].pad->PADLup);
            } else if (jam_pad[player].button[0].genre[jam_pad[player].Lgenre].status == 2) {
                jam_pad[player].button[0].genre[jam_pad[player].Lgenre].curr_strength = jam_pad[player].pad->PADLup;
                play_riff(jam_pad[player].button[0].genre[jam_pad[player].Lgenre].riff.nr,
                        jam_pad[player].button[0].genre[jam_pad[player].Lgenre].button_id, jam_pad[player].pad->PADLup,
                        jam_pad[player].button[0].genre[jam_pad[player].Lgenre].riff.item_id, 1);
            }

            jam_pad[player].button[0].genre[jam_pad[player].Lgenre].on = 1;
        }

        if (jam_pad[player].pad->PADLdown) {
            if (jam_pad[player].pad->PADL1) {
                jam_pad[player].button[1].genre[jam_pad[player].Lgenre].locked = 1;
                jam_pad[player].button[1].genre[jam_pad[player].Lgenre].locked_strength = jam_pad[player].pad->PADLdown;
            }
            if (jam_pad[player].Lmusic_video == 2) {
                jam_pad[player].button[1].genre[jam_pad[player].Lgenre].curr_strength = jam_pad[player].pad->PADLdown;
                video_event(jam_pad[player].pad->ONPADLdown, 1, jam_pad[player].Lgenre, jam_pad[player].pad->PADLdown);
            } else if (jam_pad[player].button[1].genre[jam_pad[player].Lgenre].status == 2) {
                jam_pad[player].button[1].genre[jam_pad[player].Lgenre].curr_strength = jam_pad[player].pad->PADLdown;
                play_riff(jam_pad[player].button[1].genre[jam_pad[player].Lgenre].riff.nr,
                        jam_pad[player].button[1].genre[jam_pad[player].Lgenre].button_id,
                        jam_pad[player].pad->PADLdown,
                        jam_pad[player].button[1].genre[jam_pad[player].Lgenre].riff.item_id, 1);
            }

            jam_pad[player].button[1].genre[jam_pad[player].Lgenre].on = 1;
        }

        if (jam_pad[player].pad->PADLleft) {
            if (jam_pad[player].pad->PADL1) {
                jam_pad[player].button[2].genre[jam_pad[player].Lgenre].locked = 1;
                jam_pad[player].button[2].genre[jam_pad[player].Lgenre].locked_strength = jam_pad[player].pad->PADLleft;
            }
            if (jam_pad[player].Lmusic_video == 2) {
                jam_pad[player].button[2].genre[jam_pad[player].Lgenre].curr_strength = jam_pad[player].pad->PADLleft;
                video_event(jam_pad[player].pad->ONPADLleft, 2, jam_pad[player].Lgenre, jam_pad[player].pad->PADLleft);
            } else if (jam_pad[player].button[2].genre[jam_pad[player].Lgenre].status == 2) {
                jam_pad[player].button[2].genre[jam_pad[player].Lgenre].curr_strength = jam_pad[player].pad->PADLleft;
                play_riff(jam_pad[player].button[2].genre[jam_pad[player].Lgenre].riff.nr,
                        jam_pad[player].button[2].genre[jam_pad[player].Lgenre].button_id,
                        jam_pad[player].pad->PADLleft,
                        jam_pad[player].button[2].genre[jam_pad[player].Lgenre].riff.item_id, 1);
            }

            jam_pad[player].button[2].genre[jam_pad[player].Lgenre].on = 1;
        }

        if (jam_pad[player].pad->PADLright) {
            if (jam_pad[player].pad->PADL1) {
                jam_pad[player].button[3].genre[jam_pad[player].Lgenre].locked = 1;
                jam_pad[player].button[3].genre[jam_pad[player].Lgenre].locked_strength =
                        jam_pad[player].pad->PADLright;
            }
            if (jam_pad[player].Lmusic_video == 2) {
                jam_pad[player].button[3].genre[jam_pad[player].Lgenre].curr_strength = jam_pad[player].pad->PADLright;
                video_event(jam_pad[player].pad->ONPADLright, 3, jam_pad[player].Lgenre,
                        jam_pad[player].pad->PADLright);
            } else if (jam_pad[player].button[3].genre[jam_pad[player].Lgenre].status == 2) {
                jam_pad[player].button[3].genre[jam_pad[player].Lgenre].curr_strength = jam_pad[player].pad->PADLright;
                play_riff(jam_pad[player].button[3].genre[jam_pad[player].Lgenre].riff.nr,
                        jam_pad[player].button[3].genre[jam_pad[player].Lgenre].button_id,
                        jam_pad[player].pad->PADLright,
                        jam_pad[player].button[3].genre[jam_pad[player].Lgenre].riff.item_id, 1);
            }

            jam_pad[player].button[3].genre[jam_pad[player].Lgenre].on = 1;
        }
    }
}

/*
================
check_menu_triggers

Opens, closes and scrolls the menus of the current player, and loads what is picked in a library. L2 or R2
released while one button of that side is held opens that button's menu; player 1 opens the options with select.
================
*/
void check_menu_triggers(void)
{
    int nr_but = 0;
    int mx;
    int my;
    int ml;
    CELL *cell;

    if (player == 0 && jam_pad[0].pad->OFFPADselect && jam_pad[0].menu_top_out == 0 && options_used == 0) {
        jam_pad[player].top_menu_sliding = 1;
        jam_pad[player].curr_top_menu = Jam_options_menu;
        options_used = 1;
        options_topbottom = 1;
        Jam_options_menu->Present_cell = Jam_options_menu->cell;
        Jam_options_menu->scroll_y = 0;

        cell = Jam_options_menu->cell;
        while (cell) {
            cell->action_btn = 1;
            cell = cell->nextcell;
        }
    }

    if (player == 0 && jam_pad[0].pad->OFFPADselect && jam_pad[0].menu_top_out == 1 && options_used == 1) {
        jam_pad[0].top_menu_sliding = 1;
    }

    if (jam_pad[player].pad->OFFPADL2) {
        nr_but = 0;

        if (jam_pad[player].pad->PADLup) {
            nr_but++;
            jam_pad[player].button_nr_top = 0;
            jam_pad[player].button[0].genre[jam_pad[player].Lgenre].locked = 0;
            if (jam_pad[player].button[0].genre[jam_pad[player].Lgenre].status == 2) {
                play_riff(jam_pad[player].button[0].genre[jam_pad[player].Lgenre].riff.nr,
                        jam_pad[player].button[0].genre[jam_pad[player].Lgenre].button_id, 0,
                        jam_pad[player].button[0].genre[jam_pad[player].Lgenre].riff.item_id, 1);
            }
        }
        if (jam_pad[player].pad->PADLdown) {
            nr_but++;
            jam_pad[player].button_nr_top = 1;
            jam_pad[player].button[1].genre[jam_pad[player].Lgenre].locked = 0;
            if (jam_pad[player].button[1].genre[jam_pad[player].Lgenre].status == 2) {
                play_riff(jam_pad[player].button[1].genre[jam_pad[player].Lgenre].riff.nr,
                        jam_pad[player].button[1].genre[jam_pad[player].Lgenre].button_id, 0,
                        jam_pad[player].button[1].genre[jam_pad[player].Lgenre].riff.item_id, 1);
            }
        }
        if (jam_pad[player].pad->PADLleft) {
            nr_but++;
            jam_pad[player].button_nr_top = 2;
            jam_pad[player].button[2].genre[jam_pad[player].Lgenre].locked = 0;
            if (jam_pad[player].button[2].genre[jam_pad[player].Lgenre].status == 2) {
                play_riff(jam_pad[player].button[2].genre[jam_pad[player].Lgenre].riff.nr,
                        jam_pad[player].button[2].genre[jam_pad[player].Lgenre].button_id, 0,
                        jam_pad[player].button[2].genre[jam_pad[player].Lgenre].riff.item_id, 1);
            }
        }
        if (jam_pad[player].pad->PADLright) {
            nr_but++;
            jam_pad[player].button_nr_top = 3;
            jam_pad[player].button[3].genre[jam_pad[player].Lgenre].locked = 0;
            if (jam_pad[player].button[3].genre[jam_pad[player].Lgenre].status == 2) {
                play_riff(jam_pad[player].button[3].genre[jam_pad[player].Lgenre].riff.nr,
                        jam_pad[player].button[3].genre[jam_pad[player].Lgenre].button_id, 0,
                        jam_pad[player].button[3].genre[jam_pad[player].Lgenre].riff.item_id, 1);
            }
        }

        if (jam_pad[player].menu_top_out == 1) {
            jam_pad[player].top_menu_sliding = 1;
        }

        if (nr_but == 1 && jam_pad[player].menu_top_out == 0 && jam_pad[player].Lmusic_video == 1) {
            jam_pad[player].top_menu_sliding = 1;
            jam_pad[player].curr_top_menu = jam_pad[player].topmenu;
            jam_pad[player].topmenu->Present_cell = jam_pad[player].topmenu->cell;
            jam_pad[player].button[jam_pad[player].button_nr_top].genre[jam_pad[player].Lgenre].prev_status =
                    jam_pad[player].button[jam_pad[player].button_nr_top].genre[jam_pad[player].Lgenre].status;
            jam_pad[player].button[jam_pad[player].button_nr_top].genre[jam_pad[player].Lgenre].status = 1;
        }
    }

    if (jam_pad[player].top_menu_sliding == 1) {
        if (jam_pad[player].menu_top_out == 1) {
            if (show_riff_lib[jam_pad[player].top_lib_idx] == 1) {
                Free_Library(jam_pad[player].top_lib_idx);
                show_riff_lib[jam_pad[player].top_lib_idx] = '\0';
            }
            jam_pad[player].top_menu_w -= 10;
        } else {
            jam_pad[player].top_menu_w += 10;
        }

        if (jam_pad[player].top_menu_w > maxw) {
            jam_pad[player].top_menu_sliding = 0;
            jam_pad[player].menu_top_out = 1;
            jam_pad[player].top_menu_w = maxw;
            end_recording();
        }

        if (jam_pad[player].top_menu_w < 0) {
            jam_pad[player].curr_top_menu = NULL;
            jam_pad[player].top_menu_sliding = 0;
            jam_pad[player].menu_top_out = 0;
            jam_pad[player].button[jam_pad[player].button_nr_top].genre[jam_pad[player].Lgenre].status =
                    jam_pad[player].button[jam_pad[player].button_nr_top].genre[jam_pad[player].Lgenre].prev_status;

            if (player == 0 && options_used == 1 && options_topbottom == 1) {
                options_used = 0;
            }
        }
    }

    if (jam_pad[player].curr_top_menu) {
        if (show_riff_lib[jam_pad[player].top_lib_idx] == 1) {
            ml = jam_pad[player].top_menu_w;
            if (player == 0 || player == 2) {
                mx = 0;
            } else {
                mx = 320;
            }
            if (player == 0 || player == 1) {
                my = 0;
            } else {
                my = 200 - ml;
            }
            if (process_library(jam_pad[player].top_lib_idx, jam_pad[player].pad, 1, mx + 6, my + 3,
                    mx + jammenu.origw - 6, my + jammenu.origh - 3, 1) == 1) {
                show_riff_lib[jam_pad[player].top_lib_idx] = '\0';
                jam_pad[player].pad->OFFPADL2 = 1;
                jam_pad[player].top_menu_sliding = 1;

                play_riff(0,
                        jam_pad[player].button[jam_pad[player].button_nr_top].genre[jam_pad[player].Lgenre].button_id,
                        0, 0, 0);

                AsyncAdd(4,
                        jam_pad[player].button[jam_pad[player].button_nr_top].genre[jam_pad[player].Lgenre].button_id,
                        "UNLOAD");

                AsyncAdd(jam_pad[player].item_type_top, (player << 24) | (jam_pad[player].button_nr_top << 16)
                        | jam_pad[player].Lgenre, filename[jam_pad[player].top_lib_idx]);
            }
        }
    }

    if (jam_pad[player].pad->OFFPADR2) {
        nr_but = 0;

        if (jam_pad[player].pad->PADRup) {
            nr_but++;
            jam_pad[player].button_nr_bottom = 4;
            jam_pad[player].button[4].genre[jam_pad[player].Rgenre].locked = 0;
            if (jam_pad[player].button[4].genre[jam_pad[player].Rgenre].status == 2) {
                play_riff(jam_pad[player].button[4].genre[jam_pad[player].Rgenre].riff.nr,
                        jam_pad[player].button[4].genre[jam_pad[player].Rgenre].button_id, 0,
                        jam_pad[player].button[4].genre[jam_pad[player].Rgenre].riff.item_id, 1);
            }
        }
        if (jam_pad[player].pad->PADRdown) {
            nr_but++;
            jam_pad[player].button_nr_bottom = 5;
            jam_pad[player].button[5].genre[jam_pad[player].Rgenre].locked = 0;
            if (jam_pad[player].button[5].genre[jam_pad[player].Rgenre].status == 2) {
                play_riff(jam_pad[player].button[5].genre[jam_pad[player].Rgenre].riff.nr,
                        jam_pad[player].button[5].genre[jam_pad[player].Rgenre].button_id, 0,
                        jam_pad[player].button[5].genre[jam_pad[player].Rgenre].riff.item_id, 1);
            }
        }
        if (jam_pad[player].pad->PADRleft) {
            nr_but++;
            jam_pad[player].button_nr_bottom = 6;
            jam_pad[player].button[6].genre[jam_pad[player].Rgenre].locked = 0;
            if (jam_pad[player].button[6].genre[jam_pad[player].Rgenre].status == 2) {
                play_riff(jam_pad[player].button[6].genre[jam_pad[player].Rgenre].riff.nr,
                        jam_pad[player].button[6].genre[jam_pad[player].Rgenre].button_id, 0,
                        jam_pad[player].button[6].genre[jam_pad[player].Rgenre].riff.item_id, 1);
            }
        }
        if (jam_pad[player].pad->PADRright) {
            nr_but++;
            jam_pad[player].button_nr_bottom = 7;
            jam_pad[player].button[7].genre[jam_pad[player].Rgenre].locked = 0;
            if (jam_pad[player].button[7].genre[jam_pad[player].Rgenre].status == 2) {
                play_riff(jam_pad[player].button[7].genre[jam_pad[player].Rgenre].riff.nr,
                        jam_pad[player].button[7].genre[jam_pad[player].Rgenre].button_id, 0,
                        jam_pad[player].button[7].genre[jam_pad[player].Rgenre].riff.item_id, 1);
            }
        }

        if (jam_pad[player].menu_bot_out == 1) {
            jam_pad[player].bot_menu_sliding = 1;
        }

        if (nr_but == 1 && jam_pad[player].menu_bot_out == 0 && jam_pad[player].Rmusic_video == 1) {
            jam_pad[player].bot_menu_sliding = 1;
            jam_pad[player].botmenu->Present_cell = jam_pad[player].botmenu->cell;
            jam_pad[player].curr_bottom_menu = jam_pad[player].botmenu;
            jam_pad[player].button[jam_pad[player].button_nr_bottom].genre[jam_pad[player].Rgenre].prev_status =
                    jam_pad[player].button[jam_pad[player].button_nr_bottom].genre[jam_pad[player].Rgenre].status;
            jam_pad[player].button[jam_pad[player].button_nr_bottom].genre[jam_pad[player].Rgenre].status = 1;
        }
    }

    if (jam_pad[player].bot_menu_sliding == 1) {
        if (jam_pad[player].menu_bot_out == 1) {
            if (show_riff_lib[jam_pad[player].bot_lib_idx] == 1) {
                Free_Library(jam_pad[player].bot_lib_idx);
                show_riff_lib[jam_pad[player].bot_lib_idx] = '\0';
            }
            jam_pad[player].bot_menu_w -= 10;
        } else {
            jam_pad[player].bot_menu_w += 10;
        }

        if (jam_pad[player].bot_menu_w > maxw) {
            jam_pad[player].bot_menu_sliding = 0;
            jam_pad[player].menu_bot_out = 1;
            jam_pad[player].bot_menu_w = maxw;
            end_recording();
        }

        if (jam_pad[player].bot_menu_w < 0) {
            jam_pad[player].curr_bottom_menu = NULL;
            jam_pad[player].bot_menu_sliding = 0;
            jam_pad[player].menu_bot_out = 0;
            jam_pad[player].button[jam_pad[player].button_nr_bottom].genre[jam_pad[player].Rgenre].status =
                    jam_pad[player].button[jam_pad[player].button_nr_bottom].genre[jam_pad[player].Rgenre].prev_status;

            if (player == 0 && options_used == 1 && options_topbottom == 2) {
                options_used = 0;
            }
        }
    }

    if (jam_pad[player].curr_bottom_menu) {
        if (show_riff_lib[jam_pad[player].bot_lib_idx] == 1) {
            ml = jam_pad[player].bot_menu_w;
            if (player == 0 || player == 2) {
                mx = 0;
            } else {
                mx = 320;
            }
            mx += 160;
            if (player == 0 || player == 1) {
                my = 0;
            } else {
                my = 200 - ml;
            }
            if (process_library(jam_pad[player].bot_lib_idx, jam_pad[player].pad, 0, mx + 6, my + 3,
                    mx + jammenu.origw - 6, my + jammenu.origh - 3, 1) == 1) {
                show_riff_lib[jam_pad[player].bot_lib_idx] = '\0';
                jam_pad[player].pad->OFFPADR2 = 1;
                jam_pad[player].bot_menu_sliding = 1;

                play_riff(0,
                        jam_pad[player].button[jam_pad[player].button_nr_bottom]
                        .genre[jam_pad[player].Rgenre].button_id, 0, 0, 0);

                AsyncAdd(4,
                        jam_pad[player].button[jam_pad[player].button_nr_bottom]
                        .genre[jam_pad[player].Rgenre].button_id, "UNLOAD");

                AsyncAdd(jam_pad[player].item_type_bottom, (player << 24) | (jam_pad[player].button_nr_bottom << 16)
                        | jam_pad[player].Rgenre, filename[jam_pad[player].bot_lib_idx]);
            }
        }
    }

    if (jam_pad[player].menu_top_out) {
        if (jam_pad[player].pad->JOYLy > 70 && jam_pad[player].pad->JOYLy < 160) {
            jam_pad[player].LASTONJLD = 0;
            jam_pad[player].LASTONJLU = 0;
            jam_pad[player].ONJLD = 0;
            jam_pad[player].ONJLU = 0;
        }

        if (jam_pad[player].LASTONJLD && frame_count % 5 == 0) {
            if (player == 0 && options_used == 1 && options_topbottom == 1) {
                if (Jam_options_menu->Present_cell->nextcell) {
                    Jam_options_menu->Present_cell = Jam_options_menu->Present_cell->nextcell;
                } else {
                    Jam_options_menu->Present_cell = Jam_options_menu->cell;
                }
            } else if (jam_pad[player].topmenu->Present_cell->nextcell) {
                jam_pad[player].topmenu->Present_cell = jam_pad[player].topmenu->Present_cell->nextcell;
            } else {
                jam_pad[player].topmenu->Present_cell = jam_pad[player].topmenu->cell;
            }
        }
        if (jam_pad[player].LASTONJLU && frame_count % 5 == 0) {
            if (player == 0 && options_used == 1 && options_topbottom == 1) {
                if (Jam_options_menu->Present_cell->prevcell) {
                    Jam_options_menu->Present_cell = Jam_options_menu->Present_cell->prevcell;
                } else {
                    Jam_options_menu->Present_cell = Jam_options_menu->last_cell;
                }
            } else if (jam_pad[player].topmenu->Present_cell->prevcell) {
                jam_pad[player].topmenu->Present_cell = jam_pad[player].topmenu->Present_cell->prevcell;
            } else {
                jam_pad[player].topmenu->Present_cell = jam_pad[player].topmenu->last_cell;
            }
        }
    }

    if (jam_pad[player].menu_bot_out) {
        if (jam_pad[player].pad->JOYRy > 70 && jam_pad[player].pad->JOYRy < 160) {
            jam_pad[player].LASTONJRU = 0;
            jam_pad[player].LASTONJRD = 0;
            jam_pad[player].ONJRD = 0;
            jam_pad[player].ONJRU = 0;
        }

        if (jam_pad[player].LASTONJRD && frame_count % 5 == 0) {
            if (player == 0 && options_used == 1 && options_topbottom == 2) {
                if (Jam_options_menu->Present_cell->nextcell) {
                    Jam_options_menu->Present_cell = Jam_options_menu->Present_cell->nextcell;
                } else {
                    Jam_options_menu->Present_cell = Jam_options_menu->cell;
                }
            } else if (jam_pad[player].botmenu->Present_cell->nextcell) {
                jam_pad[player].botmenu->Present_cell = jam_pad[player].botmenu->Present_cell->nextcell;
            } else {
                jam_pad[player].botmenu->Present_cell = jam_pad[player].botmenu->cell;
            }
        }
        if (jam_pad[player].LASTONJRU && frame_count % 5 == 0) {
            if (player == 0 && options_used == 1 && options_topbottom == 2) {
                if (Jam_options_menu->Present_cell->prevcell) {
                    Jam_options_menu->Present_cell = Jam_options_menu->Present_cell->prevcell;
                } else {
                    Jam_options_menu->Present_cell = Jam_options_menu->last_cell;
                }
            } else if (jam_pad[player].botmenu->Present_cell->prevcell) {
                jam_pad[player].botmenu->Present_cell = jam_pad[player].botmenu->Present_cell->prevcell;
            } else {
                jam_pad[player].botmenu->Present_cell = jam_pad[player].botmenu->last_cell;
            }
        }
    }
}

/*
================
check_genre_triggers

Changes the genre of each hand with its stick, and switches it between music and video with the stick button.
================
*/
void check_genre_triggers(void)
{
    if (jam_pad[player].pad->OFFJOYLb && jam_pad[player].menu_top_out == 0 && jam_message[player][1] == '\0') {
        if (jam_pad[player].Lmusic_video == 1) {
            if (jam_pad[player].button[0].genre[jam_pad[player].Lgenre].on
                    && jam_pad[player].button[0].genre[jam_pad[player].Lgenre].locked == 0) {
                jam_pad[player].button[0].genre[jam_pad[player].Lgenre].on = 0;
                play_riff(jam_pad[player].button[0].genre[jam_pad[player].Lgenre].riff.nr,
                        jam_pad[player].button[0].genre[jam_pad[player].Lgenre].button_id, 0,
                        jam_pad[player].button[0].genre[jam_pad[player].Lgenre].riff.item_id, 1);
            }
            if (jam_pad[player].button[1].genre[jam_pad[player].Lgenre].on
                    && jam_pad[player].button[1].genre[jam_pad[player].Lgenre].locked == 0) {
                jam_pad[player].button[1].genre[jam_pad[player].Lgenre].on = 0;
                play_riff(jam_pad[player].button[1].genre[jam_pad[player].Lgenre].riff.nr,
                        jam_pad[player].button[1].genre[jam_pad[player].Lgenre].button_id, 0,
                        jam_pad[player].button[1].genre[jam_pad[player].Lgenre].riff.item_id, 1);
            }
            if (jam_pad[player].button[2].genre[jam_pad[player].Lgenre].on
                    && jam_pad[player].button[2].genre[jam_pad[player].Lgenre].locked == 0) {
                jam_pad[player].button[2].genre[jam_pad[player].Lgenre].on = 0;
                play_riff(jam_pad[player].button[2].genre[jam_pad[player].Lgenre].riff.nr,
                        jam_pad[player].button[2].genre[jam_pad[player].Lgenre].button_id, 0,
                        jam_pad[player].button[2].genre[jam_pad[player].Lgenre].riff.item_id, 1);
            }
            if (jam_pad[player].button[3].genre[jam_pad[player].Lgenre].on
                    && jam_pad[player].button[3].genre[jam_pad[player].Lgenre].locked == 0) {
                jam_pad[player].button[3].genre[jam_pad[player].Lgenre].on = 0;
                play_riff(jam_pad[player].button[3].genre[jam_pad[player].Lgenre].riff.nr,
                        jam_pad[player].button[3].genre[jam_pad[player].Lgenre].button_id, 0,
                        jam_pad[player].button[3].genre[jam_pad[player].Lgenre].riff.item_id, 1);
            }

            jam_pad[player].Lmusic_video = 2;
            jam_pad[player].LMgenre = jam_pad[player].Lgenre;
            jam_pad[player].Lgenre = jam_pad[player].LVgenre;
        } else {
            if (jam_pad[player].button[0].genre[jam_pad[player].Lgenre].on
                    && jam_pad[player].button[0].genre[jam_pad[player].Lgenre].locked == 0) {
                jam_pad[player].button[0].genre[jam_pad[player].Lgenre].on = 0;
            }
            if (jam_pad[player].button[1].genre[jam_pad[player].Lgenre].on
                    && jam_pad[player].button[1].genre[jam_pad[player].Lgenre].locked == 0) {
                jam_pad[player].button[1].genre[jam_pad[player].Lgenre].on = 0;
            }
            if (jam_pad[player].button[2].genre[jam_pad[player].Lgenre].on
                    && jam_pad[player].button[2].genre[jam_pad[player].Lgenre].locked == 0) {
                jam_pad[player].button[2].genre[jam_pad[player].Lgenre].on = 0;
            }
            if (jam_pad[player].button[3].genre[jam_pad[player].Lgenre].on
                    && jam_pad[player].button[3].genre[jam_pad[player].Lgenre].locked == 0) {
                jam_pad[player].button[3].genre[jam_pad[player].Lgenre].on = 0;
            }
            jam_pad[player].Lmusic_video = 1;
            jam_pad[player].LVgenre = jam_pad[player].Lgenre;
            jam_pad[player].Lgenre = jam_pad[player].LMgenre;
        }
    }

    if (jam_pad[player].pad->OFFJOYRb && jam_pad[player].menu_bot_out == 0 && jam_message[player][2] == '\0') {
        if (jam_pad[player].Rmusic_video == 1) {
            if (jam_pad[player].button[5].genre[jam_pad[player].Rgenre].on
                    && jam_pad[player].button[5].genre[jam_pad[player].Rgenre].locked == 0) {
                jam_pad[player].button[5].genre[jam_pad[player].Rgenre].on = 0;
                play_riff(jam_pad[player].button[5].genre[jam_pad[player].Rgenre].riff.nr,
                        jam_pad[player].button[5].genre[jam_pad[player].Rgenre].button_id, 0,
                        jam_pad[player].button[5].genre[jam_pad[player].Rgenre].riff.item_id, 1);
            }

            if (jam_pad[player].button[7].genre[jam_pad[player].Rgenre].locked == 0
                    && jam_pad[player].button[7].genre[jam_pad[player].Rgenre].on) {
                jam_pad[player].button[7].genre[jam_pad[player].Rgenre].on = 0;
                play_riff(jam_pad[player].button[7].genre[jam_pad[player].Rgenre].riff.nr,
                        jam_pad[player].button[7].genre[jam_pad[player].Rgenre].button_id, 0,
                        jam_pad[player].button[7].genre[jam_pad[player].Rgenre].riff.item_id, 1);
            }

            if (jam_pad[player].button[4].genre[jam_pad[player].Rgenre].locked == 0
                    && jam_pad[player].button[4].genre[jam_pad[player].Rgenre].on) {
                jam_pad[player].button[4].genre[jam_pad[player].Rgenre].on = 0;
                play_riff(jam_pad[player].button[4].genre[jam_pad[player].Rgenre].riff.nr,
                        jam_pad[player].button[4].genre[jam_pad[player].Rgenre].button_id, 0,
                        jam_pad[player].button[4].genre[jam_pad[player].Rgenre].riff.item_id, 1);
            }

            if (jam_pad[player].button[6].genre[jam_pad[player].Rgenre].locked == 0
                    && jam_pad[player].button[6].genre[jam_pad[player].Rgenre].on) {
                jam_pad[player].button[6].genre[jam_pad[player].Rgenre].on = 0;
                play_riff(jam_pad[player].button[6].genre[jam_pad[player].Rgenre].riff.nr,
                        jam_pad[player].button[6].genre[jam_pad[player].Rgenre].button_id, 0,
                        jam_pad[player].button[6].genre[jam_pad[player].Rgenre].riff.item_id, 1);
            }
            jam_pad[player].Rmusic_video = 2;
            jam_pad[player].RMgenre = jam_pad[player].Rgenre;
            jam_pad[player].Rgenre = jam_pad[player].RVgenre;
        } else {
            if (jam_pad[player].button[5].genre[jam_pad[player].Rgenre].on
                    && jam_pad[player].button[5].genre[jam_pad[player].Rgenre].locked == 0) {
                jam_pad[player].button[5].genre[jam_pad[player].Rgenre].on = 0;
            }

            if (jam_pad[player].button[7].genre[jam_pad[player].Rgenre].locked == 0
                    && jam_pad[player].button[7].genre[jam_pad[player].Rgenre].on) {
                jam_pad[player].button[7].genre[jam_pad[player].Rgenre].on = 0;
            }

            if (jam_pad[player].button[4].genre[jam_pad[player].Rgenre].locked == 0
                    && jam_pad[player].button[4].genre[jam_pad[player].Rgenre].on) {
                jam_pad[player].button[4].genre[jam_pad[player].Rgenre].on = 0;
            }

            if (jam_pad[player].button[6].genre[jam_pad[player].Rgenre].locked == 0
                    && jam_pad[player].button[6].genre[jam_pad[player].Rgenre].on) {
                jam_pad[player].button[6].genre[jam_pad[player].Rgenre].on = 0;
            }
            jam_pad[player].Rmusic_video = 1;
            jam_pad[player].RVgenre = jam_pad[player].Rgenre;
            jam_pad[player].Rgenre = jam_pad[player].RMgenre;
        }
    }

    if (jam_pad[player].pad->JOYRx > 200 || jam_pad[player].pad->JOYRx < 56 || jam_pad[player].pad->JOYRy > 200
            || jam_pad[player].pad->JOYRy < 56) {
        if (jam_pad[player].menu_bot_out == 0) {
            jam_pad[player].button[5].genre[jam_pad[player].Rgenre].on = 0;
            if (jam_pad[player].button[5].genre[jam_pad[player].Rgenre].status == 2
                    && jam_pad[player].button[5].genre[jam_pad[player].Rgenre].locked == 0) {
                play_riff(jam_pad[player].button[5].genre[jam_pad[player].Rgenre].riff.nr,
                        jam_pad[player].button[5].genre[jam_pad[player].Rgenre].button_id, 0,
                        jam_pad[player].button[5].genre[jam_pad[player].Rgenre].riff.item_id, 1);
            }
            jam_pad[player].button[6].genre[jam_pad[player].Rgenre].on = 0;
            if (jam_pad[player].button[6].genre[jam_pad[player].Rgenre].status == 2
                    && jam_pad[player].button[6].genre[jam_pad[player].Rgenre].locked == 0) {
                play_riff(jam_pad[player].button[6].genre[jam_pad[player].Rgenre].riff.nr,
                        jam_pad[player].button[6].genre[jam_pad[player].Rgenre].button_id, 0,
                        jam_pad[player].button[6].genre[jam_pad[player].Rgenre].riff.item_id, 1);
            }
            jam_pad[player].button[4].genre[jam_pad[player].Rgenre].on = 0;
            if (jam_pad[player].button[4].genre[jam_pad[player].Rgenre].status == 2
                    && jam_pad[player].button[4].genre[jam_pad[player].Rgenre].locked == 0) {
                play_riff(jam_pad[player].button[4].genre[jam_pad[player].Rgenre].riff.nr,
                        jam_pad[player].button[4].genre[jam_pad[player].Rgenre].button_id, 0,
                        jam_pad[player].button[4].genre[jam_pad[player].Rgenre].riff.item_id, 1);
            }
            jam_pad[player].button[7].genre[jam_pad[player].Rgenre].on = 0;
            if (jam_pad[player].button[7].genre[jam_pad[player].Rgenre].status == 2
                    && jam_pad[player].button[7].genre[jam_pad[player].Rgenre].locked == 0) {
                play_riff(jam_pad[player].button[7].genre[jam_pad[player].Rgenre].riff.nr,
                        jam_pad[player].button[7].genre[jam_pad[player].Rgenre].button_id, 0,
                        jam_pad[player].button[7].genre[jam_pad[player].Rgenre].riff.item_id, 1);
            }
        }
    }
    if (jam_pad[player].pad->JOYRx > 200 && jam_pad[player].menu_bot_out == 0) {
        if (jam_pad[player].Rmusic_video == 1) {
            jam_pad[player].Rgenre = 3;
        }
        if (jam_pad[player].Rmusic_video == 2) {
            jam_pad[player].Rgenre = 7;
        }
    }
    if (jam_pad[player].pad->JOYRx < 56 && jam_pad[player].menu_bot_out == 0) {
        if (jam_pad[player].Rmusic_video == 1) {
            jam_pad[player].Rgenre = 2;
        }
        if (jam_pad[player].Rmusic_video == 2) {
            jam_pad[player].Rgenre = 6;
        }
    }
    if (jam_pad[player].pad->JOYRy > 200) {
        if (jam_pad[player].ONJRD == 0) {
            jam_pad[player].ONJRD = 1;
            jam_pad[player].LASTONJRD = jam_pad[player].ONJRD;
        }
        if (jam_pad[player].menu_bot_out == 0) {
            if (jam_pad[player].Rmusic_video == 1) {
                jam_pad[player].Rgenre = 1;
            }
            if (jam_pad[player].Rmusic_video == 2) {
                jam_pad[player].Rgenre = 5;
            }
        }
    }
    if (jam_pad[player].pad->JOYRy < 56) {
        if (jam_pad[player].ONJRU == 0) {
            jam_pad[player].ONJRU = 1;
            jam_pad[player].LASTONJRU = jam_pad[player].ONJRU;
        }
        if (jam_pad[player].menu_bot_out == 0) {
            if (jam_pad[player].Rmusic_video == 1) {
                jam_pad[player].Rgenre = 0;
            }
            if (jam_pad[player].Rmusic_video == 2) {
                jam_pad[player].Rgenre = 4;
            }
        }
    }

    if (jam_pad[player].pad->JOYLx > 200 || jam_pad[player].pad->JOYLx < 56 || jam_pad[player].pad->JOYLy > 200
            || jam_pad[player].pad->JOYLy < 56) {
        if (jam_pad[player].menu_top_out == 0) {
            jam_pad[player].button[0].genre[jam_pad[player].Lgenre].on = 0;
            if (jam_pad[player].button[0].genre[jam_pad[player].Lgenre].status == 2
                    && jam_pad[player].button[0].genre[jam_pad[player].Lgenre].locked == 0) {
                play_riff(jam_pad[player].button[0].genre[jam_pad[player].Lgenre].riff.nr,
                        jam_pad[player].button[0].genre[jam_pad[player].Lgenre].button_id, 0,
                        jam_pad[player].button[0].genre[jam_pad[player].Lgenre].riff.item_id, 1);
            }
            jam_pad[player].button[1].genre[jam_pad[player].Lgenre].on = 0;
            if (jam_pad[player].button[1].genre[jam_pad[player].Lgenre].status == 2
                    && jam_pad[player].button[1].genre[jam_pad[player].Lgenre].locked == 0) {
                play_riff(jam_pad[player].button[1].genre[jam_pad[player].Lgenre].riff.nr,
                        jam_pad[player].button[1].genre[jam_pad[player].Lgenre].button_id, 0,
                        jam_pad[player].button[1].genre[jam_pad[player].Lgenre].riff.item_id, 1);
            }
            jam_pad[player].button[2].genre[jam_pad[player].Lgenre].on = 0;
            if (jam_pad[player].button[2].genre[jam_pad[player].Lgenre].status == 2
                    && jam_pad[player].button[2].genre[jam_pad[player].Lgenre].locked == 0) {
                play_riff(jam_pad[player].button[2].genre[jam_pad[player].Lgenre].riff.nr,
                        jam_pad[player].button[2].genre[jam_pad[player].Lgenre].button_id, 0,
                        jam_pad[player].button[2].genre[jam_pad[player].Lgenre].riff.item_id, 1);
            }
            jam_pad[player].button[3].genre[jam_pad[player].Lgenre].on = 0;
            if (jam_pad[player].button[3].genre[jam_pad[player].Lgenre].status == 2
                    && jam_pad[player].button[3].genre[jam_pad[player].Lgenre].locked == 0) {
                play_riff(jam_pad[player].button[3].genre[jam_pad[player].Lgenre].riff.nr,
                        jam_pad[player].button[3].genre[jam_pad[player].Lgenre].button_id, 0,
                        jam_pad[player].button[3].genre[jam_pad[player].Lgenre].riff.item_id, 1);
            }
        }
    }
    if (jam_pad[player].pad->JOYLx > 200 && jam_pad[player].menu_top_out == 0) {
        if (jam_pad[player].Lmusic_video == 1) {
            jam_pad[player].Lgenre = 3;
        }
        if (jam_pad[player].Lmusic_video == 2) {
            jam_pad[player].Lgenre = 7;
        }
    }
    if (jam_pad[player].pad->JOYLx < 56 && jam_pad[player].menu_top_out == 0) {
        if (jam_pad[player].Lmusic_video == 1) {
            jam_pad[player].Lgenre = 2;
        }
        if (jam_pad[player].Lmusic_video == 2) {
            jam_pad[player].Lgenre = 6;
        }
    }
    if (jam_pad[player].pad->JOYLy > 200) {
        if (jam_pad[player].ONJLD == 0) {
            jam_pad[player].ONJLD = 1;
            jam_pad[player].LASTONJLD = jam_pad[player].ONJLD;
        }
        if (jam_pad[player].menu_top_out == 0) {
            if (jam_pad[player].Lmusic_video == 1) {
                jam_pad[player].Lgenre = 1;
            }
            if (jam_pad[player].Lmusic_video == 2) {
                jam_pad[player].Lgenre = 5;
            }
        }
    }
    if (jam_pad[player].pad->JOYLy < 56) {
        if (jam_pad[player].ONJLU == 0) {
            jam_pad[player].ONJLU = 1;
            jam_pad[player].LASTONJLU = jam_pad[player].ONJLU;
        }
        if (jam_pad[player].menu_top_out == 0) {
            if (jam_pad[player].Lmusic_video == 1) {
                jam_pad[player].Lgenre = 0;
            }
            if (jam_pad[player].Lmusic_video == 2) {
                jam_pad[player].Lgenre = 4;
            }
        }
    }
}

/*
================
pad_ready

Returns 1 if the pad is connected and stable.
================
*/
int pad_ready(PADDATA *p)
{
    if (p->status != 6) {
        return 0;
    }
    if (p->phase != 99) {
        return 0;
    }
    return 1;
}

/*
================
jam_loop

One frame of the jam mode: the beat lights, the pads that are plugged in, recording and playback, and for every
player the controls and the drawing.
================
*/
void jam_loop(void)
{
    int i;
    int p;
    int mtap;

    frame_count++;
    the_frame++;

    menu_out = 0;

    AlphaSendToVRAM(&jamcontrol);
    AlphaSendToVRAM(&jammenu);
    AlphaSendToVRAM(&jambpm);
    AlphaSendToVRAM(&jam1);
    AlphaSendToVRAM(&jam2);
    AlphaSendToVRAM(&jam3);
    AlphaSendToVRAM(&jam4);

    if (last_beat != ss_vb_update.pulse_beat) {
        last_beat = ss_vb_update.pulse_beat;

        switch (ss_vb_update.pulse_beat) {
        case 1:
            bpm1 = 127;
            break;
        case 2:
            bpm2 = 127;
            break;
        case 3:
            bpm2 = 127;
            break;
        case 0:
            bpm2 = 127;
            break;
        }
    }
    if (bpm1 >= 3) {
        bpm1 -= 3;
    }
    if (bpm2 >= 3) {
        bpm2 -= 3;
    }

    iconalpha = (int) (sin(siny) * 28.0 + 100.0);
    siny += 0.25;

    memcpy(&jampaddata[0], &paddata, sizeof(jampaddata[0]));
    memcpy(&jampaddata[1], &paddataB, sizeof(jampaddata[1]));
    memcpy(&jampaddata[2], &paddataC, sizeof(jampaddata[2]));
    memcpy(&jampaddata[3], &paddataD, sizeof(jampaddata[3]));
    memcpy(&jampaddata[4], &paddata2, sizeof(jampaddata[4]));
    memcpy(&jampaddata[5], &paddata2B, sizeof(jampaddata[5]));
    memcpy(&jampaddata[6], &paddata2C, sizeof(jampaddata[6]));
    memcpy(&jampaddata[7], &paddata2D, sizeof(jampaddata[7]));
    mtap = sceMtapGetConnection(0);

    // the pads of the multitap in port 1; without one, the pad in port 2 is the second player
    for (i = 0; i < 5; i++) {
        p = i;

        if (p == 4) {
            if (mtap == 0) {
                p = 1;
            } else {
                continue;
            }
        }

        jam_pad[p].pad = NULL;
        if (!pad_ready(&jampaddata[i])) {
            continue;
        }
        jam_pad[p].pad = &jampaddata[i];
        jam_pad[p].top_lib_idx = p * 2;
        jam_pad[p].bot_lib_idx = p * 2 + 1;
    }

    if (record_mode == 4) {
        draw_playback_icon();
    }
    if (record_mode == 3) {
        draw_record_icon();
    }

    if (record_mode == 4 || record_mode == 3) {
        playback_jam();
    }

    if (gamemode == jam_loop && jam_pad[0].pad) {
        for (i = 0; i < 4; i++) {
            player = i;
            if (player == 4) {
                player = 1;
            }
            if (!jam_pad[player].pad || jam_pad[player].pad->phase != 99) {
                if (jam_pad[player].menu_bot_out) {
                    if (show_riff_lib[jam_pad[player].bot_lib_idx] == 1) {
                        show_riff_lib[jam_pad[player].bot_lib_idx] = '\0';
                        Free_Library(jam_pad[player].bot_lib_idx);
                    }
                    jam_pad[player].bot_menu_sliding = 0;
                    jam_pad[player].menu_bot_out = 0;
                    jam_pad[player].curr_bottom_menu = NULL;
                }
                if (jam_pad[player].menu_top_out) {
                    if (show_riff_lib[jam_pad[player].top_lib_idx] == 1) {
                        Free_Library(jam_pad[player].top_lib_idx);
                        show_riff_lib[jam_pad[player].top_lib_idx] = '\0';
                    }
                    jam_pad[player].top_menu_sliding = 0;
                    jam_pad[player].menu_top_out = 0;
                    jam_pad[player].curr_top_menu = NULL;
                }

                continue;
            }

            // RULE-EXCEPTION: R25, the original passes an argument that draw_jam_pad doesn't take
            draw_jam_pad(player);
            if (gamemode != jam_loop) {
                break;
            }
            if (mem_pop == 0 && message.message_up == 0) {
                check_genre_triggers();
                check_menu_triggers();
                check_riff_triggers();

                if (jam_message[player][1] == 1) {
                    Draw_message(player, jam_mess_type[player][1], 1);
                }
                if (jam_message[player][2] == 1) {
                    Draw_message(player, jam_mess_type[player][2], 2);
                }
            }
        }
    }

    if (message.message_up == 1) {
        update_pointer();
    }

    AlphaFreeVRAM(&jamcontrol);
    AlphaFreeVRAM(&jammenu);
    AlphaFreeVRAM(&jambpm);
    AlphaFreeVRAM(&jam1);
    AlphaFreeVRAM(&jam2);
    AlphaFreeVRAM(&jam3);
    AlphaFreeVRAM(&jam4);
}

/*
================
MyTempCallBack

Takes the result of a load: puts a riff (type 1) or sample (type 2) on its button, or shows a video object
(type 3). Any other result empties the button and shows a message. userId holds player, button and genre.
================
*/
void MyTempCallBack(int type, int userId, int item_nr, char *filename)
{
    int button_nr;
    int genre;
    int player_nr;

    if ((type == 1 || type == 2) && item_nr > 0) {
        player_nr = (userId & 0xFF000000) >> 24;
        button_nr = (userId & 0xFF0000) >> 16;
        genre = userId & 0xFFFF;

        jam_pad[player_nr].button[button_nr].genre[genre].riff.nr = item_nr;
        jam_pad[player_nr].button[button_nr].genre[genre].status = 2;
        jam_pad[player_nr].button[button_nr].genre[genre].prev_status =
                jam_pad[player_nr].button[button_nr].genre[genre].status;
        jam_pad[player_nr].button[button_nr].genre[genre].riff.item_id = type;
        strcpy(jam_pad[player_nr].button[button_nr].genre[genre].riff.riff_name, filename);
        return;
    }

    // BUG: a video object that fails to load (userId 0) empties the first button of the first player
    if (type == 3 && item_nr > 0) {
        if (jam_current_data_ptr) {
            free(jam_current_data_ptr);
            jam_current_data_ptr = NULL;
        }

        jam_current_data_ptr = (void *) item_nr;
        render_paste_riff(jam_current_data_ptr, 0, 1, 1);
    } else {
        player_nr = (userId & 0xFF000000) >> 24;
        button_nr = (userId & 0xFF0000) >> 16;
        genre = userId & 0xFFFF;

        jam_pad[player_nr].button[button_nr].genre[genre].riff.nr = -1;
        jam_pad[player_nr].button[button_nr].genre[genre].riff.genre = -1;
        jam_pad[player_nr].button[button_nr].genre[genre].riff.item_id = -1;
        jam_pad[player_nr].button[button_nr].genre[genre].status = 0;
        jam_pad[player_nr].button[button_nr].genre[genre].prev_status =
                jam_pad[player_nr].button[button_nr].genre[genre].status;
        memset(jam_pad[player_nr].button[button_nr].genre[genre].riff.riff_name, 0,
                sizeof(jam_pad[player_nr].button[button_nr].genre[genre].riff.riff_name));
        Show_jam_message(player_nr, button_nr, type);
    }
}

/*
================
Set_ok_to_jam

Clears the song and starts the jam mode.
================
*/
void Set_ok_to_jam(void)
{
    clear_all_data(1, 1);
    init_jam_mode();
}

/*
================
init_jam_mode

Sets up the pads, menus, sound and picture for the jam mode. Asks first if the song in the track editor was
changed.
================
*/
void init_jam_mode(void)
{
    int i;
    int count;
    int y;
    int z;
    int button_id;
    int d;

    if (gamemode != menu_loop) {
        return;
    }
    if (playing) {
        return;
    }
    Rec_Saved = 0;
    memfull = 0;

    if (COVERMOUNT_DEMO) {
        show_message(Translate(390), 1, 0, -1, -1, NULL, NULL);
    } else if (track_edit_changed == 1) {
        show_message(Translate(218), 1, 1, -1, -1, NULL, Set_ok_to_jam);
    } else {
        for (i = 0; i < 5; i++) {
            jam_message[i][0] = '\0';
            jam_message[i][1] = '\0';
            jam_mess_type[i][0] = -1;
            jam_mess_type[i][1] = -1;
        }

        clear_all_data(1, 1);

        jam_mem = memalign(16, 1024);
        if (!jam_mem) {
            return;
        }

        memset(jam_mem, 0, 1024);
        SS_open_jam_mode((int) jam_mem);
        memset(filename, 0, sizeof(filename));
        create_options_menu();

        button_id = 0;
        for (i = count = 0; i < 4; i++, count++) {
            memset(&jam_pad[i], 0, sizeof(jam_pad[i]));

            jam_pad[i].ONJRD = 0;
            jam_pad[i].ONJRU = 0;
            jam_pad[i].ONJLD = 0;
            jam_pad[i].ONJLU = 0;
            jam_pad[i].LASTONJRD = 0;
            jam_pad[i].LASTONJRU = 0;
            jam_pad[i].LASTONJLD = 0;
            jam_pad[i].LASTONJLU = 0;
            jam_pad[i].player_nr = i;
            jam_pad[i].Rmusic_video = 1;
            jam_pad[i].Lmusic_video = 2;
            jam_pad[i].menu_top_out = 0;
            jam_pad[i].menu_bot_out = 0;
            jam_pad[i].LMgenre = 0;
            jam_pad[i].LVgenre = 4;
            jam_pad[i].RMgenre = 1;
            jam_pad[i].RVgenre = 5;
            jam_pad[i].top_menu_sliding = 0;
            jam_pad[i].bot_menu_sliding = 0;
            jam_pad[i].menu_top_out = 0;
            jam_pad[i].menu_bot_out = 0;
            jam_pad[i].Lgenre = 4;
            jam_pad[i].Rgenre = 0;
            jam_pad[i].topmenu = create_library_menu("TOP", 1);
            jam_pad[i].botmenu = create_library_menu("BOTTOM", 2);
            jam_pad[i].top_lib_idx = count++;
            jam_pad[i].bot_lib_idx = count;
            jam_pad[i].curr_top_menu = NULL;
            jam_pad[i].curr_bottom_menu = NULL;
            jam_pad[i].bot_menu_w = 0;
            jam_pad[i].top_menu_w = 0;

            for (y = 0; y < 8; y++) {
                for (z = 0; z < 8; z++) {
                    jam_pad[i].button[y].genre[z].locked = 0;
                    jam_pad[i].button[y].genre[z].locked_frame = 0;
                    jam_pad[i].button[y].genre[z].locked_strength = 0;
                    jam_pad[i].button[y].genre[z].on = 0;
                    jam_pad[i].button[y].genre[z].riff.genre = -1;
                    jam_pad[i].button[y].genre[z].riff.nr = -1;
                    jam_pad[i].button[y].genre[z].type = -1;
                    jam_pad[i].button[y].genre[z].status = 0;
                    memset(jam_pad[i].button[y].genre[z].riff.riff_name, 0,
                            sizeof(jam_pad[i].button[y].genre[z].riff.riff_name));
                    if (z < 4) {
                        jam_pad[i].button[y].genre[z].button_id = button_id;
                        button_id++;
                    }
                }
            }
        }

        for (i = 0; i < 128; i++) {
            memset(&jam_riff[i], 0, sizeof(jam_riff[i]));
        }
        for (i = 0; i < 8; i++) {
            show_riff_lib[i] = '\0';
        }

        JAM_BPM = 130;
        SS_set_bpm(JAM_BPM);

        orig_timing = get_current_time_signature();
        set_current_time_signature(4);

        record_mode = 0;
        curr_recording = 0;
        for (i = 0; i < 8; i++) {
            first_session[i] = NULL;
            last_session[i] = NULL;
            recording_session[i] = NULL;
            playback_sess[i] = NULL;
        }

        options_used = 0;
        top_option = 0;
        the_option = 1;
        options_topbottom = 0;
        frame_count = 0;
        menu_out = 0;

        AsyncInit(256, MyTempCallBack);

        current_video_track = 0;
        jam_current_object = 0;
        render_jam_init();
        render_set_preview_window(0.0f, 0.0f, 640.0f, 200.0f);
        render_jam.alpha_all_obj = 127;
        render_jam.object_spu_var_used = 0;
        render_jam.object_target_variable = 0;
        render_jam.wallpaper_nr = 1;
        render_jam.wallpaper_alpha = 127;
        render_jam.wallpaper_spu_var_used = 0;
        render_jam.wall_target_variable = 0;
        render_jam.colour_spu_var_used = 0;
        render_jam.colour_cycle_nr = 0;
        render_jam.colour_path = 0;
        render_jam.path_speed = 32;
        render_jam.feedback_on = 0;
        render_jam.kalidescope = 0;
        render_jam.feedback_enlarge = 0;
        render_jam.pop_art = 0;

        jam_current_data_ptr = NULL;
        jam_change_object(0);

        maxw = jammenu.origh;
        d = (320 - jamcontrol.origw) / 2;
        controller_position[0].x = d;
        controller_position[0].y = 2;
        controller_position[1].x = 640 - d - jamcontrol.origw;
        controller_position[1].y = 2;
        controller_position[2].x = d;
        controller_position[2].y = 198 - jamcontrol.origh;
        controller_position[3].x = 640 - d - jamcontrol.origw;
        controller_position[3].y = 198 - jamcontrol.origh;

        gamemode = jam_loop;
    }
}
