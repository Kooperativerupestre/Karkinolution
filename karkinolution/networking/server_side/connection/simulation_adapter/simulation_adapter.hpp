#pragma once

#include "karkinolution/networking/config_output.hpp"
#include "karkinolution/networking/connection_id.hpp"
#include "karkinolution/networking/server_side/simulation/simulation.hpp"
#include "karkinolution/networking/world_state.hpp"
#include "karkinolution/world/world.hpp"
#include "shared/ownership/unique_gift.hpp"

#include <optional>
#include <vector>

namespace Karkinolution::Networking::ServerSide::Connection::SimulationAdapter {
	class SimulationAdapter {
		private:

			Simulation::Simulation &simulation;
			ConnectionId            connection_id;

		public:

			SimulationAdapter(Simulation::Simulation &simulation, ConnectionId connection_id)
				: simulation(simulation)
				, connection_id(connection_id) {}

			ConnectionId get_connection_id() const {
				return connection_id;
			}

			std::vector<World::WorldId> get_all_world_ids() const {
				return simulation.get_all_world_ids();
			}

			std::optional<WorldState> get_state(World::WorldId id) const {
				return simulation.get_world_state(id);
			}

			std::optional<World::WorldId>
			create_world(const World::WorldPreset                                   &preset,
						 bool                                                        auto_connect,
						 std::optional<KShared::Ownership::GiftLease<World::World>> &world_lease) {
				return simulation.create_world(preset, auto_connect, connection_id, world_lease);
			}

			/// Leases the specified world from WorldStorage for this connection.
			/// If successful, moves the GiftLease into world_lease and activates world acquisition.
			/// If the world does not exist or is already held by another connection, returns false.
			ConfigOutput config(std::optional<World::WorldId>                               new_world_id,
								std::optional<KShared::Ownership::GiftLease<World::World>> &world_lease) {
				if (!new_world_id) {
					return {.could_connect = simulation.release_world(connection_id, world_lease)};
				}

				auto lease = simulation.take_world(*new_world_id, connection_id);

				if (!lease) {
					return {.could_connect = false};
				}
				world_lease.emplace(std::move(lease.value()));
				return {.could_connect = true};
			}
	};
} // namespace Karkinolution::Networking::ServerSide::Connection::SimulationAdapter
