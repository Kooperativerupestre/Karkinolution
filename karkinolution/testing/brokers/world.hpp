#pragma once

#include "karkinolution/world/world.hpp"

namespace Karkinolution::Testing::Brokers::World {

	class Access {
		public:

			static Karkinolution::Terrain::EntityMap &get_entity_map(Karkinolution::World::World &world) {
				return world.entity_map_;
			}

			static const Karkinolution::Terrain::EntityMap &get_entity_map(const Karkinolution::World::World &world) {
				return world.entity_map_;
			}

			static Karkinolution::Terrain::Territory &get_territory(Karkinolution::World::World &world) {
				return world.territory_;
			}

			static const Karkinolution::Terrain::Territory &get_territory(const Karkinolution::World::World &world) {
				return world.territory_;
			}

			static Karkinolution::Organisms::Entities::EntitiesRegistry &
			get_entities_registry(Karkinolution::World::World &world) {
				return world.entities_registry_;
			}

			static const Karkinolution::Organisms::Entities::EntitiesRegistry &
			get_entities_registry(const Karkinolution::World::World &world) {
				return world.entities_registry_;
			}

			static Karkinolution::World::Events::EventsQueue &get_events_queue(Karkinolution::World::World &world) {
				return world.events_queue_;
			}

			static const Karkinolution::World::Events::EventsQueue &
			get_events_queue(const Karkinolution::World::World &world) {
				return world.events_queue_;
			}
	};

} // namespace Karkinolution::Testing::Brokers::World
