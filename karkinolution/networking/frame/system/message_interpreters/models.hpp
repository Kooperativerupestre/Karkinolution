#pragma once

#include "karkinolution/world/id.hpp"

#include <optional>

namespace Karkinolution::Networking::Frames::System::MessageInterpreters::Models {
	struct WorldCreatedOutput {
			std::optional<Karkinolution::World::WorldId> world_id;
	};
} // namespace Karkinolution::Networking::Frames::System::MessageInterpreters::Models
