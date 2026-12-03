#pragma once

#include "../../Data/EntityData/PlayerData.h"

#include <string>

namespace Interface::UI::CharacterSetupRenderer {

    struct Form {
        std::string name;
        Data::EntityData::BodyColor bodyColor = Data::EntityData::BodyColor::OCHRE;
        bool editingName = true;
    };

    enum class Action {
        NONE,
        BACK,
        DEPLOY
    };

    void Initialize();
    Action UpdateForm(Form& form);
    bool SkipLaunchRequested();
    void Draw(const Form& form);
    void DrawLaunch(const Form& form, float progress);
    void Close();

} // namespace Interface::UI::CharacterSetupRenderer
