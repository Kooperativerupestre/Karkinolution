#include <deque>
#include <functional>
#include <gtest/gtest.h>
#include <memory>
#include <numeric>
#include <opsiamethystos/drivers/font.hpp>
#include <opsiamethystos/drivers/keyboard.hpp>
#include <opsiamethystos/drivers/mouse.hpp>
#include <opsiamethystos/graphics/panel/components/component.hpp>
#include <opsiamethystos/graphics/panel/components/low_level/text_input.hpp>
#include <opsiamethystos/graphics/panel/components/utf8.hpp>
#include <opsiamethystos/graphics/panel/layout/layout.hpp>
#include <opsiamethystos/graphics/panel/panel.hpp>
#include <set>
#include <shared/core/color.hpp>
#include <stdexcept>
#include <string>
#include <vector>

namespace Keyboard   = Opsiamethystos::Drivers::Keyboard;
namespace Mouse      = Opsiamethystos::Drivers::Mouse;
namespace Geometry   = Opsiamethystos::Math::Geometry;
namespace Components = Opsiamethystos::Graphics::Panel::Components;
namespace LowLevel   = Components::LowLevel;
namespace Layout     = Opsiamethystos::Graphics::Panel::Layout;
namespace Utf8       = Components::Utf8;
using KShared::Colors::Presets::White;

namespace {
	// The box used by every test spans x from -50 to 50 and y from -15 to 15 around its center.
	const Geometry::Position inside_the_box{0, 0};
	const Geometry::Position outside_the_box{200, 200};
	// Past the end of any short text, so a click here puts the cursor at the end of the text.
	const Geometry::Position right_edge_of_the_box{49, 0};
	const Geometry::Position no_origin{0, 0};

	// Keyboard input scripted by a test. A TextInput built from source() keeps a pointer to this
	// object, so the test keeps it alive and fills `typed` and `pressed` between frames.
	struct ScriptedKeyboard {
			std::deque<char32_t>    typed;
			std::set<Keyboard::Key> pressed;

			Keyboard::Source source() {
				return Keyboard::Source{.typed_character = [this]() -> std::optional<char32_t> {
											if (typed.empty()) {
												return std::nullopt;
											}
											const char32_t next = typed.front();
											typed.pop_front();
											return next;
										},
										.key_pressed =
											[this](const Keyboard::Key key) {
												return pressed.contains(key);
											},
										.shift_down =
											[] {
												return false;
											},
										.control_down =
											[] {
												return false;
											},
										.clipboard_text = []() -> std::optional<std::string> {
											return std::nullopt;
										},
										.set_clipboard_text = [](std::string_view) {}};
			}
	};

	// Mouse input scripted by a test, shared by every box that is built from source().
	struct ScriptedMouse {
			Geometry::Position cursor{0, 0};
			bool               left_went_down = false;

			Mouse::Source source() {
				return Mouse::Source{.cursor_position =
										 [this] {
											 return cursor;
										 },
									 .was_pressed =
										 [this](const Mouse::Buttons button) {
											 return left_went_down && button == Mouse::Buttons::LEFT;
										 }};
			}
	};

	using Measure = std::function<Opsiamethystos::Drivers::Font::TextMeasurement(std::string_view, int32_t)>;

	// Ten units of width per byte, so a width is an exact number in a test.
	Opsiamethystos::Drivers::Font::TextMeasurement ten_per_byte(const std::string_view text, const int32_t) {
		return {static_cast<float>(text.size()) * 10.0F, 20.0F};
	}

	LowLevel::TextInput make_input(ScriptedKeyboard &keyboard, ScriptedMouse &mouse, Measure measure = ten_per_byte) {
		return LowLevel::TextInput{
			Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{30}},
			White,
			White,
			KShared::Math::LV::CT::GreaterThanZeroValue<int>{20},
			keyboard.source(),
			mouse.source(),
			std::move(measure)};
	}

	// One frame in which the left button goes down at `position`.
	void click(LowLevel::TextInput      &input,
			   ScriptedMouse            &mouse,
			   const Geometry::Position &position,
			   const Geometry::Position &origin = no_origin) {
		mouse.cursor         = position;
		mouse.left_went_down = true;
		input.handle_input(origin);
		mouse.left_went_down = false;
	}

	class GuiTextInput : public ::testing::Test {
		protected:

			ScriptedKeyboard keyboard;
			ScriptedMouse    mouse;
			// The last piece of text the box asked to measure, to check what the cursor measures.
			std::string         last_measured;
			LowLevel::TextInput input{
				make_input(keyboard, mouse, [this](const std::string_view text, const int32_t size) {
					last_measured = std::string{text};
					return ten_per_byte(text, size);
				})};

			// Gives the box focus the way a user does: a click inside it. The click is at the right
			// edge, so it leaves the cursor at the end of the text, where a test expects it.
			void focus() {
				click(input, mouse, right_edge_of_the_box);
			}

			void frame() {
				input.handle_input(no_origin);
			}
	};
} // namespace

TEST_F(GuiTextInput, TypedCharactersAreAppendedInOrder) {
	focus();

	keyboard.typed = {U'a', U'b', U'c'};
	frame();
	EXPECT_EQ(input.get_text(), "abc");

	keyboard.typed = {U'd'};
	frame();
	EXPECT_EQ(input.get_text(), "abcd");
}

TEST_F(GuiTextInput, AllCharactersQueuedInOneFrameAreRead) {
	focus();

	keyboard.typed = {U'h', U'e', U'l', U'l', U'o'};
	frame();

	EXPECT_EQ(input.get_text(), "hello");
	EXPECT_TRUE(keyboard.typed.empty());
}

TEST_F(GuiTextInput, MultiByteCharactersAreStoredAsWellFormedUtf8) {
	focus();

	keyboard.typed = {U'a', U'\u00E3', U'\u20AC', U'\U0001F600'};
	frame();

	EXPECT_EQ(input.get_text(),
			  "a"
			  "\xC3\xA3"
			  "\xE2\x82\xAC"
			  "\xF0\x9F\x98\x80");
	EXPECT_TRUE(Utf8::is_valid(input.get_text()));
}

// A newline or a tab does not belong in a one-line box, and a surrogate or a value past
// U+10FFFF would make Utf8::encode throw inside the render loop.
TEST_F(GuiTextInput, ControlCharactersAndInvalidCodePointsAreIgnored) {
	focus();

	keyboard.typed = {U'\n',
					  U'\t',
					  char32_t{0x1F},
					  char32_t{0x7F},
					  char32_t{0x85},
					  char32_t{0xD800},
					  char32_t{0xDFFF},
					  char32_t{0x110000},
					  U'x'};

	EXPECT_NO_THROW(frame());
	EXPECT_EQ(input.get_text(), "x");
}

TEST_F(GuiTextInput, BackspaceRemovesTheLastWholeCharacterNotOneByte) {
	focus();
	keyboard.typed = {U'a', U'\u20AC'};
	frame();

	keyboard.pressed = {Keyboard::Key::BACKSPACE};
	frame();
	EXPECT_EQ(input.get_text(), "a");
	EXPECT_TRUE(Utf8::is_valid(input.get_text()));

	frame();
	EXPECT_EQ(input.get_text(), "");
}

TEST_F(GuiTextInput, BackspaceOnEmptyTextDoesNothing) {
	focus();
	keyboard.pressed = {Keyboard::Key::BACKSPACE};

	EXPECT_NO_THROW(frame());
	EXPECT_EQ(input.get_text(), "");
}

// The driver reports a repeat as a press, so holding Backspace deletes one character per frame.
TEST_F(GuiTextInput, BackspaceRepeatsWhileTheKeyKeepsReportingAPress) {
	focus();
	keyboard.typed = {U'a', U'b', U'c'};
	frame();

	keyboard.pressed = {Keyboard::Key::BACKSPACE};
	frame();
	frame();

	EXPECT_EQ(input.get_text(), "a");
}

TEST_F(GuiTextInput, CharactersAreAppliedBeforeBackspaceInTheSameFrame) {
	focus();
	keyboard.typed = {U'a'};
	frame();

	keyboard.typed   = {U'b'};
	keyboard.pressed = {Keyboard::Key::BACKSPACE};
	frame();

	EXPECT_EQ(input.get_text(), "a");
}

TEST_F(GuiTextInput, StartsWithoutFocus) {
	EXPECT_FALSE(input.is_focused());
}

TEST_F(GuiTextInput, AClickInsideGivesFocus) {
	click(input, mouse, inside_the_box);

	EXPECT_TRUE(input.is_focused());
}

TEST_F(GuiTextInput, AClickOutsideTakesTheFocusAway) {
	focus();

	click(input, mouse, outside_the_box);

	EXPECT_FALSE(input.is_focused());
}

TEST_F(GuiTextInput, AClickInsideAFocusedBoxKeepsTheFocus) {
	focus();

	click(input, mouse, Geometry::Position{10, 5});

	EXPECT_TRUE(input.is_focused());
}

// Only a click changes the focus: a frame where the button did not go down must leave it alone,
// wherever the cursor is.
TEST_F(GuiTextInput, TheFocusDoesNotChangeWithoutAClick) {
	focus();

	mouse.cursor = outside_the_box;
	frame();
	EXPECT_TRUE(input.is_focused());

	click(input, mouse, outside_the_box);
	mouse.cursor = inside_the_box;
	frame();
	EXPECT_FALSE(input.is_focused());
}

// The bounds are relative to the panel and the mouse is not, so the panel origin must count.
TEST_F(GuiTextInput, TheClickIsComparedWithTheBoxMovedByThePanelOrigin) {
	const Geometry::Position origin{100, 0};

	click(input, mouse, inside_the_box, origin);
	EXPECT_FALSE(input.is_focused());

	click(input, mouse, Geometry::Position{100, 0}, origin);
	EXPECT_TRUE(input.is_focused());
}

// Reading the typed characters takes them out of a queue, so a box without focus must leave
// them for the box that has it.
TEST_F(GuiTextInput, AnUnfocusedBoxIgnoresTheKeyboardAndDoesNotConsumeIt) {
	keyboard.typed   = {U'a', U'b'};
	keyboard.pressed = {Keyboard::Key::BACKSPACE};

	frame();

	EXPECT_EQ(input.get_text(), "");
	EXPECT_EQ(keyboard.typed.size(), 2U);
}

// Raylib keeps what was typed while nothing had focus; it must not show up all at once later.
TEST_F(GuiTextInput, CharactersTypedBeforeTheFocusWasGainedAreDiscarded) {
	keyboard.typed = {U'a', U'b', U'c'};
	frame();
	ASSERT_EQ(keyboard.typed.size(), 3U);

	focus();
	EXPECT_EQ(input.get_text(), "");
	EXPECT_TRUE(keyboard.typed.empty());

	keyboard.typed = {U'd'};
	frame();
	EXPECT_EQ(input.get_text(), "d");
}

// There is no central owner of the focus: each box reacts to the click on its own, and that is
// enough for the focus to move from one box to the other.
TEST_F(GuiTextInput, ClickingAnotherBoxMovesTheFocusToIt) {
	LowLevel::TextInput other{
		LowLevel::TextInput{Geometry::Rectangle{Geometry::Position{300, 0}, Geometry::Width{100}, Geometry::Height{30}},
							White,
							White,
							KShared::Math::LV::CT::GreaterThanZeroValue<int>{20},
							keyboard.source(),
							mouse.source()}};
	focus();
	ASSERT_TRUE(input.is_focused());

	mouse.cursor         = Geometry::Position{300, 0};
	mouse.left_went_down = true;
	input.handle_input(no_origin);
	other.handle_input(no_origin);
	mouse.left_went_down = false;

	EXPECT_FALSE(input.is_focused());
	EXPECT_TRUE(other.is_focused());
}

TEST_F(GuiTextInput, ASourceMissingAFunctionItUsesIsRejectedAtConstruction) {
	const auto make = [](Keyboard::Source keyboard_source, Mouse::Source mouse_source) {
		return LowLevel::TextInput{
			Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{30}},
			White,
			White,
			KShared::Math::LV::CT::GreaterThanZeroValue<int>{20},
			std::move(keyboard_source),
			std::move(mouse_source)};
	};
	auto without_typing            = keyboard.source();
	auto without_keys              = keyboard.source();
	auto without_cursor            = mouse.source();
	auto without_clicks            = mouse.source();
	without_typing.typed_character = nullptr;
	without_keys.key_pressed       = nullptr;
	without_cursor.cursor_position = nullptr;
	without_clicks.was_pressed     = nullptr;

	EXPECT_THROW(static_cast<void>(make(without_typing, mouse.source())), std::invalid_argument);
	EXPECT_THROW(static_cast<void>(make(without_keys, mouse.source())), std::invalid_argument);
	EXPECT_THROW(static_cast<void>(make(keyboard.source(), without_cursor)), std::invalid_argument);
	EXPECT_THROW(static_cast<void>(make(keyboard.source(), without_clicks)), std::invalid_argument);
	EXPECT_NO_THROW(static_cast<void>(make(keyboard.source(), mouse.source())));
}

TEST_F(GuiTextInput, AMissingMeasureFunctionIsRejectedAtConstruction) {
	EXPECT_THROW(static_cast<void>(make_input(keyboard, mouse, Measure{})), std::invalid_argument);
}

TEST_F(GuiTextInput, SetTextRejectsMalformedUtf8AndKeepsThePreviousText) {
	input.set_text("ok");

	EXPECT_THROW(input.set_text("\xC3"), std::invalid_argument);
	EXPECT_EQ(input.get_text(), "ok");

	input.set_text("n\xC3\xA3o");
	EXPECT_EQ(input.get_text(), "n\xC3\xA3o");
}

// The box keeps the size the layout gives it, whatever the text.
TEST_F(GuiTextInput, ActsAsAFixedBoxInALayout) {
	const auto component =
		std::make_shared<Components::Component>(Components::AllComponents{make_input(keyboard, mouse)});
	Opsiamethystos::Graphics::Panel::Panel panel{
		Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{400}, Geometry::Height{100}}};

	EXPECT_EQ(component->preferred_size().width, 100.0);
	EXPECT_EQ(component->preferred_size().height, 30.0);

	ASSERT_TRUE(panel.add(component));
	panel.set_layout(Layout::row({Layout::fixed(150, component)}, {.cross_align = Layout::CrossAlign::START}));
	ASSERT_TRUE(panel.update().has_value());

	const auto &placed = std::get<LowLevel::TextInput>(component->get_data());
	EXPECT_EQ(placed.get_bounds().width.value(), 150.0);
	EXPECT_EQ(placed.get_bounds().height.value(), 30.0);
}

// "a", the euro sign (3 bytes), "b": character boundaries are at byte offsets 0, 1, 4 and 5.
TEST_F(GuiTextInput, TheCursorStartsAtTheEndOfTheTextSetWithSetText) {
	EXPECT_EQ(input.get_cursor(), 0U);

	input.set_text("a\xE2\x82\xAC"
				   "b");

	EXPECT_EQ(input.get_cursor(), 5U);
}

TEST_F(GuiTextInput, TypingInsertsAtTheCursorAndMovesItAfterTheNewCharacter) {
	focus();
	keyboard.typed = {U'a', U'c'};
	frame();

	keyboard.pressed = {Keyboard::Key::LEFT};
	frame();
	keyboard.pressed = {};
	keyboard.typed   = {U'b'};
	frame();

	EXPECT_EQ(input.get_text(), "abc");
	EXPECT_EQ(input.get_cursor(), 2U);
}

TEST_F(GuiTextInput, TheArrowsMoveOneWholeCharacterAndStopAtTheEnds) {
	focus();
	input.set_text("a\xE2\x82\xAC"
				   "b");

	const auto press = [&](const Keyboard::Key key) {
		keyboard.pressed = {key};
		frame();
	};

	for (const std::size_t expected : {4U, 1U, 0U, 0U}) {
		press(Keyboard::Key::LEFT);
		EXPECT_EQ(input.get_cursor(), expected);
	}
	for (const std::size_t expected : {1U, 4U, 5U, 5U}) {
		press(Keyboard::Key::RIGHT);
		EXPECT_EQ(input.get_cursor(), expected);
	}
}

TEST_F(GuiTextInput, HomeAndEndJumpToTheEdges) {
	focus();
	input.set_text("abc");

	keyboard.pressed = {Keyboard::Key::HOME};
	frame();
	EXPECT_EQ(input.get_cursor(), 0U);

	keyboard.pressed = {Keyboard::Key::END};
	frame();
	EXPECT_EQ(input.get_cursor(), 3U);
}

TEST_F(GuiTextInput, BackspaceRemovesTheCharacterBeforeTheCursorNotTheLastOne) {
	focus();
	input.set_text("abc");
	keyboard.pressed = {Keyboard::Key::LEFT};
	frame();

	keyboard.pressed = {Keyboard::Key::BACKSPACE};
	frame();

	EXPECT_EQ(input.get_text(), "ac");
	EXPECT_EQ(input.get_cursor(), 1U);
}

TEST_F(GuiTextInput, BackspaceAtTheStartDoesNothing) {
	focus();
	input.set_text("abc");
	keyboard.pressed = {Keyboard::Key::HOME};
	frame();

	keyboard.pressed = {Keyboard::Key::BACKSPACE};
	frame();

	EXPECT_EQ(input.get_text(), "abc");
	EXPECT_EQ(input.get_cursor(), 0U);
}

TEST_F(GuiTextInput, DeleteRemovesTheWholeCharacterAfterTheCursorAndKeepsTheCursor) {
	focus();
	input.set_text("\xE2\x82\xAC"
				   "ab");
	keyboard.pressed = {Keyboard::Key::HOME};
	frame();

	keyboard.pressed = {Keyboard::Key::DELETE_FORWARD};
	frame();

	EXPECT_EQ(input.get_text(), "ab");
	EXPECT_EQ(input.get_cursor(), 0U);
	EXPECT_TRUE(Utf8::is_valid(input.get_text()));
}

TEST_F(GuiTextInput, DeleteAtTheEndDoesNothing) {
	focus();
	input.set_text("abc");

	keyboard.pressed = {Keyboard::Key::DELETE_FORWARD};
	frame();

	EXPECT_EQ(input.get_text(), "abc");
	EXPECT_EQ(input.get_cursor(), 3U);
}

TEST_F(GuiTextInput, AnUnfocusedBoxDoesNotMoveItsCursor) {
	input.set_text("abc");

	keyboard.pressed = {Keyboard::Key::HOME};
	frame();

	EXPECT_EQ(input.get_cursor(), 3U);
}

// Applies a long, repeatable mix of typing, movement and deletion and compares the box with a
// plain model of it, a list of characters and a position between them. After every step the
// text must be well-formed and the cursor must be a character boundary, whatever the mix.
TEST_F(GuiTextInput, MatchesAPlainModelAndNeverLeavesTheCursorInsideACharacter) {
	focus();

	const std::vector<std::pair<char32_t, std::string>> alphabet{{U'a', "a"},
																 {U'z', "z"},
																 {U'\u00E3', "\xC3\xA3"},
																 {U'\u20AC', "\xE2\x82\xAC"},
																 {U'\U0001F600', "\xF0\x9F\x98\x80"}};
	std::vector<std::string>                            model;
	std::size_t                                         position = 0;
	std::uint32_t                                       state    = 12345;
	const auto                                          next     = [&state] {
        state = state * 1664525U + 1013904223U;
        return state >> 16U;
	};

	for (int step = 0; step < 3000; ++step) {
		keyboard.typed.clear();
		keyboard.pressed.clear();

		switch (next() % 10U) {
			case 0:
			case 1:
			case 2:
			case 3: {
				const auto &[codepoint, bytes] = alphabet[next() % alphabet.size()];
				keyboard.typed                 = {codepoint};
				model.insert(model.begin() + static_cast<std::ptrdiff_t>(position), bytes);
				++position;
				break;
			}
			case 4:
				keyboard.pressed = {Keyboard::Key::LEFT};
				position         = position > 0 ? position - 1 : 0;
				break;
			case 5:
				keyboard.pressed = {Keyboard::Key::RIGHT};
				position         = position < model.size() ? position + 1 : position;
				break;
			case 6:
				keyboard.pressed = {Keyboard::Key::HOME};
				position         = 0;
				break;
			case 7:
				keyboard.pressed = {Keyboard::Key::END};
				position         = model.size();
				break;
			case 8:
				keyboard.pressed = {Keyboard::Key::BACKSPACE};
				if (position > 0) {
					model.erase(model.begin() + static_cast<std::ptrdiff_t>(position) - 1);
					--position;
				}
				break;
			default:
				keyboard.pressed = {Keyboard::Key::DELETE_FORWARD};
				if (position < model.size()) {
					model.erase(model.begin() + static_cast<std::ptrdiff_t>(position));
				}
				break;
		}
		frame();

		std::string expected_text;
		std::size_t expected_cursor = 0;
		for (std::size_t index = 0; index < model.size(); ++index) {
			expected_text += model[index];
			if (index < position) {
				expected_cursor += model[index].size();
			}
		}
		ASSERT_EQ(input.get_text(), expected_text) << "step " << step;
		ASSERT_EQ(input.get_cursor(), expected_cursor) << "step " << step;
		ASSERT_TRUE(Utf8::is_valid(input.get_text())) << "step " << step;
		ASSERT_TRUE(Utf8::is_boundary(input.get_text(), input.get_cursor())) << "step " << step;
	}
}

// The box spans x from -50 to 50, so its text starts at -50 plus the padding.
TEST_F(GuiTextInput, TheCursorStartsAtTheTextWhenItIsAtTheStart) {
	input.set_text("abc");
	focus();
	keyboard.pressed = {Keyboard::Key::HOME};
	frame();

	EXPECT_FLOAT_EQ(input.cursor_x(), -50.0F + LowLevel::TextInput::text_padding);
	EXPECT_EQ(last_measured, "");
}

TEST_F(GuiTextInput, TheCursorAddsTheMeasuredWidthOfTheTextBeforeIt) {
	input.set_text("abc");
	focus();
	keyboard.pressed = {Keyboard::Key::LEFT};
	frame();

	// The cursor is after "ab", and a byte measures 10.
	EXPECT_FLOAT_EQ(input.cursor_x(), -50.0F + LowLevel::TextInput::text_padding + 20.0F);
	EXPECT_EQ(last_measured, "ab");
}

// The measured piece must stop exactly at the cursor, even when the characters before it
// have several bytes, or the cursor would be drawn in the wrong place.
TEST_F(GuiTextInput, TheMeasuredTextEndsExactlyAtTheCursorWithMultiByteCharacters) {
	input.set_text("a\xE2\x82\xAC"
				   "b");
	focus();
	keyboard.pressed = {Keyboard::Key::LEFT};
	frame();

	static_cast<void>(input.cursor_x());

	EXPECT_EQ(input.get_cursor(), 4U);
	EXPECT_EQ(last_measured,
			  "a"
			  "\xE2\x82\xAC");
}

TEST_F(GuiTextInput, TheCursorFollowsTheBoxWhenTheLayoutMovesIt) {
	input.set_text("ab");
	const float before = input.cursor_x();

	ASSERT_TRUE(
		input.set_slot(Geometry::Rectangle{Geometry::Position{100, 0}, Geometry::Width{100}, Geometry::Height{30}}));

	EXPECT_FLOAT_EQ(input.cursor_x(), before + 100.0F);
}

// The box spans x from -50 to 50, its text starts at -42 and a byte measures 10, so the boundaries
// of "abc" are at x = -42, -32, -22 and -12. A click at the middle of a gap is a tie.
TEST_F(GuiTextInput, AClickPutsTheCursorAtTheNearestBoundary) {
	input.set_text("abc");

	const std::vector<std::pair<float, std::size_t>>
		clicks{{-48.0F, 0}, {-42.0F, 0}, {-38.0F, 0}, {-36.0F, 1}, {-27.0F, 2}, {-17.0F, 3}, {-13.0F, 3}, {40.0F, 3}};
	for (const auto &[x, expected] : clicks) {
		click(input, mouse, Geometry::Position{x, 0});
		EXPECT_EQ(input.get_cursor(), expected) << "click at " << x;
	}
}

// Exactly halfway between two boundaries goes to the one after the character.
TEST_F(GuiTextInput, AClickHalfwayBetweenTwoBoundariesGoesToTheOneAfter) {
	input.set_text("abc");

	click(input, mouse, Geometry::Position{-37.0F, 0});

	EXPECT_EQ(input.get_cursor(), 1U);
}

// With one byte measuring 10, "a", the euro sign and "b" have boundaries at x = -42, -32, -2 and 8.
// Whatever the click, the cursor must never land inside the three bytes of the euro sign.
TEST_F(GuiTextInput, AClickNeverPutsTheCursorInsideAMultiByteCharacter) {
	input.set_text("a\xE2\x82\xAC"
				   "b");

	for (float x = -49.0F; x <= 49.0F; x += 1.0F) {
		click(input, mouse, Geometry::Position{x, 0});
		ASSERT_TRUE(Utf8::is_boundary(input.get_text(), input.get_cursor())) << "click at " << x;
	}

	click(input, mouse, Geometry::Position{-10.0F, 0});
	EXPECT_EQ(input.get_cursor(), 4U);
}

TEST_F(GuiTextInput, TheClickThatGivesFocusAlsoPlacesTheCursor) {
	input.set_text("abc");
	ASSERT_FALSE(input.is_focused());

	click(input, mouse, Geometry::Position{-36.0F, 0});

	EXPECT_TRUE(input.is_focused());
	EXPECT_EQ(input.get_cursor(), 1U);
}

TEST_F(GuiTextInput, AClickOutsideTheBoxDoesNotMoveTheCursor) {
	input.set_text("abc");
	focus();
	ASSERT_EQ(input.get_cursor(), 3U);

	click(input, mouse, outside_the_box);

	EXPECT_EQ(input.get_cursor(), 3U);
}

TEST_F(GuiTextInput, ThePanelOriginIsSubtractedFromTheClickBeforeFindingTheBoundary) {
	input.set_text("abc");
	const Geometry::Position origin{100, 0};

	click(input, mouse, Geometry::Position{100.0F - 36.0F, 0}, origin);

	EXPECT_EQ(input.get_cursor(), 1U);
}

TEST_F(GuiTextInput, AFrameWithoutAClickDoesNotMoveTheCursor) {
	input.set_text("abc");
	focus();

	mouse.cursor = Geometry::Position{-36.0F, 0};
	frame();

	EXPECT_EQ(input.get_cursor(), 3U);
}

TEST_F(GuiTextInput, ClickingInTheEmptyBoxKeepsTheCursorAtZero) {
	click(input, mouse, Geometry::Position{20.0F, 0});

	EXPECT_EQ(input.get_cursor(), 0U);
}
