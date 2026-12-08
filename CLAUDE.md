# CLAUDE.md

A static recompilation of the N64 *Mario Party* (USA) with N64Recomp, N64ModernRuntime, RecompFrontend and RT64, from
the mariopartyrd/marioparty symbols. Almost all of it is written by AI agents, so this file is what the next one
needs: the rules, where things are, and the facts about the game the code can't say on its own.

## What lives where

This repo is the game: its recompilation, the patches over it, the desktop build and its web page.

- `syms/`: the symbols N64Recomp reads, generated (never edited by hand) by `tools/build_decomp.sh` then
  `tools/gen_syms.sh` (`lib/mario-party-engine/tools/gen_syms.py` says how).
- `us.toml`: N64Recomp's configuration; `tools/recompile.sh` writes `RecompiledFuncs/` with it, and the audio
  microcode with `aspMain.us.toml`.
- `patches/` and `patches.toml`: MIPS C against `lib/marioparty`'s headers, recompiled into PatchesLib. Its
  `ui_funcs.h`, `patch_helpers.h` and `recompui_event_structs.h` are RecompFrontend's, which includes the first from
  the game's `patches/`.
- `src/`: RecompFrontend's main (`src/main/main.cpp`, with the GameEntry), the natives the patches call
  (`src/game/recomp_api.cpp`; the process scheduler's are `lib/mario-party-engine`'s), the libultra functions the
  runtime lacks (`src/game/libultra.cpp`) and the settings.
- `lib/`: `marioparty` (the decomp, for the symbols and the patches' headers), `mario-party-engine` (the code the
  Mario Party recomps share, below), upstream `rt64`, `N64ModernRuntime` and
  `RecompFrontend` at the commits N64Recomp-browser's web forks are built on, and `N64Recomp-browser` at a release
  tag. The web support every recomp's page shares is developed and documented there; `tools/build_n64recomp.sh` and
  `CMakeLists.txt` apply its `patches/` to the other three.
- `docs/processes.md`: what is this game's in the engine's process scheduler, whose code and how it runs on threads
  are `lib/mario-party-engine`'s. `docs/web.md`: the web page.
- `docs/minigames.md`: every minigame, how it fills a wide window (checked against `patches/widescreen.c` by
  `tools/ci/check_repo.py`), how far it has been played and a search for its issues. The work that first plays a
  minigame moves its Played up.
- Comments beside the code, for how and why: each file's header. Read the header of the file you change and update
  it in the same commit.

## Rules

- No ROMs, ROM-derived assets or extracted game data in git, CI or PRs (`tools/ci/check_repo.py` checks). Nothing from
  the decomp's build is committed but `syms/`. The icon (`icons/icon.svg`, the launcher's thumbnail and the program's
  icon by `tools/icon.py`) is drawn for the project from plain shapes: no logo, character or picture from the game.
  The picture behind the launcher's menu (`icons/launcher_background.jpg`) was made for the project by a player, with
  nothing from the game in it.
- The decomp is built only where the ROM is, never in CI.
- The desktop releases are built where the ROM is too, by `tools/release.sh` (its header says how), and published to
  GitHub Releases with their notes in `releases/`. A fix for an issue a player filed ships in the next release,
  Windows and Linux both, which the work that fixed it sees out and names in its answer.
- The scope is the game as it plays, plus what a web page needs (RT64 interpolation to the display's rate, resolution
  Auto), plus modern enhancements: each an option with an Original value that plays as the console does, none
  changing how the game plays. USA only.
- The code the Mario Party recomps share is `lib/mario-party-engine` (n64hub/mario-party-engine): the process
  scheduler's patches and natives and `gen_syms.py`, written once against this game's names in
  `patches/engine_names.h`. A change to it is a commit there that each game's submodule moves onto, and code this game
  would copy from another Mario Party recomp goes there instead.
- Write for a stranger, in the present tense: nothing about a contributor's machine, servers, paths or accounts, and
  nothing about where anyone keeps ROMs.
- GPL-3.0, as the recompilations it follows.

## How it fits together

- **The code.** `main` is stored raw in the ROM after the boot code, and the runtime maps what lies in ROM 0x1000
  plus 1 MB at start. Every other code section is one of the 131 overlays (a minigame, a board, a menu), most of them
  at VRAM 0x800F65E0, which the game loads through `OvlLoad` (src/engine/ovlman.c) by its index in `overlay_table`;
  `patches/overlays.c` patches it to tell the runtime.
- **The process scheduler.** Most of the game runs as the engine's processes, which switch with its own setjmp and
  longjmp; here each runs on a thread of its own, one at a time (`docs/processes.md`). The game has no other setjmp
  or longjmp, and `src/game/libultra.cpp`'s setjmp aborts.
- **The game's threads.** The main thread (id 3) runs the scheduler once a frame; graphics (0x10), the controllers
  (0x14) and audio (0x64, 0x65) have threads of their own.
- **No 64DD.** The logos overlay asks whether one is attached by reading the drive's registers directly;
  `patches/leo.c` answers no, as a console without one does. `us.toml` stubs the 64DD's boot of a disk game, and
  `src/game/libultra.cpp` has the 64DD's and the Controller Pak's libultra functions N64Recomp leaves out, which only
  that hardware reaches.
- **Microcodes.** Graphics go to RT64. Audio: aspMain, recompiled by RSPRecomp from `aspMain.us.toml` (its header
  says how its layout was found; it is Bomberman 64's microcode, byte for byte).
- **Saves.** EEPROM, 4 Kbit. `main.cpp` declares `SaveType::Eep4k`; the runtime keeps it in `saves/`.
-  **Drawing.** RT64 interpolates the game's 30 frames a second to the display's rate (a board's camera pans by an even
  step at every present). The game's display lists have no tags of their own: `us.toml`'s hooks in the model walk and
  the draw of its queues tag each 3D model's parts with an ID of their own, through lib/mario-party-engine's
  `src/model_ids.cpp`, and RT64 pairs whatever else the game draws by itself, a texrect the game moves (the glove that
  points at a choice in Mushroom Village's houses) too, with RT64_INTERPOLATE_RECT_SCROLLS on here as with Emscripten.
  The game draws a frame in several RSP tasks, one a camera (`func_8002D614`), some of them empty, which RT64
  interpolates as one game frame with RT64_GAME_FRAME_WORKLOADS, on with Emscripten and in `CMakeLists.txt` on the
  desktop too. It draws a picture wider than 4:3 with Aspect Ratio Expand: `patches/widescreen.c` takes a camera's view
  to the window's edges and `patches/background.c` a board's background, through lib/mario-party-engine's
  `camera_view.c` and `board_back.c` (their headers say how), and `us.toml`'s hooks in the sprite manager the board's
  HUD, the players' panels, to its left and right edges (and Grab Bag's, Crane Game's and Bash 'n' Cash's corner HUD,
  each player's name and coins, from hooks at the end of the function that makes it), and a picture as wide as the
  screen (or half as wide and as tall, a pause menu page's half) stretched over the window, of a menu page's
  pictures only its tint, all of one colour, its text and other sprites cut to where its tint is stretched to (one
  crossing 4:3's edges reaching past them inside its tint, so a page sliding across the window, Current Standings to
  Item List in Mushroom Village, isn't cut off at 4:3's edges), so none of a page the pause menu parks off the screen
  or slides in is drawn past its tint in the window's sides,
  wherever the game puts it (kept to 4:3 in a scene the game draws at 4:3), through lib/mario-party-engine's
  `src/hud.cpp`, and its hooks in the wipe module draw a wipe's colour (an iris's black, a fade) to them too, through
  its `src/wipe.cpp`; on a minigame's instructions screen `patches/instructions.c` carries its strips of cloud on past
  4:3 with a copy of each on either side and `src/game/instructions.cpp` hides the players and props waiting left of
  4:3 while its cloud grows out of black, and in Piranha's Pursuit `patches/widescreen.c` widens the ground, one mesh
  only a little wider than 4:3's view, and copies its trees and bushes a ring's width to each side of the 3000 the game
  keeps them in, and shows its obstacles (vines, logs, boulders) out to the wider picture's edges, past the 1300 from
  the scroll the game hides them beyond. RT64 carries a model's matrices and a tile's scroll on between the game's frames, but not texture
  coordinates the game writes into vertices: that ground's texture, slid that way, stood still between them, so it is
  moved instead, in three pieces placed where the slid texture stood (`widescreen_piranhas_ground_placed`). Its 2D jungle backdrop, two pictures the game places at whole pixels, is given back to it floored and in an order that keeps the one on screen where it was when the game puts x back by 320, and the engine's `recomp_hud_sprite_nudge` shifts both pictures' texels (not their rectangles, which the renderer puts on whole pixels) by the quarter pixels below x and marks the one that jumped as new, so it glides between frames and isn't slid across the window (`widescreen_piranhas_backdrop`). In Mushroom Mixup it hides a Blooper and the player it drags off past the picture's edge rather than the game's x 1000, 4:3's (`widescreen_blooper_gone`), the player let go at 1000 as the game does, so the mushrooms and the round keep their timing. In Limbo Dance it copies each prop of the scenery ring the game moves on at a ring's half-width (1050) past the camera, so each prop has two places a ring's width (2100) apart, one either side of the camera's middle (the course's x plus 130), and the game's form and its copy each keep the one they stand at, so only the one past the ring's far end goes on; a form that goes on by more than 500 in a frame, the ferns in front (which have no copy) included, is turned 180 degrees for that frame so the renderer draws it in place rather than sliding it across the picture, and the Toads' copies play the drumming (`widescreen_limbo_scenery`); a torch's sprites are copied into 9 more entries of its sprite pool, kept hidden when unused so the game never takes them, put at its torch's two places as the draw starts (`widescreen_limbo_sprites_placed`), and its sprites' display list is copied with each sprite's matrix in a group of its own, by its place in the pool, drawn in place in the frame it goes on (`widescreen_limbo_sprites_drawn`); and its course (the dirt track and its grass, a little wider than 16:9) gets a copy at each end, placed each frame at the course plus or minus its width and sharing its vertices, so the slid texture carries on (`limbo_ground_placed`). In Paddle Battle `patches/paddle_battle.c` fades the shafts of sunlight out at
  their sides and ends, whose quads showed hard edges (and makes the joins of the river's sections exact, ground and water, as the sky showed through their gaps in a thin bright line). In Musical Mushroom it lays a copy of the floor beside each of its sides and corners, the floor with its sand ring keeping its size. In Hot Bob-omb, Bash 'n' Cash and Grab Bag it lays a wider copy of the stone tower under it (`widescreen_tower`), its floor and walls going on past the tower's near walls' ends. In Cast Aways `patches/cast_aways.c` draws the sky a twelfth taller, so it reaches the screen's top: the game put it 10 lines down, over its clear colour, a band a TV's overscan hid. In Bumper Balls, Hammer Drop and Bumper Ball Maze `patches/water_edge.c` makes the sea, a grid of quads the overlay builds and waves itself (6 x 6, and 7 x 7 in the maze), reach four times as far past its outer quads on every side, their texture coordinates with them (each frame for the layer the game rewrites), so its edge and the clear colour behind it (dark blue, black) no longer show along the screen's top, nor past the maze's sea at a wide window's sides. Its coins, bags and chests appear and vanish past the window's edges, not 4:3's (`cast_aways_item_spawned`, `cast_aways_item_gone_right` and `_left`, us.toml's hooks), each row keeping its cap. Past 4:3's left edge its back row is drawn nearer the camera along its line of sight, its place and size on the screen kept (`cast_aways_item_drawn`, a hook in omMain after it sets the model), so it passes in front of the near-left island's shore there rather than into its sand. In Platform Peril `patches/widescreen.c` hides a fallen platform once the game parks it, still drawn, at (-5000, -5000, -5000), just past 4:3's bottom left (`widescreen_platform_parked`; only its models parked with it, as one of its slots names the sky). In Coin Block Blitz and Bash 'n' Cash `src/game/huge_forms.cpp` hides a form scaled past 20 times, a shadow the game scales by its caster's height and hands that height itself above 200 (300-453 times under a hit ? block, 300-636 times under what a hit on the Bowser Suit throws up), which darkened the whole floor (in Coin Block Blitz once RT64's decal test took the console's depth tolerance, `RT64_RDP_DECAL_TOLERANCE`, for the blocks' own shadows). In Coin Block Blitz `patches/near_plane.c` moves the camera's near plane from 2500 to 500 as the overlay sets its projection (its far plane and field of view kept), since a ? block falling into the field's back half from high up passed nearer the camera than 2500 and was drawn cut along the plane, a slant through the cube with its inside showing. There `patches/widescreen.c` also carries the stone walls and the lower ground on past 4:3's sides (`widescreen_coin_block_stage`, moving their quads' outer corners and texture coordinates as the stage is made), since a wide window showed black below the left wall's near end and past the back wall's right end. In Coin Block Bash, on the same stage from a file of its own (0x270000, its VTX1 scaled by 0.88175 and moved by its root node), it does the same from Bash's stage setup (`widescreen_coin_block_bash_stage`), finding each quad by its four corners among the model's vertices and fitting the texture coordinates from the quad's own, and `patches/near_plane.c` holds Bash's near plane at 80 (the game keeps it 1000 to 2000 in front of the field as its camera eases in), since at 21:9 and 32:9 the carried-on left wall was cut along it, black past the cut. In Tug o' War `src/game/tug_o_war_sun.cpp` unpairs the sun's rows from the last frame's while they change size (toggling the palette of its I4 tile, as the engine's `unpair_rescaled` does), since RT64 paired a row that changed height with its neighbour's and the sky showed through the gap as a line across the sun during the intro's pull-back. In Bobsled Run a hook in `us.toml` draws all six of the course's sections in both views the whole race (`func_800FCB44` drew one in a view only while its sled was within that section's stretch of the course, so walls and the cave came in all at once ahead of the sleds). In Skateboard Scamper `patches/widescreen.c` makes the lava, one 1500-wide square the game keeps under the course at x -600 as it scrolls, larger in x and z by three times what the picture is wider than 4:3 by (twice its size at 16:9), with its texture coordinates as much further apart so its pattern keeps its size (`widescreen_skate_lava`; black showed past its corners), and shows the goal from as many times further than the game's 3000 (`widescreen_skate_goal_reach`). A hook in `us.toml` starts its lava's waves and glow (`func_800F7758`) during the intro's fade-in from white as well: the game starts them only once the fade is over, so the lava kept its model's bright yellow through the fade and turned orange at once. On a board, the game hides a character or prop 50 units past 4:3's sides (func_8003DE60); `patches/widescreen.c` moves that out to the window's sides (`widescreen_board_shown`, hooked between the projection and the test). Before a minigame, its instructions screen stages the players who run in at 50 past 4:3's left edge and runs some back out to it; `patches/instructions.c` moves that to 50 past the window's (`instructions_offstage_x`, us.toml's hooks at each of the overlay's -50s), so none waits, appears or vanishes inside the picture. The board's camera stops where the wider picture reaches the map's edge (`patches/background.c`, with
  the engine's `src/aspect_ratio.cpp`). A map no wider than 320 (the First Map's opening shot, 5x5 tiles) keeps black at
  its sides, the game having nothing beside it to draw (but for the 320x240 picture behind Mini-Game Island's screens
  before and after a minigame, and Chance Time's space behind its 3D stage, which are zoomed until they reach the window's
  sides: `patches/background.c`'s `background_zoomed_to_sides`, and every board overlay's, 0x36 on, while Settings →
  Graphics → 2D Backgrounds is on Zoom to Fill, the default: `recomp_zoom_2d_backgrounds`), and its 3D and the HUD keep inside 4:3 with it
  (`board_back.c`), as they do in a scene the game draws at 4:3 (Buried Treasure, Treasure Divers, Face Lift, Tipsy Tourney, Deep Sea
  Divers, the boot logos, the title: `patches/widescreen.c`'s list). Two of those still fill the window's sides: the title
  carries its picture's white edges out to them (the engine's `recomp_hud_picture_sides`, through its fades too), and
  Tipsy Tourney's clouds, a 320x240 picture its own code draws in strips, are zoomed out to them behind its 4:3 views
  (us.toml's hooks on `func_800F8500_TipsyTourney`, the engine's `mp_hud_zoomed_picture_start` and `_end`), with the 2D
  Backgrounds setting; the engine's `camera_view.c` keeps the views' scissors at 4:3 then, and a wipe covers the window. A minigame whose 3D ends short of a wide window's edges (Mario
  Bandstand's stage, Crane Game's cabinet) is drawn no wider than where it ends, `patches/widescreen.c`'s second list, with
  black bars only past that. The end credits' starfield, a grid of one repeating picture 320 across only, is drawn twice
  more, 320 to each side, out to a 32:9 window's edges (`widescreen_credits_stars_drawn`), since nothing else clears the
  window's sides there and the characters and names smeared across them. On a Bowser Space, Bowser's board of events, which the
  game keeps just past 4:3's right edge while he talks, starts as much further right as a wide window reaches past it,
  so it slides in from past the window's edge (`widescreen_bowser_roulette_park_offscreen`, the slide ending where the
  game's does).
- **The survey.** `patches/survey.c`, `src/game/survey.cpp` and `tools/survey.js` let a plan send the game to any
  overlay (a board, a minigame, a menu) the way the game goes there, for the shader list and the plays
  (`docs/web.md`). Overlay indices are the decomp's (`lib/marioparty/src/overlays`).
- **Input.** RecompFrontend's default bindings. Keyboard: WASD the stick, Space A, Left Shift B, Q Z, R R, E L,
  Enter Start, the arrows the C buttons.
