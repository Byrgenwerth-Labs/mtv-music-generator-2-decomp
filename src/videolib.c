// videolib.c -- the video editor: a pop-up window that changes an object, light, effect or camera of the video track
// 
// VIDEO_TYPE is what is edited: 4 an object, 5 a light, 6 an effect, 7 the camera. While it is open, the video track is
// edited in position 999. Each target, such as a rotation, has an equation with up to six terms: a variable, such as the
// volume of a track, with one or two values, and an operand between the terms.

#include "common.h"

// the tabs of the two menus of names: a target's and a variable's
int curr_menu = 0;
int curr_sub_menu = 0;
int curr_sub_menu_idx = 0;
int curr_var_sub_menu_idx = 0;
int curr_var_sub_menu = 0;
int curr_var_menu = 0;
// the icons of the operands
OPERANDS operand_signs[] = {
    { 164 },
    { 160 },
    { 162 },
    { 163 },
    { 161 }
};
// the tabs of each kind of menu; -1 is none
VM vidmenu[] = {
    { { 1, 2, 3, 4, 5 } },
    { { 6, 7, 8, 9, -1 } },
    { { 10, 11, 12, -1, -1 } },
    { { 13, 14, 15, -1, -1 } },
    { { 16, 17, 18, 19, 20 } },
    { { 16, 17, 18, 19, 21 } }
};
// what each tab lists
VSM vidsubmenu[] = {
    {
        "BLANK",
        { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }
    },
    {
        "SHAPE",
        { 1, 2, 3, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }
    },
    {
        "SIZE",
        { 16, 17, 18, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }
    },
    {
        "STYLE", { 4, 5, 6, 7, 19, 8, 9, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }
    },
    {
        "ROTATION",
        { 10, 11, 12, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }
    },
    {
        "POSITION",
        { 13, 14, 15, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }
    },
    {
        "LIGHT 1",
        { 1, 2, 3, 4, 5, 6, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }
    },
    {
        "LIGHT 2",
        { 7, 8, 9, 10, 11, 12, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }
    },
    {
        "LIGHT 3",
        { 13, 14, 15, 16, 17, 18, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }
    },
    {
        "AMBIENT LIGHT",
        { 19, 20, 21, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }
    },
    {
        "FEEDBACK",
        { 1, 2, 3, 4, 5, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }
    },
    {
        "POP ART",
        { 7, 8, 9, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }
    },
    {
        "SPECIAL FX",
        { 6, 10, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }
    },
    {
        "CAMERA TARGET",
        { 1, 2, 3, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }
    },
    {
        "CAMERA POSITION",
        { 4, 5, 6, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }
    },
    {
        "CAMERA CAPTURE",
        { 7, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }
    },
    { "WAVES", { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25 } },
    {
        "TRIGGERS",
        { 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }
    },
    {
        "VOLUME",
        { 38, 39, 40, 41, 42, 43, 44, 45, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }
    },
    {
        "PITCH",
        { 46, 47, 48, 49, 50, 51, 52, 53, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }
    },
    {
        "LOGIC",
        { 56, 57, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }
    },
    {
        "LOGIC",
        { 54, 55, 57, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }
    }
};
// the parts of the window: x, y, w, h
POSTIONS positions[] = {
    { 10, 6, 28, 14 },
    { 44, 6, 28, 14 },
    { 78, 6, 28, 14 },
    { 120, 5, 205, 12 },
    { 353, 6, 21, 12 },
    { 376, 8, 211, 9 },
    { 589, 6, 21, 12 },
    { 58, 24, 255, 12 },
    { 300, 25, 20, 12 },
    { 330, 24, 212, 12 },
    { 589, 26, 20, 12 },
    { 553, 24, 29, 12 },
    { 63, 43, 212, 10 },
    { 354, 43, 212, 10 },
    { 40, 42, 20, 12 },
    { 275, 42, 20, 12 },
    { 332, 42, 20, 12 },
    { 567, 42, 20, 12 }
};
int Vaccel = 0;
int Vfactor = 0;
float step1 = 0.0f;
float step2 = 0.0f;
int curr_Target = 1;
int curr_Operand = 0;
int curr_Variable = 0;
int Start_Target = 1;
int End_Target = 20;
int Start_var = 1;
int End_var = 57;
int ControlX = 0;
int ControlY = 0;
EQUATION *equation = NULL;
int curr_equation = 0;
char last_up = 0;
char last_down = 0;
int scroll_y = 0;
int menu_height = 0;
char Object_menu_out = 0;
char operand_menu_out = 0;
char Variable_menu_out = 0;
int window2_scrollx = 0;
int window2_curr_item = 0;
char fullscreen = 0;
MENU *obj_menu = NULL;
int video_instance = 1;
void *video_ptr = NULL;
void *orig_video_ptr = NULL;
int MAX_PRESETS = 0;
int VIDEO_TYPE = -1;
float Vmin1 = 0.0f;
float Vmax1 = 0.0f;
float Vmin2 = 0.0f;
float Vmax2 = 0.0f;
char video_changed = 0;
char preset_changed = 0;
char play_bar = 0;
char yesno = 0;
int prev_posx;
int prev_posy;
int create_pos;
char object_target_name_list[100][64];
char variables_list[100][64];
char operand_list[10][2];
int preset_nr;
int obj_object_nr;
int obj_texture_nr;
int obj_fill_nr;
int the_object_nr;
TRACK_HEADER *create_header;
TRACK_COLUMN *create_column;
int dummy_int;
int orig_video_track;
RIFF *orig_riff;
char video_riff_name[32];
CELL *Oper_cell;
CELL *Var_cell;
CELL *Obj_cell;

/*
================
Show_equation_summary

Shows the whole equation in a box above the window
================
*/
void Show_equation_summary(void)
{
    char s[256];
    char t[32];
    int i;
    int numlines;
    int x0;
    int x1;
    int y0;
    int y1;

    s[0] = '\0';
    for (i = 0; i < 6; i++) {
        if (equation->equ[i].SourceVarNr > 0) {
            sprintf(t, "%s %s ", variables_list[equation->equ[i].SourceVarNr], operand_list[equation->operand[i]]);
            strcat(s, t);
        }
    }

    x0 = ControlX + 5;
    x1 = ControlX + video_popup.origw - 10;

    // once off the screen, to count the lines. BUG: y0 and y1 have no value yet
    numlines = FontWordWrap(&mainfont, s, x0 - 1000, y0, x1 - 1000, y1, 652000, 1.0f, 0, 13, 0);

    y0 = ControlY - numlines * 13 - 3;
    y1 = ControlY;

    RectPacketShaded(ControlX << 4, y0 << 4, (ControlX + video_popup.origw) << 4, y1 << 4, 652000, 0, 0, 0, 0, 0, 0,
            128, 128);

    FontColour(&mainfont, 128, 128, 128);
    FontWordWrap(&mainfont, s, x0, y0, x1, y1, 652000, 1.0f, 0, 13, 0);

    FontColour(&mainfont, 0, 0, 0);
}

/*
================
update_obj

Gives the object's data to the renderer
================
*/
void update_obj(void)
{
    render_set_info(1, video_ptr, &preset_nr, &obj_texture_nr, &obj_fill_nr, objectnames[preset_nr]);
}

/*
================
obj_change_style

Loads the preset preset_nr in place of the object
================
*/
void obj_change_style(void)
{
    void *ptr;

    ptr = render_delete_riff(999, 1, the_object_nr);
    free(ptr);

    video_ptr = render_load_video_riff(objectnames[preset_nr], 1, 0, 0);
    render_set_default_object(the_object_nr);
    render_paste_riff(video_ptr, 999, 1, the_object_nr);
    update_obj();
}

/*
================
update_cam

Gives the camera's data to the renderer
================
*/
void update_cam(void)
{
    render_set_info(4, video_ptr, &dummy_int, &dummy_int, &dummy_int, cameranames[preset_nr]);
}

/*
================
cam_change_style

Loads the preset preset_nr in place of the camera
================
*/
void cam_change_style(void)
{
    void *ptr;

    ptr = render_delete_riff(999, 4, 0);
    free(ptr);

    video_ptr = render_load_video_riff(cameranames[preset_nr], 4, 0, 0);
    render_set_defaults();
    render_paste_riff(video_ptr, 999, 4, 0);
    update_cam();
}

/*
================
update_eff

Gives the effect's data to the renderer
================
*/
void update_eff(void)
{
    render_set_info(3, video_ptr, &dummy_int, &dummy_int, &dummy_int, effectnames[preset_nr]);
}

/*
================
eff_change_style

Loads the preset preset_nr in place of the effect
================
*/
void eff_change_style(void)
{
    void *ptr;

    ptr = render_delete_riff(999, 3, 0);
    free(ptr);

    video_ptr = render_load_video_riff(effectnames[preset_nr], 3, 0, 0);
    render_set_defaults();
    render_paste_riff(video_ptr, 999, 3, 0);
    update_eff();
}

/*
================
update_lig

Gives the light's data to the renderer
================
*/
void update_lig(void)
{
    render_set_info(2, video_ptr, &dummy_int, &dummy_int, &dummy_int, lightnames[preset_nr]);
}

/*
================
lig_change_style

Loads the preset preset_nr in place of the light
================
*/
void lig_change_style(void)
{
    void *ptr;

    ptr = render_delete_riff(999, 2, 0);
    free(ptr);

    video_ptr = render_load_video_riff(lightnames[preset_nr], 2, 0, 0);
    render_set_defaults();
    render_paste_riff(video_ptr, 999, 2, 0);
    update_lig();
}

/*
================
Value_one_set

Sets the first value from the pointer's place on its bar
================
*/
void Value_one_set(void)
{
    float pointerx = (pointer.posx - 3.0f - positions[12].x) * (Vmax1 - Vmin1);

    if (Object_menu_out || operand_menu_out || Variable_menu_out) {
        return;
    }
    video_changed = 1;

    preset_nr = -1;
    pointerx /= positions[12].w;

    equation->equ[curr_equation].value1 = Vmin1 + pointerx;

    if (step1 == 1.0f) {
        equation->equ[curr_equation].value1 = floor(equation->equ[curr_equation].value1);
    }

    if (equation->equ[curr_equation].value1 > Vmax1) {
        equation->equ[curr_equation].value1 = Vmax1;
    }
    SoundFXPlay(15);
}

/*
================
Value_two_set

Sets the second value from the pointer's place on its bar
================
*/
void Value_two_set(void)
{
    float pointerx = (pointer.posx - 3.0f - positions[13].x) * (Vmax2 - Vmin2);

    if (Object_menu_out || operand_menu_out || Variable_menu_out) {
        return;
    }
    video_changed = 1;

    preset_nr = -1;
    pointerx /= positions[13].w;

    equation->equ[curr_equation].value2 = Vmin2 + pointerx;

    if (equation->equ[curr_equation].value2 > Vmax2) {
        equation->equ[curr_equation].value2 = Vmax2;
    }
    SoundFXPlay(15);
}

/*
================
actually_set_preset

Takes the preset at the pointer's place on the bar
================
*/
void actually_set_preset(void)
{
    int pointerx = (pointer.posx - 3.0f - positions[5].x) * MAX_PRESETS;

    preset_changed = 1;
    video_changed = 0;

    pointerx /= positions[5].w;

    preset_nr = pointerx;

    if (preset_nr < 0) {
        preset_nr = 0;
    }
    if (preset_nr > MAX_PRESETS - 1) {
        preset_nr = MAX_PRESETS - 1;
    }
    switch (VIDEO_TYPE) {
    case 4:
        obj_change_style();
        break;
    case 5:
        lig_change_style();
        break;
    case 6:
        eff_change_style();
        break;
    case 7:
        cam_change_style();
        break;
    }
    if (equation) {
        equation = NULL;
    }
    curr_Target = 1;
    curr_equation = 0;
    curr_Operand = 0;
    Start_var = 1;
    End_var = 57;

    equation = GetEquation(current_video_track, the_object_nr, curr_Target);
    curr_Variable = equation->equ[curr_equation].SourceVarNr;

    if (Vmax1 == 1.0f && Vmin1 == 0.0f) {
        curr_var_menu = 5;
        curr_var_sub_menu_idx = 4;
        curr_var_sub_menu = vidmenu[curr_var_menu].sub_menu[curr_var_sub_menu_idx];

        if (equation->equ[curr_equation].SourceVarNr == 0) {
            curr_Variable = 55;
            equation->equ[curr_equation].SourceVarNr = curr_Variable;
        }

        if (equation->equ[curr_equation].SourceVarNr == 56 && equation->equ[curr_equation].value1 == 1.0f) {
            curr_Variable = 54;
            equation->equ[curr_equation].SourceVarNr = curr_Variable;
        }
    }
    SoundFXPlay(15);
}

/*
================
Preset_set

The bar of the presets was clicked. When something was changed, it asks first
================
*/
void Preset_set(void)
{
    if (Object_menu_out || operand_menu_out || Variable_menu_out) {
        return;
    }
    if (video_changed) {
        show_message(VideoTranslate(127), 1, 1, -1, -1, NULL, actually_set_preset);
    } else {
        actually_set_preset();
    }
}

/*
================
draw_slider_bar2

Draws the name and the red mark of the bar of the presets
================
*/
void draw_slider_bar2(char *name, int x, int y, float min, float max, float step, float value, int pulse)
{
    int pos;
    float posf;
    float range;

    FontCentre(&mainfont, name, x, x + positions[12].w, y - 3, 652000, 1.0f, 0);
    range = max - min;
    posf = (value - min) / range * positions[12].w;
    pos = posf;
    DrawRectCol((x + pos) << 4, y << 4, (x + 4 + pos) << 4, (y + positions[12].h) << 4, 652000, 128, 0, 0, 128, 0, 0,
            128, 0, 0, 128, 0, 0, 128, 128);
}

/*
================
draw_slider_bar

Draws the name and the green marks, above and below, of the bar of a value
================
*/
void draw_slider_bar(char *name, int x, int y, float min, float max, float step, float value, int pulse)
{
    int pos;
    float posf;
    float range;

    FontCentre(&mainfont, name, x, x + positions[12].w, y - 3, 652000, 1.0f, 0);
    range = max - min;
    posf = (value - min) / range * positions[12].w;
    pos = posf;

    DrawRectCol((x + pos - 2) << 4, (y - 2) << 4, (x + 2 + pos) << 4, y << 4, 652000, 0, 255, 0, 0, 255, 0, 0, 255, 0,
            0, 255, 0, 128, 128);
    DrawRectCol((x + pos - 2) << 4, (y + positions[12].h + 2) << 4, (x + 2 + pos) << 4, (y + positions[12].h) << 4,
            652000, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 128, 128);
}

/*
================
Scroll_Object_menu_down

Moves the list towards its start
================
*/
void Scroll_Object_menu_down(int speed)
{
    if (scroll_y <= 0) {
        scroll_y += speed >> 5;
    }

    if (scroll_y > 0) {
        scroll_y = 0;
    }
}

/*
================
Scroll_Object_menu_up

Moves the list towards its end
================
*/
void Scroll_Object_menu_up(int speed, int max_scroll)
{
    if (max_scroll < menu_height / 12) {
        return;
    }
    if (abs(scroll_y) < (max_scroll + 1) * 12 - menu_height) {
        scroll_y -= speed >> 5;
    }

    if (abs(scroll_y) > (max_scroll + 1) * 12 - menu_height) {
        scroll_y = -((max_scroll + 1) * 12) + menu_height;
    }
}

/*
================
Process_variable_menu

The menu of the variables: slides it out, draws it, changes tabs, scrolls, and takes the variable that is clicked
================
*/
void Process_variable_menu(void)
{
    int i;
    int ss;
    int thisVariable;
    int x = ControlX + positions[9].x;
    int y = ControlY + positions[9].y - menu_height;
    int item_count = 0;

    if (menu_height < 120) {
        menu_height += 10;
    }

    TransTexturedSpriteAlpha(&video_popup_right, x << 4, y << 4, video_popup_right.origw << 4, menu_height << 4, 128,
            128, 128, 0, 0, video_popup_right.origw << 4, video_popup_right.origh << 4, 652050, 127);

    RectPacketShaded((x + 7) << 4, (y + 4) << 4, (x + video_popup_right.origw - 9) << 4, (y + 17) << 4, 652050, 32, 32,
            32, 32, 32, 32, 128, 128);
    FontColour(&mainfont, 128, 128, 0);
    FontCentre(&mainfont, vidsubmenu[curr_var_sub_menu].sub_menu_name, x, x + video_popup_right.origw, y + 3, 652100,
            1.0f, 0);
    FontColour(&mainfont, 0, 0, 0);

    TexturedSpritePacket(FontTex, (x + 9) << 4, (y + 7) << 4, vitems[156].w << 4, vitems[156].h << 4, 128, 128, 0,
            vitems[156].x << 4, vitems[156].y << 4, (vitems[156].x + vitems[156].w) << 4,
            (vitems[156].y + vitems[156].h) << 4, 652050);

    TexturedSpritePacket(FontTex, (x + video_popup_right.origw - 23) << 4, (y + 7) << 4, vitems[156].w << 4,
            vitems[156].h << 4, 128, 128, 0, (vitems[156].x + vitems[156].w) << 4, vitems[156].y << 4,
            vitems[156].x << 4, (vitems[156].y + vitems[156].h) << 4, 652050);

    if (y < pointer.posy && y + 14 + vitems[156].h > pointer.posy) {
        if (x < pointer.posx && x + 18 + vitems[156].w > pointer.posx) {
            check_gravity_against_pointer(x, y, vitems[156].w + 16, vitems[156].h + 15);

            if (paddata.OFFJOYRb) {
                SoundFXPlay(15);
                scroll_y = 0;
                if (curr_var_sub_menu_idx > 0) {
                    curr_var_sub_menu_idx--;
                    curr_var_sub_menu = vidmenu[curr_var_menu].sub_menu[curr_var_sub_menu_idx];
                } else {
                    for (i = 4; i >= 0; i--) {
                        if (vidmenu[curr_var_menu].sub_menu[i] != -1) {
                            curr_var_sub_menu_idx = i;
                            curr_var_sub_menu = vidmenu[curr_var_menu].sub_menu[i];
                            break;
                        }
                    }
                }
            }
        }

        if (x + video_popup_right.origw - 28 < pointer.posx
                && x + video_popup_right.origw + vitems[156].w > pointer.posx) {
            check_gravity_against_pointer(x + video_popup_right.origw - 32, y, vitems[156].w + 16, vitems[156].h + 14);

            if (paddata.OFFJOYRb) {
                SoundFXPlay(15);
                scroll_y = 0;
                if (curr_var_sub_menu_idx < 4) {
                    curr_var_sub_menu_idx++;

                    if (vidmenu[curr_var_menu].sub_menu[curr_var_sub_menu_idx] == -1) {
                        curr_var_sub_menu_idx = 0;
                    }

                    curr_var_sub_menu = vidmenu[curr_var_menu].sub_menu[curr_var_sub_menu_idx];
                } else {
                    curr_var_sub_menu_idx = 0;
                    curr_var_sub_menu = vidmenu[curr_var_menu].sub_menu[curr_var_sub_menu_idx];
                }
            }
        }
    }

    y += 17;
    SetScissor(x + 5, y, x + video_popup_right.origw - 5, y + menu_height - 23);

    for (i = 0; i < 25; i++) {
        if (vidsubmenu[curr_var_sub_menu].sub_menu[i] != -1) {
            item_count++;
            FontCentre(&mainfont, variables_list[vidsubmenu[curr_var_sub_menu].sub_menu[i]], x,
                    x + video_popup_right.origw, i * 12 + y + scroll_y - 2, 652100, 1.0f, 0);
        }
    }
    item_count++;

    if (paddata.ONPADLright) {
        SoundFXPlay(15);
        scroll_y = 0;
        if (curr_var_sub_menu_idx < 4) {
            curr_var_sub_menu_idx++;

            if (vidmenu[curr_var_menu].sub_menu[curr_var_sub_menu_idx] == -1) {
                curr_var_sub_menu_idx = 0;
            }

            curr_var_sub_menu = vidmenu[curr_var_menu].sub_menu[curr_var_sub_menu_idx];
        } else {
            curr_var_sub_menu_idx = 0;
            curr_var_sub_menu = vidmenu[curr_var_menu].sub_menu[curr_var_sub_menu_idx];
        }
    }

    if (paddata.ONPADLleft) {
        SoundFXPlay(15);
        scroll_y = 0;
        if (curr_var_sub_menu_idx > 0) {
            curr_var_sub_menu_idx--;
            curr_var_sub_menu = vidmenu[curr_var_menu].sub_menu[curr_var_sub_menu_idx];
        } else {
            for (i = 4; i >= 0; i--) {
                if (vidmenu[curr_var_menu].sub_menu[i] != -1) {
                    curr_var_sub_menu_idx = i;
                    curr_var_sub_menu = vidmenu[curr_var_menu].sub_menu[i];
                    break;
                }
            }
        }
    }

    if (paddata.PADLup) {
        last_up = 1;
        Scroll_Object_menu_down(paddata.PADLup);
    } else if (paddata.PADLdown) {
        last_down = 1;
        Scroll_Object_menu_up(paddata.PADLdown, item_count);
    } else if (scroll_y % 12 != 0 && (last_down == 1 || last_up == 1)) {
        if (last_up) {
            Scroll_Object_menu_down(32);
        } else if (last_down) {
            Scroll_Object_menu_up(32, item_count);
        }
    } else {
        last_up = 0;
        last_down = 0;
    }
    if (x < pointer.posx && x + video_popup_right.origw > pointer.posx) {
        if (y < pointer.posy && y + menu_height > pointer.posy) {
            for (i = 0; i < (menu_height - 17) / 12; i++) {
                if (pointer.posy < i * 12 + y) {
                    continue;
                }
                if (pointer.posy > i * 12 + y + 12) {
                    continue;
                }
                if (vidsubmenu[curr_var_sub_menu].sub_menu[i] != -1) {
                    thisVariable = vidsubmenu[curr_var_sub_menu].sub_menu[i];
                    check_gravity_against_pointer(pointer.posx, i * 12 + y, 0, 12);
                    RectPacketShaded(x << 4, (i * 12 + y) << 4, (x + video_popup_right.origw - 5) << 4,
                            (i * 12 + y + 12) << 4, 652050, 32, 32, 32, 32, 32, 32, 32, 32);

                    if (paddata.OFFJOYRb) {
                        SoundFXPlay(15);

                        if (abs(scroll_y) / 12 + thisVariable <= End_var) {
                            curr_Variable = abs(scroll_y) / 12 + thisVariable;

                            if (curr_Variable < Start_var) {
                                curr_Variable = 0;
                            }
                            equation->equ[curr_equation].SourceVarNr = curr_Variable;
                            curr_Operand = equation->operand[curr_equation];

                            preset_changed = 0;
                            video_changed = 1;
                            if (Get_source_var_type(curr_Variable) == 4) {
                                switch (VIDEO_TYPE) {
                                case 4:
                                    Get_object_target_min_max(curr_Target, &Vmin1, &Vmax1, &ss);
                                    break;
                                case 5:
                                    Get_light_target_min_max(curr_Target, &Vmin1, &Vmax1, &ss);
                                    break;
                                case 6:
                                    Get_dve_target_min_max(curr_Target, &Vmin1, &Vmax1, &ss);
                                    break;
                                case 7:
                                    Get_camera_target_min_max(curr_Target, &Vmin1, &Vmax1, &ss);
                                    break;
                                }
                                equation->equ[curr_equation].value1 = Vmin1 > 0.0f ? Vmin1 : 0.0f;
                                if (equation->equ[curr_equation].value1 < Vmin1) {
                                    equation->equ[curr_equation].value1 = Vmin1;
                                }
                                if (equation->equ[curr_equation].value1 > Vmax1) {
                                    equation->equ[curr_equation].value1 = Vmax1;
                                }
                            } else if (Get_source_var_type(curr_Variable) == 1) {
                                Get_Variable_min_max(curr_Target, &Vmin1, &Vmax1, &Vmin2, &Vmax2);

                                switch (VIDEO_TYPE) {
                                case 4:
                                    Get_object_target_min_max(curr_Target, &Vmin2, &Vmax2, &ss);
                                    break;
                                case 5:
                                    Get_light_target_min_max(curr_Target, &Vmin2, &Vmax2, &ss);
                                    break;
                                case 6:
                                    Get_dve_target_min_max(curr_Target, &Vmin2, &Vmax2, &ss);
                                    break;
                                case 7:
                                    Get_camera_target_min_max(curr_Target, &Vmin2, &Vmax2, &ss);
                                    break;
                                }
                                equation->equ[curr_equation].value1 = Vmin1 > 0.0f ? Vmin1 : 0.0f;
                                equation->equ[curr_equation].value2 = Vmin2 > 0.0f ? Vmin2 : 0.0f;

                                if (equation->equ[curr_equation].value2 < Vmin2) {
                                    equation->equ[curr_equation].value2 = Vmin2;
                                }
                                if (equation->equ[curr_equation].value2 > Vmax2) {
                                    equation->equ[curr_equation].value2 = Vmax2;
                                }
                            }
                            preset_nr = -1;
                            Trigger_Variable_window();
                        }
                    }
                    break;
                }
            }
        }
    }
    SetScissor(0, 0, 639, 199);
}

/*
================
Process_operand_menu

The menu of the operands: slides it out, draws it, and takes the operand that is clicked
================
*/
void Process_operand_menu(void)
{
    int i;
    int thisOperand = 0;
    int x = ControlX + positions[11].x;
    int y = ControlY + positions[11].y - menu_height;
    int height = vitems[163].h + 2;

    if (menu_height < video_popup_small.origh) {
        menu_height += 10;
    }

    TransTexturedSpriteAlpha(&video_popup_small, x << 4, y << 4, video_popup_small.origw << 4, menu_height << 4, 128,
            128, 128, 0, 0, video_popup_small.origw << 4, video_popup_small.origh << 4, 652050, 127);

    SetScissor(x + 5, y + 5, x + 27, y + menu_height - 5);

    y += 5;

    if (x < pointer.posx && x + 32 > pointer.posx) {
        if (y < pointer.posy && y + menu_height > pointer.posy) {
            for (i = 0; i < 5; i++) {
                if (pointer.posy < i * height + y) {
                    continue;
                }
                if (pointer.posy > i * height + y + height) {
                    continue;
                }
                thisOperand = i;

                check_gravity_against_pointer(pointer.posx, i * height + y, 0, 12);

                RectPacketShaded(x << 4, (i * height + y) << 4, (x + 27) << 4, ((i + 1) * height + y) << 4, 652050, 32,
                        32, 32, 32, 32, 32, 32, 32);

                if (paddata.OFFJOYRb && menu_height > video_popup_small.origh) {
                    SoundFXPlay(15);
                    preset_changed = 0;
                    video_changed = 1;
                    curr_Operand = thisOperand;
                    equation->operand[curr_equation] = curr_Operand;

                    if (curr_Operand == 0) {
                        equation->equ[curr_equation + 1].SourceVarNr = 0;
                        equation->equ[curr_equation + 1].value1 = 0.0f;
                        equation->equ[curr_equation + 1].value2 = 0.0f;
                    }

                    preset_nr = -1;
                    Trigger_operand_window();
                }
                break;
            }
        }
    }
    SetScissor(0, 0, 639, 199);
}

/*
================
Show_Values

Draws the bars of the current term's values and changes them with the pad's left and right
================
*/
void Show_Values(void)
{
    int type;
    char s[32];
    float percent = 0.0f;
    float old_fig = 0.0f;

    FontColour(&mainfont, 80, 80, 80);

    if (Get_source_var_type(curr_Variable) == 4) {
        switch (VIDEO_TYPE) {
        case 4:
            Get_object_target_min_max(curr_Target, &Vmin1, &Vmax1, &type);
            break;
        case 5:
            Get_light_target_min_max(curr_Target, &Vmin1, &Vmax1, &type);
            break;
        case 6:
            Get_dve_target_min_max(curr_Target, &Vmin1, &Vmax1, &type);
            break;
        case 7:
            Get_camera_target_min_max(curr_Target, &Vmin1, &Vmax1, &type);
            break;
        }
        if (type == 1) {
            step1 = 1.0f;
        } else {
            step1 = (Vmax1 - Vmin1) / 1000.0f;
        }
        if (ControlX + positions[12].x < pointer.posx && ControlY + positions[12].y < pointer.posy
                && ControlX + positions[12].x + positions[12].w > pointer.posx
                && ControlY + positions[12].y + positions[12].h > pointer.posy) {
            if (paddata.PADLright) {
                Vaccel++;
                if (Vaccel % 15 == 0) {
                    Vfactor++;
                }
                if ((Vaccel % 10 == 0 || Vaccel == 1 || Vfactor >= 2) && equation->equ[curr_equation].value1 < Vmax1) {
                    SoundFXPlay(15);
                    preset_changed = 0;
                    preset_nr = -1;

                    video_changed = 1;
                    old_fig = equation->equ[curr_equation].value1;
                    equation->equ[curr_equation].value1 += step1;

                    if (old_fig < 0.0f && equation->equ[curr_equation].value1 > 0.0f) {
                        equation->equ[curr_equation].value1 = 0.0f;
                    } else if (old_fig > 0.0f && equation->equ[curr_equation].value1 < 0.0f) {
                        equation->equ[curr_equation].value1 = 0.0f;
                    }
                }
                if (equation->equ[curr_equation].value1 > Vmax1) {
                    equation->equ[curr_equation].value1 = Vmax1;
                }
            } else if (paddata.PADLleft) {
                Vaccel++;
                if (Vaccel % 15 == 0) {
                    Vfactor++;
                }
                if ((Vaccel % 10 == 0 || Vaccel == 1 || Vfactor >= 2)
                        && equation->equ[curr_equation].value1 > Vmin1) {
                    SoundFXPlay(15);
                    preset_changed = 0;
                    preset_nr = -1;

                    video_changed = 1;
                    old_fig = equation->equ[curr_equation].value1;
                    equation->equ[curr_equation].value1 -= step1;

                    if (old_fig < 0.0f && equation->equ[curr_equation].value1 > 0.0f) {
                        equation->equ[curr_equation].value1 = 0.0f;
                    } else if (old_fig > 0.0f && equation->equ[curr_equation].value1 < 0.0f) {
                        equation->equ[curr_equation].value1 = 0.0f;
                    }
                }
                if (equation->equ[curr_equation].value1 < Vmin1) {
                    equation->equ[curr_equation].value1 = Vmin1;
                }
            }
            check_gravity_against_pointer(pointer.posx, ControlY + positions[12].y, 0, positions[12].h);
        }

        if (type == 1 || (Vmin1 >= 0.0f && Vmax1 >= 0.0f)) {
            DrawRectCol((ControlX + positions[12].x) << 4, (ControlY + positions[12].y) << 4,
                    (ControlX + positions[12].x + positions[12].w) << 4,
                    (ControlY + positions[12].y + positions[12].h) << 4, 652000, 128, 0, 0, 128, 0, 0, 128, 0, 0, 128,
                    0, 0, 64, 64);
        } else {
            DrawRectCol((ControlX + positions[12].x) << 4, (ControlY + positions[12].y) << 4,
                    (ControlX + positions[12].x + positions[12].w / 2) << 4,
                    (ControlY + positions[12].y + positions[12].h) << 4, 652000, 0, 0, 128, 0, 0, 128, 0, 0, 128, 0, 0,
                    128, 64, 64);
            DrawRectCol((ControlX + positions[12].x + positions[12].w / 2) << 4, (ControlY + positions[12].y) << 4,
                    (ControlX + positions[12].x + positions[12].w) << 4,
                    (ControlY + positions[12].y + positions[12].h) << 4, 652000, 128, 0, 0, 128, 0, 0, 128, 0, 0, 128,
                    0, 0, 64, 46);
        }

        percent = equation->equ[curr_equation].value1;

        if (type == 1) {
            sprintf(s, "%s : %d", VideoTranslate(121), (int) percent);
        } else {
            sprintf(s, "%s : %0.3f", VideoTranslate(121), percent);
        }

        draw_slider_bar(s, positions[12].x + ControlX, positions[12].y + ControlY, Vmin1, Vmax1, step1,
                equation->equ[curr_equation].value1, 0);
    }

    if (Get_source_var_type(curr_Variable) == 1) {
        Get_Variable_min_max(curr_Target, &Vmin1, &Vmax1, &Vmin2, &Vmax2);
        step1 = (Vmax1 - Vmin1) / 10000.0f;
        DrawRectCol((ControlX + positions[12].x) << 4, (ControlY + positions[12].y) << 4,
                (ControlX + positions[12].x + positions[12].w / 2) << 4,
                (ControlY + positions[12].y + positions[12].h) << 4, 652000, 0, 0, 128, 0, 0, 128, 0, 0, 128, 0, 0, 128,
                64, 64);
        DrawRectCol((ControlX + positions[12].x + positions[12].w / 2) << 4, (ControlY + positions[12].y) << 4,
                (ControlX + positions[12].x + positions[12].w) << 4,
                (ControlY + positions[12].y + positions[12].h) << 4, 652000, 128, 0, 0, 128, 0, 0, 128, 0, 0, 128, 0, 0,
                64, 64);

        percent = equation->equ[curr_equation].value1;
        sprintf(s, "%s : %0.3f", VideoTranslate(122), percent);
        draw_slider_bar(s, positions[12].x + ControlX, positions[12].y + ControlY, Vmin1, Vmax1, step1,
                equation->equ[curr_equation].value1, 0);

        switch (VIDEO_TYPE) {
        case 4:
            Get_object_target_min_max(curr_Target, &Vmin2, &Vmax2, &type);
            break;
        case 5:
            Get_light_target_min_max(curr_Target, &Vmin2, &Vmax2, &type);
            break;
        case 6:
            Get_dve_target_min_max(curr_Target, &Vmin2, &Vmax2, &type);
            break;
        case 7:
            Get_camera_target_min_max(curr_Target, &Vmin2, &Vmax2, &type);
            break;
        }
        step2 = (Vmax2 - Vmin2) / 10000.0f;

        if (Vmin2 != 0.0f) {
            DrawRectCol((ControlX + positions[13].x) << 4, (ControlY + positions[13].y) << 4,
                    (ControlX + positions[13].x + positions[13].w / 2) << 4,
                    (ControlY + positions[13].y + positions[13].h) << 4, 652000, 0, 0, 128, 0, 0, 128, 0, 0, 128, 0, 0,
                    128, 64, 64);
            DrawRectCol((ControlX + positions[13].x + positions[13].w / 2) << 4, (ControlY + positions[13].y) << 4,
                    (ControlX + positions[13].x + positions[13].w) << 4,
                    (ControlY + positions[13].y + positions[13].h) << 4, 652000, 128, 0, 0, 128, 0, 0, 128, 0, 0, 128,
                    0, 0, 64, 46);
        } else {
            DrawRectCol((ControlX + positions[13].x) << 4, (ControlY + positions[13].y) << 4,
                    (ControlX + positions[13].x + positions[12].w) << 4,
                    (ControlY + positions[13].y + positions[13].h) << 4, 652000, 128, 0, 0, 128, 0, 0, 128, 0, 0, 128,
                    0, 0, 64, 64);
        }

        percent = equation->equ[curr_equation].value2;
        sprintf(s, "%s : %0.3f", VideoTranslate(123), percent);

        draw_slider_bar(s, positions[13].x + ControlX, positions[13].y + ControlY, Vmin2, Vmax2, step2,
                equation->equ[curr_equation].value2, 0);

        if (ControlX + positions[12].x < pointer.posx && ControlY + positions[12].y < pointer.posy
                && ControlX + positions[12].x + positions[12].w > pointer.posx
                && ControlY + positions[12].y + positions[12].h > pointer.posy) {
            if (paddata.PADLright) {
                Vaccel++;
                if (Vaccel % 15 == 0) {
                    Vfactor++;
                }
                if ((Vaccel % 10 == 0 || Vaccel == 1 || Vfactor >= 2) && equation->equ[curr_equation].value1 < Vmax1) {
                    SoundFXPlay(15);
                    preset_changed = 0;
                    preset_nr = -1;

                    video_changed = 1;
                    old_fig = equation->equ[curr_equation].value1;
                    equation->equ[curr_equation].value1 += Vfactor * step1;

                    if (old_fig < 0.0f && equation->equ[curr_equation].value1 > 0.0f) {
                        equation->equ[curr_equation].value1 = 0.0f;
                    } else if (old_fig > 0.0f && equation->equ[curr_equation].value1 < 0.0f) {
                        equation->equ[curr_equation].value1 = 0.0f;
                    }
                }
                if (equation->equ[curr_equation].value1 > Vmax1) {
                    equation->equ[curr_equation].value1 = Vmax1;
                }
            } else if (paddata.PADLleft) {
                Vaccel++;
                if (Vaccel % 15 == 0) {
                    Vfactor++;
                }
                if ((Vaccel % 10 == 0 || Vaccel == 1 || Vfactor >= 2)
                        && equation->equ[curr_equation].value1 > Vmin1) {
                    SoundFXPlay(15);
                    preset_changed = 0;
                    preset_nr = -1;

                    video_changed = 1;
                    old_fig = equation->equ[curr_equation].value1;
                    equation->equ[curr_equation].value1 -= Vfactor * step1;

                    if (old_fig < 0.0f && equation->equ[curr_equation].value1 > 0.0f) {
                        equation->equ[curr_equation].value1 = 0.0f;
                    } else if (old_fig > 0.0f && equation->equ[curr_equation].value1 < 0.0f) {
                        equation->equ[curr_equation].value1 = 0.0f;
                    }
                }
                if (equation->equ[curr_equation].value1 < Vmin1) {
                    equation->equ[curr_equation].value1 = Vmin1;
                }
            }
            check_gravity_against_pointer(pointer.posx, ControlY + positions[12].y, 0, positions[12].h);
        } else if (ControlX + positions[13].x < pointer.posx && ControlY + positions[13].y < pointer.posy
                && ControlX + positions[13].x + positions[13].w > pointer.posx
                && ControlY + positions[13].y + positions[13].h > pointer.posy) {
            if (paddata.PADLright) {
                Vaccel++;
                if (Vaccel % 15 == 0) {
                    Vfactor++;
                }
                if ((Vaccel % 10 == 0 || Vaccel == 1 || Vfactor >= 2)
                        && equation->equ[curr_equation].value2 < Vmax2) {
                    SoundFXPlay(15);
                    preset_changed = 0;
                    preset_nr = -1;

                    video_changed = 1;
                    old_fig = equation->equ[curr_equation].value2;
                    equation->equ[curr_equation].value2 += Vfactor * step2;
                    if (old_fig < 0.0f && equation->equ[curr_equation].value2 > 0.0f) {
                        equation->equ[curr_equation].value2 = 0.0f;
                    } else if (old_fig > 0.0f && equation->equ[curr_equation].value2 < 0.0f) {
                        equation->equ[curr_equation].value2 = 0.0f;
                    }
                }
                if (equation->equ[curr_equation].value2 > Vmax2) {
                    equation->equ[curr_equation].value2 = Vmax2;
                }
            } else if (paddata.PADLleft) {
                Vaccel++;
                if (Vaccel % 15 == 0) {
                    Vfactor++;
                }
                if ((Vaccel % 10 == 0 || Vaccel == 1 || Vfactor >= 2)
                        && equation->equ[curr_equation].value2 > Vmin2) {
                    SoundFXPlay(15);
                    preset_changed = 0;
                    preset_nr = -1;

                    video_changed = 1;
                    old_fig = equation->equ[curr_equation].value2;
                    equation->equ[curr_equation].value2 -= Vfactor * step2;
                    if (old_fig < 0.0f && equation->equ[curr_equation].value2 > 0.0f) {
                        equation->equ[curr_equation].value2 = 0.0f;
                    } else if (old_fig > 0.0f && equation->equ[curr_equation].value2 < 0.0f) {
                        equation->equ[curr_equation].value2 = 0.0f;
                    }
                }
                if (equation->equ[curr_equation].value2 < Vmin2) {
                    equation->equ[curr_equation].value2 = Vmin2;
                }
            }
            check_gravity_against_pointer(pointer.posx, ControlY + positions[13].y, 0, positions[13].h);
        }
    }
    FontColour(&mainfont, 128, 128, 128);
}

/*
================
Process_object_menu

The menu of the targets: slides it out, draws it, changes tabs, scrolls, and takes the target that is clicked
================
*/
void Process_object_menu(void)
{
    int i;
    int thisTarget = 0;
    int x = ControlX + positions[7].x;
    int y = ControlY + positions[7].y - menu_height;
    int ss;

    if (menu_height < 120) {
        menu_height += 10;
    }

    TransTexturedSpriteAlpha(&video_popup_left, x << 4, y << 4, video_popup_left.origw << 4, menu_height << 4, 128, 128,
            128, 0, 0, video_popup_left.origw << 4, video_popup_left.origh << 4, 652050, 127);

    RectPacketShaded((x + 7) << 4, (y + 4) << 4, (x + video_popup_left.origw - 7) << 4, (y + 17) << 4, 652050, 32, 32,
            32, 32, 32, 32, 128, 128);
    FontColour(&mainfont, 128, 128, 0);
    FontCentre(&mainfont, vidsubmenu[curr_sub_menu].sub_menu_name, x, x + video_popup_left.origw, y + 3, 652100, 1.0f,
            0);
    FontColour(&mainfont, 0, 0, 0);

    TexturedSpritePacket(FontTex, (x + 8) << 4, (y + 7) << 4, vitems[156].w << 4, vitems[156].h << 4, 128, 128, 0,
            vitems[156].x << 4, vitems[156].y << 4, (vitems[156].x + vitems[156].w) << 4,
            (vitems[156].y + vitems[156].h) << 4, 652050);

    TexturedSpritePacket(FontTex, (x + video_popup_left.origw - 23) << 4, (y + 7) << 4, vitems[156].w << 4,
            vitems[156].h << 4, 128, 128, 0, (vitems[156].x + vitems[156].w) << 4, vitems[156].y << 4,
            vitems[156].x << 4, (vitems[156].y + vitems[156].h) << 4, 652050);

    if (y < pointer.posy && y + 14 + vitems[156].h > pointer.posy) {
        if (x < pointer.posx && x + 18 + vitems[156].w > pointer.posx) {
            check_gravity_against_pointer(x, y, vitems[156].w + 16, vitems[156].h + 15);

            if (paddata.OFFJOYRb) {
                SoundFXPlay(15);
                scroll_y = 0;
                if (curr_sub_menu_idx > 0) {
                    curr_sub_menu_idx--;
                    curr_sub_menu = vidmenu[curr_menu].sub_menu[curr_sub_menu_idx];
                } else {
                    for (i = 4; i >= 0; i--) {
                        if (vidmenu[curr_menu].sub_menu[i] != -1) {
                            curr_sub_menu_idx = i;
                            curr_sub_menu = vidmenu[curr_menu].sub_menu[i];
                            break;
                        }
                    }
                }
            }
        }

        if (x + video_popup_left.origw - 28 < pointer.posx
                && x + video_popup_left.origw + vitems[156].w > pointer.posx) {
            check_gravity_against_pointer(x + video_popup_left.origw - 32, y, vitems[156].w + 16, vitems[156].h + 14);

            if (paddata.OFFJOYRb) {
                SoundFXPlay(15);
                scroll_y = 0;
                if (curr_sub_menu_idx < 4) {
                    curr_sub_menu_idx++;

                    if (vidmenu[curr_menu].sub_menu[curr_sub_menu_idx] == -1) {
                        curr_sub_menu_idx = 0;
                    }

                    curr_sub_menu = vidmenu[curr_menu].sub_menu[curr_sub_menu_idx];
                } else {
                    curr_sub_menu_idx = 0;
                    curr_sub_menu = vidmenu[curr_menu].sub_menu[curr_sub_menu_idx];
                }
            }
        }
    }

    y += 17;
    SetScissor(x + 5, y, x + video_popup_left.origw - 5, y + menu_height - 20);

    for (i = 0; i < 25; i++) {
        if (vidsubmenu[curr_sub_menu].sub_menu[i] != -1) {
            FontCentre(&mainfont, object_target_name_list[vidsubmenu[curr_sub_menu].sub_menu[i]], x,
                    x + video_popup_left.origw, i * 12 + y + scroll_y - 2, 652100, 1.0f, 0);
        }

        if (menu_height < i * 12 + 12 + scroll_y) {
            break;
        }
    }

    if (paddata.ONPADLright) {
        SoundFXPlay(15);
        if (curr_sub_menu_idx < 4) {
            curr_sub_menu_idx++;

            if (vidmenu[curr_menu].sub_menu[curr_sub_menu_idx] == -1) {
                curr_sub_menu_idx = 0;
            }
            curr_sub_menu = vidmenu[curr_menu].sub_menu[curr_sub_menu_idx];
        } else {
            curr_sub_menu_idx = 0;
            curr_sub_menu = vidmenu[curr_menu].sub_menu[curr_sub_menu_idx];
        }
    }

    if (paddata.ONPADLleft) {
        SoundFXPlay(15);
        if (curr_sub_menu_idx > 0) {
            curr_sub_menu_idx--;
            curr_sub_menu = vidmenu[curr_menu].sub_menu[curr_sub_menu_idx];
        } else {
            for (i = 4; i >= 0; i--) {
                if (vidmenu[curr_menu].sub_menu[i] != -1) {
                    curr_sub_menu_idx = i;
                    curr_sub_menu = vidmenu[curr_menu].sub_menu[i];
                    break;
                }
            }
        }
    }

    if (x < pointer.posx && x + video_popup_left.origw > pointer.posx) {
        if (y < pointer.posy && y + menu_height > pointer.posy) {
            for (i = 0; i < menu_height / 12; i++) {
                if (pointer.posy < i * 12 + y) {
                    continue;
                }
                if (pointer.posy > i * 12 + y + 12) {
                    continue;
                }
                if (vidsubmenu[curr_sub_menu].sub_menu[i] != -1) {
                    thisTarget = vidsubmenu[curr_sub_menu].sub_menu[i];

                    check_gravity_against_pointer(pointer.posx, i * 12 + y, 0, 12);
                    RectPacketShaded(x << 4, (i * 12 + y) << 4, (x + video_popup_left.origw - 5) << 4,
                            (i * 12 + y + 12) << 4, 652050, 32, 32, 32, 32, 32, 32, 32, 32);

                    if (paddata.OFFJOYRb) {
                        SoundFXPlay(15);

                        if (abs(scroll_y) / 12 + thisTarget < End_Target) {
                            curr_Target = abs(scroll_y) / 12 + thisTarget;

                            if (equation) {
                                equation = NULL;
                            }
                            curr_equation = 0;

                            equation = GetEquation(current_video_track, the_object_nr, curr_Target);
                            equation->DestVarNr = curr_Target;
                            curr_Variable = equation->equ[curr_equation].SourceVarNr;
                            curr_Operand = equation->operand[curr_equation];

                            switch (VIDEO_TYPE) {
                            case 4:
                                Get_object_target_min_max(curr_Target, &Vmin1, &Vmax1, &ss);
                                break;
                            case 5:
                                Get_light_target_min_max(curr_Target, &Vmin1, &Vmax1, &ss);
                                break;
                            case 6:
                                Get_dve_target_min_max(curr_Target, &Vmin1, &Vmax1, &ss);
                                break;
                            case 7:
                                Get_camera_target_min_max(curr_Target, &Vmin1, &Vmax1, &ss);
                                break;
                            }

                            if (Vmax1 == 1.0f && Vmin1 == 0.0f) {
                                curr_var_menu = 5;
                                curr_var_sub_menu_idx = 4;
                                curr_var_sub_menu = vidmenu[curr_var_menu].sub_menu[curr_var_sub_menu_idx];

                                if (equation->equ[curr_equation].SourceVarNr == 0) {
                                    curr_Variable = 55;
                                    equation->equ[curr_equation].SourceVarNr = curr_Variable;
                                }

                                if (equation->equ[curr_equation].SourceVarNr == 56
                                        && equation->equ[curr_equation].value1 == 1.0f) {
                                    curr_Variable = 54;
                                    equation->equ[curr_equation].SourceVarNr = curr_Variable;
                                }
                            } else {
                                curr_var_menu = 4;
                                curr_var_sub_menu_idx = 4;
                                curr_var_sub_menu = vidmenu[curr_var_menu].sub_menu[curr_var_sub_menu_idx];

                                if (curr_Variable == 0) {
                                    curr_Variable = 56;
                                    equation->equ[curr_equation].value1 = Vmin1 > 0.0f ? Vmin1 : 0.0f;
                                }

                                equation->equ[curr_equation].SourceVarNr = curr_Variable;

                                // NOTE: three of these arms leave the value as it is
                                if (VIDEO_TYPE == 5 && Vmin1 >= 0.0f) {
                                    equation->equ[curr_equation].value1 = equation->equ[curr_equation].value1;
                                } else if (VIDEO_TYPE == 5 && Vmin1 < 0.0f) {
                                    equation->equ[curr_equation].value1 = equation->equ[curr_equation].value1;
                                } else if (curr_Target == 16 || curr_Target == 17 || curr_Target == 18) {
                                    if (equation->equ[curr_equation].value1 < 0.0f) {
                                        equation->equ[curr_equation].value1 =
                                                equation->equ[curr_equation].value1 < 1.0f
                                                ? equation->equ[curr_equation].value1 : 1.0f;
                                    } else if (equation->equ[curr_equation].value1 > 0.0f
                                            && equation->equ[curr_equation].value1 < 1.0f) {
                                        equation->equ[curr_equation].value1 =
                                                equation->equ[curr_equation].value1 > 0.0f
                                                ? equation->equ[curr_equation].value1 : 0.0f;
                                    } else {
                                        equation->equ[curr_equation].value1 =
                                                equation->equ[curr_equation].value1 > 1.0f
                                                ? equation->equ[curr_equation].value1 : 1.0f;
                                    }
                                } else if (curr_Target == 8 && VIDEO_TYPE == 4
                                        && equation->equ[curr_equation].value1 == 0.0f) {
                                    equation->equ[curr_equation].value1 = 127.0f;
                                } else {
                                    equation->equ[curr_equation].value1 = equation->equ[curr_equation].value1;
                                }
                            }

                            preset_nr = -1;
                            Trigger_Object_window();
                        }
                        break;
                    }
                }
            }
        }
    }
    SetScissor(0, 0, 639, 199);
}

/*
================
Show_variables

Shows the current term: its operand, number and variable
================
*/
void Show_variables(void)
{
    char s[64];

    if (!equation) {
        return;
    }
    if (curr_equation < 5) {
        TexturedSpritePacket(FontTex, (ControlX + positions[11].x) << 4, (ControlY + positions[11].y + 2) << 4,
                vitems[operand_signs[curr_Operand].idx].w << 4, vitems[operand_signs[curr_Operand].idx].h << 4, 128,
                128, 128, vitems[operand_signs[curr_Operand].idx].x << 4,
                vitems[operand_signs[curr_Operand].idx].y << 4,
                (vitems[operand_signs[curr_Operand].idx].x + vitems[operand_signs[curr_Operand].idx].w) << 4,
                (vitems[operand_signs[curr_Operand].idx].y + vitems[operand_signs[curr_Operand].idx].h) << 4, 652000);
    }

    sprintf(s, "%d: %s", curr_equation + 1, variables_list[equation->equ[curr_equation].SourceVarNr]);
    FontDraw(&mainfont, s, ControlX + positions[9].x, ControlY + positions[9].y, 652000, 1.0f, 0);
}

/*
================
Show_Object_Target_variables

Shows the name of the target
================
*/
void Show_Object_Target_variables(void)
{
    int x;

    SetScissor(positions[7].x + ControlX, positions[7].y + ControlY, positions[7].x + positions[7].w + ControlX,
            positions[7].y + ControlY + positions[7].h);
    x = positions[7].x + ControlX;
    FontDraw(&mainfont, object_target_name_list[curr_Target], x, positions[7].y + ControlY, 652000, 1.0f, 0);

    SetScissor(0, 0, 639, 199);
}

/*
================
Show_video_riff_name

Shows the name of the video riff
================
*/
void Show_video_riff_name(void)
{
    FontDraw(&mainfont, video_riff_name, positions[3].x + ControlX, positions[3].y + ControlY, 652000, 1.0f, 0);
}

/*
================
Show_Preset_bar

Draws the bar of the presets
================
*/
void Show_Preset_bar(void)
{
    float curr_preset;
    int move_dist = positions[5].w / MAX_PRESETS;

    if (preset_nr == -1) {
        curr_preset = 0.0f;
    } else {
        curr_preset = preset_nr;
    }
    draw_slider_bar2(VideoTranslate(126), positions[5].x + ControlX, positions[5].y + ControlY, 0.0f, MAX_PRESETS,
            move_dist, curr_preset, 0);
}

/*
================
Draw_The_Video_Popup

Draws the window
================
*/
void Draw_The_Video_Popup(void)
{
    AlphaSendToVRAM(&video_popup);
    TransTexturedSpriteAlpha(&video_popup, ControlX << 4, ControlY << 4, video_popup.origw << 4, video_popup.origh << 4,
            128, 128, 128, 0, 0, video_popup.origw << 4, video_popup.origh << 4, 652000, 128);
    AlphaFreeVRAM(&video_popup);
}

/*
================
SetFullScreen

Hides the window or shows it again
================
*/
void SetFullScreen(void)
{
    if (Object_menu_out || operand_menu_out || Variable_menu_out) {
        return;
    }
    fullscreen = !fullscreen;
    SoundFXPlay(15);
}

/*
================
draw_video_icons

Draws a cell's icon
================
*/
void draw_video_icons(MENU *menu, CELL *cell)
{
    int i;

    i = (int) cell->dataptr1;
    TexturedSpritePacket(FontTex, cell->x << 4, cell->y << 4, vitems[i].w << 4, vitems[i].h << 4, 128, 128, 128,
            vitems[i].x << 4, vitems[i].y << 4, (vitems[i].x + vitems[i].w) << 4, (vitems[i].y + vitems[i].h) << 4,
            652000);
}

/*
================
obj_ok

Leaves the editor and keeps the changes: in a new riff, or in the one that was opened
================
*/
void obj_ok(void)
{
    RIFF *video_riff;

    if (fullscreen) {
        return;
    }
    if (Object_menu_out || operand_menu_out || Variable_menu_out) {
        return;
    }
    if (Variable_menu_out) {
        Trigger_Variable_window();
    }
    if (operand_menu_out) {
        Trigger_operand_window();
    }
    if (Object_menu_out) {
        Trigger_Object_window();
    }
    clear_undo_buffers(1, 1);

    render_copy_pos(999, orig_video_track);
    render_clear_pos(999);

    if (!orig_riff) {
        switch (VIDEO_TYPE) {
        case 4:
            video_riff = add_to_video_palette(0, 1, video_riff_name, 4);
            break;
        case 5:
            video_riff = add_to_video_palette(0, 1, video_riff_name, 5);
            break;
        case 6:
            video_riff = add_to_video_palette(0, 1, video_riff_name, 6);
            break;
        case 7:
            video_riff = add_to_video_palette(0, 1, video_riff_name, 7);
            break;
        }
        video_riff->data = video_ptr;
        create_column->riff[create_pos] = video_riff;

        if (create_column == create_header->last_column) {
            expand_track(create_header, 0);
        }
        pointer.data_store = video_riff;
    } else {
        switch (VIDEO_TYPE) {
        case 4:
            render_replace_pointer(1, orig_video_ptr, video_ptr);
            break;
        case 5:
            render_replace_pointer(2, orig_video_ptr, video_ptr);
            break;
        case 6:
            render_replace_pointer(3, orig_video_ptr, video_ptr);
            break;
        case 7:
            render_replace_pointer(4, orig_video_ptr, video_ptr);
            break;
        }
        free(orig_video_ptr);

        orig_riff->data = video_ptr;
        pointer.data_store = orig_riff;
    }

    SS_stop_song();
    playing = 0;
    LastSongPos = -1;
    play_bar = 0;

    SoundFXPlay(16);
    update_pointer_pos(prev_posx, prev_posy);
    gamemode = menu_loop;
}

/*
================
vid_cancel

Leaves the editor without the changes
================
*/
void vid_cancel(void)
{
    render_clear_pos(999);
    free(video_ptr);
    pointer.data_store = orig_riff;

    SS_stop_song();
    playing = 0;
    LastSongPos = -1;
    play_bar = 0;

    SoundFXPlay(17);
    update_pointer_pos(prev_posx, prev_posy);
    gamemode = menu_loop;
}

/*
================
set_vid_foc

The player stays in the editor after all
================
*/
void set_vid_foc(void)
{
    obj_menu->focus = 1;
}

/*
================
obj_cancel

The cancel button. When something was changed, it asks first
================
*/
void obj_cancel(void)
{
    if (fullscreen) {
        return;
    }
    if (Object_menu_out || operand_menu_out || Variable_menu_out) {
        return;
    }
    if (Variable_menu_out) {
        Trigger_Variable_window();
    }
    if (operand_menu_out) {
        Trigger_operand_window();
    }
    if (Object_menu_out) {
        Trigger_Object_window();
    }
    obj_menu->focus = 0;

    if (video_changed || preset_changed) {
        show_message(VideoTranslate(127), 1, 1, -1, -1, set_vid_foc, vid_cancel);
        return;
    }
    vid_cancel();
}

/*
================
Check_video_gravity

Lets the bars attract the pointer and sets the one that is clicked
================
*/
void Check_video_gravity(void)
{
    if (message.message_up == 1) {
        return;
    }
    if (ControlX + positions[5].x < pointer.posx && ControlX + positions[5].x + positions[5].w > pointer.posx) {
        if (ControlY + positions[5].y < pointer.posy && ControlY + positions[5].y + positions[5].h > pointer.posy) {
            check_gravity_against_pointer(pointer.posx, ControlY + positions[5].y, 0, 12);
            if (paddata.OFFJOYRb) {
                Preset_set();
            }
        }
    }

    if (ControlX + positions[12].x < pointer.posx && ControlX + positions[12].x + positions[12].w > pointer.posx) {
        if (ControlY + positions[12].y < pointer.posy && ControlY + positions[12].y + positions[12].h > pointer.posy) {
            check_gravity_against_pointer(pointer.posx, ControlY + positions[12].y, 0, 12);
            if (paddata.OFFJOYRb) {
                Value_one_set();
            }
        }
    }
    if (ControlX + positions[13].x < pointer.posx && ControlX + positions[13].x + positions[13].w > pointer.posx) {
        if (ControlY + positions[13].y < pointer.posy && ControlY + positions[13].y + positions[13].h > pointer.posy) {
            check_gravity_against_pointer(pointer.posx, ControlY + positions[13].y, 0, 12);
            if (paddata.OFFJOYRb) {
                Value_two_set();
            }
        }
    }
}

/*
================
obj_loop

The editor, once a frame
================
*/
void obj_loop(void)
{
    char old_fullscreen;

    FontColour(&mainfont, 0, 0, 0);

    if (message.message_up) {
        obj_menu->focus = 0;
    } else {
        obj_menu->focus = 1;
    }
    old_fullscreen = fullscreen;
    process_menu(obj_menu, 1, &paddata);

    if (fullscreen == 0) {
        Draw_The_Video_Popup();
        Check_video_gravity();

        if ((obj_menu->Present_cell == Var_cell || obj_menu->Present_cell == Oper_cell)
                && (Object_menu_out == 0 && Variable_menu_out == 0 && operand_menu_out == 0)) {
            Show_equation_summary();
            if (paddata.ONPADLleft) {
                if (curr_equation > 0) {
                    curr_equation--;
                    curr_Variable = equation->equ[curr_equation].SourceVarNr;
                    curr_Operand = equation->operand[curr_equation];
                }
            }
            if (paddata.ONPADLright) {
                if (curr_equation < 5) {
                    curr_equation++;
                    curr_Variable = equation->equ[curr_equation].SourceVarNr;
                    curr_Operand = equation->operand[curr_equation];
                }
            }
        }

        if (obj_menu->Present_cell && message.message_up == 0) {
            if (obj_menu->Present_cell->action == obj_cancel) {
                strcpy(the_hint[0], Translate(41));
            } else if (obj_menu->Present_cell->action == obj_ok) {
                strcpy(the_hint[0], Translate(40));
            } else if (obj_menu->Present_cell->action == SetFullScreen) {
                strcpy(the_hint[0], Translate(307));
            } else if (obj_menu->Present_cell->action == obj_dec_preset) {
                strcpy(the_hint[0], VideoTranslate(129));
            } else if (obj_menu->Present_cell->action == obj_inc_preset) {
                strcpy(the_hint[0], VideoTranslate(128));
            } else if (obj_menu->Present_cell->action == obj_dec_value1) {
                strcpy(the_hint[0], VideoTranslate(129));
            } else if (obj_menu->Present_cell->action == obj_inc_value1) {
                strcpy(the_hint[0], VideoTranslate(128));
            } else if (obj_menu->Present_cell->action == obj_inc_value2) {
                strcpy(the_hint[0], VideoTranslate(128));
            } else if (obj_menu->Present_cell->action == obj_dec_value2) {
                strcpy(the_hint[0], VideoTranslate(129));
            } else if (obj_menu->Present_cell->action == Trigger_Object_window) {
                strcpy(the_hint[0], VideoTranslate(130));
            } else if (obj_menu->Present_cell->action == Trigger_Variable_window) {
                strcpy(the_hint[0], VideoTranslate(130));
            } else if (obj_menu->Present_cell->action == Trigger_operand_window) {
                strcpy(the_hint[0], VideoTranslate(130));
            } else if (obj_menu->Present_cell->action == obj_window2_r) {
                strcpy(the_hint[0], VideoTranslate(129));
            } else if (obj_menu->Present_cell->action == obj_window2_L) {
                strcpy(the_hint[0], VideoTranslate(128));
            }
        }
        if (Object_menu_out && paddata.OFFPADRup) {
            Trigger_Object_window();
        }
        if (Variable_menu_out && paddata.OFFPADRup) {
            Trigger_Variable_window();
        }
        if (operand_menu_out && paddata.OFFPADRup) {
            Trigger_operand_window();
        }
        if (Object_menu_out) {
            Process_object_menu();
        }
        if (Variable_menu_out) {
            Process_variable_menu();
        }
        if (operand_menu_out) {
            Process_operand_menu();
        }
        Show_variables();
        FontColour(&mainfont, 128, 128, 128);
        Show_Values();
        FontColour(&mainfont, 0, 0, 0);

        Show_video_riff_name();
        Show_Preset_bar();
        Show_Object_Target_variables();

        update_pointer();

        if (paddata.OFFJOYRb || paddata.OFFPADLright || paddata.OFFPADLleft) {
            Vaccel = 0;
            Vfactor = 0;
        }
    } else if (fullscreen && old_fullscreen) {
        if (paddata.OFFJOYLb || paddata.OFFJOYRb || paddata.OFFPADL1 || paddata.OFFPADL2 || paddata.OFFPADR1
                || paddata.OFFPADR2 || paddata.OFFPADRup || paddata.OFFPADRdown || paddata.OFFPADRleft
                || paddata.OFFPADRright || paddata.OFFPADselect || paddata.OFFPADLup || paddata.OFFPADLdown
                || paddata.OFFPADLleft || paddata.OFFPADLright || paddata.OFFPADstart) {
            SoundFXPlay(15);
            SetFullScreen();
        }
    }
    // play the riff's bar over and over
    if (play_bar == 1 && create_pos - 1 < ss_vb_update.song_position) {
        SS_stop_song();
        SS_normal_play();
        SS_play_song(create_pos - 1);
    }

    SetScissor(0, 0, 639, 199);
}

/*
================
actually_inc_preset

Takes the next preset
================
*/
void actually_inc_preset(void)
{
    preset_changed = 1;
    video_changed = 0;
    if (preset_nr < MAX_PRESETS - 1) {
        SoundFXPlay(15);
        preset_nr++;
        switch (VIDEO_TYPE) {
        case 4:
            obj_change_style();
            break;
        case 5:
            lig_change_style();
            break;
        case 6:
            eff_change_style();
            break;
        case 7:
            cam_change_style();
            break;
        }
        if (equation) {
            equation = NULL;
        }

        curr_Target = 1;
        curr_equation = 0;
        curr_Operand = 0;
        Start_var = 1;
        End_var = 57;

        equation = GetEquation(current_video_track, the_object_nr, curr_Target);
        curr_Variable = equation->equ[curr_equation].SourceVarNr;

        if (Vmax1 == 1.0f && Vmin1 == 0.0f) {
            curr_var_menu = 5;
            curr_var_sub_menu_idx = 4;
            curr_var_sub_menu = vidmenu[curr_var_menu].sub_menu[curr_var_sub_menu_idx];

            if (equation->equ[curr_equation].SourceVarNr == 56 && equation->equ[curr_equation].value1 == 0.0f) {
                curr_Variable = 55;
                equation->equ[curr_equation].SourceVarNr = curr_Variable;
            }

            if (equation->equ[curr_equation].SourceVarNr == 0) {
                curr_Variable = 55;
                equation->equ[curr_equation].SourceVarNr = curr_Variable;
            }

            if (equation->equ[curr_equation].SourceVarNr == 56 && equation->equ[curr_equation].value1 == 1.0f) {
                curr_Variable = 54;
                equation->equ[curr_equation].SourceVarNr = curr_Variable;
            }
        }
    }
}

/*
================
obj_inc_preset

The button for the next preset. When something was changed, it asks first
================
*/
void obj_inc_preset(void)
{
    if (Object_menu_out || operand_menu_out || Variable_menu_out) {
        return;
    }
    if (video_changed) {
        show_message(VideoTranslate(127), 1, 1, -1, -1, NULL, actually_inc_preset);
    } else {
        actually_inc_preset();
    }
}

/*
================
actually_dec_preset

Takes the preset before
================
*/
void actually_dec_preset(void)
{
    preset_changed = 1;
    video_changed = 0;
    if (preset_nr > 0) {
        SoundFXPlay(15);
        preset_nr--;

        switch (VIDEO_TYPE) {
        case 4:
            obj_change_style();
            break;
        case 5:
            lig_change_style();
            break;
        case 6:
            eff_change_style();
            break;
        case 7:
            cam_change_style();
            break;
        }
        if (equation) {
            equation = NULL;
        }

        curr_Target = 1;
        curr_equation = 0;
        curr_Operand = 0;
        Start_var = 1;
        End_var = 57;

        equation = GetEquation(current_video_track, the_object_nr, curr_Target);
        curr_Variable = equation->equ[curr_equation].SourceVarNr;

        if (Vmax1 == 1.0f && Vmin1 == 0.0f) {
            curr_var_menu = 5;
            curr_var_sub_menu_idx = 4;
            curr_var_sub_menu = vidmenu[curr_var_menu].sub_menu[curr_var_sub_menu_idx];

            if (equation->equ[curr_equation].SourceVarNr == 56 && equation->equ[curr_equation].value1 == 0.0f) {
                curr_Variable = 55;
                equation->equ[curr_equation].SourceVarNr = curr_Variable;
            }

            if (equation->equ[curr_equation].SourceVarNr == 0) {
                curr_Variable = 55;
                equation->equ[curr_equation].SourceVarNr = curr_Variable;
            }

            if (equation->equ[curr_equation].SourceVarNr == 56 && equation->equ[curr_equation].value1 == 1.0f) {
                curr_Variable = 54;
                equation->equ[curr_equation].SourceVarNr = curr_Variable;
            }
        }
    }
}

/*
================
obj_dec_preset

The button for the preset before. When something was changed, it asks first
================
*/
void obj_dec_preset(void)
{
    if (Object_menu_out || operand_menu_out || Variable_menu_out) {
        return;
    }
    if (video_changed) {
        show_message(VideoTranslate(127), 1, 1, -1, -1, NULL, actually_dec_preset);
    } else {
        actually_dec_preset();
    }
}

/*
================
obj_inc_value1

The button is held: raises the first value, faster and faster, and stops at 0 on the way
================
*/
void obj_inc_value1(void)
{
    float old_fig = 0.0f;

    if (Object_menu_out || operand_menu_out || Variable_menu_out) {
        return;
    }
    preset_nr = -1;
    preset_changed = 0;
    video_changed = 1;

    Vaccel++;

    if (Vaccel % 15 == 0) {
        Vfactor++;
    }

    if ((Vaccel % 10 == 0 || Vaccel == 1 || Vfactor >= 2) && equation->equ[curr_equation].value1 < Vmax1) {
        old_fig = equation->equ[curr_equation].value1;
        equation->equ[curr_equation].value1 += step1;

        if (old_fig < 0.0f && equation->equ[curr_equation].value1 > 0.0f) {
            equation->equ[curr_equation].value1 = 0.0f;
        } else if (old_fig > 0.0f && equation->equ[curr_equation].value1 < 0.0f) {
            equation->equ[curr_equation].value1 = 0.0f;
        }
        SoundFXPlay(15);
    }

    if (equation->equ[curr_equation].value1 > Vmax1) {
        equation->equ[curr_equation].value1 = Vmax1;
    }
}

/*
================
obj_dec_value1

The button is held: lowers the first value
================
*/
void obj_dec_value1(void)
{
    float old_fig = 0.0f;

    if (Object_menu_out || operand_menu_out || Variable_menu_out) {
        return;
    }
    preset_nr = -1;
    preset_changed = 0;
    video_changed = 1;

    Vaccel++;
    if (Vaccel % 15 == 0) {
        Vfactor++;
    }

    if ((Vaccel % 10 == 0 || Vaccel == 1 || Vfactor >= 2) && equation->equ[curr_equation].value1 > Vmin1) {
        SoundFXPlay(15);
        old_fig = equation->equ[curr_equation].value1;
        equation->equ[curr_equation].value1 -= step1;

        if (old_fig < 0.0f && equation->equ[curr_equation].value1 > 0.0f) {
            equation->equ[curr_equation].value1 = 0.0f;
        } else if (old_fig > 0.0f && equation->equ[curr_equation].value1 < 0.0f) {
            equation->equ[curr_equation].value1 = 0.0f;
        }
    }
    if (equation->equ[curr_equation].value1 < Vmin1) {
        equation->equ[curr_equation].value1 = Vmin1;
    }
}

/*
================
obj_inc_value2

The button is held: raises the second value
================
*/
void obj_inc_value2(void)
{
    float old_fig = 0.0f;

    if (Object_menu_out || operand_menu_out || Variable_menu_out) {
        return;
    }
    preset_nr = -1;
    Vaccel++;
    preset_changed = 0;
    video_changed = 1;

    if (Vaccel % 10 == 0) {
        Vfactor++;
    }

    if ((Vaccel % 5 == 0 || Vaccel == 1 || Vfactor >= 2) && equation->equ[curr_equation].value2 < Vmax2) {
        old_fig = equation->equ[curr_equation].value2;
        equation->equ[curr_equation].value2 += step2;

        if (old_fig < 0.0f && equation->equ[curr_equation].value2 > 0.0f) {
            equation->equ[curr_equation].value2 = 0.0f;
        } else if (old_fig > 0.0f && equation->equ[curr_equation].value2 < 0.0f) {
            equation->equ[curr_equation].value2 = 0.0f;
        }
        SoundFXPlay(15);
    }

    if (equation->equ[curr_equation].value2 > Vmax2) {
        equation->equ[curr_equation].value2 = Vmax2;
    }
}

/*
================
obj_dec_value2

The button is held: lowers the second value
================
*/
void obj_dec_value2(void)
{
    float old_fig = 0.0f;

    if (Object_menu_out || operand_menu_out || Variable_menu_out) {
        return;
    }
    preset_nr = -1;
    Vaccel++;
    preset_changed = 0;
    video_changed = 1;

    if (Vaccel % 10 == 0) {
        Vfactor++;
    }

    if ((Vaccel % 5 == 0 || Vaccel == 1 || Vfactor >= 2) && equation->equ[curr_equation].value2 > Vmin2) {
        old_fig = equation->equ[curr_equation].value2;
        equation->equ[curr_equation].value2 -= step2;

        if (old_fig < 0.0f && equation->equ[curr_equation].value2 > 0.0f) {
            equation->equ[curr_equation].value2 = 0.0f;
        } else if (old_fig > 0.0f && equation->equ[curr_equation].value2 < 0.0f) {
            equation->equ[curr_equation].value2 = 0.0f;
        }
        SoundFXPlay(15);
    }

    if (equation->equ[curr_equation].value2 < Vmin2) {
        equation->equ[curr_equation].value2 = Vmin2;
    }
}

/*
================
obj_window2_L

Goes to the next term of the equation
================
*/
void obj_window2_L(void)
{
    if (Object_menu_out || operand_menu_out || Variable_menu_out) {
        return;
    }
    if (curr_equation < 5) {
        SoundFXPlay(15);
        curr_equation++;
        curr_Variable = equation->equ[curr_equation].SourceVarNr;
        curr_Operand = equation->operand[curr_equation];
    }
}

/*
================
obj_window2_r

Goes to the term before
================
*/
void obj_window2_r(void)
{
    if (Object_menu_out || operand_menu_out || Variable_menu_out) {
        return;
    }
    if (curr_equation > 0) {
        SoundFXPlay(15);
        curr_equation--;
        curr_Variable = equation->equ[curr_equation].SourceVarNr;
        curr_Operand = equation->operand[curr_equation];
    }
}

/*
================
Trigger_Object_window

Opens or closes the menu of the targets
================
*/
void Trigger_Object_window(void)
{
    if (Variable_menu_out) {
        Trigger_Variable_window();
    }
    if (operand_menu_out) {
        Trigger_operand_window();
    }
    Object_menu_out = !Object_menu_out;

    if (Object_menu_out) {
        menu_height = 0;
        SoundFXPlay(15);
        AlphaSendToVRAM(&video_popup_left);
    } else {
        AlphaFreeVRAM(&video_popup_left);
    }
}

/*
================
Trigger_Variable_window

Opens or closes the menu of the variables
================
*/
void Trigger_Variable_window(void)
{
    if (Object_menu_out) {
        Trigger_Object_window();
    }
    if (operand_menu_out) {
        Trigger_operand_window();
    }
    Variable_menu_out = !Variable_menu_out;

    if (Variable_menu_out) {
        menu_height = 0;
        AlphaSendToVRAM(&video_popup_right);
        SoundFXPlay(15);
    } else {
        AlphaFreeVRAM(&video_popup_right);
        menu_height = 0;
        scroll_y = 0;
    }
}

/*
================
Trigger_operand_window

Opens or closes the menu of the operands. The last term has none
================
*/
void Trigger_operand_window(void)
{
    if (Variable_menu_out) {
        Trigger_Variable_window();
    }
    if (Object_menu_out) {
        Trigger_Object_window();
    }
    if (curr_equation >= 5) {
        return;
    }
    operand_menu_out = !operand_menu_out;

    if (operand_menu_out) {
        menu_height = 0;
        AlphaSendToVRAM(&video_popup_small);
        SoundFXPlay(15);
    } else {
        AlphaFreeVRAM(&video_popup_small);
        menu_height = 0;
        scroll_y = 0;
    }
}

/*
================
Get_Light_Target_variables

Gets the names of a light's targets
================
*/
void Get_Light_Target_variables(void)
{
    Start_Target = 1;
    End_Target = 22;

    strcpy(object_target_name_list[1], VideoTranslate(20));
    strcpy(object_target_name_list[2], VideoTranslate(21));
    strcpy(object_target_name_list[3], VideoTranslate(22));
    strcpy(object_target_name_list[4], VideoTranslate(23));
    strcpy(object_target_name_list[5], VideoTranslate(24));
    strcpy(object_target_name_list[6], VideoTranslate(25));
    strcpy(object_target_name_list[7], VideoTranslate(26));
    strcpy(object_target_name_list[8], VideoTranslate(27));
    strcpy(object_target_name_list[9], VideoTranslate(28));
    strcpy(object_target_name_list[10], VideoTranslate(29));
    strcpy(object_target_name_list[11], VideoTranslate(30));
    strcpy(object_target_name_list[12], VideoTranslate(31));
    strcpy(object_target_name_list[13], VideoTranslate(32));
    strcpy(object_target_name_list[14], VideoTranslate(33));
    strcpy(object_target_name_list[15], VideoTranslate(34));
    strcpy(object_target_name_list[16], VideoTranslate(35));
    strcpy(object_target_name_list[17], VideoTranslate(36));
    strcpy(object_target_name_list[18], VideoTranslate(37));
    strcpy(object_target_name_list[19], VideoTranslate(38));
    strcpy(object_target_name_list[20], VideoTranslate(39));
    strcpy(object_target_name_list[21], VideoTranslate(40));
}

/*
================
Get_DVE_Target_variables

Gets the names of an effect's targets
================
*/
void Get_DVE_Target_variables(void)
{
    Start_Target = 1;
    End_Target = 11;

    strcpy(object_target_name_list[1], VideoTranslate(41));
    strcpy(object_target_name_list[2], VideoTranslate(42));
    strcpy(object_target_name_list[3], VideoTranslate(43));
    strcpy(object_target_name_list[4], VideoTranslate(44));
    strcpy(object_target_name_list[5], VideoTranslate(45));
    strcpy(object_target_name_list[6], VideoTranslate(46));
    strcpy(object_target_name_list[7], VideoTranslate(47));
    strcpy(object_target_name_list[8], VideoTranslate(48));
    strcpy(object_target_name_list[9], VideoTranslate(49));
    strcpy(object_target_name_list[10], VideoTranslate(50));
}

/*
================
Get_Camera_Target_variables

Gets the names of the camera's targets
================
*/
void Get_Camera_Target_variables(void)
{
    Start_Target = 1;
    End_Target = 9;

    strcpy(object_target_name_list[1], VideoTranslate(51));
    strcpy(object_target_name_list[2], VideoTranslate(52));
    strcpy(object_target_name_list[3], VideoTranslate(53));
    strcpy(object_target_name_list[4], VideoTranslate(13));
    strcpy(object_target_name_list[5], VideoTranslate(14));
    strcpy(object_target_name_list[6], VideoTranslate(54));
    strcpy(object_target_name_list[7], VideoTranslate(55));
    strcpy(object_target_name_list[8], VideoTranslate(56));
}

/*
================
Get_Object_Target_variables

Gets the names of an object's targets
================
*/
void Get_Object_Target_variables(void)
{
    Start_Target = 1;
    End_Target = 20;

    strcpy(object_target_name_list[1], VideoTranslate(1));
    strcpy(object_target_name_list[2], VideoTranslate(2));
    strcpy(object_target_name_list[3], VideoTranslate(3));
    strcpy(object_target_name_list[4], VideoTranslate(4));
    strcpy(object_target_name_list[5], VideoTranslate(5));
    strcpy(object_target_name_list[6], VideoTranslate(6));
    strcpy(object_target_name_list[7], VideoTranslate(7));
    strcpy(object_target_name_list[8], VideoTranslate(8));
    strcpy(object_target_name_list[9], VideoTranslate(9));
    strcpy(object_target_name_list[10], VideoTranslate(10));
    strcpy(object_target_name_list[11], VideoTranslate(11));
    strcpy(object_target_name_list[12], VideoTranslate(12));
    strcpy(object_target_name_list[13], VideoTranslate(13));
    strcpy(object_target_name_list[14], VideoTranslate(14));
    strcpy(object_target_name_list[15], VideoTranslate(15));
    strcpy(object_target_name_list[16], VideoTranslate(16));
    strcpy(object_target_name_list[17], VideoTranslate(17));
    strcpy(object_target_name_list[18], VideoTranslate(18));
    strcpy(object_target_name_list[19], VideoTranslate(19));
}

/*
================
Get_Variables_List

Gets the names of the variables
================
*/
void Get_Variables_List(void)
{
    int i;
    char s[128];

    if (video_maths == 0) {
        for (i = 1; i < 26; i++) {
            sprintf(s, "%s %d", Translate(15), i);
            strcpy(variables_list[i], s);
        }
    } else {
        strcpy(variables_list[1], VideoTranslate(57));
        strcpy(variables_list[2], VideoTranslate(58));
        strcpy(variables_list[3], VideoTranslate(59));
        strcpy(variables_list[4], VideoTranslate(60));
        strcpy(variables_list[5], VideoTranslate(61));
        strcpy(variables_list[6], VideoTranslate(62));
        strcpy(variables_list[7], VideoTranslate(63));
        strcpy(variables_list[8], VideoTranslate(64));
        strcpy(variables_list[9], VideoTranslate(65));
        strcpy(variables_list[10], VideoTranslate(66));
        strcpy(variables_list[11], VideoTranslate(67));
        strcpy(variables_list[12], VideoTranslate(68));
        strcpy(variables_list[13], VideoTranslate(69));
        strcpy(variables_list[14], VideoTranslate(70));
        strcpy(variables_list[15], VideoTranslate(71));
        strcpy(variables_list[16], VideoTranslate(72));
        strcpy(variables_list[17], VideoTranslate(73));
        strcpy(variables_list[18], VideoTranslate(74));
        strcpy(variables_list[19], VideoTranslate(75));
        strcpy(variables_list[20], VideoTranslate(76));
        strcpy(variables_list[21], VideoTranslate(77));
        strcpy(variables_list[22], VideoTranslate(78));
        strcpy(variables_list[23], VideoTranslate(79));
        strcpy(variables_list[24], VideoTranslate(80));
        strcpy(variables_list[25], VideoTranslate(81));
    }

    strcpy(variables_list[26], VideoTranslate(82));
    strcpy(variables_list[27], VideoTranslate(83));
    strcpy(variables_list[28], VideoTranslate(84));
    strcpy(variables_list[29], VideoTranslate(85));
    strcpy(variables_list[30], VideoTranslate(86));
    strcpy(variables_list[31], VideoTranslate(87));
    strcpy(variables_list[32], VideoTranslate(88));
    strcpy(variables_list[33], VideoTranslate(89));
    strcpy(variables_list[34], VideoTranslate(90));
    strcpy(variables_list[35], VideoTranslate(91));
    strcpy(variables_list[36], VideoTranslate(92));
    strcpy(variables_list[37], VideoTranslate(93));
    strcpy(variables_list[38], VideoTranslate(94));
    strcpy(variables_list[39], VideoTranslate(95));
    strcpy(variables_list[40], VideoTranslate(96));
    strcpy(variables_list[41], VideoTranslate(97));
    strcpy(variables_list[42], VideoTranslate(98));
    strcpy(variables_list[43], VideoTranslate(99));
    strcpy(variables_list[44], VideoTranslate(100));
    strcpy(variables_list[45], VideoTranslate(101));
    strcpy(variables_list[46], VideoTranslate(102));
    strcpy(variables_list[47], VideoTranslate(103));
    strcpy(variables_list[48], VideoTranslate(104));
    strcpy(variables_list[49], VideoTranslate(105));
    strcpy(variables_list[50], VideoTranslate(106));
    strcpy(variables_list[51], VideoTranslate(107));
    strcpy(variables_list[52], VideoTranslate(108));
    strcpy(variables_list[53], VideoTranslate(109));
    strcpy(variables_list[54], VideoTranslate(110));
    strcpy(variables_list[55], VideoTranslate(111));
    strcpy(variables_list[56], VideoTranslate(112));
    strcpy(variables_list[57], VideoTranslate(113));
}

/*
================
Get_Operands

Gets the signs of the operands
================
*/
void Get_Operands(void)
{
    int i;
    char *s;

    for (i = 0; i < 5; i++) {
        s = Get_operand(i);
        strcpy(operand_list[i], s);
        free(s);
    }
}

/*
================
play_curr_bar

Starts or stops playing the riff's bar
================
*/
void play_curr_bar(void)
{
    if (play_bar == 0) {
        play_bar = 1;
        SS_normal_play();
        SS_play_song(create_pos - 1);
    } else if (play_bar == 1) {
        SS_stop_song();
        play_bar = 0;
    }
    SoundFXPlay(15);
}

/*
================
create_the_menu

Makes the menu of the window's buttons
================
*/
void create_the_menu(void)
{
    CELL *jumpto;

    ControlX = 320 - video_popup.origw / 2;
    ControlY = 200 - video_popup.h;

    if (obj_menu) {
        menu_finish(obj_menu);
    }
    obj_menu =
            create_menu("Object Menu", 1, 1, 1, 0, 0, Null_fnc, Null_fnc, obj_cancel, obj_ok, Null_fnc, Null_fnc,
            Null_fnc, Null_fnc, SetFullScreen, play_curr_bar, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc,
            Null_fnc, 0, 0, 0, 640, 0, 200, 0, 0, 0);
    obj_menu->min_mvy = 0;
    obj_menu->max_mvy = 0;
    obj_menu->min_mvx = 0;
    obj_menu->max_mvx = 0;

    jumpto =
            addcell(obj_menu, obj_cancel, 0, positions[0].w, positions[0].h, positions[0].x + ControlX,
            positions[0].y + ControlY, Translate(41), NULL, 4, NULL, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2,
            NULL);

    addcell(obj_menu, obj_ok, 0, positions[1].w, positions[1].h, positions[1].x + ControlX, positions[1].y + ControlY,
            Translate(40), NULL, 4, NULL, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(obj_menu, SetFullScreen, 0, positions[2].w, positions[2].h, positions[2].x + ControlX,
            positions[2].y + ControlY, Translate(307), NULL, 4, NULL, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2,
            NULL);

    addcell(obj_menu, obj_dec_preset, 0, positions[4].w, positions[4].h, positions[4].x + ControlX,
            positions[4].y + ControlY, Translate(129), NULL, 4, NULL, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2,
            NULL);
    addcell(obj_menu, obj_inc_preset, 0, positions[6].w, positions[6].h, positions[6].x + ControlX,
            positions[6].y + ControlY, Translate(128), NULL, 4, NULL, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2,
            NULL);

    addcell(obj_menu, obj_dec_value1, 1, positions[14].w, positions[14].h, positions[14].x + ControlX,
            positions[14].y + ControlY, Translate(129), NULL, 4, NULL, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2,
            NULL);
    addcell(obj_menu, obj_inc_value1, 1, positions[15].w, positions[15].h, positions[15].x + ControlX,
            positions[15].y + ControlY, Translate(128), NULL, 4, NULL, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2,
            NULL);

    addcell(obj_menu, obj_inc_value2, 1, positions[17].w, positions[17].h, positions[17].x + ControlX,
            positions[17].y + ControlY, Translate(128), NULL, 4, NULL, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2,
            NULL);
    addcell(obj_menu, obj_dec_value2, 1, positions[16].w, positions[16].h, positions[16].x + ControlX,
            positions[16].y + ControlY, Translate(129), NULL, 4, NULL, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2,
            NULL);

    Obj_cell =
            addcell(obj_menu, Trigger_Object_window, 0, positions[7].w, positions[7].h, positions[7].x + ControlX,
            positions[7].y + ControlY, Translate(130), NULL, 4, NULL, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2,
            NULL);

    Var_cell =
            addcell(obj_menu, Trigger_Variable_window, 0, positions[9].w, positions[9].h, positions[9].x + ControlX,
            positions[9].y + ControlY, Translate(130), NULL, 4, NULL, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2,
            NULL);
    Oper_cell =
            addcell(obj_menu, Trigger_operand_window, 0, positions[11].w, positions[11].h, positions[11].x + ControlX,
            positions[11].y + ControlY, Translate(130), NULL, 4, NULL, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2,
            NULL);

    addcell(obj_menu, obj_window2_r, 0, positions[8].w, positions[8].h, positions[8].x + ControlX,
            positions[8].y + ControlY, Translate(128), NULL, 4, NULL, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2,
            NULL);
    addcell(obj_menu, obj_window2_L, 0, positions[10].w, positions[10].h, positions[10].x + ControlX,
            positions[10].y + ControlY, Translate(129), NULL, 4, NULL, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2,
            NULL);

    addcell(obj_menu, Value_one_set, 0, positions[12].w, positions[12].h, positions[12].x + ControlX,
            positions[12].y + ControlY, NULL, NULL, 8, NULL, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(obj_menu, Value_two_set, 0, positions[13].w, positions[13].h, positions[13].x + ControlX,
            positions[13].y + ControlY, NULL, NULL, 8, NULL, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);

    update_pointer_pos(jumpto->x + (jumpto->w / 2), jumpto->y + (jumpto->h / 2));
}

/*
================
GetMenuHeaders

Gets the names of the tabs
================
*/
void GetMenuHeaders(void)
{
    strcpy(vidsubmenu[1].sub_menu_name, VideoTranslate(1));
    strcpy(vidsubmenu[2].sub_menu_name, VideoTranslate(131));
    strcpy(vidsubmenu[3].sub_menu_name, VideoTranslate(132));
    strcpy(vidsubmenu[4].sub_menu_name, VideoTranslate(133));
    strcpy(vidsubmenu[5].sub_menu_name, VideoTranslate(134));
    strcpy(vidsubmenu[6].sub_menu_name, VideoTranslate(135));
    strcpy(vidsubmenu[7].sub_menu_name, VideoTranslate(136));
    strcpy(vidsubmenu[8].sub_menu_name, VideoTranslate(137));
    strcpy(vidsubmenu[9].sub_menu_name, VideoTranslate(138));
    strcpy(vidsubmenu[10].sub_menu_name, VideoTranslate(41));
    strcpy(vidsubmenu[11].sub_menu_name, VideoTranslate(47));
    strcpy(vidsubmenu[12].sub_menu_name, VideoTranslate(139));
    strcpy(vidsubmenu[13].sub_menu_name, VideoTranslate(140));
    strcpy(vidsubmenu[14].sub_menu_name, VideoTranslate(134));
    strcpy(vidsubmenu[15].sub_menu_name, VideoTranslate(141));
    strcpy(vidsubmenu[16].sub_menu_name, VideoTranslate(143));
    strcpy(vidsubmenu[17].sub_menu_name, VideoTranslate(144));
    strcpy(vidsubmenu[18].sub_menu_name, VideoTranslate(145));
    strcpy(vidsubmenu[19].sub_menu_name, VideoTranslate(146));
    strcpy(vidsubmenu[20].sub_menu_name, VideoTranslate(142));
    strcpy(vidsubmenu[21].sub_menu_name, VideoTranslate(142));
}

/*
================
Video_edit_init

Opens the editor for the riff at pos of a video track, or for a new one when there is none
================
*/
void Video_edit_init(TRACK_HEADER *th, TRACK_COLUMN *tc, int pos, int type)
{
    char style[128];
    int i;
    int ss;
    TRACK_COLUMN *track;

    if (COVERMOUNT_DEMO) {
        show_message(Translate(390), 1, 0, -1, -1, NULL, NULL);
        return;
    }
    for (i = 0; i < 100; i++) {
        memset(object_target_name_list[i], 0, sizeof(object_target_name_list[i]));
    }
    for (i = 0; i < 100; i++) {
        memset(variables_list[i], 0, sizeof(variables_list[i]));
    }
    for (i = 0; i < 10; i++) {
        memset(operand_list[i], 0, sizeof(operand_list[i]));
    }
    preset_changed = 0;
    video_changed = 0;

    create_header = th;
    create_column = tc;
    create_pos = pos;

    orig_video_track = current_video_track;

    render_clear_pos(999);
    render_copy_pos(current_video_track, 999);
    current_video_track = 999;

    orig_riff = tc->riff[pos];

    VIDEO_TYPE = -1;
    VIDEO_TYPE = type;

    Get_Variables_List();
    Get_Operands();
    curr_Target = 1;
    equation = NULL;

    if (orig_riff) {
        orig_video_ptr = orig_riff->data;
        preset_nr = -1;
        for (i = 0; i < numobjects; i++) {
            // BUG: style has no value
            if (!strcasecmp(style, objectnames[i])) {
                preset_nr = i;
                break;
            }
        }
        memset(video_riff_name, 0, sizeof(video_riff_name));
        strcpy(video_riff_name, orig_riff->name);

        switch (type) {
        case 4:
            the_object_nr = tc->curr_col;
            video_ptr = render_clone_info(1, orig_video_ptr);
            render_paste_riff(video_ptr, 999, 1, the_object_nr);

            track = th->track_column;
            while (track) {
                if (track->riff[pos] && track != create_column) {
                    if (track->riff[pos]->data == orig_video_ptr) {
                        render_paste_riff(video_ptr, 999, 1, track->curr_col);
                    }
                }
                track = track->next_column;
            }

            Get_Object_Target_variables();
            break;
        case 5:
            the_object_nr = 4;

            video_ptr = render_clone_info(2, orig_video_ptr);
            render_paste_riff(video_ptr, 999, 2, the_object_nr);

            Get_Light_Target_variables();
            break;
        case 6:
            the_object_nr = 5;

            video_ptr = render_clone_info(3, orig_video_ptr);
            render_paste_riff(video_ptr, 999, 3, the_object_nr);

            Get_DVE_Target_variables();
            break;
        case 7:
            the_object_nr = 6;

            video_ptr = render_clone_info(4, orig_video_ptr);
            render_paste_riff(video_ptr, 999, 4, the_object_nr);

            Get_Camera_Target_variables();
            break;
        }
    } else {
        obj_object_nr = 1;
        obj_texture_nr = 0;
        obj_fill_nr = 1;
        preset_nr = 0;

        memset(video_riff_name, 0, sizeof(video_riff_name));
        sprintf(video_riff_name, "%s %03d", VideoTranslate(125), video_instance++);

        switch (type) {
        case 4:
            the_object_nr = tc->curr_col;
            obj_change_style();
            update_obj();
            Get_Object_Target_variables();
            break;
        case 5:
            the_object_nr = 4;
            lig_change_style();
            update_lig();
            Get_Light_Target_variables();
            break;
        case 6:
            the_object_nr = 5;
            eff_change_style();
            update_eff();
            Get_DVE_Target_variables();
            break;
        case 7:
            the_object_nr = 6;
            cam_change_style();
            update_cam();
            Get_Camera_Target_variables();
            break;
        }
    }

    GetMenuHeaders();

    equation = GetEquation(current_video_track, the_object_nr, curr_Target);
    curr_equation = 0;

    curr_Variable = equation->equ[curr_equation].SourceVarNr;
    curr_Operand = equation->operand[curr_equation];

    create_the_menu();
    gamemode = obj_loop;
    FontColour(&mainfont, 0, 0, 0);

    curr_var_menu = 4;
    curr_var_sub_menu_idx = 4;
    curr_var_sub_menu = vidmenu[curr_var_menu].sub_menu[curr_var_sub_menu_idx];

    curr_equation = 0;

    equation = GetEquation(current_video_track, the_object_nr, curr_Target);
    equation->DestVarNr = curr_Target;
    curr_Variable = equation->equ[curr_equation].SourceVarNr;
    curr_Operand = equation->operand[curr_equation];

    switch (VIDEO_TYPE) {
    case 4:
        Get_object_target_min_max(curr_Target, &Vmin1, &Vmax1, &ss);
        break;
    case 5:
        Get_light_target_min_max(curr_Target, &Vmin1, &Vmax1, &ss);
        break;
    case 6:
        Get_dve_target_min_max(curr_Target, &Vmin1, &Vmax1, &ss);
        break;
    case 7:
        Get_camera_target_min_max(curr_Target, &Vmin1, &Vmax1, &ss);
        break;
    }
    if (Vmax1 == 1.0f && Vmin1 == 0.0f) {
        curr_var_menu = 5;
        curr_var_sub_menu_idx = 4;
        curr_var_sub_menu = vidmenu[curr_var_menu].sub_menu[curr_var_sub_menu_idx];

        if (equation->equ[curr_equation].SourceVarNr == 0) {
            curr_Variable = 55;
            equation->equ[curr_equation].SourceVarNr = curr_Variable;
        }

        if (equation->equ[curr_equation].SourceVarNr == 56 && equation->equ[curr_equation].value1 == 1.0f) {
            curr_Variable = 54;
            equation->equ[curr_equation].SourceVarNr = curr_Variable;
        }
    } else {
        curr_var_menu = 4;
        curr_var_sub_menu_idx = 4;
        curr_var_sub_menu = vidmenu[curr_var_menu].sub_menu[curr_var_sub_menu_idx];
        if (curr_Variable == 0) {
            curr_Variable = 56;
        }

        equation->equ[curr_equation].SourceVarNr = curr_Variable;

        if (curr_Target == 10 || curr_Target == 11 || curr_Target == 12) {
            equation->equ[curr_equation].value1 = equation->equ[curr_equation].value1 > 0.0f
                    ? equation->equ[curr_equation].value1 : 0.0f;
        } else if (curr_Target == 8) {
            equation->equ[curr_equation].value1 = 127.0f;
        } else {
            equation->equ[curr_equation].value1 = equation->equ[curr_equation].value1 > 1.0f
                    ? equation->equ[curr_equation].value1 : 1.0f;
        }
    }
    switch (type) {
    case 4:
        MAX_PRESETS = numobjects;
        curr_menu = 0;
        curr_sub_menu = 1;
        curr_sub_menu_idx = 0;
        break;
    case 5:
        MAX_PRESETS = numlights;
        curr_menu = 1;
        curr_sub_menu = 6;
        curr_sub_menu_idx = 0;
        break;
    case 6:
        MAX_PRESETS = numeffects;
        curr_menu = 2;
        curr_sub_menu = 10;
        curr_sub_menu_idx = 0;
        break;
    case 7:
        MAX_PRESETS = numcameras;
        curr_menu = 3;
        curr_sub_menu = 13;
        curr_sub_menu_idx = 0;
        break;
    }
}
