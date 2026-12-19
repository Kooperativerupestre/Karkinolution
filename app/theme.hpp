#pragma once

#include "opsiamethystos/graphics/panel/components/low_level/button.hpp"
#include "shared/core/color.hpp"

namespace KApp::Theme {

	namespace Colors = KShared::Colors;

	consteval Colors::Color rgba(float r, float g, float b, float a = 1.0F) {
		return Colors::Color{.r = Colors::Components::Red{r},
							 .g = Colors::Components::Green{g},
							 .b = Colors::Components::Blue{b},
							 .a = Colors::Components::Alpha{a}};
	}

	// Base surfaces
	inline constexpr auto window_background = rgba(0.071F, 0.082F, 0.110F); // #12151C
	inline constexpr auto surface           = rgba(0.110F, 0.129F, 0.169F); // #1C212B
	inline constexpr auto surface_recessed  = rgba(0.094F, 0.110F, 0.141F); // #181C24
	inline constexpr auto surface_hover     = rgba(0.157F, 0.188F, 0.251F); // #283040
	inline constexpr auto surface_pressed   = rgba(0.196F, 0.239F, 0.322F); // #323D52

	// Borders & chrome
	inline constexpr auto border    = rgba(0.180F, 0.212F, 0.275F); // #2E3646
	inline constexpr auto scrollbar = rgba(0.278F, 0.333F, 0.412F); // #475569

	// Typography
	inline constexpr auto text_primary = rgba(0.902F, 0.918F, 0.949F); // #E6EAF2
	inline constexpr auto text_muted   = rgba(0.580F, 0.639F, 0.722F); // #94A3B8

	// Table & selection
	inline constexpr auto table_header = rgba(0.118F, 0.161F, 0.231F); // #1E293B
	inline constexpr auto selection_bg = rgba(0.169F, 0.298F, 0.494F); // #2B4C7E

	// Semantic status
	inline constexpr auto status_connected    = rgba(0.290F, 0.871F, 0.502F); // #4ADE80
	inline constexpr auto status_disconnected = rgba(0.973F, 0.443F, 0.443F); // #F87171

	// World map
	inline constexpr auto map_background = rgba(0.102F, 0.125F, 0.173F); // #1A202C
	inline constexpr auto map_axes       = text_muted;

	// Soils
	inline constexpr auto soil_dirt    = rgba(0.420F, 0.267F, 0.137F); // #6B4423
	inline constexpr auto soil_sand    = rgba(0.722F, 0.608F, 0.416F); // #B89B6A
	inline constexpr auto soil_rock    = rgba(0.392F, 0.455F, 0.545F); // #64748B
	inline constexpr auto soil_water   = rgba(0.145F, 0.388F, 0.922F); // #2563EB
	inline constexpr auto soil_default = soil_rock;

	// Creatures
	inline constexpr auto creature_crab         = rgba(0.937F, 0.267F, 0.267F); // #EF4444
	inline constexpr auto creature_fish         = rgba(0.220F, 0.741F, 0.973F); // #38BDF8
	inline constexpr auto creature_crocodile    = rgba(0.204F, 0.827F, 0.600F); // #34D399
	inline constexpr auto creature_hippopotamus = rgba(0.984F, 0.573F, 0.235F); // #FB923C
	inline constexpr auto creature_default      = text_muted;

	inline Opsiamethystos::Graphics::Panel::Components::LowLevel::Button::ButtonStyles button_styles() {
		return {surface, surface_hover, surface_pressed};
	}

	inline Opsiamethystos::Graphics::Panel::Components::LowLevel::Button::ButtonStyles tab_styles() {
		return {surface, surface_hover, surface_pressed};
	}

} // namespace KApp::Theme
