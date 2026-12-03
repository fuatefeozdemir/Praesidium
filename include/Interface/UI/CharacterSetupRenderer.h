#pragma once

#include "../../Data/EntityData/PlayerData.h"

#include <string>

namespace Interface::UI::CharacterSetupRenderer {

    enum class Focus { NAME, PALETTE, SETTINGS, BACK, DEPLOY, COUNT };

    struct Form {
        std::string name;
        Data::EntityData::BodyColor bodyColor = Data::EntityData::BodyColor::OCHRE;
        Focus focus = Focus::NAME;
    };

    enum class Action {
        NONE,
        BACK,
        SETTINGS,
        DEPLOY
    };

    void Initialize();
    Action UpdateForm(Form& form);
    bool SkipLaunchRequested();
    void Draw(const Form& form);
    void DrawLaunch(const Form& form, float progress, float shakeStrength);
    void Close();

} // namespace Interface::UI::CharacterSetupRenderer
