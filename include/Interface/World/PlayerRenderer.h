#pragma once

#include "../../Data/EntityData/PlayerData.h"
#include "raylib.h"

namespace Interface::World::PlayerRenderer {

    Color GetBodyColor(Data::EntityData::BodyColor color);
    void DrawBody(Vector2 center, float scale, Data::EntityData::BodyColor color);

    // Draws the player entity in the world space.
    void Draw(const Data::EntityData::Player& player);

} // namespace Interface::World::PlayerRenderer
