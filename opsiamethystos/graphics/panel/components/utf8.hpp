#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace Opsiamethystos {
	namespace Graphics {
		namespace Panel {
			namespace Components {
				// UTF-8 helpers for components that edit text. An editing position is a byte
				// offset into the text and must sit on a character boundary, otherwise a cursor
				// could split a multi-byte character such as "ã" and corrupt the string.
				//
				// next_boundary and previous_boundary assume `text` is well-formed UTF-8 and do
				// not re-validate it on every call. Check untrusted text with is_valid first.
				namespace Utf8 {
					// Encodes one Unicode scalar value. Throws std::invalid_argument for a
					// surrogate (U+D800 to U+DFFF) or a value above U+10FFFF.
					[[nodiscard]] std::string encode(char32_t codepoint);

					// True when `text` is well-formed UTF-8: no truncated sequence, no overlong
					// form, no surrogate and nothing above U+10FFFF.
					[[nodiscard]] bool is_valid(std::string_view text) noexcept;

					// True when `offset` is the start of a character or the end of the text.
					[[nodiscard]] bool is_boundary(std::string_view text, std::size_t offset) noexcept;

					// The boundary after the character that starts at `offset`; the end of the text
					// stays where it is. Throws std::invalid_argument when `offset` is not a boundary.
					[[nodiscard]] std::size_t next_boundary(std::string_view text, std::size_t offset);

					// The boundary before `offset`; the start of the text stays where it is. Throws
					// std::invalid_argument when `offset` is not a boundary.
					[[nodiscard]] std::size_t previous_boundary(std::string_view text, std::size_t offset);
				} // namespace Utf8
			} // namespace Components
		} // namespace Panel
	} // namespace Graphics
} // namespace Opsiamethystos
