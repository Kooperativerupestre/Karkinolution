#include "app/aliases.hpp"
#include "app/logger.hpp"
#include "app/synchronizer.hpp"
#include "app/window.hpp"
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
#include "shared/core/color.hpp"

#include <format>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>

using namespace KApp;

namespace {
	void add_text_input_scroll_demo(KApp::Panel &panel) {
		namespace Components = Opsiamethystos::Graphics::Panel::Components;
		namespace LowLevel   = Components::LowLevel;
		namespace Geometry   = Opsiamethystos::Math::Geometry;

		auto instructions = std::make_shared<Components::Component>(Components::AllComponents{
			LowLevel::Text{Geometry::Rectangle{Geometry::Position{0, 95}, Geometry::Width{520}, Geometry::Height{30}},
						   "Temporary TextInput demo: click the field, then try Home, End and typing.",
						   KShared::Colors::Presets::Gray,
						   20}});
		if (!panel.add(instructions)) {
			throw std::runtime_error("Failed to add text input demo instructions");
		}

		auto input = std::make_shared<Components::Component>(Components::AllComponents{LowLevel::TextInput{
			Geometry::Rectangle{Geometry::Position{0, 150}, Geometry::Width{360}, Geometry::Height{40}},
			KShared::Colors::Presets::White,
			KShared::Colors::Presets::Gray,
			KShared::Math::LV::CT::GreaterThanZeroValue<int>{20},
			Opsiamethystos::Drivers::Keyboard::raylib_source(),
			Opsiamethystos::Drivers::Mouse::raylib_source()}});
		std::get<LowLevel::TextInput>(input->get_data())
			.set_text("This is a temporary horizontal scrolling test. Click here, type, and move with the arrows.");
		if (!panel.add(input)) {
			throw std::runtime_error("Failed to add text input demo field");
		}
	}
} // namespace

int main(const int argc, char** argv) {
	const bool text_input_scroll_demo = argc == 2 && std::string_view{argv[1]} == "--text-input-scroll-demo";
	if (argc > 1 && !text_input_scroll_demo) {
		throw std::invalid_argument("Unknown application argument");
	}

	KApp::app_logger.log<LogLevel::Info>("App is initializing");

	KApp::Presets::Screen screen_preset{.width = 800, .height = 450};

	KApp::app_logger.log<LogLevel::Info>(
		std::format("The width of screen is {} and the height is {}", screen_preset.width, screen_preset.height));

	KApp::Window::init_before_loop(screen_preset);


	auto panel_width    = Opsiamethystos::Math::Geometry::Width{800};
	auto panel_height   = Opsiamethystos::Math::Geometry::Height{450};
	auto panel_position = Opsiamethystos::Math::Geometry::Position{400, 225};

	KApp::app_logger.log<LogLevel::Info>(std::format("The width of the Panel is {}", panel_width.value()));
	KApp::app_logger.log<LogLevel::Info>(std::format("The height of the Panel is {}", panel_height.value()));
	KApp::app_logger.log<LogLevel::Info>(
		std::format("The position of the Panel is (x: {} | y: {})", panel_position.x, panel_position.y));
	Panel panel{Opsiamethystos::Math::Geometry::Rectangle{panel_position, panel_width, panel_height}};


	KApp::Synchronizer synchronizer{panel};
	if (text_input_scroll_demo) {
		add_text_input_scroll_demo(panel);
	}


	app_logger.log<LogLevel::Debug>("The windows is initializing");
	while (!KApp::Window::should_window_close()) {

		KApp::Window::init_inside_loop();


		const auto layout = panel.update();
		if (!layout) {
			throw std::runtime_error(std::string{Opsiamethystos::Graphics::Panel::to_string(layout.error().code)});
		}
		assert(!layout->overflowed);

		panel.draw();


		KApp::Window::end_inside_loop();
	}
	KApp::Window::end_after_loop();
	app_logger.shutdown();
	return 0;
}
