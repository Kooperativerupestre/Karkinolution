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
	struct CreateWorldResult {
			std::optional<World::WorldId>                              world_id;
			std::optional<KShared::Ownership::GiftLease<World::World>> lease;
	};

	/// Server-wide coordinator for `WorldStorage` and per-connection world ownership.
	///
	/// Architectural role:
	/// - Sits above individual connections as the single thread-safe authority (`mutex`) that
	///   tracks which `ConnectionId` currently owns each leased `World` (`registry`).
	/// - Decouples world lifecycle and exclusivity invariants from networking/session types:
	///   `Simulation` knows nothing about `Connection`, sockets, or `WorldLeaseInterface`; it
	///   only mints/returns `GiftLease<World>` on acquisition and consumes detached leases by
	///   rvalue on release so `registry` cleanup and `WorldStorage` return happen atomically.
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

			// Creation and optional acquisition share `mutex` so no other connection can claim the
			// newly created world between `worlds.add()` and `worlds.take()`. Returns the lease by
			// value instead of mutating a connection's internal slot directly.
			CreateWorldResult
			create_world(const World::WorldPreset &preset, bool auto_connect, ConnectionId connection_id);

			std::vector<World::WorldId>                                get_all_world_ids() const;
			std::optional<KShared::Ownership::GiftLease<World::World>> take_world(World::WorldId id,
																				  ConnectionId   connection_id);

			// Consumes a detached lease by rvalue so `registry` cleanup and `GiftLease` destruction
			// (which returns the world to `WorldStorage`) happen atomically under `mutex`.
			bool release_world(ConnectionId                                                 connection_id,
							   std::optional<KShared::Ownership::GiftLease<World::World>> &&world_lease);

			std::optional<WorldState> get_world_state(World::WorldId id) const;
	};
} // namespace Karkinolution::Networking::ServerSide::Simulation
