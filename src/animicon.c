// animicon.c -- the animated 3D icon of a memory card save, shown in the preview window of the memory card screen

#include "common.h"

sceVu0FVECTOR light0 = { 0.0f, 1.5f, 0.5f };
sceVu0FVECTOR light1 = { 1.5f, -0.5f, 0.5f };
sceVu0FVECTOR light2 = { -1.5f, -0.5f, 0.5f };
sceVu0FVECTOR color0 = { 0.8f, 0.3f, 0.3f, 1.0f };
sceVu0FVECTOR color1 = { 0.3f, 0.8f, 0.3f, 1.0f };
sceVu0FVECTOR color2 = { 0.3f, 0.3f, 0.8f, 1.0f };
sceVu0FVECTOR ambient = { 0.2f, 0.2f, 0.2f };
int anim_from = 0;
int anim_to = 1;
int anim_delay = 10;
int current_frame = 0;
int tween_frames = 0;
float anim_count = 0.0f;
sceMcIconSys *IconSys;
sceVu0FMATRIX local_world;
sceVu0FMATRIX world_view;
sceVu0FMATRIX view_screen;
sceVu0FMATRIX normal_light;
sceVu0FMATRIX light_color;
sceVu0FMATRIX local_light;
sceVu0FMATRIX local_color;
sceVu0FMATRIX local_screen;
CAMERA camera;
ALLOCATION *anim_tex;
KEY_HEADER key_header;
KEY_TABLE key_table[20];
ICON_HEADER *iconfile;
AVERTEX *iconvert;

/*
================
ConvertIcon

Builds the vertices of an icon file: one set for every shape, with position, normal, texture coordinate and colour.
Also fills the key table of the animation and sends the icon's texture to VRAM. Returns the vertices.
================
*/
AVERTEX *ConvertIcon(ICON_HEADER *icon_ptr)
{
    ANIM_ICON icon;
    int nr_frames;
    int nr_vert;
    int nr_anim_sec;
    int nr_key_shapes;
    int nr_keys;
    int i;
    int j;
    int k;
    int x;
    int y;
    AVERTEX *vert_ptr;
    AVERTEX *vert;
    int key_frame;
    KEY_TABLE temp;
    sceGsLoadImage pTex;
    short *p;
    short *pptr;

    icon.icon_header = icon_ptr;

    nr_frames = icon.icon_header->shapes;
    nr_vert = icon.icon_header->nrVerts;
    vert_ptr = memalign(16, nr_frames * sizeof(AVERTEX) * nr_vert);

    if (!vert_ptr) {
        while (1) {
            printf("ALLOCATION SIZE[%d]FAILED in %s %d\n", nr_frames * sizeof(AVERTEX) * nr_vert, "animicon.c", 126);
        }
    }

    icon.icon_header++;

    // the vertices are stored shape by shape; the file has one normal, texture coordinate and colour for all shapes
    for (i = 0; i < nr_vert; i++) {
        for (j = 0; j < nr_frames; j++) {
            vert = &vert_ptr[nr_vert * j + i];
            vert->x = icon.icon_vertex->x / 1024.0f;
            vert->y = icon.icon_vertex->y / 1024.0f;
            vert->z = icon.icon_vertex->z / 1024.0f;
            icon.icon_vertex++;
        }

        for (j = 0; j < nr_frames; j++) {
            vert = &vert_ptr[nr_vert * j + i];
            vert->normal[0] = icon.icon_normal->x / 1024.0f;
            vert->normal[1] = icon.icon_normal->y / 1024.0f;
            vert->normal[2] = icon.icon_normal->z / 1024.0f;
        }

        icon.icon_normal++;

        for (j = 0; j < nr_frames; j++) {
            vert = &vert_ptr[nr_vert * j + i];
            vert->s = icon.icon_st->s / 4096.0f * 128.0f;
            vert->t = icon.icon_st->t / 4096.0f * 128.0f;
            vert->s <<= 4;
            vert->t <<= 4;
        }

        icon.icon_st++;

        for (j = 0; j < nr_frames; j++) {
            vert = &vert_ptr[nr_vert * j + i];
            vert->vectcolour[0] = icon.icon_colour->r;
            vert->vectcolour[1] = icon.icon_colour->g;
            vert->vectcolour[2] = icon.icon_colour->b;
            vert->vectcolour[3] = icon.icon_colour->a;
        }

        vert = &vert_ptr[i];
        icon.icon_colour++;
    }

    key_header.nr_keys = 0;
    key_header.nr_shapes = nr_frames;

    nr_anim_sec = icon.nr_anim_seq->nr;
    icon.nr_anim_seq++;

    for (i = 0; i < nr_anim_sec; i++) {
        nr_key_shapes = icon.icon_animseq->keyshapes;
        key_header.anim_speed = icon.icon_animseq->animspeed;
        key_header.frame_time = icon.icon_animseq->framelength;

        icon.icon_animseq++;

        for (j = 0; j < nr_key_shapes; j++) {
            nr_keys = icon.icon_keyshape->nrKeys;
            key_frame = icon.icon_keyshape->shapeId;

            icon.icon_keyshape++;

            for (k = 0; k < nr_keys; k++) {
                if (icon.icon_keys->value > 0.0f) {
                    key_table[key_header.nr_keys].time = icon.icon_keys->time;
                    key_table[key_header.nr_keys].key_frame = key_frame;
                    key_header.nr_keys++;
                }
                icon.icon_keys++;
            }
        }
    }

    // BUG: a single pass of a bubble sort, so the keys can stay out of order
    for (i = 0; i < key_header.nr_keys - 1; i++) {
        if (key_table[i].time > key_table[i + 1].time) {
            memcpy(&temp, &key_table[i], sizeof(temp));
            memcpy(&key_table[i], &key_table[i + 1], sizeof(key_table[i]));
            memcpy(&key_table[i + 1], &temp, sizeof(key_table[i + 1]));
        }
    }

    anim_tex = AllocVRAM(128, 6);
    if (anim_tex) {
        p = memalign(16, 32768);
        if (!p) {
            printf("FAILED TO ALLOCATE in %s line %d\n", "animicon.c", 253);    // surely __FILE__ and __LINE__
        }

        pptr = p;

        for (y = 0; y < 128; y++) {
            for (x = 0; x < 128; x++) {
                u_short t;
                u_short r;
                u_short g;
                u_short b;

                // black stays transparent, every other colour gets the alpha bit; r, g and b are not used
                t = icon.icon_bitmap->pixel[y][x];
                if (!(t & 0x7FFF)) {
                    t &= 0x7FFF;
                } else {
                    t |= 0x8000;
                }

                b = t & 0x1F;
                g = (t & 0x3E0) >> 5;
                r = (t & 0x7C00) >> 10;

                *p++ = t;
            }
        }

        sceGsSetDefLoadImage(&pTex, anim_tex->saddr, 2, 2, 0, 0, 128, 128);
        FlushCache(0);
        sceGsExecLoadImage(&pTex, (u_long128 *) ((int) pptr & 0x0FFFFFFF));
        sceGsSyncPath(0, 0);
        free(pptr);
    }

    return vert_ptr;
}

/*
================
IconRead

Takes the lights from the icon.sys file, converts the icon and keeps both. Returns the icon file.
================
*/
ICON_HEADER *IconRead(char *piconfile, char *sysfile)
{
    char *new;

    new = piconfile;
    IconSys = (sceMcIconSys *) sysfile;

    light0[0] = IconSys->LightDir[0][0];
    light0[1] = IconSys->LightDir[0][1];
    light0[2] = IconSys->LightDir[0][2];
    light0[3] = IconSys->LightDir[0][3];

    light1[0] = IconSys->LightDir[1][0];
    light1[1] = IconSys->LightDir[1][1];
    light1[2] = IconSys->LightDir[1][2];
    light1[3] = IconSys->LightDir[1][3];

    light2[0] = IconSys->LightDir[2][0];
    light2[1] = IconSys->LightDir[2][1];
    light2[2] = IconSys->LightDir[2][2];
    light2[3] = IconSys->LightDir[2][3];

    color0[0] = IconSys->LightColor[0][0];
    color0[1] = IconSys->LightColor[0][1];
    color0[2] = IconSys->LightColor[0][2];

    color1[0] = IconSys->LightColor[1][0];
    color1[1] = IconSys->LightColor[1][1];
    color1[2] = IconSys->LightColor[1][2];

    color2[0] = IconSys->LightColor[2][0];
    color2[1] = IconSys->LightColor[2][1];
    color2[2] = IconSys->LightColor[2][2];

    ambient[0] = IconSys->Ambient[0];
    ambient[1] = IconSys->Ambient[1];
    ambient[2] = IconSys->Ambient[2];
    ambient[3] = IconSys->Ambient[3];

    iconvert = ConvertIcon((ICON_HEADER *) new);

    iconfile = (ICON_HEADER *) new;

    return (ICON_HEADER *) new;
}

/*
================
freeicon

Frees the texture, the vertices and the icon file.
================
*/
void freeicon(void)
{
    FreeVRAM(anim_tex->saddr);

    free(iconvert);
    free(iconfile);
}

sceVu0FVECTOR obj_trans = { 0.0f };
sceVu0FVECTOR obj_rot = { 0.0f };

/*
================
CalcCameraMatrix

Sets the camera's matrix from its position and target, with z up.
================
*/
void CalcCameraMatrix(CAMERA *cam)
{
    sceVu0FVECTOR forward;
    sceVu0FVECTOR side;
    sceVu0FVECTOR up;
    sceVu0FMATRIX m;
    sceVu0FVECTOR pos;
    sceVu0FVECTOR trans;

    forward[0] = cam->target[0] - cam->position[0];
    forward[1] = cam->target[1] - cam->position[1];
    forward[2] = cam->target[2] - cam->position[2];

    up[0] = 0.0f;
    up[1] = 0.0f;
    up[2] = 1.0f;

    sceVu0Normalize(forward, forward);

    sceVu0OuterProduct(side, forward, up);
    sceVu0Normalize(side, side);

    sceVu0OuterProduct(up, side, forward);

    sceVu0UnitMatrix(m);
    m[0][0] = side[0];
    m[1][0] = side[1];
    m[2][0] = side[2];

    m[0][1] = -up[0];
    m[1][1] = -up[1];
    m[2][1] = -up[2];

    m[0][2] = forward[0];
    m[1][2] = forward[1];
    m[2][2] = forward[2];

    memcpy(cam->matrix, m, sizeof(cam->matrix));

    pos[0] = -cam->position[0];
    pos[1] = -cam->position[1];
    pos[2] = -cam->position[2];
    sceVu0ApplyMatrix(trans, cam->matrix, pos);

    cam->matrix[3][0] = trans[0];
    cam->matrix[3][1] = trans[1];
    cam->matrix[3][2] = trans[2];
}

/*
================
process_world_matrix

Sets up the matrices of the frame: the icon's rotation and place, the lights and the camera.
================
*/
void process_world_matrix(void)
{
    sceVu0FMATRIX work;

    sceVu0UnitMatrix(work);
    sceVu0RotMatrix(local_world, work, obj_rot);

    sceVu0NormalLightMatrix(normal_light, light0, light1, light2);
    sceVu0LightColorMatrix(light_color, color0, color1, color2, ambient);

    sceVu0MulMatrix(local_light, normal_light, local_world);

    sceVu0TransMatrix(local_world, local_world, obj_trans);

    CalcCameraMatrix(&camera);
    memcpy(world_view, camera.matrix, sizeof(world_view));

    sceVu0MulMatrix(work, world_view, local_world);
    sceVu0MulMatrix(local_screen, view_screen, work);
}

/*
================
sceVu0NormalColorVector

Lights one vertex: c0 gets the colour c1 under the lights, for the normal v0.
================
*/
void sceVu0NormalColorVector(int *c0, float (*local_light)[4], float (*light_color)[4], float *v0, float *c1)
{
    sceVu0FVECTOR vect;

    sceVu0ApplyMatrix(vect, local_light, v0);
    sceVu0ClampVector(vect, vect, 0.0f, 1.0f);
    sceVu0ApplyMatrix(vect, light_color, vect);
    sceVu0MulVector(vect, c1, vect);
    sceVu0ClampVector(vect, vect, 0.0f, 255.0f);
    sceVu0FTOI0Vector(c0, vect);
}

float bolx = 0.0f;    // the angle of the turning icon, in radians

/*
================
DrawIcon

Turns the icon a step further and draws it over the background of the preview window. Every vertex is taken
between the two shapes, current_tween_frame parts of frames_over along the way.
================
*/
void DrawIcon(ICON_HEADER *icon_ptr, AVERTEX *ptrvert, int from_frame_nr, int to_frame_nr, float frames_over,
        float current_tween_frame)
{
    int i;
    int nr_vert;
    int nr_frames;
    AVERTEX *vertfrom;
    AVERTEX *vertto;
    AVERTEX *vert_ptr;
    sceVu0FVECTOR tvert;
    register float diffx;
    register float diffy;
    register float diffz;
    register float distx;
    register float disty;
    register float distz;
    register AVERTEX *vert1;
    register AVERTEX *vert2;
    register AVERTEX *vert3;

    // the angle is kept between -180 and 180 degrees
    bolx += 0.01;
    if (bolx < DEG2RAD(-180.0f)) {
        bolx += DEG2RAD(360.0f);
    }
    if (bolx > DEG2RAD(180.0f)) {
        bolx -= DEG2RAD(360.0f);
    }

    obj_rot[1] = bolx;

    process_world_matrix();

    nr_frames = icon_ptr->shapes;
    nr_vert = icon_ptr->nrVerts;

    vert_ptr = ptrvert;
    vertfrom = vert_ptr;

    // BUG: the first corner isn't in sixteenths of a pixel like the second
    DrawRectCol(mcx + memcard_positions.icon_preview.x, mcy + memcard_positions.icon_preview.y,
            (mcx + memcard_positions.icon_preview.x + memcard_positions.icon_preview.w) << 4,
            (mcy + memcard_positions.icon_preview.y + memcard_positions.icon_preview.h) << 4, 650,
            IconSys->BgColor[0][0], IconSys->BgColor[0][1],
            IconSys->BgColor[0][2], IconSys->BgColor[1][0],
            IconSys->BgColor[1][1], IconSys->BgColor[1][2],
            IconSys->BgColor[2][0], IconSys->BgColor[2][1],
            IconSys->BgColor[2][2], IconSys->BgColor[3][0],
            IconSys->BgColor[3][1], IconSys->BgColor[3][2], 128, 128);

    for (i = 0; i < nr_vert; i++) {
        vertfrom = &vert_ptr[nr_vert * from_frame_nr + i];
        vertto = &vert_ptr[nr_vert * to_frame_nr + i];

        diffx = vertto->x - vertfrom->x;
        diffy = vertto->y - vertfrom->y;
        diffz = vertto->z - vertfrom->z;

        distx = diffx / frames_over * current_tween_frame;
        disty = diffy / frames_over * current_tween_frame;
        distz = diffz / frames_over * current_tween_frame;

        tvert[0] = vertfrom->x + distx;
        tvert[1] = vertfrom->y + disty;
        tvert[2] = vertfrom->z + distz;
        tvert[3] = 1.0f;

        sceVu0RotTransPers(vertfrom->trans_vert, local_screen, tvert, 1);
        sceVu0NormalColorVector(vertfrom->colour, local_light, light_color, vertfrom->normal, vertfrom->vectcolour);
    }

    // BUG: the last triangle is not drawn; the limit should be nr_vert - 2
    for (i = 0; i < nr_vert - 3; i += 3) {
        vert1 = &vert_ptr[nr_vert * from_frame_nr + i];
        vert2 = vert1 + 1;
        vert3 = vert2 + 1;

        FT3Packet(anim_tex, vert1->trans_vert[0], vert1->trans_vert[1], vert1->trans_vert[2], vert2->trans_vert[0],
                vert2->trans_vert[1], vert2->trans_vert[2], vert3->trans_vert[0], vert3->trans_vert[1],
                vert3->trans_vert[2], vert1->s, vert1->t, vert2->s, vert2->t, vert3->s, vert3->t, 128, 128, 128, 128,
                128, 128, 128, 128, 128);
    }
}

/*
================
process_animation

Finds the two shapes the animation is between and how far it is, and moves the animation on.
================
*/
void process_animation(void)
{
    int i;
    float from_time;
    float to_time;
    float frame_time;

    // BUG: if no key has been reached yet, from_time and to_time are never set
    for (i = 0; i < key_header.nr_keys; i++) {
        if (anim_count >= key_table[i].time) {
            anim_from = key_table[i].key_frame;
            from_time = key_table[i].time;

            if (anim_from == key_header.nr_shapes - 1) {
                anim_to = key_table[0].key_frame;
                to_time = key_header.frame_time;
            } else {
                anim_to = key_table[i + 1].key_frame;
                to_time = key_table[i + 1].time;
            }
        }
    }

    // BUG: frame_time is tested before it is set, so a negative time is not caught
    if (frame_time < 0.0f) {
        frame_time = 0.0f;
    }

    frame_time = to_time - from_time;
    tween_frames = frame_time / key_header.anim_speed;
    current_frame = (to_time - anim_count) / key_header.anim_speed;
    current_frame = tween_frames - current_frame;

    anim_count += key_header.anim_speed;
    if (key_header.frame_time < anim_count) {
        anim_count = 0.0f;
    }
}

/*
================
icon_loop

Animates and draws the icon for one frame.
================
*/
void icon_loop(void)
{
    process_animation();
    DrawIcon(iconfile, iconvert, anim_from, anim_to, tween_frames, current_frame);
}

/*
================
anim_icon_init

Sets up the projection, centred on the given point, and the camera.
================
*/
void anim_icon_init(float centreX, float centreY)
{
    sceVu0ViewScreenMatrix(view_screen, 640.0f, 1.0f, 0.6f, centreX, centreY, 1.0f, 16777215.0f, 1.0f, 16777215.0f);

    camera.target[0] = 0.0f;
    camera.target[1] = -10.0f;
    camera.target[2] = 0.0f;

    camera.position[0] = 0.0f;
    camera.position[1] = -5.0f;
    camera.position[2] = 132.0f;

    sceDevVu0Reset();
}
