#include "opsiamethystos/graphics/panel/components/utf8.hpp"

#include <opsiamethystos/graphics/panel/components/low_level/text_input.hpp>
#include <opsiamethystos/graphics/render/render.hpp>
#include <stdexcept>
#include <utility>

namespace Opsiamethystos::Graphics::Panel::Components {
	namespace {
		// The gap between the left edge of the box and the start of the text.
		constexpr float text_padding = 8.0F;

		// The width of the border drawn around a box that has focus.
		constexpr float border_thickness = 2.0F;

		// Whether a typed code point may enter the text. Raylib already hides most control
		// characters, but this component does not rely on that: a newline or a tab in a
		// one-line box would be wrong, and a surrogate or a value above U+10FFFF must never
		// reach Utf8::encode, which throws, because this runs inside the render loop.
		bool is_insertable(const char32_t codepoint) {
			const bool control   = codepoint < 0x20 || (codepoint >= 0x7F && codepoint <= 0x9F);
			const bool surrogate = codepoint >= 0xD800 && codepoint <= 0xDFFF;
			return !control && !surrogate && codepoint <= 0x10FFFF;
		}
	} // namespace

	LowLevel::TextInput::TextInput(const Math::Geometry::Rectangle &bounds,
								   const KShared::Colors::Color    &background_color,
								   const KShared::Colors::Color    &text_color,
								   GreaterThanZeroValue<int>        font_size,
								   Drivers::Keyboard::Source        keyboard,
								   Drivers::Mouse::Source           mouse)
		: background_(bounds, background_color)
		, keyboard_(std::move(keyboard))
		, mouse_(std::move(mouse))
		, text_color_(text_color)
		, font_size_(font_size) {
		if (!keyboard_.typed_character) {
			throw std::invalid_argument("TextInput needs Keyboard::Source::typed_character");
		}
		if (!keyboard_.key_pressed) {
			throw std::invalid_argument("TextInput needs Keyboard::Source::key_pressed");
		}
		if (!mouse_.cursor_position) {
			throw std::invalid_argument("TextInput needs Mouse::Source::cursor_position");
		}
		if (!mouse_.was_pressed) {
			throw std::invalid_argument("TextInput needs Mouse::Source::was_pressed");
		}
	}

	Math::Geometry::Rectangle LowLevel::TextInput::screen_bounds(const Math::Geometry::Position &origin) const {
		const auto bounds = background_.get_bounds();
		return Math::Geometry::Rectangle{bounds.position + origin, bounds.width, bounds.height};
	}

	void LowLevel::TextInput::update_focus(const Math::Geometry::Position &origin) {
		// Only a click changes the focus. Moving the mouse or holding the button does not.
		if (!mouse_.was_pressed(Drivers::Mouse::Buttons::LEFT)) {
			return;
		}

		const bool inside = Drivers::Mouse::is_cursor_inside(mouse_.cursor_position(), screen_bounds(origin));
		if (inside && !focused_) {
			// Discard what was typed while nothing had focus, see handle_input().
			while (keyboard_.typed_character()) {}
		}
		focused_ = inside;
	}

	void LowLevel::TextInput::set_text(std::string text) {
		if (!Utf8::is_valid(text)) {
			throw std::invalid_argument("TextInput text must be well-formed UTF-8");
		}
		text_ = std::move(text);
	}

	void LowLevel::TextInput::handle_input(const Math::Geometry::Position &origin) {
		update_focus(origin);

		// An unfocused box must not read the keyboard: reading takes characters out of a queue.
		if (!focused_) {
			return;
		}

		while (const auto typed = keyboard_.typed_character()) {
			if (is_insertable(*typed)) {
				text_ += Utf8::encode(*typed);
			}
		}

		// previous_boundary steps back over a whole character, so a multi-byte character is
		// removed as one unit and the text stays well-formed.
		if (keyboard_.key_pressed(Drivers::Keyboard::Key::BACKSPACE) && !text_.empty()) {
			text_.erase(Utf8::previous_boundary(text_, text_.size()));
		}
	}

	void LowLevel::TextInput::draw(const Math::Geometry::Position &origin) const {
		background_.draw(origin);

		// The default Raylib font is as tall as its font size, so the font size is used as the
		// text height to center the line vertically.
		const auto  bounds = background_.get_bounds();
		const float x      = bounds.left().value + origin.x + text_padding;
		const float y      = bounds.position.y + origin.y - static_cast<float>(font_size_.value()) / 2.0F;
		Render::draw_simple_text(text_, Math::Geometry::Position{x, y}, font_size_, text_color_);

		if (focused_) {
			Render::draw_rectangle_lines(screen_bounds(origin),
										 Math::Geometry::Thickness{border_thickness},
										 text_color_);
		}
	}

	void LowLevel::TextInput::run(const Math::Geometry::Position &origin) {
		handle_input(origin);
		draw(origin);
	}
} // namespace Opsiamethystos::Graphics::Panel::Components
