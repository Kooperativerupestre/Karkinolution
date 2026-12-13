#pragma once

#include "opsiamethystos/drivers/font.hpp"
#include "opsiamethystos/drivers/keyboard.hpp"
#include "opsiamethystos/drivers/mouse.hpp"
#include "opsiamethystos/graphics/panel/components/base_component.hpp"
#include "opsiamethystos/graphics/panel/components/identity.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/rectangle.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"
#include "shared/core/color.hpp"

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace Opsiamethystos::Graphics::Panel::Components::LowLevel {
	// A fixed-size text list with exactly one selected row. The list is always visible;
	// scrolling and dropdown behavior belong to higher-level components that compose it.
	// Labels are kept as text because the component must remain independent of application
	// domains. Empty labels are valid but should normally be replaced by explicit text.
	// The optional background color is presentation-only: nullopt leaves the list background
	// transparent while preserving the component's bounds, clipping and interaction.
	class ListBox : public Components::BaseComponent<Components::ComponentType::LIST_BOX> {
		private:

			Rectangle                             background_;
			std::optional<KShared::Colors::Color> background_color_;
			std::vector<std::string>              labels_;
			std::size_t                           selected_index_;
			std::size_t                           highlighted_index_;
			GreaterThanZeroValue<float>           row_height_;
			GreaterThanZeroValue<int>             font_size_;
			float                                 vertical_scroll_                  = 0.0F;
			float                                 horizontal_scroll_                = 0.0F;
			bool                                  dragging_scrollbar_               = false;
			bool                                  dragging_horizontal_scrollbar_    = false;
			float                                 scrollbar_drag_offset_            = 0.0F;
			float                                 horizontal_scrollbar_drag_offset_ = 0.0F;
			Drivers::Keyboard::Source             keyboard_;
			Drivers::Mouse::Source                mouse_;
			bool                                  focused_ = false;
			std::function<Drivers::Font::TextMeasurement(std::string_view, int32_t)> measure_;
			KShared::Colors::Color                                                   text_color_;
			KShared::Colors::Color                                                   selected_color_;
			KShared::Colors::Color                                                   highlight_color_;
			KShared::Colors::Color                                                   scrollbar_color_;

			[[nodiscard]] Math::Geometry::Rectangle screen_bounds(const Math::Geometry::Position &origin) const;

			void select_row_at_cursor(const Math::Geometry::Position &origin);

			void handle_keyboard();

			void keep_highlighted_row_visible();

			[[nodiscard]] bool has_horizontal_scroll() const;

			[[nodiscard]] bool has_vertical_scroll() const;

			[[nodiscard]] std::pair<bool, bool> scrollbar_state() const;

			[[nodiscard]] Math::Geometry::Rectangle horizontal_scrollbar_track() const;

			[[nodiscard]] Math::Geometry::Rectangle horizontal_scrollbar_thumb() const;

			void update_horizontal_scrollbar_drag(const Math::Geometry::Position &origin);

			void handle_horizontal_scrollbar_press(const Math::Geometry::Position &origin);

			[[nodiscard]] float maximum_scroll() const;

			[[nodiscard]] float maximum_horizontal_scroll() const;

			void scroll_from_wheel(const Math::Geometry::Position &origin);

			[[nodiscard]] Math::Geometry::Rectangle content_viewport() const;

			[[nodiscard]] Math::Geometry::Rectangle scrollbar_track() const;

			[[nodiscard]] Math::Geometry::Rectangle scrollbar_thumb() const;

			void update_scrollbar_drag(const Math::Geometry::Position &origin);

			void handle_scrollbar_press(const Math::Geometry::Position &origin);

		public:

			ListBox(const Math::Geometry::Rectangle                                         &bounds,
					std::vector<std::string>                                                 labels,
					std::size_t                                                              initial_selection,
					GreaterThanZeroValue<float>                                              row_height,
					GreaterThanZeroValue<int>                                                font_size,
					std::optional<KShared::Colors::Color>                                    background_color,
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

			// Returns the fill color, or nullopt when the list leaves its background transparent.
			[[nodiscard]] const std::optional<KShared::Colors::Color> &get_background_color() const noexcept {
				return background_color_;
			}

			[[nodiscard]] const std::string &get_selected() const noexcept {
				return labels_[selected_index_];
			}

			[[nodiscard]] std::size_t get_selected_index() const noexcept {
				return selected_index_;
			}

			[[nodiscard]] std::size_t get_highlighted_index() const noexcept {
				return highlighted_index_;
			}

			[[nodiscard]] bool is_focused() const noexcept {
				return focused_;
			}

			[[nodiscard]] float get_vertical_scroll() const noexcept {
				return vertical_scroll_;
			}

			[[nodiscard]] float get_horizontal_scroll() const noexcept {
				return horizontal_scroll_;
			}

			[[nodiscard]] std::optional<Math::Geometry::Rectangle> get_scrollbar_track_bounds() const;

			[[nodiscard]] std::optional<Math::Geometry::Rectangle> get_scrollbar_thumb_bounds() const;

			[[nodiscard]] std::optional<Math::Geometry::Rectangle> get_horizontal_scrollbar_track_bounds() const;

			[[nodiscard]] std::optional<Math::Geometry::Rectangle> get_horizontal_scrollbar_thumb_bounds() const;

			[[nodiscard]] const std::vector<std::string> &get_labels() const noexcept {
				return labels_;
			}

			[[nodiscard]] const KShared::Colors::Color &get_highlight_color() const noexcept {
				return highlight_color_;
			}

			// The list keeps its fixed form when a panel assigns a new layout slot.
			bool set_slot(const Math::Geometry::Rectangle &slot) {
				return background_.set_slot(slot);
			}

			void handle_input(const Math::Geometry::Position &origin);
			void draw(const Math::Geometry::Position &origin) const;
			void run(const Math::Geometry::Position &origin);
	};
} // namespace Opsiamethystos::Graphics::Panel::Components::LowLevel
