#pragma once

#include <optional>

#include "../../Data/CoreData/GameContext.h"
#include "../../Interface/UI/CharacterSetupRenderer.h"
#include "raylib.h"

namespace Engine::Core {

    // Base game state interface
    class IGameState {
    public:
        virtual ~IGameState() = default;

        virtual void Update(Data::CoreData::GameContext* context) = 0;
        virtual void Draw(Data::CoreData::GameContext* context) = 0;
    };

    // Main menu state
    class MainMenuState : public IGameState {
    public:
        void Update(Data::CoreData::GameContext* context) override;
        void Draw(Data::CoreData::GameContext* context) override;
    };

    class CharacterSetupState : public IGameState {
    public:
        void Initialize();
        void Reset();
        void Update(Data::CoreData::GameContext* context) override;
        void Draw(Data::CoreData::GameContext* context) override;
        void Close();

    private:
        Interface::UI::CharacterSetupRenderer::Form form;
        std::optional<float> launchElapsed;
        Sound releaseSound{};
        Music shipHum{};
    };

    // Active simulation state
    class ActiveSimulationState : public IGameState {
    public:
        void Update(Data::CoreData::GameContext* context) override;
        void Draw(Data::CoreData::GameContext* context) override;
    };

    // Pause menu state
    class PausedState : public IGameState {
    public:
        void Update(Data::CoreData::GameContext* context) override;
        void Draw(Data::CoreData::GameContext* context) override;
    };

} // namespace Engine::Core
