#pragma once

#include "opsiamethystos/drivers/mouse.hpp"
#include "opsiamethystos/graphics/panel/components/base_component.hpp"
#include "opsiamethystos/graphics/panel/components/identity.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"
#include "shared/core/color.hpp"
#include "shared/math/stats/compile_values.hpp"

#include <optional>
#include <string>
#include <vector>

namespace Opsiamethystos::Graphics::Panel::Components::MediumLevel {
	// A read-only table whose data is supplied and updated by its owning application.
	class Table : public BaseComponent<ComponentType::TABLE> {
		private:

			Math::Geometry::Rectangle             bounds_;
			const Math::Geometry::Height          row_height_;
			const GreaterThanZeroValue<int>       font_size_;
			std::vector<std::string>              headers_;
			std::vector<std::vector<std::string>> rows_;
			Drivers::Mouse::Source                mouse_;
			float                                 vertical_scroll_       = 0.0F;
			bool                                  dragging_scrollbar_    = false;
			float                                 scrollbar_drag_offset_ = 0.0F;

			// Validate all rows before a replacement so malformed data cannot leave a partial table.
			void validate_rows(const std::vector<std::vector<std::string>> &rows) const;
			// Compute the viewport after reserving space for the vertical bar when needed.
			[[nodiscard]] Math::Geometry::Rectangle content_viewport() const;
			// Draw one clipped cell so long values cannot paint over a neighbouring column.
			void draw_cell(const std::string               &text,
						   const Math::Geometry::Rectangle &cell_bounds,
						   const Math::Geometry::Rectangle &clip_bounds,
						   const Math::Geometry::Position  &origin,
						   const KShared::Colors::Color    &fill,
						   const KShared::Colors::Color    &text_color) const;
			// Keep wheel scrolling within the table and clamp it to the available rows.
			void scroll_from_wheel(const Math::Geometry::Position &origin);
			// Map held mouse movement on the thumb to the bounded content offset.
			void update_scrollbar_drag(const Math::Geometry::Position &origin);
			// Start thumb dragging or page the viewport when the track is clicked.
			void handle_scrollbar_press(const Math::Geometry::Position &origin);
			// Compute the largest valid offset independently of viewport width to avoid a scrollbar-layout cycle.
			[[nodiscard]] float maximum_scroll() const;
			// Keep the narrow bar proportional to the column count so even compact tables retain cell space.
			[[nodiscard]] float scrollbar_width() const;
			// Place the track beside the scrollable body, below the fixed header.
			[[nodiscard]] Math::Geometry::Rectangle scrollbar_track() const;
			// Represent the visible fraction of the rows while keeping a usable drag target.
			[[nodiscard]] Math::Geometry::Rectangle scrollbar_thumb() const;

		public:

			const KShared::Colors::Color header_color;
			const KShared::Colors::Color cell_color;
			const KShared::Colors::Color border_color;
			const KShared::Colors::Color text_color;
			const KShared::Colors::Color scrollbar_color;

			// Construction requires the column schema up front so every row has a stable cell count.
			Table(const Math::Geometry::Rectangle      &bounds,
				  std::vector<std::string>              headers,
				  std::vector<std::vector<std::string>> rows,
				  Math::Geometry::Height                row_height      = Math::Geometry::Height{36},
				  GreaterThanZeroValue<int>             font_size       = GreaterThanZeroValue<int>{20},
				  const KShared::Colors::Color         &header_color    = KShared::Colors::Presets::Navy,
				  const KShared::Colors::Color         &cell_color      = KShared::Colors::Presets::White,
				  const KShared::Colors::Color         &border_color    = KShared::Colors::Presets::Gray,
				  const KShared::Colors::Color         &text_color      = KShared::Colors::Presets::Black,
				  const KShared::Colors::Color         &scrollbar_color = KShared::Colors::Presets::DarkGray,
				  Drivers::Mouse::Source                mouse           = Drivers::Mouse::raylib_source());

			// The table's stable outer rectangle is used by the panel's spatial index.
			[[nodiscard]] Math::Geometry::Rectangle get_bounds() const noexcept;
			// Replacing data from the application keeps end-user cells read-only.
			void set_rows(std::vector<std::vector<std::string>> rows);
			// Read access lets the application inspect the current view data without bypassing validation.
			[[nodiscard]] const std::vector<std::string> &headers() const noexcept;
			// Read access lets clipboard and view integrations use exactly the displayed values.
			[[nodiscard]] const std::vector<std::vector<std::string>> &rows() const noexcept;
			// Expose the pixel offset so callers can coordinate view state and tests can verify clamping.
			[[nodiscard]] float get_vertical_scroll() const noexcept;
			// Return scrollbar geometry only when rows exceed the visible body area.
			[[nodiscard]] std::optional<Math::Geometry::Rectangle> get_scrollbar_track_bounds() const;
			// Return the proportional thumb only while vertical content overflows.
			[[nodiscard]] std::optional<Math::Geometry::Rectangle> get_scrollbar_thumb_bounds() const;
			// Tables resize with their panel slot while retaining fixed row height and schema.
			bool set_slot(const Math::Geometry::Rectangle &slot) noexcept;
			// Process wheel/track input separately for deterministic headless interaction tests.
			void handle_input(const Math::Geometry::Position &origin);
			// The no-origin overload gives standalone callers the same rendering path as Panel.
			void draw() const;
			// The panel origin is applied only while drawing so indexed geometry remains local.
			void draw(const Math::Geometry::Position &origin) const;
			// Panel dispatch calls run() so input and rendering happen in the same frame.
			void run(const Math::Geometry::Position &origin);
	};
} // namespace Opsiamethystos::Graphics::Panel::Components::MediumLevel
