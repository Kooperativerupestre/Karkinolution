#include "karkinolution/networking/server_side/connection/world_lease_interface.hpp"

#include <stdexcept>
#include <utility>

namespace Karkinolution::Networking::ServerSide::Connection {
	WorldLeaseInterface::WorldLeaseInterface(std::optional<KShared::Ownership::GiftLease<World::World>> &world_lease)
		: world_lease_(world_lease) {}

	bool WorldLeaseInterface::has_world() const {
		return world_lease_.has_value();
	}

	World::World &WorldLeaseInterface::world() {
		if (!world_lease_) {
			throw std::logic_error("Attempted to access world when no world lease is attached");
		}
		return world_lease_->get();
	}

	const World::World &WorldLeaseInterface::world() const {
		if (!world_lease_) {
			throw std::logic_error("Attempted to access world when no world lease is attached");
		}
		return world_lease_->get();
	}

	void WorldLeaseInterface::attach(KShared::Ownership::GiftLease<World::World> &&lease) {
		if (world_lease_) {
			throw std::logic_error("Cannot attach a new world lease while one is already active");
		}
		world_lease_.emplace(std::move(lease));
	}

	std::optional<KShared::Ownership::GiftLease<World::World>> WorldLeaseInterface::detach() {
		return std::exchange(world_lease_, std::nullopt);
	}
} // namespace Karkinolution::Networking::ServerSide::Connection
