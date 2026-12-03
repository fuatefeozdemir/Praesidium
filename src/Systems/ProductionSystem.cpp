#include "../../include/Systems/ProductionSystem.h"

#include <algorithm>

#include "../../include/Data/WorldData/RecipeData.h"
#include "../../include/Systems/BuildingSystem.h"
#include "../../include/Systems/ConveyorSystem.h"
#include "../../include/Systems/PowerSystem.h"

namespace {

    using namespace Data::WorldData;

    bool HasPendingOutput(const InventoryComponent& inventory) {
        return std::ranges::any_of(inventory.outputItems, [](int count) { return count > 0; });
    }

    bool TryConsumeInputs(InventoryComponent& inventory, const Recipe& recipe) {
        for (const auto& input : recipe.inputs) {
            if (inventory.items[static_cast<int>(input.type)] < input.amount) {
                return false;
            }
        }
        for (const auto& input : recipe.inputs) {
            inventory.items[static_cast<int>(input.type)] -= input.amount;
        }
        return true;
    }

    void TrySendOutput(Map& map, const Building& building, InventoryComponent& inventory, int& nextPort) {
        for (int index = 1; index < static_cast<int>(ItemType::MAX_ITEM_COUNT); ++index) {
            auto& count = inventory.outputItems[index];
            if (count > 0) {
                if (Systems::ConveyorSystem::PushMachineOutput(map, building, {static_cast<ItemType>(index)}, nextPort)) {
                    --count;
                }
                return;
            }
        }
    }

} // namespace

namespace Systems::ProductionSystem {

    void Update(Data::WorldData::Map& map) {
        for (int i = 0; i < map.productionCount; ++i) {
            auto& production = map.productions[i];
            const auto* recipe = GetRecipe(production.currentRecipeId);
            const auto* building = BuildingSystem::GetBuilding(map, production.buildingId);
            if (!recipe || !building || building->state != BuildingState::ACTIVE ||
                building->inventoryIndex < 0 || !PowerSystem::HasPower(map, *building)) {
                continue;
            }

            auto& inventory = map.inventories[building->inventoryIndex];
            const int fuelPerBatch = GetBuildingDefinition(building->type)->burner.fuelPerBatch;
            if (HasPendingOutput(inventory)) {
                if (fuelPerBatch == 0) {
                    TrySendOutput(map, *building, inventory, production.nextOutputPort);
                }
                continue;
            }

            if (!production.isProducing) {
                if (inventory.fuelCount < fuelPerBatch || !TryConsumeInputs(inventory, *recipe)) {
                    continue;
                }
                inventory.fuelCount -= fuelPerBatch;
                production.isProducing = true;
            }

            if (++production.currentTick < recipe->processingTime) {
                continue;
            }

            for (const auto& output : recipe->outputs) {
                inventory.outputItems[static_cast<int>(output.type)] += output.amount;
            }
            production.currentTick = 0;
            production.isProducing = false;
            if (fuelPerBatch == 0) {
                TrySendOutput(map, *building, inventory, production.nextOutputPort);
            }
        }
    }

} // namespace Systems::ProductionSystem
