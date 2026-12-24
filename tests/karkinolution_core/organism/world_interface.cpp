#include "karkinolution/organism/world_interface.hpp"

#include "karkinolution/organism/entities/creature/constructor.hpp"
#include "karkinolution/organism/entities/identity.hpp"
#include "karkinolution/testing/brokers/world.hpp"
#include "karkinolution/testing/helpers/world.hpp"
#include "karkinolution/world/events/event.hpp"
#include "shared/core/error.hpp"
#include "shared/core/id.hpp"
#include "shared/math/physic/vec/model.hpp"

#include <gtest/gtest.h>
#include <variant>

using Karkinolution::Organisms::WorldInterface;
using Karkinolution::Organisms::Entities::EntityId;
using Karkinolution::Organisms::Entities::EntityTypes;
using Karkinolution::Organisms::Entities::Creature::Constructor::CreatureBlueprint;
using Karkinolution::World::World;
using KShared::Core::Id::gen_id;
using KShared::Errors::InvariantError;
using KShared::Math::Vec::Vec2;

namespace CreatureConstructor = Karkinolution::Organisms::Entities::Creature::Constructor::CreatureConstructor;
namespace WorldBroker         = Karkinolution::Testing::Brokers::World;
namespace DeathEvent          = Karkinolution::World::Events::DeathEvent;
namespace AttackEvent         = Karkinolution::World::Events::AttackEvent;

TEST(OrganismWorldInterface, on_creature_death_throws_when_id_type_is_not_creature) {
	World          world = Karkinolution::Testing::World::make_small_world();
	WorldInterface interface{world};

	EXPECT_THROW(interface.on_creature_death(EntityId{.value = gen_id(), .type = EntityTypes::CORPSE}), InvariantError);
	EXPECT_THROW(interface.on_creature_death(EntityId{.value = gen_id(), .type = EntityTypes::EMBRYO}), InvariantError);
	EXPECT_THROW(interface.on_creature_death(EntityId{.value = gen_id(), .type = EntityTypes::EGG}), InvariantError);
}

TEST(OrganismWorldInterface, on_creature_death_throws_when_remove_returns_false) {
	World          world = Karkinolution::Testing::World::make_small_world();
	WorldInterface interface{world};

	const EntityId nonexistent_id{.value = gen_id(), .type = EntityTypes::CREATURE};
	// Explicitly verify that World::remove fails for this ID instead of relying on an implicit assumption that it does.
	ASSERT_FALSE(world.remove(nonexistent_id));

	EXPECT_THROW(interface.on_creature_death(nonexistent_id), InvariantError);
}

TEST(OrganismWorldInterface, on_creature_death_removes_creature_and_pushes_death_event) {
	World          world = Karkinolution::Testing::World::make_small_world();
	WorldInterface interface{world};

	auto       creature    = CreatureConstructor::from_blueprint(CreatureBlueprint{.id = gen_id()});
	const auto creature_id = creature.build_id();
	ASSERT_TRUE(world.add(std::move(creature)));

	auto &events_queue = WorldBroker::Access::get_events_queue(world);
	ASSERT_TRUE(events_queue.empty());

	interface.on_creature_death(creature_id);

	EXPECT_FALSE(world.exists_entity(creature_id));
	ASSERT_EQ(events_queue.size(), 1u);

	const auto entry = events_queue.pop_front();
	ASSERT_TRUE(entry.has_value());
	ASSERT_TRUE(std::holds_alternative<DeathEvent::Death>(entry->event.value()));
	EXPECT_EQ(std::get<DeathEvent::Death>(entry->event.value()).creature_id, creature_id);
}

TEST(OrganismWorldInterface, on_creature_attack_pushes_ids_effective_damage_and_current_tick) {
	World world = Karkinolution::Testing::World::make_small_world();
	world.pass_time();
	world.pass_time();
	WorldInterface interface{world};
	const auto     attacker_id = Karkinolution::Organisms::Entities::create_creature_id(101);
	const auto     attacked_id = Karkinolution::Organisms::Entities::create_creature_id(202);

	interface.on_creature_attack(attacker_id, attacked_id, 0.75F);

	auto entry = world.pop_event();
	ASSERT_TRUE(entry.has_value());
	ASSERT_TRUE(std::holds_alternative<AttackEvent::Attack>(entry->event.value()));
	const auto &attack = std::get<AttackEvent::Attack>(entry->event.value());
	EXPECT_EQ(attack.attacker_id, attacker_id);
	EXPECT_EQ(attack.attacked_id, attacked_id);
	EXPECT_FLOAT_EQ(attack.effective_damage, 0.75F);
	EXPECT_EQ(attack.tick_that_happened(), 2);
}

TEST(OrganismWorldInterface, on_creature_attack_rejects_non_creature_attacker_ids) {
	World          world = Karkinolution::Testing::World::make_small_world();
	WorldInterface interface{world};
	const auto     attacked_id = Karkinolution::Organisms::Entities::create_creature_id(202);

	for (const auto type : {EntityTypes::CORPSE, EntityTypes::EMBRYO, EntityTypes::EGG}) {
		EXPECT_THROW(interface.on_creature_attack(EntityId{.value = 101, .type = type}, attacked_id, 1.0F),
					 InvariantError);
	}
	EXPECT_TRUE(WorldBroker::Access::get_events_queue(world).empty());
}

TEST(OrganismWorldInterface, on_creature_attack_rejects_non_creature_attacked_ids) {
	World          world = Karkinolution::Testing::World::make_small_world();
	WorldInterface interface{world};
	const auto     attacker_id = Karkinolution::Organisms::Entities::create_creature_id(101);

	for (const auto type : {EntityTypes::CORPSE, EntityTypes::EMBRYO, EntityTypes::EGG}) {
		EXPECT_THROW(interface.on_creature_attack(attacker_id, EntityId{.value = 202, .type = type}, 1.0F),
					 InvariantError);
	}
	EXPECT_TRUE(WorldBroker::Access::get_events_queue(world).empty());
}

TEST(OrganismWorldInterface, on_corpse_expiration_throws_when_id_type_is_not_corpse) {
	World          world = Karkinolution::Testing::World::make_small_world();
	WorldInterface interface{world};

	EXPECT_THROW(interface.on_corpse_expiration(EntityId{.value = gen_id(), .type = EntityTypes::CREATURE}),
				 InvariantError);
	EXPECT_THROW(interface.on_corpse_expiration(EntityId{.value = gen_id(), .type = EntityTypes::EMBRYO}),
				 InvariantError);
	EXPECT_THROW(interface.on_corpse_expiration(EntityId{.value = gen_id(), .type = EntityTypes::EGG}), InvariantError);
}

TEST(OrganismWorldInterface, on_corpse_expiration_throws_when_remove_returns_false) {
	World          world = Karkinolution::Testing::World::make_small_world();
	WorldInterface interface{world};

	const EntityId nonexistent_id{.value = gen_id(), .type = EntityTypes::CORPSE};
	// Explicitly verify that World::remove fails for this ID instead of relying on an implicit assumption that it does.
	ASSERT_FALSE(world.remove(nonexistent_id));

	EXPECT_THROW(interface.on_corpse_expiration(nonexistent_id), InvariantError);
}

TEST(OrganismWorldInterface, on_embryo_death_throws_when_id_type_is_not_embryo) {
	World          world = Karkinolution::Testing::World::make_small_world();
	WorldInterface interface{world};

	EXPECT_THROW(interface.on_embryo_death(EntityId{.value = gen_id(), .type = EntityTypes::CREATURE}), InvariantError);
	EXPECT_THROW(interface.on_embryo_death(EntityId{.value = gen_id(), .type = EntityTypes::CORPSE}), InvariantError);
	EXPECT_THROW(interface.on_embryo_death(EntityId{.value = gen_id(), .type = EntityTypes::EGG}), InvariantError);
}

TEST(OrganismWorldInterface, on_embryo_death_throws_when_remove_returns_false) {
	World          world = Karkinolution::Testing::World::make_small_world();
	WorldInterface interface{world};

	const EntityId nonexistent_id{.value = gen_id(), .type = EntityTypes::EMBRYO};
	// Explicitly verify that World::remove fails for this ID instead of relying on an implicit assumption that it does.
	ASSERT_FALSE(world.remove(nonexistent_id));

	EXPECT_THROW(interface.on_embryo_death(nonexistent_id), InvariantError);
}

TEST(OrganismWorldInterface, move_throws_when_id_type_is_not_creature) {
	World          world = Karkinolution::Testing::World::make_small_world();
	WorldInterface interface{world};
	const Vec2     target_position{1.0f, 1.0f};

	EXPECT_THROW(interface.move(EntityId{.value = gen_id(), .type = EntityTypes::CORPSE}, target_position),
				 InvariantError);
	EXPECT_THROW(interface.move(EntityId{.value = gen_id(), .type = EntityTypes::EMBRYO}, target_position),
				 InvariantError);
	EXPECT_THROW(interface.move(EntityId{.value = gen_id(), .type = EntityTypes::EGG}, target_position),
				 InvariantError);
}

TEST(OrganismWorldInterface, move_throws_when_update_returns_false) {
	World          world = Karkinolution::Testing::World::make_small_world();
	WorldInterface interface{world};
	const Vec2     target_position{1.0f, 1.0f};

	const EntityId nonexistent_id{.value = gen_id(), .type = EntityTypes::CREATURE};
	// Explicitly verify that World::update fails for this ID instead of relying on an implicit assumption that it does.
	ASSERT_FALSE(world.update(nonexistent_id, target_position));

	EXPECT_THROW(interface.move(nonexistent_id, target_position), InvariantError);
}
