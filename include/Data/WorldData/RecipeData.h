#pragma once

#include <vector>

#include "ItemData.h"

namespace Data::WorldData {

    // Defines the input, output, and processing time of a crafting recipe.
    struct Recipe {
        int id;
        std::vector<ItemAmount> inputs;
        std::vector<ItemAmount> outputs;
        int processingTime;
    };

    inline constexpr int SMELT_IRON_RECIPE_ID = 0;

    inline const Recipe RecipeRegistry[] = {
        {
            .id = SMELT_IRON_RECIPE_ID,
            .inputs = {{ItemType::IRON_ORE, 1}},
            .outputs = {{ItemType::IRON_INGOT, 1}},
            .processingTime = 60
        }
    };

    inline const Recipe* GetRecipe(int id) {
        for (const auto& recipe : RecipeRegistry) {
            if (recipe.id == id) {
                return &recipe;
            }
        }
        return nullptr;
    }

}
