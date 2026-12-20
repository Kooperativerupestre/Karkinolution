#include "karkinolution/world/world.hpp"
#include "shared/ownership/unique_gift.hpp"

#include <karkinolution/networking/server_side/simulation/simulation.hpp>

namespace Karkinolution::Networking::ServerSide::Simulation {
	std::optional<ConnectionId> Simulation::get_connection_id_that_owns_world(World::WorldId id) const {
		const auto connection_id = KShared::Functional::try_at(registry, id);
		if (connection_id) {
			return *connection_id;
		}
		return std::nullopt;
	}

	bool Simulation::has_world(World::WorldId id) const {
		std::lock_guard lock{mutex};
		return registry.contains(id);
	}

	CreateWorldResult
	Simulation::create_world(const World::WorldPreset &preset, bool auto_connect, ConnectionId connection_id) {
		std::lock_guard lock{mutex};
		World::World    world{preset};
		const auto      world_id = world.get_id();
		if (!worlds.add(std::move(world))) {
			return {.world_id = std::nullopt, .lease = std::nullopt};
		}

		if (auto_connect) {
			auto lease = worlds.take(world_id);
			if (!lease) {
				worlds.remove(world_id);
				return {.world_id = std::nullopt, .lease = std::nullopt};
			}
			registry[world_id] = connection_id;
			return {.world_id = world_id, .lease = std::move(lease)};
		}
		return {.world_id = world_id, .lease = std::nullopt};
	}

	std::vector<World::WorldId> Simulation::get_all_world_ids() const {
		std::lock_guard lock{mutex};
		return worlds.get_all_world_ids();
	}

	std::optional<KShared::Ownership::GiftLease<World::World>> Simulation::take_world(World::WorldId id,
																					  ConnectionId   connection_id) {
		std::lock_guard lock{mutex};
		auto            lease = worlds.take(id);
		if (lease) {
			registry[id] = connection_id;
		}
		return lease;
	}

	bool Simulation::release_world(ConnectionId                                                 connection_id,
								   std::optional<KShared::Ownership::GiftLease<World::World>> &&world_lease) {
		std::lock_guard lock{mutex};
		if (!world_lease) {
			return true;
		}

		const auto world_id = world_lease->get().get_id();
		const auto owner    = registry.find(world_id);
		if (owner == registry.end() || owner->second != connection_id) {
			return false;
		}

		// Erase ownership from `registry` before resetting `world_lease` (which returns the
		// world to `WorldStorage`), while still holding `mutex` so no other connection can
		// observe the world as free before `registry` is updated.
		registry.erase(owner);
		world_lease.reset();
		return true;
	}

	std::optional<WorldState> Simulation::get_world_state(World::WorldId id) const {
		std::lock_guard lock{mutex};
		const auto      connection_id = get_connection_id_that_owns_world(id);

		return WorldState{.owner = connection_id};
	}
} // namespace Karkinolution::Networking::ServerSide::Simulation
