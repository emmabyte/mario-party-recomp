// The settings: RecompFrontend's General, Controls, Graphics, Sound and Mods tabs, with its default bindings. Its own
// Graphics options carry what a recomp needs: Resolution and MS Anti-Aliasing (high resolution), Framerate
// (interpolation to the display's rate) and Aspect Ratio and HUD Placement (widescreen). The General tab ends with the
// board's options, Board Movement and Map Scrolling, which lib/mario-party-engine's src/board_options.cpp words and
// us.toml hooks. The Graphics tab ends with Input Lag (src/input_lag.cpp in the engine). Then Online, netplay's
// (src/netplay/online_tab.cpp).

#include <atomic>
#include <filesystem>
#include <string>
#include <variant>
#include <vector>

#include "recomp.h"

#include "recompui/config.h"
#include "util/file.h"
#include "../../lib/mario-party-engine/src/board_options.h"
#include "../../lib/mario-party-engine/src/input_lag.h"
#include "../../lib/mario-party-engine/src/texture_filter.h"
#include "marioparty.h"
#include "../netplay/netplay.h"


namespace {
    enum class Zoom2DBackgrounds {
        ZoomToFill,
        Original4x3,
        OptionCount
    };
    const std::vector<recomp::config::ConfigOptionEnumOption> zoom_2d_bg_options = {
        {Zoom2DBackgrounds::ZoomToFill, "Zoom to Fill", "Zoom to Fill"},
        {Zoom2DBackgrounds::Original4x3, "4:3", "4:3"},
    };
    const std::string zoom_2d_bg_option = "zoom_2d_backgrounds";
    constexpr Zoom2DBackgrounds default_zoom_2d_bg = Zoom2DBackgrounds::ZoomToFill;

    std::atomic<bool> zoom_2d_backgrounds_enabled{true};

    void set_zoom_2d_bg(Zoom2DBackgrounds mode) {
        zoom_2d_backgrounds_enabled.store(mode == Zoom2DBackgrounds::ZoomToFill, std::memory_order_relaxed);
    }
}

extern "C" void recomp_zoom_2d_backgrounds(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    ctx->r2 = zoom_2d_backgrounds_enabled.load(std::memory_order_relaxed) ? 1 : 0;
}

void marioparty::init_config() {
    std::filesystem::path app_dir = recompui::file::get_app_folder_path();
    if (!app_dir.empty()) {
        std::filesystem::create_directories(app_dir);
    }

    recompui::config::GeneralTabOptions general_options{};
    general_options.has_rumble_strength = true;
    general_options.has_gyro_sensitivity = true;
    general_options.has_mouse_sensitivity = true;
    recomp::config::Config& general = recompui::config::create_general_tab(general_options);
    mp_board_options::add(general);
    recompui::config::create_controls_tab();
    recomp::config::Config& graphics = recompui::config::create_graphics_tab();
    mp_texture_filter::default_nearest(graphics);
    mp_input_lag::add(graphics);
    graphics.add_enum_option(
        zoom_2d_bg_option,
        "2D Backgrounds",
        "How 4:3 2D background artwork is displayed in widescreen."
        "<br/>"
        "<b>Zoom to Fill:</b> zooms 2D backgrounds to fill widescreen displays. "
        "<b>4:3:</b> keeps 2D backgrounds in their original uncropped 4:3 framing.",
        zoom_2d_bg_options,
        default_zoom_2d_bg
    );
    set_zoom_2d_bg(default_zoom_2d_bg);
    graphics.add_option_change_callback(zoom_2d_bg_option,
        [](recomp::config::ConfigValueVariant cur_value, recomp::config::ConfigValueVariant,
            recomp::config::OptionChangeContext change_context) {
            if (change_context != recomp::config::OptionChangeContext::Temporary) {
                set_zoom_2d_bg(static_cast<Zoom2DBackgrounds>(std::get<uint32_t>(cur_value)));
            }
        });
    recompui::config::create_sound_tab();
    recompui::config::create_mods_tab();
    mp_netplay::add_settings_tab();
    recompui::config::finalize();
}
