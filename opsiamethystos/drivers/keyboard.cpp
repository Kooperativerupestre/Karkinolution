#include "opsiamethystos/drivers/keyboard.hpp"

#include "raylib.h"
#include "shared/functional/unreachable_or_throw.hpp"

namespace Opsiamethystos {
	namespace Drivers {
		namespace Keyboard {
			namespace {
				// Raylib reports the first press and the repeats while the key is held as two
				// different events. A component wants both, so they are joined here.
				bool pressed_or_repeated(const int raylib_key) {
					return IsKeyPressed(raylib_key) || IsKeyPressedRepeat(raylib_key);
				}

				bool is_pressed(const Key key) {
					switch (key) {
						case Key::BACKSPACE:
							return pressed_or_repeated(KEY_BACKSPACE);
						case Key::DELETE_FORWARD:
							return pressed_or_repeated(KEY_DELETE);
						case Key::ENTER:
							return pressed_or_repeated(KEY_ENTER) || pressed_or_repeated(KEY_KP_ENTER);
						case Key::ESCAPE:
							return pressed_or_repeated(KEY_ESCAPE);
						case Key::LEFT:
							return pressed_or_repeated(KEY_LEFT);
						case Key::RIGHT:
							return pressed_or_repeated(KEY_RIGHT);
						case Key::HOME:
							return pressed_or_repeated(KEY_HOME);
						case Key::END:
							return pressed_or_repeated(KEY_END);
					}
					KShared::Functional::unreachable_or_throw("Unknown keyboard key");
				}

				std::optional<char32_t> next_typed_character() {
					// GetCharPressed returns the next queued character as a Unicode code point, and 0
					// once the queue is empty. 0 is never a character the user typed.
					const int typed = GetCharPressed();
					if (typed == 0) {
						return std::nullopt;
					}
					return static_cast<char32_t>(typed);
				}
			} // namespace

			Source raylib_source() {
				return Source{.typed_character = next_typed_character, .key_pressed = is_pressed};
			}
		} // namespace Keyboard
	} // namespace Drivers
} // namespace Opsiamethystos
