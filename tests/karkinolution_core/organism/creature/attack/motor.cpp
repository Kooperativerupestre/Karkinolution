#include "karkinolution/organism/entities/creature/attack/motor.hpp"

#include "karkinolution/organism/entities/creature/constructor.hpp"
#include "karkinolution/testing/brokers/world.hpp"
#include "karkinolution/testing/helpers/world.hpp"
#include "karkinolution/world/events/event.hpp"

#include <algorithm>
#include <gtest/gtest.h>
#include <variant>

namespace {
	namespace AttackMotor = Karkinolution::Organisms::Entities::Creature::Attack::Motor::AttackMotor;
	namespace Constructor = Karkinolution::Organisms::Entities::Creature::Constructor::CreatureConstructor;
	namespace AttackEvent = Karkinolution::World::Events::AttackEvent;

	Karkinolution::Organisms::Entities::Creature::Creature make_creature(std::int64_t id) {
		return Constructor::from_blueprint({.id = id});
	}

	TEST(CreatureAttackMotor, every_attack_pushes_an_event_with_the_effective_life_lost) {
		auto        attacker         = make_creature(301);
		auto        target           = make_creature(302);
		const float requested_damage = attacker.strength().value;
		target.body.vital.life.set_max(std::max(target.body.vital.life.max(), requested_damage + 1.0F));
		target.body.vital.life.full();
		const float life_before = target.body.vital.life.value();

		Karkinolution::World::World              world{Karkinolution::Testing::World::make_small_world_preset()};
		Karkinolution::Organisms::WorldInterface world_interface{world};
		AttackMotor::attack(attacker, target, world_interface);

		const float expected_effective_damage = life_before - target.body.vital.life.value();
		auto        entry                     = world.pop_event();
		ASSERT_TRUE(entry.has_value());
		ASSERT_TRUE(std::holds_alternative<AttackEvent::Attack>(entry->event.value()));
		const auto &attack = std::get<AttackEvent::Attack>(entry->event.value());
		EXPECT_EQ(attack.attacker_id, attacker.build_id());
		EXPECT_EQ(attack.attacked_id, target.build_id());
		EXPECT_FLOAT_EQ(attack.effective_damage, expected_effective_damage);
	}

	TEST(CreatureAttackMotor, overkill_event_reports_only_the_targets_remaining_life) {
		auto attacker = make_creature(401);
		auto target   = make_creature(402);
		attacker.body.vital.life.full();
		target.body.vital.life.set(0.25F);
		const float life_before = target.body.vital.life.value();
		ASSERT_GT(attacker.strength().value, life_before);

		Karkinolution::World::World              world{Karkinolution::Testing::World::make_small_world_preset()};
		Karkinolution::Organisms::WorldInterface world_interface{world};
		AttackMotor::attack(attacker, target, world_interface);

		auto entry = world.pop_event();
		ASSERT_TRUE(entry.has_value());
		ASSERT_TRUE(std::holds_alternative<AttackEvent::Attack>(entry->event.value()));
		const auto &attack = std::get<AttackEvent::Attack>(entry->event.value());
		EXPECT_FLOAT_EQ(attack.effective_damage, life_before);
		EXPECT_FLOAT_EQ(target.body.vital.life.value(), 0.0F);
	}
} // namespace
