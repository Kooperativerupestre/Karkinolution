#pragma once
#include "karkinolution/organism/entities/creature/actions/presets.hpp"
#include "karkinolution/organism/entities/creature/brain/intents.hpp"

#include <karkinolution/organism/entities/creature/brain/perception/perception.hpp>
#include <karkinolution/organism/entities/creature/creature.hpp>
#include <karkinolution/organism/entities/entities.hpp>
#include <karkinolution/organism/world_interface.hpp>

namespace Karkinolution::Organisms::Entities::Creature::Brain::Motor {
	namespace BrainMotor {
		// idempotent, returns if switched
		// TODO: test for idempotency
		bool switch_intent(Brain &brain, Intents::Types intent_type);
		void run(Creature &creature);
	} // namespace BrainMotor
} // namespace Karkinolution::Organisms::Entities::Creature::Brain::Motor

namespace Karkinolution::Organisms::Entities::Creature::Motor {
	namespace CreatureMotor {
		void run(Creature &creature, WorldInterface &world);
		void update_map(const Creature &creature, WorldInterface &world);
		void grow(Creature &creature);
		std::optional<Actions::AllPresets>
		resolve_presets(Creature                                                                          &creature,
						const Karkinolution::Organisms::Entities::Creature::Brain::Perception::Perception &perception,
						WorldInterface                                                                    &world);
	} // namespace CreatureMotor
} // namespace Karkinolution::Organisms::Entities::Creature::Motor
