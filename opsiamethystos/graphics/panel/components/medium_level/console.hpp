#pragma once

#include "opsiamethystos/drivers/font.hpp"
#include "opsiamethystos/drivers/font_manager.hpp"
#include "opsiamethystos/drivers/keyboard.hpp"
#include "opsiamethystos/drivers/mouse.hpp"
#include "opsiamethystos/graphics/panel/components/base_component.hpp"
#include "opsiamethystos/graphics/panel/components/identity.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"
#include "shared/core/color.hpp"

#include <cstddef>
#include <deque>
#include <optional>
#include <string>
#include <vector>

namespace Opsiamethystos::Graphics::Panel::Components::MediumLevel {
	// TODO(console, #38): Reflow only viewport rows to avoid a large one-time layout cost on long histories.
	// Extend per-line visual metadata as scrolling exposes uncached rows.
	// Logical lines are the source of truth; wrapped lines are byte ranges into them so
	// rendering can wrap without changing application text or splitting UTF-8 characters. The
	// supplied FontsManager and its selected FontId must outlive this main-thread-only component.
	class Console : public BaseComponent<ComponentType::CONSOLE> {
		public:

			static constexpr int         FONT_SIZE              = 20;
			static constexpr std::size_t DEFAULT_MAX_LINE_COUNT = 5000;

			struct Style {
					Drivers::Font::FontId font      = 0;
					int32_t               font_size = FONT_SIZE;
					// Empty uses the Raylib default spacing of one tenth of the font size.
					std::optional<float> letter_spacing;
					float                line_spacing = 0.0F;
					// A line without an explicit color captures this default when it is appended.
					KShared::Colors::Color color = KShared::Colors::Presets::Black;
			};

		private:

			struct VisualLine {
					const std::string* logical_line;
					// Half-open byte offsets into the logical line, always on UTF-8 boundaries.
					std::size_t            begin;
					std::size_t            end;
					KShared::Colors::Color color;
			};

			Math::Geometry::Rectangle          bounds_;
			const Drivers::Font::FontsManager &fonts_manager_;
			Drivers::Mouse::Source             mouse_;
			Drivers::Keyboard::Source          keyboard_;
			std::deque<std::string>            lines_;
			// Parallel to lines_; storing color per logical line keeps later style changes from recoloring history.
			std::deque<KShared::Colors::Color> line_colors_;
			Style                              style_;
			std::size_t                        max_line_count_ = DEFAULT_MAX_LINE_COUNT;
			// Each cached slice maps to one logical line and remains valid until text or width changes.
			mutable std::deque<VisualLine> visual_lines_;
			// Offset is measured in visual rows so wheel input matches wrapped text.
			mutable float scroll_offset_ = 0.0F;
			// New rows follow only while the viewport was already at its last visual row.
			mutable bool follow_end_ = true;
			bool         focused_    = false;
			// A dirty cache is rebuilt lazily so appending text does not reflow the full history each frame.
			mutable bool visual_layout_dirty_ = true;

			// Greedily takes the longest measured UTF-8 prefix that fits. A single oversized
			// character remains whole and is clipped by the viewport rather than split.
			[[nodiscard]] std::vector<VisualLine> wrap_line(const std::string            &text,
															const KShared::Colors::Color &color) const;
			// Builds a replacement cache locally so a failed measurement leaves the old cache intact.
			void                ensure_visual_layout() const;
			[[nodiscard]] float maximum_scroll_offset() const noexcept;
			void                clamp_scroll_offset() const noexcept;
			void                scroll_from_wheel(const Math::Geometry::Position &origin);
			void                update_focus(const Math::Geometry::Position &origin);
			void                scroll_from_keyboard();
			[[nodiscard]] float resolved_letter_spacing() const noexcept;
			void                validate_style(const Style &style) const;

		public:

			// Font ownership stays with the application; the Console keeps a non-owning manager reference.
			explicit Console(const Math::Geometry::Rectangle   &bounds,
							 const Drivers::Font::FontsManager &fonts_manager,
							 Style                              style,
							 std::size_t                        max_line_count = DEFAULT_MAX_LINE_COUNT,
							 Drivers::Mouse::Source             mouse          = Drivers::Mouse::raylib_source(),
							 Drivers::Keyboard::Source          keyboard       = Drivers::Keyboard::raylib_source());

			// Returns the fixed outer rectangle used for panel indexing and clipping.
			[[nodiscard]] Math::Geometry::Rectangle get_bounds() const noexcept {
				return bounds_;
			}

			// Returns the unchanged lines supplied by the application, not their visual fragments.
			[[nodiscard]] const std::deque<std::string> &get_lines() const noexcept {
				return lines_;
			}

			// Counts application-added logical lines, regardless of how many visual rows they occupy.
			[[nodiscard]] std::size_t line_count() const noexcept {
				return lines_.size();
			}

			// Returns a derived snapshot for inspection; changing it cannot alter logical text.
			[[nodiscard]] std::vector<std::string> get_visual_lines() const;
			// Returns one color for each visual row, including rows created by wrapping.
			[[nodiscard]] std::vector<KShared::Colors::Color> get_visual_line_colors() const;

			// Counts visual rows intersecting the viewport, including a partially visible last row.
			[[nodiscard]] std::size_t visible_line_count() const;

			// Reports the current top offset in visual rows, including fractional wheel movement.
			[[nodiscard]] float get_scroll_offset() const;

			[[nodiscard]] bool is_focused() const noexcept {
				return focused_;
			}

			[[nodiscard]] const Style &get_style() const noexcept {
				return style_;
			}

			// Validates the font before replacing style and reflows only when text metrics change.
			void set_style(Style style);

			// Removal counts logical lines and clamps n to the retained history size.
			void remove_front(std::size_t n);
			void remove_back(std::size_t n);
			void clear() noexcept;

			// A positive capacity keeps the newest logical lines and trims immediately when reduced.
			void set_max_line_count(std::size_t max_line_count);

			[[nodiscard]] std::size_t max_line_count() const noexcept {
				return max_line_count_;
			}

			// Rejects malformed UTF-8 so wrapping can preserve whole characters.
			// Adds one logical line and updates only its visual cache entry when layout is current.
			void append_line(std::string line);
			// The supplied color applies to every visual row derived from this logical line.
			void append_line(std::string line, KShared::Colors::Color color);

			// A width change invalidates wrapping; a height-only change affects visibility, not layout.
			bool set_slot(const Math::Geometry::Rectangle &slot) noexcept;

			// Draws only rows that intersect the fixed viewport and clips partial glyphs to its bounds.
			void draw() const;
			// Adds the owning panel's screen-space origin to the component's local bounds.
			void draw(const Math::Geometry::Position &origin) const;
			// Reads wheel input without drawing so the interaction logic stays testable without a Raylib window.
			void handle_input(const Math::Geometry::Position &origin);
			// Processes wheel input over the Console and draws it in the same frame, as Panel expects for interactive
			// components.
			void run(const Math::Geometry::Position &origin);
	};
} // namespace Opsiamethystos::Graphics::Panel::Components::MediumLevel
