#include "karkinolution/logger.hpp"
#include "karkinolution/organism/entities/creature/actions/presets.hpp"
#include "karkinolution/organism/entities/creature/brain/brain.hpp"
#include "karkinolution/organism/entities/creature/brain/instincts/metabolism.hpp"
#include "karkinolution/organism/foods/foods.hpp"
#include "karkinolution/organism/reproduction/state/validator.hpp"
#include "shared/core/error.hpp"
#include "shared/functional/unreachable_or_throw.hpp"
#include "shared/math/physic/vec/model.hpp"
#include "shared/math/stats/compile_values.hpp"

#include <format>
#include <karkinolution/organism/entities/creature/brain/instincts/instincts.hpp>
#include <karkinolution/organism/entities/creature/brain/intents.hpp>
#include <karkinolution/organism/entities/creature/brain/perception/perception.hpp>
#include <karkinolution/organism/entities/creature/creature.hpp>
#include <karkinolution/organism/entities/creature/ontology.hpp>
#include <karkinolution/organism/values.hpp>
#include <optional>
#include <shared/functional/k_random.hpp>
#include <utility>
#include <variant>
#include <vector>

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
	Instincts::select(Intents::Types intent_type, const Creature &creature, const Perception::Perception &perception) {
		if (intent_type == Intents::Types::NOTHING) {
			return Intents::Extras::Nothing{};
		} else if (intent_type == Intents::Types::FIND_FOOD) {
			return Intents::Extras::FindFood{};
		}
		KShared::Functional::unreachable_or_throw();
	}

	std::optional<PlannerFindFood::Goal> PlannerFindFood::choose_goal(const Creature               &creature,
																	  const Perception::Perception &perception) {
		const auto output = Perception::PerceptionAnalyzer::reduce(perception, FIND_FOOD_RADIUS);

		std::optional<FoodCandidate>                                                      food_canditate = std::nullopt;
		NormalizedValue<float>                                                            best_score{0.0};
		std::optional<std::variant<EntityId, Karkinolution::Organisms::Nature::NatureId>> id = std::nullopt;

		for (const auto &_entity : output.resolved_entities()) {
			const auto &entity = _entity.get();
			if (std::holds_alternative<
					Karkinolution::Organisms::Entities::Creature::Brain::Perception::PerceivedCorpse>(entity)) {
				const auto   &corpse      = std::get<Perception::PerceivedCorpse>(entity);
				FoodCandidate current_f_c = Metabolism::make_corpse_canditate(corpse);

				const auto current_score = Metabolism::preference(current_f_c, creature, perception);


				if (!food_canditate || best_score < current_score) {
					food_canditate = current_f_c;
					best_score     = current_score;
					id             = corpse.id;
				}
			}
		}

		for (const auto &_nature : output.resolve_natures()) {
			const auto &nature = _nature.get();
			if (std::holds_alternative<Karkinolution::Organisms::Entities::Creature::Brain::Perception::PerceivedGrass>(
					nature)) {
				const auto &grass =
					std::get<Karkinolution::Organisms::Entities::Creature::Brain::Perception::PerceivedGrass>(nature);
				FoodCandidate current_f_c = Metabolism::make_grass_candidate(grass);

				const auto current_score = Metabolism::preference(current_f_c, creature, perception);


				if (!food_canditate || best_score < current_score) {
					food_canditate = current_f_c;
					best_score = current_score, id = grass.id;
					id = grass.id;
				}
			}
		}

		if (!food_canditate) {
			return std::nullopt;
		}

		if (!id.has_value()) {
			return std::nullopt;
		}

		return Goal{.position = food_canditate->position, .hint = food_canditate->hint, .id = id.value()};
	}

	FindFoodPresets PlannerFindFood::plan(
		const Creature                                                                    &creature,
		const Karkinolution::Organisms::Entities::Creature::Brain::Perception::Perception &perception) {
		const auto goal_ = choose_goal(creature, perception);

		if (!goal_.has_value()) {
			return FindFoodPresets{std::monostate()};
		}
		const auto &goal = goal_.value();

		if (goal.position.distance_squared_to(creature.position) > MIN_SQUARED_DISTANCE_TO_EAT) {
			return FindFoodPresets{Actions::MovePreset{.new_coord = goal.position}};
		}
		return FindFoodPresets{Actions::EatPreset{.hint = goal.hint, .id = goal.id}};
	}

	NothingPresets PlannerNothing::plan(
		std::mt19937_64                                                                   &engine,
		const Creature                                                                    &creature,
		const Karkinolution::Organisms::Entities::Creature::Brain::Perception::Perception &perception) {
		bool const want_to_move = KShared::Functional::KRandom::choice_bool(engine, 0.5, 0.5);

		if (want_to_move) {
			const Vec2 new_coord = creature.position + Vec2{1.0, 0.0};
			return NothingPresets{Actions::MovePreset{.new_coord = new_coord}};
		}

		return NothingPresets{std::monostate()};
	}

	std::optional<EntityId> PlannerAttack::choose_target(
		std::mt19937_64                                                                   &engine,
		const Creature                                                                    &creature,
		const Karkinolution::Organisms::Entities::Creature::Brain::Perception::Perception &perception) {
		using namespace Karkinolution::Organisms::Entities::Creature::Brain::Perception;

		std::vector<std::reference_wrapper<const PerceivedCreature>> candidates;
		for (const auto &entry : perception.entities()) {
			const auto &entity = entry.second;
			if (!std::holds_alternative<PerceivedCreature>(entity)) {
				continue;
			}
			const auto &target   = std::get<PerceivedCreature>(entity);
			const auto  distance = creature.position.distance_to(target.position);
			if (target.id != creature.build_id() && distance <= ATTACK_SEARCH_RADIUS.value) {
				candidates.emplace_back(target);
			}
		}

		if (candidates.empty()) {
			return std::nullopt;
		}

		const auto temperament = creature.genome.core_genome.temperament;

		if (temperament == Temperament::TERRITORIAL) {
			const auto &target          = KShared::Functional::KRandom::choice(engine, candidates).get();
			const auto  attack_decision = KShared::Functional::KRandom::choice_bool(engine, TERRITORIAL_ATTACK_CHANCE);
			if (attack_decision) {
				return target.id;
			}
			return std::nullopt;
		}

		if (temperament != Temperament::AGGRESSIVE) {
			return std::nullopt;
		}

		const PerceivedCreature* nearest_target           = nullptr;
		double                   nearest_distance_squared = std::numeric_limits<double>::max();
		for (const auto &candidate_ref : candidates) {
			const auto &candidate = candidate_ref.get();
			if (candidate.specie == creature.genome.core_genome.specie) {
				continue;
			}
			const auto distance_squared = creature.position.distance_squared_to(candidate.position);
			if (distance_squared < nearest_distance_squared) {
				nearest_distance_squared = distance_squared;
				nearest_target           = &candidate;
			}
		}

		if (nearest_target == nullptr) {
			return std::nullopt;
		}

		const auto own_life      = creature.body.vital.life.ratio().value();
		const auto target_life   = nearest_target->life.ratio().value();
		const auto own_energy    = creature.body.metabolism.energy.ratio().value();
		const auto target_energy = nearest_target->energy.ratio().value();
		const auto own_area      = creature.body.morphology.area().value;
		const auto target_area   = nearest_target->size.area().value;

		const auto relative_advantage = [](double own, double target) {
			const auto total = own + target;
			return total > MIN_ATTRIBUTE_SCORE_TOTAL ? own / total : NEUTRAL_ATTRIBUTE_SCORE;
		};
		const auto attack_score = static_cast<float>(relative_advantage(own_life, target_life)) * LIFE_SCORE_WEIGHT
			+ static_cast<float>(relative_advantage(own_energy, target_energy)) * ENERGY_SCORE_WEIGHT
			+ static_cast<float>(relative_advantage(own_area, target_area)) * SIZE_SCORE_WEIGHT;

		const auto current_intent_score = ScorerIntents::score_current_intent(creature);
		if (attack_score > current_intent_score) {
			return nearest_target->id;
		}
		return std::nullopt;
	}

	AttackPresets PlannerAttack::plan(const Creature &creature, const Perception::Perception &perception) {
		const auto target_id = std::get<Intents::Extras::Attack>(creature.brain.extra).target_creature_id;
		if (!perception.exists(target_id)) {
			return AttackPresets{std::monostate{}};
		}
		const auto &target = std::get<Perception::PerceivedCreature>(perception.entities().at(target_id));

		const auto distance = creature.position.distance_to(target.position);
		if (distance <= MAX_DISTANCE_TO_ATTACK) {
			return AttackPresets{Actions::AttackPreset{.target_id = target_id}};
		}

		const auto direction = (creature.position - target.position).normalized();
		return AttackPresets{Actions::MovePreset{.new_coord = target.position + direction * APPROACH_DISTANCE}};
	}

	AllIntentPresets Planner::resolve_intent(
		std::mt19937_64                                                                   &engine,
		const Creature                                                                    &creature,
		const Karkinolution::Organisms::Entities::Creature::Brain::Perception::Perception &perception) {
		if (creature.brain.intent.type == Intents::Types::NOTHING) {
			return PlannerNothing::plan(engine, creature, perception);
		} else if (creature.brain.intent.type == Intents::Types::FIND_FOOD) {
			return PlannerFindFood::plan(creature, perception);
		} else if (creature.brain.intent.type == Intents::Types::ATTACK) {
			return PlannerAttack::plan(creature, perception);
		}

		std::unreachable();
	}

	std::optional<Actions::AllPresets>
	Planner::plan(std::mt19937_64                                                                   &engine,
				  const Creature                                                                    &creature,
				  const Karkinolution::Organisms::Entities::Creature::Brain::Perception::Perception &perception) {
		const auto output = resolve_intent(engine, creature, perception);

		if (std::holds_alternative<FindFoodPresets>(output)) {
			const auto &preset = std::get<FindFoodPresets>(output);

			if (std::holds_alternative<Actions::EatPreset>(preset.value)) {
				return std::get<Actions::EatPreset>(preset.value);
			} else if (std::holds_alternative<Actions::MovePreset>(preset.value)) {
				return std::get<Actions::MovePreset>(preset.value);
			} else if (std::holds_alternative<std::monostate>(preset.value)) {
				return std::nullopt;
			}
			std::unreachable();
		} else if (std::holds_alternative<NothingPresets>(output)) {
			const auto &preset = std::get<NothingPresets>(output);

			if (std::holds_alternative<Actions::MovePreset>(preset.value)) {
				return std::get<Actions::MovePreset>(preset.value);
			} else if (std::holds_alternative<std::monostate>(preset.value)) {
				return std::nullopt;
			}
			std::unreachable();
		} else if (std::holds_alternative<AttackPresets>(output)) {
			const auto &preset = std::get<AttackPresets>(output);
			if (std::holds_alternative<Actions::MovePreset>(preset.value)) {
				return std::get<Actions::MovePreset>(preset.value);
			} else if (std::holds_alternative<Actions::AttackPreset>(preset.value)) {
				return std::get<Actions::AttackPreset>(preset.value);
			} else if (std::holds_alternative<std::monostate>(preset.value)) {
				return std::nullopt;
			}
		}
		std::unreachable();
	}
} // namespace Karkinolution::Organisms::Entities::Creature::Brain::Instincts
