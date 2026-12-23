#include "karkinolution/organism/foods/foods.hpp"
#include "karkinolution/organism/nature/grass/grass.hpp"
#include "karkinolution/organism/nature/identity.hpp"

#include <iostream>
#include <karkinolution/organism/entities/creature/metabolism/resolver.hpp>
#include <karkinolution/organism/world_interface.hpp>
#include <utility>

namespace Karkinolution::Organisms::Entities::Creature::Metabolism::Resolver {
	std::variant<std::reference_wrapper<Karkinolution::Organisms::RawMeat>,
				 std::reference_wrapper<Karkinolution::Organisms::Nature::Grass::GrassMatter>>
	MetabolismResolver::resolve_preset(const Actions::EatPreset &preset, WorldInterface &world) {
		if (preset.hint == FoodHint::GRASS_MATTER) {
			auto &grass = std::get<Nature::Grass::Grass>(world.at_nature(std::get<Nature::NatureId>(preset.id)));
			return grass.matter;
		} else if (preset.hint == FoodHint::RAW_MEAT) {

			auto &corpse = std::get<Karkinolution::Organisms::Entities::Corpse::Corpse>(
				world.at_entity(std::get<EntityId>(preset.id)));

			return corpse.raw_meat;
		}
		std::unreachable();
	}
} // namespace Karkinolution::Organisms::Entities::Creature::Metabolism::Resolver
