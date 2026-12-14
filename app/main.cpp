#include "app/aliases.hpp"
#include "app/logger.hpp"
#include "app/synchronizer.hpp"
#include "opsiamethystos/drivers/keyboard.hpp"
#include "opsiamethystos/drivers/mouse.hpp"
#include "opsiamethystos/graphics/panel/components/board.hpp"
#include "opsiamethystos/graphics/panel/components/component.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/button.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/text.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/text_input.hpp"
#include "opsiamethystos/graphics/panel/layout_error.hpp"
#include "opsiamethystos/graphics/panel/panel.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"
#include "opsiamethystos/window/window.hpp"
#include "shared/core/color.hpp"

#include <format>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>

using namespace KApp;

int main() {

	KApp::app_logger.log<LogLevel::Info>("App is initializing");


	uint64_t window_width  = 1200;
	uint64_t window_height = 800;


	KApp::app_logger.log<LogLevel::Info>(std::format("The width of the screen is {}", window_width));
	KApp::app_logger.log<LogLevel::Info>(std::format("The height of the screen is {}", window_height));

	Opsiamethystos::Window::Window window{window_width, window_height, "Karkinolution", KShared::Colors::Presets::Cyan};

	auto panel_width    = Opsiamethystos::Math::Geometry::Width{1200};
	auto panel_height   = Opsiamethystos::Math::Geometry::Height{800};
	auto panel_position = Opsiamethystos::Math::Geometry::Position{600, 400};

	KApp::app_logger.log<LogLevel::Info>(std::format("The width of the Panel is {}", panel_width.value()));
	KApp::app_logger.log<LogLevel::Info>(std::format("The height of the Panel is {}", panel_height.value()));
	KApp::app_logger.log<LogLevel::Info>(
		std::format("The position of the Panel is (x: {} | y: {})", panel_position.x, panel_position.y));
	Panel panel{Opsiamethystos::Math::Geometry::Rectangle{panel_position, panel_width, panel_height}};


	KApp::Synchronizer synchronizer{panel};


	app_logger.log<LogLevel::Debug>("The windows is initializing");

	// The initial release intentionally uses synchronous request execution. Network I/O therefore blocks the UI thread,
	// contrary to the desired responsive-UI architecture. This is accepted technical debt; migrate request execution
	// and world synchronization to a non-blocking flow when the architecture is refactored.
	while (window.should_run()) {
		window.run();
		synchronizer.run();

		const auto layout = panel.update();
		if (!layout) {
			throw std::runtime_error(std::string{Opsiamethystos::Graphics::Panel::to_string(layout.error().code)});
		}
		assert(!layout->overflowed);

		panel.draw();

		window.end();
	}

	app_logger.log<LogLevel::Info>("Closing KApp...");
	app_logger.shutdown();
	return 0;
}
