// What a picture wider than 4:3 needs besides RT64's Aspect Ratio Expand, which widens the 3D: a camera's view drawn to
// the window's edges, its 3D moving with the board under it. The engine's patches/camera_view.c says how; here are
// Mario Party's two functions that start a camera's view, src/1DE40.c's func_8001D658 (its viewport and projection)
// and func_8001D7DC (its scissor). A board pans its 3D by moving its camera's viewport (src/48D90.c's func_8004B208).

#include "patches.h"
#include "../lib/mario-party-engine/patches/camera_view.h"
#include "../lib/mario-party-engine/patches/board_back.h"
#include "rt64_extended_gbi.h"

// The overlay playing, as widescreen_overlay was last told (-1 before the first).
static s32 current_overlay = -1;

// The end credits' starfields' sprite groups, drawn again past 4:3 (widescreen_credits_stars, below), -1 for none.
#define CREDITS_STARS_GROUPS 3
static s16 credits_stars[CREDITS_STARS_GROUPS] = { -1, -1, -1 };

// A half or a quarter of a screen split between players is widened out to the window's side too (CAMERA_VIEW_SPLIT).
static s32 widened(unk_Struct00* camera) {
    if (camera_view_split(camera->unkD8.x, camera->unkD8.z)) {
        return CAMERA_VIEW_SPLIT;
    }
    return camera_view_widened(camera->unkD8.x, camera->unkD8.z);
}

RECOMP_PATCH void func_8001D658(s16 index, Gfx** gfx) {
    unk_Struct00* camera = &D_800C3110[index];
    Mtx* projection = &camera->unkF8 + (D_800F3FA8 * 2);
    unk_Struct00* frame = (void*)camera + (D_800F3FA8 * 16);
    Vp* viewport = (Vp*)(&camera->unk58 + (D_800F3FA8 * 8));

    frame->unk58 = camera->unk24.x;
    frame->unk5A = camera->unk24.y;
    frame->unk5C = camera->unk24.z;
    frame->unk60 = camera->unk30.x;
    frame->unk62 = camera->unk30.y;
    frame->unk64 = camera->unk30.z;

    // @recomp A widened camera's viewport in the middle, what it was moved by in its projection.
    camera_view_projection(gfx, index, viewport, camera->unk4C, projection, widened(camera));
    gSPMatrix((*gfx)++, (void*)projection + 0x80000040, G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
}

RECOMP_PATCH void func_8001D7DC(s16 index, Gfx** gfx) {
    unk_Struct00* camera = &D_800C3110[index];

    // @recomp The whole screen, or the border, to the window's edges, and a split screen's piece to the window's side; a
    // bottom at the screen's last line (239, Tightrope Treachery's) as the screen's bottom.
    camera_view_split_scissor(gfx, camera->unkD8.x, camera->unkD8.y, camera->unkD8.z, camera->unkD8.w);
}

// The scenes the game draws at 4:3 whatever the window's width, by their overlay (OvlLoad, overlays.c, calls
// widescreen_overlay as each loads): the engine keeps black at the window's sides while one plays (board_back.h's
// board_back_scene_widest, at 4:3), and the camera's view and the HUD stay inside 4:3.
// - 0x03, Buried Treasure: its dirt is a 2D picture of the screen's size (sprite 0x150001, drawn by
//   func_800F9700_BuriedTreasure's rectangles, below) that the digging takes pixels out of where a player is
//   (func_800F92D4_BuriedTreasure), the players kept inside 4:3 (func_800F8C84_BuriedTreasure). Stretched over a wide
//   window, each tunnel showed further from the middle than the player digging it, by as much more as the window is
//   wider than 4:3. Its sides stay black: the dirt's edges are bands and pebbles, not a colour to carry out, and the
//   tunnels reach them.
// - 0x04, Treasure Divers, and 0x30, Deep Sea Divers: the sky, the sea and the reef far off are a 2D picture of the
//   screen's size, and the sea the players swim in, its surface, the sand and the rocks, is 3D that ends at 4:3's
//   edges. Stretched over a wide window, the picture's sea went on past them beside the water's tinted box, its
//   horizon and reef no longer meeting the 3D's. Their sides stay black: the picture's edges are islands and reef, not
//   a colour to carry out, and zoomed its horizon would leave the 3D's.
// - 0x21, Tipsy Tourney: its clouds are a picture of the screen's size behind the four players' views, and they and the
//   paste timer's lines end at 4:3's edges, so past them the window would show the clear's white and the views' 3D.
//   The views and the lines stay at 4:3, and the clouds alone are zoomed out to the window's sides
//   (widescreen_tipsy_clouds, below).
// - 0x81, the title: its picture, the logo and the characters on white, is a 2D picture of the screen's size.
//   Stretched over a wide window, the characters and the logo were drawn as much wider as the window is. Its sides
//   are white from top to bottom, and carried out to the window's (overlays_sides_carried, below).
// - 0x67 and 0x66, the logos at boot (Nintendo 64, Nintendo, Hudson), each on black: 0x67 is the scene the game
//   starts with (gameman.c), and goes on to 0x66. Stretched over a wide window, each logo was drawn as much wider as
//   the window is.
static const u8 overlays_4x3[] = { 0x03, 0x04, 0x21, 0x30, 0x66, 0x67, 0x81 };

// The minigames whose 3D ends short of a wide window's edges, and the widest each is drawn, its width over its height:
// where its stage, floor or sea ends at its narrowest across the minigame's play, at a 32:9 window. The engine draws one
// to the window's edges up to that width and black past it (board_back_scene_widest), the camera's view stopping there,
// so a window no wider shows it as before, and a wider one shows black bars rather than the frame's clear around the
// stage's edges. A floor seen in perspective is narrowest at its far edge, and the widest is that edge's. Three seas
// are widened past theirs once each is made (widen_object and widen_model, below).
// - 0x0C, Pedal Power: the back wall, off the middle, ends at 1.8 on its right.
// - 0x0E, Face Lift: its barbed wire's copies' own frames and uprights, a wire's width out from the middle, 2.6
//   (widescreen_face_lift_wire, below).
// - 0x11, Bowl Over: the lane in the lower view ends at 3.1.
// - 0x12, Ground Pound: the hill's top edge, 2.05.
// - 0x17, Box Mountain Mayhem: the floor's near corners, 1.85.
// - 0x1C, Grab Bag: the floor's near edge, 2.65 (narrower in the opening zoom, under START).
// - 0x1F, Tightrope Treachery: the sea's far edge under the sky, 1.8.
// - 0x23, Crane Game: the cabinet's back wall, 1.6.
// - 0x24, Flower Shower: the field's edge, 2.15.
// - 0x26, Mario Bandstand: the stage's back wall, 1.55.
// - 0x2A, the 2 VS 2 field's near edge, 1.7.
typedef struct {
    u8 overlay;
    f32 widest;
} ShortScene;

static const ShortScene short_scenes[] = {
    { 0x0C, 1.8f },  { 0x0E, 2.6f },  { 0x11, 3.1f }, { 0x12, 2.05f }, { 0x17, 1.85f }, { 0x1C, 2.65f },
    { 0x1F, 1.8f },  { 0x23, 1.6f },  { 0x24, 2.15f }, { 0x26, 1.55f }, { 0x2A, 1.7f },
};

// The scenes whose 3D in the screen's bottom lines shows what a TV's overscan hid, by their overlay: the engine cuts
// their 3D at the console's overscan border's bottom edge (camera_view.h's camera_view_border_bottom), so the picture
// behind it shows in the 12 lines under it, the rest of the 3D still out to the window's edges.
// - 0x7B, Mini-Game Stadium's results after each minigame, and 0x80, its results at the end: the camera keeps the
//   whole screen every camera starts with (InitCameras), and each player's coins are a column of coins that rises out
//   of the podium as they are counted. The column goes on down through the podium and out under it, and the podiums'
//   feet are at the border's bottom edge, so under them the window showed the columns' lower ends.
static const u8 overlays_border_bottom[] = { 0x7B, 0x80 };

// The scenes whose background, a map of the screen's size, is zoomed until it reaches a wide window's sides
// (background.c's background_zoomed_to_sides):
// - 0x01, Chance Time: its backdrop, a 320x240 picture of space, is behind a 3D stage that reaches the window's sides
//   by itself.
// - Mini-Game Island's 0x71, 0x72, 0x77, 0x78 and 0x7D, whose screens before and after a minigame (CLEAR!, MISS!) draw a
//   320x240 picture behind them, which kept black at the window's sides.
// - The results screens, whose standings (RESULTS, each player's stars and coins) are over a picture of the screen's
//   size: 0x40 (ResultsScene), 0x64 (ResultsEternalStar2), Mini-Game Stadium's 0x7B (after each minigame) and 0x80
//   (at the end), and 0x7C (UnknownResultsScreen).
static const u8 overlays_zoomed_to_sides[] = { 0x01, 0x40, 0x64, 0x71, 0x72, 0x77, 0x78, 0x7B, 0x7C, 0x7D, 0x80 };

static void face_lift_wire_forgotten(void);

// What the window's sides show beside a 4:3 scene, rather than black, by its overlay. What else the scene draws keeps
// its 4:3 size and place, and a wipe covers the window.
// - Carried: 0x81, the title, whose picture is white at both edges from top to bottom: the engine's src/hud.cpp (the
//   native recomp_hud_picture_sides) carries the picture's edges out to the window's sides.
// - Zoomed: 0x21, Tipsy Tourney, whose clouds behind its four views, a pattern with nothing in it to keep whole, are a
//   picture of the screen's size its own code draws (func_800F8500_TipsyTourney, in strips): us.toml's hooks there have
//   the engine's src/hud.cpp zoom it about the screen's middle until it reaches the window's sides
//   (mp_hud_zoomed_picture_start and _end), its top and bottom cut off by as much, and the views stay 4:3 over it
//   (widescreen_tipsy_clouds, below). As the boards' maps, only while Settings > Graphics > 2D Backgrounds is on Zoom
//   to Fill.
#define SIDES_BLACK 0
#define SIDES_CARRIED 1
#define SIDES_FILLED 2
static const u8 overlays_sides_carried[] = { 0x81 };

void recomp_hud_picture_sides(s32 sides);
s32 recomp_zoom_2d_backgrounds(void);

// The sides of the overlay playing (overlays_sides_carried).
static s32 overlay_sides = SIDES_BLACK;

// A scene whose 320x240 picture is zoomed out to the window's sides while its picture stays 4:3 for what is drawn
// over it (Tipsy Tourney's clouds) tells this as it draws it: the engine's board_back.h's board_back_zoom_held, and its sides the map's to src/hud.cpp.
void widescreen_backdrop_zoomed(s32 zoomed) {
    board_back_zoom_held(zoomed);
    recomp_hud_picture_sides(zoomed ? SIDES_FILLED : overlay_sides);
}

// Tipsy Tourney's clouds about to be drawn (us.toml's hook on func_800F8500_TipsyTourney): zoomed past 4:3 while the
// setting says so.
void widescreen_tipsy_clouds(void) {
    widescreen_backdrop_zoomed(recomp_zoom_2d_backgrounds());
}

s32 widescreen_current_overlay(void) {
    return current_overlay;
}

void widescreen_overlay(s32 overlay) {
    f32 widest = 0.0f;
    s32 border_bottom;
    s32 zoomed;
    u32 i;

    current_overlay = overlay;
    credits_stars[0] = credits_stars[1] = credits_stars[2] = -1;

    for (i = 0; i < sizeof(overlays_4x3); i++) {
        if (overlays_4x3[i] == overlay) {
            widest = 4.0f / 3.0f;
        }
    }
    for (i = 0; i < sizeof(short_scenes) / sizeof(short_scenes[0]); i++) {
        if (short_scenes[i].overlay == overlay) {
            widest = short_scenes[i].widest;
        }
    }
    board_back_scene_widest(widest);
    face_lift_wire_forgotten();
    zoomed = FALSE;
    for (i = 0; i < sizeof(overlays_zoomed_to_sides); i++) {
        if (overlays_zoomed_to_sides[i] == overlay) {
            zoomed = TRUE;
        }
    }
    background_zoomed_to_sides(zoomed);
    border_bottom = FALSE;
    for (i = 0; i < sizeof(overlays_border_bottom); i++) {
        if (overlays_border_bottom[i] == overlay) {
            border_bottom = TRUE;
        }
    }
    camera_view_border_bottom(border_bottom);
    overlay_sides = SIDES_BLACK;
    for (i = 0; i < sizeof(overlays_sides_carried); i++) {
        if (overlays_sides_carried[i] == overlay) {
            overlay_sides = SIDES_CARRIED;
        }
    }
    widescreen_backdrop_zoomed(FALSE);
}

// The sprites the sprite manager has loaded, each's first frame's texels first.
typedef struct {
    u8* texels;
} LoadedFrame;
typedef struct {
    LoadedFrame* frame;
} LoadedSprite;
extern LoadedSprite* D_800EC700[];
extern s16 D_800FC198_BuriedTreasure[6];

// Buried Treasure's dirt, a sprite of 320x244 the game draws as 61 rectangles 4 lines high, each the screen's width.
// RT64 stretches a rectangle that covers the screen's whole width over a wide window by itself, and the scene's black
// sides covered only so much of it: over a window as wide as 32:9 the dirt still showed stretched inside 4:3, its
// tunnels away from the players digging them. Its rectangles are kept to 4:3 (G_EX_ASPECT_ADJUST), as the console
// draws them. With their three commands the list is 622 of the 1024 the game allocates for it.
RECOMP_PATCH void func_800F9700_BuriedTreasure(Gfx* arg0) {
    u8* timg = D_800EC700[D_800FC198_BuriedTreasure[1]]->frame->texels;
    s16 i;

    gDPPipeSync(arg0++);
    gDPSetCycleType(arg0++, G_CYC_1CYCLE);
    gSPSetGeometryMode(arg0++, G_TEXTURE_GEN_LINEAR);
    gDPSetCombineMode(arg0++, G_CC_DECALRGBA, G_CC_DECALRGBA);
    gDPSetRenderMode(arg0++, G_RM_ZB_XLU_SURF, G_RM_NOOP2);
    gDPSetTextureFilter(arg0++, G_TF_POINT);
    gDPSetTexturePersp(arg0++, G_TP_NONE);
    gDPSetColorDither(arg0++, G_CD_DISABLE);

    // @recomp The rectangles kept to 4:3.
    gEXEnable(arg0++);
    gEXSetRectAspect(arg0++, G_EX_ASPECT_ADJUST);

    for (i = 0; i < 61; i++) {
        gDPLoadTextureTile(arg0++, timg, G_IM_FMT_RGBA, G_IM_SIZ_16b, 320, 0, 0, i * 4, 319, i * 4 + 3, 0,
                           G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, 2, G_TX_NOLOD,
                           G_TX_NOLOD);
        gSPTextureRectangle(arg0++, 0, (i * 4) * 4, 320 * 4, (i * 4 + 4) * 4, G_TX_RENDERTILE, 0, 0, 0x0400, 0x0400);
    }

    gEXSetRectAspect(arg0++, G_EX_ASPECT_AUTO);
    gSPEndDisplayList(arg0++);
}

// The picture's shape the game plays by (src/game/recomp_api.cpp): 16:9 during netplay, whatever the window.
f32 mp_play_aspect_ratio(void);
// The window's picture shape (lib/mario-party-engine), for what is only drawn and changes nothing the game keeps.
f32 mp_aspect_ratio(void);

// Face Lift's backdrop (overlay 0x0E), its object's frame function. The backdrop (func_800F9BC8_FaceLift) is a sprite
// of 80x60 drawn as 6 strips of 80x10, each 4 times down and 4 times across the screen, so it repeats every 320
// pixels across: it ended at 4:3's edges, and a wide window showed black past them, beside the faces' quarters drawn
// out to its sides (CAMERA_VIEW_SPLIT). What it adds to the game's display list (after the list it calls first, which
// sets the drawing up) is copied into a list of its own, and that is drawn again a screen's width to each side, as
// many times as the window needs, from the window's centre (gEXSetRectAlign) under a scissor of the whole window,
// also placed from its centre. Two lists, one for each frame the renderer may still be reading. The rest is the game's
// own function.
#define FACE_LIFT_GFX (*(Gfx**)0x800F37DC)
#define FACE_LIFT_BACKDROP_MOST 400

static Gfx face_lift_backdrop[2][FACE_LIFT_BACKDROP_MOST + 1];
static s32 face_lift_backdrop_list;

void func_80079078(s16);
void func_800F9BC8_FaceLift(void);

static void face_lift_backdrop_wide(Gfx* start) {
    Gfx* end = FACE_LIFT_GFX;
    Gfx* list = face_lift_backdrop[face_lift_backdrop_list];
    f32 wide = mp_aspect_ratio();
    f32 widest = board_back_widest();
    f32 past;
    s32 reach;
    s32 count;
    s32 i;
    s32 times;

    // As wide as the window, or as the scene's widest where that is narrower. The scissor reaches the whole pixel past
    // that (cut off at the one before, a column of black showed at each of a 21:9 window's edges), and two more at a
    // window's edges, past which nothing shows.
    if ((widest > 4.0f / 3.0f) && (widest < wide)) {
        wide = widest;
        reach = 0;
    } else {
        reach = 2;
    }
    past = 120.0f * wide - 160.0f;
    if (past < 1.0f) {
        return;
    }
    reach += 160 + (s32)(past + 0.999f);
    // The list the backdrop calls first sets the drawing up, and it still holds: the copy starts after it.
    if ((start < end) && ((start->words.w0 >> 24) == G_DL)) {
        start++;
    }
    count = end - start;
    if ((count <= 0) || (count > FACE_LIFT_BACKDROP_MOST)) {
        return;
    }
    for (i = 0; i < count; i++) {
        list[i] = start[i];
    }
    gSPEndDisplayList(&list[count]);
    face_lift_backdrop_list ^= 1;

    gEXEnable(end++);
    gEXPushScissor(end++);
    // Placed from the centre: one aligned to the window's edges still cut the copies off at 4:3's.
    gEXSetScissor(end++, G_SC_NON_INTERLACE, G_EX_ORIGIN_CENTER, G_EX_ORIGIN_CENTER, -reach, 0, reach, 240);
    // Each rectangle's right edge a pixel further: RT64 left a column of the window's black at 4:3's left edge between
    // the left copy and the game's own. The pixel more is under the rectangle drawn next, or the game's own backdrop.
    for (times = 1; (times - 1) * 320.0f < past; times++) {
        gEXSetRectAlign(end++, G_EX_ORIGIN_CENTER, G_EX_ORIGIN_CENTER, (-160 - 320 * times) * 4, 0,
                        (-160 - 320 * times + 1) * 4, 0);
        gSPDisplayList(end++, list);
        gEXSetRectAlign(end++, G_EX_ORIGIN_CENTER, G_EX_ORIGIN_CENTER, (-160 + 320 * times) * 4, 0,
                        (-160 + 320 * times + 1) * 4, 0);
        gSPDisplayList(end++, list);
    }
    gEXSetRectAlign(end++, G_EX_ORIGIN_NONE, G_EX_ORIGIN_NONE, 0, 0, 0, 0);
    gEXPopScissor(end++);
    FACE_LIFT_GFX = end;
}

// Face Lift's barbed wire, a cross between the four quarters with a frame round the middle's face, is one model (form
// 0x200003, made in func_800F8DC8_FaceLift at 3.8 times its size). Its arms end a little past 4:3's sides, so in a wide
// window they stopped short of the quarters drawn out to its edges. A copy of it lies against each end of its arms,
// placed each frame where the wire is plus or minus its width, and hidden and shown with it, drawn by the wire's camera
// alone (unk_02, which func_80025F10 sets), so its arms go on through the copies' arms. The wire's vertices are one
// piece of it, 149 pixels across a picture 823 high, drawn 8 times across (its arms 600 from the middle), so its
// width is 8 of its vertices' x from end to end, times its x scale. A copy's own frame and upright are a wire's width
// out from the middle, past a window's side up to about 2.6:1 (Face Lift's widest in short_scenes, above). us.toml's
// hook calls widescreen_face_lift_wire once the wire is made; widescreen_overlay forgets it as each scene loads. They
// take 2 more of the game's 128 forms.
#define FACE_LIFT_WIRE_PIECES 8.0f

static s16 face_lift_wire = -1;
static s16 face_lift_wire_copies[2];
static f32 face_lift_wire_width;

static s32 skate_lava_vertices(unk2C0C0StructC0* data);

void widescreen_face_lift_wire(s16 model) {
    unk2C0C0StructC0* data;
    unk2C0C0StructE0* buffer;
    s32 lo = 0x7FFF;
    s32 hi = -0x8000;
    s32 count;
    s32 v;
    s32 side;

    face_lift_wire = -1;
    if (model < 0) {
        return;
    }
    data = D_800F2B7C[model].unk_6C;
    if (data == NULL || data->unk_00 == NULL) {
        return;
    }
    buffer = data->unk_04 != NULL ? data->unk_04 : data->unk_08[0];
    if (buffer == NULL) {
        return;
    }
    count = skate_lava_vertices(data);
    for (v = 0; v < count; v++) {
        lo = buffer[v].unk_00 < lo ? buffer[v].unk_00 : lo;
        hi = buffer[v].unk_00 > hi ? buffer[v].unk_00 : hi;
    }
    if (hi <= lo) {
        return;
    }
    face_lift_wire_width = FACE_LIFT_WIRE_PIECES * (f32)(hi - lo);
    for (side = 0; side < 2; side++) {
        face_lift_wire_copies[side] = func_80023FC8(model);
    }
    face_lift_wire = model;
}

static void face_lift_wire_forgotten(void) {
    face_lift_wire = -1;
}

static void face_lift_wire_placed(void) {
    unk_ovl_2D_struct* own;
    s32 side;

    if (face_lift_wire < 0) {
        return;
    }
    own = &D_800F2B7C[face_lift_wire];
    for (side = 0; side < 2; side++) {
        unk_ovl_2D_struct* copy;

        if (face_lift_wire_copies[side] < 0) {
            continue;
        }
        copy = &D_800F2B7C[face_lift_wire_copies[side]];
        copy->unk_02 = own->unk_02;
        copy->unk_20 = own->unk_20;
        copy->unk_24 = own->unk_24 + (side == 0 ? -1.0f : 1.0f) * face_lift_wire_width * own->unk_3C;
        copy->unk_28 = own->unk_28;
        copy->unk_2C = own->unk_2C;
        copy->unk_30 = own->unk_30;
        copy->unk_34 = own->unk_34;
        copy->unk_38 = own->unk_38;
        copy->unk_3C = own->unk_3C;
        copy->unk_40 = own->unk_40;
        copy->unk_44 = own->unk_44;
    }
}

RECOMP_PATCH void func_800F9B38_FaceLift(omObjData* object) {
    Gfx* start;

    if (*(s16*)0x800FC962 == 2) {
        func_80079078((*(s16*)0x800FC964 + 29) / 30);
    }
    // @recomp The wire's copies where the wire is.
    face_lift_wire_placed();
    // @recomp The backdrop to the window's edges.
    start = FACE_LIFT_GFX;
    func_800F9BC8_FaceLift();
    face_lift_backdrop_wide(start);
    if ((*(u16*)0x800FC3D2 != 0) && (((u8*)object)[0x4D] == 0)) {
        ((u8*)object)[0x4D] = 1;
    }
}

// Piranha's Pursuit (overlay 0x31) in a picture wider than 4:3. Its ground, the dirt track and the grass behind it, is
// one object (its models from file 0x450000, set up in func_800FA878_PiranhasPursuit) that the game moves to the
// track's scroll each frame and slides only the texture of (func_800FAEE8_PiranhasPursuit: the scroll over 24 times
// its x scale), and the camera aims up to 300 units behind it, so at 4:3 its left end is just past the picture's edge
// and a wider one showed black beside it, below the jungle. us.toml's hook calls this each frame before the game
// reads the ground's x scale: the ground as many times wider as the picture is than 4:3, which reaches as far past
// each side as the wider view does (its texture stretched as much), and the game's own scale of 1 at 4:3.
void widescreen_piranhas_ground(omObjData* ground) {
    ground->scale.x = mp_play_aspect_ratio() * (3.0f / 4.0f);
}

// The game slides that texture by writing new texture coordinates into the ground's vertices each frame
// (func_80027C1C), which the renderer's in-between frames cannot carry on, so at a display rate above the game's 30
// the track and the grass behind the ferns stepped at 30 a second while the trees, the ferns and the players on
// them, moved by their matrices, glided. Instead the texture is left where the model has it (us.toml's hook zeroes
// the slide) and the ground is moved: three pieces, the game's own and two copies of it, each its own width apart,
// placed where the game's slid texture stands, which is the scroll times 1 less a texel's 3300 * 32 / 4095 units
// over 24 (the texture moves a little behind the scroll), so the track looks as it did on every frame the game
// draws. The pieces are at that place plus a whole number of widths, the one behind the scroll, the one under it and
// the one ahead; piece n always the same of the three (n modulo 3), so when the scroll passes half a width only the
// one left behind moves, three widths on to the front. Its texture repeats every half width, so in the one frame
// the renderer draws it halfway there, one and a half widths on, it lies on the others with the same texture. The
// game's own piece is placed through the object, whose position the game gives the model after this (and takes
// back from the scroll at the next frame's start); us.toml's hook calls this as the frame function returns. The
// copies are made with the trees' (widescreen_piranhas_trees_copied).
#define PIRANHAS_GROUND_WIDTH 3300.0f
#define PIRANHAS_GROUND_TEXEL (3300.0f * 32.0f / 4095.0f)
#define PIRANHAS_GROUND_SLIDE 24.0f

static s16 piranhas_ground_copies[2];

void widescreen_piranhas_ground_placed(omObjData* ground) {
    unk_ovl_2D_struct* own = &D_800F2B7C[ground->model[0]];
    f32 width = PIRANHAS_GROUND_WIDTH * ground->scale.x;
    f32 scroll = ground->trans.x;
    f32 texture = scroll * (1.0f - PIRANHAS_GROUND_TEXEL / PIRANHAS_GROUND_SLIDE);
    f32 under = (scroll - texture) / width;
    s32 nearest = (s32) (under < 0.0f ? under - 0.5f : under + 0.5f);
    s32 n;

    for (n = nearest - 1; n <= nearest + 1; n++) {
        s32 piece = ((n % 3) + 3) % 3;
        f32 x = texture + width * n;
        unk_ovl_2D_struct* copy;

        if (piece == 0) {
            ground->trans.x = x;
            continue;
        }
        if (piranhas_ground_copies[piece - 1] < 0) {
            continue;
        }
        copy = &D_800F2B7C[piranhas_ground_copies[piece - 1]];
        copy->unk_24 = x;
        copy->unk_28 = own->unk_28;
        copy->unk_2C = own->unk_2C;
        copy->unk_30 = own->unk_30;
        copy->unk_34 = own->unk_34;
        copy->unk_38 = own->unk_38;
        copy->unk_3C = ground->scale.x;
        copy->unk_40 = own->unk_40;
        copy->unk_44 = own->unk_44;
    }
}

// Its 14 trees and bushes along the back of the track, forms 1 to 14 of the same object, which the game keeps within
// the track's scroll plus or minus 1500: each frame (func_800FAEE8_PiranhasPursuit's loop at 0x800FAFA8) it moves one
// that has fallen behind the scroll minus 1500 on by 3000, so they repeat every 3000. With the camera aimed up to 300
// behind the scroll, a picture wider than about 2:1 reached past the ring's left end, the jungle's 2D backdrop alone
// beyond it. A copy of each a ring's width to its left and one to its right, placed each frame where the game's own one
// is, carries them on as they repeat, to the scroll plus or minus 4500, past a 32:9 picture's edges. us.toml's hooks
// call these once the setup (func_800FA878_PiranhasPursuit) has made the 14, and after the frame's loop has moved them.
// At 4:3 the copies are out of the view. They and the ground's two take 30 of the game's 128 forms, of which the
// minigame uses 92.
#define PIRANHAS_TREES 14
#define PIRANHAS_RING 3000.0f

static s16 piranhas_copies[PIRANHAS_TREES][2];
static s32 piranhas_tree_wrap[PIRANHAS_TREES];
static f32 piranhas_tree_last_x[PIRANHAS_TREES];
static f32 piranhas_tree_rot_y[PIRANHAS_TREES];
static s32 piranhas_tree_slot_n[PIRANHAS_TREES][3];

// The jungle's 2D backdrop (below, widescreen_piranhas_backdrop), reset with the copies as the minigame starts.
static s32 piranhas_backdrop_known;
static s32 piranhas_backdrop_swapped;
static f32 piranhas_backdrop_last;
void recomp_hud_sprite_nudge(void* sprite, s32 quarters, s32 fresh);

void widescreen_piranhas_trees_copied(omObjData* object) {
    u8* entries = *(u8**) 0x80101124;
    s32 i;
    s32 side;

    for (i = 0; i < PIRANHAS_TREES; i++) {
        unk_ovl_2D_struct* own = &D_800F2B7C[object->model[1 + i]];
        for (side = 0; side < 2; side++) {
            piranhas_copies[i][side] = func_80023FC8(object->model[1 + i]);
        }
        piranhas_tree_wrap[i] = 0;
        piranhas_tree_last_x[i] = (entries != NULL) ? *(f32*) (entries + i * 0x3C + 0x10) : own->unk_24;
        piranhas_tree_rot_y[i] = own->unk_34;
        piranhas_tree_slot_n[i][0] = -999;
        piranhas_tree_slot_n[i][1] = -999;
        piranhas_tree_slot_n[i][2] = -999;
    }
    for (side = 0; side < 2; side++) {
        piranhas_ground_copies[side] = func_80023FC8(object->model[0]);
    }
    piranhas_backdrop_known = FALSE;
    piranhas_backdrop_swapped = FALSE;
    recomp_hud_sprite_nudge(0, 0, 0);
}

void widescreen_piranhas_trees(omObjData* object) {
    u8* entries = *(u8**) 0x80101124;
    f32 center_x = object->trans.x - 150.0f;
    s32 i;

    if (entries == NULL) {
        return;
    }

    for (i = 0; i < PIRANHAS_TREES; i++) {
        unk_ovl_2D_struct* own = &D_800F2B7C[object->model[1 + i]];
        f32 game_x = *(f32*) (entries + i * 0x3C + 0x10);
        f32 game_z = *(f32*) (entries + i * 0x3C + 0x18);
        f32 delta = game_x - piranhas_tree_last_x[i];
        f32 base_x;
        f32 under;
        s32 nearest;
        s32 n;

        if (delta > 1500.0f) {
            piranhas_tree_wrap[i]++;
        } else if (delta < -1500.0f) {
            piranhas_tree_wrap[i]--;
        }
        piranhas_tree_last_x[i] = game_x;

        base_x = game_x - (f32) piranhas_tree_wrap[i] * PIRANHAS_RING;
        under = (center_x - base_x) / PIRANHAS_RING;
        nearest = (s32) (under < 0.0f ? under - 0.5f : under + 0.5f);

        for (n = nearest - 1; n <= nearest + 1; n++) {
            s32 slot = ((n % 3) + 3) % 3;
            f32 world_x = base_x + (f32) n * PIRANHAS_RING;
            unk_ovl_2D_struct* target;
            s32 wrapped = (piranhas_tree_slot_n[i][slot] != -999) && (piranhas_tree_slot_n[i][slot] != n);

            piranhas_tree_slot_n[i][slot] = n;

            if (slot == 0) {
                target = own;
            } else {
                if (piranhas_copies[i][slot - 1] < 0) {
                    continue;
                }
                target = &D_800F2B7C[piranhas_copies[i][slot - 1]];
                target->unk_20 = own->unk_20;
                target->unk_48 = own->unk_48;
                target->unk_28 = own->unk_28;
                target->unk_30 = own->unk_30;
                target->unk_38 = own->unk_38;
                target->unk_3C = own->unk_3C;
                target->unk_40 = own->unk_40;
                target->unk_44 = own->unk_44;
            }
            // Each copy a little apart in depth, and turned a third round on the frame its slot moves a ring on, so
            // RT64 pairs no copy with another's place nor with its own of the frame before, and slides none across.
            target->unk_2C = game_z + (f32) (i * 3 + slot) * 0.2f;
            target->unk_34 = piranhas_tree_rot_y[i] + (wrapped ? 120.0f : 0.0f);
            target->unk_24 = world_x;
        }
    }
}

// The jungle's 2D backdrop behind the trees is two sprite groups (D_80101128_PiranhasPursuit), each one picture 320
// wide, stretched over the window like the game's other full-screen pictures. The frame function places the first at
// x and the second at x + 320, x a float kept within -320 to 0 that falls about 1.5 a frame (0x800FB4FC on), each at
// the whole pixel (trunc). So at a display rate above the game's 30 it stepped 2, 1, 2, 1 pixels a frame, which the
// renderer's in-between frames carried on unevenly, a jitter; and as x passed -320 and was put back by 320, both
// pictures jumped by 320 at once and the renderer, taking each for the other moved, slid them across the window for a
// frame, a flicker. us.toml's hook calls this there with x: it gives the game back the groups to draw, the two swapped
// each time x is put back, so the picture on the window carries straight on and only the one past its edge jumps,
// asks the engine to mark that one as new (recomp_hud_sprite_nudge, so it isn't slid), and to shift both pictures'
// texels by the part of a pixel below x in quarter pixels, their rectangles staying on whole pixels, which is where
// the renderer draws them in the game's frames (a part that rounds to four quarters is the next whole pixel at none);
// the hook then gives the game that whole pixel, so the two still meet.
static s16 piranhas_backdrop_order[2];
extern s16 D_80101128_PiranhasPursuit[2];
extern u8* D_800EE330[];

// The x it is placed by: the game's is where the camera is heading (f22 plus D_801012D4, the x it also hands
// func_800F6C78_PiranhasPursuit), a little ahead of Center.x, where the camera is. A 4:3 picture keeps the game's, as
// the console draws it; a wider one takes Center.x.
f32 widescreen_piranhas_backdrop_basis(f32 x) {
    if (mp_play_aspect_ratio() * (3.0f / 4.0f) <= 1.001f) {
        return x;
    }
    return Center.x;
}

s16* widescreen_piranhas_backdrop(f32 x) {
    s32 fresh = -1;
    s32 whole = (s32) x;
    s32 quarters;
    s32 i;

    if (piranhas_backdrop_known && (x > piranhas_backdrop_last + 160.0f)) {
        piranhas_backdrop_swapped = !piranhas_backdrop_swapped;
        fresh = 1;
    } else if (piranhas_backdrop_known && (x < piranhas_backdrop_last - 160.0f)) {
        piranhas_backdrop_swapped = !piranhas_backdrop_swapped;
        fresh = 0;
    }
    piranhas_backdrop_known = TRUE;
    piranhas_backdrop_last = x;
    piranhas_backdrop_order[0] = D_80101128_PiranhasPursuit[piranhas_backdrop_swapped ? 1 : 0];
    piranhas_backdrop_order[1] = D_80101128_PiranhasPursuit[piranhas_backdrop_swapped ? 0 : 1];

    if ((f32) whole > x) {
        whole--;
    }
    quarters = (s32) ((x - (f32) whole) * 4.0f + 0.5f);
    if (quarters == 4) {
        quarters = 0;
        whole++;
    }
    for (i = 0; i < 2; i++) {
        u8* group = (piranhas_backdrop_order[i] < 0) ? NULL : D_800EE330[piranhas_backdrop_order[i]];

        if (group == NULL) {
            continue;
        }
        recomp_hud_sprite_nudge(*(void**) (group + 0xC), quarters, fresh == i);
    }
    return piranhas_backdrop_order;
}

// Its obstacles, the hanging vines, the logs and the boulders, 25 laid along the track (func_800FB5D4_PiranhasPursuit),
// are hidden by their frame function (func_800FBE00_PiranhasPursuit) while one is more than 1300 from the scroll, which
// at 4:3 is just past the picture's edges, so a wider picture showed them appear and vanish inside it. us.toml's hook
// gives that test this reach instead, the 1300 as many times longer as the picture is wider than 4:3: the view at the
// obstacles' depth widens by that much on each side, the camera's aim behind the scroll with it, so they come and go
// past the wider picture's edges, and at 4:3 the game's own 1300.
f32 widescreen_piranhas_obstacle_reach(void) {
    return 1300.0f * mp_play_aspect_ratio() * (3.0f / 4.0f);
}

// Its rain: 64 drops falling across the view, each set going at a random x 1400 wide round 100, as the drops start and
// as each falls out of the view (func_800FCABC_PiranhasPursuit and func_800FCE78_PiranhasPursuit), and drawn as
// lines (G_LINE3D, func_800FC9C4_PiranhasPursuit), which CMakeLists.txt's RT64_DRAW_LINES draws. A picture wider than
// 4:3 had rain only in its 4:3 middle; us.toml's hooks call this as each drop's x is stored, and spread it as far
// round 100 as the picture is wider than 4:3.
f32 widescreen_piranhas_rain_x(f32 x) {
    f32 wider = mp_play_aspect_ratio() * (3.0f / 4.0f);

    if (wider <= 1.0f) {
        return x;
    }
    return 100.0f + (x - 100.0f) * wider;
}

// Bobsled Run's racers on the progress bar between its two views: each frame func_800F6F20_BobsledRun places each
// team's three sprite groups at x = its progress (a float, 0 to 1, D_800FF2A8_BobsledRun's first word for the one
// team and the same 0x48 on for the other) times 262 plus 20, its start mark (the groups at 0x800FFADA, y 0x68 and
// 0x6C) at x - 2 and its two heads (the s16s at 0x24 and 0x26 of the team's 0x48) at x + 12 and x + 2, each at the
// whole pixel (trunc). A racer crosses the bar in about a minute, a pixel every two to four game frames, so at a
// display rate above the game's 30 they stood still for frames and then slid a pixel, which the bar, stretched over a
// wider picture, made a third more: a step every few game frames, while the views below them moved on every frame.
// us.toml's hook calls this after the game has placed them: it asks the engine to draw each one's texels the part of
// a pixel below its x further right, in quarter pixels (recomp_hud_sprite_nudge), their rectangles staying on whole
// pixels, so a racer moves a quarter pixel at a time with its progress.
typedef struct {
    f32 progress;
    u8 unk_04[0x20];
    s16 heads[2];
    u8 unk_28[0x20];
} BobsledTeam;

extern BobsledTeam D_800FF2A8_BobsledRun[2];
// Slot Machine's name at this address, which is Bobsled Run's start marks' groups in its overlay.
extern s16 D_800FFADA_SlotMachine[2];

static void widescreen_bobsled_nudge(s16 index, f32 x) {
    u8* group = (index < 0) ? NULL : D_800EE330[index];
    s32 whole = (s32) x;

    if ((group == NULL) || (x < 0.0f)) {
        return;
    }
    recomp_hud_sprite_nudge(*(void**) (group + 0xC), (s32) ((x - (f32) whole) * 4.0f + 0.5f), 0);
}

void widescreen_bobsled_racers(void) {
    s32 i;

    for (i = 0; i < 2; i++) {
        f32 x = D_800FF2A8_BobsledRun[i].progress * 262.0f + 20.0f;

        widescreen_bobsled_nudge(D_800FFADA_SlotMachine[i], x - 2.0f);
        widescreen_bobsled_nudge(D_800FF2A8_BobsledRun[i].heads[0], x + 12.0f);
        widescreen_bobsled_nudge(D_800FF2A8_BobsledRun[i].heads[1], x + 2.0f);
    }
}

// Limbo Dance (overlay 0x29)'s scenery along the course, the torches, the Toads, the bushes and the trees and ferns
// behind them, is 35 props (D_800FF220_LimboDance, made in func_800FA418_LimboDance), each a form of its own, which
// the game keeps within the course's scroll plus or minus 1050: each frame (func_800FB058_LimboDance's loop) it moves
// one that has fallen behind the scroll minus 1050 on by 2100, so they repeat every 2100. The camera follows the
// scroll, and a picture wider than 4:3 reached past the ring's ends, so props popped out at its left edge and in at its
// right as the players went on. A copy of each a ring's width away carries them on as they repeat: each prop has two
// places, its own x and that x 2100 on the camera's middle's other side (the middle taken as the course's x plus 130,
// LIMBO_CAMERA_AHEAD, where the camera looks as it follows the scroll), and the game's form and its copy each
// keep one of them. When the game moves a prop on by 2100 its new x is where its copy already stands, so the two swap
// forms' places only in name: whichever form already stands at a place stays there, and only the one that was out past
// the ring's far end goes on to the new other place (limbo_slot_x). A form that goes on by more than 500 in a frame is
// turned 180 degrees for that one frame, so the renderer's check for a form turned more than 75 degrees draws it where
// it is rather than sliding it across the picture from where it was (model_ids.cpp); the next frame turns it back. The
// copies of the 3 Toads (props 3 to 5) are set to play their drumming as the game's own are (func_80025EB4). One copy
// each is enough as long as the picture's half width at a prop's depth is under 2100. The 5 ferns in front of the
// course, 400 in front of it, have no copy (so near the camera the picture is narrower than the ring there at any
// width), but get the same turn when the game moves them on, so they don't slide across either. us.toml's hooks call
// these once the setup has made the props and after the frame's loop has moved them. The 30 copies take 30 of the
// game's 128 forms, of which the minigame uses 91.
#define LIMBO_PROPS 35
#define LIMBO_RING 2100.0f
#define LIMBO_CAMERA_AHEAD 130.0f
#define LIMBO_TORCH 2
#define LIMBO_TOAD_FIRST 3
#define LIMBO_TOAD_LAST 5
#define LIMBO_SPRITE_GROUP_BASE 0x004C4900u

typedef struct {
    /* 0x00 */ s16 kind; // 2 a torch, with its flame and two glows
    /* 0x02 */ char unk02[0x26];
    /* 0x28 */ Vec3f pos;
    /* 0x34 */ char unk34[0xC];
    /* 0x40 */ s16 model;
    /* 0x42 */ s16 sprite[3]; // a torch's flame and glows, in the minigame's sprites (below)
    /* 0x48 */ char unk48[0x18];
} LimboProp; // sizeof 0x60
extern LimboProp* D_800FF220_LimboDance;

// A torch's flame and its two glows are sprites of the minigame's own (D_80103298, a list of D_800FF1FC_LimboDance
// made in func_800FB93C_LimboDance, 16 long, the torches' 9 the only ones it uses), which the game moves to the torch
// as the torch moves on. The copies of the torches' have places of their own added to the end of the list, 9 more, so
// that the game's draw (func_800FE3CC_LimboDance) makes room for each's matrix: us.toml's hook asks for them as the
// list is made (widescreen_limbo_sprites). Until the torch's is there, and once it is gone, a copy is marked used and
// hidden (its first word not -1, LIMBO_SPRITE_HIDDEN), so the game never takes its place for a sprite of its own. As
// the draw starts (widescreen_limbo_sprites_placed) each copy is made its torch's sprite again, its display lists and
// vertices included, and the torch's own and the copy are put at the torch's two places (limbo_slot_x, above), so the
// flame stays with whichever form of the torch stands there. The game draws the sprites in one display list of its
// container form's (D_800FF218_LimboDance, built anew in one of 3 buffers, D_800FE9B0_LimboDance the one this frame),
// a matrix (G_MTX, 0xDA) and a call (0xDE) for each sprite in use in the list's order, then its end (0xDF). Its
// matrices have no ids of their own, so the renderer matched them by order, and a sprite shown or hidden, or moved on
// by 2100, slid another's flame across the picture. As the draw ends (widescreen_limbo_sprites_drawn) that list is
// copied into one of the patch's with each sprite's matrix and call in a matrix group of its own, by the sprite's
// place in the list, drawn where it is (not slid) in the frame it goes on by more than 500. The game frees a sprite's
// lists and vertices when it ends one (func_800FDE38_LimboDance: at the minigame's end, each), and those of a copy are
// its torch's, so us.toml's hook there turns a copy's away (widescreen_limbo_sprite_freed).
#define LIMBO_TORCHES 3
#define LIMBO_SPRITE_COPIES (LIMBO_TORCHES * 3)
#define LIMBO_SPRITE_MAX 32
#define LIMBO_SPRITE_DL_LENGTH 256
#define LIMBO_SPRITE_HIDDEN 0x20
#define LIMBO_SPRITE_WORDS (0x5C / 4)

typedef struct {
    /* 0x00 */ s32 list; // -1 when unused
    /* 0x04 */ char unk04[0x24];
    /* 0x28 */ u8 flags;
    /* 0x29 */ char unk29[0xF];
    /* 0x38 */ Vec3f pos;
    /* 0x44 */ char unk44[0x18];
} LimboSprite; // sizeof 0x5C
extern LimboSprite* D_80103298;
extern s32 D_800FF1FC_LimboDance; // the list's length
extern s32 D_800FF218_LimboDance; // the form whose display list draws the sprites
extern s32 D_800FE9B0_LimboDance; // which of its 3 display list buffers the frame builds
extern f32 D_800FE9B4_LimboDance; // taken for the course's x before its object is there

extern void func_80025EB4(s16, s32, s32);

static s16 limbo_copies[LIMBO_PROPS];
static f32 limbo_slot_x[LIMBO_PROPS][2];
static f32 limbo_base_yaw[LIMBO_PROPS];
static u8 limbo_slot_inited[LIMBO_PROPS];
static f32 limbo_sprite_prev_x[LIMBO_SPRITE_MAX];
static u8 limbo_sprite_x_inited[LIMBO_SPRITE_MAX];
static Gfx limbo_sprite_dl[3][LIMBO_SPRITE_DL_LENGTH];
static s32 limbo_sprites; // the list's own length, the copies' after it

s32 widescreen_limbo_sprites(s32 length) {
    s32 i;

    limbo_sprites = length & 0xFF;
    for (i = 0; i < LIMBO_SPRITE_MAX; i++) {
        limbo_sprite_x_inited[i] = 0;
    }
    return limbo_sprites + LIMBO_SPRITE_COPIES;
}

static void limbo_sprite_hidden(LimboSprite* sprite) {
    sprite->list = 0;
    sprite->flags = LIMBO_SPRITE_HIDDEN;
}

void widescreen_limbo_sprites_made(void) {
    s32 i;

    for (i = 0; i < LIMBO_SPRITE_COPIES; i++) {
        limbo_sprite_hidden(&D_80103298[limbo_sprites + i]);
    }
}

s32 widescreen_limbo_sprite_freed(s32 index) {
    s16 sprite = index;

    if (sprite >= limbo_sprites && sprite < limbo_sprites + LIMBO_SPRITE_COPIES) {
        limbo_sprite_hidden(&D_80103298[sprite]);
        return -1;
    }
    return index;
}

// Its course, the dirt track with the grass before and behind it, is the first model of the minigame's object (made in
// func_800FA418_LimboDance), which the game moves to the scroll each frame (func_800FB058_LimboDance gives the object
// the scroll as its x) and slides only the texture of (func_80027C1C), so its ends stand still in the picture. It is a
// little wider than a 16:9 picture: a wider one showed black under its back corners, and at 32:9 past the dirt's ends
// too, under the Toads and torches carried on there. A copy of it lies against each of its ends, placed each frame
// where the course is plus or minus its width (its vertices' x from end to end, times the object's x scale), and
// hidden and shown with it. The copies share its vertices (func_80023FC8 hands the copy the same model data), so they
// show the same slid texture as it slides. They take 2 more of the game's 128 forms: with the 30 above, 123 of them.
static omObjData* limbo_ground;
static s16 limbo_ground_copies[2];
static f32 limbo_ground_width;

static void limbo_ground_copied(omObjData* object) {
    unk2C0C0StructC0* data = D_800F2B7C[object->model[0]].unk_6C;
    unk2C0C0StructE0* buffer;
    s32 lo = 0x7FFF;
    s32 hi = -0x8000;
    s32 count;
    s32 v;
    s32 side;

    limbo_ground = NULL;
    if (data == NULL || data->unk_00 == NULL) {
        return;
    }
    buffer = data->unk_04 != NULL ? data->unk_04 : data->unk_08[0];
    if (buffer == NULL) {
        return;
    }
    count = skate_lava_vertices(data);
    for (v = 0; v < count; v++) {
        lo = buffer[v].unk_00 < lo ? buffer[v].unk_00 : lo;
        hi = buffer[v].unk_00 > hi ? buffer[v].unk_00 : hi;
    }
    if (hi <= lo) {
        return;
    }
    limbo_ground_width = (f32)(hi - lo);
    for (side = 0; side < 2; side++) {
        limbo_ground_copies[side] = func_80023FC8(object->model[0]);
    }
    limbo_ground = object;
}

static void limbo_ground_placed(void) {
    omObjData* ground = limbo_ground;
    unk_ovl_2D_struct* own;
    s32 side;

    if (ground == NULL) {
        return;
    }
    own = &D_800F2B7C[ground->model[0]];
    for (side = 0; side < 2; side++) {
        unk_ovl_2D_struct* copy;

        if (limbo_ground_copies[side] < 0) {
            continue;
        }
        copy = &D_800F2B7C[limbo_ground_copies[side]];
        copy->unk_20 = own->unk_20;
        copy->unk_24 = ground->trans.x + (side == 0 ? -1.0f : 1.0f) * limbo_ground_width * ground->scale.x;
        copy->unk_28 = ground->trans.y;
        copy->unk_2C = ground->trans.z;
        copy->unk_30 = own->unk_30;
        copy->unk_34 = own->unk_34;
        copy->unk_38 = own->unk_38;
        copy->unk_3C = ground->scale.x;
        copy->unk_40 = ground->scale.y;
        copy->unk_44 = ground->scale.z;
    }
}

void widescreen_limbo_scenery_copied(omObjData* object) {
    s32 i;

    limbo_ground_copied(object);
    for (i = 0; i < LIMBO_PROPS; i++) {
        LimboProp* prop = &D_800FF220_LimboDance[i];

        limbo_copies[i] = -1;
        limbo_slot_inited[i] = 0;
        limbo_base_yaw[i] = prop->model > 0 ? D_800F2B7C[prop->model].unk_34 : 0.0f;
        if (prop->model != 0 && prop->pos.z < 0.0f) {
            limbo_copies[i] = func_80023FC8(prop->model);
            if (i >= LIMBO_TOAD_FIRST && i <= LIMBO_TOAD_LAST && limbo_copies[i] >= 0) {
                func_80025EB4(limbo_copies[i], 2, 2);
            }
        }
    }
}

static f32 limbo_abs(f32 v) {
    return v < 0.0f ? -v : v;
}

// Turning an off-screen teleporting form by 180 degrees for 1 tick triggers model_ids.cpp's >75-degree turn check
// (far == true -> G_EX_COMPONENT_SKIP) without altering scale, visibility, or submodule code.
static void limbo_form_placed(s16 src_idx, s16 dst_idx, f32 base_yaw, f32 x, s32 jumped) {
    unk_ovl_2D_struct* src;
    unk_ovl_2D_struct* dst;

    if (src_idx <= 0 || dst_idx < 0) {
        return;
    }
    src = &D_800F2B7C[src_idx];
    dst = &D_800F2B7C[dst_idx];
    if (dst_idx != src_idx) {
        dst->unk_28 = src->unk_28;
        dst->unk_2C = src->unk_2C;
        dst->unk_30 = src->unk_30;
        dst->unk_38 = src->unk_38;
        dst->unk_3C = src->unk_3C;
        dst->unk_40 = src->unk_40;
        dst->unk_44 = src->unk_44;
    }
    dst->unk_24 = x;
    dst->unk_34 = jumped ? (base_yaw + 180.0f) : base_yaw;
}

void widescreen_limbo_sprites_placed(void) {
    s32 torch = 0;
    s32 i;
    s32 k;
    s32 w;

    if (D_800FF220_LimboDance == NULL || D_80103298 == NULL) {
        return;
    }
    for (i = 0; i < LIMBO_PROPS && torch < LIMBO_TORCHES; i++) {
        LimboProp* prop = &D_800FF220_LimboDance[i];

        if (prop->kind != LIMBO_TORCH) {
            continue;
        }
        for (k = 0; k < 3; k++) {
            s16 idx = prop->sprite[k];
            LimboSprite* copy = &D_80103298[limbo_sprites + torch * 3 + k];

            if (limbo_copies[i] < 0 || !limbo_slot_inited[i] || idx < 0 || idx >= limbo_sprites ||
                D_80103298[idx].list == -1) {
                limbo_sprite_hidden(copy);
                continue;
            }
            for (w = 0; w < LIMBO_SPRITE_WORDS; w++) {
                ((u32*)copy)[w] = ((u32*)&D_80103298[idx])[w];
            }
            D_80103298[idx].pos.x = limbo_slot_x[i][0];
            copy->pos.x = limbo_slot_x[i][1];
        }
        torch++;
    }
}

void widescreen_limbo_sprites_drawn(void) {
    s32 container = D_800FF218_LimboDance;
    s32 buf = D_800FE9B0_LimboDance;
    s32 total = D_800FF1FC_LimboDance;
    Gfx* src;
    Gfx* dst;
    s32 active[LIMBO_SPRITE_MAX];
    s32 active_count = 0;
    s32 draw_idx = 0;
    s32 s;

    if (container <= 0 || buf < 0 || buf >= 3 || total <= 0) {
        return;
    }
    if (D_800F2B7C[container].unk_6C == NULL || D_800F2B7C[container].unk_6C->unk_00 == NULL) {
        return;
    }
    src = (Gfx*)D_800F2B7C[container].unk_6C->unk_00[0];
    if (src == NULL) {
        return;
    }
    for (s = 0; s < total && s < LIMBO_SPRITE_MAX; s++) {
        if (D_80103298[s].list != -1 && (D_80103298[s].flags & LIMBO_SPRITE_HIDDEN) == 0) {
            active[active_count++] = s;
        }
    }

    dst = limbo_sprite_dl[buf];
    gEXEnable(dst++);
    while (1) {
        u32 w0 = src->words.w0;
        u32 w1 = src->words.w1;
        u8 op = (u8)(w0 >> 24);
        src++;

        // A sprite's matrix and call take 5 commands here (its group's 2, the two, and the group's end): a list that
        // would not fit, or has no end, is left the game's own.
        if (dst + 5 > limbo_sprite_dl[buf] + LIMBO_SPRITE_DL_LENGTH) {
            return;
        }

        if (op == 0xDA && draw_idx < active_count) {
            s32 slot = active[draw_idx++];
            f32 cur_x = D_80103298[slot].pos.x;
            s32 jumped = limbo_sprite_x_inited[slot] && (limbo_abs(cur_x - limbo_sprite_prev_x[slot]) > 500.0f);
            u8 pos_mode = jumped ? G_EX_COMPONENT_SKIP : G_EX_COMPONENT_INTERPOLATE;
            u8 rot_mode = jumped ? G_EX_COMPONENT_SKIP : G_EX_COMPONENT_AUTO;
            limbo_sprite_prev_x[slot] = cur_x;
            limbo_sprite_x_inited[slot] = 1;

            gEXMatrixGroup(dst, LIMBO_SPRITE_GROUP_BASE + (u32)slot, G_EX_INTERPOLATE_DECOMPOSE, G_EX_PUSH,
                           G_MTX_MODELVIEW, pos_mode, rot_mode, rot_mode, rot_mode, rot_mode,
                           G_EX_COMPONENT_SKIP, G_EX_COMPONENT_AUTO, G_EX_ORDER_LINEAR, G_EX_EDIT_NONE,
                           G_EX_ASPECT_AUTO, G_EX_COMPONENT_SKIP, G_EX_COMPONENT_AUTO);
            dst += 2;
            dst->words.w0 = w0;
            dst->words.w1 = w1;
            dst++;
            if ((src->words.w0 >> 24) == 0xDE) {
                *dst++ = *src++;
            }
            gEXPopMatrixGroup(dst++, G_MTX_MODELVIEW);
            continue;
        }

        dst->words.w0 = w0;
        dst->words.w1 = w1;
        dst++;
        if (op == 0xDF) {
            break;
        }
    }
    D_800F2B7C[container].unk_6C->unk_00[0] = limbo_sprite_dl[buf];
}

void widescreen_limbo_scenery(void) {
    f32 center = (limbo_ground != NULL ? limbo_ground->trans.x : D_800FE9B4_LimboDance) + LIMBO_CAMERA_AHEAD;
    s32 i;

    for (i = 0; i < LIMBO_PROPS; i++) {
        LimboProp* prop = &D_800FF220_LimboDance[i];
        f32 px = prop->pos.x;
        f32 other_x;
        f32 target0;
        f32 target1;
        s32 jump0 = 0;
        s32 jump1 = 0;

        // Foreground ferns (z > 0) have no widescreen copy; skip RT64 interpolation when they wrap +2100 off-screen.
        if (limbo_copies[i] < 0) {
            if (prop->model > 0) {
                if (!limbo_slot_inited[i]) {
                    limbo_slot_inited[i] = 1;
                } else {
                    jump0 = limbo_abs(px - limbo_slot_x[i][0]) > 500.0f;
                }
                limbo_slot_x[i][0] = px;
                limbo_form_placed(prop->model, prop->model, limbo_base_yaw[i], px, jump0);
            }
            continue;
        }

        other_x = px < center ? px + LIMBO_RING : px - LIMBO_RING;
        if (!limbo_slot_inited[i]) {
            target0 = px;
            target1 = other_x;
            limbo_slot_inited[i] = 1;
        } else if (limbo_abs(px - limbo_slot_x[i][0]) < 100.0f || limbo_abs(other_x - limbo_slot_x[i][1]) < 100.0f) {
            target0 = px;
            target1 = other_x;
            jump0 = limbo_abs(target0 - limbo_slot_x[i][0]) > 500.0f;
            jump1 = limbo_abs(target1 - limbo_slot_x[i][1]) > 500.0f;
        } else {
            target0 = other_x;
            target1 = px;
            jump0 = limbo_abs(target0 - limbo_slot_x[i][0]) > 500.0f;
            jump1 = limbo_abs(target1 - limbo_slot_x[i][1]) > 500.0f;
        }
        limbo_slot_x[i][0] = target0;
        limbo_slot_x[i][1] = target1;

        limbo_form_placed(prop->model, prop->model, limbo_base_yaw[i], target0, jump0);
        limbo_form_placed(prop->model, limbo_copies[i], limbo_base_yaw[i], target1, jump1);
    }
    limbo_ground_placed();
}

// Musical Mushroom (overlay 0x0B)'s floor, the grass and the sand ring the players run round on, is one model, its
// stage object's (file 0x1D0000, made in func_800F9D70_MusicalMushroom), a square about 2880 wide on the origin. The
// camera's settled view looks down past the square's left and right sides at the top of a picture wider than 4:3, and its
// opening turn round the stage past its edges, where the frame's clear showed black. Widening the floor would take the
// sand ring out from under the players and the mushrooms with it, so it keeps its size, and a copy of it lies beside
// each of its sides and corners, the grass going on at its own scale. Each copy is turned half round, so that a corner's
// meets the floor as its mirror image across both edges and a side's meets it with the floor's opposite edge, whose
// grass and shading are closer to its own than the edge a copy not turned would bring (a mirrored copy, with a scale
// below 0, is not drawn). They are a little lower than the floor, so that the game's own floor is the one drawn where
// they overlap, and each copy's sand ring is over 2200 from the middle, past what the camera sees. us.toml's hook calls
// this once the setup has made the floor; nothing moves them after. They take 8 of the game's 128 forms, of which the
// minigame uses 88.
#define MUSHROOM_FLOOR_STEP 2874.0f
#define MUSHROOM_FLOOR_BELOW 2.0f

void widescreen_musical_floor(omObjData* stage) {
    s32 x;
    s32 z;

    for (x = -1; x <= 1; x++) {
        for (z = -1; z <= 1; z++) {
            s16 copy;

            if (x == 0 && z == 0) {
                continue;
            }
            copy = func_80023FC8(stage->model[0]);
            if (copy < 0) {
                continue;
            }
            D_800F2B7C[copy].unk_24 = x * MUSHROOM_FLOOR_STEP;
            D_800F2B7C[copy].unk_28 = -MUSHROOM_FLOOR_BELOW;
            D_800F2B7C[copy].unk_2C = z * MUSHROOM_FLOOR_STEP;
            D_800F2B7C[copy].unk_34 = 180.0f; // its turn about the up axis, in degrees
        }
    }
}

// The stone tower of Hot Bob-omb (overlay 0x07, file 0x190000), Bash 'n' Cash (0x10, the same file) and Grab Bag (0x1C,
// file 0x2F000C, the same tower's shape) is an octagon 732 from its middle to each corner, with a floor and walls 3500
// high on its five far sides only, from 112.5 degrees left of straight back to 112.5 right. The camera stands outside the
// octagon on its near side (Hot Bob-omb's at (193, 1093, 1069) about a tower at z -100, almost in the plane of the
// missing near left side), so a picture wider than 4:3 looks past the ends of the side walls and the floor's near
// edges, at the frame's clear: at 16:9, 44% of the band left of 4:3 in Hot Bob-omb, and about a fifth of each side's in
// Bash 'n' Cash. No wall can go on round the near sides, which the camera sees edge on or from behind, so a copy of the
// whole tower is laid under it, as much wider in x and in z as the window is wider than 4:3, and a little more
// (TOWER_SPARE): its walls are further out than the tower's, behind them where both are seen, and its floor lower,
// under it, so that the game's tower is drawn as before and the copy only past its walls' ends and its floor's edges.
// Stretching the tower itself would have moved its walls away from Bowser's door (a model apart) and widened the bricks
// inside 4:3. The copy's scale is the window's when the minigame starts. us.toml's hooks call this at the end of each
// one's setup, with the object and the slot of its tower; nothing moves the tower, nor the copy, after. It takes one of
// the game's 128 forms.
#define TOWER_SPARE 1.1f
#define TOWER_BELOW 4.0f

void widescreen_tower(omObjData* room, s32 slot) {
    f32 times = mp_play_aspect_ratio() * TOWER_SPARE / (4.0f / 3.0f);
    s16 copy;

    if (times <= TOWER_SPARE) {
        return;
    }
    copy = func_80023FC8(room->model[slot]);
    if (copy < 0) {
        return;
    }
    D_800F2B7C[copy].unk_24 = room->trans.x;
    D_800F2B7C[copy].unk_28 = room->trans.y - TOWER_BELOW;
    D_800F2B7C[copy].unk_2C = room->trans.z;
    D_800F2B7C[copy].unk_3C = times;
    D_800F2B7C[copy].unk_40 = 1.0f;
    D_800F2B7C[copy].unk_44 = times;
}

// The seas and fields of short_scenes that are widened in x as they are made, so that they reach a wide window's edges
// (stage_widened, which moves the scene's widest out with them): a sea or a field with nothing standing at
// its edges, which reads the same wider. A room's walls, a stage built for 4:3 and a painted backdrop keep their cap, and
// so does Ground Pound's forest floor, whose texture showed smeared stretched that far, bare of the trees past the
// middle, Flower Shower's field, whose rocky rim around the pond showed stretched with it, and Tightrope Treachery's sea,
// which keeps its width whatever its object's or its model's scale. us.toml's hooks call these in each one's setup, once
// the stage is made; the game never writes these scales again.
// How many times wider a stage measured to reach `widest` is made, as lib/mario-party-engine's
// board_back_stage_widened works it out (a tenth more than the picture, for a camera that turns a little), but from the
// picture's shape the game plays by, as the scale is game state.
#define STAGE_SPARE 1.1f

static f32 stage_widened(f32 widest) {
    f32 times = mp_play_aspect_ratio() * STAGE_SPARE / widest;

    if (times < 1.0f) {
        times = 1.0f;
    }
    board_back_scene_widest(widest * times);
    return times;
}

static void widen_object(omObjData* object, f32 widest) {
    object->scale.x *= stage_widened(widest);
}

static void widen_model(s16 model, f32 widest) {
    D_800F2B7C[model].unk_3C *= stage_widened(widest);
}

// Hammer Drop's sea, a grid of 6x6 squares the game builds in code (func_800FA2E0_HammerDrop) from x -2400 to 2400.
void widescreen_hammer_sea(s16 model) {
    widen_model(model, 1.65f);
}

// Bumper Balls' sea, a grid built the same way (func_800FB2EC_BumperBalls) from x -1200 to 1200, the island apart.
void widescreen_bumper_sea(s16 model) {
    widen_model(model, 1.6f);
}

// Mushroom Mixup's sea, its first model (file 0x2C0003), whose texture the game scrolls.
void widescreen_mushroom_sea(omObjData* sea) {
    widen_object(sea, 1.55f);
}

// Platform Peril (overlay 0x18): a platform that has fallen away is parked by its frame function
// (func_800F8220_PlatformPeril or func_800F87A0_PlatformPeril), once it has fallen past y -5000, at (-5000, -5000,
// -5000) and still drawn, which the camera, looking down the path from above, has just past the bottom left of a 4:3
// picture. A wider one showed the parked platforms popping in and out at its bottom left as the camera swayed.
// us.toml's hooks call this at the end of both, with the platform's object: a parked platform's models hidden, as
// the game hides the players it parks once they fall. Only its models parked with it, within a few hundred units of
// that spot (its side piece sits beside it): one of the object's slots names the sky, which stays at the origin,
// and hiding every slot's model hid the sky too.
#define PLATFORM_PARKED -5000.0f
#define PLATFORM_PARKED_NEAR 1000.0f

static s32 platform_parked_near(f32 at) {
    return at > PLATFORM_PARKED - PLATFORM_PARKED_NEAR && at < PLATFORM_PARKED + PLATFORM_PARKED_NEAR;
}

void widescreen_platform_parked(omObjData* platform) {
    s32 i;

    if (platform->trans.x != PLATFORM_PARKED || platform->trans.y != PLATFORM_PARKED ||
        platform->trans.z != PLATFORM_PARKED) {
        return;
    }
    for (i = 0; i < platform->mdlcnt; i++) {
        s16 index = platform->model[i];
        unk_ovl_2D_struct* model;

        if (index < 0) {
            continue;
        }
        model = &D_800F2B7C[index];
        if (platform_parked_near(model->unk_24) && platform_parked_near(model->unk_28) &&
            platform_parked_near(model->unk_2C)) {
            func_800258EC(index, 4, 4);
        }
    }
}

// A board's characters and props (the players, a Koopa by the path) are hidden once they're off the
// screen: func_8003DE60 (src/3E560.c) projects each one's place onto the 320 by 240 screen, the board's pan and all
// (func_8004B730), and hides its models past X 370 or -50, Y 290 or -20, 4:3's edges and 50 units more, so that one
// whose middle has just left the screen still shows the half of it that hasn't. A wider picture reaches past 4:3's
// sides by 120 times its aspect less 160 units (53 at 16:9), so one was hidden while it still showed at the window's
// sides, a third of a Koopa there one frame and nothing the next. us.toml's hook calls this with the projected place
// between the projection and the test: its X moved toward the middle by as far as the window reaches past 4:3's
// edges, so it is hidden 50 units past the window's, and at 4:3 left where it was. Not past the middle, which the test
// never hides.
void widescreen_board_shown(f32* screen) {
    f32 past = 120.0f * mp_play_aspect_ratio() - 160.0f;

    if (past <= 0.0f) {
        return;
    }
    if (screen[0] > 160.0f) {
        screen[0] = (screen[0] - past > 160.0f) ? screen[0] - past : 160.0f;
    } else {
        screen[0] = (screen[0] + past < 160.0f) ? screen[0] + past : 160.0f;
    }
}

// Mushroom Mixup's Bloopers: a player who falls in is dragged off by one (func_800FB238_MushroomMixup, its frame
// function, one each of two objects), which swims out to the side the player fell on and is hidden with the player
// once past x 1000 or -1000, just off a 4:3 picture's edge: in a wider one both vanished in the sea short of the
// window's sides. us.toml's hook calls this where the game has measured that, with the Blooper object, its player and
// whether it is past 1000 (the game's own answer): the player's bit in D_800FC8A0, which the mushrooms and the round
// wait on to go on, is cleared there as the game would, and the Blooper and the player are hidden only once past the
// game's 1000 as many times farther out as the picture is wider than 4:3. A Blooper is the game's to give again once
// hidden, so while another player who fell in waits for one (a bit in D_800FC9A0, which a Blooper clears as it takes
// its player) it is hidden at 1000, as the game does, and that player's drag starts no later than before.
extern u16 D_800FC8A0_MushroomMixup;
extern u16 D_800FC9A0_MushroomMixup;

s32 widescreen_blooper_gone(omObjData* blooper, s32 player, s32 past_4x3) {
    f32 edge = 1000.0f * mp_play_aspect_ratio() * (3.0f / 4.0f);

    if (!past_4x3) {
        return 0;
    }
    D_800FC8A0_MushroomMixup &= ~(1 << player);
    return (D_800FC9A0_MushroomMixup != 0) || (blooper->trans.x >= edge) || (blooper->trans.x <= -edge);
}

// Skateboard Scamper (overlay 0x16)'s lava is one model, the camera's object's (file 0x280007, made in
// func_800F8158_SkateBoardSkamper): a flat square 1500 wide on y 0, in 7 strips of one display list, that the game keeps
// at x -600 and moves down the course with the players, its texture sliding. At 4:3 its edges are just past the
// picture's; a wider picture showed black past them, the frame's clear: at the top left beside the start's ramp as
// READY and GO show, and at the top right beyond its far corner as the players go on. The bridge, the start and the
// goal are models of their own, and the lava's square is laid under them. us.toml's hook calls this once the setup has
// made it: the square larger in x and z by 3 times what the picture is wider than 4:3 by (twice its size at 16:9, 6
// times at 32:9), and its vertices' texture coordinates as many times further from their middle, so its lava keeps the
// size it had as it reaches the wider picture's corners. The vertices are in each of the model's buffers (it repeats one in every
// slot); a coordinate stays inside the 16 bits it is kept in, the square no larger than that allows. At 4:3 it keeps
// its size.
//
// The times are a whole number, the next one up (3 at 1.9:1, a 4096x2160 window). Each of the square's 6x6 tiles has
// texture coordinates of its own, 0 to 42.7 texels across it, and a tile's edge meets its neighbour's 32 texels on, one
// whole repeat of the 32x32 lava, so the pattern runs on across it. Scaled 2.27 times, that step was 72.5 texels, and at
// every tile's edge the lava's pattern broke off in a straight line, a grid of seams across the lava.
#define SKATE_LAVA_MORE 3.0f
#define SKATE_LAVA_LIST_LONGEST 128
#define CMD_VTX_SKATE 0x01u
#define CMD_ENDDL_SKATE 0xDFu

static f32 skate_lava_factor(void) {
    f32 k = 1.0f + SKATE_LAVA_MORE * (mp_play_aspect_ratio() * (3.0f / 4.0f) - 1.0f);

    // 16:9's 2 may come out a hair over 2 in floats: that is still 2.
    return k <= 1.001f ? 1.0f : (f32)((s32)(k - 0.001f) + 1);
}

// The number of vertices the model's lists draw from, the highest G_VTX's first and count.
static s32 skate_lava_vertices(unk2C0C0StructC0* data) {
    s32 most = 0;
    s32 i;
    s32 c;

    for (i = 0; i < 8; i++) {
        u32* list = (u32*)data->unk_00[i];

        if (((u32)list >> 24) != 0x80) {
            break;
        }
        for (c = 0; c < SKATE_LAVA_LIST_LONGEST && (list[c * 2] >> 24) != CMD_ENDDL_SKATE; c++) {
            u32 w0 = list[c * 2];

            if ((w0 >> 24) == CMD_VTX_SKATE) {
                s32 last = (s32)((list[c * 2 + 1] & 0xFFFFFF) / sizeof(unk2C0C0StructE0)) + (s32)((w0 >> 12) & 0xFF);

                if (last > most) {
                    most = last;
                }
            }
        }
    }
    return most;
}

void widescreen_skate_lava(omObjData* camera) {
    unk_ovl_2D_struct* lava = &D_800F2B7C[camera->model[0]];
    unk2C0C0StructC0* data = lava->unk_6C;
    f32 k = skate_lava_factor();
    s32 count;
    s32 i;
    s32 j;
    s32 v;
    s32 axis;

    if (k <= 1.0f || data == NULL || data->unk_00 == NULL) {
        return;
    }
    count = skate_lava_vertices(data);
    // The texture coordinates' middles, and the most k can be with each still inside 16 bits.
    for (i = 0; i < ARRAY_COUNT(data->unk_08); i++) {
        unk2C0C0StructE0* buffer = data->unk_08[i];

        if (buffer == NULL) {
            continue;
        }
        for (axis = 0; axis < 2; axis++) {
            s32 lo = 0x7FFF;
            s32 hi = -0x8000;
            f32 middle;
            f32 half;

            for (v = 0; v < count; v++) {
                s16 st = axis == 0 ? buffer[v].unk_08 : buffer[v].unk_0A;

                lo = st < lo ? st : lo;
                hi = st > hi ? st : hi;
            }
            middle = (lo + hi) * 0.5f;
            half = (hi - lo) * 0.5f;
            // Down to a whole number, as skate_lava_factor's.
            if (half > 0.0f && (32767.0f - (middle < 0.0f ? -middle : middle)) / half < k) {
                k = (f32)(s32)((32767.0f - (middle < 0.0f ? -middle : middle)) / half);
            }
        }
    }
    if (k <= 1.0f) {
        return;
    }
    for (i = 0; i < ARRAY_COUNT(data->unk_08); i++) {
        unk2C0C0StructE0* buffer = data->unk_08[i];

        if (buffer == NULL) {
            continue;
        }
        for (j = 0; j < i; j++) {
            if (data->unk_08[j] == buffer) {
                break;
            }
        }
        if (j < i) {
            continue;
        }
        for (axis = 0; axis < 2; axis++) {
            s32 lo = 0x7FFF;
            s32 hi = -0x8000;
            s32 middle;

            for (v = 0; v < count; v++) {
                s16 st = axis == 0 ? buffer[v].unk_08 : buffer[v].unk_0A;

                lo = st < lo ? st : lo;
                hi = st > hi ? st : hi;
            }
            // In whole units, so every two coordinates end exactly k times as far apart.
            middle = (lo + hi) / 2;
            for (v = 0; v < count; v++) {
                s16* st = axis == 0 ? &buffer[v].unk_08 : &buffer[v].unk_0A;

                *st = (s16)(middle + (*st - middle) * (s32)k);
            }
        }
    }
    // The game sets the model's scale from its object's each frame.
    camera->scale.x *= k;
    camera->scale.z *= k;
    lava->unk_3C *= k;
    lava->unk_44 *= k;
}

// Its goal, the gate the course ends at, is shown (func_800FA3B4_SkateBoardSkamper) once the course's scroll is within
// 3000 of it, which at 4:3 is past the picture's top; a wider picture saw its posts appear inside its top right.
// us.toml's hook gives that test this reach instead, the 3000 as many times longer as the lava is larger (6000 at
// 16:9), and the game's own 3000 at 4:3.
f32 widescreen_skate_goal_reach(void) {
    return 3000.0f * skate_lava_factor();
}

// Coin Block Blitz (overlay 0x14)'s stage is one model, its stage object's (file 0x260000, made in
// func_800F9208_CoinBlockBlitz): the field, 1240 square on y -4, a stone wall along its left side (x -560) and one
// along its back (z -549), each a single quad 1268 tall, the cliffs down from its front and right edges, and the lower
// ground at their feet (y -327), a quad in front and one to the right, each 260 to 290 wide. The camera never moves
// (func_800F6D08_CoinBlockBlitz). At 4:3 the walls' ends and the lower ground's are just past the picture's sides; a
// wider picture showed black past them, the frame's clear: at the bottom left below the left wall's near end, and at
// the top right past the back wall's right end, above the lower ground. us.toml's hook calls this once the setup has
// made the model, and it moves those quads' outer corners out (the walls' tops up, their bottoms down to below the
// lower ground, the left wall on toward the camera, the back wall and the right lower ground on to the right), far
// enough to reach a 32:9 picture's edges with some to spare. Each corner's texture coordinates go on at its quad's own
// rate, so the stones and the grass keep their size and every coordinate already on the screen stays where it was; the
// textures repeat (64x64, wrapped), and every coordinate stays inside its 16 bits. Nothing the players stand on or touch
// moves: the walls' new parts are behind the field's back and left edges from the camera, and the lower ground's below
// it. It is done whatever the window's width, as the stage is made once and the window can be widened while it plays:
// at 4:3 all of it is off the picture. The model's buffers all hold one copy of its vertices; a corner is moved only
// where it holds the model's own value, so a second call changes nothing.
typedef struct {
    u8 index;
    s16 from[3];
    s16 to[3];
    s16 st[2];
} StageCorner;

static const StageCorner coin_block_corners[] = {
    // The left wall, x -560, from z -549 on to 2100 toward the camera, and from y -500 to 1700.
    { 0, { -560, 1264, -549 }, { -560, 1700, -549 }, { 4086, -1393 } },
    { 1, { -560, 1264, 688 }, { -560, 1700, 2100 }, { -4664, -1393 } },
    { 2, { -560, -4, 688 }, { -560, -500, 2100 }, { -4673, 5681 } },
    { 3, { -560, -4, -549 }, { -560, -500, -549 }, { 4086, 5681 } },
    // The back wall, z -549, from x -560 on to 2700 to the right, and from y -500 to 1700.
    { 4, { 680, 1264, -549 }, { 2700, 1700, -549 }, { 10783, -1393 } },
    { 5, { -560, 1264, -549 }, { -560, 1700, -549 }, { -9, -1393 } },
    { 6, { -560, -4, -549 }, { -560, -500, -549 }, { 0, 5681 } },
    { 7, { 680, -4, -549 }, { 2700, -500, -549 }, { 10742, 5681 } },
    // The lower ground right of the field, y -328, from x 899 on to 2700 to the right.
    { 13, { 1189, -328, 750 }, { 2700, -328, 750 }, { 4508, 987 } },
    { 14, { 1190, -329, -570 }, { 2700, -329, -570 }, { 4508, 4089 } },
};

void widescreen_coin_block_stage(omObjData* stage) {
    unk2C0C0StructC0* data = D_800F2B7C[stage->model[0]].unk_6C;
    s32 i;
    s32 j;
    u32 c;

    if (data == NULL) {
        return;
    }
    for (i = -1; i < ARRAY_COUNT(data->unk_08); i++) {
        unk2C0C0StructE0* buffer = i < 0 ? data->unk_04 : data->unk_08[i];

        if (buffer == NULL) {
            continue;
        }
        for (j = -1; j < i; j++) {
            if ((j < 0 ? data->unk_04 : data->unk_08[j]) == buffer) {
                break;
            }
        }
        if (j < i) {
            continue;
        }
        for (c = 0; c < ARRAY_COUNT(coin_block_corners); c++) {
            const StageCorner* corner = &coin_block_corners[c];
            unk2C0C0StructE0* v = &buffer[corner->index];

            if (v->unk_00 != corner->from[0] || v->unk_02 != corner->from[1] || v->unk_04 != corner->from[2]) {
                continue;
            }
            v->unk_00 = corner->to[0];
            v->unk_02 = corner->to[1];
            v->unk_04 = corner->to[2];
            v->unk_08 = corner->st[0];
            v->unk_0A = corner->st[1];
        }
    }
}

// Coin Block Bash (overlay 0x15) stands on the same stage as Blitz, the same walls and lower ground in the world, so
// it showed the same black past them at 16:9. Its file (0x270000) is another one, though: its VTX1's scale is 0.88175
// and its root node moves it by (-219.2, 413.3, -204.9), so the game keeps the corners as round(VTX1 x 0.88175), not
// Blitz's numbers, and in an order of its own. So find each quad by its four corners (in any order, a unit either way)
// among the vertices the model's lists draw from, and carry its outer corners out, with texture coordinates carried
// on from the quad's own: in the world the walls from y -500 up to 4000, the left wall on to z 6000, and the back
// wall and the lower ground on to x 2700, so 32:9 shows none of their ends. At 21:9 and 32:9 the left wall, carried
// on toward the camera, was cut along Bash's near plane as well, which near_plane.c holds in. Once moved, a
// quad's corners no longer match, so a second run changes nothing. us.toml calls this from the stage's setup
// (func_800FDCF8_CoinBlockBash) once it has loaded the stage into model[0].
typedef struct {
    // The plane's two axes the texture runs along (0 x, 1 y, 2 z).
    u8 u;
    u8 v;
    s16 from[4][3];
    s16 to[4][3];
} StageQuad;

static const StageQuad coin_block_bash_quads[] = {
    // The left wall, x -340 (-560 in the world), on toward the camera and up and down.
    { 2, 1,
      { { -340, 851, -344 }, { -340, 851, 893 }, { -340, -417, 893 }, { -340, -417, -344 } },
      { { -340, 3587, -344 }, { -340, 3587, 6205 }, { -340, -913, 6205 }, { -340, -913, -344 } } },
    // The back wall, z -344 (-549 in the world), on to the right and up and down.
    { 0, 1,
      { { 900, 851, -344 }, { -340, 851, -344 }, { -340, -417, -344 }, { 900, -417, -344 } },
      { { 2919, 3587, -344 }, { -340, 3587, -344 }, { -340, -913, -344 }, { 2919, -913, -344 } } },
    // The lower ground right of the field, y -742 (-328 in the world), on to the right.
    { 0, 2,
      { { 1119, -741, 955 }, { 1410, -742, 955 }, { 1411, -742, -365 }, { 1119, -742, -368 } },
      { { 1119, -741, 955 }, { 2919, -742, 955 }, { 2919, -742, -365 }, { 1119, -742, -368 } } },
};

// Whether the vertex is at the corner, a unit either way.
static s32 stage_corner_at(const unk2C0C0StructE0* v, const s16* corner) {
    s32 d0 = v->unk_00 - corner[0];
    s32 d1 = v->unk_02 - corner[1];
    s32 d2 = v->unk_04 - corner[2];

    return d0 >= -1 && d0 <= 1 && d1 >= -1 && d1 <= 1 && d2 >= -1 && d2 <= 1;
}

static s16 stage_s16(f32 x) {
    x = x < 0.0f ? x - 0.5f : x + 0.5f;
    return x < -32768.0f ? -32768 : x > 32767.0f ? 32767 : (s16)x;
}

// The quad's corners at buffer[0..3], the one at each of its corners in which[], if they are there.
static s32 stage_quad_at(const unk2C0C0StructE0* buffer, const StageQuad* quad, s32 which[4]) {
    s32 used = 0;
    s32 k;
    s32 n;

    for (k = 0; k < 4; k++) {
        for (n = 0; n < 4; n++) {
            if (!(used & (1 << n)) && stage_corner_at(&buffer[n], quad->from[k])) {
                break;
            }
        }
        if (n == 4) {
            return 0;
        }
        used |= 1 << n;
        which[k] = n;
    }
    return 1;
}

static void stage_quad_moved(unk2C0C0StructE0* buffer, const StageQuad* quad, const s32 which[4]) {
    f32 p[3][2];
    f32 st[3][2];
    f32 det;
    s32 k;
    s32 n;

    // The texture's s and t as s = a u + b v + c over the quad's plane, from three of its corners.
    for (k = 0; k < 3; k++) {
        const unk2C0C0StructE0* v = &buffer[which[k]];
        const s16 at[3] = { v->unk_00, v->unk_02, v->unk_04 };

        p[k][0] = at[quad->u];
        p[k][1] = at[quad->v];
        st[k][0] = v->unk_08;
        st[k][1] = v->unk_0A;
    }
    det = (p[1][0] - p[0][0]) * (p[2][1] - p[0][1]) - (p[2][0] - p[0][0]) * (p[1][1] - p[0][1]);
    if (det == 0.0f) {
        return;
    }
    for (k = 0; k < 4; k++) {
        unk2C0C0StructE0* v = &buffer[which[k]];
        f32 du = quad->to[k][quad->u] - p[0][0];
        f32 dv = quad->to[k][quad->v] - p[0][1];
        // (du, dv) in the corners' frame: du = x (p1 - p0).u + y (p2 - p0).u, and the same for v.
        f32 x = (du * (p[2][1] - p[0][1]) - dv * (p[2][0] - p[0][0])) / det;
        f32 y = (dv * (p[1][0] - p[0][0]) - du * (p[1][1] - p[0][1])) / det;
        f32 s[2];

        for (n = 0; n < 2; n++) {
            s[n] = st[0][n] + x * (st[1][n] - st[0][n]) + y * (st[2][n] - st[0][n]);
        }
        v->unk_00 = quad->to[k][0];
        v->unk_02 = quad->to[k][1];
        v->unk_04 = quad->to[k][2];
        v->unk_08 = stage_s16(s[0]);
        v->unk_0A = stage_s16(s[1]);
    }
}

void widescreen_coin_block_bash_stage(omObjData* stage) {
    unk2C0C0StructC0* data = D_800F2B7C[stage->model[0]].unk_6C;
    s32 count;
    s32 i;
    s32 j;
    s32 k;
    s32 w;
    u32 q;

    if (data == NULL || data->unk_00 == NULL) {
        return;
    }
    count = skate_lava_vertices(data);
    for (i = -1; i < ARRAY_COUNT(data->unk_08); i++) {
        unk2C0C0StructE0* buffer = i < 0 ? data->unk_04 : data->unk_08[i];

        if (buffer == NULL) {
            continue;
        }
        for (j = -1; j < i; j++) {
            if ((j < 0 ? data->unk_04 : data->unk_08[j]) == buffer) {
                break;
            }
        }
        if (j < i) {
            continue;
        }
        for (q = 0; q < ARRAY_COUNT(coin_block_bash_quads); q++) {
            for (w = 0; w + 4 <= count; w++) {
                s32 which[4];

                if (stage_quad_at(&buffer[w], &coin_block_bash_quads[q], which)) {
                    for (k = 0; k < 4; k++) {
                        which[k] += w;
                    }
                    stage_quad_moved(buffer, &coin_block_bash_quads[q], which);
                    break;
                }
            }
        }
    }
}

// Mini-Game Island's top HUD (func_8005608C for portrait/lives, func_80056380 for coins) places its left and right
// groups at fixed 4:3 x coordinates. Reposition them each frame from their updater loops (func_80055D28, func_80055E08)
// by how much wider the picture is past 4:3 on each side, capped at 42 (0x2A) so the portrait center stays at x >= 0
// and its 1px bottom border stays intact, while WORLD remains centered and live aspect-ratio changes work cleanly.
static s32 widescreen_hud_wider(void) {
    f32 wider;
    s32 w;

    if (board_back_4x3()) {
        return 0;
    }
    wider = 120.0f * mp_play_aspect_ratio() - 160.0f;

    if (wider <= 0.01f) {
        return 0;
    }
    w = (s32)(wider + 0.5f);
    return (w > 42) ? 42 : w;
}

void widescreen_minigame_island_hud_left(void) {
    s32 w = widescreen_hud_wider();

    func_80066DC4(*(s16*)0x800D84E0, 0, 0x2A - w, 0x22);
    func_80066DC4(*(s16*)0x800D84E8, 0, 0x2A - w, 0x22);
    func_80066DC4(*(s16*)0x800D8504, 0, 0x44 - w, 0x22);
    func_80066DC4(*(s16*)0x800D84E4, 0, 0x54 - w, 0x22);
}

void widescreen_minigame_island_hud_right(void) {
    s32 w = widescreen_hud_wider();

    func_80066DC4(*(s16*)0x800D8560, 0, 0xE2 + w, 0x22);
    func_80066DC4(*(s16*)0x800D857C, 0, 0xFC + w, 0x22);
    func_80066DC4(*(s16*)0x800D855C, 0, 0x10C + w, 0x22);
}

// Bowser's Magma Mountain draws the red eruption tint as a centered 8x8 sprite scaled to 39x29 (312x232 px).
// In widescreen, scale its width with the aspect ratio (plus a small margin so there are no edge seams).
f32 widescreen_magma_eruption_scale_x(void) {
    f32 wider = mp_play_aspect_ratio() * (3.0f / 4.0f);
    if (wider <= 1.001f) {
        return 39.0f;
    }
    return 42.0f * wider;
}

// The end credits' starfield (overlay 0x63, StaffScene), behind the staff's names and the characters on their stars:
// three of the overlay's scenes (func_800F6F00_StaffScene, func_800F8128_StaffScene and func_800FAA4C_StaffScene) each
// make it as a group of six sprites of one picture (file 0xF0006), 160 by 128, that repeats edge to edge, two across
// and three down, so it covers 320 across, the screen from 0 to 320 once it is in place, and nothing past. Nothing else
// is drawn there, so a wider window showed in its sides whatever the frames before had left, the characters and the
// names smeared across them as they moved. The game's heap has no room left there for a group of more of them
// (func_80064EF4 gives -1), so each of the six is drawn twice more where the game draws it, once 320 to its left and
// once 320 to its right, the grid three times as wide, out to x -320 and 640 (a 32:9 window's edges): us.toml's hooks
// give each scene's group as it makes it, take it back where it kills it, and call widescreen_credits_stars_drawn after
// the sprite manager's loop (func_8006677C) draws each sprite. The engine draws a sprite that reaches past 4:3 where the
// game puts it, out in the window's side (lib/mario-party-engine/src/hud.cpp); at 4:3 these copies are off the screen.
#define CREDITS_STARS_SPAN 320

// The game's draw of one sprite into the display list gfx points to.
extern void func_80068410(Gfx** gfx, void* sprite);

void widescreen_credits_stars(s16 group) {
    s32 i;

    for (i = 0; i < CREDITS_STARS_GROUPS; i++) {
        if (credits_stars[i] < 0) {
            credits_stars[i] = group;
            return;
        }
    }
}

void widescreen_credits_stars_killed(s16 group) {
    s32 i;

    for (i = 0; i < CREDITS_STARS_GROUPS; i++) {
        if (credits_stars[i] == group) {
            credits_stars[i] = -1;
        }
    }
}

// Whether sprite is one of a starfield's.
static s32 credits_star(u8* sprite) {
    u8* group;
    s32 i, j;

    for (i = 0; i < CREDITS_STARS_GROUPS; i++) {
        if (credits_stars[i] < 0) {
            continue;
        }
        // The sprite manager's groups (0x800EE330): each one's count an s16 at 0xA, its sprites from 0xC.
        group = ((u8**)0x800EE330)[credits_stars[i]];
        if (group == NULL) {
            continue;
        }
        for (j = 0; j < *(s16*)(group + 0xA); j++) {
            if (((u8**)(group + 0xC))[j] == sprite) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

void widescreen_credits_stars_drawn(Gfx** gfx, u8* sprite) {
    s16* x;
    s16 at;

    if ((current_overlay != 0x63) || !credits_star(sprite)) {
        return;
    }
    // Its x, where the sprite manager put it for this frame (an s16 at 0x4), put back after.
    x = (s16*)(sprite + 0x4);
    at = *x;
    *x = at - CREDITS_STARS_SPAN;
    func_80068410(gfx, sprite);
    *x = at + CREDITS_STARS_SPAN;
    func_80068410(gfx, sprite);
    *x = at;
}

extern void func_8004858C(void* obj);

// Keep the Bowser Space roulette selector off-screen in widescreen until it slides in.
void widescreen_bowser_roulette_park_offscreen(void) {
    f32 aspect = mp_play_aspect_ratio();
    if (aspect <= (4.0f / 3.0f) + 0.001f) {
        return;
    }

    u8* obj = *(u8**)0x800D66F0;
    if (obj == NULL) {
        return;
    }

    // Extra visible pixels past the 4:3 right edge (plus margin), rounded up to a 16px slide step.
    f32 extra_px = (120.0f * aspect) - 160.0f;
    s32 steps = (s32)((extra_px + 63.0f) / 16.0f);
    f32 offset = (f32)(steps * 16);

    // Step once in state 0 (which adds 16.0f) so all roulette windows and sprites move off-screen,
    // then return to state 3 (waiting) until func_80049E60 triggers the slide-in.
    *(f32*)(obj + 0x1C) = -offset - 16.0f;
    *(u8*)(obj + 0x4C) = 0;
    func_8004858C(obj);
    *(u8*)(obj + 0x4C) = 3;
}
