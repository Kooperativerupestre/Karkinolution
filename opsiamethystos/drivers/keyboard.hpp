#pragma once

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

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
				UP,
				DOWN,
				HOME,
				END,
				// The letter keys that text editing shortcuts use together with Control: select
				// all, copy, paste and cut. They are physical keys, so the shortcut works the
				// same on any keyboard layout.
				A,
				C,
				V,
				X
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

					// Whether either Shift key is held down right now. Modifiers are a state, not an
					// event: this stays true for as long as the key is held. Shift extends a
					// selection when combined with the arrows, Home and End.
					std::function<bool()> shift_down;

					// Whether either Control key is held down right now, for the shortcuts that
					// combine it with Key::A, C, V and X. The Command key of macOS is not included.
					//
					// Do not use this to discard typed characters. On Windows the AltGr key counts as
					// Control plus Alt, so it is "down" while the user types characters that need it,
					// such as "/" and "?" on a Brazilian ABNT2 keyboard. Raylib already does not
					// queue a typed character for a Control shortcut.
					std::function<bool()> control_down;

					// The text on the system clipboard, or nothing when there is none: the clipboard
					// is empty or holds something that is not text, such as an image.
					//
					// The text is returned exactly as the system holds it. It may NOT be valid
					// UTF-8, because other programs put whatever they like on the clipboard, so
					// check it with Components::Utf8::is_valid before using it. The driver does not
					// do that itself because drivers must not depend on components.
					//
					// Call it only when the user asks to paste, not every frame: it asks the
					// operating system each time and has no size limit, so the caller decides what
					// to do with a very large text. Like every Raylib window call, it must run on
					// the thread that owns the window.
					std::function<std::optional<std::string>()> clipboard_text;

					// Replaces the system clipboard with `text`. Raylib takes a C string, so the
					// text is cut at its first NUL character, and it reports no failure.
					std::function<void(std::string_view)> set_clipboard_text;
			};

			// The real keyboard, read through Raylib. Needs the window to be open.
			[[nodiscard]] Source raylib_source();
		} // namespace Keyboard
	} // namespace Drivers
} // namespace Opsiamethystos
