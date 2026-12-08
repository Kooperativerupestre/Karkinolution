#pragma once

#include "karkinolution/networking/connection_id.hpp"
#include "karkinolution/networking/world_state.hpp"
#include "karkinolution/world/world.hpp"
#include "karkinolution/world/world_storage.hpp"
#include "shared/functional/data_structures.hpp"
#include "shared/functional/optional_reference.hpp"
#include "shared/math/stats/compile_values.hpp"
#include "shared/ownership/unique_gift.hpp"

#include <atomic>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace Karkinolution::Networking::ServerSide::Simulation {
	class Simulation {
		private:

			mutable std::mutex mutex;

			World::WorldStorage &worlds;

			std::unordered_map<World::WorldId, ConnectionId> registry;

			std::optional<ConnectionId> get_connection_id_that_owns_world(World::WorldId id) const;

		public:

			explicit Simulation(World::WorldStorage &worlds)
				: worlds(worlds) {}

			bool has_world(World::WorldId id) const;
			// Creation and optional acquisition must share this lock or another connection can claim the new world.
			std::optional<World::WorldId>
			create_world(const World::WorldPreset                                   &preset,
						 bool                                                        auto_connect,
						 ConnectionId                                                connection_id,
						 std::optional<KShared::Ownership::GiftLease<World::World>> &world_lease);

			std::vector<World::WorldId>                                get_all_world_ids() const;
			std::optional<KShared::Ownership::GiftLease<World::World>> take_world(World::WorldId id,
																				  ConnectionId   connection_id);
			bool                                                       release_world(ConnectionId                                                connection_id,
																					 std::optional<KShared::Ownership::GiftLease<World::World>> &world_lease);
			std::optional<WorldState>                                  get_world_state(World::WorldId id) const;
	};
} // namespace Karkinolution::Networking::ServerSide::Simulation
