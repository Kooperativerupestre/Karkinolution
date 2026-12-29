#include "karkinolution/organism/entities/creature/brain/intents.hpp"

#include <karkinolution/organism/entities/creature/brain/instincts/instincts.hpp>
#include <karkinolution/organism/entities/creature/brain/motor.hpp>
#include <karkinolution/organism/entities/creature/brain/physiology.hpp>
#include <karkinolution/organism/entities/creature/brain/planners/attack.hpp>

namespace Karkinolution::Organisms::Entities::Creature::Brain {
	void Motor::switch_extra(Entities::Creature::Brain::Brain &brain, const Intents::Extras::Generic &extra) {
		const auto type = Intents::Extras::get_type(extra);

		brain.extra = extra;

		if (type != brain.intent.type) {
			brain.intent.type = type;
			brain.intent.time = 0;
		}
	}

	void Motor::run(Creature                                                                          &creature,
					const Karkinolution::Organisms::Entities::Creature::Brain::Perception::Perception &perception,
					std::mt19937_64                                                                   &engine) {

		const auto stop = Physiology::should_stop_intent(creature.brain, perception, engine);

		if (stop) {
			const auto previous_intent = creature.brain.intent.type;

			const auto new_intent = Instincts::Instincts::take(creature);
			if (previous_intent == new_intent) {
				return;
			}
			const auto new_extra = Instincts::Instincts::select(engine, new_intent, creature, perception);

			switch_extra(creature.brain, Intents::Extras::decay_to_generic(new_extra));

		} else if (creature.brain.intent.type == Intents::Types::NOTHING) {
			const auto extra = std::get<Intents::Extras::Nothing>(creature.brain.extra);

			if (extra.target == creature.position) {
				const auto new_extra = std::get<Intents::Extras::Nothing>(
					Instincts::Instincts::select(engine, Intents::Types::NOTHING, creature, perception));

				switch_extra(creature.brain, Intents::Extras::decay_to_generic(new_extra));
			}
		}

		const auto attack_target = Planners::Attack::choose_target(engine, creature, perception);

		if (attack_target.has_value()) {
			switch_extra(creature.brain, Intents::Extras::Attack{.target_creature_id = attack_target.value()});
		}

		creature.brain.intent.time++;
	}
} // namespace Karkinolution::Organisms::Entities::Creature::Brain
