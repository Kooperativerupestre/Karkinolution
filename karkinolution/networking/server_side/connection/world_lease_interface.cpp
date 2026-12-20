#include "karkinolution/networking/server_side/connection/world_lease_interface.hpp"

#include "karkinolution/networking/server_side/connection/world_slot.hpp"

#include <stdexcept>
#include <utility>

namespace Karkinolution::Networking::ServerSide::Connection {
	WorldLeaseInterface::WorldLeaseInterface(WorldSlot &world_slot)
		: count_(0)
		, world_slot_(world_slot) {}

	bool WorldLeaseInterface::has_world() const {
		return world_slot_.world.has_value();
	}

	std::uint64_t WorldLeaseInterface::count() const {
		return count_;
	}

	World::World &WorldLeaseInterface::world() {
		if (!world_slot_.world) {
			throw std::logic_error("Attempted to access world when no world lease is attached");
		}
		return world_slot_.world->get();
	}

	const World::World &WorldLeaseInterface::world() const {
		if (!world_slot_.world) {
			throw std::logic_error("Attempted to access world when no world lease is attached");
		}
		return world_slot_.world->get();
	}

	void WorldLeaseInterface::attach(KShared::Ownership::GiftLease<World::World> &&lease) {
		if (world_slot_.world) {
			throw std::logic_error("Cannot attach a new world lease while one is already active");
		}
		world_slot_.world.emplace(std::move(lease));
		world_slot_.generation_id = count_;
		count_++;
	}

	std::optional<KShared::Ownership::GiftLease<World::World>> WorldLeaseInterface::detach() {
		world_slot_.world->get()
			.on_event_push_do_nothing(); // Necessary to clear the event callback so another connection can use it.
		count_++;

		// Detach must not reset the slot's generation ID, even though it might be tempting to do so, because the
		// connection needs a way to know which world it was connected to in order to synchronize the events it has to
		// send properly.
		return std::exchange(world_slot_.world, std::nullopt);
	}
} // namespace Karkinolution::Networking::ServerSide::Connection
