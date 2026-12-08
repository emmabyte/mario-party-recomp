#include "patches.h"

// The minigames whose near plane cuts what falls toward the camera, by their overlay: as the overlay sets its camera's
// projection (func_8001D494, src/1DE40.c), its near plane is moved closer, the field of view and the far plane kept.
// - 0x14, Coin Block Blitz: the camera is 3510 from the field's middle (func_800F6D08_CoinBlockBlitz) and its near
//   plane 2500 out (func_800F65E0_CoinBlockBlitz), so a ? block falling into the field's back half from high up, nearer
//   the camera than that, was drawn cut along the plane, a slant through it, with the cube's inside showing through
//   the cut until it fell past it. At 500, every block is drawn whole all the way down.
// - 0x15, Coin Block Bash: the camera eases between two distances from the field and keeps its near plane 1000 to 2000
//   in front of the field's middle (func_800F6EA0_CoinBlockBash; not under 80), so the left stone wall, which a wide
//   window sees on toward the camera, was cut along the plane, black past the cut on the window's left
//   (widescreen.c carries the wall on, widescreen_coin_block_bash_stage). Its near plane is held at 80 from the start.
typedef struct {
    u8 overlay;
    f32 near;
    f32 far;
    f32 nearer;
} NearPlane;

static const NearPlane near_planes[] = {
    { 0x14, 2500.0f, 6000.0f, 500.0f },
};

// Those whose near plane moves as the camera does, by their overlay: their near plane at most this far out.
typedef struct {
    u8 overlay;
    f32 nearest;
} NearestPlane;

static const NearestPlane nearest_planes[] = {
    { 0x15, 80.0f },
};

static s32 near_plane_scene = -1;

void near_plane_overlay(s32 overlay) {
    near_plane_scene = overlay;
}

RECOMP_PATCH void func_8001D494(s16 index, f32 arg1, f32 arg2, f32 arg3) {
    unk_Struct00* temp_v0;
    u32 i;

    // @recomp The overlay's own near and far, its near plane moved closer (above).
    for (i = 0; i < sizeof(near_planes) / sizeof(near_planes[0]); i++) {
        if (near_planes[i].overlay == near_plane_scene && near_planes[i].near == arg2 && near_planes[i].far == arg3) {
            arg2 = near_planes[i].nearer;
        }
    }
    for (i = 0; i < sizeof(nearest_planes) / sizeof(nearest_planes[0]); i++) {
        if (nearest_planes[i].overlay == near_plane_scene && arg2 > nearest_planes[i].nearest) {
            arg2 = nearest_planes[i].nearest;
        }
    }

    temp_v0 = &D_800C3110[index];
    temp_v0->unk_40 = arg1;
    temp_v0->unk_44 = arg2;
    temp_v0->unk_48 = arg3;
    temp_v0->unk4C = 1;
}
