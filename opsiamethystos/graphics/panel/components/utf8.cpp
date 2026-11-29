#include <cstdint>
#include <opsiamethystos/graphics/panel/components/utf8.hpp>
#include <stdexcept>

namespace Opsiamethystos {
	namespace Graphics {
		namespace Panel {
			namespace Components {
				namespace Utf8 {
					namespace {
						constexpr char32_t max_codepoint = 0x10FFFF;

						bool is_continuation(const char byte) noexcept {
							return (static_cast<unsigned char>(byte) & 0xC0U) == 0x80U;
						}

						bool is_surrogate(const char32_t codepoint) noexcept {
							return codepoint >= 0xD800 && codepoint <= 0xDFFF;
						}
					} // namespace

					std::string encode(const char32_t codepoint) {
						if (is_surrogate(codepoint) || codepoint > max_codepoint) {
							throw std::invalid_argument("not a Unicode scalar value");
						}

						std::string encoded;
						if (codepoint <= 0x7F) {
							encoded.push_back(static_cast<char>(codepoint));
						} else if (codepoint <= 0x7FF) {
							encoded.push_back(static_cast<char>(0xC0U | (codepoint >> 6U)));
							encoded.push_back(static_cast<char>(0x80U | (codepoint & 0x3FU)));
						} else if (codepoint <= 0xFFFF) {
							encoded.push_back(static_cast<char>(0xE0U | (codepoint >> 12U)));
							encoded.push_back(static_cast<char>(0x80U | ((codepoint >> 6U) & 0x3FU)));
							encoded.push_back(static_cast<char>(0x80U | (codepoint & 0x3FU)));
						} else {
							encoded.push_back(static_cast<char>(0xF0U | (codepoint >> 18U)));
							encoded.push_back(static_cast<char>(0x80U | ((codepoint >> 12U) & 0x3FU)));
							encoded.push_back(static_cast<char>(0x80U | ((codepoint >> 6U) & 0x3FU)));
							encoded.push_back(static_cast<char>(0x80U | (codepoint & 0x3FU)));
						}
						return encoded;
					}

					bool is_valid(const std::string_view text) noexcept {
						std::size_t index = 0;
						while (index < text.size()) {
							const auto lead = static_cast<unsigned char>(text[index]);

							// Each lead byte fixes the sequence length and, for the four lead bytes that
							// could otherwise encode an overlong form, a surrogate or a value past
							// U+10FFFF, the range the second byte may take.
							std::size_t length      = 0;
							unsigned    second_low  = 0x80U;
							unsigned    second_high = 0xBFU;
							if (lead <= 0x7F) {
								length = 1;
							} else if (lead >= 0xC2 && lead <= 0xDF) {
								length = 2;
							} else if (lead >= 0xE0 && lead <= 0xEF) {
								length = 3;
								if (lead == 0xE0) {
									second_low = 0xA0U;
								} else if (lead == 0xED) {
									second_high = 0x9FU;
								}
							} else if (lead >= 0xF0 && lead <= 0xF4) {
								length = 4;
								if (lead == 0xF0) {
									second_low = 0x90U;
								} else if (lead == 0xF4) {
									second_high = 0x8FU;
								}
							} else {
								return false;
							}

							if (index + length > text.size()) {
								return false;
							}
							if (length > 1) {
								const auto second = static_cast<unsigned char>(text[index + 1]);
								if (second < second_low || second > second_high) {
									return false;
								}
								for (std::size_t tail = 2; tail < length; ++tail) {
									if (!is_continuation(text[index + tail])) {
										return false;
									}
								}
							}
							index += length;
						}
						return true;
					}

					bool is_boundary(const std::string_view text, const std::size_t offset) noexcept {
						return offset == text.size() || (offset < text.size() && !is_continuation(text[offset]));
					}

					std::size_t next_boundary(const std::string_view text, const std::size_t offset) {
						if (!is_boundary(text, offset)) {
							throw std::invalid_argument("offset is not on a UTF-8 character boundary");
						}

						std::size_t next = offset;
						if (next < text.size()) {
							++next;
							while (next < text.size() && is_continuation(text[next])) {
								++next;
							}
						}
						return next;
					}

					std::size_t previous_boundary(const std::string_view text, const std::size_t offset) {
						if (!is_boundary(text, offset)) {
							throw std::invalid_argument("offset is not on a UTF-8 character boundary");
						}

						std::size_t previous = offset;
						if (previous > 0) {
							--previous;
							while (previous > 0 && is_continuation(text[previous])) {
								--previous;
							}
						}
						return previous;
					}
				} // namespace Utf8
			} // namespace Components
		} // namespace Panel
	} // namespace Graphics
} // namespace Opsiamethystos
