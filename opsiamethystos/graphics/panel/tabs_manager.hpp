#pragma once

#include "opsiamethystos/graphics/panel/components/low_level/button.hpp"
#include "opsiamethystos/graphics/panel/panel.hpp"

#include <cstddef>
#include <expected>
#include <memory>
#include <string>
#include <vector>

namespace Opsiamethystos::Graphics::Panel {

	// Owns a set of panels and the private tab bar used to select the active one.
	// The tab bar is intentionally not exposed as a Panel: it has one responsibility
	// and must not become another user-configurable drawing surface.
	class TabsManager {
		private:

			using RectangleButton = Components::LowLevel::Button::RectangleButton;
			using ButtonStyles    = Components::LowLevel::Button::ButtonStyles;

			Panel                                               tabs_panel_;
			Math::Geometry::Rectangle                           tabs_bounds_;
			std::vector<std::unique_ptr<Panel>>                 panels_;
			std::vector<std::shared_ptr<Components::Component>> tab_buttons_;
			std::size_t                                         current_panel_index_ = 0;
			ButtonStyles                                        tab_style_;
			KShared::Colors::Color                              tab_label_color_;
			GreaterThanZeroValue<int>                           tab_font_size_;
			Math::Geometry::Thickness                           selected_tab_outline_thickness_;

			// A switch to a nonexistent panel is invalid by construction, so this
			// operation reports an error instead of returning bool and inviting callers
			// to continue after an invalid UI state.
			void switch_current_panel(std::size_t index);

			// The tab bar owns its layout policy. Every button receives the same share
			// of the reserved rectangle, so users configure the bar's rectangle once
			// rather than configuring individual tab buttons or an arbitrary layout.
			void rebuild_tabs_layout();

			// Each tab is a regular RectangleButton so its existing hover, pressed and
			// callback behavior is reused. The callback captures the panel index that
			// belongs to that button.
			// Interaction tests are deferred because RectangleButton reads mouse input
			// through Raylib's global functions; the mouse driver currently provides no
			// injectable source for this button path. Add those tests when input can be
			// supplied without opening a graphics window.
			void add_tab_button(std::string title, std::size_t index);

		public:

			// The first panel is active by invariant. The manager creates the private
			// tab panel from tabs_bounds; callers cannot add unrelated components or
			// replace its equal-width layout. The active outline follows the button's
			// layout bounds; only its stroke thickness is supplied separately.
			TabsManager(Panel                          &&first_panel,
						const Math::Geometry::Rectangle &tabs_bounds,
						std::string                      first_title,
						ButtonStyles                     tab_style,
						KShared::Colors::Color           tab_label_color,
						GreaterThanZeroValue<int>        tab_font_size,
						Math::Geometry::Thickness        selected_tab_outline_thickness);

			// Adding a panel also adds exactly one uniformly styled tab for it. Panels
			// remain owned after switching, so returning to a previous tab preserves its
			// state instead of reconstructing the panel.
			void add(Panel &&new_panel, std::string title);

			[[nodiscard]] std::size_t size() const noexcept;
			[[nodiscard]] std::size_t get_current_panel_index() const noexcept;

			// The active panel is exposed directly because this manager selects a panel;
			// it does not wrap or alter the Panel API.
			[[nodiscard]] Panel       &get_current_panel();
			[[nodiscard]] const Panel &get_current_panel() const;

			// Updates the private tab layout and the active panel layout in one call.
			// Inactive panels are not laid out until selected, so their geometry does
			// not consume frame work while hidden.
			[[nodiscard]] std::expected<LayoutReport, LayoutError> update();

			// Draws the private tab bar, outlines the active button using its current
			// layout bounds, and draws only the active panel. Selection stays separate
			// from the button's transient hover and pressed states.
			void draw() const;
	};

} // namespace Opsiamethystos::Graphics::Panel
