#pragma once

#include "opsiamethystos/drivers/font.hpp"
#include "opsiamethystos/graphics/panel/components/base_component.hpp"
#include "opsiamethystos/graphics/panel/components/identity.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"

#include <cstddef>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace Opsiamethystos::Graphics::Panel::Components::MediumLevel {
	// Logical lines are the source of truth; wrapped lines are byte ranges into them so
	// rendering can wrap without changing application text or splitting UTF-8 characters.
	// Console is main-thread-only because drawing uses Raylib.
	class Console : public BaseComponent<ComponentType::CONSOLE> {
		public:

			// Widths must match drawing metrics; tests can inject deterministic measurements without a window.
			using TextMeasure = std::function<Drivers::Font::TextMeasurement(std::string_view, int32_t)>;

		private:

			struct VisualLine {
					std::size_t logical_line;
					// Half-open byte offsets into lines_[logical_line], always on UTF-8 boundaries.
					std::size_t begin;
					std::size_t end;
			};

			Math::Geometry::Rectangle bounds_;
			std::vector<std::string>  lines_;
			TextMeasure               measure_;
			// Each cached slice maps to one logical line and remains valid until text or width changes.
			mutable std::vector<VisualLine> visual_lines_;
			// A dirty cache is rebuilt lazily so appending text does not reflow the full history each frame.
			mutable bool visual_layout_dirty_ = true;

			// Greedily takes the longest measured UTF-8 prefix that fits. A single oversized
			// character remains whole and is clipped by the viewport rather than split.
			[[nodiscard]] std::vector<VisualLine> wrap_line(std::size_t logical_line, const std::string &text) const;
			// Builds a replacement cache locally so a failed measurement leaves the old cache intact.
			void ensure_visual_layout() const;

		public:

			static constexpr int FONT_SIZE = 20;

			// Uses the standard font measurement by default; rejects an empty provider.
			explicit Console(const Math::Geometry::Rectangle &bounds,
							 TextMeasure                      measure = Drivers::Font::measure_text);

			// Returns the fixed outer rectangle used for panel indexing and clipping.
			[[nodiscard]] Math::Geometry::Rectangle get_bounds() const noexcept {
				return bounds_;
			}

			// Returns the unchanged lines supplied by the application, not their visual fragments.
			[[nodiscard]] const std::vector<std::string> &get_lines() const noexcept {
				return lines_;
			}

			// Counts application-added logical lines, regardless of how many visual rows they occupy.
			[[nodiscard]] std::size_t line_count() const noexcept {
				return lines_.size();
			}

			// Returns a derived snapshot for inspection; changing it cannot alter logical text.
			[[nodiscard]] std::vector<std::string> get_visual_lines() const;

			// Counts visual rows intersecting the viewport, including a partially visible last row.
			[[nodiscard]] std::size_t visible_line_count() const;

			// Rejects malformed UTF-8 so wrapping can preserve whole characters.
			// Adds one logical line and updates only its visual cache entry when layout is current.
			void append_line(std::string line);

			// A width change invalidates wrapping; a height-only change affects visibility, not layout.
			bool set_slot(const Math::Geometry::Rectangle &slot) noexcept;

			// Draws only rows that intersect the fixed viewport and clips partial glyphs to its bounds.
			void draw() const;
			// Adds the owning panel's screen-space origin to the component's local bounds.
			void draw(const Math::Geometry::Position &origin) const;
	};
} // namespace Opsiamethystos::Graphics::Panel::Components::MediumLevel
