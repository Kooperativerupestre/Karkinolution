#include <cstdint>
#include <deque>
#include <filesystem>
#include <functional>
#include <gtest/gtest.h>
#include <limits>
#include <opsiamethystos/drivers/font_manager.hpp>
#include <opsiamethystos/drivers/keyboard.hpp>
#include <opsiamethystos/drivers/mouse.hpp>
#include <opsiamethystos/graphics/panel/components/medium_level/console.hpp>
#include <opsiamethystos/graphics/panel/components/utf8.hpp>
#include <opsiamethystos/math/geometry/geometry.hpp>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace Geometry    = Opsiamethystos::Math::Geometry;
namespace Components  = Opsiamethystos::Graphics::Panel::Components;
namespace MediumLevel = Components::MediumLevel;
namespace Font        = Opsiamethystos::Drivers::Font;
namespace Keyboard    = Opsiamethystos::Drivers::Keyboard;
namespace Mouse       = Opsiamethystos::Drivers::Mouse;

namespace {
	using Measure        = std::function<Font::TextMeasurement(std::string_view, int32_t, float)>;
	using MouseSource    = Mouse::Source;
	using KeyboardSource = Keyboard::Source;

	struct ScriptedMouse {
			Geometry::Position cursor{0, 0};
			float              wheel        = 0.0F;
			bool               left_pressed = false;

			[[nodiscard]] MouseSource source() {
				return MouseSource{.cursor_position =
									   [this] {
										   return cursor;
									   },
								   .was_pressed =
									   [this](const Mouse::Buttons button) {
										   return button == Mouse::Buttons::LEFT && left_pressed;
									   },
								   .is_down =
									   [](const Opsiamethystos::Drivers::Mouse::Buttons) {
										   return false;
									   },
								   .wheel_move =
									   [this] {
										   return wheel;
									   }};
			}
	};

	struct ScriptedKeyboard {
			bool up_pressed   = false;
			bool down_pressed = false;

			[[nodiscard]] KeyboardSource source() {
				return KeyboardSource{.key_pressed = [this](const Keyboard::Key key) {
					return (key == Keyboard::Key::UP && up_pressed) || (key == Keyboard::Key::DOWN && down_pressed);
				}};
			}
	};

	Font::FontBackend make_font_backend(Measure measure) {
		return {.load =
					[](const std::filesystem::path &, const std::span<const int32_t>, const int32_t) {
						return Font::FontBackend::Handle{1};
					},
				.unload = [](const Font::FontBackend::Handle) {},
				.measure =
					[measure = std::move(measure)](const Font::FontBackend::Handle,
												   const std::string_view text,
												   const int32_t          font_size,
												   const float            spacing) {
						return measure(text, font_size, spacing);
					},
				.draw = [](const Font::FontBackend::Handle,
						   const std::string_view,
						   const Geometry::Position &,
						   const int32_t,
						   const float,
						   const KShared::Colors::Color &) {}};
	}

	class ConsoleTestFonts {
		public:

			Font::FontsManager manager;
			Font::FontId       font_id;

			explicit ConsoleTestFonts(Measure measure)
				: manager{make_font_backend(std::move(measure))}
				, font_id{manager.load("test-font", {}, 32)} {}

			[[nodiscard]] MediumLevel::Console
			create_console(const Geometry::Rectangle &bounds,
						   const std::size_t          max_line_count = MediumLevel::Console::DEFAULT_MAX_LINE_COUNT,
						   MouseSource                mouse          = Mouse::raylib_source(),
						   KeyboardSource             keyboard       = Keyboard::raylib_source()) const {
				return MediumLevel::Console{bounds,
											manager,
											MediumLevel::Console::Style{.font = font_id},
											max_line_count,
											std::move(mouse),
											std::move(keyboard)};
			}
	};

	Measure constant_width(const float width = 10.0F) {
		return [width](const std::string_view, const int32_t, const float) {
			return Font::TextMeasurement{width, 20.0F};
		};
	}
} // namespace

TEST(Console, StartsEmpty) {
	ConsoleTestFonts fonts{constant_width()};
	const auto       console = fonts.create_console(
        Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{200}, Geometry::Height{100}});

	EXPECT_TRUE(console.get_lines().empty());
	EXPECT_EQ(console.line_count(), 0U);
}

TEST(Console, AppendsLinesInOrderAndReportsTheirCount) {
	ConsoleTestFonts fonts{constant_width()};
	auto             console = fonts.create_console(
        Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{200}, Geometry::Height{100}});

	console.append_line("first");
	console.append_line("second");

	ASSERT_EQ(console.line_count(), 2U);
	EXPECT_EQ(console.get_lines(), (std::deque<std::string>{"first", "second"}));
}

TEST(Console, CountsPartiallyVisibleRowsButNeverExceedsTheAvailableRows) {
	ConsoleTestFonts fonts{constant_width()};
	auto             console = fonts.create_console(Geometry::Rectangle{Geometry::Position{0, 0},
                                                            Geometry::Width{200},
                                                            Geometry::Height{2 * MediumLevel::Console::FONT_SIZE}});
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
	ConsoleTestFonts fonts{[](const std::string_view text, const int32_t, const float) {
		return Font::TextMeasurement{static_cast<float>(text.size() * 10U), 20.0F};
	}};
	auto             console =
		fonts.create_console(Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{20}, Geometry::Height{100}});

	console.append_line("abcde");

	EXPECT_EQ(console.get_lines(), (std::deque<std::string>{"abcde"}));
	EXPECT_EQ(console.get_visual_lines(), (std::vector<std::string>{"ab", "cd", "e"}));
}

TEST(Console, WrapsOnlyAtUtf8CharacterBoundaries) {
	ConsoleTestFonts fonts{[](const std::string_view text, const int32_t, const float) {
		std::size_t characters = 0;
		for (std::size_t offset = 0; offset < text.size(); ++characters) {
			offset = Components::Utf8::next_boundary(text, offset);
		}
		return Font::TextMeasurement{static_cast<float>(characters * 10U), 20.0F};
	}};
	auto             console =
		fonts.create_console(Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{20}, Geometry::Height{100}});
	const std::string logical_line{"a\xc3\xa9\xe6\xb0\xb4\xf0\x9f\x99\x82"
								   "b"};

	console.append_line(logical_line);

	EXPECT_EQ(console.get_visual_lines(), (std::vector<std::string>{"a\xc3\xa9", "\xe6\xb0\xb4\xf0\x9f\x99\x82", "b"}));
	EXPECT_EQ(console.get_lines(), (std::deque<std::string>{logical_line}));
}

TEST(Console, PreservesEmptyLinesAndKeepsAnOversizedCharacterWhole) {
	ConsoleTestFonts fonts{constant_width()};
	auto             console =
		fonts.create_console(Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{1}, Geometry::Height{100}});

	console.append_line("");
	console.append_line("\xc3\xa9");

	EXPECT_EQ(console.get_visual_lines(), (std::vector<std::string>{"", "\xc3\xa9"}));
}

TEST(Console, RejectsMalformedUtf8WithoutChangingLogicalLines) {
	ConsoleTestFonts fonts{constant_width()};
	auto             console = fonts.create_console(
        Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{100}});

	EXPECT_THROW(console.append_line(std::string{"\xc3"}), std::invalid_argument);
	EXPECT_TRUE(console.get_lines().empty());
}

TEST(Console, ReflowsOnlyOnNewLinesUntilTheWidthChanges) {
	std::size_t      measurements = 0;
	ConsoleTestFonts fonts{[&measurements](const std::string_view text, const int32_t, const float) {
		++measurements;
		return Font::TextMeasurement{static_cast<float>(text.size() * 10U), 20.0F};
	}};
	auto             console =
		fonts.create_console(Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{20}, Geometry::Height{100}});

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

TEST(Console, StyleMetricsReflowTextAndLineSpacingControlsVisibleRows) {
	std::size_t      measurements = 0;
	ConsoleTestFonts fonts{[&measurements](const std::string_view text, const int32_t font_size, const float) {
		++measurements;
		return Font::TextMeasurement{static_cast<float>(text.size() * static_cast<std::size_t>(font_size)),
									 static_cast<float>(font_size)};
	}};
	auto             console =
		MediumLevel::Console{Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{40}, Geometry::Height{60}},
							 fonts.manager,
							 MediumLevel::Console::Style{.font = fonts.font_id}};
	console.append_line("abcd");
	console.append_line("abcd");
	console.append_line("abcd");
	console.append_line("abcd");
	EXPECT_EQ(console.get_visual_lines(), (std::vector<std::string>{"ab", "cd", "ab", "cd", "ab", "cd", "ab", "cd"}));
	ASSERT_EQ(console.visible_line_count(), 3U);
	const auto measurements_before_style_change = measurements;

	auto style           = console.get_style();
	style.font           = fonts.manager.load("alternate-test-font", {}, 32);
	style.font_size      = 10;
	style.line_spacing   = 10.0F;
	style.letter_spacing = 1.0F;
	console.set_style(style);

	EXPECT_EQ(console.get_visual_lines(), (std::vector<std::string>{"abcd", "abcd", "abcd", "abcd"}));
	EXPECT_EQ(console.visible_line_count(), 3U);
	EXPECT_GT(measurements, measurements_before_style_change);
	EXPECT_EQ(console.get_style().font, style.font);
	EXPECT_EQ(console.get_style().font_size, 10);
	EXPECT_EQ(console.get_style().letter_spacing, 1.0F);

	const auto measurements_after_metric_change = measurements;
	style.line_spacing                          = 0.0F;
	style.color                                 = KShared::Colors::Presets::Red;
	console.set_style(style);
	EXPECT_EQ(console.visible_line_count(), 4U);
	EXPECT_EQ(measurements, measurements_after_metric_change);
}

TEST(Console, UsesTheRaylibDefaultLetterSpacingForTheSelectedSize) {
	float            measured_spacing = 0.0F;
	ConsoleTestFonts fonts{[&measured_spacing](const std::string_view, const int32_t, const float spacing) {
		measured_spacing = spacing;
		return Font::TextMeasurement{10.0F, 20.0F};
	}};
	auto             console = fonts.create_console(
        Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{100}});
	console.append_line("text");
	static_cast<void>(console.get_visual_lines());

	EXPECT_EQ(measured_spacing, static_cast<float>(MediumLevel::Console::FONT_SIZE) / 10.0F);
}

TEST(Console, RejectsInvalidStylesWithoutReplacingTheCurrentStyle) {
	ConsoleTestFonts fonts{constant_width()};
	auto             console = fonts.create_console(
        Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{100}});
	const auto initial_style = console.get_style();

	auto invalid_font = initial_style;
	invalid_font.font = 0;
	EXPECT_THROW(console.set_style(invalid_font), std::invalid_argument);

	auto invalid_size      = initial_style;
	invalid_size.font_size = 0;
	EXPECT_THROW(console.set_style(invalid_size), std::invalid_argument);

	auto invalid_letter_spacing           = initial_style;
	invalid_letter_spacing.letter_spacing = std::numeric_limits<float>::infinity();
	EXPECT_THROW(console.set_style(invalid_letter_spacing), std::invalid_argument);

	auto invalid_line_spacing         = initial_style;
	invalid_line_spacing.line_spacing = -static_cast<float>(MediumLevel::Console::FONT_SIZE);
	EXPECT_THROW(console.set_style(invalid_line_spacing), std::invalid_argument);

	EXPECT_EQ(console.get_style().font, initial_style.font);
	EXPECT_EQ(console.get_style().font_size, initial_style.font_size);
}

TEST(Console, ReportsInvalidFontMeasurementsWithoutPublishingAnIncompleteLayout) {
	ConsoleTestFonts fonts{[](const std::string_view, const int32_t, const float) {
		return Font::TextMeasurement{std::numeric_limits<float>::quiet_NaN(), 20.0F};
	}};
	auto             console = fonts.create_console(
        Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{100}});
	console.append_line("line");

	EXPECT_THROW(static_cast<void>(console.get_visual_lines()), std::invalid_argument);
	EXPECT_EQ(console.get_lines(), (std::deque<std::string>{"line"}));
}

TEST(Console, RemovesFrontAndBackByLogicalLineAndClampsOversizedCounts) {
	ConsoleTestFonts fonts{[](const std::string_view text, const int32_t, const float) {
		return Font::TextMeasurement{static_cast<float>(text.size() * 10U), 20.0F};
	}};
	auto             console =
		fonts.create_console(Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{20}, Geometry::Height{100}});
	console.append_line("abcd");
	console.append_line("xy");
	console.append_line("z");
	ASSERT_EQ(console.get_visual_lines(), (std::vector<std::string>{"ab", "cd", "xy", "z"}));

	console.remove_front(1);
	EXPECT_EQ(console.get_lines(), (std::deque<std::string>{"xy", "z"}));
	EXPECT_EQ(console.get_visual_lines(), (std::vector<std::string>{"xy", "z"}));

	console.remove_back(1);
	EXPECT_EQ(console.get_lines(), (std::deque<std::string>{"xy"}));
	console.remove_front(0);
	EXPECT_EQ(console.get_lines(), (std::deque<std::string>{"xy"}));

	console.remove_back(std::numeric_limits<std::size_t>::max());
	EXPECT_TRUE(console.get_lines().empty());
	EXPECT_TRUE(console.get_visual_lines().empty());
}

TEST(Console, RemovingLinesWhileLayoutIsDirtyRebuildsOnlyRetainedText) {
	ConsoleTestFonts fonts{[](const std::string_view text, const int32_t, const float) {
		return Font::TextMeasurement{static_cast<float>(text.size() * 10U), 20.0F};
	}};
	auto             console =
		fonts.create_console(Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{20}, Geometry::Height{100}});
	console.append_line("remove me");
	console.append_line("stay");
	ASSERT_TRUE(
		console.set_slot(Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{40}, Geometry::Height{100}}));

	console.remove_front(1);

	EXPECT_EQ(console.get_lines(), (std::deque<std::string>{"stay"}));
	EXPECT_EQ(console.get_visual_lines(), (std::vector<std::string>{"stay"}));
}

TEST(Console, ClearDropsLogicalAndVisualLinesAndAllowsAppendingAgain) {
	ConsoleTestFonts fonts{constant_width()};
	auto             console =
		fonts.create_console(Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{100}},
							 2);
	console.append_line("first");
	console.append_line("second");
	static_cast<void>(console.get_visual_lines());

	console.clear();

	EXPECT_TRUE(console.get_lines().empty());
	EXPECT_TRUE(console.get_visual_lines().empty());
	EXPECT_EQ(console.max_line_count(), 2U);
	console.append_line("after clear");
	EXPECT_EQ(console.get_lines(), (std::deque<std::string>{"after clear"}));
}

TEST(Console, CapacityKeepsNewestLogicalLinesAndTrimsImmediatelyWhenReduced) {
	ConsoleTestFonts fonts{constant_width()};
	auto             console =
		fonts.create_console(Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{100}},
							 3);
	EXPECT_EQ(MediumLevel::Console::DEFAULT_MAX_LINE_COUNT, 5000U);

	console.append_line("one");
	console.append_line("two");
	console.append_line("three");
	static_cast<void>(console.get_visual_lines());
	console.append_line("four");

	EXPECT_EQ(console.get_lines(), (std::deque<std::string>{"two", "three", "four"}));
	EXPECT_EQ(console.get_visual_lines(), (std::vector<std::string>{"two", "three", "four"}));

	console.set_max_line_count(2);
	EXPECT_EQ(console.max_line_count(), 2U);
	EXPECT_EQ(console.get_lines(), (std::deque<std::string>{"three", "four"}));
}

TEST(Console, ZeroCapacityIsRejectedWithoutChangingCapacityOrLines) {
	ConsoleTestFonts fonts{constant_width()};
	auto             console =
		fonts.create_console(Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{100}},
							 2);
	console.append_line("first");
	console.append_line("second");

	EXPECT_THROW(console.set_max_line_count(0), std::invalid_argument);
	EXPECT_EQ(console.max_line_count(), 2U);
	EXPECT_EQ(console.get_lines(), (std::deque<std::string>{"first", "second"}));
	EXPECT_THROW((MediumLevel::Console{
					 Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{100}},
					 fonts.manager,
					 MediumLevel::Console::Style{.font = fonts.font_id},
					 0}),
				 std::invalid_argument);
}

TEST(Console, FailedAppendKeepsLogicalAndVisualCachesInSync) {
	bool             reject_measurement = false;
	ConsoleTestFonts fonts{[&reject_measurement](const std::string_view, const int32_t, const float) {
		if (reject_measurement) {
			return Font::TextMeasurement{std::numeric_limits<float>::quiet_NaN(), 20.0F};
		}
		return Font::TextMeasurement{10.0F, 20.0F};
	}};
	auto             console = fonts.create_console(
        Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{100}});
	console.append_line("kept");
	ASSERT_EQ(console.get_visual_lines(), (std::vector<std::string>{"kept"}));
	reject_measurement = true;

	EXPECT_THROW(console.append_line("rejected"), std::invalid_argument);

	EXPECT_EQ(console.get_lines(), (std::deque<std::string>{"kept"}));
	EXPECT_EQ(console.get_visual_lines(), (std::vector<std::string>{"kept"}));
}

TEST(Console, WheelScrollsOneVisualRowPerUnitAndKeepsFractionalMovement) {
	ConsoleTestFonts fonts{constant_width()};
	ScriptedMouse    mouse;
	auto             console = fonts.create_console(
        Geometry::Rectangle{Geometry::Position{10, 20}, Geometry::Width{100}, Geometry::Height{40}},
        MediumLevel::Console::DEFAULT_MAX_LINE_COUNT,
        mouse.source());
	for (int line = 0; line < 8; ++line) {
		console.append_line("line");
	}
	mouse.cursor = {115, 225};
	mouse.wheel  = 100.0F;
	console.handle_input({100, 200});
	ASSERT_FLOAT_EQ(console.get_scroll_offset(), 0.0F);

	mouse.wheel = -1.0F;
	console.handle_input({100, 200});
	EXPECT_FLOAT_EQ(console.get_scroll_offset(), 1.0F);

	mouse.wheel = 0.5F;
	console.handle_input({100, 200});
	EXPECT_FLOAT_EQ(console.get_scroll_offset(), 0.5F);
}

TEST(Console, WheelScrollRequiresCursorInsideScreenSpaceBoundsAndClampsAtBothEnds) {
	ConsoleTestFonts fonts{constant_width()};
	ScriptedMouse    mouse;
	auto             console = fonts.create_console(
        Geometry::Rectangle{Geometry::Position{10, 20}, Geometry::Width{100}, Geometry::Height{40}},
        MediumLevel::Console::DEFAULT_MAX_LINE_COUNT,
        mouse.source());
	for (int line = 0; line < 8; ++line) {
		console.append_line("line");
	}

	mouse.cursor = {110, 220};
	mouse.wheel  = 100.0F;
	console.handle_input({100, 200});
	ASSERT_FLOAT_EQ(console.get_scroll_offset(), 0.0F);

	mouse.cursor = {500, 500};
	mouse.wheel  = -100.0F;
	console.handle_input({100, 200});
	EXPECT_FLOAT_EQ(console.get_scroll_offset(), 0.0F);

	mouse.cursor = {110, 220};
	console.handle_input({100, 200});
	EXPECT_FLOAT_EQ(console.get_scroll_offset(), 6.0F);

	mouse.wheel = 100.0F;
	console.handle_input({100, 200});
	EXPECT_FLOAT_EQ(console.get_scroll_offset(), 0.0F);
}

TEST(Console, BottomClampKeepsTheLastPartiallyVisibleVisualRowAtTheViewportEdge) {
	ConsoleTestFonts fonts{constant_width()};
	ScriptedMouse    mouse;
	auto             console =
		fonts.create_console(Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{50}},
							 MediumLevel::Console::DEFAULT_MAX_LINE_COUNT,
							 mouse.source());
	for (int line = 0; line < 8; ++line) {
		console.append_line("line");
	}
	mouse.cursor = {5, 5};
	mouse.wheel  = -100.0F;
	console.handle_input({0, 0});

	EXPECT_FLOAT_EQ(console.get_scroll_offset(), 5.5F);
}

TEST(Console, FrontRemovalAdjustsTheOffsetByRemovedVisualRows) {
	ConsoleTestFonts fonts{[](const std::string_view text, const int32_t, const float) {
		return Font::TextMeasurement{static_cast<float>(text.size() * 10U), 20.0F};
	}};
	ScriptedMouse    mouse;
	auto             console =
		MediumLevel::Console{Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{20}, Geometry::Height{40}},
							 fonts.manager,
							 MediumLevel::Console::Style{.font = fonts.font_id},
							 MediumLevel::Console::DEFAULT_MAX_LINE_COUNT,
							 mouse.source()};
	console.append_line("abcd");
	for (int line = 0; line < 4; ++line) {
		console.append_line("xy");
	}
	mouse.cursor = {5, 5};
	mouse.wheel  = 100.0F;
	console.handle_input({0, 0});
	ASSERT_FLOAT_EQ(console.get_scroll_offset(), 0.0F);

	mouse.wheel = -2.0F;
	console.handle_input({0, 0});
	ASSERT_FLOAT_EQ(console.get_scroll_offset(), 2.0F);

	console.remove_front(1);
	EXPECT_FLOAT_EQ(console.get_scroll_offset(), 0.0F);
}

TEST(Console, AppendingWhileAtTheEndKeepsTheNewestRowsVisible) {
	ConsoleTestFonts fonts{constant_width()};
	ScriptedMouse    mouse;
	auto             console =
		fonts.create_console(Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{40}},
							 MediumLevel::Console::DEFAULT_MAX_LINE_COUNT,
							 mouse.source());
	for (int line = 0; line < 5; ++line) {
		console.append_line("line");
	}
	ASSERT_FLOAT_EQ(console.get_scroll_offset(), 3.0F);

	console.append_line("newest");

	EXPECT_FLOAT_EQ(console.get_scroll_offset(), 4.0F);
}

TEST(Console, AppendingDoesNotMoveAReaderWhoScrolledAwayFromTheEnd) {
	ConsoleTestFonts fonts{constant_width()};
	ScriptedMouse    mouse;
	auto             console =
		fonts.create_console(Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{40}},
							 MediumLevel::Console::DEFAULT_MAX_LINE_COUNT,
							 mouse.source());
	for (int line = 0; line < 5; ++line) {
		console.append_line("line");
	}
	mouse.cursor = {5, 5};
	mouse.wheel  = 1.0F;
	console.handle_input({0, 0});
	ASSERT_FLOAT_EQ(console.get_scroll_offset(), 2.0F);

	mouse.wheel = 0.0F;
	console.append_line("newest");

	EXPECT_FLOAT_EQ(console.get_scroll_offset(), 2.0F);
}

TEST(Console, ReturningToTheEndResumesFollowingAppendedRows) {
	ConsoleTestFonts fonts{constant_width()};
	ScriptedMouse    mouse;
	auto             console =
		fonts.create_console(Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{40}},
							 MediumLevel::Console::DEFAULT_MAX_LINE_COUNT,
							 mouse.source());
	for (int line = 0; line < 5; ++line) {
		console.append_line("line");
	}
	mouse.cursor = {5, 5};
	mouse.wheel  = 1.0F;
	console.handle_input({0, 0});
	ASSERT_FLOAT_EQ(console.get_scroll_offset(), 2.0F);

	mouse.wheel = -100.0F;
	console.handle_input({0, 0});
	ASSERT_FLOAT_EQ(console.get_scroll_offset(), 3.0F);

	console.append_line("newest");
	EXPECT_FLOAT_EQ(console.get_scroll_offset(), 4.0F);
}

TEST(Console, FollowingTheEndSurvivesADeferredWrapReflow) {
	ConsoleTestFonts fonts{[](const std::string_view text, const int32_t, const float) {
		return Font::TextMeasurement{static_cast<float>(text.size() * 10U), 20.0F};
	}};
	ScriptedMouse    mouse;
	auto             console =
		fonts.create_console(Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{40}},
							 MediumLevel::Console::DEFAULT_MAX_LINE_COUNT,
							 mouse.source());
	for (int line = 0; line < 3; ++line) {
		console.append_line("line");
	}
	ASSERT_FLOAT_EQ(console.get_scroll_offset(), 1.0F);

	ASSERT_TRUE(
		console.set_slot(Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{20}, Geometry::Height{40}}));
	console.append_line("line");

	EXPECT_FLOAT_EQ(console.get_scroll_offset(), 6.0F);
}

TEST(Console, ArrowKeysRequireClickFocusAndFollowNativeKeyRepeat) {
	ConsoleTestFonts fonts{constant_width()};
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             console =
		fonts.create_console(Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{40}},
							 MediumLevel::Console::DEFAULT_MAX_LINE_COUNT,
							 mouse.source(),
							 keyboard.source());
	for (int line = 0; line < 5; ++line) {
		console.append_line("line");
	}
	mouse.cursor        = {5, 5};
	keyboard.up_pressed = true;
	console.handle_input({0, 0});
	EXPECT_FALSE(console.is_focused());
	EXPECT_FLOAT_EQ(console.get_scroll_offset(), 3.0F);

	mouse.left_pressed = true;
	console.handle_input({0, 0});
	ASSERT_TRUE(console.is_focused());
	EXPECT_FLOAT_EQ(console.get_scroll_offset(), 2.0F);

	mouse.left_pressed  = false;
	keyboard.up_pressed = true;
	console.handle_input({0, 0});
	EXPECT_FLOAT_EQ(console.get_scroll_offset(), 1.0F);

	keyboard.up_pressed   = false;
	keyboard.down_pressed = true;
	console.handle_input({0, 0});
	EXPECT_FLOAT_EQ(console.get_scroll_offset(), 2.0F);

	keyboard.up_pressed   = true;
	keyboard.down_pressed = false;
	for (int repeat = 0; repeat < 10; ++repeat) {
		console.handle_input({0, 0});
	}
	EXPECT_FLOAT_EQ(console.get_scroll_offset(), 0.0F);

	keyboard.up_pressed   = false;
	keyboard.down_pressed = true;
	for (int repeat = 0; repeat < 10; ++repeat) {
		console.handle_input({0, 0});
	}
	EXPECT_FLOAT_EQ(console.get_scroll_offset(), 3.0F);
}

TEST(Console, ClickingOutsideDropsKeyboardFocus) {
	ConsoleTestFonts fonts{constant_width()};
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             console =
		fonts.create_console(Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{40}},
							 MediumLevel::Console::DEFAULT_MAX_LINE_COUNT,
							 mouse.source(),
							 keyboard.source());
	for (int line = 0; line < 5; ++line) {
		console.append_line("line");
	}
	mouse.cursor       = {5, 5};
	mouse.left_pressed = true;
	console.handle_input({0, 0});
	ASSERT_TRUE(console.is_focused());

	mouse.left_pressed  = false;
	keyboard.up_pressed = true;
	console.handle_input({0, 0});
	ASSERT_FLOAT_EQ(console.get_scroll_offset(), 2.0F);

	mouse.cursor          = {500, 500};
	mouse.left_pressed    = true;
	keyboard.up_pressed   = false;
	keyboard.down_pressed = true;
	console.handle_input({0, 0});

	EXPECT_FALSE(console.is_focused());
	EXPECT_FLOAT_EQ(console.get_scroll_offset(), 2.0F);
}

TEST(Console, EveryWrappedVisualRowKeepsItsLogicalLineColor) {
	ConsoleTestFonts fonts{[](const std::string_view text, const int32_t, const float) {
		return Font::TextMeasurement{static_cast<float>(text.size() * 10U), 20.0F};
	}};
	auto             console =
		fonts.create_console(Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{20}, Geometry::Height{100}});
	console.append_line("abcd", KShared::Colors::Presets::Red);
	auto style  = console.get_style();
	style.color = KShared::Colors::Presets::Green;
	console.set_style(style);
	console.append_line("wxyz", KShared::Colors::Presets::Blue);
	console.append_line("last");

	EXPECT_EQ(console.get_visual_lines(), (std::vector<std::string>{"ab", "cd", "wx", "yz", "la", "st"}));
	EXPECT_EQ(console.get_visual_line_colors(),
			  (std::vector<KShared::Colors::Color>{KShared::Colors::Presets::Red,
												   KShared::Colors::Presets::Red,
												   KShared::Colors::Presets::Blue,
												   KShared::Colors::Presets::Blue,
												   KShared::Colors::Presets::Green,
												   KShared::Colors::Presets::Green}));

	console.remove_front(1);
	console.remove_back(1);
	EXPECT_EQ(console.get_visual_line_colors(),
			  (std::vector<KShared::Colors::Color>{KShared::Colors::Presets::Blue, KShared::Colors::Presets::Blue}));
}
