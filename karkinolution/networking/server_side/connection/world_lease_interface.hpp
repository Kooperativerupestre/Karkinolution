#pragma once

#include "karkinolution/world/world.hpp"
#include "shared/functional/unique_gift.hpp"

#include <mutex>
#include <optional>

namespace Karkinolution {
	namespace Networking {
		namespace ServerSide {
			namespace Connection {
				class WorldLeaseInterface {
					private:

						std::optional<KShared::Functional::GiftLease<World::World>> &world_lease_;

					public:

						WorldLeaseInterface(std::optional<KShared::Functional::GiftLease<World::World>> &world_lease)
							: world_lease_(world_lease) {}

						bool has_world() const {
							return world_lease_.has_value();
						}

						auto &get() {
							return world_lease_;
						}
				};

			}; // namespace Connection
		} // namespace ServerSide
	} // namespace Networking
} // namespace Karkinolution