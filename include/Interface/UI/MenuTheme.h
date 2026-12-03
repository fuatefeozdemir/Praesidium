#pragma once

#include <algorithm>
#include <array>
#include <numeric>

#include "raylib.h"

namespace Interface::UI::MenuTheme {

    inline constexpr Color IVORY{243, 235, 219, 255};
    inline constexpr Color LABEL{181, 194, 209, 255};
    inline constexpr Color BRASS{206, 169, 115, 255};
    inline constexpr Color BRASS_EDGE{136, 111, 80, 255};
    inline constexpr Color READY_BLUE{132, 202, 231, 255};

    inline Font LoadHeadingFont(int size) {
        constexpr std::array turkish{0x00C7, 0x011E, 0x0130, 0x00D6, 0x015E, 0x00DC,
                                     0x00E7, 0x011F, 0x0131, 0x00F6, 0x015F, 0x00FC};
        constexpr int asciiCount = 127 - 32;
        std::array<int, asciiCount + turkish.size()> characters{};
        std::iota(characters.begin(), characters.begin() + asciiCount, 32);
        std::copy(turkish.begin(), turkish.end(), characters.begin() + asciiCount);
        Font font = LoadFontEx(ASSETS_DIR "fonts/theme_font.ttf", size, characters.data(),
                              static_cast<int>(characters.size()));
        SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
        return font;
    }

    inline void DrawFocusRule(float centerX, float y, float width, float visibility = 1.0f) {
        const float activeWidth = width * visibility;
        DrawRectangleRec({centerX - activeWidth * 0.5f, y, activeWidth, 2}, Fade(BRASS, visibility));
    }

} // namespace Interface::UI::MenuTheme
