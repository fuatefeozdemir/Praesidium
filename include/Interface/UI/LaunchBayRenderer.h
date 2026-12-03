#pragma once

#include "../../Data/EntityData/PlayerData.h"
#include "raylib.h"

namespace Interface::UI::LaunchBayRenderer {

    void Initialize();
    void DrawExterior(Rectangle viewport, float progress, float shakeStrength);
    void DrawLauncher(Rectangle viewport, Data::EntityData::BodyColor color, float progress, float shakeStrength);
    void Close();

} // namespace Interface::UI::LaunchBayRenderer
