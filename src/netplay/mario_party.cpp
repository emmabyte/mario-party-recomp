// Netplay's Mario Party side: where the game keeps what lib/mario-party-engine's netplay reads and writes (its
// GameSpec, src/netplay/netplay.h there), which src/main/main.cpp starts it with, and the tests' list of minigames. The
// hooks the engine's netplay needs in the game are us.toml's (its header lists them). Everything here is by the
// decomp's symbols (syms/, lib/marioparty).
//
// The environment: the engine's src/netplay/core/netplay_core.cpp lists netplay's variables. MP_NETPLAY_MINIGAMES is
// this file's, for the tests.

#include "../../lib/mario-party-engine/src/netplay/netplay.h"

#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "recomp.h"

#ifndef MP_BUILD_COMMIT
#define MP_BUILD_COMMIT ""
#endif

namespace netplay {
    uint64_t frame();
}

using mp_netplay::SpecRange;

// The test's minigames (MP_NETPLAY_MINIGAMES, "id:g0,g1,g2,g3;..." in hex and decimal): the ones the session plays in
// place of the trips from the hub (0x35) to the rules' board (0x3E), one a trip, each by its instructions screen
// (0x6F) as tools/survey.js's minigame() opens one, so a test reaches the minigames in its 30 minutes, which play
// through the board's turns would reach only after the rules. Each is asked for by the frame's logic alone, on the
// frame the game is on the hub with no request left, so a replay given the same list asks on the same frames.
extern "C" gpr mp_survey_vram();

namespace {
    struct Minigame {
        uint16_t id;
        uint8_t groups[4];
    };
    std::vector<Minigame> minigames;
    size_t next_minigame = 0;
    const Minigame* current_minigame = nullptr;

    constexpr gpr OVERLAY_NOW = (int32_t)0x800F09F4;
    constexpr gpr MINIGAME_ID_WORD = (int32_t)0x800ED5DC; // its low half, GwSystem's minigame ID (0x800ED5DE)
    constexpr gpr GW_PLAYER = (int32_t)0x800F32B0;        // 0x30 bytes a player, the group the top byte
    constexpr int SURVEY_REQUEST = 0x08, SURVEY_FROM = 0x0C, SURVEY_OVERLAY = 0x10, SURVEY_EVENT = 0x14,
                  SURVEY_STAT = 0x18;

    void parse_minigames(const char* p) {
        while (p != nullptr && *p != '\0') {
            char* end;
            Minigame m{};
            m.id = uint16_t(strtoul(p, &end, 0));
            for (int i = 0; i < 4 && *end == (i == 0 ? ':' : ','); i++) {
                m.groups[i] = uint8_t(strtoul(end + 1, &end, 0));
            }
            minigames.push_back(m);
            p = (*end == ';') ? end + 1 : nullptr;
        }
    }

    void step_minigames(uint8_t* rdram) {
        gpr survey = mp_survey_vram();
        if (minigames.empty() || survey == 0 || MEM_W(0, OVERLAY_NOW) != 0x35) {
            return;
        }
        if (MEM_W(SURVEY_REQUEST, survey) == 0) {
            current_minigame = nullptr;
            if (next_minigame < minigames.size()) {
                current_minigame = &minigames[next_minigame++];
                MEM_W(SURVEY_FROM, survey) = 0x3E;
                MEM_W(SURVEY_OVERLAY, survey) = 0x6F;
                MEM_W(SURVEY_EVENT, survey) = 0;
                MEM_W(SURVEY_STAT, survey) = 0x94;
                MEM_W(SURVEY_REQUEST, survey) = 1;
                fprintf(stderr, "[netplay] frame %" PRIu64 ": asking for minigame 0x%02X\n", netplay::frame(),
                        current_minigame->id);
            }
        }
        if (current_minigame != nullptr) {
            for (int i = 0; i < 4; i++) {
                gpr a = GW_PLAYER + i * 0x30;
                MEM_W(0, a) = int32_t((uint32_t(MEM_W(0, a)) & 0x00FFFFFFu) | (uint32_t(current_minigame->groups[i]) << 24));
            }
            MEM_W(0, MINIGAME_ID_WORD) = int32_t((uint32_t(MEM_W(0, MINIGAME_ID_WORD)) & 0xFFFF0000u) | current_minigame->id);
        }
    }

    // How far the tests' list has got, in a snapshot.
    void put_state(std::vector<uint8_t>& out) {
        auto put = [&](uint32_t v) {
            for (int i = 0; i < 4; i++) out.push_back(uint8_t(v >> (8 * i)));
        };
        put(uint32_t(next_minigame));
        put(current_minigame != nullptr ? uint32_t(current_minigame - minigames.data()) : UINT32_MAX);
    }

    void take_state(const std::vector<uint8_t>& in, size_t& at) {
        auto take = [&]() {
            uint32_t v = 0;
            for (int i = 0; i < 4 && at < in.size(); i++) v |= uint32_t(in[at++]) << (8 * i);
            return v;
        };
        next_minigame = take();
        uint32_t current = take();
        current_minigame = current < minigames.size() ? &minigames[current] : nullptr;
    }

    mp_netplay::GameSpec spec() {
        mp_netplay::GameSpec s;
        s.game_id = "marioparty";
        s.save_file_name = "marioparty.n64.us.1.0.bin";
        s.rom_hash = 0x19f905a0cbc9fe8fULL; // src/main/main.cpp's supported_games
        s.save_size = 0x200;                // 4 Kbit of EEPROM

        // The pad ring (src/engine/pad.c): func_80013974 fills it at each VI, func_80013E84 drains it once a frame
        // through func_80013B00.
        s.ring = 0x800D1170;       // D_800D1170: 8 entries of 4 OSContPads
        s.ring_count = 0x800D12B0; // D_800D12B0: entries waiting
        s.ring_read = 0x800D12B2;  // D_800D12B2: the last entry read; D_800D12B4, the next to write, after it
        s.vi_count = 0x800F383C;     // D_800F383C: the VIs since boot (src/engine/nnsched.c)
        s.frames_drawn = 0x800F3758; // D_800F3758: the frames drawn since boot

        // What the hash leaves out: RDRAM the runtime and the game's system threads write as real time passes, which
        // two runs of the same inputs never share and the game's logic never reads back. Found by diffing RDRAM
        // between a recording and its replay (tools/netplay_rdram_diff.py) and named by the decomp's symbols.
        s.excluded = {
            { 0x800C42B0, 0x800C42B4 }, // D_800C42B0: the main loop's count of frames queued to draw
            { 0x800CD650, 0x800CD9B0 }, // gInitThread, gMainThread: OSThreads, which hold the runtime's own pointers
            // The sound driver's own data (src/B980.c, which nothing else names): its message queue from the game to
            // the audio thread, the players and their state, which the audio thread changes as real time passes.
            // func_8000B198 reads it back to wait for a sound to finish: the Options House's sound test, and omMain
            // before a new scene.
            { 0x800CD9C0, 0x800CEB00 },
            { 0x800CEB00, 0x800D10E8 }, // the sound driver's thread: its stack, OSThread (0x800D0B30), queues, ring
            { 0x800D1D20, 0x800D5ED0 }, // swapChainThread and swapChainStack (src/engine/graphics.c)
            { 0x800D5ED0, 0x800D5FE8 }, // swapChainTask, gSwapChainMesgQueue, gMesgQueue and their messages
            { 0x800D6BA8, 0x800D6D58 }, // the OSThreads of threads 0x65 and 0x64 (src/48D90.c), which hold the
            { 0x800D7560, 0x800D7710 }, // runtime's own pointers
            { 0x800D89D0, 0x800D8CF8 }, // the performance meter's times (osGetTime), queue and display list
            { 0x800E23E8, 0x800E3720 }, // the VI's queue, three threads with their stacks, the scheduler's queues
            { 0x800E3720, 0x800E40D0 }, // the SI manager's thread and stack (src/engine/siman.c)
            { 0x800E42E0, 0x800E4310 }, // the Rumble Paks' state (src/6D4E0.c), which the SI manager's thread counts
                                        // down at each VI and only the motors read
            { 0x800ECB1C, 0x800ECB20 }, // currFrameBuffer
            { 0x800ED0C4, 0x800ED0C8 }, // D_800ED0C4: frames the swap chain has shown
            { 0x800ED398, 0x800ED3E0 }, // the swap chain's task data and queues
            { 0x800ED538, 0x800ED550 }, // a message queue
            { 0x800F0A64, 0x800F2A70 }, // a thread's stack
            { 0x800F3370, 0x800F3388 }, // a message queue
            { 0x800F3758, 0x800F375C }, // D_800F3758: a count of frames shown
            // D_800F37DC: where the frame's display list has got to, which reaches further in a window wider than 4:3
            // (lib/mario-party-engine's camera_view.c adds RT64's commands there) and is only drawn
            { 0x800F37DC, 0x800F37E0 },
            { 0x800F3838, 0x800F3840 }, // nextFrameBuffer, D_800F383C (the VI count)
            { 0x802E0000, 0x80360000 }, // the audio heap (func_8000B00C's, src/B980.c)
        };
        // Left out of the hash but not kept through a resync: D_800ECB2C, a flag of the sound driver's, and
        // ringBufferIndex, where the graphics' messages have got to in gMesgRingBuffer (0x20 of 0x14 bytes,
        // src/engine/graphics.c). Two copies' differ once they have gone back to a save, by what each had in flight;
        // the game's own, from the save, go with the frames it then makes (the copy's in flight kept, it froze).
        s.unhashed = {
            { 0x800ECB2C, 0x800ECB30 },
            { 0x800ECE20, 0x800ED0A0 },
        };
        s.sound_driver = 0x800CD9C0;      // the sound driver's data
        s.audio_heap = 0x802E0000;        // the audio heap
        s.sound_thread_area = 0x800CEB00; // the sound driver's thread's stack, OSThread and queues
        s.sound_thread = 0x800D0B30;      // its OSThread, which stays this copy's

        // The game's heaps (src/59E80.c): D_800D6030, HuMemDirectMalloc's, and D_800D6040, MallocTemp's.
        s.heaps = { 0x800D6030, 0x800D6040 };
        s.process_top = 0x800E23CC; // processtop (src/engine/process.c)
        // The three processes gameman.c keeps for good, each a loop that sleeps a frame at a time.
        s.kept_processes = { 0x8001A3DC, 0x8001A428, 0x8001A454 };

        // The display lists the logic writes each frame (func_8002B4C0's, src/2C0C0.c): D_800F37DA buffers of
        // D_800F50BA commands, at D_800F3720.
        s.dl_count = 0x800F37DA;
        s.dl_size = 0x800F50BA;
        s.dl_list = 0x800F3720;

        // gSwapChainMesgTotal (src/engine/graphics.c): the frames handed to the swap chain and not yet drawn, which a
        // take-up waits to come to 0.
        s.gfx_in_flight = 0x800ED3C2;
        s.overlay_now = 0x800F09F4; // D_800F09F4: the overlay omOvlGotoEx last went to
        s.players = 0x800F32B0;     // GwPlayer: 0x30 bytes each, the port at +3, flags at +6 (bit 0: a computer)

        // The sound driver's thread (func_800130E8, src/138F0.c), its retraces from the VI handler (func_80063AD8's
        // clients, D_800E23E0) on D_800D0CE0; the scheduler's queue of sound tasks (func_80063C38's, D_800ED3A8); and
        // the driver's count of retraces (D_800D0DA8). func_80013234 makes
        // 0x220 less what is queued, plus 0xF0, to 16, plus 16, and no fewer than 0x210 (D_800D0DC4, D_800D0DBC): the
        // lengths it is answered make 544, 528, 528 samples in turn, 533 1/3 a retrace on average.
        s.audio_queue = 0x800D0CE0;
        s.client_list = 0x800E23E0;
        s.task_queue = 0x800ED3A8;
        s.task_slot = 0x3C;
        s.audio_retraces = 0x800D0DA8;
        s.ai_lengths[0] = 0x100 * 4;
        s.ai_lengths[1] = 0x110 * 4;
        s.ai_lengths[2] = 0x110 * 4;

        // A board's background loader (src/48D90.c): func_8004A890 sends a piece to thread 0x65, which reads it from
        // the ROM, and 0x64 decompresses it; the finished pieces wait on D_800D7FD8 (us.toml's hook).
        s.threads = {
            // decompresses, at the priority func_8004A530 gives it (D_800D7710)
            { 0x800D7560, 0x64, 0x8004A394, 0x800D7F20, 0x800D7F20, 1, 0x800D7710 },
            { 0x800D6BA8, 0x65, 0x8004A31C, 0x800D7560, 0x800D6AF0, 4 }, // reads from the ROM
        };

        s.before_frame = step_minigames;
        s.put_state = put_state;
        s.take_state = take_state;
        return s;
    }
}

// src/main/main.cpp, as the program starts.
void mario_party_netplay_init(const ultramodern::input::callbacks_t& callbacks, const std::string& version) {
    parse_minigames(getenv("MP_NETPLAY_MINIGAMES"));
    mp_netplay::init(spec(), callbacks, version, MP_BUILD_COMMIT);
}
