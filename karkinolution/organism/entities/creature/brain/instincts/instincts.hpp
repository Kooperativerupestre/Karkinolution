#pragma once

#include "shared/math/stats/compile_values.hpp"

#include <karkinolution/organism/entities/creature/brain/intents.hpp>
#include <karkinolution/organism/entities/creature/brain/perception/perception.hpp>
#include <karkinolution/organism/entities/creature/creature.hpp>
#include <random>
#include <variant>

namespace Karkinolution::Organisms::Entities::Creature::Brain::Instincts {
	namespace BrainFeelingsCalculator {
		NormalizedValue<float> pregnancy_risK(const Creature &creature);
		NormalizedValue<float> fear(const Creature &creature);
	} // namespace BrainFeelingsCalculator

	namespace ScorerIntents {
		float score_find_food(const Creature &creature);
		float score_nothing(const Creature &creature);
		float score_current_intent(const Creature &creature);
	} // namespace ScorerIntents

	struct ScoredIntent {
			Intents::Types type;
			float          score;
	};

	namespace Instincts {

		// Currently, due to the simplicity of the Attack intent, it is not takeable here; it is scored
		// separately. This function picks the long-term intent the creature wants.
		Intents::Types take(const Creature &creature);

		// Currently, due to the simplicity of the Attack intent, it is not selected here. This function may only be
		// called if the intent is FindFood or Nothing. This function selects the initial objectives/targets
		// of the intent.
		std::variant<Intents::Extras::FindFood, Intents::Extras::Nothing>
		select(std::mt19937_64              &engine,
			   Intents::Types                intent_type,
			   const Creature               &creature,
			   const Perception::Perception &perception);

	} // namespace Instincts
} // namespace Karkinolution::Organisms::Entities::Creature::Brain::Instincts
