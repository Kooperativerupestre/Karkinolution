#include "opsiamethystos/graphics/panel/components/utf8.hpp"

#include <opsiamethystos/graphics/panel/components/low_level/text_input.hpp>
#include <opsiamethystos/graphics/renderer/renderer.hpp>
#include <stdexcept>
#include <utility>

namespace Opsiamethystos::Graphics::Panel::Components {
	namespace {
		// The width of the border drawn around a box that has focus.
		constexpr float border_thickness = 2.0F;

		// The width of the line that marks the cursor.
		constexpr float cursor_thickness = 1.0F;

		// Whether a typed code point may enter the text. Raylib already hides most control
		// characters, but this component does not rely on that: a newline or a tab in a
		// one-line box would be wrong, and a surrogate or a value above U+10FFFF must never
		// reach Utf8::encode, which throws, because this runs inside the render loop.
		// The text of a paste as it goes into a one-line box: each line break (CRLF, CR or LF) and
		// each tab becomes one space, a CRLF counting as a single break, and every other control
		// character is dropped, because typing it would not be accepted either (see is_insertable).
		// `text` must be valid UTF-8. Then the only bytes looked at below are ASCII and the lead
		// byte 0xC2 of the C1 controls U+0080 to U+009F, so a multi-byte character is never cut.
		std::string flatten_paste(const std::string_view text) {
			std::string result;
			result.reserve(text.size());
			for (std::size_t index = 0; index < text.size(); ++index) {
				const auto byte = static_cast<unsigned char>(text[index]);
				if (byte == '\r' || byte == '\n' || byte == '\t') {
					if (byte == '\r' && index + 1 < text.size() && text[index + 1] == '\n') {
						++index;
					}
					result += ' ';
				} else if (byte < 0x20 || byte == 0x7F) {
					continue;
				} else if (byte == 0xC2 && index + 1 < text.size()
						   && static_cast<unsigned char>(text[index + 1]) >= 0x80
						   && static_cast<unsigned char>(text[index + 1]) <= 0x9F) {
					++index;
				} else {
					result += text[index];
				}
			}
			return result;
		}

		bool is_insertable(const char32_t codepoint) {
			const bool control   = codepoint < 0x20 || (codepoint >= 0x7F && codepoint <= 0x9F);
			const bool surrogate = codepoint >= 0xD800 && codepoint <= 0xDFFF;
			return !control && !surrogate && codepoint <= 0x10FFFF;
		}

		bool is_word_separator(const char character) {
			return character == ' ' || character == '\t' || character == '\n' || character == '\r' || character == '\f'
				|| character == '\v';
		}

		std::size_t previous_word_boundary(const std::string_view text, std::size_t offset) {
			while (offset > 0) {
				const std::size_t previous = Utf8::previous_boundary(text, offset);
				if (!is_word_separator(text[previous])) {
					break;
				}
				offset = previous;
			}

			while (offset > 0) {
				const std::size_t previous = Utf8::previous_boundary(text, offset);
				if (is_word_separator(text[previous])) {
					break;
				}
				offset = previous;
			}
			return offset;
		}

		std::size_t next_word_boundary(const std::string_view text, std::size_t offset) {
			while (offset < text.size() && !is_word_separator(text[offset])) {
				offset = Utf8::next_boundary(text, offset);
			}
			while (offset < text.size() && is_word_separator(text[offset])) {
				offset = Utf8::next_boundary(text, offset);
			}
			return offset;
		}

		std::size_t next_word_deletion_boundary(const std::string_view text, std::size_t offset) {
			while (offset < text.size() && is_word_separator(text[offset])) {
				offset = Utf8::next_boundary(text, offset);
			}
			while (offset < text.size() && !is_word_separator(text[offset])) {
				offset = Utf8::next_boundary(text, offset);
			}
			while (offset < text.size() && is_word_separator(text[offset])) {
				offset = Utf8::next_boundary(text, offset);
			}
			return offset;
		}
	} // namespace

	LowLevel::TextInput::TextInput(const Math::Geometry::Rectangle &bounds,
								   const KShared::Colors::Color    &background_color,
								   const KShared::Colors::Color    &text_color,
								   GreaterThanZeroValue<int>        font_size,
								   Drivers::Keyboard::Source        keyboard,
								   Drivers::Mouse::Source           mouse,
								   std::function<Drivers::Font::TextMeasurement(std::string_view, int32_t)> measure,
								   std::optional<KShared::Colors::Color> selection_color,
								   std::string                           placeholder,
								   std::function<void()>                 text_changed_callback)
		: background_(bounds, background_color)
		, placeholder_(std::move(placeholder))
		, keyboard_(std::move(keyboard))
		, mouse_(std::move(mouse))
		, text_color_(text_color)
		, placeholder_color_(text_color.with_alpha(KShared::Colors::Components::Alpha{0.55F}))
		, selection_color_(
			  selection_color.value_or(text_color.with_alpha(KShared::Colors::Components::Alpha{selection_opacity})))
		, font_size_(font_size)
		, measure_(std::move(measure))
		, text_changed_callback_(std::move(text_changed_callback)) {
		if (!keyboard_.typed_character) {
			throw std::invalid_argument("TextInput needs Keyboard::Source::typed_character");
		}
		if (!keyboard_.key_pressed) {
			throw std::invalid_argument("TextInput needs Keyboard::Source::key_pressed");
		}
		if (!keyboard_.shift_down) {
			throw std::invalid_argument("TextInput needs Keyboard::Source::shift_down");
		}
		if (!keyboard_.control_down) {
			throw std::invalid_argument("TextInput needs Keyboard::Source::control_down");
		}
		if (!keyboard_.set_clipboard_text) {
			throw std::invalid_argument("TextInput needs Keyboard::Source::set_clipboard_text");
		}
		if (!keyboard_.clipboard_text) {
			throw std::invalid_argument("TextInput needs Keyboard::Source::clipboard_text");
		}
		if (!mouse_.cursor_position) {
			throw std::invalid_argument("TextInput needs Mouse::Source::cursor_position");
		}
		if (!mouse_.was_pressed) {
			throw std::invalid_argument("TextInput needs Mouse::Source::was_pressed");
		}
		if (!mouse_.is_down) {
			throw std::invalid_argument("TextInput needs Mouse::Source::is_down");
		}
		if (!measure_) {
			throw std::invalid_argument("TextInput needs a text measure function");
		}
		if (!Utf8::is_valid(placeholder_)) {
			throw std::invalid_argument("TextInput placeholder must be well-formed UTF-8");
		}
	}

	void LowLevel::TextInput::move_cursor(const std::size_t target, const bool extend_selection) {
		cursor_ = target;
		if (!extend_selection) {
			anchor_ = cursor_;
		}
		keep_cursor_visible();
	}

	void LowLevel::TextInput::keep_cursor_visible() {
		const auto  bounds          = background_.get_bounds();
		const float viewport_width  = std::max(0.0F, static_cast<float>(bounds.width.value()) - 2.0F * text_padding);
		const float text_width      = measure_(text_, font_size_.value()).width;
		const auto  before_cursor   = std::string_view{text_}.substr(0, cursor_);
		const float cursor_position = measure_(before_cursor, font_size_.value()).width;
		const float maximum_scroll  = std::max(0.0F, text_width - viewport_width);

		if (cursor_position < horizontal_scroll_) {
			horizontal_scroll_ = cursor_position;
		} else if (cursor_position > horizontal_scroll_ + viewport_width - cursor_thickness) {
			horizontal_scroll_ = cursor_position - std::max(0.0F, viewport_width - cursor_thickness);
		}
		horizontal_scroll_ = std::clamp(horizontal_scroll_, 0.0F, maximum_scroll);
	}

	void LowLevel::TextInput::delete_selection() {
		const std::size_t start = selection_start();
		text_.erase(start, selection_end() - start);
		move_cursor(start, false);
	}

	void LowLevel::TextInput::notify_text_changed_if_changed(const std::string &previous_text) {
		if (text_ != previous_text && text_changed_callback_) {
			text_changed_callback_();
		}
	}

	void LowLevel::TextInput::insert_text(const std::string_view text) {
		const std::string previous_text = text_;
		if (has_selection()) {
			delete_selection();
		}
		text_.insert(cursor_, text);
		move_cursor(cursor_ + text.size(), false);
		notify_text_changed_if_changed(previous_text);
	}

	void LowLevel::TextInput::paste() {
		const auto clipboard = keyboard_.clipboard_text();

		// The system holds whatever other programs put there, so it is checked before it can reach
		// text_, which must always be valid UTF-8.
		if (!clipboard || !Utf8::is_valid(*clipboard)) {
			return;
		}

		// Nothing to insert (an empty clipboard, or only control characters) must not erase the
		// selection, just as a typed character that is ignored does not.
		const std::string flat = flatten_paste(*clipboard);
		if (flat.empty()) {
			return;
		}
		insert_text(flat);
	}

	float LowLevel::TextInput::position_of(const std::size_t offset) const {
		// The text before the offset is measured as it will be drawn, so the position lands on the
		// edge of the last character before it. The same scroll offset is used by drawing, and an
		// empty prefix measures as zero width.
		const auto before = std::string_view{text_}.substr(0, offset);
		return background_.get_bounds().left().value + text_padding - horizontal_scroll_
			+ measure_(before, font_size_.value()).width;
	}

	float LowLevel::TextInput::cursor_x() const {
		return position_of(cursor_);
	}

	std::size_t LowLevel::TextInput::nearest_boundary(const float x) const {
		std::size_t offset   = 0;
		float       offset_x = position_of(0);
		if (x <= offset_x) {
			return 0;
		}

		// Walk the boundaries from the left until one lies past `x`. Only boundaries are
		// visited, so the result can never be inside a multi-byte character.
		while (offset < text_.size()) {
			const std::size_t next   = Utf8::next_boundary(text_, offset);
			const float       next_x = position_of(next);
			if (x < next_x) {
				// `x` is between `offset` and `next`. Exactly halfway goes to `next`.
				return (x - offset_x < next_x - x) ? offset : next;
			}
			offset   = next;
			offset_x = next_x;
		}
		return text_.size();
	}

	std::optional<Math::Geometry::Rectangle>
	LowLevel::TextInput::selection_bounds(const Math::Geometry::Position &origin) const {
		if (!has_selection()) {
			return std::nullopt;
		}

		const float left  = position_of(selection_start()) + origin.x;
		const float right = position_of(selection_end()) + origin.x;
		// Width is a positive value type and throws on zero, and this runs in the render loop.
		// A selection of text with no width (a font that measures a character as zero) has
		// nothing to highlight.
		if (right <= left) {
			return std::nullopt;
		}

		// The same vertical span as the text and the cursor: as tall as the font, centered on the
		// box. See draw().
		const float center_y = background_.get_bounds().position.y + origin.y;
		const float half     = static_cast<float>(font_size_.value()) / 2.0F;
		return Math::Geometry::Rectangle::from_edges(Math::Geometry::Left{left},
													 Math::Geometry::Top{center_y - half},
													 Math::Geometry::Right{right},
													 Math::Geometry::Floor{center_y + half});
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

		const auto click  = mouse_.cursor_position();
		const bool inside = Drivers::Mouse::is_cursor_inside(click, screen_bounds(origin));
		if (inside && !focused_) {
			// Discard what was typed while nothing had focus, see handle_input().
			while (keyboard_.typed_character()) {}
		}
		focused_ = inside;

		// Only a box with focus has a selection. A box that lost the focus would otherwise keep
		// a selection that nobody can see or edit, a hidden state that comes back the next time the
		// box is used. The cursor stays where it was.
		if (!inside) {
			anchor_   = cursor_;
			dragging_ = false;
		}

		// A click inside the box, whether or not it already had focus, places the cursor. The
		// click is in screen coordinates and the text positions are relative to the panel.
		// A press inside also starts a drag, and a press outside ends one that was going on.
		if (inside) {
			move_cursor(nearest_boundary(click.x - origin.x), false);
			dragging_ = true;
		}
	}

	void LowLevel::TextInput::follow_drag(const Math::Geometry::Position &origin) {
		if (!dragging_) {
			return;
		}
		if (!mouse_.is_down(Drivers::Mouse::Buttons::LEFT)) {
			dragging_ = false;
			return;
		}

		// Only the cursor moves: the anchor stays where the press put it, so the text between the
		// two is selected. Dragging beyond the box still selects to the corresponding end of the
		// text, even when that end is currently scrolled out of view.
		const float mouse_x = mouse_.cursor_position().x - origin.x;
		if (mouse_x < background_.get_bounds().left().value) {
			move_cursor(0, true);
		} else if (mouse_x > background_.get_bounds().right().value) {
			move_cursor(text_.size(), true);
		} else {
			move_cursor(nearest_boundary(mouse_x), true);
		}
	}

	void LowLevel::TextInput::set_text(std::string text) {
		if (!Utf8::is_valid(text)) {
			throw std::invalid_argument("TextInput text must be well-formed UTF-8");
		}
		const bool changed = text_ != text;
		text_              = std::move(text);
		move_cursor(text_.size(), false);
		if (changed && text_changed_callback_) {
			text_changed_callback_();
		}
	}

	void LowLevel::TextInput::clear() {
		const bool changed = !text_.empty();
		text_.clear();
		cursor_            = 0;
		anchor_            = 0;
		horizontal_scroll_ = 0.0F;
		dragging_          = false;
		if (changed && text_changed_callback_) {
			text_changed_callback_();
		}
	}

	std::string LowLevel::TextInput::extract_input() {
		const bool  changed   = !text_.empty();
		std::string extracted = std::move(text_);
		text_.clear();
		clear();
		focused_ = false;
		if (changed && text_changed_callback_) {
			text_changed_callback_();
		}
		return extracted;
	}

	void LowLevel::TextInput::set_placeholder(std::string placeholder) {
		if (!Utf8::is_valid(placeholder)) {
			throw std::invalid_argument("TextInput placeholder must be well-formed UTF-8");
		}
		placeholder_ = std::move(placeholder);
	}

	void LowLevel::TextInput::handle_input(const Math::Geometry::Position &origin) {
		update_focus(origin);
		follow_drag(origin);

		// An unfocused box must not read the keyboard: reading takes characters out of a queue.
		if (!focused_) {
			return;
		}

		while (const auto typed = keyboard_.typed_character()) {
			// The selection is replaced, not kept, and only when something is really inserted, so a
			// character the box ignores never erases it.
			if (is_insertable(*typed)) {
				insert_text(Utf8::encode(*typed));
			}
		}

		// next_boundary and previous_boundary step over a whole character, so the cursor moves
		// by one character and never stops inside a multi-byte one. Shift keeps the anchor in
		// place, so the text between the anchor and the cursor becomes the selection.
		using Drivers::Keyboard::Key;
		const bool extend  = keyboard_.shift_down();
		const bool control = keyboard_.control_down();
		if (keyboard_.key_pressed(Key::LEFT)) {
			if (!extend && has_selection()) {
				move_cursor(selection_start(), false);
			} else {
				const std::size_t target =
					control ? previous_word_boundary(text_, cursor_) : Utf8::previous_boundary(text_, cursor_);
				move_cursor(target, extend);
			}
		}
		if (keyboard_.key_pressed(Key::RIGHT)) {
			if (!extend && has_selection()) {
				move_cursor(selection_end(), false);
			} else {
				const std::size_t target =
					control ? next_word_boundary(text_, cursor_) : Utf8::next_boundary(text_, cursor_);
				move_cursor(target, extend);
			}
		}
		if (keyboard_.key_pressed(Key::HOME)) {
			move_cursor(0, extend);
		}
		if (keyboard_.key_pressed(Key::END)) {
			move_cursor(text_.size(), extend);
		}

		// Select all: the anchor goes to the start and the cursor to the end. The key is checked
		// as a physical key, so this works on any layout. On an empty text nothing is selected.
		if (keyboard_.control_down() && keyboard_.key_pressed(Key::A)) {
			anchor_ = 0;
			cursor_ = text_.size();
			keep_cursor_visible();
		}

		// Copy and cut act on the selection. With nothing selected there is nothing to copy, so
		// the clipboard keeps what it had and cut removes nothing.
		if (keyboard_.control_down() && has_selection()) {
			const bool cut = keyboard_.key_pressed(Key::X);
			if (cut || keyboard_.key_pressed(Key::C)) {
				keyboard_.set_clipboard_text(
					std::string_view{text_}.substr(selection_start(), selection_end() - selection_start()));
				if (cut) {
					const std::string previous_text = text_;
					delete_selection();
					notify_text_changed_if_changed(previous_text);
				}
			}
		}

		// Paste. The clipboard is read only here, when the user asks: reading it calls the
		// operating system.
		if (keyboard_.control_down() && keyboard_.key_pressed(Key::V)) {
			paste();
		}

		// A deletion removes the selection when there is one. Otherwise, Backspace and Delete
		// remove one whole character, or Ctrl+Backspace and Ctrl+Delete remove a whitespace-
		// separated group while preserving UTF-8 boundaries.
		if (keyboard_.key_pressed(Key::BACKSPACE)) {
			if (has_selection()) {
				const std::string previous_text = text_;
				delete_selection();
				notify_text_changed_if_changed(previous_text);
			} else if (cursor_ > 0) {
				const std::string previous_text = text_;
				const std::size_t start =
					control ? previous_word_boundary(text_, cursor_) : Utf8::previous_boundary(text_, cursor_);
				text_.erase(start, cursor_ - start);
				move_cursor(start, false);
				notify_text_changed_if_changed(previous_text);
			}
		}
		if (keyboard_.key_pressed(Key::DELETE_FORWARD)) {
			if (has_selection()) {
				const std::string previous_text = text_;
				delete_selection();
				notify_text_changed_if_changed(previous_text);
			} else if (cursor_ < text_.size()) {
				const std::string previous_text = text_;
				const std::size_t end =
					control ? next_word_deletion_boundary(text_, cursor_) : Utf8::next_boundary(text_, cursor_);
				text_.erase(cursor_, end - cursor_);
				keep_cursor_visible();
				notify_text_changed_if_changed(previous_text);
			}
		}
	}

	void LowLevel::TextInput::draw(const Math::Geometry::Position &origin) const {
		background_.draw(origin);

		{
			const Renderer::Scissor clip{screen_bounds(origin)};

			// The highlight goes after the background and before the text, so the text stays on top.
			if (const auto selection = selection_bounds(origin)) {
				Renderer::draw_rectangle(*selection, selection_color_);
			}

			// The default Raylib font is as tall as its font size, so the font size is used to
			// center the line vertically.
			const auto  bounds = background_.get_bounds();
			const float x      = bounds.left().value + origin.x + text_padding - horizontal_scroll_;
			const float y      = bounds.position.y + origin.y - static_cast<float>(font_size_.value()) / 2.0F;
			// Select the placeholder only at the rendering boundary. It is never copied into
			// text_, so editing and get_text() cannot observe presentation state.
			const bool         show_placeholder = text_.empty() && !focused_ && !placeholder_.empty();
			const std::string &displayed_text   = show_placeholder ? placeholder_ : text_;
			Renderer::draw_simple_text(displayed_text,
									   Math::Geometry::Position{x, y},
									   font_size_,
									   show_placeholder ? placeholder_color_ : text_color_);

			if (focused_) {
				// The cursor is always visible while focused. Blinking needs an injected time source
				// so tests can control when it is hidden and shown.
				const float cursor_screen_x = cursor_x() + origin.x;
				Renderer::draw_line(
					Math::Geometry::Position{cursor_screen_x, y},
					Math::Geometry::Position{cursor_screen_x, y + static_cast<float>(font_size_.value())},
					Math::Geometry::Thickness{cursor_thickness},
					text_color_);
			}
		}

		if (focused_) {
			Renderer::draw_rectangle_lines(screen_bounds(origin),
										   Math::Geometry::Thickness{border_thickness},
										   text_color_);
		}
	}

	void LowLevel::TextInput::run(const Math::Geometry::Position &origin) {
		handle_input(origin);
		draw(origin);
	}
} // namespace Opsiamethystos::Graphics::Panel::Components
