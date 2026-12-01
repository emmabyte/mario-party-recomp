#include "patches.h"

// Bumper Balls' (overlay 0x1E), Hammer Drop's (overlay 0x1B) and Bumper Ball Maze's (overlay 0x34) sea is a grid the
// overlay builds itself, each quad of its own 4 vertices, a row of quads at a time: the vertices of the row's far side,
// then those of its near side, two to a quad. Bumper Balls' and Hammer Drop's grid is 6 x 6 quads (144 vertices, 24 a
// row), 400 x 400 in Bumper Balls (x -1200 to 1200, z -1550 to 850) and 800 x 820 in Hammer Drop (x -2400 to 2400,
// z -4060 to 860). Bumper Ball Maze's is 7 x 7 quads of 650 x 615 (x -2310 to 2240, z -2395 to 1910) in rows of 30,
// whose 15th and 30th vertices the game never writes nor draws. Its setup (func_800FB2EC_BumperBalls,
// func_800FA2E0_HammerDrop, func_800F9990_BumperBallMaze) writes the grid into a buffer for each of the game's frame
// buffers that the game rewrites each frame (its waves' heights and its scrolling texture's coordinates,
// func_800FC618_BumperBalls, func_800FB050_HammerDrop and func_800FA620_BumperBallMaze, the current frame's copy only),
// and in Bumper Balls and Hammer Drop into a second one it never moves (a still layer that takes the waves' heights
// from the first). Past the grid's edge the frame shows its clear colour: in Bumper Balls (dark blue) and Hammer Drop
// (black) a band along the top of the screen the waves make ragged, up to 20 of 1080 lines in Bumper Balls and 12 in
// Hammer Drop, that a TV's overscan hid and a window shows, 4:3 or wider; in Bumper Ball Maze (dark blue) the sea's
// sides in a window wider than 4:3, from its top corners down.
//
// The grid's outer quads reach WATER_EDGE_MORE times further out, on all four sides: each outer vertex moves away from
// the quad's inner one along that axis, and its texture coordinate with it, so the pattern keeps its size and the
// quad its texels. The positions and the still layer's coordinates are set once, after the setup; the moving layer's
// coordinates are set again after the game writes them each frame. Its waves are the game's: the outer vertices keep
// the heights it gives them.

#define WATER_EDGE_MORE 4

// A grid's size: its quads to a side, and its vertices to a row of quads.
typedef struct {
    s32 side;
    s32 row;
} WaterGrid;

static const WaterGrid water_grid_6 = { 6, 24 };
static const WaterGrid water_grid_7 = { 7, 30 };

typedef struct {
    s16 ob[3];
    u16 flag;
    s16 tc[2];
    u8 cn[4];
} WaterVtx;

extern u8 D_800F37DA;
extern u8 D_800F37F0;

static s16 water_clamp(s32 value) {
    return value > 0x7FFF ? 0x7FFF : value < -0x8000 ? -0x8000 : (s16)value;
}

// Moves `outer` away from `inner`: its position along ob[axis] (when `position`) and its texture coordinate tc[st].
static void water_stretch(WaterVtx* outer, WaterVtx* inner, s32 axis, s32 st, s32 position) {
    if (position) {
        outer->ob[axis] = water_clamp(inner->ob[axis] + (outer->ob[axis] - inner->ob[axis]) * WATER_EDGE_MORE);
    }
    outer->tc[st] = water_clamp(inner->tc[st] + (outer->tc[st] - inner->tc[st]) * WATER_EDGE_MORE);
}

// Each outer quad of one buffer: its far row's far vertices, its near row's near ones, its left column's left ones
// and its right column's right ones. x is ob[0] with tc[0], z ob[2] with tc[1].
static void water_edges(WaterVtx* v, const WaterGrid* grid, s32 position) {
    s32 half = grid->row / 2;
    s32 i;

    if (v == NULL) {
        return;
    }
    for (i = 0; i < grid->side; i++) {
        WaterVtx* far = &v[2 * i];
        WaterVtx* near = &v[(grid->side - 1) * grid->row + half + 2 * i];
        WaterVtx* left = &v[i * grid->row];
        WaterVtx* right = &v[i * grid->row + 2 * (grid->side - 1)];

        water_stretch(&far[0], &far[half], 2, 1, position);
        water_stretch(&far[1], &far[half + 1], 2, 1, position);
        water_stretch(&near[0], &near[-half], 2, 1, position);
        water_stretch(&near[1], &near[-half + 1], 2, 1, position);
        water_stretch(&left[0], &left[1], 0, 0, position);
        water_stretch(&left[half], &left[half + 1], 0, 0, position);
        water_stretch(&right[1], &right[0], 0, 0, position);
        water_stretch(&right[half + 1], &right[half], 0, 0, position);
    }
}

// After the setup: every buffer's positions and coordinates (a moving buffer keeps the setup's coordinates until its
// own frame comes round). `still` is NULL for a sea of one layer.
static void water_setup(const WaterGrid* grid, WaterVtx** moving, WaterVtx** still) {
    s32 i;

    for (i = 0; i < D_800F37DA; i++) {
        water_edges(moving[i], grid, TRUE);
        if (still != NULL) {
            water_edges(still[i], grid, TRUE);
        }
    }
}

// After the game's frame: the moving layer's coordinates, which it has just written.
static void water_frame(const WaterGrid* grid, WaterVtx** moving) {
    water_edges(moving[D_800F37F0], grid, FALSE);
}

// Bumper Balls.

extern WaterVtx* D_800FCFA8_BumperBalls[];
extern WaterVtx* D_800FCFC8_BumperBalls[];
void func_800FB2EC_BumperBalls(void);
void func_800FC618_BumperBalls(void);
void func_800F6E10_BumperBalls(omObjData* arg0);

RECOMP_PATCH void func_800F6D98_BumperBalls(omObjData* arg0) {
    arg0->model[0] = LoadFormFile(0x310000, 0x20289);
    arg0->model[1] = LoadFormFile(0x380002, 0x48D);
    arg0->model[2] = LoadFormFile(0x380003, 0x48D);
    func_800FB2EC_BumperBalls();
    water_setup(&water_grid_6, D_800FCFA8_BumperBalls, D_800FCFC8_BumperBalls);
    arg0->func_ptr = &func_800F6E10_BumperBalls;
}

RECOMP_PATCH void func_800F6E10_BumperBalls(omObjData* arg0) {
    func_800FC618_BumperBalls();
    water_frame(&water_grid_6, D_800FCFA8_BumperBalls);
}

// Hammer Drop.

extern WaterVtx* D_800FB938_HammerDrop[];
extern WaterVtx* D_800FB958_HammerDrop[];
void func_800FA2E0_HammerDrop(void);
void func_800FB050_HammerDrop(void);
void func_800F6ADC_HammerDrop(void);

RECOMP_PATCH void func_800F6A54_HammerDrop(omObjData* arg0) {
    arg0->unk_50 = func_80023684(sizeof(unkGlobalStruct_02), 0x7918);
    arg0->model[0] = LoadFormFile(0x380002, 0x48D);
    arg0->model[1] = LoadFormFile(0x380003, 0x48D);
    omSetTra(arg0, 0.0f, 1000.0f, 1000.0f);
    func_800FA2E0_HammerDrop();
    water_setup(&water_grid_6, D_800FB938_HammerDrop, D_800FB958_HammerDrop);
    arg0->func_ptr = (void*)&func_800F6ADC_HammerDrop;
}

RECOMP_PATCH void func_800F6ADC_HammerDrop(void) {
    func_800FB050_HammerDrop();
    water_frame(&water_grid_6, D_800FB938_HammerDrop);
}

// Bumper Ball Maze: one layer.

extern s32 D_800FAB00_BumperBallMaze[];
extern u16 D_800FADF8_BumperBallMaze;
extern WaterVtx* D_800FB190_BumperBallMaze[];
void func_800F9990_BumperBallMaze(void);
void func_800FA620_BumperBallMaze(void);
void func_800F6C28_BumperBallMaze(omObjData* arg0);

RECOMP_PATCH void func_800F6BB8_BumperBallMaze(omObjData* arg0) {
    arg0->model[0] = LoadFormFile(D_800FAB00_BumperBallMaze[D_800FADF8_BumperBallMaze], 0x289);
    arg0->model[1] = LoadFormFile(0x380003, 0x48D);
    func_800F9990_BumperBallMaze();
    water_setup(&water_grid_7, D_800FB190_BumperBallMaze, NULL);
    arg0->func_ptr = &func_800F6C28_BumperBallMaze;
}

RECOMP_PATCH void func_800F6C28_BumperBallMaze(omObjData* arg0) {
    func_800FA620_BumperBallMaze();
    water_frame(&water_grid_7, D_800FB190_BumperBallMaze);
}
