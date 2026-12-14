#pragma once

#include "karkinolution/networking/client_side/client/client.hpp"
#include "karkinolution/networking/client_side/interpreters/concepts.hpp"
#include "karkinolution/networking/client_side/interpreters/corpse.hpp"
#include "karkinolution/networking/client_side/interpreters/creature.hpp"
#include "karkinolution/networking/client_side/interpreters/generic_id.hpp"
#include "karkinolution/networking/client_side/interpreters/internal_aliases.hpp"
#include "karkinolution/networking/client_side/interpreters/soil.hpp"
#include "karkinolution/networking/client_side/interpreters/territory.hpp"
#include "karkinolution/networking/frame/world/motor.hpp"

#include <cstddef>
#include <vector>

namespace Karkinolution::Networking::ClientSide::Interpreters::World {
	namespace Corpse    = Interpreters::Corpse;
	namespace Creature  = Interpreters::Creature;
	namespace Soil      = Interpreters::Soil;
	namespace Territory = Interpreters::Territory;

	template <CanRequestWorldScope T> void tick_world(T &client) {
		const auto built = Frames::World::Motor::make_request(RequestSubTypes::CYCLE,
															  GENERIC_INTERPRETER_ID,
															  Resource::WORLD,
															  std::vector<std::byte>{},
															  CycleExtra{});

		const Client::WorldRequestData data = {.sub_type = built.get_sub_type(),
											   .resource = built.get_resource(),
											   .payload  = built.get_payload(),
											   .extra    = built.get_extra()};

		const auto result = client.request_world_scope(data);
	}
} // namespace Karkinolution::Networking::ClientSide::Interpreters::World

namespace WorldInterpreter = Karkinolution::Networking::ClientSide::Interpreters::World;
