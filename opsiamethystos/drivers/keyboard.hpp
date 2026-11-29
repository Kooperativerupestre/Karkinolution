#pragma once

#include <cstdint>
#include <functional>
#include <optional>

namespace Opsiamethystos {
	namespace Drivers {
		// Keyboard input for components.
		//
		// The mouse driver is a set of free functions that call Raylib directly, so nothing
		// that reads the mouse can be tested without a window and a real mouse. A text box is
		// the opposite case: almost all of its logic (typing, deleting, moving a cursor)
		// depends on the keyboard, and that logic needs tests. So the keyboard is not read
		// through free functions. A component receives a Keyboard::Source, a small set of
		// functions it asks for input. In the application the Source reads Raylib; in a test
		// it returns scripted input.
		namespace Keyboard {
			// The keys a component can ask about. Typed characters do not need a key here, they
			// come through Source::typed_character. A key is listed only when a feature needs it.
			enum class Key : uint8_t {
				// Deletes the character before the cursor.
				BACKSPACE,
				// Deletes the character after the cursor. Not called DELETE because that name is a
				// macro in the Windows headers.
				DELETE_FORWARD,
				// Both the main Enter key and the one on the numeric keypad.
				ENTER,
				// Note: Raylib closes the window when Escape is pressed unless the application
				// calls SetExitKey(KEY_NULL) once the window is open.
				ESCAPE,
				LEFT,
				RIGHT,
				HOME,
				END
			};

			// Where keyboard input comes from. Every function must be set before use.
			struct Source {
					// The next character the user typed since the last call, as a Unicode code
					// point, or nothing when none is left.
					//
					// This is a queue: each call takes one character out of it, in typing order.
					// Whoever reads it first takes the characters away from everyone else, so
					// only the component that should receive the typing may call it.
					std::function<std::optional<char32_t>()> typed_character;

					// Whether `key` was pressed in this frame, or repeated by the operating system
					// while it is held down. Holding Backspace therefore deletes one character per
					// repeat. Unlike typed_character this is not a queue: every call in the same
					// frame gives the same answer, so any number of readers may ask.
					std::function<bool(Key)> key_pressed;
			};

			// The real keyboard, read through Raylib. Needs the window to be open.
			[[nodiscard]] Source raylib_source();
		} // namespace Keyboard
	} // namespace Drivers
} // namespace Opsiamethystos
