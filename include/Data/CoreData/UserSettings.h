#pragma once

#include <array>
#include <cstddef>

namespace Data::CoreData {

    enum class Control : std::size_t {
        MOVE_UP, MOVE_LEFT, MOVE_DOWN, MOVE_RIGHT, LOAD_INPUTS, TAKE_OUTPUT, COUNT
    };

    struct Resolution {
        int width;
        int height;
    };

    inline constexpr std::array RESOLUTIONS{
        Resolution{960, 540}, Resolution{1280, 720}, Resolution{1600, 900},
        Resolution{1920, 1080}, Resolution{2560, 1440}
    };
    inline constexpr std::size_t CONTROL_COUNT = static_cast<std::size_t>(Control::COUNT);
    inline constexpr std::array<int, CONTROL_COUNT> DEFAULT_KEYS{'W', 'A', 'S', 'D', 'E', 'F'};

    struct UserSettings {
        int ambience = 100;
        int effects = 100;
        int shake = 2;
        bool skipLaunch = false;
        bool fullscreen = false;
        int resolution = 1;
        std::array<int, CONTROL_COUNT> keys = DEFAULT_KEYS;

        int Key(Control control) const {
            return keys[static_cast<std::size_t>(control)];
        }
    };

} // namespace Data::CoreData
