#include "app/synchronizer.hpp"

#include "app/theme.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"

#include <cassert>
#include <format>
#include <stdexcept>
#include <string>

namespace KApp {

	void add_to_panel(Panel                            &panel,
					  const std::shared_ptr<Component> &component,
					  const char*                       component_name,
					  const char*                       panel_name) {
		if (!panel.add(component)) {
			throw std::runtime_error(std::format("Failed to add {} to {} panel", component_name, panel_name));
		}
	}

	Synchronizer::Synchronizer(const Opsiamethystos::Drivers::Font::FontsManager &fonts_manager,
							   Opsiamethystos::Drivers::Font::FontId              font_id)
		: tabs_manager(Panel{Math::Geometry::Rectangle{Math::Geometry::Position{700, 500},
													   Math::Geometry::Width{1400},
													   Math::Geometry::Height{800}}},
					   Math::Geometry::Rectangle{Math::Geometry::Position{700, 50},
												 Math::Geometry::Width{1400},
												 Math::Geometry::Height{80}},
					   "Main",
					   Theme::tab_styles(),
					   Theme::text_primary,
					   GreaterThanZeroValue<int>{24},
					   Math::Geometry::Thickness{2})
		, main_tab_viewer(environment, tabs_manager.get_current_panel(), fonts_manager, font_id)
		, creating_tab_viewer(environment)
		, drawer(480, 480, main_tab_viewer.get_board()) {
		tabs_manager.add(creatures_tab_viewer.create_panel(), "Creatures");
		tabs_manager.add(creating_tab_viewer.create_panel(), "Creating");
	}

	bool Synchronizer::has_current_world() const {
		return environment.has_current_world();
	}

	bool Synchronizer::is_connected() const {
		return environment.is_connected();
	}

	void Synchronizer::connect() {
		environment.connect();
	}

	void Synchronizer::disconnect() {
		environment.disconnect();
	}

	void Synchronizer::run() {
		main_tab_viewer.run_scheduled_tick();
		const auto active_tab_index = tabs_manager.get_current_panel_index();
		if (active_tab_index == MAIN_TAB_INDEX) {
			main_tab_viewer.run();
			if (const auto world = environment.take_current_world()) {
				drawer.draw(world->get());
			}
		} else if (active_tab_index == CREATURES_TAB_INDEX) {
			if (const auto world = environment.take_current_world()) {
				creatures_tab_viewer.run(world->get().get_creatures());
			} else {
				creatures_tab_viewer.run({});
			}
		}

		const auto layout = tabs_manager.update();
		if (!layout) {
			throw std::runtime_error(std::string{Opsiamethystos::Graphics::Panel::to_string(layout.error().code)});
		}
		assert(!layout->overflowed);

		tabs_manager.draw();
	}
} // namespace KApp
