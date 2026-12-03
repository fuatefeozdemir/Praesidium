#include "../../../include/Interface/UI/CharacterSetupRenderer.h"
#include "../../../include/Interface/UI/LaunchBayRenderer.h"
#include "../../../include/Interface/World/PlayerRenderer.h"

#include <algorithm>
#include <array>
#include <numeric>

#include "raylib.h"

namespace {

    namespace Body = Interface::World::PlayerRenderer;
    namespace Bay = Interface::UI::LaunchBayRenderer;
    using Data::EntityData::BodyColor;

    constexpr float WIDTH = 850.0f;
    constexpr float HEIGHT = 451.0f;
    constexpr int NAME_LIMIT = 24;
    constexpr Color BACKGROUND{23, 30, 32, 255};
    constexpr Color FIELD{29, 38, 39, 255};
    constexpr Color LINE{65, 78, 78, 255};
    constexpr Color TEXT{239, 239, 227, 255};
    constexpr Color MUTED{166, 178, 173, 255};
    constexpr Color ACCENT{232, 178, 110, 255};

    constexpr Rectangle NAME_FIELD{0, 172, 338, 44};
    constexpr Rectangle PREVIEW{394, 0, 456, 353};
    constexpr Rectangle BACK{0, 403, 78, 46};
    constexpr Rectangle DEPLOY{664, 403, 186, 46};
    constexpr Rectangle SKIP{690, 403, 160, 46};

    struct ColorOption {
        BodyColor value;
        const char* label;
        Rectangle hitbox;
    };

    constexpr ColorOption PALETTE[]{
        {BodyColor::OCHRE, "Oker", {0, 261, 44, 44}},
        {BodyColor::STEEL_BLUE, "Mavi", {52, 261, 44, 44}},
        {BodyColor::MOSS, "Yeşil", {104, 261, 44, 44}},
        {BodyColor::RUST, "Kızıl", {156, 261, 44, 44}},
        {BodyColor::IVORY, "Fildişi", {0, 310, 44, 44}},
        {BodyColor::LAVENDER, "Mor", {52, 310, 44, 44}},
        {BodyColor::TEAL, "Turkuaz", {104, 310, 44, 44}},
        {BodyColor::GRAPHITE, "Grafit", {156, 310, 44, 44}},
    };

    Font font{};
    Font boldFont{};

    Camera2D GetLayout() {
        const auto width = static_cast<float>(GetScreenWidth());
        const auto height = static_cast<float>(GetScreenHeight());
        const float scale = std::max(0.01f, std::min({(width - 28) / WIDTH, (height - 28) / HEIGHT, 1.2f}));
        return {{width / 2, height / 2}, {WIDTH / 2, HEIGHT / 2}, 0, scale};
    }

    void Label(const char* text, Vector2 position, float size, Color color, Font face) {
        DrawTextEx(face, text, position, size, 0, color);
    }

    void Box(Rectangle bounds, Color background, Color border) {
        DrawRectangleRec(bounds, background);
        DrawRectangleLinesEx(bounds, 1, border);
    }

    void DrawActions(Vector2 mouse, bool canDeploy) {
        const bool hover = canDeploy && CheckCollisionPointRec(mouse, DEPLOY);
        DrawRectangleRec(DEPLOY, canDeploy ? (hover ? TEXT : ACCENT) : FIELD);
        Label("İnişi başlat", {DEPLOY.x + 18, DEPLOY.y + 13}, 18,
              canDeploy ? BACKGROUND : MUTED, boldFont);
        Label("Enter", {DEPLOY.x + 130, DEPLOY.y + 15}, 14,
              canDeploy ? BACKGROUND : MUTED, font);
        Label("Geri", {BACK.x, BACK.y + 13}, 18,
              CheckCollisionPointRec(mouse, BACK) ? ACCENT : MUTED, boldFont);
    }

    void DrawBay(Camera2D layout, BodyColor color, float progress) {
        const Vector2 topLeft = GetWorldToScreen2D({PREVIEW.x, PREVIEW.y}, layout);
        BeginScissorMode(static_cast<int>(topLeft.x), static_cast<int>(topLeft.y),
                         static_cast<int>(PREVIEW.width * layout.zoom),
                         static_cast<int>(PREVIEW.height * layout.zoom));
        Bay::Draw(PREVIEW, color, progress);
        EndScissorMode();
        DrawRectangleLinesEx(PREVIEW, 1, LINE);
    }

    bool CanDeploy(const std::string& name) {
        return name.find_first_not_of(' ') != std::string::npos;
    }

    void EditName(std::string& name) {
        if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && !name.empty()) {
            auto last = name.size() - 1;
            while (last > 0 && (static_cast<unsigned char>(name[last]) & 0xC0) == 0x80) {
                --last;
            }
            name.erase(last);
        }

        for (int point = GetCharPressed(); point != 0; point = GetCharPressed()) {
            const bool supported = point >= 32 && point <= 382 &&
                font.glyphs[GetGlyphIndex(font, point)].value == point;
            if (supported && GetCodepointCount(name.c_str()) < NAME_LIMIT) {
                int bytes = 0;
                const char* codepoint = CodepointToUTF8(point, &bytes);
                name.append(codepoint, bytes);
            }
        }
    }

} // namespace

namespace Interface::UI::CharacterSetupRenderer {

    void Initialize() {
        constexpr int asciiCount = 127 - 32;
        std::array<int, asciiCount + (383 - 160)> codepoints{};
        std::iota(codepoints.begin(), codepoints.begin() + asciiCount, 32);
        std::iota(codepoints.begin() + asciiCount, codepoints.end(), 160);
        font = LoadFontEx(ASSETS_DIR "fonts/DroidSans.ttf", 48, codepoints.data(),
                          static_cast<int>(codepoints.size()));
        boldFont = LoadFontEx(ASSETS_DIR "fonts/DroidSans-Bold.ttf", 56, codepoints.data(),
                             static_cast<int>(codepoints.size()));
        SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
        SetTextureFilter(boldFont.texture, TEXTURE_FILTER_BILINEAR);
        Bay::Initialize();
    }

    Action UpdateForm(Form& form) {
        if (!IsWindowFocused()) {
            return Action::NONE;
        }

        const Vector2 mouse = GetScreenToWorld2D(GetMousePosition(), GetLayout());
        const bool clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        const auto clickedOn = [&](Rectangle bounds) {
            return clicked && CheckCollisionPointRec(mouse, bounds);
        };

        if (IsKeyPressed(KEY_ESCAPE) || clickedOn(BACK)) {
            return Action::BACK;
        }

        if (clicked) {
            form.editingName = clickedOn(NAME_FIELD);
            for (const auto& option : PALETTE) {
                if (clickedOn(option.hitbox)) {
                    form.bodyColor = option.value;
                }
            }
        }

        if (form.editingName) {
            EditName(form.name);
        }

        if (CanDeploy(form.name) && (clickedOn(DEPLOY) || IsKeyPressed(KEY_ENTER))) {
            form.name.erase(form.name.find_last_not_of(' ') + 1);
            form.name.erase(0, form.name.find_first_not_of(' '));
            return Action::DEPLOY;
        }

        return Action::NONE;
    }

    bool SkipLaunchRequested() {
        if (!IsWindowFocused()) {
            return false;
        }
        const auto mouse = GetScreenToWorld2D(GetMousePosition(), GetLayout());
        return IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_SPACE) ||
               (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouse, SKIP));
    }

    void Draw(const Form& form) {
        const Camera2D layout = GetLayout();
        const Vector2 mouse = GetScreenToWorld2D(GetMousePosition(), layout);
        ClearBackground(BACKGROUND);
        BeginMode2D(layout);
        Label("İniş hazırlığı", {0, 8}, 48, TEXT, boldFont);
        Label("İlk koloninin altyapısını yeniden kur", {0, 85}, 18, MUTED, font);
        Label("ve Praesidium Shield ağını devreye al.", {0, 111}, 18, MUTED, font);

        Label("Karakter adı", {0, 148}, 16, TEXT, boldFont);
        Box(NAME_FIELD, FIELD, form.editingName ? ACCENT : LINE);
        constexpr float nameX = NAME_FIELD.x + 13;
        float caretX = nameX;
        if (form.name.empty()) {
            Label("Adını gir", {nameX + 4, NAME_FIELD.y + 12}, 18, MUTED, font);
        } else {
            const float textWidth = MeasureTextEx(font, form.name.c_str(), 20, 0).x;
            const float size = 20 * std::min(1.0f, (NAME_FIELD.width - 30) / textWidth);
            Label(form.name.c_str(), {nameX, NAME_FIELD.y + (NAME_FIELD.height - size) / 2}, size, TEXT, font);
            caretX += MeasureTextEx(font, form.name.c_str(), size, 0).x + 2;
        }
        if (form.editingName && static_cast<int>(GetTime() * 2) % 2 == 0) {
            DrawRectangleRec({caretX, NAME_FIELD.y + 12, 1, 20}, ACCENT);
        }

        DrawBay(layout, form.bodyColor, 0);
        Label("Fırlatma yuvası", {PREVIEW.x, 365}, 15, MUTED, font);

        Label("Gövde rengi", {0, 237}, 16, TEXT, boldFont);
        for (const auto& option : PALETTE) {
            const bool selected = option.value == form.bodyColor;
            const bool hovered = CheckCollisionPointRec(mouse, option.hitbox);
            const Vector2 center{option.hitbox.x + option.hitbox.width / 2,
                                 option.hitbox.y + option.hitbox.height / 2};
            if (selected || hovered) {
                DrawCircleV(center, 21, selected ? ACCENT : LINE);
                DrawCircleV(center, 19, BACKGROUND);
            }
            DrawCircleV(center, 16, Body::GetBodyColor(option.value));
            if (selected) {
                Label(option.label, {223, 274}, 16, MUTED, font);
            }
        }

        DrawLineV({0, 391}, {WIDTH, 391}, LINE);
        DrawActions(mouse, CanDeploy(form.name));
        EndMode2D();
    }

    void DrawLaunch(const Form& form, float progress) {
        const Camera2D layout = GetLayout();
        const Vector2 mouse = GetScreenToWorld2D(GetMousePosition(), layout);
        ClearBackground(BACKGROUND);
        BeginMode2D(layout);
        const char* status = progress < 0.23f ? "Yuva açılıyor" : "Kapsül yolda";
        Label(status, {0, 94}, 42, TEXT, boldFont);
        DrawRectangleRec({0, 178, 266, 3}, LINE);
        DrawRectangleRec({0, 178, 266 * progress, 3}, ACCENT);
        DrawBay(layout, form.bodyColor, progress);
        DrawLineV({0, 391}, {WIDTH, 391}, LINE);
        Box(SKIP, CheckCollisionPointRec(mouse, SKIP) ? FIELD : BACKGROUND, LINE);
        Label("Atla", {SKIP.x + 15, SKIP.y + 12}, 18, TEXT, boldFont);
        Label("Esc", {SKIP.x + 112, SKIP.y + 14}, 15, MUTED, font);
        EndMode2D();
        const float fade = std::clamp((progress - 0.83f) / 0.17f, 0.0f, 1.0f);
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, fade));
    }

    void Close() {
        Bay::Close();
        UnloadFont(font);
        UnloadFont(boldFont);
    }

} // namespace Interface::UI::CharacterSetupRenderer
