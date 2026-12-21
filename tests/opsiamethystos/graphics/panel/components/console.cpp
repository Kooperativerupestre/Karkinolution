#include <gtest/gtest.h>
#include <limits>
#include <opsiamethystos/drivers/font.hpp>
#include <opsiamethystos/graphics/panel/components/medium_level/console.hpp>
#include <opsiamethystos/graphics/panel/components/utf8.hpp>
#include <opsiamethystos/math/geometry/geometry.hpp>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace Geometry    = Opsiamethystos::Math::Geometry;
namespace Components  = Opsiamethystos::Graphics::Panel::Components;
namespace MediumLevel = Components::MediumLevel;

TEST(Console, StartsEmpty) {
	const MediumLevel::Console console{
		Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{200}, Geometry::Height{100}}};

	EXPECT_TRUE(console.get_lines().empty());
	EXPECT_EQ(console.line_count(), 0U);
}

TEST(Console, AppendsLinesInOrderAndReportsTheirCount) {
	MediumLevel::Console console{
		Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{200}, Geometry::Height{100}}};

	console.append_line("first");
	console.append_line("second");

	ASSERT_EQ(console.line_count(), 2U);
	EXPECT_EQ(console.get_lines(), (std::vector<std::string>{"first", "second"}));
}

TEST(Console, CountsPartiallyVisibleRowsButNeverExceedsTheAvailableRows) {
	MediumLevel::Console console{Geometry::Rectangle{Geometry::Position{0, 0},
													 Geometry::Width{200},
													 Geometry::Height{2 * MediumLevel::Console::FONT_SIZE}},
								 [](const std::string_view, const int32_t) {
									 return Opsiamethystos::Drivers::Font::TextMeasurement{10.0F, 20.0F};
								 }};
	console.append_line("first");
	console.append_line("second");
	console.append_line("third");

	EXPECT_EQ(console.visible_line_count(), 2U);

	ASSERT_TRUE(console.set_slot(Geometry::Rectangle{Geometry::Position{0, 0},
													 Geometry::Width{200},
													 Geometry::Height{2 * MediumLevel::Console::FONT_SIZE + 1}}));
	EXPECT_EQ(console.visible_line_count(), 3U);

	ASSERT_TRUE(
		console.set_slot(Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{200}, Geometry::Height{100}}));
	EXPECT_EQ(console.visible_line_count(), 3U);
}

TEST(Console, WrapsLogicalLinesAtTheLargestCharacterPrefixThatFits) {
	MediumLevel::Console console{
		Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{20}, Geometry::Height{100}},
		[](const std::string_view text, const int32_t) {
			return Opsiamethystos::Drivers::Font::TextMeasurement{static_cast<float>(text.size() * 10U), 20.0F};
		}};

	console.append_line("abcde");

	EXPECT_EQ(console.get_lines(), (std::vector<std::string>{"abcde"}));
	EXPECT_EQ(console.get_visual_lines(), (std::vector<std::string>{"ab", "cd", "e"}));
}

TEST(Console, WrapsOnlyAtUtf8CharacterBoundaries) {
	MediumLevel::Console console{
		Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{20}, Geometry::Height{100}},
		[](const std::string_view text, const int32_t) {
			std::size_t characters = 0;
			for (std::size_t offset = 0; offset < text.size(); ++characters) {
				offset = Components::Utf8::next_boundary(text, offset);
			}
			return Opsiamethystos::Drivers::Font::TextMeasurement{static_cast<float>(characters * 10U), 20.0F};
		}};
	const std::string logical_line{"a\xc3\xa9\xe6\xb0\xb4\xf0\x9f\x99\x82"
								   "b"};

	console.append_line(logical_line);

	EXPECT_EQ(console.get_visual_lines(), (std::vector<std::string>{"a\xc3\xa9", "\xe6\xb0\xb4\xf0\x9f\x99\x82", "b"}));
	EXPECT_EQ(console.get_lines(), (std::vector<std::string>{logical_line}));
}

TEST(Console, PreservesEmptyLinesAndKeepsAnOversizedCharacterWhole) {
	MediumLevel::Console console{
		Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{1}, Geometry::Height{100}},
		[](const std::string_view, const int32_t) {
			return Opsiamethystos::Drivers::Font::TextMeasurement{10.0F, 20.0F};
		}};

	console.append_line("");
	console.append_line("\xc3\xa9");

	EXPECT_EQ(console.get_visual_lines(), (std::vector<std::string>{"", "\xc3\xa9"}));
}

TEST(Console, RejectsMalformedUtf8WithoutChangingLogicalLines) {
	MediumLevel::Console console{
		Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{100}}};

	EXPECT_THROW(console.append_line(std::string{"\xc3"}), std::invalid_argument);
	EXPECT_TRUE(console.get_lines().empty());
}

TEST(Console, ReflowsOnlyOnNewLinesUntilTheWidthChanges) {
	std::size_t          measurements = 0;
	MediumLevel::Console console{
		Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{20}, Geometry::Height{100}},
		[&measurements](const std::string_view text, const int32_t) {
			++measurements;
			return Opsiamethystos::Drivers::Font::TextMeasurement{static_cast<float>(text.size() * 10U), 20.0F};
		}};

	console.append_line("abc");
	EXPECT_EQ(console.get_visual_lines(), (std::vector<std::string>{"ab", "c"}));
	ASSERT_EQ(measurements, 4U);

	console.append_line("de");
	EXPECT_EQ(console.get_visual_lines(), (std::vector<std::string>{"ab", "c", "de"}));
	EXPECT_EQ(measurements, 6U);

	ASSERT_TRUE(
		console.set_slot(Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{30}, Geometry::Height{100}}));
	EXPECT_EQ(console.get_visual_lines(), (std::vector<std::string>{"abc", "de"}));
	EXPECT_EQ(measurements, 11U);
}

TEST(Console, RejectsAnEmptyMeasurementProvider) {
	const Geometry::Rectangle bounds{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{100}};

	EXPECT_THROW((MediumLevel::Console{bounds, MediumLevel::Console::TextMeasure{}}), std::invalid_argument);
}

TEST(Console, ReportsInvalidMeasurementInsteadOfPublishingAnIncompleteLayout) {
	MediumLevel::Console console{
		Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{100}},
		[](const std::string_view, const int32_t) {
			return Opsiamethystos::Drivers::Font::TextMeasurement{std::numeric_limits<float>::quiet_NaN(), 20.0F};
		}};
	console.append_line("line");

	EXPECT_THROW(static_cast<void>(console.get_visual_lines()), std::invalid_argument);
	EXPECT_EQ(console.get_lines(), (std::vector<std::string>{"line"}));
}
