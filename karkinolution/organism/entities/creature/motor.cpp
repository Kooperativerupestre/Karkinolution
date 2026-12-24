#include "karkinolution/organism/reproduction/state/motor.hpp"

#include "karkinolution/organism/entities/creature/actions/presets.hpp"
#include "karkinolution/organism/entities/creature/attack/motor.hpp"
#include "karkinolution/organism/entities/creature/metabolism/resolver.hpp"
#include "karkinolution/organism/entities/physic/analyzer.hpp"
#include "karkinolution/organism/entities/physic/motor.hpp"
#include "karkinolution/organism/nature/grass/grass.hpp"
#include "karkinolution/organism/values.hpp"

#include <functional>
#include <karkinolution/organism/entities/creature/brain/instincts/instincts.hpp>
#include <karkinolution/organism/entities/creature/brain/perception/perceiver.hpp>
#include <karkinolution/organism/entities/creature/creature.hpp>
#include <karkinolution/organism/entities/creature/metabolism/motor.hpp>
#include <karkinolution/organism/entities/creature/motor.hpp>
#include <karkinolution/organism/entities/creature/physiology.hpp>
#include <karkinolution/organism/world_interface.hpp>
#include <variant>

namespace Karkinolution::Organisms::Entities::Creature::Brain::Motor {
	bool BrainMotor::switch_intent(Entities::Creature::Brain::Brain &brain, Intents::Types intent_type) {
		if (brain.intent.type == intent_type) {
			return false;
		}

		brain.intent.type = intent_type;
		brain.intent.time = 0;
		if (intent_type != Intents::Types::ATTACK) {
			brain.target_creature_id.reset();
		}
		return true;
	}

	void BrainMotor::switch_attack_intent(Entities::Creature::Brain::Brain &brain, EntityId target_id) {
		brain.intent.type        = Intents::Types::ATTACK;
		brain.intent.time        = 0;
		brain.target_creature_id = target_id;
	}

	void BrainMotor::run(Creature                                                                          &creature,
						 const Karkinolution::Organisms::Entities::Creature::Brain::Perception::Perception &perception,
						 WorldInterface                                                                    &world,
						 std::mt19937_64                                                                   &engine) {
		if (creature.brain.intent.type == Intents::Types::ATTACK) {
			if (creature.brain.target_creature_id.has_value()
				&& world.exists_entity(*creature.brain.target_creature_id)) {
				const auto &target = world.at_entity(*creature.brain.target_creature_id);
				if (std::holds_alternative<Creature>(target)) {
					return;
				}
			}
			switch_intent(creature.brain, Instincts::Instincts::take(creature));
		}

		creature.brain.intent.time++;
		const auto stop = Physiology::BrainPhysiology::should_stop_intent(creature.brain);
		if (stop) {
			switch_intent(creature.brain, Instincts::Instincts::take(creature));
		}

		const auto attack_target = Instincts::PlannerAttack::choose_target(engine, creature, perception);
		if (attack_target.has_value()) {
			switch_attack_intent(creature.brain, *attack_target);
		}
	}
} // namespace Karkinolution::Organisms::Entities::Creature::Brain::Motor

namespace Karkinolution::Organisms::Entities::Creature::Motor {
	void CreatureMotor::update_map(const Creature &creature, WorldInterface &world) {
		world.move(creature.build_id(), creature.position);
	}

	void CreatureMotor::grow(Creature &creature) {
		auto &body        = creature.body;
		auto  width_grow  = Physiology::Growing::get_new_width_increment(creature);
		auto  height_grow = Physiology::Growing::get_new_height_increment(creature);

		body.morphology.size.height.value += height_grow;
		body.morphology.size.width.value += width_grow;

		auto max_energy_grow = Physiology::Growing::get_new_max_energy_increment(creature);
		body.metabolism.energy.set_max(body.metabolism.energy.max() + max_energy_grow.gain);
		body.metabolism.reserved -= max_energy_grow.cost.reserved_energy;

		auto max_reserved_grow = Physiology::Growing::get_new_max_energy_reserved_increment(creature);
		body.metabolism.reserved.set_max(body.metabolism.reserved.max() + max_reserved_grow.gain);
		body.metabolism.reserved -= max_reserved_grow.cost.reserved_energy;
	}

	std::optional<Actions::AllPresets> CreatureMotor::resolve_presets(Creature                            &creature,
																	  const Brain::Perception::Perception &perception,
																	  WorldInterface                      &world) {

		Physics::Analyzer analyzer{world};
		Physics::Motor    motor = Physics::Motor{world};

		const auto preset_ = Brain::Instincts::Planner::plan(world.random_engine_ref(), creature, world, perception);

		if (!preset_.has_value()) {
			return std::nullopt;
		}
		const auto &preset = preset_.value();

		if (std::holds_alternative<Actions::MovePreset>(preset)) {
			const auto output =
				motor.move(creature.build_id(), std::get<Actions::MovePreset>(preset).new_coord, analyzer);
		} else if (std::holds_alternative<Actions::EatPreset>(preset)) {
			auto target =
				Metabolism::Resolver::MetabolismResolver::resolve_preset(std::get<Actions::EatPreset>(preset), world);

			if (std::holds_alternative<std::reference_wrapper<RawMeat>>(target)) {
				Metabolism::Motor::eat(creature, std::get<std::reference_wrapper<RawMeat>>(target).get());
			} else if (std::holds_alternative<std::reference_wrapper<Nature::Grass::GrassMatter>>(target)) {
				Metabolism::Motor::eat(creature,
									   std::get<std::reference_wrapper<Nature::Grass::GrassMatter>>(target).get());
			}
		} else if (std::holds_alternative<Actions::AttackPreset>(preset)) {
			const auto target_id     = std::get<Actions::AttackPreset>(preset).target_id;
			auto      &target_entity = world.at_entity(target_id);
			if (std::holds_alternative<Creature>(target_entity)) {
				Attack::Motor::AttackMotor::attack(creature, std::get<Creature>(target_entity), world);
			}
		}
		return preset_;
	}

	void CreatureMotor::run(Creature &creature, WorldInterface &world) {
		creature.body.age.value++;

		// code
		if (Physiology::is_dead(creature)) {
			world.on_creature_death(creature.build_id());
			return;
		}

		grow(creature);
		creature.body.vital.life += 1.5;
		creature.body.metabolism.energy -= 0.5;

		if (creature.body.reproduction.state.is_pregnant()) {
			Reproduction::State::Motor::run(creature);
		}

		const Brain::Perception::Perception perception = Brain::Perception::Perceiver::perceive(creature, world);
		Brain::Motor::BrainMotor::run(creature, perception, world, world.random_engine_ref());

		const auto preset = resolve_presets(creature, perception, world);
	}
} // namespace Karkinolution::Organisms::Entities::Creature::Motor
