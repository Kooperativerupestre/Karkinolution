#pragma once

#include "opsiamethystos/drivers/keyboard.hpp"
#include "opsiamethystos/drivers/mouse.hpp"
#include "opsiamethystos/graphics/panel/components/base_component.hpp"
#include "opsiamethystos/graphics/panel/components/identity.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"
#include "shared/core/color.hpp"
#include "shared/math/stats/compile_values.hpp"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace Opsiamethystos::Graphics::Panel::Components::MediumLevel {
	// Rows use zero-based indices; row -1 identifies the fixed column-header row.
	struct CellIndex {
			std::ptrdiff_t row                                          = -1;
			std::size_t    column                                       = 0;
			bool           operator==(const CellIndex &) const noexcept = default;
	};

	// Inclusive corners describe a rectangular selection that can cross from headers into data rows.
	struct CellRange {
			CellIndex top_left;
			CellIndex bottom_right;
			bool      operator==(const CellRange &) const noexcept = default;
	};

	// A read-only table whose application-owned rows match the header count and whose column widths and offsets share
	// one geometry schema; scroll offsets stay in bounds, and an active header resize is the only active mouse drag.
	class Table : public BaseComponent<ComponentType::TABLE> {
		private:

			static constexpr float DEFAULT_COLUMN_WIDTH = 180.0F;
			static constexpr float MIN_COLUMN_WIDTH     = 1.0F;
			// A narrow fixed grip keeps header dividers easy to grab without turning header cells into resize controls.
			static constexpr float HEADER_GRIP_RADIUS = 4.0F;

			Math::Geometry::Rectangle             bounds_;
			const Math::Geometry::Height          row_height_;
			const GreaterThanZeroValue<int>       font_size_;
			std::vector<std::string>              headers_;
			std::vector<float>                    column_widths_;
			std::vector<float>                    column_offsets_;
			std::vector<std::vector<std::string>> rows_;
			Drivers::Mouse::Source                mouse_;
			Drivers::Keyboard::Source             keyboard_;
			float                                 vertical_scroll_   = 0.0F;
			float                                 horizontal_scroll_ = 0.0F;
			// Keep a fixed drag origin so each frame computes width from the original pointer and section width.
			std::optional<std::size_t> resizing_column_;
			float                      resize_start_cursor_x_            = 0.0F;
			float                      resize_start_width_               = 0.0F;
			bool                       dragging_scrollbar_               = false;
			float                      scrollbar_drag_offset_            = 0.0F;
			bool                       dragging_horizontal_scrollbar_    = false;
			float                      horizontal_scrollbar_drag_offset_ = 0.0F;
			std::optional<CellIndex>   selection_anchor_;
			std::optional<CellIndex>   active_cell_;
			bool                       focused_            = false;
			bool                       dragging_selection_ = false;

			// Validate all rows before a replacement so malformed data cannot leave a partial table.
			void validate_rows(const std::vector<std::vector<std::string>> &rows) const;

			struct ScrollbarVisibility {
					bool horizontal = false;
					bool vertical   = false;
			};

			// Solve scrollbar visibility together because either bar reduces the other axis viewport.
			[[nodiscard]] ScrollbarVisibility scrollbar_visibility() const;
			// Compute the cell viewport after reserving space for both visible bars.
			[[nodiscard]] Math::Geometry::Rectangle content_viewport() const;
			// Clip text and selection paint to one cell so neither can obscure adjacent values.
			void draw_cell(const std::string               &text,
						   const Math::Geometry::Rectangle &cell_bounds,
						   const Math::Geometry::Rectangle &clip_bounds,
						   const Math::Geometry::Position  &origin,
						   const KShared::Colors::Color    &fill,
						   const KShared::Colors::Color    &text_color,
						   bool                             selected) const;
			// Keep wheel scrolling within the table and clamp it to the available rows.
			void scroll_from_wheel(const Math::Geometry::Position &origin);
			// Map Shift plus wheel movement to bounded horizontal scrolling inside the table.
			void horizontal_scroll_from_wheel(const Math::Geometry::Position &origin);
			// Map held mouse movement on the thumb to the bounded content offset.
			void update_scrollbar_drag(const Math::Geometry::Position &origin);
			// Keep horizontal thumb movement independent from row scrolling.
			void update_horizontal_scrollbar_drag(const Math::Geometry::Position &origin);
			// Start thumb dragging or page the viewport when the track is clicked.
			void handle_scrollbar_press(const Math::Geometry::Position &origin);
			// Start horizontal thumb dragging or page the viewport when its track is clicked.
			void handle_horizontal_scrollbar_press(const Math::Geometry::Position &origin);
			// Map a screen point to a visible header or data cell after applying origin and scroll.
			[[nodiscard]] std::optional<CellIndex> cell_at_cursor(const Math::Geometry::Position &cursor,
																  const Math::Geometry::Position &origin) const;
			// Return the closest visible section whose 8-pixel-wide right-edge grip contains the cursor, including the
			// last section; the returned section is the only one whose width an Interactive-style drag changes.
			[[nodiscard]] std::optional<std::size_t>
			column_divider_at_cursor(const Math::Geometry::Position &cursor,
									 const Math::Geometry::Position &origin) const;
			// Apply a resize from its starting width, preserve other section widths, and consume frames through
			// release.
			[[nodiscard]] bool update_column_resize_drag();
			// Keep the drag anchor fixed while updating the other corner of the selected rectangle.
			void update_selection_drag(const Math::Geometry::Position &origin);
			// Move the active cell, collapsing without Shift and extending the rectangle with Shift.
			void handle_keyboard();
			// Copy the selected rectangle as TSV so a spreadsheet paste preserves its row and column shape.
			void copy_selection_to_clipboard() const;
			// Reveal the active data row after keyboard navigation without scrolling the header.
			void keep_active_cell_visible();
			// Reveal the active column after keyboard navigation without changing its selection.
			void keep_active_column_visible();
			// Normalize the anchor and active cell into inclusive drawing and clipboard bounds.
			[[nodiscard]] std::optional<CellRange> selected_range() const;
			// Apply one consistent selection state to cells in both header and body.
			[[nodiscard]] bool is_selected(CellIndex cell) const;
			// Compute the largest valid vertical offset after both scrollbar reservations are known.
			[[nodiscard]] float maximum_scroll() const;
			// Compute the largest valid horizontal offset after both scrollbar reservations are known.
			[[nodiscard]] float maximum_horizontal_scroll() const;
			// Reuse the validated width sum so frame-time layout stays linear in column count.
			[[nodiscard]] float total_column_width() const noexcept;
			// Keep the narrow bar proportional to the column count so even compact tables retain cell space.
			[[nodiscard]] float scrollbar_width() const;
			// Keep the horizontal bar narrow enough to preserve the row viewport on compact tables.
			[[nodiscard]] float scrollbar_height() const;
			// Place the track beside the scrollable body, below the fixed header.
			[[nodiscard]] Math::Geometry::Rectangle scrollbar_track() const;
			// Represent the visible fraction of the rows while keeping a usable drag target.
			[[nodiscard]] Math::Geometry::Rectangle scrollbar_thumb() const;
			// Place the horizontal track below the body and before the vertical bar.
			[[nodiscard]] Math::Geometry::Rectangle horizontal_scrollbar_track() const;
			// Represent the visible fraction of columns while keeping a usable drag target.
			[[nodiscard]] Math::Geometry::Rectangle horizontal_scrollbar_thumb() const;

		public:

			const KShared::Colors::Color header_color;
			const KShared::Colors::Color cell_color;
			const KShared::Colors::Color border_color;
			const KShared::Colors::Color text_color;
			const KShared::Colors::Color scrollbar_color;
			const KShared::Colors::Color selection_color;

			// Construction fixes the column schema and optional widths so every row has stable cell geometry.
			// Pass one positive width per column, or omit widths to use the 180-pixel default.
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
				  Drivers::Mouse::Source                mouse           = Drivers::Mouse::raylib_source(),
				  const KShared::Colors::Color         &selection_color = KShared::Colors::Presets::Blue,
				  Drivers::Keyboard::Source             keyboard        = Drivers::Keyboard::raylib_source(),
				  std::vector<Math::Geometry::Width>    column_widths   = {});

			// The table's stable outer rectangle is used by the panel's spatial index.
			[[nodiscard]] Math::Geometry::Rectangle get_bounds() const noexcept;
			// Replace application data atomically and clamp selection coordinates to remaining rows.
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
			// Return horizontal scrollbar geometry only while the configured columns overflow.
			[[nodiscard]] std::optional<Math::Geometry::Rectangle> get_horizontal_scrollbar_track_bounds() const;
			// Return the proportional horizontal thumb only while columns overflow.
			[[nodiscard]] std::optional<Math::Geometry::Rectangle> get_horizontal_scrollbar_thumb_bounds() const;
			// Expose the horizontal pixel offset so callers can coordinate view state and tests can verify clamping.
			[[nodiscard]] float get_horizontal_scroll() const noexcept;
			// Change one column width; reject invalid indices, sub-pixel or non-finite widths, and sums outside float
			// range without changing geometry. Accepted changes rebuild later offsets and clamp scroll and active-cell
			// state. Header dragging follows Qt's Interactive section behavior: only the section left of the grip
			// changes.
			bool set_column_width(std::size_t column, Math::Geometry::Width width) noexcept;
			// The normalized inclusive range includes column titles, whose row index is -1.
			[[nodiscard]] std::optional<CellRange> get_selection() const;
			// The active cell drives arrow-key movement; moving it never edits or copies table data.
			[[nodiscard]] std::optional<CellIndex> get_active_cell() const;
			// Resize the table while preserving valid scroll and active-cell visibility.
			bool set_slot(const Math::Geometry::Rectangle &slot) noexcept;
			// Dispatch input with an active resize consuming each frame through release before other gestures run.
			void handle_input(const Math::Geometry::Position &origin);
			// The no-origin overload gives standalone callers the same rendering path as Panel.
			void draw() const;
			// The panel origin is applied only while drawing so indexed geometry remains local.
			void draw(const Math::Geometry::Position &origin) const;
			// Panel dispatch calls run() so input and rendering happen in the same frame.
			void run(const Math::Geometry::Position &origin);
	};
} // namespace Opsiamethystos::Graphics::Panel::Components::MediumLevel
