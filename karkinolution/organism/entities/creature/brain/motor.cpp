#include "karkinolution/organism/entities/creature/brain/intents.hpp"

#include <karkinolution/logger.hpp>
#include <karkinolution/organism/entities/creature/brain/instincts/instincts.hpp>
#include <karkinolution/organism/entities/creature/brain/motor.hpp>
#include <karkinolution/organism/entities/creature/brain/physiology.hpp>
#include <karkinolution/organism/entities/creature/brain/planners/attack.hpp>
#include <magic_enum/magic_enum.hpp>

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

			logger.log<LogLevel::Debug>(std::format("[Motor] Stopping intent. Previous intent: {}, New intent: {}",
													magic_enum::enum_name(previous_intent),
													magic_enum::enum_name(new_intent)));

			switch_extra(creature.brain, Intents::Extras::decay_to_generic(new_extra));

			logger.log<LogLevel::Debug>(std::format("[Motor] Intent switched. Current intent: {}, Extra index: {}",
													magic_enum::enum_name(creature.brain.intent.type),
													creature.brain.extra.index()));

		} else if (creature.brain.intent.type == Intents::Types::NOTHING) {
			const auto extra = std::get<Intents::Extras::Nothing>(creature.brain.extra);

			if (extra.target == creature.position) {
				logger.log<LogLevel::Debug>(
					std::format("[Motor] Nothing target reached. Position: ({}, {}). Selecting a new target.",
								creature.position.x,
								creature.position.y));

				const auto new_extra = std::get<Intents::Extras::Nothing>(
					Instincts::Instincts::select(engine, Intents::Types::NOTHING, creature, perception));

				logger.log<LogLevel::Debug>(std::format("[Motor] New Nothing extra selected. Target: ({}, {}).",
														new_extra.target.x,
														new_extra.target.y));

				switch_extra(creature.brain, Intents::Extras::decay_to_generic(new_extra));

				logger.log<LogLevel::Debug>(
					std::format("[Motor] Nothing extra updated. Intent: {}, Extra index: {}. New target ({}, {}.)",
								magic_enum::enum_name(creature.brain.intent.type),
								creature.brain.extra.index(),
								new_extra.target.x,
								new_extra.target.y));
			}
		}

		const auto attack_target = Planners::Attack::choose_target(engine, creature, perception);

		if (attack_target.has_value()) {
			logger.log<LogLevel::Debug>(
				std::format("[Motor] Attack target selected. Creature ID: {}", attack_target.value().value));

			switch_extra(creature.brain, Intents::Extras::Attack{.target_creature_id = attack_target.value()});
		}

		creature.brain.intent.time++;
	}
} // namespace Karkinolution::Organisms::Entities::Creature::Brain
