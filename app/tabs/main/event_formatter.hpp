#pragma once

#include "app/aliases.hpp"
#include "app/world_types.hpp"

#include <string>

namespace KApp::Tabs::Main {
	// Formats a received world event into a human-readable console line, substituting known creature names.
	std::string format_event(const Event &event, const World &world);
} // namespace KApp::Tabs::Main
