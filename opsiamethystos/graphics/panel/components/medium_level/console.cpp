#include "opsiamethystos/graphics/panel/components/medium_level/console.hpp"

#include "opsiamethystos/graphics/panel/components/utf8.hpp"
#include "opsiamethystos/graphics/renderer/renderer.hpp"
#include "shared/core/color.hpp"

#include <cmath>
#include <stdexcept>
#include <utility>

namespace Opsiamethystos::Graphics::Panel::Components::MediumLevel {
	Console::Console(const Math::Geometry::Rectangle &bounds, TextMeasure measure)
		: bounds_(bounds)
		, measure_(std::move(measure)) {
		if (!measure_) {
			throw std::invalid_argument("Console needs a text measure function");
		}
	}

	std::vector<Console::VisualLine> Console::wrap_line(const std::size_t logical_line, const std::string &text) const {
		if (text.empty()) {
			// Preserve blank logical lines as rows instead of making them disappear from the view.
			return {{logical_line, 0, 0}};
		}

		std::vector<VisualLine> wrapped;
		std::size_t             begin = 0;
		while (begin < text.size()) {
			std::size_t fitting_end   = begin;
			std::size_t candidate_end = Utf8::next_boundary(text, begin);

			while (true) {
				const auto  candidate      = std::string_view{text}.substr(begin, candidate_end - begin);
				const float measured_width = measure_(candidate, FONT_SIZE).width;
				if (!std::isfinite(measured_width) || measured_width < 0.0F) {
					throw std::invalid_argument("Console text measure must return a finite non-negative width");
				}
				if (measured_width > bounds_.width.value()) {
					break;
				}

				fitting_end = candidate_end;
				if (candidate_end == text.size()) {
					break;
				}
				candidate_end = Utf8::next_boundary(text, candidate_end);
			}

			if (fitting_end == begin) {
				// Progress by one complete code point even when it cannot fit by itself.
				fitting_end = Utf8::next_boundary(text, begin);
			}
			wrapped.push_back({logical_line, begin, fitting_end});
			begin = fitting_end;
		}
		return wrapped;
	}

	void Console::ensure_visual_layout() const {
		if (!visual_layout_dirty_) {
			return;
		}

		// Keep the published cache untouched until every line has measured successfully.
		std::vector<VisualLine> rebuilt;
		for (std::size_t logical_line = 0; logical_line < lines_.size(); ++logical_line) {
			auto wrapped = wrap_line(logical_line, lines_[logical_line]);
			rebuilt.insert(rebuilt.end(), wrapped.begin(), wrapped.end());
		}

		visual_lines_.swap(rebuilt);
		visual_layout_dirty_ = false;
	}

	std::vector<std::string> Console::get_visual_lines() const {
		ensure_visual_layout();
		std::vector<std::string> result;
		result.reserve(visual_lines_.size());
		for (const auto &visual_line : visual_lines_) {
			result.emplace_back(
				std::string_view{lines_[visual_line.logical_line]}.substr(visual_line.begin,
																		  visual_line.end - visual_line.begin));
		}
		return result;
	}

	void Console::append_line(std::string line) {
		if (!Utf8::is_valid(line)) {
			throw std::invalid_argument("Console lines must be well-formed UTF-8");
		}

		if (visual_layout_dirty_) {
			lines_.push_back(std::move(line));
			return;
		}

		// When the cache is valid, prepare just this line and reserve both vectors first;
		// that keeps logical lines and their visual slices in sync if allocation fails.
		auto wrapped = wrap_line(lines_.size(), line);
		lines_.reserve(lines_.size() + 1);
		visual_lines_.reserve(visual_lines_.size() + wrapped.size());
		lines_.push_back(std::move(line));
		visual_lines_.insert(visual_lines_.end(), wrapped.begin(), wrapped.end());
	}

	std::size_t Console::visible_line_count() const {
		ensure_visual_layout();
		if (visual_lines_.empty()) {
			return 0;
		}

		// Count a partially visible final row; the scissor clips its glyph to the box.
		const double visible_rows = std::ceil(bounds_.height.value() / static_cast<double>(FONT_SIZE));
		if (visible_rows >= static_cast<double>(visual_lines_.size())) {
			return visual_lines_.size();
		}
		return static_cast<std::size_t>(visible_rows);
	}

	bool Console::set_slot(const Math::Geometry::Rectangle &slot) noexcept {
		const bool width_changed = bounds_.width.value() != slot.width.value();
		bounds_                  = slot;
		if (width_changed) {
			visual_layout_dirty_ = true;
		}
		return true;
	}

	void Console::draw() const {
		draw({0, 0});
	}

	void Console::draw(const Math::Geometry::Position &origin) const {
		const Math::Geometry::Rectangle   clip_bounds{bounds_.position + origin, bounds_.width, bounds_.height};
		const Graphics::Renderer::Scissor scissor{clip_bounds};
		float                             y             = clip_bounds.top().value;
		const auto                        visible_lines = visible_line_count();
		for (std::size_t index = 0; index < visible_lines; ++index) {
			const auto       &visual_line = visual_lines_[index];
			const std::string line{
				std::string_view{lines_[visual_line.logical_line]}.substr(visual_line.begin,
																		  visual_line.end - visual_line.begin)};
			Renderer::draw_simple_text(line,
									   {clip_bounds.left().value, y},
									   KShared::Math::LV::CT::GreaterThanZeroValue<int>{FONT_SIZE},
									   KShared::Colors::Presets::Black);
			y += static_cast<float>(FONT_SIZE);
		}
	}
} // namespace Opsiamethystos::Graphics::Panel::Components::MediumLevel
