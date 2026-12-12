#pragma once

#include <cstdint>
#include <functional>
#include <opsiamethystos/math/geometry/geometry.hpp>

namespace Opsiamethystos {
	namespace Drivers {
		namespace Mouse {

			enum class Buttons : uint8_t {
				LEFT,
				RIGHT,
				MIDDLE
			};
			Math::Geometry::Position get_cursor_position();

			bool is_cursor_inside(const Math::Geometry::Position  &cursor_position,
								  const Math::Geometry::Rectangle &rectangle);
			bool is_cursor_inside(const Math::Geometry::Position &cursor_position,
								  const Math::Geometry::Circle   &circle);

			bool is_cursor_inside(const Math::Geometry::Rectangle &rectangle);
			bool is_cursor_inside(const Math::Geometry::Circle &circle);

			enum class ButtonEvents : uint8_t {
				IS_PRESSED,
				IS_NOT_PRESSED,
				WAS_RELEASED,
				WAS_PRESSED
			};

			bool is_pressed(Buttons button);
			bool is_not_pressed(Buttons button);
			bool was_released(Buttons button);
			bool was_pressed(Buttons button);

			ButtonEvents get_button_event(Buttons button);

			// Mouse input that tests can replace, for the components whose logic depends on
			// it, such as the focus of a text box. The free functions above call Raylib
			// directly and stay as they are for the components that already use them; see
			// Keyboard::Source for why an injectable source exists at all. Every function
			// must be set before use.
			struct Source {
					// Where the cursor is, in screen coordinates.
					std::function<Math::Geometry::Position()> cursor_position;

					// Whether `button` went down in this frame: true once per click, not while
					// the button is held. Like every Raylib call it has the same answer for every
					// caller in the same frame.
					std::function<bool(Buttons)> was_pressed;

					// Whether `button` is held down right now: true in the frame it went down and in
					// every frame while it stays down, unlike was_pressed. It is what tells a drag
					// from a click.
					std::function<bool(Buttons)> is_down;

					// The wheel movement reported in the current frame. Positive values move the
					// content upward and negative values move it downward.
					std::function<float()> wheel_move;
			};

			// The real mouse, read through Raylib. Needs the window to be open.
			[[nodiscard]] Source raylib_source();

		}; // namespace Mouse
	} // namespace Drivers
} // namespace Opsiamethystos
