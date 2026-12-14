#pragma once

#include "karkinolution/networking/frame/base/contract.hpp"
#include "karkinolution/networking/frame/world/aliases.hpp"
#include "karkinolution/world/world.hpp"

#include <cstddef>
#include <vector>

namespace Karkinolution::Networking::ServerSide::APIBYA::World {
	ResponseFrame tick_world(Karkinolution::World::World  &world,
							 Frames::Base::RequestId       request_id,
							 const std::vector<std::byte> &payload);
} // namespace Karkinolution::Networking::ServerSide::APIBYA::World