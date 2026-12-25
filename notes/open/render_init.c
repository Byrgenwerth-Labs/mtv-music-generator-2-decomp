// render_init, of render.c: open. 2 of 252 instructions differ, the same two as in the American release.
// Two instructions in front of the last memset stand in the other order. The first `baseperc + (... - 1)` and the two `baseperc + 30`
// are what the code shows: baseperc stays 0 in its register. Tried: the American project's 25 forms, 13 other ways to clear render_jam,
// and an empty loop at each of the 95 places between two statements.

#include "common.h"

/*
================
render_init

Sets up the video part: the menu, the camera, the objects and textures, and the paths of the lights. With flag 1 it only
goes there
================
*/
void render_init(int flag)
{
    int i;
    int baseperc;

    if (flag == 1) {
        gamemode = render_loop;
        render_preview_flag = 0;
    } else {
        start_from_start = 0;
        current_object = 0;
        current_target_var = 0;
        current_source_var = 0;
        current_equ_nr = 0;
        current_equ_selection = 0;
        current_operand = 0;
        current_slider = 0;
        video_menu = 0;
        formula_status = 1;

        scratch_params = memalign(64, sizeof(SCRATCH_PARAMS));
        memset(scratch_params, 0, sizeof(SCRATCH_PARAMS));

        sceVu0ViewScreenMatrix(scratch_params->render_view_screen, 640.0f, 1.0f, 0.6f, 2048.0f, 2048.0f, 1.0f,
                16777215.0f, 2.0f, 16777215.0f);

        render_frame_count = 0;
        render_func_init();
        render_base = (u_long128 *) 0x70000000;    // the scratchpad
        render_set_defaults();
        sceDevVu0Reset();

        baseperc = 0;
        UpdateLoadingScreen(baseperc);

        obj_header[0] = NULL;
        for (i = 1; i < sizeof(object_files) / sizeof(object_files[0]); i++) {
            obj_header[i] = render_load_obj(object_files[i].filename);
            UpdateLoadingScreen(baseperc + ((i - 1) * 30 / (sizeof(object_files) / sizeof(object_files[0])) - 1));
        }

        for (i = 0; i < 4; i++) {
            obj_action[i] = memalign(64, sizeof(OBJECT_ACTION));
            obj_action[i]->object_nr = 0;

            obj_action[i]->occurence_lag = 0;
            obj_action[i]->obj_scale[0] = 1.0f;
            obj_action[i]->obj_scale[1] = 1.0f;
            obj_action[i]->obj_scale[2] = 1.0f;
            obj_action[i]->obj_scale[3] = 1.0f;
            obj_action[i]->obj_translation[0] = 0.0f;
            obj_action[i]->obj_translation[1] = 0.0f;
            obj_action[i]->obj_translation[2] = 0.0f;
            obj_action[i]->obj_rotate[0] = 0.0f;
            obj_action[i]->obj_rotate[1] = 0.0f;
            obj_action[i]->obj_rotate[2] = 0.0f;
            obj_action[i]->rotate_flag = 0;
            obj_action[i]->scale_flag = 0;
            obj_action[i]->spine_flag = 0;
            obj_action[i]->wire_frame_flag = 0;
            obj_action[i]->negative_flag = 0;
            obj_action[i]->filled_flag = 1;
            obj_action[i]->texture_nr = 0;
            obj_action[i]->alpha_level = 128;
            obj_action[i]->occurences = 1;
            obj_action[i]->prev_texture_nr = 0;
            obj_action[i]->texture_tile_nr = 1;
        }

        UpdateLoadingScreen(baseperc + 30);

        obj_header[0] = NULL;
        for (i = 1; i < sizeof(texture_file) / sizeof(texture_file[0]); i++) {
            TimLoadNew(texture_file[i].filename, &texture_file[i].timinfo, 2);
            UpdateLoadingScreen(baseperc + 30 + (i - 1) * 30 / (sizeof(texture_file) / sizeof(texture_file[0]) - 1));
        }

        memset(&render_jam, 0, sizeof(render_jam));
        light_path[0].scalex = 60.0f;
        light_path[0].scaley = 100.0f;
        light_path[0].speed = 2.0f;
        light_path[0].freq = 0.001f;
        light_path[0].pos = 0.0f;
        light_path[0].ahead = 5.0f;
        light_path[1].scalex = 100.0f;
        light_path[1].scaley = 60.0f;
        light_path[1].speed = 2.0f;
        light_path[1].freq = 0.002f;
        light_path[1].pos = 0.0f;
        light_path[1].ahead = 5.0f;
        light_path[2].scalex = 100.0f;
        light_path[2].scaley = 100.0f;
        light_path[2].speed = 2.0f;
        light_path[2].freq = 0.003f;
        light_path[2].pos = 0.0f;
        light_path[2].ahead = 5.0f;
        FontColour(&jamfont, 100, 100, 100);

        UpdateLoadingScreen(60);
    }
}
