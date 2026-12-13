#pragma once

#include "opsiamethystos/drivers/font.hpp"
#include "opsiamethystos/drivers/keyboard.hpp"
#include "opsiamethystos/drivers/mouse.hpp"
#include "opsiamethystos/graphics/panel/components/base_component.hpp"
#include "opsiamethystos/graphics/panel/components/identity.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/list_box.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/rectangle.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"
#include "shared/core/color.hpp"

#include <cstddef>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace Opsiamethystos::Graphics::Panel::Components::LowLevel {
	// A fixed-footprint dropdown composed of a selected field and a ListBox.
	// Opening only changes presentation and input routing: the panel always reserves
	// the complete expanded footprint, so the list never overlaps another component.
	class DropBox : public Components::BaseComponent<Components::ComponentType::DROP_BOX> {
		private:

			Rectangle                   background_;
			Drivers::Mouse::Source      mouse_;
			GreaterThanZeroValue<float> row_height_;
			GreaterThanZeroValue<int>   font_size_;
			KShared::Colors::Color      background_color_;
			KShared::Colors::Color      text_color_;
			ListBox                     list_box_;
			bool                        open_ = false;

			[[nodiscard]] static Math::Geometry::Rectangle validate_bounds(const Math::Geometry::Rectangle &bounds,
																		   GreaterThanZeroValue<float>      row_height);

			[[nodiscard]] static Math::Geometry::Rectangle list_bounds(const Math::Geometry::Rectangle &bounds,
																	   GreaterThanZeroValue<float>      row_height);

			[[nodiscard]] Math::Geometry::Rectangle field_bounds() const;

			[[nodiscard]] Math::Geometry::Rectangle screen_field_bounds(const Math::Geometry::Position &origin) const;

		public:

			DropBox(const Math::Geometry::Rectangle                                         &bounds,
					std::vector<std::string>                                                 labels,
					std::size_t                                                              initial_selection,
					GreaterThanZeroValue<float>                                              row_height,
					GreaterThanZeroValue<int>                                                font_size,
					const KShared::Colors::Color                                            &background_color,
					const KShared::Colors::Color                                            &text_color,
					const KShared::Colors::Color                                            &selected_color,
					const KShared::Colors::Color                                            &highlight_color,
					const KShared::Colors::Color                                            &scrollbar_color,
					Drivers::Mouse::Source                                                   mouse,
					Drivers::Keyboard::Source                                                keyboard,
					std::function<Drivers::Font::TextMeasurement(std::string_view, int32_t)> measure =
						Drivers::Font::measure_text);

			[[nodiscard]] Math::Geometry::Rectangle get_bounds() const {
				return background_.get_bounds();
			}

			[[nodiscard]] const std::string &get_selected() const noexcept {
				return list_box_.get_selected();
			}

			[[nodiscard]] std::size_t get_selected_index() const noexcept {
				return list_box_.get_selected_index();
			}

			[[nodiscard]] bool is_open() const noexcept {
				return open_;
			}

			[[nodiscard]] Math::Geometry::Rectangle get_field_bounds() const {
				return field_bounds();
			}

			[[nodiscard]] Math::Geometry::Rectangle get_list_bounds() const {
				return list_box_.get_bounds();
			}

			// Moves out the selected label, closes the list and preserves the selection.
			// The next opening therefore still displays the value that was extracted.
			[[nodiscard]] std::string extract_input();

			// The expanded footprint remains fixed; only its position and dimensions change.
			bool set_slot(const Math::Geometry::Rectangle &slot);

			void handle_input(const Math::Geometry::Position &origin);
			void draw(const Math::Geometry::Position &origin) const;
			void run(const Math::Geometry::Position &origin);
	};
} // namespace Opsiamethystos::Graphics::Panel::Components::LowLevel
