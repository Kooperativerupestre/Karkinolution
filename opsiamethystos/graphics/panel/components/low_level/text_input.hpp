#pragma once

#include "opsiamethystos/drivers/font.hpp"
#include "opsiamethystos/drivers/keyboard.hpp"
#include "opsiamethystos/drivers/mouse.hpp"
#include "opsiamethystos/graphics/panel/components/base_component.hpp"
#include "opsiamethystos/graphics/panel/components/identity.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/rectangle.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"
#include "shared/core/color.hpp"

#include <algorithm>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace Opsiamethystos {
	namespace Graphics {
		namespace Panel {
			namespace Components {
				namespace LowLevel {
					// A single-line text box: the user types and the text grows.
					//
					// When the text is wider than the box, the view scrolls horizontally to keep the
					// cursor visible. The text, selection and cursor are clipped to the box.
					//
					// Cursor: the box keeps an editing position between two characters, as a byte
					// offset into the text. It is always on a character boundary, never inside a
					// multi-byte character, so it can never split one. Typing inserts at the cursor.
					// Backspace and Delete remove one character; Ctrl+Backspace and Ctrl+Delete remove
					// text to the previous or next whitespace-separated group. Left and Right move by
					// one character, Ctrl+Left and Ctrl+Right move by groups, and Home and End move to
					// the line edges. Punctuation stays with its group. Shift extends a selection with
					// any of these movements. A click inside the box places the cursor at the character
					// boundary closest to the click. While focused, the cursor is drawn as a vertical
					// line, placed by measuring the text before it.
					//
					// Selection: the box keeps two offsets, the anchor and the cursor. The anchor is
					// where a selection started and the cursor is the end that moves, so the selected
					// text is whatever lies between them, whichever of the two comes first. With no
					// selection they are equal. Keeping the anchor apart from the start of the text
					// is what lets Shift+Left shrink a selection that Shift+Right grew: the same
					// two keys must work in both directions from the same starting point. Like the
					// cursor, the anchor is always a character boundary. Shift with the arrows, Home
					// or End moves only the cursor, so it extends or shrinks the selection. Control+A
					// selects everything. Typing and deletion replace or remove the whole selection.
					// An arrow without Shift cancels the selection and goes to its edge
					// (Left to the start, Right to the end) instead of stepping from the cursor,
					// as in most editors. Home and End cancel it and go to the edge of the line. Only a
					// box with focus has a selection: losing the focus clears it, and the cursor
					// stays where it was. The selected text is highlighted with a rectangle drawn
					// behind the text. By default its color is the text color at selection_opacity:
					// deriving it from the text color keeps it readable on any box without a color of
					// its own, since the text already contrasts with the background. A color can be
					// passed to the constructor instead, and it is used exactly as given, alpha
					// included. Drawing it behind the text keeps the text on top.
					//
					// Focus: the box receives the keyboard only while it has focus. A click inside it
					// gives it focus and a click anywhere else takes the focus away. Each box decides
					// this alone, by looking at the click, so there is no central owner of the focus.
					// That is enough for any number of boxes, but it cannot give the focus to a box
					// without a click (for example with the Tab key) and it knows nothing about boxes
					// that overlap. The focused box is drawn with a border.
					//
					// Clipboard: Control+C copies the selection to the system clipboard and Control+X
					// copies it and removes it. The text goes out exactly as it is in the box. With
					// nothing selected both do nothing: there is nothing to copy, so the clipboard
					// keeps what it had. Control+V pastes the text on the clipboard at the cursor,
					// replacing the selection. A box has one line, so each line break (CRLF, CR or LF)
					// and each tab in the pasted text becomes one space, a CRLF counting as one break,
					// and any other control character is dropped, as it would be when typing. The rest
					// goes in whole, with no size limit, the same as typing. A paste that is not valid
					// UTF-8, that has no text, or that has nothing left after this does nothing: it
					// never erases the selection and the box never holds text that is not valid. The
					// clipboard is read only when the user asks to paste, not every frame.
					//
					// Dragging: a press inside the box places the cursor, as a click does, and starts a
					// drag. While the button stays held the cursor follows the mouse and the anchor
					// stays where the press put it, so the text between the press and the mouse is
					// selected. The mouse may leave the box during a drag: its x is clamped to the
					// ends of the text, so dragging past an edge selects up to that end, as in most
					// editors, and the box keeps the focus. Releasing the button ends the drag and
					// keeps the selection. A drag only starts with a press inside the box: holding the
					// button down outside and moving into the box does nothing. The box asks whether
					// the button is still held (Mouse::Source::is_down) instead of waiting for a
					// release event, so a release that is missed can never leave it dragging.
					//
					// The keyboard and the mouse are passed in as sources instead of being read from
					// Raylib directly, so that tests can type and click for the component. See the
					// keyboard driver for why.
					//
					// The text is always well-formed UTF-8, and a character is always removed as a
					// whole, never as one byte of a multi-byte character such as "ã".
					// An optional placeholder is drawn only while text_ is empty and the box is
					// unfocused. It remains presentation-only and never enters text_.
					class TextInput : public Components::BaseComponent<Components::ComponentType::TEXT_INPUT> {
						private:

							// The box itself: it draws the background, holds the bounds and accepts slots.
							Rectangle   background_;
							std::string text_;
							std::string placeholder_;
							std::size_t cursor_ = 0;
							// Horizontal text offset, adjusted to keep the cursor in the visible area.
							float horizontal_scroll_ = 0.0F;
							// Where the selection started. Equal to cursor_ when nothing is selected.
							std::size_t                                                              anchor_ = 0;
							Drivers::Keyboard::Source                                                keyboard_;
							Drivers::Mouse::Source                                                   mouse_;
							KShared::Colors::Color                                                   text_color_;
							KShared::Colors::Color                                                   placeholder_color_;
							KShared::Colors::Color                                                   selection_color_;
							GreaterThanZeroValue<int>                                                font_size_;
							std::function<Drivers::Font::TextMeasurement(std::string_view, int32_t)> measure_;
							// This callback belongs to external consumers; the class must not use it for internal
							// behavior.
							std::function<void()> text_changed_callback_;
							bool                  focused_ = false;
							// Whether a drag that started with a press inside the box is going on.
							bool dragging_ = false;

							// The box in screen coordinates: the bounds are relative to the panel and
							// the mouse is not, so the panel origin is added before comparing them.
							[[nodiscard]]
							Math::Geometry::Rectangle screen_bounds(const Math::Geometry::Position &origin) const;

							// Gives or takes the focus when the left button went down in this frame, and
							// places the cursor when that click was inside the box.
							void update_focus(const Math::Geometry::Position &origin);

							// While a drag is going on, moves the cursor to the mouse and leaves the anchor,
							// which extends the selection. Ends the drag when the button is no longer held.
							void follow_drag(const Math::Geometry::Position &origin);

							// Moves the cursor to `target`. The anchor goes with it unless the selection is
							// being extended, in which case it stays and the text between the two is selected.
							void move_cursor(std::size_t target, bool extend_selection);

							// Adjusts the horizontal view so the cursor remains inside the text viewport.
							void keep_cursor_visible();

							// Removes the selected text and puts the cursor and the anchor where it was.
							void delete_selection();

							// Notifies external consumers only when a complete text operation changed the value.
							void notify_text_changed_if_changed(const std::string &previous_text);

							// Replaces the selection, if there is one, with `text`, and puts the cursor
							// after it. `text` must be valid UTF-8 and made only of characters the box
							// accepts: the callers filter it, because typing and pasting filter differently.
							void insert_text(std::string_view text);

							// Pastes the system clipboard at the cursor, replacing the selection, as the
							// class comment describes. Does nothing when there is nothing valid to paste.
							void paste();

							// The horizontal position of the cursor if it were at byte offset `offset`.
							[[nodiscard]]
							float position_of(std::size_t offset) const;

							// The character boundary whose position is closest to `x`, in the same
							// coordinates as cursor_x(). A click exactly halfway between two boundaries
							// goes to the one after the character, as in most editors. It measures the
							// text up to each boundary until it passes `x`, which is quadratic in the
							// length of the text; that is fine for one line and happens once per click.
							[[nodiscard]]
							std::size_t nearest_boundary(float x) const;

						public:

							// The gap between the left edge of the box and the start of the text.
							static constexpr float text_padding = 8.0F;

							// How opaque the default selection highlight is, as a fraction of the text color.
							// Low enough for the text to stay readable on top of it, high enough to be seen
							// on the box.
							static constexpr float selection_opacity = 0.3F;

							// Throws std::invalid_argument when `keyboard`, `mouse` or `measure` is missing a
							// function that this component uses. It fails here, naming the function,
							// instead of with an unrelated error inside the render loop. The box starts
							// without focus.
							//
							// `measure` gives the width of a piece of text, to place the cursor. It
							// defaults to the one that matches the Raylib drawing; tests pass their own so
							// that widths are exact numbers, the same way Text does.
							//
							// `selection_color` is the color of the selection highlight, used exactly as
							// given. Without it the highlight is the text color at selection_opacity. It is
							// the last parameter so that existing callers that pass `measure` keep working;
							// a caller that wants a selection color and the default measure passes
							// Drivers::Font::measure_text itself.
							TextInput(const Math::Geometry::Rectangle &bounds,
									  const KShared::Colors::Color    &background_color,
									  const KShared::Colors::Color    &text_color,
									  GreaterThanZeroValue<int>        font_size,
									  Drivers::Keyboard::Source        keyboard,
									  Drivers::Mouse::Source           mouse,
									  std::function<Drivers::Font::TextMeasurement(std::string_view, int32_t)> measure =
										  Drivers::Font::measure_text,
									  std::optional<KShared::Colors::Color> selection_color = std::nullopt,
									  std::string                           placeholder     = {},
									  // Lets external consumers attach logic to textual changes; it is optional and
									  // must not be used for internal class behavior. Consumers can read the current
									  // value with get_text().
									  std::function<void()> text_changed_callback = {});

							[[nodiscard]]
							Math::Geometry::Rectangle get_bounds() const {
								return background_.get_bounds();
							}

							// Returns current user-entered text by reference without clearing or transferring it. The
							// placeholder is presentation-only and is never returned.
							[[nodiscard]]
							const std::string &get_text() const noexcept {
								return text_;
							}

							[[nodiscard]]
							const std::string &get_placeholder() const noexcept {
								return placeholder_;
							}

							// The cursor, as a byte offset into get_text(): 0 is before the first
							// character and get_text().size() is after the last. Always a boundary.
							[[nodiscard]]
							std::size_t get_cursor() const noexcept {
								return cursor_;
							}

							// The color the selection highlight is drawn with, alpha included.
							[[nodiscard]]
							const KShared::Colors::Color &get_selection_color() const noexcept {
								return selection_color_;
							}

							// Where the selection started, as a byte offset into get_text(). Always a boundary,
							// and equal to get_cursor() when nothing is selected.
							[[nodiscard]]
							std::size_t get_anchor() const noexcept {
								return anchor_;
							}

							[[nodiscard]]
							bool has_selection() const noexcept {
								return anchor_ != cursor_;
							}

							// The selected text is get_text() from selection_start() up to, but not including,
							// selection_end(). They do not depend on which of the anchor and the cursor comes
							// first. With no selection both are the cursor.
							[[nodiscard]]
							std::size_t selection_start() const noexcept {
								return std::min(anchor_, cursor_);
							}

							[[nodiscard]]
							std::size_t selection_end() const noexcept {
								return std::max(anchor_, cursor_);
							}

							// The horizontal position of the cursor, in the same coordinates as
							// get_bounds() (relative to the panel), after horizontal scrolling.
							[[nodiscard]]
							float cursor_x() const;

							// The highlight of the selection, in the same coordinates as the mouse (the panel
							// `origin` is added). It spans the selected text horizontally and is as tall as
							// the font, centered like the text. Nothing when nothing is selected, and also
							// when the selected text measures zero width, because a rectangle needs a
							// positive width. draw() fills it; it is a function of its own so tests can check
							// where it lands without drawing.
							[[nodiscard]]
							std::optional<Math::Geometry::Rectangle>
							selection_bounds(const Math::Geometry::Position &origin) const;

							// Replaces the text, puts the cursor at its end and clears the selection. Throws
							// std::invalid_argument when `text` is not well-formed UTF-8, and then keeps
							// the previous text and cursor: a malformed string would let the cursor stop
							// inside a character.
							void set_text(std::string text);

							// Removes the text, resets the cursor, selection, horizontal scroll and drag,
							// but keeps the current focus so editing can continue.
							void clear();

							// Moves the text out, clears the editing state and removes focus.
							[[nodiscard]]
							std::string extract_input();

							// The placeholder is presentation-only. It is not part of get_text(),
							// cursor offsets, selection or clipboard operations.
							void set_placeholder(std::string placeholder);

							// The box has a fixed size, so any slot is accepted. The text does not
							// change the size of the box. A new width may change the horizontal view.
							bool set_slot(const Math::Geometry::Rectangle &slot) {
								if (!background_.set_slot(slot)) {
									return false;
								}
								keep_cursor_visible();
								return true;
							}

							[[nodiscard]]
							bool is_focused() const noexcept {
								return focused_;
							}

							// Updates the focus from the mouse and, when the box has focus, the text from
							// the keyboard. `origin` is the position of the panel the box is in.
							//
							// The click is handled first, then a drag in progress (see "Dragging" above),
							// then the keyboard.
							//
							// Without focus the keyboard is not read at all: reading the typed characters
							// takes them out of a queue, so an unfocused box would steal them from the
							// one that has focus. For the same reason, gaining focus discards the
							// characters typed while nothing had focus; Raylib keeps them queued and
							// they would otherwise appear all at once.
							//
							// With focus, a frame is applied in this order: everything typed since the
							// last call is inserted at the cursor, in order; then the cursor moves (Left,
							// Right, Home, End, extending the selection while Shift is held); then
							// Control+A selects everything; then Control+C and Control+X copy and cut the
							// selection; then Control+V pastes; then Backspace and Delete remove a character
							// or a group when Control is held. So a frame that types and presses Backspace
							// removes the character that was just typed. Several characters can arrive in
							// one frame, so all of them are read.
							//
							// A typed character that the box accepts replaces the selection, and the
							// characters after it in the same frame go after it. A character that the box
							// ignores, such as a tab, leaves the selection alone. Backspace and Delete
							// remove only the selection when there is one, not one more character or group.
							void handle_input(const Math::Geometry::Position &origin);

							// Draws the box, clipped selection and text, and a border and cursor while
							// focused. The text is vertically centered.
							void draw(const Math::Geometry::Position &origin) const;

							// What the panel calls every frame: input first, then drawing. Splitting
							// them lets tests call handle_input() without drawing.
							void run(const Math::Geometry::Position &origin);
					};
				} // namespace LowLevel
			} // namespace Components
		} // namespace Panel
	} // namespace Graphics
} // namespace Opsiamethystos
