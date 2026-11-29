#pragma once

#include "opsiamethystos/drivers/keyboard.hpp"
#include "opsiamethystos/drivers/mouse.hpp"
#include "opsiamethystos/graphics/panel/components/base_component.hpp"
#include "opsiamethystos/graphics/panel/components/identity.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/rectangle.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"
#include "shared/core/color.hpp"

#include <string>

namespace Opsiamethystos {
	namespace Graphics {
		namespace Panel {
			namespace Components {
				namespace LowLevel {
					// A single-line text box: the user types and the text grows.
					//
					// This is a deliberately simple version. It only adds characters at the end and
					// deletes from the end (there is no cursor yet), and a text longer than the box is
					// drawn past its right edge (there is no scrolling or clipping yet). A cursor,
					// selection and the clipboard are added in later versions.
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
							Rectangle                 background_;
							std::string               text_;
							Drivers::Keyboard::Source keyboard_;
							Drivers::Mouse::Source    mouse_;
							KShared::Colors::Color    text_color_;
							GreaterThanZeroValue<int> font_size_;
							bool                      focused_ = false;

							// The box in screen coordinates: the bounds are relative to the panel and
							// the mouse is not, so the panel origin is added before comparing them.
							[[nodiscard]]
							Math::Geometry::Rectangle screen_bounds(const Math::Geometry::Position &origin) const;

							// Gives or takes the focus when the left button went down in this frame.
							void update_focus(const Math::Geometry::Position &origin);

						public:

							// Throws std::invalid_argument when `keyboard` or `mouse` is missing a function
							// that this component uses. It fails here, naming the function, instead of
							// with an unrelated error inside the render loop. The box starts without focus.
							TextInput(const Math::Geometry::Rectangle &bounds,
									  const KShared::Colors::Color    &background_color,
									  const KShared::Colors::Color    &text_color,
									  GreaterThanZeroValue<int>        font_size,
									  Drivers::Keyboard::Source        keyboard,
									  Drivers::Mouse::Source           mouse);

							[[nodiscard]]
							Math::Geometry::Rectangle get_bounds() const {
								return background_.get_bounds();
							}

							[[nodiscard]]
							const std::string &get_text() const noexcept {
								return text_;
							}

							// Replaces the text. Throws std::invalid_argument when `text` is not
							// well-formed UTF-8, and then keeps the previous text: a malformed string
							// would let a later deletion cut a character in half.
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
							// With focus, everything typed since the last call is added first, in order,
							// and then Backspace is applied, so a frame that has both removes the
							// character that was just typed. Several characters can arrive in one frame,
							// so all of them are read.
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
