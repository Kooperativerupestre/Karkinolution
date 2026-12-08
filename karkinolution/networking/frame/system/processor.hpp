#pragma once

#include "karkinolution/networking/frame/system/models.hpp"
#include "karkinolution/world/world.hpp"
#include "shared/ownership/unique_gift.hpp"

#include <cstddef>
#include <karkinolution/networking/server_side/connection/simulation_adapter/simulation_adapter.hpp>

namespace Karkinolution {
	namespace Networking {
		namespace Frames::System {
			namespace Processor {
				Frames::System::Models::Response::Response
				process(const Frames::System::Models::Request::Request                            &call,
						ServerSide::Connection::SimulationAdapter::SimulationAdapter              &simulation,
						std::optional<KShared::Ownership::GiftLease<Karkinolution::World::World>> &world_lease);
			} // namespace Processor
		} // namespace Frames::System
	} // namespace Networking
} // namespace Karkinolution
