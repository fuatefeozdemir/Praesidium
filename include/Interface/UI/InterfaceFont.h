#pragma once

#include <array>
#include <numeric>

#include "raylib.h"

namespace Interface::UI {

    inline Font LoadInterfaceFont(const char* path, int size) {
        constexpr int asciiCount = 127 - 32;
        std::array<int, asciiCount + (383 - 160)> codepoints{};
        std::iota(codepoints.begin(), codepoints.begin() + asciiCount, 32);
        std::iota(codepoints.begin() + asciiCount, codepoints.end(), 160);
        Font font = LoadFontEx(path, size, codepoints.data(), static_cast<int>(codepoints.size()));
        SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
        return font;
    }

} // namespace Interface::UI
