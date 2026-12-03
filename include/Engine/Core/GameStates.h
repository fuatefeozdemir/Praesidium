#pragma once

#include <optional>

#include "../../Data/CoreData/GameContext.h"
#include "../../Interface/UI/CharacterSetupRenderer.h"
#include "../../Interface/UI/SettingsMenu.h"
#include "../../Interface/World/LandingEffect.h"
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
        void StartAmbience(const Data::CoreData::UserSettings& settings, bool resume);
        void Update(Data::CoreData::GameContext* context) override;
        void Draw(Data::CoreData::GameContext* context) override;
        void Close();

    private:
        void CompleteDeployment(Data::CoreData::GameContext* context);
        Interface::UI::CharacterSetupRenderer::Form form;
        std::optional<float> launchElapsed;
        Sound releaseSound{};
        Music shipHum{};
    };

    class SettingsState : public IGameState {
    public:
        void OpenFrom(Data::CoreData::AppState previousState);
        void Update(Data::CoreData::GameContext* context) override;
        void Draw(Data::CoreData::GameContext* context) override;

    private:
        Data::CoreData::AppState returnState = Data::CoreData::AppState::MAIN_MENU;
        Interface::UI::SettingsMenu::State menu;
    };

    // Active simulation state
    class ActiveSimulationState : public IGameState {
    public:
        void BeginLanding(const Data::CoreData::Vector2Int& position);
        void Update(Data::CoreData::GameContext* context) override;
        void Draw(Data::CoreData::GameContext* context) override;

    private:
        Interface::World::LandingEffect landing;
    };

    // Pause menu state
    class PausedState : public IGameState {
    public:
        void Update(Data::CoreData::GameContext* context) override;
        void Draw(Data::CoreData::GameContext* context) override;
    };

} // namespace Engine::Core
