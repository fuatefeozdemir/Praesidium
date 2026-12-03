#pragma once

#include "../../Data/CoreData/UserSettings.h"

#include <string>

namespace Engine::Core::UserSettingsStore {

    Data::CoreData::UserSettings Load();
    bool Save(const Data::CoreData::UserSettings& settings);
    void ApplyDisplay(const Data::CoreData::UserSettings& settings);
    bool IsBindable(int key);
    std::string KeyLabel(int key);

} // namespace Engine::Core::UserSettingsStore
