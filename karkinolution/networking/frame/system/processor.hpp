#pragma once

#include "karkinolution/networking/frame/system/models.hpp"

#include <karkinolution/networking/server_side/connection/simulation_adapter/simulation_adapter.hpp>
#include <karkinolution/networking/server_side/connection/world_lease_interface.hpp>

namespace Karkinolution {
	namespace Networking {
		namespace Frames::System {
			namespace Processor {
				Frames::System::Models::Response::Response
				process(const Frames::System::Models::Request::Request               &request,
						ServerSide::Connection::SimulationAdapter::SimulationAdapter &simulation,
						ServerSide::Connection::WorldLeaseInterface                  &world_lease);
			} // namespace Processor
		} // namespace Frames::System
	} // namespace Networking
} // namespace Karkinolution
