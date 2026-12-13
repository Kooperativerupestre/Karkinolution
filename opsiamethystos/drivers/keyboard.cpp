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
						case Key::UP:
							return pressed_or_repeated(KEY_UP);
						case Key::DOWN:
							return pressed_or_repeated(KEY_DOWN);
						case Key::HOME:
							return pressed_or_repeated(KEY_HOME);
						case Key::END:
							return pressed_or_repeated(KEY_END);
						case Key::A:
							return pressed_or_repeated(KEY_A);
						case Key::C:
							return pressed_or_repeated(KEY_C);
						case Key::V:
							return pressed_or_repeated(KEY_V);
						case Key::X:
							return pressed_or_repeated(KEY_X);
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

				// Either side of the keyboard counts as the modifier.
				bool is_shift_down() {
					return IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
				}

				bool is_control_down() {
					return IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
				}

				std::optional<std::string> clipboard() {
					// GetClipboardText can return a null pointer, for example when the clipboard
					// holds an image instead of text. When it returns text, the pointer belongs to
					// the windowing library and its next clipboard call may overwrite it, so the
					// text is copied right away.
					const char* const text = GetClipboardText();
					if (text == nullptr) {
						return std::nullopt;
					}
					return std::string{text};
				}

				void set_clipboard(const std::string_view text) {
					// SetClipboardText needs a NUL-terminated string and a string_view is not
					// guaranteed to be one, so it is copied into a std::string first. That copy
					// is also why an embedded NUL character cuts the text.
					const std::string terminated{text};
					SetClipboardText(terminated.c_str());
				}
			} // namespace

			Source raylib_source() {
				return Source{.typed_character    = next_typed_character,
							  .key_pressed        = is_pressed,
							  .shift_down         = is_shift_down,
							  .control_down       = is_control_down,
							  .clipboard_text     = clipboard,
							  .set_clipboard_text = set_clipboard};
			}
		} // namespace Keyboard
	} // namespace Drivers
} // namespace Opsiamethystos
