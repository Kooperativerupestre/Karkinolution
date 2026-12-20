#include "karkinolution/networking/server_side/connection/simulation_adapter/simulation_adapter.hpp"

#include <utility>

namespace Karkinolution::Networking::ServerSide::Connection::SimulationAdapter {
	SimulationAdapter::SimulationAdapter(Simulation::Simulation &simulation, ConnectionId connection_id)
		: simulation(simulation)
		, connection_id(connection_id) {}

	ConnectionId SimulationAdapter::get_connection_id() const {
		return connection_id;
	}

	std::vector<World::WorldId> SimulationAdapter::get_all_world_ids() const {
		return simulation.get_all_world_ids();
	}

	std::optional<WorldState> SimulationAdapter::get_state(World::WorldId id) const {
		return simulation.get_world_state(id);
	}

	std::optional<World::WorldId> SimulationAdapter::create_world(const World::WorldPreset &preset,
																  bool                      auto_connect,
																  WorldLeaseInterface      &world_lease) {
		auto result = simulation.create_world(preset, auto_connect, connection_id);
		if (result.lease) {
			world_lease.attach(std::move(*result.lease));
		}
		return result.world_id;
	}

	ConfigOutput SimulationAdapter::config(std::optional<World::WorldId> new_world_id,
										   WorldLeaseInterface          &world_lease) {
		if (!new_world_id) {
			auto detached = world_lease.detach();
			return {.could_connect = simulation.release_world(connection_id, std::move(detached))};
		}

		if (world_lease.has_world()) {
			if (!config(std::nullopt, world_lease).could_connect) {
				return {.could_connect = false};
			}
		}

		auto lease = simulation.take_world(*new_world_id, connection_id);
		if (!lease) {
			return {.could_connect = false};
		}
		world_lease.attach(std::move(lease.value()));
		return {.could_connect = true};
	}
} // namespace Karkinolution::Networking::ServerSide::Connection::SimulationAdapter
