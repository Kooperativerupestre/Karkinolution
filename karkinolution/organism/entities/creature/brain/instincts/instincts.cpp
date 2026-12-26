#include "karkinolution/organism/entities/creature/brain/brain.hpp"
#include "karkinolution/organism/reproduction/state/validator.hpp"
#include "shared/core/error.hpp"
#include "shared/functional/unreachable_or_throw.hpp"
#include "shared/math/stats/compile_values.hpp"

#include <array>
#include <cmath>
#include <karkinolution/organism/entities/creature/brain/instincts/instincts.hpp>
#include <karkinolution/organism/entities/creature/brain/intents.hpp>
#include <karkinolution/organism/entities/creature/brain/perception/perception.hpp>
#include <karkinolution/organism/entities/creature/creature.hpp>
#include <limits>
#include <numbers>
#include <shared/functional/k_random.hpp>
#include <utility>
#include <variant>

namespace Karkinolution::Organisms::Entities::Creature::Brain::Instincts {
	NormalizedValue<float> BrainFeelingsCalculator::pregnancy_risK(const Creature &creature) {
		NormalizedValue<float> factor;
		if (!creature.body.reproduction.state.is_pregnant()) {
			throw KShared::Errors::SimulationError("Only pregnant creature have risk factor");
		}

		Reproduction::State::Validator::is_pregnant(creature.body.reproduction.state);

		const auto uterus = std::get<Karkinolution::Organisms::Entities::Reproduction::Uterus::Uterus>(
			creature.body.reproduction.state.state);

		factor += uterus.get_pregnant_uterus().born_count.ratio();
		return factor;
	}

	NormalizedValue<float> BrainFeelingsCalculator::fear(const Creature &creature) {
		NormalizedValue<float> factor;

		const auto life_ratio = creature.body.vital.life.ratio();

		if (life_ratio.value() < 0.3f) {
			factor += life_ratio - 0.05;
		}
		const auto &pregnant_uterus = std::get<Karkinolution::Organisms::Entities::Reproduction::Uterus::Uterus>(
										  creature.body.reproduction.state.state)
										  .get_pregnant_uterus();

		if (creature.body.reproduction.state.is_pregnant()) {
			factor += pregnant_uterus.gestation.ratio() * 0.5;
		}
		factor += creature.specie_relative_age() * 0.4;
		return factor;
	}

	float ScorerIntents::score_find_food(const Creature &creature) {
		NormalizedValue<float> factor;

		const auto hungry = creature.body.hungry();

		if (hungry.value() > 0.75f) {
			factor += hungry * 1.3;
		} else {
			factor += hungry * 1.12;
		}

		if (creature.body.reproduction.state.is_pregnant()) {
			factor += std::get<Karkinolution::Organisms::Entities::Reproduction::Uterus::Uterus>(
						  creature.body.reproduction.state.state)
						  .get_pregnant_uterus()
						  .gestation.ratio()
				* 0.4;
		}
		return factor.value();
	}

	float ScorerIntents::score_nothing(const Creature &creature) {
		const float base = 0.3;

		NormalizedValue<float> factor{base};

		factor += creature.specie_relative_age() * 0.25f;
		return factor.value();
	}

	float ScorerIntents::score_current_intent(const Creature &creature) {
		if (creature.brain.intent.type == Intents::Types::FIND_FOOD) {
			return score_find_food(creature);
		}
		return score_nothing(creature);
	}

	Intents::Types Instincts::take(const Creature &creature) {
		std::array<ScoredIntent, 2> scored_intents;

		// 0 -> Nothing
		// 1 -> Find Food

		scored_intents[0] =
			ScoredIntent{.type = Intents::Types::NOTHING, .score = ScorerIntents::score_nothing(creature)};
		scored_intents[1] =
			ScoredIntent{.type = Intents::Types::FIND_FOOD, .score = ScorerIntents::score_find_food(creature)};

		ScoredIntent best_s_i{.type = Intents::Types::NOTHING, .score = std::numeric_limits<float>().lowest()};
		for (auto s_i : scored_intents) {
			if (s_i.score > best_s_i.score) {
				best_s_i = s_i;
			}
		}
		if (best_s_i.type == Intents::Types::FIND_FOOD) {
			return Intents::Types::FIND_FOOD;
		} else if (best_s_i.type == Intents::Types::NOTHING) {
			return Intents::Types::NOTHING;
		}
		std::unreachable();
	}

	std::variant<Intents::Extras::FindFood, Intents::Extras::Nothing>
	Instincts::select(std::mt19937_64              &engine,
					  Intents::Types                intent_type,
					  const Creature               &creature,
					  const Perception::Perception &perception) {
		if (intent_type == Intents::Types::NOTHING) {
			constexpr double MAX_NOTHING_DISTANCE = 12.0;
			constexpr double MIN_NOTHING_DISTANCE = 6.0;
			const double     angle =
				KShared::Functional::KRandom::RandomGenerators::generate(engine, 0.0, 2.0 * std::numbers::pi);
			const double distance = KShared::Functional::KRandom::RandomGenerators::generate(engine,
																							 MIN_NOTHING_DISTANCE,
																							 MAX_NOTHING_DISTANCE);
			const Vec2   target   = creature.position + Vec2{distance * std::cos(angle), distance * std::sin(angle)};
			return Intents::Extras::Nothing{.target = target};
		} else if (intent_type == Intents::Types::FIND_FOOD) {
			return Intents::Extras::FindFood{};
		}
		KShared::Functional::unreachable_or_throw();
	}
} // namespace Karkinolution::Organisms::Entities::Creature::Brain::Instincts
