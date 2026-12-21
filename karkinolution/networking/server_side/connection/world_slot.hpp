#pragma once

#include "karkinolution/world/world.hpp"
#include "shared/ownership/unique_gift.hpp"

#include <cstdint>
#include <optional>

namespace Karkinolution {
	namespace Networking {
		namespace ServerSide {
			struct WorldSlot {
				public:


					std::optional<KShared::Ownership::GiftLease<World::World>> world;

					// nullopt means no world is attached.
					std::optional<std::uint64_t> generation_id;
			};


		} // namespace ServerSide
	} // namespace Networking
} // namespace Karkinolution