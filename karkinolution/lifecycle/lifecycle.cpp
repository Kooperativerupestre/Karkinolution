#include "karkinolution/organism/entities/embryo/motor.hpp"
#include "karkinolution/organism/world_interface.hpp"
#include "karkinolution/terrain/soil/motor.hpp"
#include "karkinolution/world/world.hpp"

#include <karkinolution/lifecycle/lifecycle.hpp>

namespace Karkinolution::Lifecycle {

	namespace {
		void run_entity(Karkinolution::Organisms::Entities::Entity &entity,
						Karkinolution::Organisms::WorldInterface   &world_interface) {
			if (std::holds_alternative<Karkinolution::Organisms::Entities::Embryo::Embryo>(entity)) {
				Karkinolution::Organisms::Entities::Embryo::Motor::EmbryoMotor::run(
					std::get<Karkinolution::Organisms::Entities::Embryo::Embryo>(entity),
					world_interface);
			} else if (std::holds_alternative<Karkinolution::Organisms::Entities::Creature::Creature>(entity)) {
				Karkinolution::Organisms::Entities::Creature::Motor::CreatureMotor::run(
					std::get<Karkinolution::Organisms::Entities::Creature::Creature>(entity),
					world_interface);
			} else if (std::holds_alternative<Karkinolution::Organisms::Entities::Corpse::Corpse>(entity)) {
				Karkinolution::Organisms::Entities::Corpse::Motor::run(
					std::get<Karkinolution::Organisms::Entities::Corpse::Corpse>(entity),
					world_interface);
			} else if (std::holds_alternative<Karkinolution::Organisms::Entities::Egg::Egg>(entity)) {
				return;
				// TODO
			}
		}
	} // namespace

	void run(Karkinolution::Organisms::Entities::Entity &entity, Karkinolution::World::World &world) {
		Karkinolution::Organisms::WorldInterface world_interface{world};
		run_entity(entity, world_interface);
	}

	void run(Karkinolution::World::World &world) {
		world.pass_time();
		for (auto &entry : world.territory().registry()) {
			Karkinolution::Terrain::Soil::Motor::SoilPieceMotor::run(entry.second);
		}

		std::vector<Karkinolution::Organisms::Entities::EntityId> entity_ids;
		for (const auto id : world.entities_registry().keys()) {
			entity_ids.push_back(id);
		}

		Karkinolution::Organisms::WorldInterface world_interface{world};
		for (const auto id : entity_ids) {
			if (world.entities_registry().exists(id)) {
				run_entity(world.at_entity(id), world_interface);
			}
		}

	} // namespace Karkinolution::Lifecycle
} // namespace Karkinolution::Lifecycle
