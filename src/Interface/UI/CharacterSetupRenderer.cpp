#include "../../../include/Interface/UI/CharacterSetupRenderer.h"
#include "../../../include/Interface/UI/InterfaceFont.h"
#include "../../../include/Interface/UI/MenuTheme.h"
#include "../../../include/Interface/UI/LaunchBayRenderer.h"
#include "../../../include/Interface/World/PlayerRenderer.h"

#include <algorithm>
#include <iterator>

#include "raylib.h"

namespace {

    namespace Body = Interface::World::PlayerRenderer;
    namespace Bay = Interface::UI::LaunchBayRenderer;
    namespace Theme = Interface::UI::MenuTheme;
    using Data::EntityData::BodyColor;
    using Interface::UI::CharacterSetupRenderer::Focus;
    using Interface::UI::CharacterSetupRenderer::Form;

    constexpr float WIDTH = 1120.0f;
    constexpr float HEIGHT = 630.0f;
    constexpr int NAME_LIMIT = 24;
    constexpr Color BACKGROUND{12, 17, 29, 255};
    constexpr Color FIELD{18, 26, 43, 255};
    constexpr Color LINE{70, 84, 107, 255};
    constexpr Color BUTTON_HOVER{34, 49, 68, 255};
    constexpr Color TEXT = Theme::IVORY;
    constexpr Color MUTED = Theme::LABEL;
    constexpr Color ACCENT = Theme::BRASS;

    constexpr Rectangle CONSOLE{30, 88, 354, 487};
    constexpr Rectangle NAME_FIELD{61, 247, 289, 45};
    constexpr Rectangle PREVIEW{428, 91, 629, 385};
    constexpr Rectangle BACK{61, 508, 68, 48};
    constexpr Rectangle DEPLOY{164, 508, 186, 48};
    constexpr Rectangle SKIP{190, 508, 160, 48};
    constexpr Rectangle SETTINGS{238, 121, 112, 35};

    struct ColorOption {
        BodyColor value;
        const char* label;
        Rectangle hitbox;
    };

    constexpr ColorOption PALETTE[]{
        {BodyColor::OCHRE, "Oker", {61, 355, 44, 44}},
        {BodyColor::STEEL_BLUE, "Mavi", {112, 355, 44, 44}},
        {BodyColor::MOSS, "Yeşil", {163, 355, 44, 44}},
        {BodyColor::RUST, "Kızıl", {214, 355, 44, 44}},
        {BodyColor::IVORY, "Fildişi", {61, 406, 44, 44}},
        {BodyColor::LAVENDER, "Mor", {112, 406, 44, 44}},
        {BodyColor::TEAL, "Turkuaz", {163, 406, 44, 44}},
        {BodyColor::GRAPHITE, "Grafit", {214, 406, 44, 44}},
    };

    Font font{};
    Font boldFont{};
    Font headingFont{};

    Camera2D GetLayout() {
        const auto width = static_cast<float>(GetScreenWidth());
        const auto height = static_cast<float>(GetScreenHeight());
        const float scale = std::max(0.01f, std::min(width / WIDTH, height / HEIGHT));
        return {{width / 2, height / 2}, {WIDTH / 2, HEIGHT / 2}, 0, scale};
    }

    void Label(const char* text, Vector2 position, float size, Color color, Font face) {
        DrawTextEx(face, text, position, size, 0, color);
    }

    void Heading(const char* text, Vector2 position) {
        constexpr float preferredSize = 38;
        constexpr float width = 289;
        constexpr float tracking = 0.5f;
        const float measured = MeasureTextEx(headingFont, text, preferredSize, tracking).x;
        const float scale = std::min(1.0f, width / measured);
        DrawTextEx(headingFont, text, position, preferredSize * scale, tracking * scale, TEXT);
    }

    void Box(Rectangle bounds, Color background, Color border) {
        DrawRectangleRec(bounds, background);
        DrawRectangleLinesEx(bounds, 1, border);
    }

    void DrawBezel(Rectangle bounds, float corner, Color color, Color edge) {
        const float x = bounds.x;
        const float y = bounds.y;
        const float right = x + bounds.width;
        const float bottom = y + bounds.height;
        const Vector2 outline[]{
            {x + corner, y}, {x, y + corner}, {x, bottom - corner}, {x + corner, bottom},
            {right - corner, bottom}, {right, bottom - corner}, {right, y + corner}, {right - corner, y}
        };

        DrawTriangleFan(outline, 8, color);
        for (int i = 0; i < 8; ++i) {
            DrawLineEx(outline[i], outline[(i + 1) % 8], 1.3f, edge);
        }
    }

    void DrawCabin() {
        DrawRectangleGradientV(0, 0, static_cast<int>(WIDTH), static_cast<int>(HEIGHT),
                               {35, 47, 68, 255}, BACKGROUND);
        const Vector2 canopy[]{{0, 0}, {0, 72}, {200, 43}, {912, 43}, {WIDTH, 72}, {WIDTH, 0}};
        DrawTriangleFan(canopy, 6, {15, 23, 38, 255});
        DrawLineEx({0, 74}, {200, 45}, 3, LINE);
        DrawLineEx({200, 45}, {912, 45}, 3, LINE);
        DrawLineEx({912, 45}, {WIDTH, 74}, 3, LINE);
        DrawRectangleGradientV(221, 32, 675, 56, {250, 188, 108, 35}, BLANK);
        DrawRectangleRec({221, 30, 675, 4}, {169, 128, 82, 255});
        DrawRectangleRec({221, 30, 675, 1}, {247, 205, 145, 255});

        const Vector2 deck[]{{0, 529}, {0, HEIGHT}, {WIDTH, HEIGHT}, {WIDTH, 517}, {619, 493}};
        DrawTriangleFan(deck, 5, {24, 34, 51, 255});
        DrawLineEx({0, 529}, {619, 493}, 2, LINE);
        DrawLineEx({619, 493}, {WIDTH, 517}, 2, LINE);
        DrawLineEx({397, 557}, {WIDTH, 580}, 2, {45, 60, 81, 255});
        DrawBezel({770, 521, 279, 39}, 14, {17, 25, 40, 255}, {42, 56, 77, 255});
        for (int i = 0; i < 8; ++i) {
            const float x = 792.0f + 19 * i;
            DrawLineEx({x, 571}, {x + 8, 583}, 3, {51, 65, 89, 255});
        }

        DrawBezel({CONSOLE.x + 3, CONSOLE.y + 9, CONSOLE.width, CONSOLE.height},
                  24, {9, 14, 24, 255}, BACKGROUND);
        DrawBezel(CONSOLE, 24, {40, 52, 73, 255}, Theme::BRASS_EDGE);
        DrawBezel({44, 102, 325, 460}, 15, {22, 32, 50, 255}, {16, 25, 41, 255});
        DrawLineEx({72, 113}, {340, 113}, 1.4f, LINE);
        DrawRectangleRec({62, 123, 27, 2}, ACCENT);
        DrawLineEx({61, 490}, {350, 490}, 1.0f, LINE);
        for (const float y : {114.0f, 549.0f}) {
            DrawCircleV({42, y}, 2.4f, Theme::BRASS_EDGE);
            DrawCircleV({373, y}, 2.4f, Theme::BRASS_EDGE);
        }
    }

    bool CanDeploy(const std::string& name);

    void DrawSecondaryButton(Rectangle bounds, const char* label, float offset, float size,
                             bool active) {
        Box(bounds, active ? BUTTON_HOVER : FIELD, active ? Theme::BRASS_EDGE : LINE);
        Label(label, {bounds.x + offset, bounds.y + (bounds.height - size) * 0.5f}, size,
              active ? TEXT : MUTED, boldFont);
        if (active) {
            Theme::DrawFocusRule(bounds.x + bounds.width * 0.5f, bounds.y + bounds.height - 5,
                                 bounds.width * 0.55f);
        }
    }

    void DrawActions(Vector2 mouse, const Form& form) {
        const bool canDeploy = CanDeploy(form.name);
        const bool deployFocused = form.focus == Focus::DEPLOY || CheckCollisionPointRec(mouse, DEPLOY);
        DrawRectangleRec({DEPLOY.x, DEPLOY.y + 4, DEPLOY.width, DEPLOY.height}, BACKGROUND);
        Box(DEPLOY, canDeploy && deployFocused ? BUTTON_HOVER : FIELD,
            canDeploy ? Theme::BRASS_EDGE : LINE);
        DrawRectangleLinesEx({DEPLOY.x + 3, DEPLOY.y + 3, DEPLOY.width - 6, DEPLOY.height - 6}, 1, LINE);
        const float labelWidth = MeasureTextEx(boldFont, "İnişi başlat", 18, 0).x;
        Label("İnişi başlat", {DEPLOY.x + (DEPLOY.width - labelWidth) * 0.5f, DEPLOY.y + 13}, 18,
              canDeploy ? TEXT : MUTED, boldFont);
        DrawCircleV({DEPLOY.x + 17, DEPLOY.y + 23}, 3, canDeploy ? Theme::READY_BLUE : LINE);
        if (deployFocused) {
            Theme::DrawFocusRule(DEPLOY.x + DEPLOY.width * 0.5f, DEPLOY.y + DEPLOY.height - 8,
                                 DEPLOY.width * 0.5f, canDeploy ? 1.0f : 0.55f);
        }

        DrawSecondaryButton(BACK, "Geri", 8, 18,
                            form.focus == Focus::BACK || CheckCollisionPointRec(mouse, BACK));
        DrawSecondaryButton(SETTINGS, "Ayarlar", 23, 16,
                            form.focus == Focus::SETTINGS || CheckCollisionPointRec(mouse, SETTINGS));
    }

    void DrawBay(Camera2D layout, const Form& form, float progress, float shakeStrength) {
        const auto& window = PREVIEW;
        const float right = window.x + window.width;
        const float floor = window.y + window.height;
        constexpr float chamfer = 43;
        constexpr Color seal{14, 21, 34, 255};
        DrawBezel({window.x - 24, window.y - 25, window.width + 49, window.height + 56},
                  47, {40, 54, 73, 255}, Theme::BRASS_EDGE);
        DrawBezel({window.x - 10, window.y - 10, window.width + 20, window.height + 20},
                  19, seal, {16, 24, 39, 255});

        const Vector2 topLeft = GetWorldToScreen2D({PREVIEW.x, PREVIEW.y}, layout);
        BeginScissorMode(static_cast<int>(topLeft.x), static_cast<int>(topLeft.y),
                         static_cast<int>(PREVIEW.width * layout.zoom),
                         static_cast<int>(PREVIEW.height * layout.zoom));
        Bay::DrawExterior(PREVIEW, progress, shakeStrength);
        EndScissorMode();

        DrawTriangle({window.x, window.y}, {window.x, window.y + chamfer}, {window.x + chamfer, window.y}, seal);
        DrawTriangle({right, window.y}, {right - chamfer, window.y}, {right, window.y + chamfer}, seal);
        DrawTriangle({window.x, floor}, {window.x + chamfer, floor}, {window.x, floor - chamfer}, seal);
        DrawTriangle({right, floor}, {right, floor - chamfer}, {right - chamfer, floor}, seal);
        const Vector2 reflection[]{
            {window.x + 95, window.y + 7}, {window.x + 52, window.y + 93},
            {window.x + 71, window.y + 93}, {window.x + 114, window.y + 7}
        };
        DrawTriangleFan(reflection, 4, Fade(Theme::READY_BLUE, 0.06f));
        const Vector2 trim[]{
            {window.x + chamfer, window.y}, {window.x, window.y + chamfer},
            {window.x, floor - chamfer}, {window.x + chamfer, floor},
            {right - chamfer, floor}, {right, floor - chamfer},
            {right, window.y + chamfer}, {right - chamfer, window.y}
        };
        for (int i = 0; i < 8; ++i) {
            DrawLineEx(trim[i], trim[(i + 1) % 8], 2, {87, 108, 134, 255});
        }
        DrawLineEx({window.x + 80, window.y + 3}, {right - 80, window.y + 3},
                   2, Fade(ACCENT, 0.31f));
        DrawLineEx({window.x + 70, floor + 15}, {right - 70, floor + 15}, 2, LINE);
        Bay::DrawLauncher(PREVIEW, form.bodyColor, progress, shakeStrength);
        if (CanDeploy(form.name)) {
            const float width = MeasureTextEx(boldFont, form.name.c_str(), 18, 0).x;
            Label(form.name.c_str(), {807, 530}, 18 * std::min(1.0f, 215 / width), TEXT, boldFont);
        }
        DrawCircleV({791, 540}, 3.5f, CanDeploy(form.name) ? Theme::READY_BLUE : ACCENT);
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
        font = LoadInterfaceFont(ASSETS_DIR "fonts/DroidSans.ttf", 48);
        boldFont = LoadInterfaceFont(ASSETS_DIR "fonts/DroidSans-Bold.ttf", 56);
        headingFont = Theme::LoadHeadingFont(64);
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

        if (IsKeyPressed(KEY_TAB)) {
            const bool reverse = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
            constexpr int count = static_cast<int>(Focus::COUNT);
            form.focus = static_cast<Focus>((static_cast<int>(form.focus) + count + (reverse ? -1 : 1)) % count);
        }
        const bool enter = IsKeyPressed(KEY_ENTER);
        const bool activate = enter || IsKeyPressed(KEY_SPACE);
        if (clickedOn(SETTINGS) || (form.focus == Focus::SETTINGS && activate)) {
            form.focus = Focus::SETTINGS;
            return Action::SETTINGS;
        }
        if (form.focus == Focus::BACK && activate) return Action::BACK;

        if (clicked) {
            if (clickedOn(NAME_FIELD)) form.focus = Focus::NAME;
            if (clickedOn(DEPLOY)) form.focus = Focus::DEPLOY;
            for (const auto& option : PALETTE) {
                if (clickedOn(option.hitbox)) {
                    form.bodyColor = option.value;
                    form.focus = Focus::PALETTE;
                }
            }
        }

        if (form.focus == Focus::NAME) {
            EditName(form.name);
        }
        if (form.focus == Focus::PALETTE) {
            int step = 0;
            if (IsKeyPressed(KEY_LEFT)) step = -1;
            if (IsKeyPressed(KEY_RIGHT)) step = 1;
            if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_DOWN)) step = 4;
            if (step != 0) {
                const auto* selected = std::find_if(std::begin(PALETTE), std::end(PALETTE),
                    [&](const ColorOption& option) { return option.value == form.bodyColor; });
                const auto count = std::ssize(PALETTE);
                form.bodyColor = PALETTE[(selected - std::begin(PALETTE) + count + step) % count].value;
            }
        }

        if (CanDeploy(form.name) && (clickedOn(DEPLOY) || (form.focus == Focus::DEPLOY && activate) ||
                                     (form.focus == Focus::NAME && enter))) {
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
        DrawCabin();
        DrawBay(layout, form, 0, 0);
        Heading("İniş hazırlığı", {61, 159});

        Label("Karakter adı", {61, 223}, 16, TEXT, boldFont);
        Box(NAME_FIELD, FIELD, form.focus == Focus::NAME ? ACCENT : LINE);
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
        if (form.focus == Focus::NAME && static_cast<int>(GetTime() * 2) % 2 == 0) {
            DrawRectangleRec({caretX, NAME_FIELD.y + 12, 1, 20}, ACCENT);
        }
        if (!CanDeploy(form.name)) {
            Label("İniş için bir ad gir.", {61, 302}, 15, MUTED, font);
        }

        Label("Gövde rengi", {61, 330}, 16, TEXT, boldFont);
        for (const auto& option : PALETTE) {
            const bool selected = option.value == form.bodyColor;
            const bool hovered = CheckCollisionPointRec(mouse, option.hitbox);
            const Vector2 center{option.hitbox.x + option.hitbox.width / 2,
                                 option.hitbox.y + option.hitbox.height / 2};
            if (selected || hovered) {
                DrawCircleV(center, 21, selected ? ACCENT : LINE);
                if (selected && form.focus == Focus::PALETTE) {
                    DrawRing(center, 21, 23, 0, 360, 32, TEXT);
                }
                DrawCircleV(center, 19, BACKGROUND);
            }
            DrawCircleV(center, 16, Body::GetBodyColor(option.value));
            if (selected) {
                Label(option.label, {270, 370}, 16, MUTED, font);
            }
        }

        DrawActions(mouse, form);
        EndMode2D();
    }

    void DrawLaunch(const Form& form, float progress, float shakeStrength) {
        const Camera2D layout = GetLayout();
        const Vector2 mouse = GetScreenToWorld2D(GetMousePosition(), layout);
        ClearBackground(BACKGROUND);
        BeginMode2D(layout);
        DrawCabin();
        DrawBay(layout, form, progress, shakeStrength);
        const char* status = progress < 0.23f ? "Yuva açılıyor" : "Kapsül yolda";
        Heading(status, {61, 207});
        DrawRectangleRec({61, 282, 289, 3}, LINE);
        DrawRectangleRec({61, 282, 289 * progress, 3}, ACCENT);
        DrawSecondaryButton(SKIP, "Atla", 15, 18, CheckCollisionPointRec(mouse, SKIP));
        Label("Esc", {SKIP.x + 112, SKIP.y + 14}, 15, MUTED, font);
        EndMode2D();
        const float fade = std::clamp((progress - 0.83f) / 0.17f, 0.0f, 1.0f);
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, fade));
    }

    void Close() {
        Bay::Close();
        UnloadFont(font);
        UnloadFont(boldFont);
        UnloadFont(headingFont);
    }

} // namespace Interface::UI::CharacterSetupRenderer
