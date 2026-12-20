#pragma once

#include "karkinolution/organism/entities/creature/creature.hpp"
#include "karkinolution/world/world.hpp"

namespace Karkinolution::Testing::World {

	Karkinolution::World::WorldPreset                      make_small_world_preset();
	Karkinolution::World::World                            make_small_world();
	Karkinolution::Organisms::Entities::Creature::Creature make_random_creature();
} // namespace Karkinolution::Testing::World
