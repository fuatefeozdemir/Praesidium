#pragma once

#include "../../Data/CoreData/UserSettings.h"

#include <string>

namespace Interface::UI::SettingsMenu {

    struct State {
        int focus = 0;
        int capturing = -1;
        std::string message;
    };

    void Initialize();
    bool Update(State& state, Data::CoreData::UserSettings& settings);
    void Draw(const State& state, const Data::CoreData::UserSettings& settings);
    void Close();

} // namespace Interface::UI::SettingsMenu
