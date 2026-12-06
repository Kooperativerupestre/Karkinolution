#include "app/aliases.hpp"
#include "shared/functional/unique_gift.hpp"

#include <app/world_environment.hpp>
#include <optional>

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

	std::optional<KShared::Functional::GiftLease<const World>> WorldEnvironment::take_current_world() const {
		return environment.take_current_world();
	}

	std::optional<KShared::Functional::GiftLease<World>> WorldEnvironment::take_current_world() {
		return environment.take_current_world();
	}

	WorldResponseResult WorldEnvironment::request_world_scope(const WorldRequestData &data) {
		return environment.request_world_scope(data);
	}

} // namespace KApp