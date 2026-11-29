#include "opsiamethystos/drivers/keyboard.hpp"

#include "raylib.h"

namespace Opsiamethystos {
	namespace Drivers {
		namespace Keyboard {
			Source raylib_source() {
				return Source{.typed_character = []() -> std::optional<char32_t> {
					// GetCharPressed returns the next queued character as a Unicode code point,
					// and 0 once the queue is empty. 0 is never a character the user typed.
					const int typed = GetCharPressed();
					if (typed == 0) {
						return std::nullopt;
					}
					return static_cast<char32_t>(typed);
				}};
			}
		} // namespace Keyboard
	} // namespace Drivers
} // namespace Opsiamethystos
