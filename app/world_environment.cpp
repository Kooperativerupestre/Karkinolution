#include "app/aliases.hpp"
#include "shared/ownership/unique_gift.hpp"

#include <app/world_environment.hpp>
#include <chrono>
#include <cstddef>
#include <optional>
#include <vector>

namespace KApp {
	void WorldEnvironment::connect() {
		environment.connect();
		if (environment.is_connected()) {
			environment.sync_after_client_connects();
		}
	}

	void WorldEnvironment::disconnect() {
		environment.disconnect();
	}

	bool WorldEnvironment::is_connected() const {
		return environment.is_connected();
	}

	bool WorldEnvironment::has_current_world() const {
		return environment.has_current_world();
	}

	std::optional<KShared::Ownership::GiftLease<const World>> WorldEnvironment::take_current_world() const {
		return environment.take_current_world();
	}

	std::optional<KShared::Ownership::GiftLease<World>> WorldEnvironment::take_current_world() {
		return environment.take_current_world();
	}

	WorldResponseResult WorldEnvironment::request_world_scope(const WorldRequestData &data) {
		return environment.request_world_scope(data);
	}

	std::vector<Event> WorldEnvironment::pop_n_for(std::size_t n, std::chrono::milliseconds timeout) {
		return event_receiver.pop_n_for(n, timeout);
	}

} // namespace KApp