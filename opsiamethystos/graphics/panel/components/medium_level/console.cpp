#include "opsiamethystos/graphics/panel/components/medium_level/console.hpp"

#include "opsiamethystos/graphics/panel/components/utf8.hpp"
#include "opsiamethystos/graphics/renderer/renderer.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace Opsiamethystos::Graphics::Panel::Components::MediumLevel {
	Console::Console(const Math::Geometry::Rectangle   &bounds,
					 const Drivers::Font::FontsManager &fonts_manager,
					 Style                              style,
					 const std::size_t                  max_line_count,
					 Drivers::Mouse::Source             mouse,
					 Drivers::Keyboard::Source          keyboard)
		: bounds_(bounds)
		, fonts_manager_(fonts_manager)
		, mouse_(std::move(mouse))
		, keyboard_(std::move(keyboard))
		, style_(std::move(style))
		, max_line_count_(max_line_count) {
		if (max_line_count_ == 0) {
			throw std::invalid_argument("Console maximum line count must be positive");
		}
		if (!mouse_.cursor_position || !mouse_.was_pressed || !mouse_.wheel_move) {
			throw std::invalid_argument("Console needs Mouse::Source::cursor_position, was_pressed and wheel_move");
		}
		if (!keyboard_.key_pressed) {
			throw std::invalid_argument("Console needs Keyboard::Source::key_pressed");
		}
		validate_style(style_);
	}

	float Console::resolved_letter_spacing() const noexcept {
		return style_.letter_spacing.value_or(static_cast<float>(style_.font_size) / 10.0F);
	}

	void Console::validate_style(const Style &style) const {
		if (!fonts_manager_.contains(style.font)) {
			throw std::invalid_argument("Console style needs a loaded font id");
		}
		if (style.font_size <= 0) {
			throw std::invalid_argument("Console font size must be positive");
		}
		if (style.letter_spacing && !std::isfinite(*style.letter_spacing)) {
			throw std::invalid_argument("Console letter spacing must be finite");
		}
		if (!std::isfinite(style.line_spacing)
			|| static_cast<double>(style.font_size) + static_cast<double>(style.line_spacing) <= 0.0) {
			throw std::invalid_argument("Console line spacing must leave a positive line advance");
		}
	}

	void Console::set_style(Style style) {
		validate_style(style);
		const bool text_metrics_changed = style.font != style_.font || style.font_size != style_.font_size
			|| style.letter_spacing != style_.letter_spacing;
		style_ = std::move(style);
		if (text_metrics_changed) {
			visual_layout_dirty_ = true;
		}
	}

	std::vector<Console::VisualLine> Console::wrap_line(const std::string            &text,
														const KShared::Colors::Color &color) const {
		if (text.empty()) {
			// Preserve blank logical lines as rows instead of making them disappear from the view.
			return {{&text, 0, 0, color}};
		}

		std::vector<VisualLine> wrapped;
		std::size_t             begin = 0;
		while (begin < text.size()) {
			std::size_t fitting_end   = begin;
			std::size_t candidate_end = Utf8::next_boundary(text, begin);

			while (true) {
				const auto  candidate = std::string_view{text}.substr(begin, candidate_end - begin);
				const float measured_width =
					fonts_manager_.measure(style_.font, candidate, style_.font_size, resolved_letter_spacing()).width;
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
			wrapped.push_back({&text, begin, fitting_end, color});
			begin = fitting_end;
		}
		return wrapped;
	}

	void Console::ensure_visual_layout() const {
		if (!visual_layout_dirty_) {
			return;
		}

		// Keep the published cache untouched until every line has measured successfully.
		std::deque<VisualLine> rebuilt;
		for (std::size_t index = 0; index < lines_.size(); ++index) {
			auto wrapped = wrap_line(lines_[index], line_colors_[index]);
			rebuilt.insert(rebuilt.end(), wrapped.begin(), wrapped.end());
		}

		visual_lines_.swap(rebuilt);
		visual_layout_dirty_ = false;
		if (follow_end_) {
			scroll_offset_ = maximum_scroll_offset();
		} else {
			clamp_scroll_offset();
			follow_end_ = scroll_offset_ >= maximum_scroll_offset();
		}
	}

	std::vector<std::string> Console::get_visual_lines() const {
		ensure_visual_layout();
		std::vector<std::string> result;
		result.reserve(visual_lines_.size());
		for (const auto &visual_line : visual_lines_) {
			result.emplace_back(
				std::string_view{*visual_line.logical_line}.substr(visual_line.begin,
																   visual_line.end - visual_line.begin));
		}
		return result;
	}

	std::vector<KShared::Colors::Color> Console::get_visual_line_colors() const {
		ensure_visual_layout();
		std::vector<KShared::Colors::Color> result;
		result.reserve(visual_lines_.size());
		for (const auto &visual_line : visual_lines_) {
			result.push_back(visual_line.color);
		}
		return result;
	}

	void Console::append_line(std::string line) {
		append_line(std::move(line), style_.color);
	}

	void Console::append_line(std::string line, KShared::Colors::Color color) {
		if (!Utf8::is_valid(line)) {
			throw std::invalid_argument("Console lines must be well-formed UTF-8");
		}

		const bool was_following_end = follow_end_;
		lines_.push_back(std::move(line));
		try {
			line_colors_.push_back(color);
		} catch (...) {
			lines_.pop_back();
			throw;
		}
		if (!visual_layout_dirty_) {
			const auto* appended_line = &lines_.back();
			try {
				auto wrapped = wrap_line(*appended_line, line_colors_.back());
				visual_lines_.insert(visual_lines_.end(), wrapped.begin(), wrapped.end());
			} catch (...) {
				while (!visual_lines_.empty() && visual_lines_.back().logical_line == appended_line) {
					visual_lines_.pop_back();
				}
				line_colors_.pop_back();
				lines_.pop_back();
				throw;
			}
		}
		if (lines_.size() > max_line_count_) {
			remove_front(lines_.size() - max_line_count_);
		}
		if (was_following_end && !visual_layout_dirty_) {
			scroll_offset_ = maximum_scroll_offset();
		}
	}

	void Console::remove_front(std::size_t n) {
		n = std::min(n, lines_.size());
		if (n == 0) {
			return;
		}
		ensure_visual_layout();
		std::size_t removed_visual_lines = 0;
		for (std::size_t removed = 0; removed < n; ++removed) {
			const auto* logical_line = &lines_.front();
			while (!visual_lines_.empty() && visual_lines_.front().logical_line == logical_line) {
				visual_lines_.pop_front();
				++removed_visual_lines;
			}
			lines_.pop_front();
			line_colors_.pop_front();
		}
		if (follow_end_) {
			scroll_offset_ = maximum_scroll_offset();
		} else {
			scroll_offset_ = std::max(0.0F, scroll_offset_ - static_cast<float>(removed_visual_lines));
			clamp_scroll_offset();
			follow_end_ = scroll_offset_ >= maximum_scroll_offset();
		}
	}

	void Console::remove_back(std::size_t n) {
		n = std::min(n, lines_.size());
		if (n == 0) {
			return;
		}
		ensure_visual_layout();
		for (std::size_t removed = 0; removed < n; ++removed) {
			const auto* logical_line = &lines_.back();
			while (!visual_lines_.empty() && visual_lines_.back().logical_line == logical_line) {
				visual_lines_.pop_back();
			}
			lines_.pop_back();
			line_colors_.pop_back();
		}
		if (follow_end_) {
			scroll_offset_ = maximum_scroll_offset();
		} else {
			clamp_scroll_offset();
			follow_end_ = scroll_offset_ >= maximum_scroll_offset();
		}
	}

	void Console::clear() noexcept {
		visual_lines_.clear();
		lines_.clear();
		line_colors_.clear();
		scroll_offset_       = 0.0F;
		follow_end_          = true;
		visual_layout_dirty_ = false;
	}

	void Console::set_max_line_count(const std::size_t max_line_count) {
		if (max_line_count == 0) {
			throw std::invalid_argument("Console maximum line count must be positive");
		}
		max_line_count_ = max_line_count;
		if (lines_.size() > max_line_count_) {
			remove_front(lines_.size() - max_line_count_);
		}
	}

	float Console::maximum_scroll_offset() const noexcept {
		if (visual_lines_.empty()) {
			return 0.0F;
		}
		const double line_advance   = static_cast<double>(style_.font_size) + static_cast<double>(style_.line_spacing);
		const double visible_extent = bounds_.height.value() / line_advance;
		if (visible_extent >= static_cast<double>(visual_lines_.size())) {
			return 0.0F;
		}
		return static_cast<float>(static_cast<double>(visual_lines_.size()) - visible_extent);
	}

	void Console::clamp_scroll_offset() const noexcept {
		scroll_offset_ = std::clamp(scroll_offset_, 0.0F, maximum_scroll_offset());
	}

	float Console::get_scroll_offset() const {
		ensure_visual_layout();
		return std::clamp(scroll_offset_, 0.0F, maximum_scroll_offset());
	}

	void Console::scroll_from_wheel(const Math::Geometry::Position &origin) {
		clamp_scroll_offset();
		follow_end_              = scroll_offset_ >= maximum_scroll_offset();
		const auto screen_bounds = Math::Geometry::Rectangle{bounds_.position + origin, bounds_.width, bounds_.height};
		if (!Drivers::Mouse::is_cursor_inside(mouse_.cursor_position(), screen_bounds)) {
			return;
		}
		const float wheel_move = mouse_.wheel_move();
		if (!std::isfinite(wheel_move) || wheel_move == 0.0F) {
			return;
		}
		// A wheel unit advances one visual row; preserving fractions keeps high-resolution wheels smooth.
		scroll_offset_ -= wheel_move;
		clamp_scroll_offset();
		follow_end_ = scroll_offset_ >= maximum_scroll_offset();
	}

	std::size_t Console::visible_line_count() const {
		ensure_visual_layout();
		if (visual_lines_.empty()) {
			return 0;
		}

		// Count a partially visible final row; the scissor clips its glyph to the box.
		const double line_advance = static_cast<double>(style_.font_size) + static_cast<double>(style_.line_spacing);
		const double visible_rows = std::ceil(bounds_.height.value() / line_advance);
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
		} else {
			clamp_scroll_offset();
			follow_end_ = scroll_offset_ >= maximum_scroll_offset();
		}
		return true;
	}

	void Console::draw() const {
		draw({0, 0});
	}

	void Console::draw(const Math::Geometry::Position &origin) const {
		ensure_visual_layout();
		const Math::Geometry::Rectangle   clip_bounds{bounds_.position + origin, bounds_.width, bounds_.height};
		const Graphics::Renderer::Scissor scissor{clip_bounds};
		const float                       line_advance   = static_cast<float>(style_.font_size) + style_.line_spacing;
		const float                       bounded_offset = std::clamp(scroll_offset_, 0.0F, maximum_scroll_offset());
		const auto                        first_line     = static_cast<std::size_t>(bounded_offset);
		const float                       fractional_row = bounded_offset - static_cast<float>(first_line);
		float                             y              = clip_bounds.top().value - fractional_row * line_advance;
		const auto                        visible_lines  = visible_line_count();
		const auto                        draw_count     = visible_lines + (fractional_row > 0.0F ? 1U : 0U);
		for (std::size_t offset = 0; offset < draw_count && first_line + offset < visual_lines_.size(); ++offset) {
			const auto       &visual_line = visual_lines_[first_line + offset];
			const std::string line{
				std::string_view{*visual_line.logical_line}.substr(visual_line.begin,
																   visual_line.end - visual_line.begin)};
			fonts_manager_.draw(style_.font,
								line,
								{clip_bounds.left().value, y},
								style_.font_size,
								resolved_letter_spacing(),
								visual_line.color);
			y += line_advance;
		}
	}

	void Console::run(const Math::Geometry::Position &origin) {
		handle_input(origin);
		draw(origin);
	}

	void Console::handle_input(const Math::Geometry::Position &origin) {
		ensure_visual_layout();
		update_focus(origin);
		scroll_from_wheel(origin);
		scroll_from_keyboard();
	}

	void Console::update_focus(const Math::Geometry::Position &origin) {
		if (!mouse_.was_pressed(Drivers::Mouse::Buttons::LEFT)) {
			return;
		}
		const auto screen_bounds = Math::Geometry::Rectangle{bounds_.position + origin, bounds_.width, bounds_.height};
		focused_                 = Drivers::Mouse::is_cursor_inside(mouse_.cursor_position(), screen_bounds);
	}

	void Console::scroll_from_keyboard() {
		if (!focused_) {
			return;
		}
		using Drivers::Keyboard::Key;
		if (keyboard_.key_pressed(Key::UP)) {
			scroll_offset_ -= 1.0F;
		}
		if (keyboard_.key_pressed(Key::DOWN)) {
			scroll_offset_ += 1.0F;
		}
		clamp_scroll_offset();
		follow_end_ = scroll_offset_ >= maximum_scroll_offset();
	}
} // namespace Opsiamethystos::Graphics::Panel::Components::MediumLevel
