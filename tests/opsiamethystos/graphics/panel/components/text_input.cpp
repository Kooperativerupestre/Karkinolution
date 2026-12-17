#include <algorithm>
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
using KShared::Colors::Components::Alpha;
using KShared::Colors::Presets::Black;
using KShared::Colors::Presets::Red;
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
			// What the system clipboard holds; nothing means it holds no text.
			std::optional<std::string> clipboard;
			// How many times the box asked for the clipboard text.
			int  clipboard_reads = 0;
			bool shift           = false;
			bool control         = false;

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
											[this] {
												return shift;
											},
										.control_down =
											[this] {
												return control;
											},
										.clipboard_text = [this]() -> std::optional<std::string> {
											++clipboard_reads;
											return clipboard;
										},
										.set_clipboard_text =
											[this](const std::string_view text) {
												clipboard = std::string{text};
											}};
			}
	};

	// Mouse input scripted by a test, shared by every box that is built from source().
	struct ScriptedMouse {
			Geometry::Position cursor{0, 0};
			bool               left_went_down = false;
			bool               left_down      = false;

			Mouse::Source source() {
				return Mouse::Source{.cursor_position =
										 [this] {
											 return cursor;
										 },
									 .was_pressed =
										 [this](const Mouse::Buttons button) {
											 return left_went_down && button == Mouse::Buttons::LEFT;
										 },
									 .is_down =
										 [this](const Mouse::Buttons button) {
											 return left_down && button == Mouse::Buttons::LEFT;
										 }};
			}
	};

	using Measure = std::function<Opsiamethystos::Drivers::Font::TextMeasurement(std::string_view, int32_t)>;

	// Ten units of width per byte, so a width is an exact number in a test.
	Opsiamethystos::Drivers::Font::TextMeasurement ten_per_byte(const std::string_view text, const int32_t) {
		return {static_cast<float>(text.size()) * 10.0F, 20.0F};
	}

	LowLevel::TextInput make_input(ScriptedKeyboard     &keyboard,
								   ScriptedMouse        &mouse,
								   Measure               measure               = ten_per_byte,
								   std::function<void()> text_changed_callback = {}) {
		return LowLevel::TextInput{
			Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{30}},
			White,
			White,
			KShared::Math::LV::CT::GreaterThanZeroValue<int>{20},
			keyboard.source(),
			mouse.source(),
			std::move(measure),
			std::nullopt,
			{},
			std::move(text_changed_callback)};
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

			// One frame in which `key` is pressed, with Shift and Control held as asked. They are
			// released afterwards, as the user would do, so the next call starts clean.
			void press(const Keyboard::Key key, const bool shift = false, const bool control = false) {
				keyboard.pressed = {key};
				keyboard.shift   = shift;
				keyboard.control = control;
				frame();
				keyboard.pressed.clear();
				keyboard.shift   = false;
				keyboard.control = false;
			}

			// The left button goes down at `position` and stays down, as a real press does.
			void press_mouse(const Geometry::Position &position, const Geometry::Position &origin = no_origin) {
				mouse.cursor         = position;
				mouse.left_went_down = true;
				mouse.left_down      = true;
				input.handle_input(origin);
				mouse.left_went_down = false;
			}

			// A frame in which the mouse moves to `position`, with the button as it was left.
			void move_mouse_to(const Geometry::Position &position, const Geometry::Position &origin = no_origin) {
				mouse.cursor = position;
				input.handle_input(origin);
			}

			// A frame in which the left button is released.
			void release_mouse(const Geometry::Position &origin = no_origin) {
				mouse.left_down = false;
				input.handle_input(origin);
			}

			// Gives focus, types "hello" as the text and selects "ell" from left to right: the
			// anchor is 1 and the cursor is 4. Used by the tests that need a selection that is not
			// at either end of the text.
			void select_ell() {
				focus();
				input.set_text("hello");
				press(Keyboard::Key::HOME);
				press(Keyboard::Key::RIGHT);
				for (int count = 0; count < 3; ++count) {
					press(Keyboard::Key::RIGHT, true);
				}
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

TEST_F(GuiTextInput, EnterDoesNotChangeTheText) {
	input.set_text("Creature");
	focus();

	press(Keyboard::Key::ENTER);

	EXPECT_EQ(input.get_text(), "Creature");
}

TEST_F(GuiTextInput, PlaceholderIsPresentationOnlyAndStartsUnfocused) {
	input.set_placeholder("Name");

	EXPECT_EQ(input.get_placeholder(), "Name");
	EXPECT_TRUE(input.get_text().empty());
	EXPECT_FALSE(input.is_focused());
}

TEST_F(GuiTextInput, PlaceholderDoesNotReplaceUserTextOrEditingState) {
	input.set_placeholder("Name");
	focus();
	keyboard.typed = {U'A'};
	frame();

	EXPECT_EQ(input.get_text(), "A");
	EXPECT_EQ(input.get_placeholder(), "Name");
	EXPECT_TRUE(input.is_focused());

	input.set_text("");
	EXPECT_TRUE(input.get_text().empty());
	EXPECT_TRUE(input.is_focused());
}

TEST_F(GuiTextInput, PlaceholderRejectsMalformedUtf8WithoutChangingIt) {
	input.set_placeholder("Name");

	EXPECT_THROW(input.set_placeholder("\xFF"), std::invalid_argument);
	EXPECT_EQ(input.get_placeholder(), "Name");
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
	auto without_typing             = keyboard.source();
	auto without_keys               = keyboard.source();
	auto without_shift              = keyboard.source();
	auto without_control            = keyboard.source();
	auto without_copy               = keyboard.source();
	auto without_paste              = keyboard.source();
	auto without_cursor             = mouse.source();
	auto without_clicks             = mouse.source();
	auto without_held               = mouse.source();
	without_typing.typed_character  = nullptr;
	without_keys.key_pressed        = nullptr;
	without_shift.shift_down        = nullptr;
	without_control.control_down    = nullptr;
	without_copy.set_clipboard_text = nullptr;
	without_paste.clipboard_text    = nullptr;
	without_cursor.cursor_position  = nullptr;
	without_clicks.was_pressed      = nullptr;
	without_held.is_down            = nullptr;

	EXPECT_THROW(static_cast<void>(make(without_typing, mouse.source())), std::invalid_argument);
	EXPECT_THROW(static_cast<void>(make(without_keys, mouse.source())), std::invalid_argument);
	EXPECT_THROW(static_cast<void>(make(without_shift, mouse.source())), std::invalid_argument);
	EXPECT_THROW(static_cast<void>(make(without_control, mouse.source())), std::invalid_argument);
	EXPECT_THROW(static_cast<void>(make(without_copy, mouse.source())), std::invalid_argument);
	EXPECT_THROW(static_cast<void>(make(without_paste, mouse.source())), std::invalid_argument);
	EXPECT_THROW(static_cast<void>(make(keyboard.source(), without_cursor)), std::invalid_argument);
	EXPECT_THROW(static_cast<void>(make(keyboard.source(), without_clicks)), std::invalid_argument);
	EXPECT_THROW(static_cast<void>(make(keyboard.source(), without_held)), std::invalid_argument);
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

TEST_F(GuiTextInput, TextChangedCallbackRunsOnceForEachEffectiveKeyboardChange) {
	std::vector<std::string> changed_texts;
	LowLevel::TextInput*     observed_input = nullptr;
	auto callback_input = make_input(keyboard, mouse, ten_per_byte, [&changed_texts, &observed_input] {
		changed_texts.push_back(observed_input->get_text());
	});
	observed_input      = &callback_input;
	click(callback_input, mouse, right_edge_of_the_box);

	keyboard.typed.push_back(U'a');
	keyboard.typed.push_back(U'b');
	callback_input.handle_input(no_origin);

	EXPECT_EQ(changed_texts, (std::vector<std::string>{"a", "ab"}));
	EXPECT_EQ(callback_input.get_text(), "ab");
}

TEST_F(GuiTextInput, ProgrammaticTextChangesNotifyOnlyWhenTheValueChanges) {
	std::vector<std::string> changed_texts;
	LowLevel::TextInput*     observed_input = nullptr;
	auto callback_input = make_input(keyboard, mouse, ten_per_byte, [&changed_texts, &observed_input] {
		changed_texts.push_back(observed_input->get_text());
	});
	observed_input      = &callback_input;

	callback_input.set_text("creature");
	callback_input.set_text("creature");
	callback_input.clear();
	callback_input.clear();
	callback_input.set_text("submitted");
	EXPECT_EQ(callback_input.extract_input(), "submitted");

	EXPECT_EQ(changed_texts, (std::vector<std::string>{"creature", "", "submitted", ""}));
}

TEST_F(GuiTextInput, TextChangedCallbackRunsWhenKeyboardDeletionChangesText) {
	std::vector<std::string> changed_texts;
	LowLevel::TextInput*     observed_input = nullptr;
	auto callback_input = make_input(keyboard, mouse, ten_per_byte, [&changed_texts, &observed_input] {
		changed_texts.push_back(observed_input->get_text());
	});
	observed_input      = &callback_input;
	callback_input.set_text("text");
	click(callback_input, mouse, right_edge_of_the_box);

	keyboard.pressed = {Keyboard::Key::BACKSPACE};
	callback_input.handle_input(no_origin);

	EXPECT_EQ(changed_texts, (std::vector<std::string>{"text", "tex"}));
	EXPECT_EQ(callback_input.get_text(), "tex");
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

TEST_F(GuiTextInput, ControlLeftMovesToTheStartOfTheCurrentGroupThenPreviousGroups) {
	input.set_text("alpha beta");
	focus();

	press(Keyboard::Key::LEFT, false, true);
	EXPECT_EQ(input.get_cursor(), 6U);

	press(Keyboard::Key::LEFT, false, true);
	EXPECT_EQ(input.get_cursor(), 0U);

	press(Keyboard::Key::LEFT, false, true);
	EXPECT_EQ(input.get_cursor(), 0U);
}

TEST_F(GuiTextInput, ControlRightSkipsRepeatedSpacesToTheNextGroup) {
	input.set_text("alpha   beta");
	focus();
	press(Keyboard::Key::HOME);
	press(Keyboard::Key::RIGHT);
	press(Keyboard::Key::RIGHT);

	press(Keyboard::Key::RIGHT, false, true);
	EXPECT_EQ(input.get_cursor(), 8U);

	press(Keyboard::Key::RIGHT, false, true);
	EXPECT_EQ(input.get_cursor(), 12U);

	press(Keyboard::Key::RIGHT, false, true);
	EXPECT_EQ(input.get_cursor(), 12U);
}

TEST_F(GuiTextInput, ControlWordMovementKeepsPunctuationWithItsGroup) {
	input.set_text("alpha,beta gamma");
	focus();

	press(Keyboard::Key::LEFT, false, true);
	EXPECT_EQ(input.get_cursor(), 11U);

	press(Keyboard::Key::LEFT, false, true);
	EXPECT_EQ(input.get_cursor(), 0U);

	press(Keyboard::Key::HOME);
	press(Keyboard::Key::RIGHT, false, true);
	EXPECT_EQ(input.get_cursor(), 11U);
}

TEST_F(GuiTextInput, ControlWordMovementKeepsUtf8CharactersWhole) {
	input.set_text("caf\xC3\xA9"
				   " au");
	focus();

	press(Keyboard::Key::LEFT, false, true);
	EXPECT_EQ(input.get_cursor(), 6U);
	EXPECT_TRUE(Utf8::is_boundary(input.get_text(), input.get_cursor()));

	press(Keyboard::Key::LEFT, false, true);
	EXPECT_EQ(input.get_cursor(), 0U);
	EXPECT_TRUE(Utf8::is_boundary(input.get_text(), input.get_cursor()));
}

TEST_F(GuiTextInput, ControlShiftWordMovementExtendsAndShrinksTheSelection) {
	input.set_text("alpha beta gamma");
	focus();
	press(Keyboard::Key::LEFT, true, true);

	EXPECT_EQ(input.get_anchor(), 16U);
	EXPECT_EQ(input.get_cursor(), 11U);
	EXPECT_TRUE(input.has_selection());

	press(Keyboard::Key::LEFT, true, true);
	EXPECT_EQ(input.get_anchor(), 16U);
	EXPECT_EQ(input.get_cursor(), 6U);

	press(Keyboard::Key::RIGHT, true, true);
	EXPECT_EQ(input.get_anchor(), 16U);
	EXPECT_EQ(input.get_cursor(), 11U);
}

TEST_F(GuiTextInput, ControlWordMovementCollapsesAnExistingSelectionToItsEdge) {
	input.set_text("alpha beta");
	focus();
	press(Keyboard::Key::HOME);
	press(Keyboard::Key::RIGHT, true, true);
	ASSERT_TRUE(input.has_selection());
	ASSERT_EQ(input.selection_end(), 6U);

	press(Keyboard::Key::LEFT, false, true);

	EXPECT_FALSE(input.has_selection());
	EXPECT_EQ(input.get_cursor(), 0U);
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

TEST_F(GuiTextInput, ControlBackspaceDeletesGroupsAndTheirSeparatingSpaces) {
	input.set_text("alpha   beta");
	focus();

	press(Keyboard::Key::BACKSPACE, false, true);
	EXPECT_EQ(input.get_text(), "alpha   ");
	EXPECT_EQ(input.get_cursor(), 8U);

	press(Keyboard::Key::BACKSPACE, false, true);
	EXPECT_TRUE(input.get_text().empty());
	EXPECT_EQ(input.get_cursor(), 0U);
}

TEST_F(GuiTextInput, ControlBackspaceInsideAGroupDeletesOnlyThePrefixBeforeTheCursor) {
	input.set_text("alpha beta");
	focus();
	press(Keyboard::Key::HOME);
	for (int count = 0; count < 8; ++count) {
		press(Keyboard::Key::RIGHT);
	}

	press(Keyboard::Key::BACKSPACE, false, true);

	EXPECT_EQ(input.get_text(), "alpha ta");
	EXPECT_EQ(input.get_cursor(), 6U);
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

TEST_F(GuiTextInput, ControlDeleteRemovesGroupsAndTheirFollowingSpaces) {
	input.set_text("alpha   beta  gamma");
	focus();
	press(Keyboard::Key::HOME);

	press(Keyboard::Key::DELETE_FORWARD, false, true);
	EXPECT_EQ(input.get_text(), "beta  gamma");
	EXPECT_EQ(input.get_cursor(), 0U);

	press(Keyboard::Key::DELETE_FORWARD, false, true);
	EXPECT_EQ(input.get_text(), "gamma");
	EXPECT_EQ(input.get_cursor(), 0U);
}

TEST_F(GuiTextInput, ControlDeleteFromSeparatorsRemovesTheNextGroup) {
	input.set_text("alpha   beta gamma");
	focus();
	press(Keyboard::Key::HOME);
	for (int count = 0; count < 5; ++count) {
		press(Keyboard::Key::RIGHT);
	}

	press(Keyboard::Key::DELETE_FORWARD, false, true);

	EXPECT_EQ(input.get_text(), "alphagamma");
	EXPECT_EQ(input.get_cursor(), 5U);
}

TEST_F(GuiTextInput, ControlWordDeletionKeepsUtf8CharactersWhole) {
	input.set_text("caf\xC3\xA9"
				   " au");
	focus();
	press(Keyboard::Key::HOME);
	press(Keyboard::Key::DELETE_FORWARD, false, true);

	EXPECT_EQ(input.get_text(), "au");
	EXPECT_EQ(input.get_cursor(), 0U);
	EXPECT_TRUE(Utf8::is_valid(input.get_text()));

	input.set_text("caf\xC3\xA9");
	press(Keyboard::Key::BACKSPACE, false, true);
	EXPECT_TRUE(input.get_text().empty());
	EXPECT_EQ(input.get_cursor(), 0U);
	EXPECT_TRUE(Utf8::is_valid(input.get_text()));
}

TEST_F(GuiTextInput, ControlWordDeletionRemovesOnlyAnExistingSelection) {
	select_ell();
	press(Keyboard::Key::BACKSPACE, false, true);

	EXPECT_EQ(input.get_text(), "ho");
	EXPECT_EQ(input.get_cursor(), 1U);

	select_ell();
	press(Keyboard::Key::DELETE_FORWARD, false, true);

	EXPECT_EQ(input.get_text(), "ho");
	EXPECT_EQ(input.get_cursor(), 1U);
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

// Applies a long, repeatable mix of typing, movement, selection and deletion and compares the
// box with a plain model of it: a list of characters, the cursor and the anchor as positions
// between them. After every step the text must be well-formed and the cursor and the anchor must
// be character boundaries, whatever the mix. The model is written from the rules, not from the
// component: a selection is whatever lies between the anchor and the cursor.
TEST_F(GuiTextInput, MatchesAPlainModelAndNeverLeavesTheCursorOrTheAnchorInsideACharacter) {
	focus();

	const std::vector<std::pair<char32_t, std::string>> alphabet{{U'a', "a"},
																 {U'z', "z"},
																 {U'\u00E3', "\xC3\xA3"},
																 {U'\u20AC', "\xE2\x82\xAC"},
																 {U'\U0001F600', "\xF0\x9F\x98\x80"}};
	std::vector<std::string>                            model;
	std::size_t                                         position = 0;
	std::size_t                                         anchor   = 0;
	std::optional<std::string>                          expected_clipboard;
	std::vector<std::string>                            clipboard_characters;
	std::uint32_t                                       state = 12345;
	const auto                                          next  = [&state] {
        state = state * 1664525U + 1013904223U;
        return state >> 16U;
	};
	const auto low = [&] {
		return std::min(position, anchor);
	};
	const auto high = [&] {
		return std::max(position, anchor);
	};
	const auto erase_selection = [&] {
		const std::size_t from = low();
		model.erase(model.begin() + static_cast<std::ptrdiff_t>(from),
					model.begin() + static_cast<std::ptrdiff_t>(high()));
		position = from;
		anchor   = from;
	};
	// The byte offset of the boundary after `characters` characters.
	const auto byte_offset = [&](const std::size_t characters) {
		std::size_t bytes = 0;
		for (std::size_t index = 0; index < characters; ++index) {
			bytes += model[index].size();
		}
		return bytes;
	};

	for (int step = 0; step < 3000; ++step) {
		keyboard.typed.clear();
		keyboard.pressed.clear();
		keyboard.shift   = false;
		keyboard.control = false;
		// Drawn on every step so that the sequence does not depend on the kind of step.
		const bool        shift = next() % 2U == 0U;
		const std::size_t kind  = next() % 15U;

		switch (kind) {
			case 0:
			case 1:
			case 2:
			case 3: {
				const auto &[codepoint, bytes] = alphabet[next() % alphabet.size()];
				keyboard.typed                 = {codepoint};
				if (low() != high()) {
					erase_selection();
				}
				model.insert(model.begin() + static_cast<std::ptrdiff_t>(position), bytes);
				++position;
				anchor = position;
				break;
			}
			case 4:
			case 11:
				keyboard.pressed = {Keyboard::Key::LEFT};
				keyboard.shift   = shift;
				if (!shift && low() != high()) {
					position = low();
					anchor   = position;
				} else {
					position = position > 0 ? position - 1 : 0;
					if (!shift) {
						anchor = position;
					}
				}
				break;
			case 5:
				keyboard.pressed = {Keyboard::Key::RIGHT};
				keyboard.shift   = shift;
				if (!shift && low() != high()) {
					position = high();
					anchor   = position;
				} else {
					position = position < model.size() ? position + 1 : position;
					if (!shift) {
						anchor = position;
					}
				}
				break;
			case 6:
				keyboard.pressed = {Keyboard::Key::HOME};
				keyboard.shift   = shift;
				position         = 0;
				if (!shift) {
					anchor = position;
				}
				break;
			case 7:
				keyboard.pressed = {Keyboard::Key::END};
				keyboard.shift   = shift;
				position         = model.size();
				if (!shift) {
					anchor = position;
				}
				break;
			case 8:
				keyboard.pressed = {Keyboard::Key::BACKSPACE};
				if (low() != high()) {
					erase_selection();
				} else if (position > 0) {
					model.erase(model.begin() + static_cast<std::ptrdiff_t>(position) - 1);
					--position;
					anchor = position;
				}
				break;
			case 9:
				keyboard.pressed = {Keyboard::Key::DELETE_FORWARD};
				if (low() != high()) {
					erase_selection();
				} else if (position < model.size()) {
					model.erase(model.begin() + static_cast<std::ptrdiff_t>(position));
				}
				break;
			case 12:
			case 13: {
				keyboard.pressed = {kind == 12 ? Keyboard::Key::C : Keyboard::Key::X};
				keyboard.control = true;
				if (low() != high()) {
					std::string copied;
					for (std::size_t index = low(); index < high(); ++index) {
						copied += model[index];
					}
					expected_clipboard = copied;
					clipboard_characters.assign(model.begin() + static_cast<std::ptrdiff_t>(low()),
												model.begin() + static_cast<std::ptrdiff_t>(high()));
					if (kind == 13) {
						erase_selection();
					}
				}
				break;
			}
			case 14:
				keyboard.pressed = {Keyboard::Key::V};
				keyboard.control = true;
				if (!clipboard_characters.empty()) {
					if (low() != high()) {
						erase_selection();
					}
					model.insert(model.begin() + static_cast<std::ptrdiff_t>(position),
								 clipboard_characters.begin(),
								 clipboard_characters.end());
					position += clipboard_characters.size();
					anchor = position;
				}
				break;
			default:
				keyboard.pressed = {Keyboard::Key::A};
				keyboard.control = true;
				anchor           = 0;
				position         = model.size();
				break;
		}
		frame();

		std::string expected_text;
		for (const auto &character : model) {
			expected_text += character;
		}
		ASSERT_EQ(input.get_text(), expected_text) << "step " << step;
		ASSERT_EQ(input.get_cursor(), byte_offset(position)) << "step " << step;
		ASSERT_EQ(input.get_anchor(), byte_offset(anchor)) << "step " << step;
		ASSERT_EQ(input.has_selection(), position != anchor) << "step " << step;
		ASSERT_EQ(keyboard.clipboard, expected_clipboard) << "step " << step;
		ASSERT_TRUE(Utf8::is_valid(input.get_text())) << "step " << step;
		ASSERT_TRUE(Utf8::is_boundary(input.get_text(), input.get_cursor())) << "step " << step;
		ASSERT_TRUE(Utf8::is_boundary(input.get_text(), input.get_anchor())) << "step " << step;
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

TEST_F(GuiTextInput, TheCursorStaysVisibleWhenTextExtendsPastTheBox) {
	input.set_text("abcdefghijklm");

	const auto bounds = input.get_bounds();

	EXPECT_LE(input.cursor_x(), bounds.right().value - LowLevel::TextInput::text_padding);
	EXPECT_GE(input.cursor_x(), bounds.left().value + LowLevel::TextInput::text_padding);
}

TEST_F(GuiTextInput, MovingTheCursorToTheStartScrollsBackToTheBeginning) {
	input.set_text("abcdefghijklm");
	focus();
	press(Keyboard::Key::HOME);

	EXPECT_FLOAT_EQ(input.cursor_x(), input.get_bounds().left().value + LowLevel::TextInput::text_padding);
}

TEST_F(GuiTextInput, ClickingUsesTheScrolledTextPosition) {
	input.set_text("abcdefghijkl");

	click(input, mouse, Geometry::Position{2.0F, 0.0F});

	EXPECT_EQ(input.get_cursor(), 8U);
	EXPECT_FLOAT_EQ(input.cursor_x(), 2.0F);
}

TEST_F(GuiTextInput, SelectionGeometryUsesTheScrolledTextPosition) {
	input.set_text("abcdefghijkl");
	focus();
	press(Keyboard::Key::LEFT, true);

	const auto selection = input.selection_bounds(no_origin);
	ASSERT_TRUE(selection.has_value());
	EXPECT_FLOAT_EQ(selection->left().value, 32.0F);
	EXPECT_FLOAT_EQ(selection->right().value, 42.0F);
}

TEST_F(GuiTextInput, ClearingLongTextResetsTheHorizontalScroll) {
	input.set_text("abcdefghijklm");
	focus();
	press(Keyboard::Key::A, false, true);
	press(Keyboard::Key::BACKSPACE);

	EXPECT_TRUE(input.get_text().empty());
	EXPECT_FLOAT_EQ(input.cursor_x(), input.get_bounds().left().value + LowLevel::TextInput::text_padding);
}

TEST_F(GuiTextInput, ClearResetsEditingStateButPreservesFocus) {
	input.set_text("abcdefghijklm");
	focus();
	press(Keyboard::Key::LEFT, true);
	ASSERT_TRUE(input.has_selection());

	input.clear();

	EXPECT_TRUE(input.get_text().empty());
	EXPECT_EQ(input.get_cursor(), 0U);
	EXPECT_EQ(input.get_anchor(), 0U);
	EXPECT_FALSE(input.has_selection());
	EXPECT_TRUE(input.is_focused());
	EXPECT_FLOAT_EQ(input.cursor_x(), input.get_bounds().left().value + LowLevel::TextInput::text_padding);
}

TEST_F(GuiTextInput, ExtractInputMovesTheTextAndClearsEditingStateAndFocus) {
	input.set_text("abcdefghijklm");
	focus();
	press(Keyboard::Key::LEFT, true);
	ASSERT_TRUE(input.has_selection());

	const std::string extracted = input.extract_input();

	EXPECT_EQ(extracted, "abcdefghijklm");
	EXPECT_TRUE(input.get_text().empty());
	EXPECT_EQ(input.get_cursor(), 0U);
	EXPECT_EQ(input.get_anchor(), 0U);
	EXPECT_FALSE(input.has_selection());
	EXPECT_FALSE(input.is_focused());
	EXPECT_FLOAT_EQ(input.cursor_x(), input.get_bounds().left().value + LowLevel::TextInput::text_padding);
}

TEST_F(GuiTextInput, TypingPastTheRightEdgeScrollsTheCursorIntoView) {
	focus();
	for (const char character : std::string{"abcdefghijklm"}) {
		keyboard.typed.push_back(static_cast<char32_t>(character));
	}
	frame();

	EXPECT_LE(input.cursor_x(), input.get_bounds().right().value - LowLevel::TextInput::text_padding);
	EXPECT_EQ(input.get_text(), "abcdefghijklm");
}

TEST_F(GuiTextInput, SelectingAllKeepsTheCursorVisible) {
	input.set_text("abcdefghijklm");
	focus();
	press(Keyboard::Key::HOME);
	press(Keyboard::Key::A, false, true);

	EXPECT_TRUE(input.has_selection());
	EXPECT_LE(input.cursor_x(), input.get_bounds().right().value - LowLevel::TextInput::text_padding);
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

// ---- Selection ----

TEST_F(GuiTextInput, NothingIsSelectedAtFirstAndTheAnchorFollowsTheCursor) {
	focus();
	input.set_text("abc");

	EXPECT_FALSE(input.has_selection());
	EXPECT_EQ(input.get_anchor(), 3U);

	press(Keyboard::Key::LEFT);
	EXPECT_EQ(input.get_cursor(), 2U);
	EXPECT_EQ(input.get_anchor(), 2U);
	EXPECT_FALSE(input.has_selection());
}

TEST_F(GuiTextInput, ShiftLeftSelectsBackwardAndKeepsTheAnchorWhereItStarted) {
	focus();
	input.set_text("hello");

	press(Keyboard::Key::LEFT, true);
	press(Keyboard::Key::LEFT, true);

	EXPECT_EQ(input.get_anchor(), 5U);
	EXPECT_EQ(input.get_cursor(), 3U);
	EXPECT_TRUE(input.has_selection());
	EXPECT_EQ(input.selection_start(), 3U);
	EXPECT_EQ(input.selection_end(), 5U);
	EXPECT_EQ(input.get_text(), "hello");
}

TEST_F(GuiTextInput, ShiftRightSelectsForward) {
	focus();
	input.set_text("hello");
	press(Keyboard::Key::HOME);

	press(Keyboard::Key::RIGHT, true);
	press(Keyboard::Key::RIGHT, true);

	EXPECT_EQ(input.get_anchor(), 0U);
	EXPECT_EQ(input.get_cursor(), 2U);
	EXPECT_EQ(input.selection_start(), 0U);
	EXPECT_EQ(input.selection_end(), 2U);
}

// The reason the anchor exists: the same two keys must shrink what they grew, and then grow it
// the other way from the same starting point.
TEST_F(GuiTextInput, ShiftArrowsShrinkTheSelectionAndCanCrossTheAnchor) {
	focus();
	input.set_text("hello");
	press(Keyboard::Key::HOME);
	press(Keyboard::Key::RIGHT);
	press(Keyboard::Key::RIGHT);

	press(Keyboard::Key::LEFT, true);
	EXPECT_EQ(input.selection_start(), 1U);
	EXPECT_EQ(input.selection_end(), 2U);

	press(Keyboard::Key::RIGHT, true);
	EXPECT_FALSE(input.has_selection());
	EXPECT_EQ(input.get_anchor(), 2U);

	press(Keyboard::Key::RIGHT, true);
	press(Keyboard::Key::RIGHT, true);
	EXPECT_EQ(input.get_anchor(), 2U);
	EXPECT_EQ(input.get_cursor(), 4U);
	EXPECT_EQ(input.selection_start(), 2U);
	EXPECT_EQ(input.selection_end(), 4U);
}

TEST_F(GuiTextInput, ShiftHomeAndShiftEndSelectToTheEdgesFromTheAnchor) {
	focus();
	input.set_text("hello");
	press(Keyboard::Key::HOME);
	press(Keyboard::Key::RIGHT);
	press(Keyboard::Key::RIGHT);

	press(Keyboard::Key::END, true);
	EXPECT_EQ(input.get_anchor(), 2U);
	EXPECT_EQ(input.get_cursor(), 5U);

	press(Keyboard::Key::HOME, true);
	EXPECT_EQ(input.get_anchor(), 2U);
	EXPECT_EQ(input.get_cursor(), 0U);
}

TEST_F(GuiTextInput, ShiftArrowsAtTheEndsOfTheTextSelectNothing) {
	focus();
	input.set_text("hello");

	press(Keyboard::Key::RIGHT, true);
	EXPECT_FALSE(input.has_selection());

	press(Keyboard::Key::HOME);
	press(Keyboard::Key::LEFT, true);
	EXPECT_FALSE(input.has_selection());
	EXPECT_EQ(input.get_cursor(), 0U);
}

TEST_F(GuiTextInput, ShiftArrowsSelectWholeMultiByteCharacters) {
	focus();
	// "a", "ã" (2 bytes) and "€" (3 bytes).
	input.set_text("a\xC3\xA3\xE2\x82\xAC");

	press(Keyboard::Key::LEFT, true);
	EXPECT_EQ(input.get_anchor(), 6U);
	EXPECT_EQ(input.get_cursor(), 3U);

	press(Keyboard::Key::LEFT, true);
	EXPECT_EQ(input.get_cursor(), 1U);
	EXPECT_TRUE(Utf8::is_boundary(input.get_text(), input.get_cursor()));
	EXPECT_EQ(input.get_text().substr(input.selection_start(), input.selection_end() - input.selection_start()),
			  "\xC3\xA3\xE2\x82\xAC");
}

TEST_F(GuiTextInput, LeftWithoutShiftGoesToTheStartOfTheSelectionWhicheverWayItWasMade) {
	select_ell();
	press(Keyboard::Key::LEFT);
	EXPECT_EQ(input.get_cursor(), 1U);
	EXPECT_EQ(input.get_anchor(), 1U);
	EXPECT_FALSE(input.has_selection());

	// Backwards: the anchor is the end of the selection, the cursor its start.
	input.set_text("hello");
	for (int count = 0; count < 3; ++count) {
		press(Keyboard::Key::LEFT, true);
	}
	press(Keyboard::Key::LEFT);
	EXPECT_EQ(input.get_cursor(), 2U);
	EXPECT_FALSE(input.has_selection());
}

TEST_F(GuiTextInput, RightWithoutShiftGoesToTheEndOfTheSelectionWhicheverWayItWasMade) {
	select_ell();
	press(Keyboard::Key::RIGHT);
	EXPECT_EQ(input.get_cursor(), 4U);
	EXPECT_EQ(input.get_anchor(), 4U);
	EXPECT_FALSE(input.has_selection());

	input.set_text("hello");
	for (int count = 0; count < 3; ++count) {
		press(Keyboard::Key::LEFT, true);
	}
	press(Keyboard::Key::RIGHT);
	EXPECT_EQ(input.get_cursor(), 5U);
	EXPECT_FALSE(input.has_selection());
}

TEST_F(GuiTextInput, HomeAndEndWithoutShiftCancelTheSelectionAndGoToTheEdgeOfTheLine) {
	select_ell();
	press(Keyboard::Key::HOME);
	EXPECT_EQ(input.get_cursor(), 0U);
	EXPECT_EQ(input.get_anchor(), 0U);

	select_ell();
	press(Keyboard::Key::END);
	EXPECT_EQ(input.get_cursor(), 5U);
	EXPECT_EQ(input.get_anchor(), 5U);
}

TEST_F(GuiTextInput, ControlASelectsEverythingWhereverTheCursorIs) {
	focus();
	input.set_text("hello");
	press(Keyboard::Key::HOME);
	press(Keyboard::Key::RIGHT);
	press(Keyboard::Key::RIGHT);

	press(Keyboard::Key::A, false, true);

	EXPECT_EQ(input.get_anchor(), 0U);
	EXPECT_EQ(input.get_cursor(), 5U);
	EXPECT_EQ(input.selection_start(), 0U);
	EXPECT_EQ(input.selection_end(), 5U);
}

TEST_F(GuiTextInput, ControlAOnAnEmptyTextSelectsNothing) {
	focus();
	press(Keyboard::Key::A, false, true);
	EXPECT_FALSE(input.has_selection());
	EXPECT_EQ(input.get_cursor(), 0U);
}

TEST_F(GuiTextInput, TheAKeyWithoutControlSelectsNothing) {
	focus();
	input.set_text("hello");
	press(Keyboard::Key::A);
	EXPECT_FALSE(input.has_selection());
}

TEST_F(GuiTextInput, ControlAOnAnUnfocusedBoxDoesNothing) {
	input.set_text("hello");
	press(Keyboard::Key::A, false, true);
	EXPECT_FALSE(input.has_selection());
}

TEST_F(GuiTextInput, TypingReplacesTheWholeSelection) {
	select_ell();
	keyboard.typed = {U'X'};
	frame();

	EXPECT_EQ(input.get_text(), "hXo");
	EXPECT_EQ(input.get_cursor(), 2U);
	EXPECT_FALSE(input.has_selection());
}

TEST_F(GuiTextInput, TypingReplacesASelectionMadeBackward) {
	focus();
	input.set_text("hello");
	for (int count = 0; count < 3; ++count) {
		press(Keyboard::Key::LEFT, true);
	}
	keyboard.typed = {U'X'};
	frame();

	EXPECT_EQ(input.get_text(), "heX");
	EXPECT_EQ(input.get_cursor(), 3U);
	EXPECT_FALSE(input.has_selection());
}

TEST_F(GuiTextInput, SeveralCharactersInOneFrameReplaceTheSelectionOnlyOnce) {
	select_ell();
	keyboard.typed = {U'X', U'Y'};
	frame();

	EXPECT_EQ(input.get_text(), "hXYo");
	EXPECT_EQ(input.get_cursor(), 3U);
}

TEST_F(GuiTextInput, ACharacterTheBoxIgnoresLeavesTheSelectionAlone) {
	select_ell();
	keyboard.typed = {U'\t'};
	frame();

	EXPECT_EQ(input.get_text(), "hello");
	EXPECT_EQ(input.get_anchor(), 1U);
	EXPECT_EQ(input.get_cursor(), 4U);
}

TEST_F(GuiTextInput, BackspaceRemovesTheSelectionAndNothingElse) {
	select_ell();
	press(Keyboard::Key::BACKSPACE);

	EXPECT_EQ(input.get_text(), "ho");
	EXPECT_EQ(input.get_cursor(), 1U);
	EXPECT_FALSE(input.has_selection());
}

TEST_F(GuiTextInput, BackspaceRemovesASelectionMadeBackwardAndNothingElse) {
	focus();
	input.set_text("hello");
	for (int count = 0; count < 3; ++count) {
		press(Keyboard::Key::LEFT, true);
	}
	press(Keyboard::Key::BACKSPACE);

	EXPECT_EQ(input.get_text(), "he");
	EXPECT_EQ(input.get_cursor(), 2U);
	EXPECT_FALSE(input.has_selection());
}

TEST_F(GuiTextInput, DeleteRemovesTheSelectionAndNothingElse) {
	select_ell();
	press(Keyboard::Key::DELETE_FORWARD);

	EXPECT_EQ(input.get_text(), "ho");
	EXPECT_EQ(input.get_cursor(), 1U);
	EXPECT_FALSE(input.has_selection());
}

TEST_F(GuiTextInput, AClickInsideTheBoxClearsTheSelection) {
	select_ell();
	click(input, mouse, inside_the_box);

	EXPECT_FALSE(input.has_selection());
	EXPECT_EQ(input.get_anchor(), input.get_cursor());
}

TEST_F(GuiTextInput, SetTextClearsTheSelection) {
	select_ell();
	input.set_text("new");

	EXPECT_FALSE(input.has_selection());
	EXPECT_EQ(input.get_anchor(), 3U);
	EXPECT_EQ(input.get_cursor(), 3U);
}

TEST_F(GuiTextInput, AClickOutsideTheBoxClearsTheSelectionAndKeepsTheCursor) {
	select_ell();
	click(input, mouse, outside_the_box);

	EXPECT_FALSE(input.is_focused());
	EXPECT_FALSE(input.has_selection());
	EXPECT_EQ(input.get_cursor(), 4U);
	EXPECT_EQ(input.get_anchor(), 4U);
}

TEST_F(GuiTextInput, TheSelectionStaysWhileTheBoxKeepsFocusAndNothingHappens) {
	select_ell();
	frame();
	frame();

	EXPECT_TRUE(input.is_focused());
	EXPECT_EQ(input.get_anchor(), 1U);
	EXPECT_EQ(input.get_cursor(), 4U);
}

// ---- Selection highlight ----
// The box spans x from -50 to 50, so its text starts at -42, and every byte is 10 wide. The font
// is 20 tall and the box is centered at y 0, so the highlight spans y from -10 to 10.

TEST_F(GuiTextInput, NothingSelectedHasNoHighlight) {
	focus();
	input.set_text("hello");

	EXPECT_FALSE(input.selection_bounds(no_origin).has_value());
}

TEST_F(GuiTextInput, TheHighlightSpansTheSelectedTextAndIsAsTallAsTheFont) {
	select_ell();

	const auto bounds = input.selection_bounds(no_origin);
	ASSERT_TRUE(bounds.has_value());
	// From -42 + 10 = -32 to -42 + 40 = -2.
	EXPECT_EQ(*bounds, Geometry::Rectangle(Geometry::Position{-17, 0}, Geometry::Width{30}, Geometry::Height{20}));
}

TEST_F(GuiTextInput, ASelectionMadeBackwardHasTheSameHighlight) {
	focus();
	input.set_text("hello");
	// "llo": the anchor is at the end and the cursor at 2.
	for (int count = 0; count < 3; ++count) {
		press(Keyboard::Key::LEFT, true);
	}

	const auto bounds = input.selection_bounds(no_origin);
	ASSERT_TRUE(bounds.has_value());
	// From -42 + 20 = -22 to -42 + 50 = 8.
	EXPECT_EQ(*bounds, Geometry::Rectangle(Geometry::Position{-7, 0}, Geometry::Width{30}, Geometry::Height{20}));
}

TEST_F(GuiTextInput, TheHighlightMovesWithThePanelOrigin) {
	select_ell();

	const auto bounds = input.selection_bounds(Geometry::Position{100, 50});
	ASSERT_TRUE(bounds.has_value());
	EXPECT_EQ(*bounds, Geometry::Rectangle(Geometry::Position{83, 50}, Geometry::Width{30}, Geometry::Height{20}));
}

TEST_F(GuiTextInput, TheHighlightCoversWholeMultiByteCharacters) {
	focus();
	// "a", "ã" (2 bytes), "b". Selecting only the "ã" is 20 wide, 2 bytes at 10 each.
	input.set_text("a\xC3\xA3"
				   "b");
	press(Keyboard::Key::END);
	press(Keyboard::Key::LEFT);
	press(Keyboard::Key::LEFT, true);

	const auto bounds = input.selection_bounds(no_origin);
	ASSERT_TRUE(bounds.has_value());
	EXPECT_EQ(bounds->width.value(), 20.0);
	EXPECT_EQ(bounds->left().value, -32.0F);
}

TEST_F(GuiTextInput, ASelectionWithNoMeasuredWidthHasNoHighlightAndDoesNotThrow) {
	ScriptedKeyboard zero_keyboard;
	ScriptedMouse    zero_mouse;
	auto             zero_width = make_input(zero_keyboard, zero_mouse, [](const std::string_view, const int32_t) {
        return Opsiamethystos::Drivers::Font::TextMeasurement{0.0F, 20.0F};
    });
	click(zero_width, zero_mouse, right_edge_of_the_box);
	zero_width.set_text("abc");
	zero_keyboard.pressed = {Keyboard::Key::A};
	zero_keyboard.control = true;
	zero_width.handle_input(no_origin);

	ASSERT_TRUE(zero_width.has_selection());
	EXPECT_NO_THROW(static_cast<void>(zero_width.selection_bounds(no_origin)));
	EXPECT_FALSE(zero_width.selection_bounds(no_origin).has_value());
}

// ---- Selection color ----

TEST_F(GuiTextInput, TheSelectionColorDefaultsToTheTextColorAtLowOpacity) {
	// The background and the text have different colors, so the default can only come from the text.
	const LowLevel::TextInput box{
		Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{30}},
		White,
		Black,
		KShared::Math::LV::CT::GreaterThanZeroValue<int>{20},
		keyboard.source(),
		mouse.source(),
		ten_per_byte};

	EXPECT_EQ(box.get_selection_color(), Black.with_alpha(Alpha{LowLevel::TextInput::selection_opacity}));
}

TEST_F(GuiTextInput, ASelectionColorPassedToTheConstructorIsUsedExactlyAsGiven) {
	// An alpha that is neither the default opacity nor fully opaque, to see that it is not rewritten.
	const auto                given = Red.with_alpha(Alpha{0.8F});
	const LowLevel::TextInput box{
		Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{30}},
		White,
		Black,
		KShared::Math::LV::CT::GreaterThanZeroValue<int>{20},
		keyboard.source(),
		mouse.source(),
		ten_per_byte,
		given};

	EXPECT_EQ(box.get_selection_color(), given);
}

// ---- Selecting with the mouse ----
// With "hello" in the box, the boundary at byte offset i is at x = -42 + 10 * i, so -42, -32, -22,
// -12, -2 and 8. The press and the drag land exactly on them to keep the numbers exact.

TEST_F(GuiTextInput, DraggingSelectsFromThePressToTheMouse) {
	input.set_text("hello");
	press_mouse({-32, 0});
	EXPECT_FALSE(input.has_selection());

	move_mouse_to({-2, 0});

	EXPECT_EQ(input.get_anchor(), 1U);
	EXPECT_EQ(input.get_cursor(), 4U);
	EXPECT_EQ(input.selection_start(), 1U);
	EXPECT_EQ(input.selection_end(), 4U);
}

TEST_F(GuiTextInput, DraggingBackwardKeepsThePressAsTheAnchor) {
	input.set_text("hello");
	press_mouse({-2, 0});
	move_mouse_to({-32, 0});

	EXPECT_EQ(input.get_anchor(), 4U);
	EXPECT_EQ(input.get_cursor(), 1U);
	EXPECT_EQ(input.selection_start(), 1U);
	EXPECT_EQ(input.selection_end(), 4U);
}

TEST_F(GuiTextInput, ADragCanCrossThePressPoint) {
	input.set_text("hello");
	press_mouse({-22, 0});

	move_mouse_to({8, 0});
	EXPECT_EQ(input.get_cursor(), 5U);
	move_mouse_to({-42, 0});
	EXPECT_EQ(input.get_cursor(), 0U);
	EXPECT_EQ(input.get_anchor(), 2U);
}

TEST_F(GuiTextInput, DraggingPastTheEdgesOfTheBoxSelectsToTheEndsAndKeepsTheFocus) {
	input.set_text("hello");
	press_mouse({-22, 0});

	move_mouse_to({500, 300});
	EXPECT_EQ(input.get_cursor(), 5U);
	EXPECT_TRUE(input.is_focused());

	move_mouse_to({-500, -300});
	EXPECT_EQ(input.get_cursor(), 0U);
	EXPECT_EQ(input.get_anchor(), 2U);
	EXPECT_TRUE(input.is_focused());
}

TEST_F(GuiTextInput, ADragFollowsThePanelOrigin) {
	const Geometry::Position origin{100, 0};
	input.set_text("hello");
	press_mouse({68, 0}, origin);
	move_mouse_to({98, 0}, origin);

	EXPECT_EQ(input.get_anchor(), 1U);
	EXPECT_EQ(input.get_cursor(), 4U);
}

TEST_F(GuiTextInput, ADragNeverStopsInsideAMultiByteCharacter) {
	// "a", "€" (3 bytes), "b": the boundaries are the offsets 0, 1, 4 and 5.
	input.set_text("a\xE2\x82\xAC"
				   "b");
	press_mouse({-42, 0});

	// x = -12 is where the offset 3, inside the "€", would be: the closest boundary is 4.
	move_mouse_to({-12, 0});

	EXPECT_EQ(input.get_cursor(), 4U);
	EXPECT_TRUE(Utf8::is_boundary(input.get_text(), input.get_cursor()));
}

TEST_F(GuiTextInput, ReleasingTheButtonEndsTheDragAndKeepsTheSelection) {
	input.set_text("hello");
	press_mouse({-32, 0});
	move_mouse_to({-2, 0});
	release_mouse();

	move_mouse_to({8, 0});

	EXPECT_EQ(input.get_anchor(), 1U);
	EXPECT_EQ(input.get_cursor(), 4U);
	EXPECT_TRUE(input.has_selection());
}

TEST_F(GuiTextInput, HoldingTheButtonAgainWithoutAPressInsideDoesNotResumeTheDrag) {
	input.set_text("hello");
	press_mouse({-32, 0});
	release_mouse();

	// The button is held again, but the press that did it was not inside this box.
	mouse.left_down = true;
	move_mouse_to({8, 0});

	EXPECT_EQ(input.get_cursor(), 1U);
	EXPECT_FALSE(input.has_selection());
}

TEST_F(GuiTextInput, ADragThatStartedOutsideTheBoxDoesNothing) {
	input.set_text("hello");
	press_mouse(outside_the_box);

	move_mouse_to({-2, 0});

	EXPECT_FALSE(input.is_focused());
	EXPECT_FALSE(input.has_selection());
	EXPECT_EQ(input.get_cursor(), 5U);
}

TEST_F(GuiTextInput, APressOutsideTheBoxEndsTheDrag) {
	input.set_text("hello");
	press_mouse({-32, 0});
	press_mouse(outside_the_box);

	move_mouse_to({-2, 0});

	EXPECT_FALSE(input.is_focused());
	EXPECT_FALSE(input.has_selection());
	EXPECT_EQ(input.get_cursor(), 1U);
}

TEST_F(GuiTextInput, AClickReleasedInTheSameFrameSelectsNothingEvenIfTheMouseMovesAfterwards) {
	input.set_text("hello");
	// The helper goes down and does not hold the button, so this frame already has it released.
	click(input, mouse, Geometry::Position{-32, 0});

	move_mouse_to({-2, 0});

	EXPECT_EQ(input.get_cursor(), 1U);
	EXPECT_FALSE(input.has_selection());
}

// ---- Copy and cut ----

TEST_F(GuiTextInput, ControlCCopiesTheSelectionAndLeavesTheTextAndTheSelectionAlone) {
	select_ell();
	press(Keyboard::Key::C, false, true);

	EXPECT_EQ(keyboard.clipboard, "ell");
	EXPECT_EQ(input.get_text(), "hello");
	EXPECT_EQ(input.get_anchor(), 1U);
	EXPECT_EQ(input.get_cursor(), 4U);
}

TEST_F(GuiTextInput, ControlCCopiesASelectionMadeBackward) {
	focus();
	input.set_text("hello");
	for (int count = 0; count < 3; ++count) {
		press(Keyboard::Key::LEFT, true);
	}
	press(Keyboard::Key::C, false, true);

	EXPECT_EQ(keyboard.clipboard, "llo");
}

TEST_F(GuiTextInput, ControlCCopiesWholeMultiByteCharacters) {
	focus();
	input.set_text("a\xE2\x82\xAC"
				   "b");
	press(Keyboard::Key::HOME);
	press(Keyboard::Key::RIGHT);
	press(Keyboard::Key::RIGHT, true);

	press(Keyboard::Key::C, false, true);

	EXPECT_EQ(keyboard.clipboard, "\xE2\x82\xAC");
}

TEST_F(GuiTextInput, ControlXCopiesTheSelectionAndRemovesIt) {
	select_ell();
	press(Keyboard::Key::X, false, true);

	EXPECT_EQ(keyboard.clipboard, "ell");
	EXPECT_EQ(input.get_text(), "ho");
	EXPECT_EQ(input.get_cursor(), 1U);
	EXPECT_FALSE(input.has_selection());
}

TEST_F(GuiTextInput, CopyAndCutWithNothingSelectedDoNothing) {
	keyboard.clipboard = "keep";
	focus();
	input.set_text("hello");

	press(Keyboard::Key::C, false, true);
	press(Keyboard::Key::X, false, true);

	EXPECT_EQ(keyboard.clipboard, "keep");
	EXPECT_EQ(input.get_text(), "hello");
}

TEST_F(GuiTextInput, TheCAndXKeysWithoutControlDoNothing) {
	select_ell();

	press(Keyboard::Key::C);
	press(Keyboard::Key::X);

	EXPECT_FALSE(keyboard.clipboard.has_value());
	EXPECT_EQ(input.get_text(), "hello");
	EXPECT_TRUE(input.has_selection());
}

// ---- Paste ----

TEST_F(GuiTextInput, ControlVPastesTheClipboardAtTheCursor) {
	keyboard.clipboard = "XY";
	focus();
	input.set_text("hello");
	press(Keyboard::Key::HOME);
	press(Keyboard::Key::RIGHT);

	press(Keyboard::Key::V, false, true);

	EXPECT_EQ(input.get_text(), "hXYello");
	EXPECT_EQ(input.get_cursor(), 3U);
	EXPECT_FALSE(input.has_selection());
}

TEST_F(GuiTextInput, ControlVReplacesTheSelection) {
	select_ell();
	keyboard.clipboard = "XY";

	press(Keyboard::Key::V, false, true);

	EXPECT_EQ(input.get_text(), "hXYo");
	EXPECT_EQ(input.get_cursor(), 3U);
	EXPECT_FALSE(input.has_selection());
}

TEST_F(GuiTextInput, WhatWasCopiedCanBePasted) {
	select_ell();
	press(Keyboard::Key::C, false, true);
	press(Keyboard::Key::END);

	press(Keyboard::Key::V, false, true);

	EXPECT_EQ(input.get_text(), "helloell");
	EXPECT_EQ(input.get_cursor(), 8U);
}

TEST_F(GuiTextInput, PasteTurnsLineBreaksAndTabsIntoSpaces) {
	keyboard.clipboard = "one\ntwo\r\nthree\rfour\tfive";
	focus();

	press(Keyboard::Key::V, false, true);

	EXPECT_EQ(input.get_text(), "one two three four five");
}

TEST_F(GuiTextInput, PasteTurnsEachLineBreakIntoOneSpaceAndACRLFCountsOnce) {
	focus();

	keyboard.clipboard = "a\n\nb";
	press(Keyboard::Key::V, false, true);
	EXPECT_EQ(input.get_text(), "a  b");

	input.set_text("");
	keyboard.clipboard = "a\n\rb";
	press(Keyboard::Key::V, false, true);
	EXPECT_EQ(input.get_text(), "a  b");

	input.set_text("");
	keyboard.clipboard = "a\r\nb";
	press(Keyboard::Key::V, false, true);
	EXPECT_EQ(input.get_text(), "a b");
}

TEST_F(GuiTextInput, PasteDropsOtherControlCharactersAndKeepsTheRest) {
	// 0x01 and 0x7F are controls and U+0085 is a C1 control. U+00A0, a no-break space, is not one.
	keyboard.clipboard = "a\x01"
						 "b\x7F"
						 "c\xC2\x85"
						 "d\xC2\xA0"
						 "e";
	focus();

	press(Keyboard::Key::V, false, true);

	EXPECT_EQ(input.get_text(),
			  "abcd\xC2\xA0"
			  "e");
}

TEST_F(GuiTextInput, PasteKeepsMultiByteCharactersWhole) {
	keyboard.clipboard = "\xC3\xA3\xE2\x82\xAC\xF0\x9F\x98\x80";
	focus();

	press(Keyboard::Key::V, false, true);

	EXPECT_EQ(input.get_text(), "\xC3\xA3\xE2\x82\xAC\xF0\x9F\x98\x80");
	EXPECT_EQ(input.get_cursor(), 9U);
}

TEST_F(GuiTextInput, PasteOfInvalidUtf8DoesNothingAndKeepsTheSelection) {
	select_ell();
	keyboard.clipboard = "a\xFF"
						 "b";

	press(Keyboard::Key::V, false, true);

	EXPECT_EQ(input.get_text(), "hello");
	EXPECT_TRUE(Utf8::is_valid(input.get_text()));
	EXPECT_EQ(input.get_anchor(), 1U);
	EXPECT_EQ(input.get_cursor(), 4U);
}

TEST_F(GuiTextInput, PasteWithNoTextOnTheClipboardKeepsTheSelection) {
	select_ell();
	keyboard.clipboard.reset();

	press(Keyboard::Key::V, false, true);

	EXPECT_EQ(input.get_text(), "hello");
	EXPECT_TRUE(input.has_selection());
}

TEST_F(GuiTextInput, PasteOfAnEmptyTextKeepsTheSelection) {
	select_ell();
	keyboard.clipboard = "";

	press(Keyboard::Key::V, false, true);

	EXPECT_EQ(input.get_text(), "hello");
	EXPECT_TRUE(input.has_selection());
}

TEST_F(GuiTextInput, PasteOfOnlyDroppedCharactersKeepsTheSelection) {
	select_ell();
	keyboard.clipboard = "\x01\x02";

	press(Keyboard::Key::V, false, true);

	EXPECT_EQ(input.get_text(), "hello");
	EXPECT_TRUE(input.has_selection());
}

TEST_F(GuiTextInput, TheVKeyWithoutControlPastesNothing) {
	keyboard.clipboard = "X";
	select_ell();

	press(Keyboard::Key::V);

	EXPECT_EQ(input.get_text(), "hello");
}

TEST_F(GuiTextInput, AnUnfocusedBoxIgnoresPaste) {
	keyboard.clipboard = "X";
	input.set_text("hello");

	press(Keyboard::Key::V, false, true);

	EXPECT_EQ(input.get_text(), "hello");
	EXPECT_EQ(keyboard.clipboard_reads, 0);
}

TEST_F(GuiTextInput, PasteHasNoSizeLimit) {
	keyboard.clipboard = std::string(100000, 'a');
	focus();

	press(Keyboard::Key::V, false, true);

	EXPECT_EQ(input.get_text().size(), 100000U);
	EXPECT_EQ(input.get_cursor(), 100000U);
}

TEST_F(GuiTextInput, TheClipboardIsReadOnlyWhenTheUserPastes) {
	keyboard.clipboard = "X";
	focus();
	input.set_text("hello");

	keyboard.typed = {U'a'};
	frame();
	press(Keyboard::Key::LEFT);
	press(Keyboard::Key::C, false, true);
	press(Keyboard::Key::V);
	frame();
	EXPECT_EQ(keyboard.clipboard_reads, 0);

	press(Keyboard::Key::V, false, true);
	EXPECT_EQ(keyboard.clipboard_reads, 1);
}
