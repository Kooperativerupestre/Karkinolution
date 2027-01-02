#pragma once

#include "app/aliases.hpp"

#include <format>
#include <memory>
#include <stdexcept>

namespace KApp::Tabs {

	inline void add_to_panel(Panel                            &panel,
							 const std::shared_ptr<Component> &component,
							 const char*                       component_name,
							 const char*                       panel_name) {
		if (!panel.add(component)) {
			throw std::runtime_error(std::format("Failed to add {} to {} panel", component_name, panel_name));
		}
	}

} // namespace KApp::Tabs
