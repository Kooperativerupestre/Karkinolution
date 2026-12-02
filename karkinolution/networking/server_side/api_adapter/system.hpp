#pragma once

#include "karkinolution/networking/frame/system/models.hpp"
#include "karkinolution/networking/server_side/connection/simulation_adapter/simulation_adapter.hpp"
#include "karkinolution/world/world.hpp"
#include "shared/functional/unique_gift.hpp"

#include <optional>

namespace Karkinolution::Networking::ServerSide::APIBYA::System {
	Frames::System::Models::SystemOutput::Response
	get_all_world_ids(const Frames::System::Models::SystemCall::Request &call,
					  Connection::SimulationAdapter::SimulationAdapter  &simulation);

	Frames::System::Models::SystemOutput::Response
	config(const Frames::System::Models::SystemCall::Request     &call,
		   Connection::SimulationAdapter::SimulationAdapter      &simulation,
		   std::optional<GiftLease<Karkinolution::World::World>> &world_lease);

	Frames::System::Models::SystemOutput::Response
	create_world(const Frames::System::Models::SystemCall::Request     &call,
				 Connection::SimulationAdapter::SimulationAdapter      &simulation,
				 std::optional<GiftLease<Karkinolution::World::World>> &world_lease);
} // namespace Karkinolution::Networking::ServerSide::APIBYA::System
