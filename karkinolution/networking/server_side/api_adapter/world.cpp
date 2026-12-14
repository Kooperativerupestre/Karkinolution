#include "karkinolution/api/world.hpp"

#include "karkinolution/networking/frame/world/aliases.hpp"
#include "karkinolution/networking/frame/world/motor.hpp"

#include <karkinolution/networking/server_side/api_adapter/world.hpp>

namespace Karkinolution::Networking::ServerSide::APIBYA {
	ResponseFrame World::tick_world(Karkinolution::World::World  &world,
									Frames::Base::RequestId       request_id,
									const std::vector<std::byte> &payload) {
		Karkinolution::API::World::tick(world);

		return Frames::World::Motor::make_none_response(request_id);
	}
} // namespace Karkinolution::Networking::ServerSide::APIBYA