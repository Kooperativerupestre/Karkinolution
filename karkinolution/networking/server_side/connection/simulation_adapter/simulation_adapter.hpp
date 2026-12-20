#pragma once

#include "karkinolution/networking/config_output.hpp"
#include "karkinolution/networking/connection_id.hpp"
#include "karkinolution/networking/server_side/connection/world_lease_interface.hpp"
#include "karkinolution/networking/server_side/simulation/simulation.hpp"
#include "karkinolution/networking/world_state.hpp"
#include "karkinolution/world/world.hpp"

#include <optional>
#include <vector>

namespace Karkinolution::Networking::ServerSide::Connection::SimulationAdapter {
	/// Connection-scoped bridge between a single connection (`ConnectionId`) and `Simulation`.
	///
	/// Architectural role:
	/// - Binds the connection's identity (`connection_id`) so `SystemSession` / APIBYA handlers
	///   can invoke server-level operations without passing `ConnectionId` everywhere or exposing
	///   `Simulation` directly to `Connection` internals.
	/// - Orchestrates world lease transitions on the connection side using `WorldLeaseInterface`
	///   (`attach()` / `detach()`), ensuring the connection's lease state stays synchronized with
	///   `Simulation::registry` and `WorldStorage` without coupling `Simulation` to `Connection`.
	class SimulationAdapter {
		private:

			Simulation::Simulation &simulation;
			ConnectionId            connection_id;

		public:

			SimulationAdapter(Simulation::Simulation &simulation, ConnectionId connection_id);

			ConnectionId get_connection_id() const;

			std::vector<World::WorldId> get_all_world_ids() const;

			std::optional<WorldState> get_state(World::WorldId id) const;

			/// Creates a new world in `Simulation` and, if `auto_connect` is true, attaches the
			/// returned lease to the connection via `WorldLeaseInterface`.
			/// Why `WorldLeaseInterface` instead of raw `optional<GiftLease>&`:
			/// - `create_world` must not overwrite an already-active world lease without releasing
			///   it first (`attach()` enforces this invariant).
			std::optional<World::WorldId>
			create_world(const World::WorldPreset &preset, bool auto_connect, WorldLeaseInterface &world_lease);

			/// Updates the world leased by this connection via `WorldLeaseInterface`.
			///
			/// Lifecycle & concurrency guarantees:
			/// - Release (`!new_world_id`): `detach()` moves the `GiftLease` out of the connection
			///   first (making `WorldSession::is_ready()` false immediately), while keeping the
			///   `GiftLease` alive until `Simulation::release_world()` erases `registry` and
			///   resets the lease atomically under `Simulation::mutex`.
			/// - Acquire (`new_world_id`): if the connection already holds a world, it is released
			///   first so `Simulation::registry` never leaks the previous ownership entry. Then
			///   `Simulation::take_world()` acquires exclusive ownership under `Simulation::mutex`
			///   before `attach()` stores the lease on the connection.
			ConfigOutput config(std::optional<World::WorldId> new_world_id, WorldLeaseInterface &world_lease);
	};
} // namespace Karkinolution::Networking::ServerSide::Connection::SimulationAdapter
