#include "app/aliases.hpp"
#include "app/logger.hpp"
#include "app/synchronizer.hpp"
#include "opsiamethystos/drivers/font.hpp"
#include "opsiamethystos/drivers/font_manager.hpp"
#include "opsiamethystos/drivers/keyboard.hpp"
#include "opsiamethystos/drivers/mouse.hpp"
#include "opsiamethystos/graphics/panel/components/board.hpp"
#include "opsiamethystos/graphics/panel/components/component.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/button.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/text.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/text_input.hpp"
#include "opsiamethystos/graphics/panel/layout_error.hpp"
#include "opsiamethystos/graphics/panel/panel.hpp"
#include "opsiamethystos/graphics/panel/tabs_manager.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"
#include "opsiamethystos/window/window.hpp"
#include "shared/core/color.hpp"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

using namespace KApp;

namespace {
	std::vector<int32_t> get_kapp_font_codepoints() {
		std::vector<int32_t> codepoints;
		const auto           append_range = [&codepoints](const int32_t first, const int32_t last) {
            for (auto codepoint = first; codepoint <= last; ++codepoint) {
                codepoints.push_back(codepoint);
            }
		};

		append_range(0x20, 0x7E);
		append_range(0x00A0, 0x0103);
		append_range(0x0110, 0x0113);
		append_range(0x011A, 0x011B);
		append_range(0x0128, 0x012B);
		append_range(0x0143, 0x0144);
		append_range(0x0147, 0x0148);
		append_range(0x014C, 0x014F);
		append_range(0x0152, 0x0153);
		append_range(0x0168, 0x016D);
		append_range(0x0192, 0x0192);
		append_range(0x01A0, 0x01A1);
		append_range(0x01AF, 0x01B0);
		append_range(0x01CD, 0x01DC);
		append_range(0x01F8, 0x01F9);
		append_range(0x0251, 0x0251);
		append_range(0x0261, 0x0261);
		append_range(0x02BB, 0x02BB);
		append_range(0x02C7, 0x02C7);
		append_range(0x02C9, 0x02CB);
		append_range(0x02D9, 0x02D9);
		append_range(0x02EA, 0x02EB);
		append_range(0x0300, 0x0301);
		append_range(0x0304, 0x0304);
		append_range(0x0307, 0x0307);
		append_range(0x030C, 0x030C);
		append_range(0x1E3E, 0x1E3F);
		append_range(0x1EA0, 0x1EF9);
		return codepoints;
	}
} // namespace

int main() {

	KApp::app_logger.log<LogLevel::Info>("App is initializing");


	uint64_t window_width  = 1400;
	uint64_t window_height = 900;

	Opsiamethystos::Window::Window window{window_width, window_height, "Karkinolution", KShared::Colors::Presets::Cyan};

	KApp::app_logger.log<LogLevel::Info>(std::format("The width of the screen is {}", window_width));
	KApp::app_logger.log<LogLevel::Info>(std::format("The height of the screen is {}", window_height));
	Opsiamethystos::Drivers::Font::FontsManager fonts_manager;
	const auto                                  font_codepoints = get_kapp_font_codepoints();
	const auto                                  font_id =
		fonts_manager.load(std::filesystem::path{"assets/fonts/NotoSansCJKsc-Bold.otf"}, font_codepoints, 24);
	Opsiamethystos::Drivers::Font::DefaultFont default_font{fonts_manager, font_id};

	using Opsiamethystos::Graphics::Panel::TabsManager;
	using Opsiamethystos::Graphics::Panel::Components::LowLevel::Button::ButtonStyles;
	using Opsiamethystos::Math::Geometry::Height;
	using Opsiamethystos::Math::Geometry::Position;
	using Opsiamethystos::Math::Geometry::Rectangle;
	using Opsiamethystos::Math::Geometry::Thickness;
	using Opsiamethystos::Math::Geometry::Width;
	using MainTab = std::integral_constant<std::size_t, 0>;

	const Rectangle tabs_bounds{Position{700, 50}, Width{1400}, Height{80}};
	TabsManager     tabs_manager{
        Panel{Rectangle{Position{700, 500}, Width{1400}, Height{800}}},
        tabs_bounds,
        "Main",
        ButtonStyles{KShared::Colors::Presets::White, KShared::Colors::Presets::Blue, KShared::Colors::Presets::Green},
        KShared::Colors::Presets::Black,
        GreaterThanZeroValue<int>{24},
        Thickness{2}};
	KApp::Synchronizer synchronizer{MainTab::value, tabs_manager.get_current_panel()};


	app_logger.log<LogLevel::Debug>("The windows is initializing");

	// The initial release intentionally uses synchronous request execution. Network I/O therefore blocks the UI thread,
	// contrary to the desired responsive-UI architecture. This is accepted technical debt; migrate request execution
	// and world synchronization to a non-blocking flow when the architecture is refactored.
	while (window.should_run()) {
		window.run();
		synchronizer.run(tabs_manager.get_current_panel_index());

		const auto layout = tabs_manager.update();
		if (!layout) {
			throw std::runtime_error(std::string{Opsiamethystos::Graphics::Panel::to_string(layout.error().code)});
		}
		assert(!layout->overflowed);

		tabs_manager.draw();

		window.end();
	}

	app_logger.log<LogLevel::Info>("Closing KApp...");
	app_logger.shutdown();
	return 0;
}
