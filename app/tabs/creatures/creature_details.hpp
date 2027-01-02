#pragma once

#include "app/world_types.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace KApp::Tabs::Creatures {
	// The view searches only the selected CurrentWorld snapshot; it never requests creature data from the server.
	const Creature* find_creature_by_id(const std::vector<Creature> &creatures, std::string_view entered_id);

	// The view searches only the selected CurrentWorld snapshot; it never requests creature data from the server.
	std::vector<std::vector<std::string>> make_creature_details_rows(const std::vector<Creature> &creatures,
																	 std::string_view             entered_id);
} // namespace KApp::Tabs::Creatures
