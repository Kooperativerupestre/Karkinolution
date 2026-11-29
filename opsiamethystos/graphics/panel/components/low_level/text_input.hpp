#pragma once

#include "opsiamethystos/drivers/keyboard.hpp"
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
					// This is the first, deliberately simple version. It listens to the keyboard all
					// the time (there is no focus yet), it only adds characters at the end and deletes
					// from the end (there is no cursor yet), and a text longer than the box is drawn
					// past its right edge (there is no scrolling or clipping yet). Focus, a cursor,
					// selection and the clipboard are added in later versions.
					//
					// The keyboard is passed in as a Drivers::Keyboard::Source instead of being read
					// from Raylib directly, so that tests can type for the component. See the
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
							KShared::Colors::Color    text_color_;
							GreaterThanZeroValue<int> font_size_;

						public:

							// Throws std::invalid_argument when `keyboard` is missing a function that this
							// component uses (typed_character or key_pressed). It fails here, naming the
							// function, instead of with an unrelated error inside the render loop.
							TextInput(const Math::Geometry::Rectangle &bounds,
									  const KShared::Colors::Color    &background_color,
									  const KShared::Colors::Color    &text_color,
									  GreaterThanZeroValue<int>        font_size,
									  Drivers::Keyboard::Source        keyboard);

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

							// Reads the keyboard and updates the text. Everything typed since the last
							// call is added first, in order, and then Backspace is applied, so a frame
							// that has both removes the character that was just typed. Several
							// characters can arrive in one frame, so all of them are read.
							void handle_input();

							// Draws the box and the text. The text starts at the left edge of the box and
							// is vertically centered.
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
