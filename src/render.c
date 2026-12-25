// render.c -- the video part: its data, the equations that move objects, lights, camera and effects, and the drawing

#include "common.h"

int start_from_start = 0;
OBJECT_FILES object_files[] = {
    { "" },
    { "3dmodel/bgnd/sphere.ps2" },
    { "3dmodel/objects/cone.ps2" },
    { "3dmodel/objects/basecube.ps2" },
    { "3dmodel/objects/cube.ps2" },
    { "3dmodel/objects/cylinder.ps2" },
    { "3dmodel/objects/dodec1.ps2" },
    { "3dmodel/objects/dodec2.ps2" },
    { "3dmodel/objects/dodec3.ps2" },
    { "3dmodel/objects/hedra1.ps2" },
    { "3dmodel/objects/octa1.ps2" },
    { "3dmodel/objects/plane.ps2" },
    { "3dmodel/objects/pyramid.ps2" },
    { "3dmodel/objects/sphere.ps2" },
    { "3dmodel/objects/star1.ps2" },
    { "3dmodel/objects/teapot.ps2" },
    { "3dmodel/objects/tourus.ps2" },
    { "3dmodel/objects/more/asteroid.ps2" },
    { "3dmodel/objects/more/atom.ps2" },
    { "3dmodel/objects/more/bean.ps2" },
    { "3dmodel/objects/more/bentcube.ps2" },
    { "3dmodel/objects/more/blocks.ps2" },
    { "3dmodel/objects/more/bottle.ps2" },
    { "3dmodel/objects/more/capsule.ps2" },
    { "3dmodel/objects/more/carpet.ps2" },
    { "3dmodel/objects/more/chunky.ps2" },
    { "3dmodel/objects/more/cogthing.ps2" },
    { "3dmodel/objects/more/dna.ps2" },
    { "3dmodel/objects/more/fsphere" },
    { "3dmodel/objects/more/girder.ps2" },
    { "3dmodel/objects/more/infinit.ps2" },
    { "3dmodel/objects/more/knot.ps2" },
    { "3dmodel/objects/more/lfloor.ps2" },
    { "3dmodel/objects/more/lshape.ps2" },
    { "3dmodel/objects/more/pilar.ps2" },
    { "3dmodel/objects/more/roundbox.ps2" },
    { "3dmodel/objects/more/saucer.ps2" },
    { "3dmodel/objects/more/snooker.ps2" },
    { "3dmodel/objects/more/sphere.ps2" },
    { "3dmodel/objects/more/spindle.ps2" },
    { "3dmodel/objects/more/spring.ps2" },
    { "3dmodel/objects/more/squash.ps2" },
    { "3dmodel/objects/more/star.ps2" },
    { "3dmodel/objects/more/thing.ps2" },
    { "3dmodel/objects/more/ttwangle.ps2" },
    { "3dmodel/objects/more/tube.ps2" },
    { "3dmodel/objects/more/turnip.ps2" },
    { "3dmodel/objects/more/twangle.ps2" },
    { "3dmodel/objects/more/twisted.ps2" },
    { "3dmodel/objects/more/wframe.ps2" },
    { "3dmodel/objects/more/wheel.ps2" },
    { "3dmodel/objects/more/wheelth.ps2" },
    { "3dmodel/objects/zhedra2.ps2" },
    { "3dmodel/objects/zhedra3.ps2" },
    { "3dmodel/objects/zhedra4.ps2" },
    { "3dmodel/objects/zhedra5.ps2" },
    { "3dmodel/objects/zhedra6.ps2" }
};
TEXTURE_FILES texture_file[] = {
    { "", 0, NULL, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 } },
    {
        "3dmodel/textures/check1.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/darkma~1.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/limeston.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/metal.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/piston~1.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex0.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex3.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex4.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex7.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex10.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex13.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex14.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex16.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex17.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex18.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex19.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex20.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex21.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex22.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex23.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex24.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex26.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex27.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex28.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex30.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex31.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex32.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex33.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex34.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex35.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex36.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex38.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex39.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex40.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex41.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex42.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex43.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex44.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex45.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex46.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex47.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex48.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex49.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex51.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex52.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex53.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex55.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex56.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex59.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex60.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex61.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex63.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex64.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex65.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex66.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex67.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex70.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex72.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex73.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex74.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex75.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex76.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex77.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex79.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex80.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex81.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex82.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex83.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex85.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    },
    {
        "3dmodel/textures/ttex89.tim", 0, NULL,
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0 }
    }
};
int nr_textures_avail = 70;
OBJECT_TRANSFORM obj_transform[3000];
SCRATCH_PARAMS *scratch_params;
sceGifPacket render_pkt;
RENDER_JAM render_jam;
OBJECT_DATA *prev_data[4];
OBJECT_HEADER *obj_header[57];
OBJECT_ACTION *obj_action[4];
TIMINFO obj_tim;
OBJECT_HEADER *bgnd_sphere;
OBJECT_ACTION *bgnd_action;
void (*prevgamemode)();
ALLOCATION *render_vram_alloc;
DVE_PARAMS dve_params;
int pulsecol;
struct {
    float minX;                                     // 0x0
    float minY;                                     // 0x4
    float minZ;                                     // 0x8
    float maxX;                                     // 0xC
    float maxY;                                     // 0x10
    float maxZ;                                     // 0x14
} vid_min_max;
PATH camera_path;
PATH light_path[3];
VIDEO_TRACK video_track[1000];
PREVIEW_WINDOW preview_window;
int render_texture[1];
SPU_VARIABLES SpuVariables;
int hard_old_frame_count[2][24];

/*
================
TextureUse

Counts one more user of a texture, and loads it for the first one
================
*/
void TextureUse(int texture_nr)
{
    if (texture_nr > 0) {
        if (texture_file[texture_nr].instance == 0) {
            TimLoadNew(texture_file[texture_nr].filename, &texture_file[texture_nr].timinfo, 2);
        }
        texture_file[texture_nr].instance++;
    }
}

/*
================
TextureUnUse

Counts one user less, and frees the texture after the last one
================
*/
void TextureUnUse(int texture_nr)
{
    texture_file[texture_nr].instance--;
    if (texture_file[texture_nr].instance == 0) {
        TimFreeMainRAM(&texture_file[texture_nr].timinfo);
    }
}

TARGET_VARIABLES object_target_var[] = {
    { "NONE", 1, 0.0f, 0.0f },
    { "SHAPE", 1, 0.0f, 56.0f },
    { "QUANTITY", 1, 1.0f, 100.0f },
    { "SPACING", 1, 0.0f, 1000.0f },
    { "WIREFRAMED", 1, 0.0f, 1.0f },
    { "SPINED", 1, 0.0f, 1.0f },
    { "FILLED", 1, 0.0f, 1.0f },
    { "TEXTURE", 1, 0.0f, 70.0f },
    { "TRANSPARENCY", 1, 0.0f, 127.0f },
    { "INVERSE", 1, 0.0f, 1.0f },
    { "ROTATE VERTICAL", 2, -1.5707964f, 1.5707964f },
    { "ROTATE HORIZONTAL", 2, -1.5707964f, 1.5707964f },
    { "ROTATE CIRCULAR", 2, -1.5707964f, 1.5707964f },
    { "POSITION HORIZONTAL", 2, -500.0f, 500.0f },
    { "POSITION VERTICAL", 2, -500.0f, 500.0f },
    { "POSITION CIRCULAR", 2, -500.0f, 500.0f },
    { "WIDTH", 2, -30.0f, 30.0f },
    { "HEIGHT", 2, -30.0f, 30.0f },
    { "DEPTH", 2, -30.0f, 30.0f },
    { "TEXTURE SIZE", 1, 1.0f, 8.0f }
};

/*
================
Get_object_target_min_max

The range and type of variable idx of an object
================
*/
void Get_object_target_min_max(int idx, float *min, float *max, int *type)
{
    *min = object_target_var[idx].min;
    *max = object_target_var[idx].max;
    *type = object_target_var[idx].type;
}

/*
================
Get_object_target_var

Returns the name of variable idx of an object in new memory
================
*/
char *Get_object_target_var(int idx)
{
    char *s;

    s = memalign(64, 31);
    strcpy(s, object_target_var[idx].name);
    return s;
}

TARGET_VARIABLES light_target_var[] = {
    { "NONE", 1, 0.0f, 0.0f },
    { "LIGHT 1 RED", 2, 0.0f, 2.0f },
    { "LIGHT 1 BLUE", 2, 0.0f, 2.0f },
    { "LIGHT 1 GREEN", 2, 0.0f, 2.0f },
    { "LIGHT 1 HORIZONTAL", 2, -2.0f, 2.0f },
    { "LIGHT 1 VERTICAL", 2, -2.0f, 2.0f },
    { "LIGHT 1 DEPTH", 2, -2.0f, 2.0f },
    { "LIGHT 2 RED", 2, 0.0f, 2.0f },
    { "LIGHT 2 BLUE", 2, 0.0f, 2.0f },
    { "LIGHT 2 GREEN", 2, 0.0f, 2.0f },
    { "LIGHT 2 HORIZONTAL", 2, -2.0f, 2.0f },
    { "LIGHT 2 VERTICAL", 2, -2.0f, 2.0f },
    { "LIGHT 2 DEPTH", 2, -2.0f, 2.0f },
    { "LIGHT 3 RED", 2, 0.0f, 2.0f },
    { "LIGHT 3 BLUE", 2, 0.0f, 2.0f },
    { "LIGHT 3 GREEN", 2, 0.0f, 2.0f },
    { "LIGHT 3 HORIZONTAL", 2, -2.0f, 2.0f },
    { "LIGHT 3 VERTICAL", 2, -2.0f, 2.0f },
    { "LIGHT 3 DEPTH", 2, -2.0f, 2.0f },
    { "AMBIENT LIGHT RED", 2, 0.0f, 2.0f },
    { "AMBIENT LIGHT BLUE", 2, 0.0f, 2.0f },
    { "AMBIENT LIGHT GREEN", 2, 0.0f, 2.0f }
};

/*
================
Get_light_target_var

Returns the name of variable idx of the lights in new memory
================
*/
char *Get_light_target_var(int idx)
{
    char *s;

    s = memalign(64, 31);
    strcpy(s, light_target_var[idx].name);
    return s;
}

/*
================
Get_light_target_min_max

The range and type of variable idx of the lights
================
*/
void Get_light_target_min_max(int idx, float *min, float *max, int *type)
{
    *min = light_target_var[idx].min;
    *max = light_target_var[idx].max;
    *type = light_target_var[idx].type;
}

TARGET_VARIABLES dve_target_var[] = {
    { "NONE", 1, 0.0f, 0.0f },
    { "FEEDBACK", 1, 0.0f, 1.0f },
    { "FEEDBACK WIDTH", 2, -5.0f, 5.0f },
    { "FEEDBACK HEIGHT", 2, -5.0f, 5.0f },
    { "FADE LEVEL", 1, 0.0f, 127.0f },
    { "FEEDBACK ROTATION", 2, -3.0f, 3.0f },
    { "KALEIDESCOPE", 1, 0.0f, 1.0f },
    { "POP ART", 1, 0.0f, 1.0f },
    { "POP ART WIDTH", 1, 1.0f, 16.0f },
    { "POP ART HEIGHT", 1, 1.0f, 16.0f },
    { "3D JESTER VISION", 1, 0.0f, 1.0f }
};

/*
================
Get_DVE_target_var

Returns the name of variable idx of the picture effects in new memory
================
*/
char *Get_DVE_target_var(int idx)
{
    char *s;

    s = memalign(64, 31);
    strcpy(s, dve_target_var[idx].name);
    return s;
}

/*
================
Get_dve_target_min_max

The range and type of variable idx of the picture effects
================
*/
void Get_dve_target_min_max(int idx, float *min, float *max, int *type)
{
    *min = dve_target_var[idx].min;
    *max = dve_target_var[idx].max;
    *type = dve_target_var[idx].type;
}

TARGET_VARIABLES camera_target_var[] = {
    { "NONE", 1, 0.0f, 0.0f },
    { "TARGET HORIZONTAL", 2, -500.0f, 500.0f },
    { "TARGET VERTICAL", 2, -500.0f, 500.0f },
    { "TARGET DEPTH", 2, -500.0f, 500.0f },
    { "POSITION HORIZONTAL", 2, -500.0f, 500.0f },
    { "POSITION VERTICAL", 2, -500.0f, 500.0f },
    { "POSITION DEPTH", 2, -500.0f, 500.0f },
    { "FACE CENTRE", 1, 0.0f, 1.0f },
    { "VIEW ALL", 1, 0.0f, 1.0f }
};

/*
================
Get_camera_target_var

Returns the name of variable idx of the camera in new memory
================
*/
char *Get_camera_target_var(int idx)
{
    char *s;

    s = memalign(64, 31);
    strcpy(s, camera_target_var[idx].name);
    return s;
}

/*
================
Get_camera_target_min_max

The range and type of variable idx of the camera
================
*/
void Get_camera_target_min_max(int idx, float *min, float *max, int *type)
{
    *min = camera_target_var[idx].min;
    *max = camera_target_var[idx].max;
    *type = camera_target_var[idx].type;
}

SOURCE_VARIABLES source_var[] = {
    { "NONE", 0, 0.0f, 0.0f, 0.0f, 0.0f },
    { "SINE", 1, -1.0f, 1.0f, -1000.0f, 1000.0f },
    { "HALF CYCLE SINE", 1, -1.0f, 1.0f, -1000.0f, 1000.0f },
    { "COSINE", 1, -1.0f, 1.0f, -1000.0f, 1000.0f },
    { "HALF CYCLE COSINE", 1, -1.0f, 1.0f, -1000.0f, 1000.0f },
    { "TRIANGLE", 1, -1.0f, 1.0f, -1000.0f, 1000.0f },
    { "HALF CYCLE TRIANGLE", 1, -1.0f, 1.0f, -1000.0f, 1000.0f },
    { "CO TRIANGLE", 1, -1.0f, 1.0f, -1000.0f, 1000.0f },
    { "HALF CYCLE CO TRIANGLE", 1, -1.0f, 1.0f, -1000.0f, 1000.0f },
    { "RAMP", 1, -1.0f, 1.0f, -1000.0f, 1000.0f },
    { "HALF-CYCLE RAMP", 1, -1.0f, 1.0f, -1000.0f, 1000.0f },
    { "CO-RAMP", 1, -1.0f, 1.0f, -1000.0f, 1000.0f },
    { "HALF-CYCLE CO-RAMP", 1, -1.0f, 1.0f, -1000.0f, 1000.0f },
    { "SQUARE", 1, -1.0f, 1.0f, -1000.0f, 1000.0f },
    { "HALF-CYCLE SQUARE", 1, -1.0f, 1.0f, -1000.0f, 1000.0f },
    { "CO-SQUARE", 1, -1.0f, 1.0f, -1000.0f, 1000.0f },
    { "HALF-CYCLE CO-SQUARE", 1, -1.0f, 1.0f, -1000.0f, 1000.0f },
    { "25% PULSE", 1, -1.0f, 1.0f, -1000.0f, 1000.0f },
    { "HALF CYCLE 25% PULSE", 1, -1.0f, 1.0f, -1000.0f, 1000.0f },
    { "25% CO-PULSE", 1, -1.0f, 1.0f, -1000.0f, 1000.0f },
    { "HALF CYCLE 25% CO-PULSE", 1, -1.0f, 1.0f, -1000.0f, 1000.0f },
    { "75% PULSE", 1, -1.0f, 1.0f, -1000.0f, 1000.0f },
    { "HALF CYCLE 75% PULSE", 1, -1.0f, 1.0f, -1000.0f, 1000.0f },
    { "75% CO-PULSE", 1, -1.0f, 1.0f, -1000.0f, 1000.0f },
    { "HALF CYCLE 75% CO-PULSE", 1, -1.0f, 1.0f, -1000.0f, 1000.0f },
    { "NOISE", 1, -1.0f, 1.0f, -1000.0f, 1000.0f },
    { "KICKDRUM STARTED", 2, 0.0f, 0.0f, 0.0f, 0.0f },
    { "HI-HAT STARTED", 2, 0.0f, 0.0f, 0.0f, 0.0f },
    { "SNARE STARTED", 2, 0.0f, 0.0f, 0.0f, 0.0f },
    { "CYMBAL STARTED", 2, 0.0f, 0.0f, 0.0f, 0.0f },
    { "RHYTHM STARTED", 2, 0.0f, 0.0f, 0.0f, 0.0f },
    { "MELODY STARTED", 2, 0.0f, 0.0f, 0.0f, 0.0f },
    { "VOCAL STARTED", 2, 0.0f, 0.0f, 0.0f, 0.0f },
    { "BASS STARTED", 2, 0.0f, 0.0f, 0.0f, 0.0f },
    { "BEAT", 2, 0.0f, 0.0f, 0.0f, 0.0f },
    { "BAR", 2, 0.0f, 0.0f, 0.0f, 0.0f },
    { "4TH", 2, 0.0f, 0.0f, 0.0f, 0.0f },
    { "16TH", 2, 0.0f, 0.0f, 0.0f, 0.0f },
    { "KICKDRUM VOLUME", 2, 0.0f, 0.0f, 0.0f, 0.0f },
    { "HI-HAT VOLUME", 2, 0.0f, 0.0f, 0.0f, 0.0f },
    { "SNARE VOLUME", 2, 0.0f, 0.0f, 0.0f, 0.0f },
    { "CYMBAL VOLUME", 2, 0.0f, 0.0f, 0.0f, 0.0f },
    { "VOCAL SAMPLE VOLUME", 2, 0.0f, 0.0f, 0.0f, 0.0f },
    { "MELODY SAMPLE VOLUME", 2, 0.0f, 0.0f, 0.0f, 0.0f },
    { "RHYTHM SAMPLE VOLUME", 2, 0.0f, 0.0f, 0.0f, 0.0f },
    { "BASS SAMPLE VOLUME", 2, 0.0f, 0.0f, 0.0f, 0.0f },
    { "KICKDRUM PITCH", 2, 0.0f, 0.0f, 0.0f, 0.0f },
    { "HI-HAT PITCH", 2, 0.0f, 0.0f, 0.0f, 0.0f },
    { "SNARE PITCH", 2, 0.0f, 0.0f, 0.0f, 0.0f },
    { "CYMBAL PITCH", 2, 0.0f, 0.0f, 0.0f, 0.0f },
    { "VOCAL SAMPLE PITCH", 2, 0.0f, 0.0f, 0.0f, 0.0f },
    { "MELODY SAMPLE PITCH", 2, 0.0f, 0.0f, 0.0f, 0.0f },
    { "RHYTHM SAMPLE PITCH", 2, 0.0f, 0.0f, 0.0f, 0.0f },
    { "BASS SAMPLE PITCH", 2, 0.0f, 0.0f, 0.0f, 0.0f },
    { "YES", 3, 0.0f, 0.0f, 0.0f, 0.0f },
    { "NO", 3, 0.0f, 0.0f, 0.0f, 0.0f },
    { "FIXED NUMBER", 4, 0.0f, 0.0f, 0.0f, 0.0f },
    { "START OF VIDEO RIFF", 5, 0.0f, 0.0f, 0.0f, 0.0f }
};

/*
================
Get_Variable_min_max

The two ranges of source variable idx
================
*/
void Get_Variable_min_max(int idx, float *min1, float *max1, float *min2, float *max2)
{
    *min1 = source_var[idx].min1;
    *max1 = source_var[idx].max1;
    *min2 = source_var[idx].min2;
    *max2 = source_var[idx].max2;
}

u_long128 *render_base = NULL;
int nr_prims = 0;
int total_prims = 0;
int clip_planeL = 0;
int clip_planeH = 1000000;
int render_frame_count = 0;
int render_preview_flag = 0;
OPERAND_TYPES operand_types[] = {
    { " " },
    { "+" },
    { "-" },
    { "*" },
    { "÷" }
};

/*
================
Get_operand

Returns the name of an operand in new memory
================
*/
char *Get_operand(int idx)
{
    char *s;

    s = memalign(64, 5);
    strcpy(s, operand_types[idx].name);
    return s;
}

OBJECT_NAME object_name[] = {
    { "Object 1", 1 },
    { "Object 2", 1 },
    { "Object 3", 1 },
    { "Object 4", 1 },
    { "Lights", 2 },
    { "DVE", 3 },
    { "Camera", 4 }
};

/*
================
Get_source_var_type

The type of a source variable: 0 none, 1 a wave, 2 what the song plays, 3 on or off, 4 a number
================
*/
int Get_source_var_type(int idx)
{
    return source_var[idx].type;
}

/*
================
Get_source_var

Returns the name of a source variable in new memory
================
*/
char *Get_source_var(int idx)
{
    char *s;

    s = memalign(64, 31);
    strcpy(s, source_var[idx].name);
    return s;
}

int nr_objects_avail = 56;
int video_menu = 0;
int current_object = 0;
int current_target_var = 0;
int current_source_var = 0;
int current_equ_nr = 0;
int current_equ_selection = 0;
int current_operand = 0;
int current_slider = 0;
float pulse = 0.0f;
int formula_status = 1;
int current_video_track = 0;
int render_disable_menu = 0;
int time_path = 0;
int render_current_texture = 0;
float render_stereo_distance = 3.5f;
int render_stereo_red = 140;
int render_stereo_green = 200;

/*
================
render_get_info

Returns what the menu shows of a video riff: its style name and, for an object, its number, its texture and how it is
drawn: 1 filled, 2 as an outline, 3 with spokes, 4 with both, 0 not at all
================
*/
void render_get_info(int type, void *ptr, int *object_nr, int *tex_nr, int *fill_type, char *stylename)
{
    OBJECT_DATA *obj;

    switch (type) {
    case 1:
        obj = ptr;

        obj->equation[5].DestVarNr = 5;
        obj->equation[4].DestVarNr = 4;
        obj->equation[7].DestVarNr = 7;
        obj->equation[6].DestVarNr = 6;
        obj->equation[5].equ[0].SourceVarNr = 56;
        obj->equation[4].equ[0].SourceVarNr = 56;
        obj->equation[7].equ[0].SourceVarNr = 56;
        obj->equation[6].equ[0].SourceVarNr = 56;

        *object_nr = obj->equation[1].equ[0].value1;
        *tex_nr = obj->equation[7].equ[0].value1;
        *fill_type = 0;
        if (obj->equation[5].equ[0].value1 != 0.0f) {
            *fill_type = 3;
            if (obj->equation[4].equ[0].value1 != 0.0f) {
                *fill_type = 4;
            }
        } else if (obj->equation[4].equ[0].value1 != 0.0f) {
            *fill_type = 2;
        } else if (obj->equation[6].equ[0].value1 != 0.0f) {
            *fill_type = 1;
        }
        strncpy(stylename, obj->style_name, 32);
        break;
    case 2:
        strncpy(stylename, ((LIGHTS_DATA *) ptr)->style_name, 32);
        break;
    case 3:
        strncpy(stylename, ((DVE_DATA *) ptr)->style_name, 32);
        break;
    case 4:
        strncpy(stylename, ((CAMERA_DATA *) ptr)->style_name, 32);
        break;
    }
}

/*
================
render_clone_info

Returns a copy of a video riff in new memory
================
*/
void *render_clone_info(int type, void *ptr)
{
    void *new;

    new = NULL;
    switch (type) {
    case 1:
        new = memalign(64, sizeof(OBJECT_DATA));
        *(OBJECT_DATA *) new = *(OBJECT_DATA *) ptr;
        break;
    case 2:
        new = memalign(64, sizeof(LIGHTS_DATA));
        *(LIGHTS_DATA *) new = *(LIGHTS_DATA *) ptr;
        break;
    case 3:
        new = memalign(64, sizeof(DVE_DATA));
        *(DVE_DATA *) new = *(DVE_DATA *) ptr;
        break;
    case 4:
        new = memalign(64, sizeof(CAMERA_DATA));
        *(CAMERA_DATA *) new = *(CAMERA_DATA *) ptr;
        break;
    }
    return new;
}

/*
================
render_set_info

Gives a video riff its style name. The other parameters aren't used
================
*/
void render_set_info(int type, void *ptr, int *object_nr, int *tex_nr, int *fill_type, char *stylename)
{
    switch (type) {
    case 1:
        strncpy(((OBJECT_DATA *) ptr)->style_name, stylename, 32);
        break;
    case 2:
        strncpy(((LIGHTS_DATA *) ptr)->style_name, stylename, 32);
        break;
    case 3:
        strncpy(((DVE_DATA *) ptr)->style_name, stylename, 32);
        break;
    case 4:
        strncpy(((CAMERA_DATA *) ptr)->style_name, stylename, 32);
        break;
    }
}

/*
================
render_replace_pointer

Puts ptr2 in place of ptr1 all over the video track
================
*/
void render_replace_pointer(int type, void *ptr1, void *ptr2)
{
    int i;
    int u;
    OBJECT_DATA *obj1;
    OBJECT_DATA *obj2;
    LIGHTS_DATA *light1;
    LIGHTS_DATA *light2;
    DVE_DATA *dve1;
    DVE_DATA *dve2;
    CAMERA_DATA *cam1;
    CAMERA_DATA *cam2;

    switch (type) {
    case 1:
        obj1 = ptr1;
        obj2 = ptr2;
        for (i = 0; i < 999; i++) {
            for (u = 0; u < 4; u++) {
                if (video_track[i].object_data[u] == obj1) {
                    video_track[i].object_data[u] = obj2;
                }
            }
        }
        break;
    case 2:
        light1 = ptr1;
        light2 = ptr2;
        for (i = 0; i < 999; i++) {
            if (video_track[i].light_data == light1) {
                video_track[i].light_data = light2;
            }
        }
        break;
    case 3:
        dve1 = ptr1;
        dve2 = ptr2;
        for (i = 0; i < 999; i++) {
            if (video_track[i].dve_data == dve1) {
                video_track[i].dve_data = dve2;
            }
        }
        break;
    case 4:
        cam1 = ptr1;
        cam2 = ptr2;
        for (i = 0; i < 999; i++) {
            if (video_track[i].camera_data == cam1) {
                video_track[i].camera_data = cam2;
            }
        }
        break;
    }
}

/*
================
render_set_preview_window

Fits a window with the shape of the screen into the given box, in its middle
================
*/
void render_set_preview_window(float x, float y, float w, float h)
{
    float aspectx;
    float aspecty;
    float aspect;

    aspectx = 640.0f / w;
    aspecty = 200.0f / h;
    aspect = aspectx < aspecty ? aspectx : aspecty;

    preview_window.w = 640.0f / aspect;
    preview_window.x = x + w * 0.5 - preview_window.w * 0.5;
    preview_window.h = 200.0f / aspect;
    preview_window.y = y + h * 0.5 - preview_window.h * 0.5;

    preview_window.x = preview_window.x * 16.0;    // the graphics chip counts in 16ths of a pixel
    preview_window.w = preview_window.w * 16.0;
    preview_window.y = preview_window.y * 16.0;
    preview_window.h = preview_window.h * 16.0;
}

/*
================
render_set_preview_window_fixed

Sets the preview window to exactly the given box
================
*/
void render_set_preview_window_fixed(float x, float y, float w, float h)
{
    preview_window.x = x;
    preview_window.w = w;

    preview_window.h = h;
    preview_window.y = y;

    preview_window.x = preview_window.x * 16.0;
    preview_window.w = preview_window.w * 16.0;
    preview_window.y = preview_window.y * 16.0;
    preview_window.h = preview_window.h * 16.0;
}

/*
================
render_new_camera

Returns new, empty data for a camera
================
*/
CAMERA_DATA *render_new_camera(void)
{
    CAMERA_DATA *cam;

    cam = memalign(64, sizeof(CAMERA_DATA));
    if (cam) {
        memset(cam, 0, sizeof(CAMERA_DATA));
    }
    return cam;
}

/*
================
render_new_dve

Returns new, empty data for the picture effects
================
*/
DVE_DATA *render_new_dve(void)
{
    DVE_DATA *dve;

    dve = memalign(64, sizeof(DVE_DATA));
    if (dve) {
        memset(dve, 0, sizeof(DVE_DATA));
    }
    return dve;
}

/*
================
render_new_lights

Returns new, empty data for the lights
================
*/
LIGHTS_DATA *render_new_lights(void)
{
    LIGHTS_DATA *lights;

    lights = memalign(64, sizeof(LIGHTS_DATA));
    if (lights) {
        memset(lights, 0, sizeof(LIGHTS_DATA));
    }
    return lights;
}

/*
================
render_new_object

Returns new, empty data for an object
================
*/
OBJECT_DATA *render_new_object(void)
{
    OBJECT_DATA *object;

    object = memalign(64, sizeof(OBJECT_DATA));
    if (object) {
        memset(object, 0, sizeof(OBJECT_DATA));
    }
    return object;
}

/*
================
render_paste_riff

Puts a video riff at a place of the video track
================
*/
void render_paste_riff(void *ptr, int track_pos, int type, int object_nr)
{
    switch (type) {
    case 1:
        video_track[track_pos].object_data[object_nr] = ptr;
        break;
    case 2:
        video_track[track_pos].light_data = ptr;
        break;
    case 3:
        video_track[track_pos].dve_data = ptr;
        break;
    case 4:
        video_track[track_pos].camera_data = ptr;
        break;
    }
}

/*
================
render_delete_riff

Takes a video riff out of the video track. Returns it, or NULL
================
*/
void *render_delete_riff(int track_pos, int type, int object_nr)
{
    void *ptr;

    ptr = NULL;
    switch (type) {
    case 1:
        ptr = video_track[track_pos].object_data[object_nr];
        video_track[track_pos].object_data[object_nr] = NULL;
        break;
    case 2:
        ptr = video_track[track_pos].light_data;
        video_track[track_pos].light_data = NULL;
        break;
    case 3:
        ptr = video_track[track_pos].dve_data;
        video_track[track_pos].dve_data = NULL;
        break;
    case 4:
        ptr = video_track[track_pos].camera_data;
        video_track[track_pos].camera_data = NULL;
        break;
    }
    return ptr;
}

/*
================
render_clear_pos

Empties a place of the video track
================
*/
void render_clear_pos(int pos)
{
    video_track[pos].object_data[0] = NULL;
    video_track[pos].object_data[1] = NULL;
    video_track[pos].object_data[2] = NULL;
    video_track[pos].object_data[3] = NULL;
    video_track[pos].light_data = NULL;
    video_track[pos].dve_data = NULL;
    video_track[pos].camera_data = NULL;
}

/*
================
render_free_pos

Frees everything at a place of the video track, and empties it
================
*/
void render_free_pos(int pos)
{
    if (video_track[pos].object_data[0]) {
        free(video_track[pos].object_data[0]);
    }
    if (video_track[pos].object_data[1]) {
        free(video_track[pos].object_data[1]);
    }
    if (video_track[pos].object_data[2]) {
        free(video_track[pos].object_data[2]);
    }
    if (video_track[pos].object_data[3]) {
        free(video_track[pos].object_data[3]);
    }
    if (video_track[pos].light_data) {
        free(video_track[pos].light_data);
    }
    if (video_track[pos].dve_data) {
        free(video_track[pos].dve_data);
    }
    if (video_track[pos].camera_data) {
        free(video_track[pos].camera_data);
    }

    video_track[pos].object_data[0] = NULL;
    video_track[pos].object_data[1] = NULL;
    video_track[pos].object_data[2] = NULL;
    video_track[pos].object_data[3] = NULL;
    video_track[pos].light_data = NULL;
    video_track[pos].dve_data = NULL;
    video_track[pos].camera_data = NULL;
}

/*
================
render_copy_pos

Copies a place of the video track to another one
================
*/
void render_copy_pos(int source, int dest)
{
    video_track[dest].object_data[0] = video_track[source].object_data[0];
    video_track[dest].object_data[1] = video_track[source].object_data[1];
    video_track[dest].object_data[2] = video_track[source].object_data[2];
    video_track[dest].object_data[3] = video_track[source].object_data[3];
    video_track[dest].light_data = video_track[source].light_data;
    video_track[dest].dve_data = video_track[source].dve_data;
    video_track[dest].camera_data = video_track[source].camera_data;
}

/*
================
render_save_video_riff

Writes a video riff to a file on the development host
================
*/
void render_save_video_riff(char *filename, char *data, int type)
{
    int file;

    if (!data) {
        return;
    }
    printf("about to save video riff [%s]\n", filename);

    switch (type) {
    case 1:
        file = FileOpenWrite(filename);
        FileWrite(file, data, sizeof(OBJECT_DATA));
        FileClose(file);
        break;
    case 2:
        file = FileOpenWrite(filename);
        FileWrite(file, data, sizeof(LIGHTS_DATA));
        FileClose(file);
        break;
    case 3:
        file = FileOpenWrite(filename);
        FileWrite(file, data, sizeof(DVE_DATA));
        FileClose(file);
        break;
    case 4:
        file = FileOpenWrite(filename);
        FileWrite(file, data, sizeof(CAMERA_DATA));
        FileClose(file);
        break;
    }
}

/*
================
render_get_save_size

Returns how many bytes render_save_to_mem will write, or 0 if there is no video at all
================
*/
int render_get_save_size(void)
{
    int offset;
    int object;
    int i;
    int size;

    size = sizeof(RENDER_SAVE_HEADER);

    for (i = 1; i < 1000; i++) {
        if (video_palette->track_column->riff[i]) {
            switch (video_palette->track_column->riff[i]->type) {
            case 4:
                size += sizeof(RENDER_SAVE_ITEM) + sizeof(OBJECT_DATA);
                break;
            case 5:
                size += sizeof(RENDER_SAVE_ITEM) + sizeof(LIGHTS_DATA);
                break;
            case 6:
                size += sizeof(RENDER_SAVE_ITEM) + sizeof(DVE_DATA);
                break;
            case 7:
                size += sizeof(RENDER_SAVE_ITEM) + sizeof(CAMERA_DATA);
                break;
            }
        }
    }

    for (offset = 0; offset < 999; offset++) {
        for (object = 0; object < 4; object++) {
            if (video_track[offset].object_data[object]) {
                size += sizeof(RENDER_SAVE_TRACK);
            }
        }
        if (video_track[offset].light_data) {
            size += sizeof(RENDER_SAVE_TRACK);
        }
        if (video_track[offset].dve_data) {
            size += sizeof(RENDER_SAVE_TRACK);
        }
        if (video_track[offset].camera_data) {
            size += sizeof(RENDER_SAVE_TRACK);
        }
    }

    if (size == sizeof(RENDER_SAVE_HEADER)) {
        return 0;
    }
    return size;
}

/*
================
GetPaletteNr

Returns the place in the video palette of the riff with this data, or -1.
BUG: a riff without data, and whose parent has none either, is taken for the right one
================
*/
int GetPaletteNr(void *ptr)
{
    int i;

    for (i = 1; i < 1000; i++) {
        if (video_palette->track_column->riff[i]) {
            if (video_palette->track_column->riff[i]->data == ptr) {
                return i;
            }
            if (video_palette->track_column->riff[i]->data == NULL) {
                if (video_palette->track_column->riff[i]->parent->data == NULL) {
                    return i;
                }
            }
        }
    }
    return -1;
}

/*
================
render_save_to_mem

Writes the video palette and the video track to new memory: a header, the riffs, then their places. Returns it
================
*/
char *render_save_to_mem(void)
{
    char *data;
    RENDER_SAVE save;
    RENDER_SAVE_HEADER *header;
    RIFF *riff;
    int i;
    int offset;
    int object;
    int size;    // our name: the debug info has no record of it, and ours has none either

    object = 0;

    size = render_get_save_size();
    data = memalign(64, size);
    save.save_header = (RENDER_SAVE_HEADER *) data;
    header = save.save_header;
    header->nr_items = 0;
    header->nr_tracks = 0;
    save.save_header++;

    for (i = 1; i < 1000; i++) {
        if (video_palette->track_column->riff[i]) {
            switch (video_palette->track_column->riff[i]->type) {
            case 4:
                save.save_item->type = 1;
                save.save_item->obj_nr = object;
                riff = video_palette->track_column->riff[i];
                strncpy(save.save_item->name, riff->name, sizeof(save.save_item->name));
                header->nr_items++;
                save.save_item++;
                *(OBJECT_DATA *) save.save_char = *(OBJECT_DATA *) video_palette->track_column->riff[i]->data;
                save.save_char += sizeof(OBJECT_DATA);
                break;
            case 5:
                save.save_item->type = 2;
                riff = video_palette->track_column->riff[i];
                strncpy(save.save_item->name, riff->name, sizeof(save.save_item->name));
                header->nr_items++;
                save.save_item++;
                *(LIGHTS_DATA *) save.save_char = *(LIGHTS_DATA *) video_palette->track_column->riff[i]->data;
                save.save_char += sizeof(LIGHTS_DATA);
                break;
            case 6:
                save.save_item->type = 3;
                riff = video_palette->track_column->riff[i];
                strncpy(save.save_item->name, riff->name, sizeof(save.save_item->name));
                header->nr_items++;
                save.save_item++;
                *(DVE_DATA *) save.save_char = *(DVE_DATA *) video_palette->track_column->riff[i]->data;
                save.save_char += sizeof(DVE_DATA);
                break;
            case 7:
                save.save_item->type = 4;
                riff = video_palette->track_column->riff[i];
                strncpy(save.save_item->name, riff->name, sizeof(save.save_item->name));
                header->nr_items++;
                save.save_item++;
                *(CAMERA_DATA *) save.save_char = *(CAMERA_DATA *) video_palette->track_column->riff[i]->data;
                save.save_char += sizeof(CAMERA_DATA);
                break;
            }
        }
    }

    for (offset = 0; offset < 999; offset++) {
        for (object = 0; object < 4; object++) {
            if (video_track[offset].object_data[object]) {
                int nr;

                nr = GetPaletteNr(video_track[offset].object_data[object]);
                if (nr == -1) {
                    printf("ERROR, VIDEO EXISTS IN SONG BUT NOT PALETTE file %s line %d\n", "render.c", 1696);
                } else {
                    save.save_track->offset = offset;
                    save.save_track->obj_nr = object;
                    save.save_track->palette_nr = nr;
                    save.save_track->type = 1;
                    save.save_track++;
                    header->nr_tracks++;
                }
            }
        }
        if (video_track[offset].light_data) {
            int nr;

            nr = GetPaletteNr(video_track[offset].light_data);
            if (nr == -1) {
                printf("ERROR, VIDEO EXISTS IN SONG BUT NOT PALETTE file %s line %d\n", "render.c", 1717);
            } else {
                save.save_track->offset = offset;
                save.save_track->palette_nr = nr;
                save.save_track->type = 2;
                save.save_track++;
                header->nr_tracks++;
            }
        }
        if (video_track[offset].dve_data) {
            int nr;

            nr = GetPaletteNr(video_track[offset].dve_data);
            if (nr == -1) {
                printf("ERROR, VIDEO EXISTS IN SONG BUT NOT PALETTE file %s line %d\n", "render.c", 1736);
            } else {
                save.save_track->offset = offset;
                save.save_track->palette_nr = nr;
                save.save_track->type = 3;
                save.save_track++;
                header->nr_tracks++;
            }
        }
        if (video_track[offset].camera_data) {
            int nr;

            nr = GetPaletteNr(video_track[offset].camera_data);
            if (nr == -1) {
                printf("ERROR, VIDEO EXISTS IN SONG BUT NOT PALETTE file %s line %d\n", "render.c", 1755);
            } else {
                save.save_track->offset = offset;
                save.save_track->palette_nr = nr;
                save.save_track->type = 4;
                save.save_track++;
                header->nr_tracks++;
            }
        }
    }
    return data;
}

/*
================
render_load_from_mem

Adds the riffs of a saved video to the palette, and puts them on the video track from append_pos on
================
*/
int render_load_from_mem(char *data, int append_pos)
{
    RENDER_SAVE save;
    RENDER_SAVE_HEADER *header;
    int i;
    int video_riff_count;
    int append;

    video_riff_count = 0;
    append = 0;
    save.save_header = (RENDER_SAVE_HEADER *) data;
    header = save.save_header;

    for (i = 0; i < 1000; i++) {
        if (video_palette->track_column->riff[i]) {
            video_riff_count++;
        }
    }
    save.save_header++;

    printf("append_pos %d \n", append_pos);
    printf("riff_count %d \n", video_riff_count);

    if (append_pos >= 0) {
        append = append_pos;
    }

    for (i = 0; i < header->nr_items; i++) {
        switch (save.save_item->type) {
        case 1: {
            RIFF *video_riff;

            video_riff = add_to_video_palette(0, 1, save.save_item->name, 4);

            save.save_item++;
            if (video_riff) {
                video_riff->data = memalign(64, sizeof(OBJECT_DATA));
                *(OBJECT_DATA *) video_riff->data = *(OBJECT_DATA *) save.save_char;
            }
            save.save_char += sizeof(OBJECT_DATA);
            break;
        }
        case 2: {
            RIFF *video_riff;

            video_riff = add_to_video_palette(0, 1, save.save_item->name, 5);

            save.save_item++;
            if (video_riff) {
                video_riff->data = memalign(64, sizeof(LIGHTS_DATA));
                *(LIGHTS_DATA *) video_riff->data = *(LIGHTS_DATA *) save.save_char;
            }
            save.save_char += sizeof(LIGHTS_DATA);
            break;
        }
        case 3: {
            RIFF *video_riff;

            video_riff = add_to_video_palette(0, 1, save.save_item->name, 6);

            save.save_item++;
            if (video_riff) {
                video_riff->data = memalign(64, sizeof(DVE_DATA));
                *(DVE_DATA *) video_riff->data = *(DVE_DATA *) save.save_char;
            }
            save.save_char += sizeof(DVE_DATA);
            break;
        }
        case 4: {
            RIFF *video_riff;

            video_riff = add_to_video_palette(0, 1, save.save_item->name, 7);

            save.save_item++;
            if (video_riff) {
                video_riff->data = memalign(64, sizeof(CAMERA_DATA));
                *(CAMERA_DATA *) video_riff->data = *(CAMERA_DATA *) save.save_char;
            }
            save.save_char += sizeof(CAMERA_DATA);
            break;
        }
        }
    }

    for (i = 0; i < header->nr_tracks; i++) {
        int type;

        type = save.save_track->type;
        switch (type) {
        case 1: {
            int offset;
            int object;

            offset = save.save_track->offset + append;
            object = save.save_track->obj_nr;
            if (offset < 999 && save.save_track->palette_nr + video_riff_count < 999) {
                video_track[offset].object_data[object] = (OBJECT_DATA *)
                        video_palette->track_column->riff[save.save_track->palette_nr + video_riff_count];
                paste_video_riff(wave_track, object, offset,
                        video_palette->track_column->riff[save.save_track->palette_nr + video_riff_count]);
            }
            save.save_track++;
            break;
        }
        case 2: {
            int offset;

            offset = save.save_track->offset + append;
            if (offset < 999 && save.save_track->palette_nr + video_riff_count < 999) {
                video_track[offset].light_data = (LIGHTS_DATA *)
                        video_palette->track_column->riff[save.save_track->palette_nr + video_riff_count];
                paste_video_riff(particle_track, 0, offset,
                        video_palette->track_column->riff[save.save_track->palette_nr + video_riff_count]);
            }
            save.save_track++;
            break;
        }
        case 3: {
            int offset;

            offset = save.save_track->offset + append;
            if (offset < 999 && save.save_track->palette_nr + video_riff_count < 999) {
                video_track[offset].dve_data = (DVE_DATA *)
                        video_palette->track_column->riff[save.save_track->palette_nr + video_riff_count];
                paste_video_riff(deltamap_track, 0, offset,
                        video_palette->track_column->riff[save.save_track->palette_nr + video_riff_count]);
            }
            save.save_track++;
            break;
        }
        case 4: {
            int offset;

            offset = save.save_track->offset + append;
            if (offset < 999 && save.save_track->palette_nr + video_riff_count < 999) {
                video_track[offset].camera_data = (CAMERA_DATA *)
                        video_palette->track_column->riff[save.save_track->palette_nr + video_riff_count];
                paste_video_riff(palette_track, 0, offset,
                        video_palette->track_column->riff[save.save_track->palette_nr + video_riff_count]);
            }
            save.save_track++;
            break;
        }
        }
    }
    return 1;
}

/*
================
render_load_video_riff

Reads a video riff from the disc. type, track_pos and object_nr aren't used
================
*/
void *render_load_video_riff(char *filename, int type, int track_pos, int object_nr)
{
    return WadReadAlloc(filename);
}

/*
================
render_set_default_object

Puts an object back in the middle, at its normal size and without effects
================
*/
void render_set_default_object(int obj_nr)
{
    obj_action[obj_nr]->object_nr = 0;

    obj_action[obj_nr]->obj_scale[0] = 1.0f;
    obj_action[obj_nr]->obj_scale[1] = 1.0f;
    obj_action[obj_nr]->obj_scale[2] = 1.0f;
    obj_action[obj_nr]->obj_scale[3] = 1.0f;
    obj_action[obj_nr]->obj_translation[0] = 0.0f;
    obj_action[obj_nr]->obj_translation[1] = 0.0f;
    obj_action[obj_nr]->obj_translation[2] = 0.0f;
    obj_action[obj_nr]->obj_rotate[0] = 0.0f;
    obj_action[obj_nr]->obj_rotate[1] = 0.0f;
    obj_action[obj_nr]->obj_rotate[2] = 0.0f;
    obj_action[obj_nr]->rotate_flag = 0;
    obj_action[obj_nr]->scale_flag = 0;
    obj_action[obj_nr]->spine_flag = 0;
    obj_action[obj_nr]->wire_frame_flag = 0;
    obj_action[obj_nr]->negative_flag = 0;
    obj_action[obj_nr]->filled_flag = 1;
    obj_action[obj_nr]->texture_nr = 0;
    obj_action[obj_nr]->alpha_level = 128;
    obj_action[obj_nr]->occurences = 1;
    obj_action[obj_nr]->texture_tile_nr = 1;
}

/*
================
render_set_defaults

Puts the picture effects, the three lights and the camera at their normal places
================
*/
void render_set_defaults(void)
{
    memset(&dve_params, 0, sizeof(dve_params));

    scratch_params->global_light.light_col[0][0] = 1.0f;
    scratch_params->global_light.light_col[0][1] = 1.0f;
    scratch_params->global_light.light_col[0][2] = 1.0f;

    scratch_params->global_light.light_dir[0][0] = -0.12f;
    scratch_params->global_light.light_dir[0][2] = 1.1f;
    scratch_params->global_light.light_dir[0][1] = -2.0f;

    scratch_params->global_light.light_col[1][0] = 1.0f;
    scratch_params->global_light.light_col[1][1] = 1.0f;
    scratch_params->global_light.light_col[1][2] = 1.0f;

    scratch_params->global_light.light_dir[1][0] = 1.0f;
    scratch_params->global_light.light_dir[1][2] = -1.05f;
    scratch_params->global_light.light_dir[1][1] = -0.697f;

    scratch_params->global_light.light_col[2][0] = 1.0f;
    scratch_params->global_light.light_col[2][1] = 1.0f;
    scratch_params->global_light.light_col[2][2] = 1.0f;

    scratch_params->global_light.light_dir[2][0] = -0.6f;
    scratch_params->global_light.light_dir[2][2] = 0.6f;
    scratch_params->global_light.light_dir[2][1] = 0.8f;

    scratch_params->global_light.ambient[0] = 1.0f;
    scratch_params->global_light.ambient[1] = 1.0f;
    scratch_params->global_light.ambient[2] = 1.0f;

    scratch_params->render_camera.target[0] = 0.0f;
    scratch_params->render_camera.target[1] = 0.0f;
    scratch_params->render_camera.target[2] = 0.0f;

    scratch_params->render_camera.position[0] = 0.0f;
    scratch_params->render_camera.position[2] = 0.0f;
    scratch_params->render_camera.position[1] = 132.0f;
}

/*
================
process_path

Moves a point on along its path. The speed goes from 0 to 255
================
*/
void process_path(PATH *path)
{
    if (path->speed > 0.0f) {
        path->pos = path->freq * 6.284;
        path->p1x = sinf(path->pos * (path->speed / 255.0f) * time_path) * path->scalex;
        path->p1y = cosf(path->pos * (path->speed / 255.0f) * time_path) * path->scaley;
    }
    time_path++;
}

/*
================
GetTarget

Returns a variable that an equation can set, and how many there are of its type (1 object, 2 lights, 3 picture
effects, 4 camera)
================
*/
TARGET_VARIABLES *GetTarget(int type_nr, int target_var_nr, int *nr_vars)
{
    TARGET_VARIABLES *target;

    target = NULL;
    switch (type_nr) {
    case 1:
        *nr_vars = 20;
        target = &object_target_var[target_var_nr];
        break;
    case 2:
        *nr_vars = 22;
        target = &light_target_var[target_var_nr];
        break;
    case 3:
        *nr_vars = 11;
        target = &dve_target_var[target_var_nr];
        break;
    case 4:
        *nr_vars = 9;
        target = &camera_target_var[target_var_nr];
        break;
    }
    return target;
}

/*
================
draw_equation

Draws an equation: the name of what it sets, and its values and operands in turn. The selected part pulses
================
*/
void draw_equation(TARGET_VARIABLES *target, EQUATION *equ, int x, int y)
{
    int u;
    int i;
    int w;

    w = 160;

    if (current_equ_selection == -1) {
        RectPacketShaded(x << 4, y << 4, (x + w) << 4, (y + 8) << 4, 64100, 2, pulsecol, 2, 2, pulsecol, 2, 64, 64);
    } else {
        RectPacketShaded(x << 4, y << 4, (x + w) << 4, (y + 8) << 4, 64100, 2, 64, 2, 2, 64, 2, 64, 64);
    }

    FontDraw(&jamfont, target->name, x, y, 65000, 1.0f, 0);
    x += w;
    FontDraw(&jamfont, "=", x, y, 65000, 1.0f, 0);
    x += 16;

    for (u = 0; u < 11; u++) {
        if (u == 0) {
            i = 0;
        } else {
            i = u / 2;
        }
        if ((u & 1) == 0) {
            w = 160;
            if (current_equ_selection == u) {
                RectPacketShaded(x << 4, y << 4, (x + w) << 4, (y + 8) << 4, 64100, 2, pulsecol, 2, 2, pulsecol, 2, 64,
                        64);
            } else {
                RectPacketShaded(x << 4, y << 4, (x + w) << 4, (y + 8) << 4, 64100, 2, 64, 2, 2, 64, 2, 64, 64);
            }

            if (source_var[equ->equ[i].SourceVarNr].type == 4) {
                char s[256];

                if (target->type == 1) {
                    sprintf(s, "%d", (int) equ->equ[i].value1);
                } else {
                    sprintf(s, "%f", equ->equ[i].value1);
                }
                FontDraw(&jamfont, s, x, y, 65000, 1.0f, 0);
            } else if (source_var[equ->equ[i].SourceVarNr].type == 1) {
                char s[256];

                sprintf(s, "%s(%0.3f)*%0.3f", source_var[equ->equ[i].SourceVarNr].name, equ->equ[i].value1,
                        equ->equ[i].value2);
                FontDraw(&jamfont, s, x, y, 65000, 1.0f, 0);
            } else {
                FontDraw(&jamfont, source_var[equ->equ[i].SourceVarNr].name, x, y, 65000, 1.0f, 0);
            }
            x += w;
            if (x + 16 > 640) {
                x = 0;
                y += 8;
            }
        } else {
            w = 16;
            if (current_equ_selection == u) {
                RectPacketShaded(x << 4, y << 4, (x + w) << 4, (y + 8) << 4, 64100, 2, pulsecol, 2, 2, pulsecol, 2, 64,
                        64);
            } else {
                RectPacketShaded(x << 4, y << 4, (x + w) << 4, (y + 8) << 4, 64100, 2, 64, 2, 2, 64, 2, 64, 64);
            }

            switch (equ->operand[(u - 1) / 2]) {
            case 1:
                FontDraw(&jamfont, operand_types[1].name, x, y, 65000, 1.0f, 0);
                break;
            case 2:
                FontDraw(&jamfont, operand_types[2].name, x, y, 65000, 1.0f, 0);
                break;
            case 3:
                FontDraw(&jamfont, operand_types[3].name, x, y, 65000, 1.0f, 0);
                break;
            case 4:
                FontDraw(&jamfont, operand_types[4].name, x, y, 65000, 1.0f, 0);
                break;
            }
            x += w;
            if (x + 160 > 640) {
                x = 0;
                y += 8;
            }
        }
    }
}

/*
================
draw_operands

Lists the operands; the current one pulses
================
*/
void draw_operands(void)
{
    int i;
    int x;
    int y;

    x = 0;
    y = 88;

    for (i = 0; i < sizeof(operand_types) / sizeof(operand_types[0]); i++) {
        FontDraw(&jamfont, operand_types[i].name, x, y, 65000, 1.0f, 0);
        if (current_operand == i) {
            RectPacketShaded(x << 4, y << 4, (x + 16) << 4, (y + 8) << 4, 64100, pulsecol, pulsecol, 2, pulsecol,
                    pulsecol, 2, 64, 64);
        } else {
            RectPacketShaded(x << 4, y << 4, (x + 16) << 4, (y + 8) << 4, 64100, 64, 2, 2, 64, 2, 2, 32, 32);
        }
        x += 16;
        if (x >= 640) {
            x = 0;
            y += 8;
        }
    }
}

/*
================
draw_object_text

Lists the four objects, the lights, the picture effects and the camera
================
*/
void draw_object_text(void)
{
    int i;
    int x;
    int y;

    x = 0;
    y = 80;

    for (i = 0; i < sizeof(object_name) / sizeof(object_name[0]); i++) {
        FontDraw(&jamfont, object_name[i].name, x, y, 65000, 1.0f, 0);
        if (current_object == i) {
            RectPacketShaded(x << 4, y << 4, (x + 64) << 4, (y + 8) << 4, 64100, pulsecol, 2, 2, pulsecol, 2, 2, 64,
                    64);
        } else {
            RectPacketShaded(x << 4, y << 4, (x + 64) << 4, (y + 8) << 4, 64100, 64, 2, 2, 64, 2, 2, 32, 32);
        }
        x += 64;
        if (x >= 640) {
            x = 0;
            y += 8;
        }
    }
}

/*
================
draw_target_text

Lists the variables that an equation of this type can set
================
*/
void draw_target_text(int type_nr)
{
    int i;
    int x;
    int y;
    int w;
    int nr_vars;
    TARGET_VARIABLES *target;

    nr_vars = 0;
    target = GetTarget(type_nr, 0, &nr_vars);

    w = 160;

    x = 0;
    y = 88;
    for (i = 0; i < nr_vars; i++) {
        FontDraw(&jamfont, target[i].name, x, y, 65000, 1.0f, 0);
        if (current_target_var == i) {
            RectPacketShaded(x << 4, y << 4, (x + w) << 4, (y + 8) << 4, 64100, 2, 2, pulsecol, 2, 2, pulsecol, 64, 64);
        } else {
            RectPacketShaded(x << 4, y << 4, (x + w) << 4, (y + 8) << 4, 64100, 2, 2, 64, 2, 2, 64, 32, 32);
        }
        x += w;
        if (x + w > 640) {
            x = 0;
            y += 8;
        }
    }
}

/*
================
draw_source_text

Lists the variables that an equation can use
================
*/
void draw_source_text(void)
{
    int i;
    int x;
    int y;

    x = 0;
    y = 88;

    for (i = 0; i < sizeof(source_var) / sizeof(source_var[0]); i++) {
        FontDraw(&jamfont, source_var[i].name, x, y, 65000, 1.0f, 0);
        if (current_source_var == i) {
            RectPacketShaded(x << 4, y << 4, (x + 160) << 4, (y + 8) << 4, 64100, 2, 2, pulsecol, 2, 2, pulsecol, 64,
                    64);
        } else {
            RectPacketShaded(x << 4, y << 4, (x + 160) << 4, (y + 8) << 4, 64100, 2, 2, 64, 2, 2, 64, 32, 32);
        }
        x += 160;
        if (x + 160 > 640) {
            x = 0;
            y += 8;
        }
    }
}

/*
================
draw_slider

Draws a slider with its name. pulse says whether its knob pulses; step isn't used
================
*/
void draw_slider(char *name, int x, int y, float min, float max, float step, float *value, int pulse)
{
    int pos;
    float range;

    FontDraw(&jamfont, name, x, y, 65000, 1.0f, 0);
    y += 8;

    DrawRectCol(x << 4, y << 4, (x + 300) << 4, (y + 16) << 4, 64010, 32, 64, 32, 32, 64, 32, 32, 64, 32, 32, 64, 32,
            127, 127);
    DrawRectCol((x + 4) << 4, (y + 2) << 4, (x + 296) << 4, (y + 14) << 4, 64020, 32, 128, 32, 32, 128, 32, 32, 128,
            32, 32, 128, 32, 127, 127);

    range = max - min;

    pos = (*value - min) / range * 282.0f;

    if (pulse) {
        DrawRectCol((x + 4 + pos) << 4, (y + 2) << 4, (x + 8 + pos) << 4, (y + 14) << 4, 64020, pulsecol, 32, 32,
                pulsecol, 32, 32, pulsecol, 32, 32, 128, 32, 32, 127, 127);
    } else {
        DrawRectCol((x + 4 + pos) << 4, (y + 2) << 4, (x + 8 + pos) << 4, (y + 14) << 4, 64020, 128, 32, 32, 128,
                32, 32, 128, 32, 32, 128, 32, 32, 127, 127);
    }
}

/*
================
GetEquation

Returns an equation of the riff at a place of the video track. object_nr 0 to 3 are the objects, 4 to 6 the lights,
picture effects and camera
================
*/
EQUATION *GetEquation(int track_pos, int object_nr, int current_var)
{
    EQUATION *equ;
    int type_nr;

    equ = NULL;
    type_nr = object_name[object_nr].type;
    switch (type_nr) {
    case 1:
        equ = &video_track[track_pos].object_data[object_nr]->equation[current_var];
        break;
    case 2:
        equ = &video_track[track_pos].light_data->equation[current_var];
        break;
    case 3:
        equ = &video_track[track_pos].dve_data->equation[current_var];
        break;
    case 4:
        equ = &video_track[track_pos].camera_data->equation[current_var];
        break;
    }
    return equ;
}

/*
================
draw_video_menu

The editor for the equations. formula_status says what the user is doing: 1 choosing an object, 2 one of its
variables, 3 a part of the equation, 4 its source variable, 5 an operand, 6 a number, 7 the two values of a wave
================
*/
void draw_video_menu(void)
{
    pulsecol = sinf(pulse) * 64.0f + 180.0f;
    pulse = pulse + 0.2;

    RectPacketShaded(0, 80 << 4, 640 << 4, 640 << 4, 64000, 2, 2, 2, 2, 2, 2, 64, 64);

    switch (formula_status) {
    case 1:
        draw_object_text();

        if (pad_read.PADLleft) {
            if (current_object > 0) {
                current_object--;
            }
        }
        if (pad_read.PADLright) {
            if (current_object + 1 < sizeof(object_name) / sizeof(object_name[0])) {
                current_object++;
            }
        }

        if (paddata.ONPADRleft) {    // empties it
            switch (object_name[current_object].type) {
            case 1:
                if (video_track[current_video_track].object_data[current_object]) {
                    memset(video_track[current_video_track].object_data[current_object], 0, sizeof(OBJECT_DATA));
                }
                break;
            case 2:
                if (video_track[current_video_track].light_data) {
                    memset(video_track[current_video_track].light_data, 0, sizeof(LIGHTS_DATA));
                }
                break;
            case 3:
                if (video_track[current_video_track].dve_data) {
                    memset(video_track[current_video_track].dve_data, 0, sizeof(DVE_DATA));
                }
                break;
            case 4:
                if (video_track[current_video_track].camera_data) {
                    memset(video_track[current_video_track].camera_data, 0, sizeof(CAMERA_DATA));
                }
                break;
            }
        }

        if (paddata.ONPADRdown) {
            formula_status = 2;

            switch (object_name[current_object].type) {
            case 1:
                if (!video_track[current_video_track].object_data[current_object]) {
                    RIFF *video_riff;

                    video_track[current_video_track].object_data[current_object] = render_new_object();

                    video_riff = add_to_video_palette(0, 1, "Test Video Object", 4);
                    if (!video_riff) {
                        return;
                    }
                    video_riff->data = video_track[current_video_track].object_data[current_object];
                    paste_video_riff(wave_track, current_object, current_video_track, video_riff);
                }
                break;
            case 2:
                if (!video_track[current_video_track].light_data) {
                    RIFF *video_riff;

                    video_track[current_video_track].light_data = render_new_lights();

                    video_riff = add_to_video_palette(0, 1, "Test Video Light", 5);
                    if (!video_riff) {
                        return;
                    }
                    video_riff->data = video_track[current_video_track].light_data;
                    paste_video_riff(particle_track, 0, current_video_track, video_riff);
                }
                break;
            case 3:
                if (!video_track[current_video_track].dve_data) {
                    RIFF *video_riff;

                    video_track[current_video_track].dve_data = render_new_dve();

                    video_riff = add_to_video_palette(0, 1, "Test Video DVE", 6);
                    if (!video_riff) {
                        return;
                    }
                    video_riff->data = video_track[current_video_track].dve_data;
                    paste_video_riff(deltamap_track, 0, current_video_track, video_riff);
                }
                break;
            case 4:
                if (!video_track[current_video_track].camera_data) {
                    RIFF *video_riff;

                    video_track[current_video_track].camera_data = render_new_camera();

                    video_riff = add_to_video_palette(0, 1, "Test Video Camera", 7);
                    if (!video_riff) {
                        return;
                    }
                    video_riff->data = video_track[current_video_track].camera_data;
                    paste_video_riff(palette_track, 0, current_video_track, video_riff);
                }
                break;
            }

            current_target_var = 0;
            current_source_var = 0;
            current_equ_nr = 0;
            current_equ_selection = 0;
            current_operand = 0;
            current_slider = 0;
        }
        break;
    case 2: {
        EQUATION *equation;
        TARGET_VARIABLES *target;
        int nr_vars;

        draw_object_text();
        draw_target_text(object_name[current_object].type);

        equation = GetEquation(current_video_track, current_object, current_target_var);
        target = GetTarget(object_name[current_object].type, current_target_var, &nr_vars);
        if (equation) {
            draw_equation(target, equation, 0, 216);
        }

        if (pad_read.PADLup) {
            if (current_target_var - 4 >= 0) {
                current_target_var -= 4;
            }
        }
        if (pad_read.PADLdown) {
            if (current_target_var + 4 < nr_vars) {
                current_target_var += 4;
            }
        }
        if (pad_read.PADLleft) {
            if (current_target_var > 0) {
                current_target_var--;
            }
        }
        if (pad_read.PADLright) {
            if (current_target_var + 1 < nr_vars) {
                current_target_var++;
            }
        }

        if (paddata.ONPADRdown) {
            GetEquation(current_video_track, current_object, current_target_var)->DestVarNr = current_target_var;
            formula_status = 3;
        }
        if (paddata.ONPADRup) {
            formula_status = 1;
        }
        break;
    }
    case 3: {
        EQUATION *equation;
        TARGET_VARIABLES *target;
        int nr_vars;

        equation = GetEquation(current_video_track, current_object, current_target_var);
        target = GetTarget(object_name[current_object].type, current_target_var, &nr_vars);
        if (equation) {
            draw_equation(target, equation, 0, 216);
        }

        if (pad_read.PADLleft) {
            if (current_equ_selection >= 0) {
                current_equ_selection--;
            }
        }
        if (pad_read.PADLright) {
            if (current_equ_selection + 1 < 11) {
                current_equ_selection++;
            }
        }

        if (paddata.ONPADRdown) {
            if (current_equ_selection == -1) {
                formula_status = 2;
            } else if ((current_equ_selection & 1) == 0) {
                current_equ_nr = current_equ_selection / 2;
                formula_status = 4;
                current_source_var = equation->equ[current_equ_nr].SourceVarNr;
            } else {
                current_equ_nr = (current_equ_selection - 1) / 2;
                formula_status = 5;
                current_operand = equation->operand[current_equ_nr];
            }
        }
        if (paddata.ONPADRup) {
            formula_status = 2;
        }
        break;
    }
    case 4: {
        EQUATION *equation;
        TARGET_VARIABLES *target;
        int nr_vars;

        equation = GetEquation(current_video_track, current_object, current_target_var);
        target = GetTarget(object_name[current_object].type, current_target_var, &nr_vars);
        draw_object_text();
        draw_source_text();

        if (equation) {
            draw_equation(target, equation, 0, 216);
        }
        if (paddata.ONPADRup) {
            formula_status = 2;
        }

        if (pad_read.PADLup) {
            if (current_source_var - 4 >= 0) {
                current_source_var -= 4;
            }
        }
        if (pad_read.PADLdown) {
            if (current_source_var + 4 < sizeof(source_var) / sizeof(source_var[0])) {
                current_source_var += 4;
            }
        }
        if (pad_read.PADLleft) {
            if (current_source_var > 0) {
                current_source_var--;
            }
        }
        if (pad_read.PADLright) {
            if (current_source_var + 1 < sizeof(source_var) / sizeof(source_var[0])) {
                current_source_var++;
            }
        }

        if (paddata.ONPADRdown) {
            equation->equ[current_equ_nr].SourceVarNr = current_source_var;
            formula_status = 3;

            if (source_var[current_source_var].type == 4) {
                formula_status = 6;
            }
            if (source_var[current_source_var].type == 1) {
                formula_status = 7;
            }
        }
        if (paddata.ONPADRup) {
            formula_status = 3;
        }
        break;
    }
    case 5: {
        EQUATION *equation;
        TARGET_VARIABLES *target;
        int nr_vars;

        equation = GetEquation(current_video_track, current_object, current_target_var);
        target = GetTarget(object_name[current_object].type, current_target_var, &nr_vars);
        draw_operands();

        if (equation) {
            draw_equation(target, equation, 0, 216);
        }

        if (pad_read.PADLleft) {
            if (current_operand > 0) {
                current_operand--;
            }
        }
        if (pad_read.PADLright) {
            if (current_operand + 1 < sizeof(operand_types) / sizeof(operand_types[0])) {
                current_operand++;
            }
        }

        if (paddata.ONPADRdown) {
            equation->operand[current_equ_nr] = current_operand;
            formula_status = 3;
        }
        if (paddata.ONPADRup) {
            formula_status = 3;
        }
        break;
    }
    case 6: {
        EQUATION *equation;
        TARGET_VARIABLES *target;
        int nr_vars;
        float step;
        float tmin;
        float tmax;

        equation = GetEquation(current_video_track, current_object, current_target_var);
        target = GetTarget(object_name[current_object].type, current_target_var, &nr_vars);

        if (equation) {
            draw_equation(target, equation, 0, 216);
        }

        tmin = target->min;
        tmax = target->max;

        if (target->type == 1) {
            step = 1.0f;
        } else {
            step = (tmax - tmin) / 10000.0f;
        }

        draw_slider("VALUE", 200, 136, tmin, tmax, step, &equation->equ[current_equ_nr].value1, 1);

        equation->equ[current_equ_nr].value1 = tmin < equation->equ[current_equ_nr].value1
                ? equation->equ[current_equ_nr].value1 : tmin;
        equation->equ[current_equ_nr].value1 = equation->equ[current_equ_nr].value1 < tmax
                ? equation->equ[current_equ_nr].value1 : tmax;

        if (pad_read.PADLleft) {
            if (target->type == 1) {
                step = 1.0f;
            } else {
                step = (tmax - tmin) / 100000.0f * pad_read.PADLleft;
            }

            if (equation->equ[current_equ_nr].value1 > tmin) {
                equation->equ[current_equ_nr].value1 -= step;
                if (equation->equ[current_equ_nr].value1 < tmin) {
                    equation->equ[current_equ_nr].value1 = tmin;
                }
            }
        }
        if (pad_read.PADLright) {
            if (target->type == 1) {
                step = 1.0f;
            } else {
                step = (tmax - tmin) / 100000.0f * pad_read.PADLright;
            }

            if (equation->equ[current_equ_nr].value1 < tmax) {
                equation->equ[current_equ_nr].value1 += step;
            }
        }

        if (paddata.ONPADRdown) {
            formula_status = 3;
        }
        break;
    }
    case 7: {
        EQUATION *equation;
        TARGET_VARIABLES *target;
        int nr_vars;
        int pulse_on;
        float step;
        float *edit_value;
        float source_min;
        float source_max;

        step = 0.0f;
        edit_value = NULL;

        source_min = 0.0f;
        source_max = 0.0f;
        equation = GetEquation(current_video_track, current_object, current_target_var);
        target = GetTarget(object_name[current_object].type, current_target_var, &nr_vars);

        if (equation) {
            draw_equation(target, equation, 0, 216);
        }

        if (current_slider == 0) {
            edit_value = &equation->equ[current_equ_nr].value1;

            source_min = source_var[current_source_var].min1;
            source_max = source_var[current_source_var].max1;

            step = (source_max - source_min) / 100000.0f;

            pulse_on = 1;
        } else {
            pulse_on = 0;
        }
        draw_slider("FREQUENCY", 180, 120, source_var[current_source_var].min1, source_var[current_source_var].max1,
                step, &equation->equ[current_equ_nr].value1, pulse_on);

        if (current_slider == 1) {
            edit_value = &equation->equ[current_equ_nr].value2;
            source_min = target->min;
            source_max = target->max;

            step = (source_max - source_min) / 100000.0f;
            pulse_on = 1;
        } else {
            pulse_on = 0;
        }
        draw_slider("AMPLITUDE", 180, 144, source_var[current_source_var].min2, source_var[current_source_var].max2,
                step, &equation->equ[current_equ_nr].value2, pulse_on);

        if (*edit_value < source_min) {
            *edit_value = source_min;
        }
        if (*edit_value > source_max) {
            *edit_value = source_max;
        }

        if (pad_read.PADLleft) {
            if (*edit_value > source_min) {
                *edit_value -= step * pad_read.PADLleft;
                if (*edit_value < source_min) {
                    *edit_value = source_min;
                }
            }
        }
        if (pad_read.PADLright) {
            if (*edit_value < source_max) {
                *edit_value += step * pad_read.PADLright;
                if (*edit_value > source_max) {
                    *edit_value = source_max;
                }
            }
        }

        if (paddata.ONPADLup) {
            if (current_slider > 0) {
                current_slider--;
            }
        }
        if (paddata.ONPADLdown) {
            if (current_slider < 1) {
                current_slider++;
            }
        }
        if (paddata.ONPADRdown) {
            formula_status = 3;
        }
        break;
    }
    }
}

/*
================
PopRect

Draws a part of a copy of the screen, at addr in video memory, into a rectangle. Positions are in 16ths of a pixel
================
*/
void PopRect(int addr, int x, int y, int w, int h, unsigned char r, unsigned char g, unsigned char b, int u0, int v0,
        int u1, int v1, int Zval)
{
    static int storeMode = 0;
    static int width = 10;
    static int height = 8;

    sceGifPkInit(&gif_pkt_spr, gif_base_spr);
    sceGifPkReset(&gif_pkt_spr);

    sceGifPkAddGsData(&gif_pkt_spr, 0x84EB000000008001L);
    sceGifPkAddGsData(&gif_pkt_spr, 1093931872);

    sceGifPkAddGsData(&gif_pkt_spr, 406);    // PRIM: a textured sprite with smoothed edges, not blended

    sceGifPkAddGsData(&gif_pkt_spr, addr | (10L << 14) | ((long) storeMode << 20) | ((long) width << 26)
            | ((long) height << 30) | 0x400000000L | 0x2000000000000000L);

    sceGifPkAddGsData(&gif_pkt_spr, u0 | ((long) v0 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | (127L << 24) | (0x3F800000L << 32));
    sceGifPkAddGsData(&gif_pkt_spr, (x + 27648) | ((long) (y + 30720) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkAddGsData(&gif_pkt_spr, u1 | ((long) v1 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | (127L << 24) | (0x3F800000L << 32));
    sceGifPkAddGsData(&gif_pkt_spr, (x + w + 27648) | ((long) (y + h + 30720) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkTerminate(&gif_pkt_spr);

    sceGsSyncPath(0, 0);
    FlushCache(0);
    sceDmaSendN(dmaGIF, (void *) ((int) gif_pkt_spr.pBase & 0x0FFFFFFF), sceGifPkSize(&gif_pkt_spr));
}

/*
================
FeedBackRect

Draws a part of a copy of the screen into any quadrangle, blended: a0 and a1 are how much of it stays in its two
triangles
================
*/
void FeedBackRect(int addr, int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3, unsigned char r,
        unsigned char g, unsigned char b, int u0, int v0, int u1, int v1, int Zval, int a0, int a1)
{
    static int storeMode = 0;
    static int width = 10;
    static int height = 8;

    sceGifPkInit(&gif_pkt_spr, gif_base_spr);
    sceGifPkReset(&gif_pkt_spr);

    sceGifPkAddGsData(&gif_pkt_spr, 0xC4E9800000008002L);
    sceGifPkAddGsData(&gif_pkt_spr, 0xE41341341360L);

    sceGifPkAddGsData(&gif_pkt_spr, 339);    // PRIM: a textured, blended triangle

    sceGifPkAddGsData(&gif_pkt_spr, addr | (10L << 14) | ((long) storeMode << 20) | ((long) width << 26)
            | ((long) height << 30) | 0x400000000L | 0x2000000000000000L);

    sceGifPkAddGsData(&gif_pkt_spr, u0 | ((long) v0 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | ((long) a0 << 24) | (0x3F800000L << 32));
    sceGifPkAddGsData(&gif_pkt_spr, (x0 + 27648) | ((long) (y0 + 30720) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkAddGsData(&gif_pkt_spr, u1 | ((long) v0 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | ((long) a0 << 24) | (0x3F800000L << 32));
    sceGifPkAddGsData(&gif_pkt_spr, (x1 + 27648) | ((long) (y1 + 30720) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkAddGsData(&gif_pkt_spr, u0 | ((long) v1 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | ((long) a0 << 24) | (0x3F800000L << 32));
    sceGifPkAddGsData(&gif_pkt_spr, (x2 + 27648) | ((long) (y2 + 30720) << 16) | ((long) (Zval << 4) << 32));
    sceGifPkAddGsData(&gif_pkt_spr, 0x0B0110C5);

    sceGifPkAddGsData(&gif_pkt_spr, 339);

    sceGifPkAddGsData(&gif_pkt_spr, addr | (10L << 14) | ((long) storeMode << 20) | ((long) width << 26)
            | ((long) height << 30) | 0x400000000L | 0x2000000000000000L);

    sceGifPkAddGsData(&gif_pkt_spr, u1 | ((long) v0 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | ((long) a1 << 24) | (0x3F800000L << 32));
    sceGifPkAddGsData(&gif_pkt_spr, (x1 + 27648) | ((long) (y1 + 30720) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkAddGsData(&gif_pkt_spr, u1 | ((long) v1 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | ((long) a1 << 24) | (0x3F800000L << 32));
    sceGifPkAddGsData(&gif_pkt_spr, (x3 + 27648) | ((long) (y3 + 30720) << 16) | ((long) (Zval << 4) << 32));

    sceGifPkAddGsData(&gif_pkt_spr, u0 | ((long) v1 << 16));
    sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | ((long) a1 << 24) | (0x3F800000L << 32));
    sceGifPkAddGsData(&gif_pkt_spr, (x2 + 27648) | ((long) (y2 + 30720) << 16) | ((long) (Zval << 4) << 32));
    sceGifPkAddGsData(&gif_pkt_spr, 0x0B0110C5);

    sceGifPkTerminate(&gif_pkt_spr);

    sceGsSyncPath(0, 0);
    FlushCache(0);
    sceDmaSendN(dmaGIF, (void *) ((int) gif_pkt_spr.pBase & 0x0FFFFFFF), sceGifPkSize(&gif_pkt_spr));
}

/*
================
copy_screen

Copies 640 by 200 pixels from one place in video memory to another
================
*/
void copy_screen(int source_addr, int dest_addr)
{
    sceGifPkInit(&gif_pkt_spr, gif_base_spr);
    sceGifPkReset(&gif_pkt_spr);
    sceGifPkAddGsData(&gif_pkt_spr, 0x1000000000008005L);
    sceGifPkAddGsData(&gif_pkt_spr, 14);
    sceGifPkAddGsData(&gif_pkt_spr, source_addr | (10L << 16) | ((long) dest_addr << 32) | (10L << 48));
    sceGifPkAddGsData(&gif_pkt_spr, 0x50);    // BITBLTBUF; this and the next ones are the names in Sony's GS manual
    sceGifPkAddGsData(&gif_pkt_spr, 0);
    sceGifPkAddGsData(&gif_pkt_spr, 0x51);    // TRXPOS
    sceGifPkAddGsData(&gif_pkt_spr, 640 | (200L << 32));
    sceGifPkAddGsData(&gif_pkt_spr, 0x52);    // TRXREG
    sceGifPkAddGsData(&gif_pkt_spr, 2);
    sceGifPkAddGsData(&gif_pkt_spr, 0x53);    // TRXDIR
    sceGifPkAddGsData(&gif_pkt_spr, 0);
    sceGifPkAddGsData(&gif_pkt_spr, 0x3F);    // TEXFLUSH
    sceGifPkTerminate(&gif_pkt_spr);

    sceGsSyncPath(0, 0);
    FlushCache(0);
    sceDmaSendN(dmaGIF, (void *) ((int) gif_pkt_spr.pBase & 0x0FFFFFFF), sceGifPkSize(&gif_pkt_spr));
}

/*
================
PopArt

Fills the screen with pop_art_x by pop_art_y small copies of itself
================
*/
void PopArt(int pop_art_x, int pop_art_y)
{
    int x;
    int y;
    int dx;
    int dy;

    if (frame_cnt & 1) {
        copy_screen(2560, render_vram_alloc->saddr);
    } else {
        copy_screen(0, render_vram_alloc->saddr);
    }

    for (x = 0; x < pop_art_x; x++) {
        for (y = 0; y < pop_art_y; y++) {
            // w and h are our names: the debug info has no record of them, and ours has none either
            int w = 640 / pop_art_x;
            int h = 200 / pop_art_y;

            dx = x * w;
            dy = y * h;
            if (x == pop_art_x - 1) {
                w = 640 - dx;    // the last ones reach to the edge
            }
            if (y == pop_art_y - 1) {
                h = 200 - dy;
            }
            PopRect(render_vram_alloc->saddr, dx << 4, dy << 4, w << 4, h << 4, 128, 128, 128, 0, 0, 640 << 4, 200 << 4,
                    60000);
        }
    }
}

/*
================
FeedBack

Lets a turned and enlarged copy of the last picture shine through. With flag 1 it only takes the copy, with 0 it draws
it
================
*/
void FeedBack(int flag, float enlarge_x, float enlarge_y, int fade_amount, float rotation_speed)
{
    int i;
    float feed_x[4];
    float feed_y[4];
    float cx;
    float cy;
    float scalex;
    float scaley;
    sceVu0FMATRIX m;
    sceVu0FVECTOR feed[4];
    sceVu0FVECTOR feedrot;
    sceVu0FVECTOR outfeed;

    if (flag == 1) {
        copy_screen((frame_cnt & 1) ? 2560 : 0, render_vram_alloc->saddr);
    } else {
        cx = 320.0f;
        cy = 100.0f;
        scalex = 0.625f;
        scaley = 0.1953125f;

        feed[0][0] = -512.0f;
        feed[0][1] = -512.0f;
        feed[0][2] = 0.0f;

        feed[1][0] = 512.0f;
        feed[1][1] = -512.0f;
        feed[1][2] = 0.0f;

        feed[2][0] = -512.0f;
        feed[2][1] = 512.0f;
        feed[2][2] = 0.0f;

        feed[3][0] = 512.0f;
        feed[3][1] = 512.0f;
        feed[3][2] = 0.0f;

        feedrot[0] = 0.0f;
        feedrot[1] = 0.0f;
        feedrot[2] = rotation_speed;

        for (i = 0; i < 4; i++) {
            sceVu0UnitMatrix(m);
            sceVu0RotMatrix(m, m, feedrot);
            sceVu0ApplyMatrix(outfeed, m, feed[i]);

            feed_x[i] = outfeed[0] * scalex * enlarge_x + cx;
            feed_y[i] = outfeed[1] * scaley * enlarge_y + cy;
        }

        FeedBackRect(render_vram_alloc->saddr, feed_x[0] * 16.0f, feed_y[0] * 16.0f, feed_x[1] * 16.0f,
                feed_y[1] * 16.0f,
                feed_x[2] * 16.0f, feed_y[2] * 16.0f, feed_x[3] * 16.0f, feed_y[3] * 16.0f, 128, 128, 128, 0, 0,
                640 << 4,
                200 << 4, 60000, fade_amount, fade_amount);
    }
}

/*
================
Kalidescope

Fills the screen with the same slice of the picture eight times, each second one mirrored: triangles from the middle
to the edge
================
*/
void Kalidescope(void)
{
    static float spin = 0.0f;
    int px0;
    int py0;
    int px1;
    int py1;
    int px2;
    int py2;
    int ppx = 0;
    int ppy = 0;
    float x;
    int i;
    int px;
    int py;
    int vaddr;
    int w = 320;    // this and the next seven are not in the debug info, but the code has them as variables
    int h = 100;
    int sides = 8;
    int r = 128;
    int g = 128;
    int b = 128;
    int a = 127;
    int Zval = 60000;
    int u0 = 0;
    int v0 = 0;
    int u1 = 0;
    int v1 = 0;
    int u2 = 0;
    int v2 = 0;

    vaddr = (frame_cnt & 1) ? 2560 : 0;

    copy_screen(vaddr, render_vram_alloc->saddr);

    vaddr = render_vram_alloc->saddr;

    x = spin;
    for (i = 0; i <= sides; i++) {
        x = x + 6.284 / sides;

        px = sin(x) * w;
        py = cos(x) * h;

        px0 = w;
        py0 = h;

        // each corner is moved out to the edge of the screen
        px1 = px0 + px;
        py1 = py0 + py;
        if (px1 < px0) {
            px1 = 0;
        }
        if (px1 > px0) {
            px1 = 639;
        }
        if (py1 < py0) {
            py1 = 0;
        }
        if (py1 > py0) {
            py1 = 199;
        }

        px2 = px0 + ppx;
        py2 = py0 + ppy;
        if (px2 < px0) {
            px2 = 0;
        }
        if (px2 > px0) {
            px2 = 639;
        }
        if (py2 < py0) {
            py2 = 0;
        }
        if (py2 > py0) {
            py2 = 199;
        }

        if (i == 1) {
            u0 = px0 << 4;
            v0 = py0 << 4;
            u1 = px1 << 4;
            v1 = py1 << 4;
            u2 = px2 << 4;
            v2 = py2 << 4;
        } else if (i != 0) {
            DEBUG_ONLY();    // without it the compiler works out more of the corner in the middle than the original did
            sceGifPkInit(&gif_pkt_spr, gif_base_spr);
            sceGifPkReset(&gif_pkt_spr);
            sceGifPkAddGsData(&gif_pkt_spr, 0xC4E9800000008001L);
            sceGifPkAddGsData(&gif_pkt_spr, 0xE41341341360L);
            sceGifPkAddGsData(&gif_pkt_spr, 339);    // PRIM: a textured, blended triangle
            sceGifPkAddGsData(&gif_pkt_spr, vaddr | (10 << 14) | (10 << 26) | (10L << 30) | 0x400000000L
            | 0x2000000000000000L);

            sceGifPkAddGsData(&gif_pkt_spr, u0 | ((long) v0 << 16));
            sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | ((long) a << 24)
                    | (0x3F800000L << 32));
            sceGifPkAddGsData(&gif_pkt_spr, ((px0 << 4) + 27648) | ((long) ((py0 << 4) + 30720) << 16)
                    | ((long) (Zval << 4) << 32));

            if (i & 1) {
                sceGifPkAddGsData(&gif_pkt_spr, u1 | ((long) v1 << 16));
                sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | ((long) a << 24)
                        | (0x3F800000L << 32));
                sceGifPkAddGsData(&gif_pkt_spr, ((px1 << 4) + 27648) | ((long) ((py1 << 4) + 30720) << 16)
                        | ((long) (Zval << 4) << 32));

                sceGifPkAddGsData(&gif_pkt_spr, u2 | ((long) v2 << 16));
                sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | ((long) a << 24)
                        | (0x3F800000L << 32));
                sceGifPkAddGsData(&gif_pkt_spr, ((px2 << 4) + 27648) | ((long) ((py2 << 4) + 30720) << 16)
                        | ((long) (Zval << 4) << 32));
            } else {
                sceGifPkAddGsData(&gif_pkt_spr, u1 | ((long) v1 << 16));
                sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | ((long) a << 24)
                        | (0x3F800000L << 32));
                sceGifPkAddGsData(&gif_pkt_spr, ((px2 << 4) + 27648) | ((long) ((py2 << 4) + 30720) << 16)
                        | ((long) (Zval << 4) << 32));

                sceGifPkAddGsData(&gif_pkt_spr, u2 | ((long) v2 << 16));
                sceGifPkAddGsData(&gif_pkt_spr, r | ((long) g << 8) | ((long) b << 16) | ((long) a << 24)
                        | (0x3F800000L << 32));
                sceGifPkAddGsData(&gif_pkt_spr, ((px1 << 4) + 27648) | ((long) ((py1 << 4) + 30720) << 16)
                        | ((long) (Zval << 4) << 32));
            }

            sceGifPkAddGsData(&gif_pkt_spr, 0x0B0110C5);
            sceGsSyncPath(0, 0);
            FlushCache(0);
            sceDmaSendN(dmaGIF, (void *) ((int) gif_pkt_spr.pBase & 0x0FFFFFFF), sceGifPkSize(&gif_pkt_spr));
        }

        ppx = px;
        ppy = py;
    }
}

/*
================
render_init_frame

Starts a new picture
================
*/
void render_init_frame(void)
{
    int i;

    for (i = 0; i < 1; i++) {
        render_texture[i] = 0;
    }

    render_frame_count++;
}

/*
================
render_finish_frame

Sends off what is left of the picture, puts the effects over it, and then the menu or, with preview, the small
window with the picture
================
*/
void render_finish_frame(int preview)
{
    int i;
    int zval;
    char s[256];    // the debug info lists it; the code doesn't use it

    render_gif_finish(0);

    if (!dve_hidden) {
        if (dve_params.feed_back_on) {
            FeedBack(0, dve_params.feed_back_enlarge_x, dve_params.feed_back_enlarge_y,
                    dve_params.feed_back_fade_amount,
                    dve_params.feed_back_rotation_speed);
            FeedBack(1, dve_params.feed_back_enlarge_x, dve_params.feed_back_enlarge_y,
                    dve_params.feed_back_fade_amount,
                    dve_params.feed_back_rotation_speed);
        }

        if (dve_params.kalidescope_on) {
            Kalidescope();
        }

        if (dve_params.pop_art_on) {
            PopArt(dve_params.pop_art_x > 0 ? dve_params.pop_art_x : 1,
                    dve_params.pop_art_y > 0 ? dve_params.pop_art_y : 1);
        }
    }

    if (!render_disable_menu) {
        if (!preview) {
            if (video_menu) {
                draw_video_menu();
            }
        } else {
            copy_screen((frame_cnt & 1) ? 2560 : 0, render_vram_alloc->saddr);
            wipeScreen();
            zval = 1;
            if (currSkin == 5 && gamemode != jam_loop) {
                zval = 597;
            }
            if (render_jam.render_jam_on == 0) {
                SetScissor(main_positions.videopreview.x, main_positions.videopreview.y,
                        main_positions.videopreview.x + main_positions.videopreview.w,
                        main_positions.videopreview.y + main_positions.videopreview.h);
            }
            PopRect(render_vram_alloc->saddr, preview_window.x, preview_window.y, preview_window.w, preview_window.h,
                    128,
                    128, 128, 0, 0, 640 << 4, 200 << 4, zval);
        }
    }

    for (i = 0; i < 1; i++) {
        TimFreeVRAM(&texture_file[render_texture[i]].timinfo);
    }
}

/*
================
render_scale

Multiplies a matrix by a scale
================
*/
void render_scale(float (*m)[4], float (*m2)[4], float *f)
{
    sceVu0FMATRIX t;

    sceVu0UnitMatrix(t);
    t[0][0] = f[0];
    t[1][1] = f[1];
    t[2][2] = f[2];
    t[3][3] = f[3];
    sceVu0MulMatrix(m, t, m2);
}

/*
================
world_matrix

Works out an object's matrices for the light and the screen. Its flags say in which order it is scaled, turned and moved
================
*/
void world_matrix(OBJECT_ACTION *obj_action)
{
    sceVu0FMATRIX work;
    sceVu0FMATRIX local_world;
    sceVu0FMATRIX world_view;

    sceVu0UnitMatrix(work);
    sceVu0UnitMatrix(local_world);

    if (obj_action->rotate_flag == 1) {
        if (obj_action->scale_flag == 0) {
            render_scale(local_world, work, obj_action->obj_scale);
            sceVu0TransMatrix(local_world, local_world, obj_action->obj_translation);
            sceVu0RotMatrix(local_world, local_world, obj_action->obj_rotate);
        } else {
            sceVu0TransMatrix(local_world, work, obj_action->obj_translation);
            sceVu0RotMatrix(local_world, local_world, obj_action->obj_rotate);
            render_scale(local_world, local_world, obj_action->obj_scale);
        }
    } else {
        if (obj_action->scale_flag == 0) {
            render_scale(local_world, work, obj_action->obj_scale);
            sceVu0RotMatrix(local_world, local_world, obj_action->obj_rotate);
            sceVu0TransMatrix(local_world, local_world, obj_action->obj_translation);
        } else {
            sceVu0RotMatrix(local_world, work, obj_action->obj_rotate);
            sceVu0TransMatrix(local_world, local_world, obj_action->obj_translation);
            render_scale(local_world, local_world, obj_action->obj_scale);
        }
    }

    sceVu0NormalLightMatrix(scratch_params->render_normal_light, scratch_params->global_light.light_dir[0],
            scratch_params->global_light.light_dir[1], scratch_params->global_light.light_dir[2]);
    sceVu0LightColorMatrix(scratch_params->render_light_color, scratch_params->global_light.light_col[0],
            scratch_params->global_light.light_col[1], scratch_params->global_light.light_col[2],
            scratch_params->global_light.ambient);

    sceVu0MulMatrix(scratch_params->render_local_light, scratch_params->render_normal_light, local_world);

    CalcCameraMatrix(&scratch_params->render_camera);
    memcpy(world_view, scratch_params->render_camera.matrix, sizeof(world_view));
    sceVu0MulMatrix(work, world_view, local_world);
    sceVu0MulMatrix(scratch_params->render_local_screen, scratch_params->render_view_screen, work);
}

/*
================
init_calc_vid_min_max

Starts a new measurement of the space that the objects take up
================
*/
void init_calc_vid_min_max(void)
{
    memset(&vid_min_max, 0, sizeof(vid_min_max));
}

/*
================
calc_vid_min_max

Takes the current triangle into that measurement
================
*/
void calc_vid_min_max(void)
{
    vid_min_max.maxX = scratch_params->x0 < vid_min_max.maxX ? vid_min_max.maxX : scratch_params->x0;
    vid_min_max.maxX = scratch_params->x1 < vid_min_max.maxX ? vid_min_max.maxX : scratch_params->x1;
    vid_min_max.maxX = scratch_params->x2 < vid_min_max.maxX ? vid_min_max.maxX : scratch_params->x2;

    vid_min_max.minX = vid_min_max.minX < scratch_params->x0 ? vid_min_max.minX : scratch_params->x0;
    vid_min_max.minX = vid_min_max.minX < scratch_params->x1 ? vid_min_max.minX : scratch_params->x1;
    vid_min_max.minX = vid_min_max.minX < scratch_params->x2 ? vid_min_max.minX : scratch_params->x2;

    vid_min_max.maxY = scratch_params->y0 < vid_min_max.maxY ? vid_min_max.maxY : scratch_params->y0;
    vid_min_max.maxY = scratch_params->y1 < vid_min_max.maxY ? vid_min_max.maxY : scratch_params->y1;
    vid_min_max.maxY = scratch_params->y2 < vid_min_max.maxY ? vid_min_max.maxY : scratch_params->y2;

    vid_min_max.minY = vid_min_max.minY < scratch_params->y0 ? vid_min_max.minY : scratch_params->y0;
    vid_min_max.minY = vid_min_max.minY < scratch_params->y1 ? vid_min_max.minY : scratch_params->y1;
    vid_min_max.minY = vid_min_max.minY < scratch_params->y2 ? vid_min_max.minY : scratch_params->y2;

    vid_min_max.maxZ = scratch_params->z0 < vid_min_max.maxZ ? vid_min_max.maxZ : scratch_params->z0;
    vid_min_max.maxZ = scratch_params->z1 < vid_min_max.maxZ ? vid_min_max.maxZ : scratch_params->z1;
    vid_min_max.maxZ = scratch_params->z2 < vid_min_max.maxZ ? vid_min_max.maxZ : scratch_params->z2;

    vid_min_max.minZ = vid_min_max.minZ < scratch_params->z0 ? vid_min_max.minZ : scratch_params->z0;
    vid_min_max.minZ = vid_min_max.minZ < scratch_params->z1 ? vid_min_max.minZ : scratch_params->z1;
    vid_min_max.minZ = vid_min_max.minZ < scratch_params->z2 ? vid_min_max.minZ : scratch_params->z2;
}

/*
================
render_allocate_texture

Puts a texture into video memory, in place of the last one, unless it is there already
================
*/
void render_allocate_texture(int texture_nr)
{
    int i;

    for (i = 0; i < 1; i++) {
        if (render_texture[i] == texture_nr) {
            return;
        }
    }

    if (render_texture[render_current_texture]) {
        TimFreeVRAM(&texture_file[render_texture[render_current_texture]].timinfo);
    }

    if (texture_file[texture_nr].timinfo.vram_saddr) {
        printf("tim already allocated\n");
    }
    TimSendToVRAM(&texture_file[texture_nr].timinfo);
    if (!texture_file[texture_nr].timinfo.vram_saddr) {
        printf("FAILED TO ALLOCATE TEXTURE\n");
    }
    render_texture[render_current_texture] = texture_nr;
    render_current_texture++;
    if (render_current_texture == 1) {
        render_current_texture = 0;
    }
}

/*
================
render_object

Draws an object: for each triangle its three corners' colours in the light, then the triangle filled, with a texture,
as spokes to the middle or as an outline
================
*/
void render_object(OBJECT_HEADER *obj_header, OBJECT_ACTION *obj_action)
{
    int bd;
    int f;
    int v;
    OBJECT_BD *obj_bd;
    OBJECT_FACE *obj_face;
    sceVu0FVECTOR *vt;

    if (!obj_header) {
        return;
    }

    memcpy32(&scratch_params->obj_action, obj_action, sizeof(OBJECT_ACTION));

    if (scratch_params->obj_action.spine_flag || scratch_params->obj_action.filled_flag
            || scratch_params->obj_action.wire_frame_flag || scratch_params->obj_action.texture_nr) {
        scratch_params->alpha = obj_action->alpha_level;

        world_matrix(&scratch_params->obj_action);

        if (scratch_params->obj_action.texture_nr) {
            render_allocate_texture(obj_action->texture_nr);
            RenderSetTexture(&texture_file[obj_action->texture_nr].timinfo);
        }

        TextureFlush();

        obj_bd = obj_header->object_bd;
        for (bd = 0; bd < obj_header->nr_object_bds; bd++) {
            sceVu0FVECTOR zero = { 0.0f, 0.0f, 0.0f, 1.0f };
            int nr;    // our name: the debug info has no record of it, and ours has none either

            // the middle of the object is number 0, its corners follow
            nr = 0;
            vt = (sceVu0FVECTOR *) obj_bd->vert;
            sceVu0RotTransPers(obj_transform[nr].screen, scratch_params->render_local_screen, zero, 1);
            nr++;

            for (v = 0; v < obj_bd->nr_vertex; v++, vt++) {
                sceVu0RotTransPers(obj_transform[nr].screen, scratch_params->render_local_screen, *vt, 1);
                nr++;
            }

            obj_face = obj_bd->face;
            for (f = 0; f < obj_bd->nr_faces; f++) {
                total_prims++;

                scratch_params->vcol[0] = obj_face->rc[0];
                scratch_params->vcol[1] = obj_face->gc[0];
                scratch_params->vcol[2] = obj_face->bc[0];
                scratch_params->vcol[3] = 1.0f;
                sceVu0NormalColorVector(scratch_params->polycol[0], scratch_params->render_local_light,
                        scratch_params->render_light_color, obj_face->normal, scratch_params->vcol);
                scratch_params->polycol[0][0] = scratch_params->polycol[0][0] * scratch_params->global_light.ambient[0];
                scratch_params->polycol[0][1] = scratch_params->polycol[0][1] * scratch_params->global_light.ambient[1];
                scratch_params->polycol[0][2] = scratch_params->polycol[0][2] * scratch_params->global_light.ambient[2];
                scratch_params->polycol[0][0] = MIN(scratch_params->polycol[0][0], 255);
                scratch_params->polycol[0][1] = MIN(scratch_params->polycol[0][1], 255);
                scratch_params->polycol[0][2] = MIN(scratch_params->polycol[0][2], 255);

                scratch_params->vcol[0] = obj_face->rc[1];
                scratch_params->vcol[1] = obj_face->gc[1];
                scratch_params->vcol[2] = obj_face->bc[1];
                scratch_params->vcol[3] = 1.0f;
                sceVu0NormalColorVector(scratch_params->polycol[1], scratch_params->render_local_light,
                        scratch_params->render_light_color, obj_face->normal, scratch_params->vcol);
                scratch_params->polycol[1][0] = scratch_params->polycol[1][0] * scratch_params->global_light.ambient[0];
                scratch_params->polycol[1][1] = scratch_params->polycol[1][1] * scratch_params->global_light.ambient[1];
                scratch_params->polycol[1][2] = scratch_params->polycol[1][2] * scratch_params->global_light.ambient[2];
                scratch_params->polycol[1][0] = MIN(scratch_params->polycol[1][0], 255);
                scratch_params->polycol[1][1] = MIN(scratch_params->polycol[1][1], 255);
                scratch_params->polycol[1][2] = MIN(scratch_params->polycol[1][2], 255);

                scratch_params->vcol[0] = obj_face->rc[2];
                scratch_params->vcol[1] = obj_face->gc[2];
                scratch_params->vcol[2] = obj_face->bc[2];
                scratch_params->vcol[3] = 1.0f;
                sceVu0NormalColorVector(scratch_params->polycol[2], scratch_params->render_local_light,
                        scratch_params->render_light_color, obj_face->normal, scratch_params->vcol);
                scratch_params->polycol[2][0] = scratch_params->polycol[2][0] * scratch_params->global_light.ambient[0];
                scratch_params->polycol[2][1] = scratch_params->polycol[2][1] * scratch_params->global_light.ambient[1];
                scratch_params->polycol[2][2] = scratch_params->polycol[2][2] * scratch_params->global_light.ambient[2];
                scratch_params->polycol[2][0] = MIN(scratch_params->polycol[2][0], 255);
                scratch_params->polycol[2][1] = MIN(scratch_params->polycol[2][1], 255);
                scratch_params->polycol[2][2] = MIN(scratch_params->polycol[2][2], 255);

                if (scratch_params->obj_action.negative_flag) {
                    scratch_params->polycol[0][0] = 255 - scratch_params->polycol[0][0];
                    scratch_params->polycol[0][1] = 255 - scratch_params->polycol[0][1];
                    scratch_params->polycol[0][2] = 255 - scratch_params->polycol[0][2];
                    scratch_params->polycol[1][0] = 255 - scratch_params->polycol[1][0];
                    scratch_params->polycol[1][1] = 255 - scratch_params->polycol[1][1];
                    scratch_params->polycol[1][2] = 255 - scratch_params->polycol[1][2];
                    scratch_params->polycol[2][0] = 255 - scratch_params->polycol[2][0];
                    scratch_params->polycol[2][1] = 255 - scratch_params->polycol[2][1];
                    scratch_params->polycol[2][2] = 255 - scratch_params->polycol[2][2];
                }

                if (scratch_params->obj_action.filled_flag == 1 && scratch_params->obj_action.texture_nr == 0) {
                    scratch_params->a = obj_face->a;
                    scratch_params->b = obj_face->b;
                    scratch_params->c = obj_face->c;

                    G3Packet();
                }

                if (scratch_params->obj_action.texture_nr) {
                    scratch_params->a = obj_face->a;
                    scratch_params->b = obj_face->b;
                    scratch_params->c = obj_face->c;

                    scratch_params->s0 = obj_face->u[0] * obj_action->texture_tile_nr;
                    scratch_params->t0 = obj_face->v[0] * obj_action->texture_tile_nr;
                    scratch_params->s1 = obj_face->u[1] * obj_action->texture_tile_nr;
                    scratch_params->t1 = obj_face->v[1] * obj_action->texture_tile_nr;
                    scratch_params->s2 = obj_face->u[2] * obj_action->texture_tile_nr;
                    scratch_params->t2 = obj_face->v[2] * obj_action->texture_tile_nr;

                    GT3Packet();
                }

                if (scratch_params->obj_action.spine_flag) {
                    scratch_params->a = obj_face->a;
                    scratch_params->b = 0;
                    GLine();
                    scratch_params->a = obj_face->b;
                    scratch_params->b = 0;
                    GLine();
                    scratch_params->a = obj_face->c;
                    scratch_params->b = 0;
                    GLine();
                }

                if (scratch_params->obj_action.wire_frame_flag) {
                    scratch_params->a = obj_face->a;
                    scratch_params->b = obj_face->b;
                    scratch_params->c = obj_face->c;
                    G3Line3();
                }
                obj_face++;
            }
            obj_bd++;
        }

        TextureFlush();
        render_gif_finish(0);
    }
}

/*
================
render_check_rot

Brings an angle back into the range from -180 to 180 degrees
================
*/
float render_check_rot(float r)
{
    if (r < -3.1415927f) {
        r += 6.2831855f;
    }
    if (r > 3.1415927f) {
        r -= 6.2831855f;
    }
    return r;
}

/*
================
render_get_source_wave

Returns the value of a wave (source variables 1 to 25) at a frame
================
*/
float render_get_source_wave(int source_nr, int frame_count, float freq, float amp)
{
    float result;

    result = 0.0f;
    switch (source_nr) {
    case 1:
        result = getsine(freq * frame_count) * amp;
        break;
    case 2:
        result = gethalfsine(freq * frame_count) * amp;
        break;
    case 3:
        result = getcos(freq * frame_count) * amp;
        break;
    case 4:
        result = gethalfcos(freq * frame_count) * amp;
        break;
    case 5:
        result = gettri(freq * frame_count) * amp;
        break;
    case 6:
        result = gethalftri(freq * frame_count) * amp;
        break;
    case 7:
        result = getcotri(freq * frame_count) * amp;
        break;
    case 8:
        result = gethalfcotri(freq * frame_count) * amp;
        break;
    case 9:
        result = getramp(freq * frame_count) * amp;
        break;
    case 10:
        result = gethalframp(freq * frame_count) * amp;
        break;
    case 11:
        result = getcoramp(freq * frame_count) * amp;
        break;
    case 12:
        result = gethalfcoramp(freq * frame_count) * amp;
        break;
    case 13:
        result = getsquare(freq * frame_count) * amp;
        break;
    case 14:
        result = gethalfsquare(freq * frame_count) * amp;
        break;
    case 15:
        result = getcosquare(freq * frame_count) * amp;
        break;
    case 16:
        result = gethalfcosquare(freq * frame_count) * amp;
        break;
    case 17:
        result = getpulse25(freq * frame_count) * amp;
        break;
    case 18:
        result = gethalfpulse25(freq * frame_count) * amp;
        break;
    case 19:
        result = getcopulse25(freq * frame_count) * amp;
        break;
    case 20:
        result = gethalfcopulse25(freq * frame_count) * amp;
        break;
    case 21:
        result = getpulse75(freq * frame_count) * amp;
        break;
    case 22:
        result = gethalfpulse75(freq * frame_count) * amp;
        break;
    case 23:
        result = getcopulse75(freq * frame_count) * amp;
        break;
    case 24:
        result = gethalfcopulse75(freq * frame_count) * amp;
        break;
    case 25:
        result = getnoise(freq * frame_count) * amp;
        break;
    }
    return result;
}

/*
================
GetSpuVariables

Finds out what the song is playing now: for each kind of sound whether one started since the last picture, and how loud
and high they are together; and the beat
================
*/
void GetSpuVariables(void)
{
    int core;
    int ch;
    int ss_type;
    char sample_on;
    float volL;
    float volR;
    float pitch;

    memset(&SpuVariables, 0, sizeof(SpuVariables));
    for (core = 0; core < 2; core++) {
        for (ch = 0; ch < 24; ch++) {
            sample_on = 0;

            volL = ss_hard_channel[core][ch].volL;
            volR = ss_hard_channel[core][ch].volR;
            pitch = ss_hard_channel[core][ch].pitch;

            if (ss_hard_channel[core][ch].sample_nr
                    && ss_hard_channel[core][ch].trigger_frame != hard_old_frame_count[core][ch]) {
                if (volL + volR > 10.0f) {
                    hard_old_frame_count[core][ch] = ss_hard_channel[core][ch].trigger_frame;
                    sample_on = 1;
                }
            }

            ss_type = instrument[ss_hard_channel[core][ch].sample_nr].ss_type;
            switch (ss_type) {
            case 1:
                SpuVariables.kickdrum_started |= sample_on;
                SpuVariables.kickdrum_volume += (volL + volR) / 2.0f / 4096.0f;
                SpuVariables.kickdrum_pitch += pitch / 16383.0f;

                SpuVariables.rhythm_started |= sample_on;
                SpuVariables.rhythm_sample_volume += (volL + volR) / 2.0f / 4096.0f;
                SpuVariables.rhythm_sample_pitch += pitch / 16383.0f;
                break;
            case 2:
                SpuVariables.hihat_started |= sample_on;
                SpuVariables.hihat_volume += (volL + volR) / 2.0f / 4096.0f;
                SpuVariables.hi_hat_pitch += pitch / 16383.0f;

                SpuVariables.rhythm_started |= sample_on;
                SpuVariables.rhythm_sample_volume += (volL + volR) / 2.0f / 4096.0f;
                SpuVariables.rhythm_sample_pitch += pitch / 16383.0f;
                break;
            case 3:
                SpuVariables.snare_started |= sample_on;
                SpuVariables.snare_volume += (volL + volR) / 2.0f / 4096.0f;
                SpuVariables.snare_pitch += pitch / 16383.0f;

                SpuVariables.rhythm_started |= sample_on;
                SpuVariables.rhythm_sample_volume += (volL + volR) / 2.0f / 4096.0f;
                SpuVariables.rhythm_sample_pitch += pitch / 16383.0f;
                break;
            case 4:
                SpuVariables.cymbal_started |= sample_on;
                SpuVariables.cymbal_volume += (volL + volR) / 2.0f / 4096.0f;
                SpuVariables.cymbal_pitch += pitch / 16383.0f;

                SpuVariables.rhythm_started |= sample_on;
                SpuVariables.rhythm_sample_volume += (volL + volR) / 2.0f / 4096.0f;
                SpuVariables.rhythm_sample_pitch += pitch / 16383.0f;
                break;
            case 5:
                SpuVariables.rhythm_started |= sample_on;
                SpuVariables.rhythm_sample_volume += (volL + volR) / 2.0f / 4096.0f;
                SpuVariables.rhythm_sample_pitch += pitch / 16383.0f;
                break;
            case 6:
                SpuVariables.bass_started |= sample_on;
                SpuVariables.bass_sample_volume += (volL + volR) / 2.0f / 4096.0f;
                SpuVariables.bass_sample_pitch += pitch / 16383.0f;
                break;
            case 7:
                SpuVariables.melody_started |= sample_on;
                SpuVariables.melody_sample_volume += (volL + volR) / 2.0f / 4096.0f;
                SpuVariables.melody_sample_pitch += pitch / 16383.0f;
                break;
            case 8:
                SpuVariables.vocal_started |= sample_on;
                SpuVariables.vocal_sample_volume += (volL + volR) / 2.0f / 4096.0f;
                SpuVariables.vocal_sample_pitch += pitch / 16383.0f;
                break;
            }
        }
    }

    switch (ss_vb_update.pulse_beat) {
    case 0:
        SpuVariables.time_beat = 1;
        break;
    case 1:
        SpuVariables.time_beat = 0;
        break;
    case 2:
        SpuVariables.time_beat = 1;
        break;
    case 3:
        SpuVariables.time_beat = 0;
        break;
    }

    SpuVariables.time_bar = ss_vb_update.song_position & 1;
    switch (ss_vb_update.riff_position) {
    case 0:
        SpuVariables.time_4th = 1;
        break;
    case 4:
        SpuVariables.time_4th = 0;
        break;
    case 8:
        SpuVariables.time_4th = 1;
        break;
    case 12:
        SpuVariables.time_4th = 0;
        break;
    }

    SpuVariables.time_16th = ss_vb_update.riff_position & 1;
}

/*
================
render_get_source_spu

Returns what the song is playing now, as source variables 26 to 53
================
*/
float render_get_source_spu(int source_var_nr)
{
    switch (source_var_nr) {
    case 26:
        return SpuVariables.kickdrum_started;
    case 27:
        return SpuVariables.hihat_started;
    case 28:
        return SpuVariables.snare_started;
    case 29:
        return SpuVariables.cymbal_started;
    case 30:
        return SpuVariables.rhythm_started;
    case 31:
        return SpuVariables.melody_started;
    case 32:
        return SpuVariables.vocal_started;
    case 33:
        return SpuVariables.bass_started;
    case 34:
        return SpuVariables.time_beat;
    case 35:
        return SpuVariables.time_bar;
    case 36:
        return SpuVariables.time_4th;
    case 37:
        return SpuVariables.time_16th;
    case 38:
        return SpuVariables.kickdrum_volume;
    case 39:
        return SpuVariables.hihat_volume;
    case 40:
        return SpuVariables.snare_volume;
    case 41:
        return SpuVariables.cymbal_volume;
    case 42:
        return SpuVariables.vocal_sample_volume;
    case 43:
        return SpuVariables.melody_sample_volume;
    case 44:
        return SpuVariables.rhythm_sample_volume;
    case 45:
        return SpuVariables.bass_sample_volume;
    case 46:
        return SpuVariables.kickdrum_pitch;
    case 47:
        return SpuVariables.hi_hat_pitch;
    case 48:
        return SpuVariables.snare_pitch;
    case 49:
        return SpuVariables.cymbal_pitch;
    case 50:
        return SpuVariables.vocal_sample_pitch;
    case 51:
        return SpuVariables.melody_sample_pitch;
    case 52:
        return SpuVariables.rhythm_sample_pitch;
    case 53:
        return SpuVariables.bass_sample_pitch;
    }
    return 0.0f;
}

/*
================
render_update_object_target_var

Sets a variable of an object, within its range. The angles are added to
================
*/
void render_update_object_target_var(OBJECT_ACTION *object_action, int dest_var_nr, float value)
{
    value = value < object_target_var[dest_var_nr].min ? object_target_var[dest_var_nr].min : value;
    value = object_target_var[dest_var_nr].max < value ? object_target_var[dest_var_nr].max : value;

    switch (dest_var_nr) {
    case 0:
        break;
    case 1:
        object_action->object_nr = value;
        break;
    case 2:
        object_action->occurences = value;
        break;
    case 3:
        object_action->occurence_lag = value;
        break;
    case 4:
        object_action->wire_frame_flag = value;
        break;
    case 5:
        object_action->spine_flag = value;
        break;
    case 6:
        object_action->filled_flag = value;
        break;
    case 7:
        object_action->texture_nr = value;
        break;
    case 8:
        object_action->alpha_level = value;
        break;
    case 9:
        object_action->negative_flag = value;
        break;
    case 10:
        object_action->obj_rotate[0] += value;
        object_action->obj_rotate[0] = render_check_rot(object_action->obj_rotate[0]);
        break;
    case 11:
        object_action->obj_rotate[2] += value;
        object_action->obj_rotate[2] = render_check_rot(object_action->obj_rotate[2]);
        break;
    case 12:
        object_action->obj_rotate[1] += value;
        object_action->obj_rotate[1] = render_check_rot(object_action->obj_rotate[1]);
        break;
    case 13:
        object_action->obj_translation[0] = value;
        break;
    case 14:
        object_action->obj_translation[2] = value;
        break;
    case 15:
        object_action->obj_translation[1] = value;
        break;
    case 16:
        object_action->obj_scale[0] = value;
        break;
    case 17:
        object_action->obj_scale[2] = value;
        break;
    case 18:
        object_action->obj_scale[1] = value;
        break;
    case 19:
        object_action->texture_tile_nr = value;
        break;
    }
}

/*
================
render_update_camera_target_var

Sets a variable of the camera, within its range. 7 turns it to the middle, 8 moves it until all objects fit in
the picture
================
*/
void render_update_camera_target_var(CAMERA *cam, int dest_var_nr, float value)
{
    float screen_w;
    float screen_h;

    value = value < camera_target_var[dest_var_nr].min ? camera_target_var[dest_var_nr].min : value;
    value = camera_target_var[dest_var_nr].max < value ? camera_target_var[dest_var_nr].max : value;

    switch (dest_var_nr) {
    case 1:
        cam->target[0] = value;
        break;
    case 2:
        cam->target[2] = value;
        break;
    case 3:
        cam->target[1] = value;
        break;
    case 4:
        cam->position[0] = value;
        break;
    case 5:
        cam->position[2] = value;
        break;
    case 6:
        cam->position[1] = value;
        break;
    case 7:
        if (value != 0.0f) {
            cam->target[0] = 0.0f;
            cam->target[1] = 0.0f;
            cam->target[2] = 0.0f;
        }
        break;
    case 8:
        if (value != 0.0f) {
            screen_w = 640 << 4;
            screen_h = 200 << 4;

            cam->target[0] = 0.0f;
            cam->target[1] = 0.0f;
            cam->target[2] = 0.0f;
            cam->position[0] = 0.0f;
            cam->position[2] = 0.0f;

            if (vid_min_max.maxX > screen_w) {
                cam->position[1] -= 1.0f;
            } else {
                cam->position[1] += 1.0f;
            }
            if (vid_min_max.minX < 0.0f) {
                cam->position[1] -= 1.0f;
            } else {
                cam->position[1] += 1.0f;
            }
            if (vid_min_max.maxY > screen_h) {
                cam->position[1] -= 1.0f;
            } else {
                cam->position[1] += 1.0f;
            }
            if (vid_min_max.minY < 0.0f) {
                cam->position[1] -= 1.0f;
            } else {
                cam->position[1] += 1.0f;
            }
        }
        break;
    }
}

/*
================
render_update_light_target_var

Sets a variable of the lights, within its range.
BUG: 12, the height of the second light, sets that of the third one
================
*/
void render_update_light_target_var(GLOBAL_LIGHT *light, int dest_var_nr, float value)
{
    value = value < light_target_var[dest_var_nr].min ? light_target_var[dest_var_nr].min : value;
    value = light_target_var[dest_var_nr].max < value ? light_target_var[dest_var_nr].max : value;

    switch (dest_var_nr) {
    case 1:
        light->light_col[0][0] = value;
        break;
    case 2:
        light->light_col[0][2] = value;
        break;
    case 3:
        light->light_col[0][1] = value;
        break;
    case 4:
        light->light_dir[0][0] = value;
        break;
    case 5:
        light->light_dir[0][2] = value;
        break;
    case 6:
        light->light_dir[0][1] = value;
        break;
    case 7:
        light->light_col[1][0] = value;
        break;
    case 8:
        light->light_col[1][2] = value;
        break;
    case 9:
        light->light_col[1][1] = value;
        break;
    case 10:
        light->light_dir[1][0] = value;
        break;
    case 11:
        light->light_dir[1][2] = value;
        break;
    case 12:
        light->light_dir[2][1] = value;
        break;
    case 13:
        light->light_col[2][0] = value;
        break;
    case 14:
        light->light_col[2][2] = value;
        break;
    case 15:
        light->light_col[2][1] = value;
        break;
    case 16:
        light->light_dir[2][0] = value;
        break;
    case 17:
        light->light_dir[2][2] = value;
        break;
    case 18:
        light->light_dir[2][1] = value;
        break;
    case 19:
        light->ambient[0] = value;
        break;
    case 20:
        light->ambient[2] = value;
        break;
    case 21:
        light->ambient[1] = value;
        break;
    }
}

/*
================
render_update_dve_target_var

Sets a variable of the picture effects, within its range
================
*/
void render_update_dve_target_var(DVE_PARAMS *dve, int dest_var_nr, float value)
{
    value = value < dve_target_var[dest_var_nr].min ? dve_target_var[dest_var_nr].min : value;
    value = dve_target_var[dest_var_nr].max < value ? dve_target_var[dest_var_nr].max : value;

    switch (dest_var_nr) {
    case 1:
        dve->feed_back_on = value;
        break;
    case 2:
        dve->feed_back_enlarge_x = value;
        break;
    case 3:
        dve->feed_back_enlarge_y = value;
        break;
    case 4:
        dve->feed_back_fade_amount = value;
        break;
    case 5:
        dve->feed_back_rotation_speed = value;
        break;
    case 6:
        dve->kalidescope_on = value;
        break;
    case 7:
        dve->pop_art_on = value;
        break;
    case 8:
        dve->pop_art_x = value;
        break;
    case 9:
        dve->pop_art_y = value;
        break;
    case 10:
        dve->jester_vision = value;
        break;
    }
}

/*
================
render_evaluate_equation

Works out an equation for a frame: six values with five operands between them, from left to right
================
*/
float render_evaluate_equation(EQUATION *equation, int evaluate_frame_count)
{
    int l;
    float dest;
    float source[6];
    int source_type;
    int source_var_nr;
    float value1;
    float value2;
    int operand;

    for (l = 0; l < 6; l++) {
        source_var_nr = equation->equ[l].SourceVarNr;
        source_type = source_var[source_var_nr].type;
        value1 = equation->equ[l].value1;
        value2 = equation->equ[l].value2;

        switch (source_type) {
        case 0:
            source[l] = 0.0f;
            break;
        case 1:
            source[l] = render_get_source_wave(source_var_nr, evaluate_frame_count, value1, value2);
            break;
        case 2:
            source[l] = render_get_source_spu(source_var_nr);
            break;
        case 3:
            if (source_var_nr == 54) {
                source[l] = 1.0f;
            }
            if (source_var_nr == 55) {
                source[l] = 0.0f;
            }
            break;
        case 4:
            if (source_var_nr == 56) {
                source[l] = value1;
            }
            break;
        }
    }

    dest = source[0];
    for (l = 1; l < 6; l++) {
        operand = equation->operand[l - 1];
        switch (operand) {
        case 1:
            dest += source[l];
            break;
        case 2:
            dest -= source[l];
            break;
        case 3:
            dest *= source[l];
            break;
        case 4:
            if (source[l] > 0.0f) {
                dest /= source[l];
            }
            break;
        }
    }
    return dest;
}

/*
================
render_jam_init

Sets up the video for the jam mode: two objects, the picture effects and the lights
================
*/
void render_jam_init(void)
{
    render_jam.render_jam_on = 1;
    video_track[0].object_data[0] = render_new_object();
    video_track[0].object_data[1] = render_new_object();
    video_track[0].dve_data = render_new_dve();
    video_track[0].light_data = render_new_lights();
}

/*
================
render_check_for_object_jam_updates

In the jam mode, sets what the player chose for an object: 0 is the wallpaper, 1 the object itself
================
*/
void render_check_for_object_jam_updates(OBJECT_ACTION *obj, int object_nr)
{
    int target_var;
    int spu_var;

    if (object_nr == 0) {
        obj->object_nr = 1;
        obj->texture_nr = render_jam.wallpaper_nr % (sizeof(texture_file) / sizeof(texture_file[0]) - 1);
        obj->alpha_level = render_jam.wallpaper_alpha;

        obj->texture_tile_nr = 7;

        obj->obj_rotate[0] = obj->obj_rotate[0] + 0.0004;
        obj->obj_rotate[0] = render_check_rot(obj->obj_rotate[0]);
        obj->obj_rotate[1] = obj->obj_rotate[1] + 0.0003;
        obj->obj_rotate[1] = render_check_rot(obj->obj_rotate[1]);

        spu_var = render_jam.wallpaper_spu_var_used % 8;

        target_var = render_jam.wall_target_variable % 3 + 10;

        render_update_object_target_var(obj, target_var, render_get_source_spu(spu_var + 38));
    }

    if (object_nr == 1) {
        obj->alpha_level = render_jam.alpha_all_obj;
        target_var = render_jam.object_target_variable % 14 + 4;
        spu_var = render_jam.object_spu_var_used % 8;

        render_update_object_target_var(obj, target_var, render_get_source_spu(spu_var + 38));
    }
}

JAM_LIGHTS jam_lights[] = {
    { { 1.0f, 0.4f, 0.4f } },
    { { 0.4f, 1.0f, 0.4f } },
    { { 0.4f, 0.4f, 1.0f } },
    { { 0.0f, 0.0f, 1.0f } },
    { { 0.0f, 1.0f } },
    { { 1.0f } },
    { { 0.07f, 0.26f, 0.13f } },
    { { 0.04f, 0.7f, 0.83f } },
    { { 0.26f, 0.62f, 0.24f } },
    { { 0.72f, 0.17f, 0.68f } },
    { { 0.77f, 0.11f, 0.05f } },
    { { 0.65f, 0.65f, 0.65f } },
    { { 0.58f, 0.62f, 0.64f } },
    { { 0.45f, 0.63f, 0.68f } },
    { { 0.61f, 0.87f, 0.76f } },
    { { 0.05f, 0.71f, 0.48f } },
    { { 0.12f, 0.54f, 0.15f } },
    { { 0.6f, 0.0f, 0.73f } },
    { { 0.36f, 0.37f, 0.1f } },
    { { 0.01f, 0.25f, 0.37f } },
    { { 0.25f, 0.82f, 0.26f } },
    { { 0.46f, 0.45f, 0.61f } },
    { { 0.31f, 0.46f, 0.87f } },
    { { 0.82f, 0.64f, 0.12f } },
    { { 0.31f, 0.2f, 0.74f } },
    { { 0.06f, 0.28f, 0.23f } },
    { { 0.33f, 0.07f, 0.18f } },
    { { 0.18f, 0.17f, 0.05f } },
    { { 0.42f, 0.21f, 0.85f } },
    { { 0.4f, 0.12f, 0.63f } },
    { { 0.1f, 0.03f, 0.3f } },
    { { 0.44f, 0.75f, 0.35f } },
    { { 0.52f, 0.57f, 0.35f } },
    { { 0.41f, 0.76f, 0.16f } },
    { { 0.26f, 0.81f, 0.28f } },
    { { 0.76f, 0.23f, 0.02f } },
    { { 0.43f, 0.16f, 0.34f } },
    { { 0.12f, 0.62f, 0.55f } },
    { { 0.02f, 0.6f, 0.13f } }
};

/*
================
render_check_for_light_jam_updates

In the jam mode, sets the colours and paths of the lights as the player chose them. light isn't used
================
*/
void render_check_for_light_jam_updates(GLOBAL_LIGHT *light)
{
    int i;
    int spu_var;
    float value;

    if (render_jam.colour_spu_var_used % 8 == 0) {
        value = 2.0f;
    } else {
        spu_var = (render_jam.colour_spu_var_used - 1) % 8;

        value = render_get_source_spu(spu_var + 38) * 2.0f;
        if (value == 0.0f) {
            value = 0.4f;
        }
    }

    for (i = 0; i < 3; i++) {
        scratch_params->global_light.light_dir[i][0] = light_path[i].p1x;
        scratch_params->global_light.light_dir[i][1] = light_path[i].p1y;
        scratch_params->global_light.light_dir[i][2] = -1.0f;

        spu_var = (render_jam.colour_cycle_nr + i) % (sizeof(jam_lights) / sizeof(jam_lights[0]));
        scratch_params->global_light.light_col[i][0] = jam_lights[spu_var].colour[0] * value;
        scratch_params->global_light.light_col[i][1] = jam_lights[spu_var].colour[1] * value;
        scratch_params->global_light.light_col[i][2] = jam_lights[spu_var].colour[2] * value;

        light_path[i].speed = render_jam.path_speed / 4;
        light_path[i].speed = light_path[i].speed + 0.01;

        light_path[i].scalex = render_jam.colour_path * 100 + 20;
        light_path[i].scaley = render_jam.colour_path * 100 + 20;
        process_path(&light_path[i]);
    }
}

/*
================
render_check_for_dve_jam_updates

In the jam mode, sets the picture effects as the player chose them
================
*/
void render_check_for_dve_jam_updates(DVE_PARAMS *dve)
{
    float enlarge;
    float fade;

    enlarge = render_jam.feedback_enlarge;
    fade = render_jam.feedback_on;

    if (enlarge == 0.0f) {
        enlarge = 128.0f;
    } else {
        if (render_jam.feedback_on == 0) {
            fade = 160.0f;
        }
    }

    render_update_dve_target_var(dve, 6, render_jam.kalidescope);
    render_update_dve_target_var(dve, 1, fade);
    render_update_dve_target_var(dve, 4, fade / 4.0);
    render_update_dve_target_var(dve, 2, enlarge / 128.0);
    render_update_dve_target_var(dve, 3, enlarge / 128.0);
    render_update_dve_target_var(dve, 7, render_jam.pop_art);
    render_update_dve_target_var(dve, 8, (float) render_jam.pop_art / 16.0);
    render_update_dve_target_var(dve, 9, (float) render_jam.pop_art / 16.0);
}

/*
================
render_evaluate_object

Works out all equations of an object for a frame
================
*/
void render_evaluate_object(OBJECT_ACTION *obj_action, OBJECT_DATA *obj_data, int eval_frame_count, int object_nr)
{
    int i;    // our name: the debug info has no record of it, and ours has none either

    if (!obj_data) {
        return;
    }

    for (i = 0; i < sizeof(obj_data->equation) / sizeof(obj_data->equation[0]); i++) {
        render_update_object_target_var(obj_action, obj_data->equation[i].DestVarNr,
                render_evaluate_equation(&obj_data->equation[i], eval_frame_count));
        if (render_jam.render_jam_on) {
            render_check_for_object_jam_updates(obj_action, object_nr);
        }
    }
}

/*
================
render_evaluate_camera

Works out all equations of the camera for this frame, unless the menu hides it
================
*/
void render_evaluate_camera(CAMERA *cam, CAMERA_DATA *cam_data)
{
    int i;    // our name: the debug info has no record of it, and ours has none either

    if (!cam_data) {
        return;
    }
    if (camera_hidden == 1) {
        return;
    }

    for (i = 0; i < sizeof(cam_data->equation) / sizeof(cam_data->equation[0]); i++) {
        render_update_camera_target_var(cam, cam_data->equation[i].DestVarNr,
                render_evaluate_equation(&cam_data->equation[i], render_frame_count));
    }
}

/*
================
render_evaluate_lights

Works out all equations of the lights for this frame, unless the menu hides them
================
*/
void render_evaluate_lights(GLOBAL_LIGHT *light, LIGHTS_DATA *light_data)
{
    int i;    // our name: the debug info has no record of it, and ours has none either

    if (!light_data) {
        return;
    }
    if (lights_hidden == 1) {
        return;
    }

    for (i = 0; i < sizeof(light_data->equation) / sizeof(light_data->equation[0]); i++) {
        render_update_light_target_var(light, light_data->equation[i].DestVarNr,
                render_evaluate_equation(&light_data->equation[i], render_frame_count));
        if (render_jam.render_jam_on) {
            render_check_for_light_jam_updates(light);
        }
    }
}

/*
================
render_evaluate_dve

Works out all equations of the picture effects for this frame, unless the menu hides them
================
*/
void render_evaluate_dve(DVE_PARAMS *dve, DVE_DATA *dve_data)
{
    int i;    // our name: the debug info has no record of it, and ours has none either

    if (!dve_data) {
        return;
    }
    if (dve_hidden == 1) {
        return;
    }

    for (i = 0; i < sizeof(dve_data->equation) / sizeof(dve_data->equation[0]); i++) {
        render_update_dve_target_var(dve, dve_data->equation[i].DestVarNr,
                render_evaluate_equation(&dve_data->equation[i], render_frame_count));
        if (render_jam.render_jam_on) {
            render_check_for_dve_jam_updates(dve);
        }
    }
}

/*
================
render_video3d

Draws the picture twice, seen from two places: one is shown in red and the other, blended over it, in green, for
red and green glasses
================
*/
void render_video3d(int preview)
{
    int i;
    int o;
    int vaddr;
    sceGsStoreImage pTex;
    sceGsLoadImage lTex;
    u_long128 *pic;
    int height;
    int y;

    vaddr = (frame_cnt & 1) ? 2560 : 0;

    total_prims = 0;

    GetSpuVariables();

    render_disable_menu = 1;
    sceGsSyncPath(0, 0);
    FlushCache(0);

    render_init_frame();
    render_set_defaults();
    render_evaluate_camera(&scratch_params->render_camera, video_track[current_video_track].camera_data);
    render_evaluate_lights(&scratch_params->global_light, video_track[current_video_track].light_data);
    scratch_params->render_camera.position[0] -= render_stereo_distance;
    for (i = 0; i < 4; i++) {
        if (prev_data[i] != video_track[current_video_track].object_data[i]) {
            render_set_default_object(i);
        }

        if (!object_hidden[i]) {
            for (o = 0; o < obj_action[i]->occurences; o++) {
                float rx;
                float ry;
                float rz;
                int frame;    // our name: the debug info has no record of it, and ours has none either

                rx = obj_action[i]->obj_rotate[0];
                ry = obj_action[i]->obj_rotate[1];
                rz = obj_action[i]->obj_rotate[2];

                frame = render_frame_count - o * obj_action[i]->occurence_lag;
                render_evaluate_object(obj_action[i], video_track[current_video_track].object_data[i], frame, i);
                render_object(obj_header[obj_action[i]->object_nr], obj_action[i]);

                if (o) {
                    obj_action[i]->obj_rotate[0] = rx;    // only the first one turns the object on for the next frame
                    obj_action[i]->obj_rotate[1] = ry;
                    obj_action[i]->obj_rotate[2] = rz;
                }
            }
        }
        prev_data[i] = video_track[current_video_track].object_data[i];
    }

    render_gif_finish(0);

    // the first picture goes to main memory
    pic = memalign(16, 0x100000);
    sceGsSyncPath(0, 0);
    sceGsSyncPath(0, 0);
    sceGsSyncPath(0, 0);
    TextureFlush();
    sceGsSyncPath(0, 0);

    FlushCache(0);
    sceGsSetDefStoreImage(&pTex, vaddr, 10, 0, 0, 0, 640, 200);
    FlushCache(0);
    sceGsExecStoreImage(&pTex, pic);
    sceGsSyncPath(0, 0);
    wipeScreen();

    render_evaluate_camera(&scratch_params->render_camera, video_track[current_video_track].camera_data);
    scratch_params->render_camera.position[0] += render_stereo_distance;
    for (i = 0; i < 4; i++) {
        if (prev_data[i] != video_track[current_video_track].object_data[i]) {
            render_set_default_object(i);
        }

        if (!object_hidden[i]) {
            for (o = 0; o < obj_action[i]->occurences; o++) {
                float rx;
                float ry;
                float rz;
                int frame;

                rx = obj_action[i]->obj_rotate[0];
                ry = obj_action[i]->obj_rotate[1];
                rz = obj_action[i]->obj_rotate[2];

                frame = render_frame_count - o * obj_action[i]->occurence_lag;
                render_evaluate_object(obj_action[i], video_track[current_video_track].object_data[i], frame, i);
                render_object(obj_header[obj_action[i]->object_nr], obj_action[i]);

                if (o) {
                    obj_action[i]->obj_rotate[0] = rx;    // only the first one turns the object on for the next frame
                    obj_action[i]->obj_rotate[1] = ry;
                    obj_action[i]->obj_rotate[2] = rz;
                }
            }
        }
        prev_data[i] = video_track[current_video_track].object_data[i];
    }

    render_gif_finish(0);
    render_gif_finish(0);
    render_gif_finish(0);
    render_gif_finish(0);
    render_gif_finish(0);
    render_gif_finish(0);
    render_gif_finish(0);
    render_gif_finish(0);
    render_gif_finish(0);
    render_gif_finish(0);
    render_gif_finish(0);
    render_gif_finish(0);
    render_gif_finish(0);
    render_gif_finish(0);
    render_gif_finish(0);
    render_gif_finish(0);
    render_gif_finish(0);

    // the second one is drawn again in red, then the first one over it in green
    copy_screen(vaddr, render_vram_alloc->saddr);
    wipeScreen();

    FeedBackRect(render_vram_alloc->saddr, 0, 0, 639 << 4, 0, 0, 199 << 4, 639 << 4, 199 << 4, render_stereo_red, 0,
            render_stereo_red / 2, 0, 0, 640 << 4, 200 << 4, 1, 64, 64);

    height = 50;
    for (y = 0; y < 200; y += height) {
        sceGsSetDefLoadImage(&lTex, render_vram_alloc->saddr, 10, 0, 0, y, 640, height);
        FlushCache(0);

        sceGsExecLoadImage(&lTex, &pic[y * 160]);    // 640 pixels of 4 bytes, in units of 16 bytes
        sceGsSyncPath(0, 0);
    }

    FeedBackRect(render_vram_alloc->saddr, 0, 0, 639 << 4, 0, 0, 199 << 4, 639 << 4, 199 << 4, 0, render_stereo_green,
            render_stereo_green / 2, 0, 0, 640 << 4, 200 << 4, 1, 32, 32);

    render_disable_menu = 0;
    render_evaluate_dve(&dve_params, video_track[current_video_track].dve_data);
    render_finish_frame(preview);
    free(pic);
}

/*
================
render_video

Draws the picture of the video track's current place
================
*/
void render_video(int preview)
{
    int i;
    int o;

    total_prims = 0;

    GetSpuVariables();
    render_init_frame();
    render_set_defaults();

    render_evaluate_camera(&scratch_params->render_camera, video_track[current_video_track].camera_data);
    render_evaluate_lights(&scratch_params->global_light, video_track[current_video_track].light_data);

    for (i = 0; i < 4; i++) {
        if (prev_data[i] != video_track[current_video_track].object_data[i]) {
            render_set_default_object(i);
        }

        if (!object_hidden[i]) {
            for (o = 0; o < obj_action[i]->occurences; o++) {
                float rx;
                float ry;
                float rz;
                int frame;    // our name: the debug info has no record of it, and ours has none either

                rx = obj_action[i]->obj_rotate[0];
                ry = obj_action[i]->obj_rotate[1];
                rz = obj_action[i]->obj_rotate[2];

                frame = render_frame_count - o * obj_action[i]->occurence_lag;
                render_evaluate_object(obj_action[i], video_track[current_video_track].object_data[i], frame, i);
                render_object(obj_header[obj_action[i]->object_nr], obj_action[i]);

                if (o) {
                    obj_action[i]->obj_rotate[0] = rx;    // only the first one turns the object on for the next frame
                    obj_action[i]->obj_rotate[1] = ry;
                    obj_action[i]->obj_rotate[2] = rz;
                }
            }
        }
        prev_data[i] = video_track[current_video_track].object_data[i];
    }

    render_evaluate_dve(&dve_params, video_track[current_video_track].dve_data);
    render_finish_frame(preview);
}

/*
================
render_stop_song

Stops the song and goes back to where it was started from. Returns 1 if that is another part of the program
================
*/
int render_stop_song(void)
{
    int demo_flag;
    int juke_flag;

    demo_flag = demo_running;
    juke_flag = JUKEBOX_MODE;

    force_stop_song(0);
    current_video_track = 0;

    gamemode = render_loop;
    if (demo_flag) {
        gamemode = menu_loop;
        return 1;
    }
    if (juke_flag) {
        if (JUKEBOX_MODE) {
            gamemode = memcard_loop;
        } else {
            gamemode = menu_loop;
        }
        return 1;
    }
    return 0;
}

/*
================
render_loop

The video screen, once for each picture: the buttons that start and stop the song, then the picture itself. It also
draws
the picture behind the other screens
================
*/
void render_loop(void)
{
    int i;
    int z;
    int ret;
    int tut;
    TRACK_HEADER *th;
    TRACK_COLUMN *tc;
    int trix;

    if (gamemode == render_loop) {
        if (current_video_track < 0) {
            current_video_track = 0;
        }
    }

    if (gamemode == render_loop && render_preview_flag) {
        return;
    }

    if (current_video_track < 0) {
        show_video = 0;
        return;
    }
    if (message.message_up == 1) {
        show_video = 0;
        return;
    }
    if (mem_pop == 1) {
        show_video = 0;
        return;
    }

    if (gamemode == render_loop && paddata.OFFPADRup && video_menu == 0 && demo_running == 0 && JUKEBOX_MODE == 0) {
        paddata.ONPADRup = 0;

        gamemode = menu_loop;
        if (playing) {
            LastSongPos = 0;
            gamemode = play_song;
        }
        return;
    }

    if (gamemode == render_loop && paddata.OFFPADRup && JUKEBOX_MODE && demo_running == 0) {
        current_jukebox_file = 999;    // guess: past the last one, so that the jukebox ends
        paddata.OFFPADstart = 1;
    }

    if (gamemode == render_loop) {
        if (playing) {
            current_video_track = ss_vb_update.song_position;

            if (demo_running == 0 && JUKEBOX_MODE == 0) {
                th = time_track;
                while (th) {
                    process_track_pad(th);
                    th = th->next_th;
                }
                if (paddata.OFFPADLdown || paddata.OFFPADLup) {
                    SS_normal_play();
                }
            }

            if (LastSongPos != ss_vb_update.song_position && ss_vb_update.song_position >= 0) {
                th = time_track;
                while (th) {
                    th->topriff = ss_vb_update.song_position;
                    th->scroll_y = 0;
                    th = th->next_th;
                }
                LastSongPos = ss_vb_update.song_position;
            }

            if (ss_vb_update.song_position > song_end_position || ss_vb_update.song_position >= 999) {
                if (COVERMOUNT_DEMO && demo_running) {
                    exit_game = 1;
                }
                if (render_stop_song()) {
                    return;
                }
                start_from_start = 1;
            } else if (paddata.OFFPADstart) {
                tut = COVERMOUNT_DEMO && demo_running;
                ret = render_stop_song();
                if (tut) {
                    ShowSplashScreen(0);
                    ShowTutorial();
                }
                if (ret) {
                    return;
                }
            }
        } else if (paddata.OFFPADstart && video_menu == 0) {
            song_end_position = 0;
            th = rhythm_track;
            while (th) {
                tc = th->track_column;
                while (tc) {
                    for (i = 0; i < 1000; i++) {
                        if (tc->riff[i]) {
                            if (i + tc->riff[i]->length > song_end_position) {
                                song_end_position = i + tc->riff[i]->length - 1;
                            }
                        }
                    }
                    tc = tc->next_column;
                }
                th = th->next_th;
            }

            if (song_end_position == 0) {
                show_message(Translate(253), 1, 0, -1, -1, NULL, NULL);
                return;
            }

            playing = 1;
            LastSongPos = 0;
            SS_normal_play();
            if (start_from_start) {
                SS_play_song(0);

                th = time_track;
                while (th) {
                    th->topriff = 0;
                    th->scroll_y = 0;
                    th = th->next_th;
                }
            } else {
                SS_play_song(rhythm_track->topriff);
            }
            start_from_start = 0;
            paddata.OFFPADstart = 0;
        }
    }

    show_video = 0;
    if (render_preview_flag == 1 && total_prims > 0) {
        show_video = 1;
    }

    SetScissor(0, 0, 639, 199);
    if (dve_params.kalidescope_on) {
        SetScissor(0, 0, 639, 198);
    }
    if (gamemode == render_loop) {
        process_pad_repeat();
    } else {
        video_menu = 0;
    }
    render_gif_init();
    if (dve_params.jester_vision) {
        render_video3d(render_preview_flag);
    } else {
        render_video(render_preview_flag);
    }
    sceGsSyncPath(0, 0);
    TextureFlush();
    sceGsSyncPath(0, 0);

    render_gif_finish(1);

    if (gamemode == render_loop) {
        z = 80000;

        AlphaSendToVRAM(&jester_logo);
        TransTexturedSpriteAlpha(&jester_logo, (630 - jester_logo.origw) << 4, (195 - jester_logo.origh) << 4,
                jester_logo.origw << 4, jester_logo.origh << 4, 128, 128, 128, 0, 0, jester_logo.origw << 4,
                jester_logo.origh << 4, z, 32);
        AlphaFreeVRAM(&jester_logo);

        if (demo_running) {
            RectPacketShaded(0, 0, 640 << 4, 15 << 4, z, 0, 0, 0, 0, 0, 0, 127, 127);
            FontColourAlpha(&mainfont, 128, 128, 128, 127);
            FontCentre(&mainfont, Translate(270), 0, 640, 0, z, 1.0f, 0);
            gameplay_frames = 0;
        } else if (COVERMOUNT_DEMO) {
            trix = 0;    // where the picture of the button goes, in the gap of the text

            RectPacketShaded(0, 0, 640 << 4, 15 << 4, z, 0, 0, 0, 0, 0, 0, 127, 127);
            FontColourAlpha(&mainfont, 128, 128, 128, 127);

            switch (the_language) {
            case 0:
                FontCentre(&mainfont, "     button = cancel", 0, 640, 0, z, 1.0f, 0);
                trix = 245;
                break;
            case 1:
                FontCentre(&mainfont, "touche      = annuler", 0, 640, 0, z, 1.0f, 0);
                trix = 298;
                break;
            case 2:
                FontCentre(&mainfont, "    -Taste = abbrechen", 0, 640, 0, z, 1.0f, 0);
                trix = 234;
                break;
            case 3:
                FontCentre(&mainfont, "tasto      = annulla", 0, 640, 0, z, 1.0f, 0);
                trix = 293;
                break;
            case 4:
                FontCentre(&mainfont, "botón      = cancelar", 0, 640, 0, z, 1.0f, 0);
                trix = 290;
                break;
            }

            i = what_is_cancel();
            AlphaSendToVRAM(&buttons[i]);
            TransTexturedSprite(&buttons[i], trix << 4, 2 << 4, buttons[i].origw << 4, buttons[i].origh << 4, 128,
                    128, 128, 0, 0, buttons[i].origw << 4, buttons[i].origh << 4, z);
            AlphaFreeVRAM(&buttons[i]);
        }

        if (playing) {
            idle_frames = 0;
        }
    }
}

/*
================
render_create_face_normals

Works out which way each triangle of an object faces, and lets the numbers of its corners start at 1
================
*/
void render_create_face_normals(OBJECT_HEADER *obj_header)
{
    int bd;
    int f;
    OBJECT_BD *obj_bd;
    OBJECT_FACE *obj_face;
    sceVu0FVECTOR vert1;
    sceVu0FVECTOR vert2;
    sceVu0FVECTOR vert3;

    obj_bd = obj_header->object_bd;
    for (bd = 0; bd < obj_header->nr_object_bds; bd++) {
        obj_face = obj_bd->face;
        for (f = 0; f < obj_bd->nr_faces; f++) {
            memcpy(vert1, obj_bd->vert[obj_face->a].vertex, sizeof(vert1));
            memcpy(vert2, obj_bd->vert[obj_face->b].vertex, sizeof(vert2));
            memcpy(vert3, obj_bd->vert[obj_face->c].vertex, sizeof(vert3));

            vert1[0] = vert3[0] - vert1[0];
            vert1[1] = vert3[1] - vert1[1];
            vert1[2] = vert3[2] - vert1[2];
            vert1[3] = 1.0f;

            vert2[0] = vert3[0] - vert2[0];
            vert2[1] = vert3[1] - vert2[1];
            vert2[2] = vert3[2] - vert2[2];
            vert2[3] = 1.0f;

            sceVu0OuterProduct(obj_face->normal, vert1, vert2);
            sceVu0Normalize(obj_face->normal, obj_face->normal);

            obj_face->a++;
            obj_face->b++;
            obj_face->c++;
            obj_face++;
        }
        obj_bd++;
    }
}

/*
================
render_load_obj

Reads an object from the disc and returns it in the form that render_object takes.
BUG: it never frees the memory with the file
================
*/
OBJECT_HEADER *render_load_obj(char *filename)
{
    int o;
    int nr_obj;
    int nr_vert;
    int nr_face;
    int v;
    int f;
    OBJECT_VERT *vert;
    OBJECT_FACE *face;
    OBJECT_HEADER *new_obj_header;
    OBJECT_BD *obj_bd;
    LOAD_OBJ load;

    load.ps2_header = (PS2HEADER *) WadReadAlloc(filename);

    new_obj_header = memalign(64, sizeof(OBJECT_HEADER));
    new_obj_header->nr_object_bds = load.ps2_header->NrObjects;

    nr_obj = new_obj_header->nr_object_bds;

    load.ps2_header++;
    new_obj_header->object_bd = memalign(64, nr_obj * sizeof(OBJECT_BD));

    obj_bd = new_obj_header->object_bd;
    for (o = 0; o < nr_obj; o++) {
        obj_bd->nr_faces = load.ps2_object_header->NrFaces;
        obj_bd->nr_vertex = load.ps2_object_header->NrVerts;
        obj_bd->textured_flag = 0;
        obj_bd->face = memalign(64, obj_bd->nr_faces * sizeof(OBJECT_FACE));
        obj_bd->vert = memalign(64, obj_bd->nr_vertex * sizeof(OBJECT_VERT));

        nr_face = obj_bd->nr_faces;
        nr_vert = obj_bd->nr_vertex;

        vert = obj_bd->vert;
        face = obj_bd->face;

        load.ps2_object_header++;

        for (v = 0; v < nr_vert; v++) {
            vert->vertex[0] = load.ps2_object_vertex->x;
            vert->vertex[1] = load.ps2_object_vertex->y;
            vert->vertex[2] = load.ps2_object_vertex->z;
            vert->vertex[3] = load.ps2_object_vertex->sp1;
            vert++;
            load.ps2_object_vertex++;
        }

        for (f = 0; f < nr_face; f++) {
            face->a = load.ps2_object_face->a;
            face->b = load.ps2_object_face->b;
            face->c = load.ps2_object_face->c;
            for (v = 0; v < 3; v++) {
                face->rc[v] = load.ps2_object_face->rc[v];
                face->gc[v] = load.ps2_object_face->gc[v];
                face->bc[v] = load.ps2_object_face->bc[v];

                face->u[v] = load.ps2_object_face->u[v];
                face->v[v] = load.ps2_object_face->v[v];
            }
            face++;
            load.ps2_object_face++;
        }
        obj_bd++;
    }

    render_create_face_normals(new_obj_header);

    return new_obj_header;
}

/*
================
render_alloc_vram

Takes the video memory for the copy of the screen that the effects work with
================
*/
void render_alloc_vram(void)
{
    render_vram_alloc = AllocVRAM(2560, 1);
    if (!render_vram_alloc) {
        printf("RENDER ERROR: Not enough VRAM to allocate render buffer\n");
    }
}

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

        sceVu0ViewScreenMatrix(scratch_params->render_view_screen, 640.0f, 1.0f, 0.46875f, 2048.0f, 2019.2f, 1.0f,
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

        UpdateLoadingScreen(baseperc + 60);
    }
}
