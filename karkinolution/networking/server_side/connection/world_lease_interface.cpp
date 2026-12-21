#include "karkinolution/networking/server_side/connection/world_lease_interface.hpp"

#include "karkinolution/networking/server_side/connection/world_slot.hpp"

#include <optional>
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
		count_++;
		world_slot_.generation_id = count_;
	}

	std::optional<KShared::Ownership::GiftLease<World::World>> WorldLeaseInterface::detach() {
		if (!world_slot_.world) {
			return std::nullopt;
		}
		world_slot_.world->get()
			.on_event_push_do_nothing(); // Necessary to clear the event callback so another connection can use it.
		count_++;
		world_slot_.generation_id.reset();

		// Clearing the generation marks the detached state; the next attachment receives a new ID from count_.
		return std::exchange(world_slot_.world, std::nullopt);
	}
} // namespace Karkinolution::Networking::ServerSide::Connection
