#pragma once

#include "raylib.h"

namespace Interface::World {

    class LandingEffect {
    public:
        void Start(Vector2 position);
        void Tick();
        void Draw() const;

    private:
        Vector2 origin{};
        int remainingTicks = 0;
    };

} // namespace Interface::World
