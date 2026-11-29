#include <cstddef>
#include <gtest/gtest.h>
#include <opsiamethystos/graphics/panel/components/utf8.hpp>
#include <stdexcept>
#include <string>
#include <vector>

namespace Utf8 = Opsiamethystos::Graphics::Panel::Components::Utf8;

namespace {
	// "a", "ã" (2 bytes), "€" (3 bytes), a grinning face (4 bytes), "b".
	// Character boundaries are at byte offsets 0, 1, 3, 6, 10 and 11.
	const std::string mixed = "a"
							  "\xC3\xA3"
							  "\xE2\x82\xAC"
							  "\xF0\x9F\x98\x80"
							  "b";
} // namespace

TEST(GuiUtf8, EncodeUsesTheShortestFormForEachRange) {
	EXPECT_EQ(Utf8::encode(U'A'), "A");
	EXPECT_EQ(Utf8::encode(0x7F), "\x7F");
	EXPECT_EQ(Utf8::encode(0x80), "\xC2\x80");
	EXPECT_EQ(Utf8::encode(0xE3), "\xC3\xA3");
	EXPECT_EQ(Utf8::encode(0x7FF), "\xDF\xBF");
	EXPECT_EQ(Utf8::encode(0x800), "\xE0\xA0\x80");
	EXPECT_EQ(Utf8::encode(0x20AC), "\xE2\x82\xAC");
	EXPECT_EQ(Utf8::encode(0xFFFF), "\xEF\xBF\xBF");
	EXPECT_EQ(Utf8::encode(0x10000), "\xF0\x90\x80\x80");
	EXPECT_EQ(Utf8::encode(0x10FFFF), "\xF4\x8F\xBF\xBF");
}

TEST(GuiUtf8, EncodeRejectsSurrogatesAndValuesPastTheLastCodepoint) {
	EXPECT_THROW(static_cast<void>(Utf8::encode(0xD800)), std::invalid_argument);
	EXPECT_THROW(static_cast<void>(Utf8::encode(0xDFFF)), std::invalid_argument);
	EXPECT_THROW(static_cast<void>(Utf8::encode(0x110000)), std::invalid_argument);
	EXPECT_NO_THROW(static_cast<void>(Utf8::encode(0xD7FF)));
	EXPECT_NO_THROW(static_cast<void>(Utf8::encode(0xE000)));
}

// Whatever the encoder produces must be accepted by the validator and be exactly one character.
TEST(GuiUtf8, EveryEncodedScalarValueIsValidAndOneCharacter) {
	for (char32_t codepoint = 0; codepoint <= 0x10FFFF; codepoint += 13) {
		if (codepoint >= 0xD800 && codepoint <= 0xDFFF) {
			continue;
		}
		const auto encoded = Utf8::encode(codepoint);

		ASSERT_TRUE(Utf8::is_valid(encoded)) << "U+" << std::hex << static_cast<unsigned>(codepoint);
		EXPECT_EQ(Utf8::next_boundary(encoded, 0), encoded.size());
		EXPECT_EQ(Utf8::previous_boundary(encoded, encoded.size()), 0U);
	}
}

TEST(GuiUtf8, IsValidAcceptsWellFormedText) {
	EXPECT_TRUE(Utf8::is_valid(""));
	EXPECT_TRUE(Utf8::is_valid("plain ascii"));
	EXPECT_TRUE(Utf8::is_valid(mixed));
}

TEST(GuiUtf8, IsValidRejectsMalformedText) {
	const std::vector<std::string> malformed{
		"\x80",             // lone continuation byte
		"\xC3",             // truncated two-byte sequence
		"ab\xE2\x82",       // truncated at the end of the text
		"\xC0\x80",         // overlong NUL
		"\xC1\xBF",         // overlong two-byte form
		"\xE0\x80\x80",     // overlong three-byte form
		"\xF0\x80\x80\x80", // overlong four-byte form
		"\xED\xA0\x80",     // surrogate U+D800
		"\xF4\x90\x80\x80", // above U+10FFFF
		"\xF5\x80\x80\x80", // lead byte that no valid sequence uses
		"\xFF",             // never a valid byte
		"\xE2\x28\xA1",     // continuation byte replaced by ASCII
	};

	for (const auto &text : malformed) {
		EXPECT_FALSE(Utf8::is_valid(text))
			<< "bytes: " << text.size() << " first " << static_cast<int>(static_cast<unsigned char>(text[0]));
	}
}

TEST(GuiUtf8, BoundariesWalkWholeCharactersInBothDirections) {
	const std::vector<std::size_t> expected{0, 1, 3, 6, 10, 11};

	std::vector<std::size_t> forward{0};
	while (forward.back() < mixed.size()) {
		forward.push_back(Utf8::next_boundary(mixed, forward.back()));
	}
	std::vector<std::size_t> backward{mixed.size()};
	while (backward.back() > 0) {
		backward.push_back(Utf8::previous_boundary(mixed, backward.back()));
	}

	EXPECT_EQ(forward, expected);
	EXPECT_EQ(std::vector<std::size_t>(backward.rbegin(), backward.rend()), expected);
	EXPECT_EQ(Utf8::next_boundary(mixed, mixed.size()), mixed.size());
	EXPECT_EQ(Utf8::previous_boundary(mixed, 0), 0U);
}

TEST(GuiUtf8, OffsetsInsideACharacterOrPastTheEndAreNotBoundaries) {
	for (const std::size_t offset : {2U, 4U, 5U, 7U, 8U, 9U, 12U}) {
		EXPECT_FALSE(Utf8::is_boundary(mixed, offset)) << offset;
		EXPECT_THROW(static_cast<void>(Utf8::next_boundary(mixed, offset)), std::invalid_argument) << offset;
		EXPECT_THROW(static_cast<void>(Utf8::previous_boundary(mixed, offset)), std::invalid_argument) << offset;
	}
}

TEST(GuiUtf8, EmptyTextOnlyHasTheZeroBoundary) {
	EXPECT_TRUE(Utf8::is_boundary("", 0));
	EXPECT_FALSE(Utf8::is_boundary("", 1));
	EXPECT_EQ(Utf8::next_boundary("", 0), 0U);
	EXPECT_EQ(Utf8::previous_boundary("", 0), 0U);
}
