#pragma once

#include "opsiamethystos/drivers/font.hpp"
#include "opsiamethystos/drivers/keyboard.hpp"
#include "opsiamethystos/drivers/mouse.hpp"
#include "opsiamethystos/graphics/panel/components/base_component.hpp"
#include "opsiamethystos/graphics/panel/components/identity.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/rectangle.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"
#include "shared/core/color.hpp"

#include <functional>
#include <string>
#include <string_view>

namespace Opsiamethystos {
	namespace Graphics {
		namespace Panel {
			namespace Components {
				namespace LowLevel {
					// A single-line text box: the user types and the text grows.
					//
					// This is a deliberately simple version. A text longer than the box is drawn past
					// its right edge (there is no scrolling or clipping yet), and there is no
					// selection or clipboard yet. Those are added in later versions.
					//
					// Cursor: the box keeps an editing position between two characters, as a byte
					// offset into the text. It is always on a character boundary, never inside a
					// multi-byte character, so it can never split one. Typing inserts at the cursor,
					// Backspace deletes the character before it, Delete the one after it, and the
					// Left, Right, Home and End keys move it. A click inside the box places it at the
					// character boundary closest to the click. While the box has focus the cursor is
					// drawn as a vertical line, placed by measuring the text before it.
					//
					// Focus: the box receives the keyboard only while it has focus. A click inside it
					// gives it focus and a click anywhere else takes the focus away. Each box decides
					// this alone, by looking at the click, so there is no central owner of the focus.
					// That is enough for any number of boxes, but it cannot give the focus to a box
					// without a click (for example with the Tab key) and it knows nothing about boxes
					// that overlap. The focused box is drawn with a border.
					//
					// The keyboard and the mouse are passed in as sources instead of being read from
					// Raylib directly, so that tests can type and click for the component. See the
					// keyboard driver for why.
					//
					// The text is always well-formed UTF-8, and a character is always removed as a
					// whole, never as one byte of a multi-byte character such as "ã".
					class TextInput : public Components::BaseComponent<Components::ComponentType::TEXT_INPUT> {
						private:

							// The box itself: it draws the background, holds the bounds and accepts slots.
							Rectangle                                                                background_;
							std::string                                                              text_;
							std::size_t                                                              cursor_ = 0;
							Drivers::Keyboard::Source                                                keyboard_;
							Drivers::Mouse::Source                                                   mouse_;
							KShared::Colors::Color                                                   text_color_;
							GreaterThanZeroValue<int>                                                font_size_;
							std::function<Drivers::Font::TextMeasurement(std::string_view, int32_t)> measure_;
							bool                                                                     focused_ = false;

							// The box in screen coordinates: the bounds are relative to the panel and
							// the mouse is not, so the panel origin is added before comparing them.
							[[nodiscard]]
							Math::Geometry::Rectangle screen_bounds(const Math::Geometry::Position &origin) const;

							// Gives or takes the focus when the left button went down in this frame, and
							// places the cursor when that click was inside the box.
							void update_focus(const Math::Geometry::Position &origin);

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

							// Throws std::invalid_argument when `keyboard`, `mouse` or `measure` is missing a
							// function that this component uses. It fails here, naming the function,
							// instead of with an unrelated error inside the render loop. The box starts
							// without focus.
							//
							// `measure` gives the width of a piece of text, to place the cursor. It
							// defaults to the one that matches the Raylib drawing; tests pass their own so
							// that widths are exact numbers, the same way Text does.
							TextInput(const Math::Geometry::Rectangle &bounds,
									  const KShared::Colors::Color    &background_color,
									  const KShared::Colors::Color    &text_color,
									  GreaterThanZeroValue<int>        font_size,
									  Drivers::Keyboard::Source        keyboard,
									  Drivers::Mouse::Source           mouse,
									  std::function<Drivers::Font::TextMeasurement(std::string_view, int32_t)> measure =
										  Drivers::Font::measure_text);

							[[nodiscard]]
							Math::Geometry::Rectangle get_bounds() const {
								return background_.get_bounds();
							}

							[[nodiscard]]
							const std::string &get_text() const noexcept {
								return text_;
							}

							// The cursor, as a byte offset into get_text(): 0 is before the first
							// character and get_text().size() is after the last. Always a boundary.
							[[nodiscard]]
							std::size_t get_cursor() const noexcept {
								return cursor_;
							}

							// The horizontal position of the cursor, in the same coordinates as
							// get_bounds() (relative to the panel): the left edge of the box, plus the
							// padding, plus the measured width of the text before the cursor.
							[[nodiscard]]
							float cursor_x() const;

							// Replaces the text and puts the cursor at its end. Throws
							// std::invalid_argument when `text` is not well-formed UTF-8, and then keeps
							// the previous text and cursor: a malformed string would let the cursor stop
							// inside a character.
							void set_text(std::string text);

							// The box has a fixed size, so any slot is accepted. The text does not
							// change the size of the box.
							bool set_slot(const Math::Geometry::Rectangle &slot) {
								return background_.set_slot(slot);
							}

							[[nodiscard]]
							bool is_focused() const noexcept {
								return focused_;
							}

							// Updates the focus from the mouse and, when the box has focus, the text from
							// the keyboard. `origin` is the position of the panel the box is in.
							//
							// Without focus the keyboard is not read at all: reading the typed characters
							// takes them out of a queue, so an unfocused box would steal them from the
							// one that has focus. For the same reason, gaining focus discards the
							// characters typed while nothing had focus; Raylib keeps them queued and
							// they would otherwise appear all at once.
							//
							// With focus, a frame is applied in this order: everything typed since the
							// last call is inserted at the cursor, in order; then the cursor moves (Left,
							// Right, Home, End); then Backspace and Delete remove characters. So a frame
							// that types and presses Backspace removes the character that was just typed.
							// Several characters can arrive in one frame, so all of them are read.
							void handle_input(const Math::Geometry::Position &origin);

							// Draws the box and the text, and a border while the box has focus. The text
							// starts at the left edge of the box and is vertically centered.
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
