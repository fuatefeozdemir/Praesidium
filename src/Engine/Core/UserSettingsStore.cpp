#include "../../../include/Engine/Core/UserSettingsStore.h"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

#include "raylib.h"

namespace {

    using namespace Data::CoreData;
    namespace fs = std::filesystem;

    fs::path SettingsPath() {
#ifdef _WIN32
        if (const wchar_t* local = _wgetenv(L"LOCALAPPDATA"); local && *local) {
            return fs::path(local) / "Praesidium" / "settings.cfg";
        }
#else
        if (const char* config = std::getenv("XDG_CONFIG_HOME"); config && *config) {
            return fs::path(config) / "Praesidium" / "settings.cfg";
        }
        if (const char* home = std::getenv("HOME"); home && *home) {
            return fs::path(home) / ".config" / "Praesidium" / "settings.cfg";
        }
#endif
        return fs::path("settings.cfg");
    }

} // namespace

namespace Engine::Core::UserSettingsStore {

    UserSettings Load() {
        UserSettings settings;
        std::ifstream file(SettingsPath());
        for (std::string line; std::getline(file, line);) {
            std::istringstream entry(line);
            std::string name;
            int value;
            if (!(entry >> name >> value)) {
                continue;
            }
            if (name == "ambience") settings.ambience = std::clamp(value, 0, 100);
            else if (name == "effects") settings.effects = std::clamp(value, 0, 100);
            else if (name == "shake") settings.shake = std::clamp(value, 0, 2);
            else if (name == "skip_launch") settings.skipLaunch = value == 1;
            else if (name == "fullscreen") settings.fullscreen = value == 1;
            else if (name == "resolution") {
                settings.resolution = std::clamp(value, 0, static_cast<int>(RESOLUTIONS.size()) - 1);
            } else if (name == "key") {
                int key;
                if (value >= 0 && value < static_cast<int>(CONTROL_COUNT) && entry >> key && IsBindable(key)) {
                    settings.keys[value] = key;
                }
            }
        }
        auto sortedKeys = settings.keys;
        std::sort(sortedKeys.begin(), sortedKeys.end());
        if (std::adjacent_find(sortedKeys.begin(), sortedKeys.end()) != sortedKeys.end()) {
            settings.keys = DEFAULT_KEYS;
        }
        return settings;
    }

    bool Save(const UserSettings& settings) {
        const fs::path path = SettingsPath();
        std::error_code error;
        if (path.has_parent_path()) {
            fs::create_directories(path.parent_path(), error);
            if (error) return false;
        }

        fs::path temporary = path;
        temporary += ".tmp";
        std::ofstream file(temporary, std::ios::trunc);
        if (!file) return false;
        file << "ambience " << settings.ambience << '\n'
             << "effects " << settings.effects << '\n'
             << "shake " << settings.shake << '\n'
             << "skip_launch " << settings.skipLaunch << '\n'
             << "fullscreen " << settings.fullscreen << '\n'
             << "resolution " << settings.resolution << '\n';
        for (std::size_t i = 0; i < CONTROL_COUNT; ++i) {
            file << "key " << i << ' ' << settings.keys[i] << '\n';
        }
        file.close();
        if (file) {
            fs::rename(temporary, path, error);
            if (!error) return true;
        }
        fs::remove(temporary, error);
        return false;
    }

    void ApplyDisplay(const UserSettings& settings) {
        if (IsWindowFullscreen()) ToggleFullscreen();
        const auto& size = RESOLUTIONS[settings.resolution];
        SetWindowSize(size.width, size.height);
        if (settings.fullscreen) ToggleFullscreen();
    }

    bool IsBindable(int key) {
        return (key >= KEY_A && key <= KEY_Z) || (key >= KEY_ZERO && key <= KEY_NINE) ||
               key == KEY_UP || key == KEY_LEFT || key == KEY_DOWN || key == KEY_RIGHT;
    }

    std::string KeyLabel(int key) {
        switch (key) {
            case KEY_UP: return "Yukari";
            case KEY_LEFT: return "Sol";
            case KEY_DOWN: return "Asagi";
            case KEY_RIGHT: return "Sag";
            default: return std::string(1, static_cast<char>(key));
        }
    }

} // namespace Engine::Core::UserSettingsStore
