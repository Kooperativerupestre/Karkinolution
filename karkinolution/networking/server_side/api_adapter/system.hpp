#pragma once

#include "karkinolution/networking/frame/system/models.hpp"
#include "karkinolution/networking/server_side/connection/simulation_adapter/simulation_adapter.hpp"
#include "karkinolution/networking/server_side/connection/world_lease_interface.hpp"

namespace Karkinolution::Networking::ServerSide::APIBYA::System {
	Frames::System::Models::Response::Response
	get_all_world_ids(const Frames::System::Models::Request::Request   &call,
					  Connection::SimulationAdapter::SimulationAdapter &simulation);

	Frames::System::Models::Response::Response config(const Frames::System::Models::Request::Request   &call,
													  Connection::SimulationAdapter::SimulationAdapter &simulation,
													  Connection::WorldLeaseInterface                  &world_lease);

	Frames::System::Models::Response::Response
	create_world(const Frames::System::Models::Request::Request   &call,
				 Connection::SimulationAdapter::SimulationAdapter &simulation,
				 Connection::WorldLeaseInterface                  &world_lease);
} // namespace Karkinolution::Networking::ServerSide::APIBYA::System
