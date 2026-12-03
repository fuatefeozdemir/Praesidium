#include "../../../include/Interface/UI/SettingsMenu.h"
#include "../../../include/Interface/UI/InterfaceFont.h"
#include "../../../include/Engine/Core/UserSettingsStore.h"

#include <algorithm>

namespace {

    using namespace Data::CoreData;
    using Interface::UI::SettingsMenu::State;
    namespace Store = Engine::Core::UserSettingsStore;

    constexpr float WIDTH = 914;
    constexpr float HEIGHT = 490;
    constexpr Color BACKGROUND{17, 24, 27, 255};
    constexpr Color PANEL{25, 35, 38, 255};
    constexpr Color FIELD{32, 43, 46, 255};
    constexpr Color TEXT{239, 239, 227, 255};
    constexpr Color MUTED{166, 178, 173, 255};
    constexpr Color LINE{65, 83, 82, 255};
    constexpr Color ACCENT{232, 178, 110, 255};
    constexpr const char* OPTIONS[]{"Gemi uğultusu", "Ses efektleri", "Kamera sarsıntısı",
                                    "İnişi otomatik atla", "Tam ekran", "Pencere çözünürlüğü"};
    constexpr const char* CONTROLS[]{"Yukarı", "Sola", "Aşağı", "Sağa", "Malzeme yükle", "Külçeyi al"};
    constexpr int FIRST_CONTROL = 6;
    constexpr int RESET = FIRST_CONTROL + static_cast<int>(CONTROL_COUNT);
    constexpr int BACK = RESET + 1;
    constexpr int FOCUS_COUNT = BACK + 1;
    Font regular{};
    Font bold{};

    Camera2D Layout() {
        const float width = static_cast<float>(GetScreenWidth());
        const float height = static_cast<float>(GetScreenHeight());
        return {{width / 2, height / 2}, {WIDTH / 2, HEIGHT / 2}, 0,
                std::max(0.01f, std::min((width - 28) / WIDTH, (height - 28) / HEIGHT))};
    }

    Rectangle Row(int index) {
        if (index == RESET) return {494, 375, 176, 41};
        if (index == BACK) return {770, 429, 119, 41};
        if (index < FIRST_CONTROL) return {25, 117.0f + 42 * index, 421, 36};
        return {494, 117.0f + 42 * (index - FIRST_CONTROL), 395, 36};
    }

    void Label(const char* text, Vector2 at, float size, Color tint, Font font) {
        DrawTextEx(font, text, at, size, 0, tint);
    }

    std::string OptionValue(const UserSettings& settings, int index) {
        const auto size = RESOLUTIONS[settings.resolution];
        switch (index) {
            case 0: return std::to_string(settings.ambience) + "%";
            case 1: return std::to_string(settings.effects) + "%";
            case 2: {
                constexpr const char* strengths[]{"Kapalı", "Az", "Normal"};
                return strengths[settings.shake];
            }
            case 3: return settings.skipLaunch ? "Açık" : "Kapalı";
            case 4: return settings.fullscreen ? "Açık" : "Kapalı";
            case 5: return std::to_string(size.width) + " × " + std::to_string(size.height);
        }
        return {};
    }

    void ChangeOption(UserSettings& settings, int index, int direction) {
        switch (index) {
            case 0: settings.ambience = std::clamp(settings.ambience + 10 * direction, 0, 100); break;
            case 1: settings.effects = std::clamp(settings.effects + 10 * direction, 0, 100); break;
            case 2: settings.shake = std::clamp(settings.shake + direction, 0, 2); break;
            case 3: settings.skipLaunch = !settings.skipLaunch; break;
            case 4: settings.fullscreen = !settings.fullscreen; break;
            case 5: {
                const int count = static_cast<int>(RESOLUTIONS.size());
                settings.resolution = (settings.resolution + direction + count) % count;
                break;
            }
        }
    }

    void CaptureKey(State& state, UserSettings& settings) {
        const int key = GetKeyPressed();
        if (key == KEY_NULL) return;
        if (!Store::IsBindable(key)) {
            state.message = "Bir harf, rakam veya yön tuşu seç.";
            return;
        }
        const auto existing = std::find(settings.keys.begin(), settings.keys.end(), key);
        auto target = settings.keys.begin() + state.capturing;
        state.message.clear();
        if (existing != settings.keys.end()) {
            if (existing != target) {
                std::iter_swap(existing, target);
                state.message = "Tuşlar yer değiştirdi.";
            }
        } else {
            *target = key;
        }
        state.capturing = -1;
    }

} // namespace

namespace Interface::UI::SettingsMenu {

    void Initialize() {
        regular = LoadInterfaceFont(ASSETS_DIR "fonts/DroidSans.ttf", 48);
        bold = LoadInterfaceFont(ASSETS_DIR "fonts/DroidSans-Bold.ttf", 56);
    }

    bool Update(State& state, UserSettings& settings) {
        if (!IsWindowFocused()) return false;
        const Vector2 mouse = GetScreenToWorld2D(GetMousePosition(), Layout());
        const bool click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        if (click && CheckCollisionPointRec(mouse, Row(BACK))) return true;
        if (IsKeyPressed(KEY_ESCAPE)) {
            if (state.capturing < 0) return true;
            state.capturing = -1;
            state.message.clear();
            return false;
        }
        if (state.capturing >= 0) {
            CaptureKey(state, settings);
            return false;
        }

        if (IsKeyPressed(KEY_TAB)) {
            const int direction = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT) ? -1 : 1;
            state.focus = (state.focus + FOCUS_COUNT + direction) % FOCUS_COUNT;
        }
        if (click) {
            for (int row = 0; row < FOCUS_COUNT; ++row) {
                if (CheckCollisionPointRec(mouse, Row(row))) {
                    state.focus = row;
                    const auto bounds = Row(row);
                    if (row < FIRST_CONTROL && mouse.x >= bounds.x + 250) {
                        ChangeOption(settings, row, mouse.x < bounds.x + 290 ? -1 : 1);
                        return false;
                    }
                    if (row >= FIRST_CONTROL) {
                        if (row == RESET) settings.keys = DEFAULT_KEYS;
                        else {
                            state.capturing = row - FIRST_CONTROL;
                            while (GetKeyPressed() != KEY_NULL) {}
                        }
                    }
                    return false;
                }
            }
        }
        const bool enter = IsKeyPressed(KEY_ENTER);
        if (state.focus < FIRST_CONTROL) {
            if (IsKeyPressed(KEY_LEFT)) ChangeOption(settings, state.focus, -1);
            if (IsKeyPressed(KEY_RIGHT) || enter) ChangeOption(settings, state.focus, 1);
        } else if (enter) {
            if (state.focus == BACK) return true;
            if (state.focus == RESET) settings.keys = DEFAULT_KEYS;
            else {
                state.capturing = state.focus - FIRST_CONTROL;
                while (GetKeyPressed() != KEY_NULL) {}
            }
        }
        return false;
    }

    void Draw(const State& state, const UserSettings& settings) {
        const auto layout = Layout();
        const auto mouse = GetScreenToWorld2D(GetMousePosition(), layout);
        ClearBackground(BACKGROUND);
        BeginMode2D(layout);
        DrawRectangleRec({0, 0, WIDTH, HEIGHT}, PANEL);
        DrawRectangleLinesEx({0, 0, WIDTH, HEIGHT}, 1, LINE);
        Label("Ayarlar", {25, 15}, 36, TEXT, bold);
        Label("Ses ve görüntü", {25, 85}, 18, MUTED, bold);
        Label("Oyun tuşları", {494, 85}, 18, MUTED, bold);
        for (int row = 0; row < FOCUS_COUNT; ++row) {
            const auto bounds = Row(row);
            const bool focused = row == state.focus;
            DrawRectangleRec(bounds, CheckCollisionPointRec(mouse, bounds) ? LINE : FIELD);
            DrawRectangleLinesEx(bounds, focused ? 1.5f : 1, focused ? ACCENT : LINE);
            const Vector2 y{bounds.x + 11, bounds.y + 8};
            if (row < FIRST_CONTROL) {
                Label(OPTIONS[row], y, 17, TEXT, regular);
                Label("<", {bounds.x + 265, y.y}, 17, MUTED, regular);
                const auto value = OptionValue(settings, row);
                const float width = MeasureTextEx(regular, value.c_str(), 17, 0).x;
                Label(value.c_str(), {bounds.x + 333 - width / 2, y.y}, 17, TEXT, regular);
                Label(">", {bounds.x + 394, y.y}, 17, MUTED, regular);
            } else if (row < RESET) {
                const int control = row - FIRST_CONTROL;
                Label(CONTROLS[control], y, 17, TEXT, regular);
                const std::string key = state.capturing == control ? "Tuşa bas" : Store::KeyLabel(settings.keys[control]);
                const float width = MeasureTextEx(bold, key.c_str(), 17, 0).x;
                Label(key.c_str(), {bounds.x + bounds.width - width - 13, y.y}, 17, ACCENT, bold);
            } else {
                Label(row == RESET ? "Tuşları sıfırla" : "Geri", {y.x, y.y + 2}, 17, TEXT, bold);
            }
        }
        if (!state.message.empty()) {
            Label(state.message.c_str(), {25, 442}, 16, ACCENT, regular);
        }
        EndMode2D();
    }

    void Close() {
        UnloadFont(regular);
        UnloadFont(bold);
    }

} // namespace Interface::UI::SettingsMenu
