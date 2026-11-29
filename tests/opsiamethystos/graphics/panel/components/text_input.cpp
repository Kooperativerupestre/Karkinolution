#include <deque>
#include <gtest/gtest.h>
#include <memory>
#include <opsiamethystos/drivers/keyboard.hpp>
#include <opsiamethystos/graphics/panel/components/component.hpp>
#include <opsiamethystos/graphics/panel/components/low_level/text_input.hpp>
#include <opsiamethystos/graphics/panel/components/utf8.hpp>
#include <opsiamethystos/graphics/panel/layout/layout.hpp>
#include <opsiamethystos/graphics/panel/panel.hpp>
#include <set>
#include <shared/core/color.hpp>
#include <stdexcept>
#include <string>

namespace Keyboard   = Opsiamethystos::Drivers::Keyboard;
namespace Geometry   = Opsiamethystos::Math::Geometry;
namespace Components = Opsiamethystos::Graphics::Panel::Components;
namespace LowLevel   = Components::LowLevel;
namespace Layout     = Opsiamethystos::Graphics::Panel::Layout;
namespace Utf8       = Components::Utf8;
using KShared::Colors::Presets::White;

namespace {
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

	LowLevel::TextInput text_input(ScriptedKeyboard &keyboard) {
		return LowLevel::TextInput{
			Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{30}},
			White,
			White,
			KShared::Math::LV::CT::GreaterThanZeroValue<int>{20},
			keyboard.source()};
	}
} // namespace

TEST(GuiTextInput, TypedCharactersAreAppendedInOrder) {
	ScriptedKeyboard keyboard;
	auto             input = text_input(keyboard);

	keyboard.typed = {U'a', U'b', U'c'};
	input.handle_input();
	EXPECT_EQ(input.get_text(), "abc");

	keyboard.typed = {U'd'};
	input.handle_input();
	EXPECT_EQ(input.get_text(), "abcd");
}

TEST(GuiTextInput, AllCharactersQueuedInOneFrameAreRead) {
	ScriptedKeyboard keyboard;
	auto             input = text_input(keyboard);

	keyboard.typed = {U'h', U'e', U'l', U'l', U'o'};
	input.handle_input();

	EXPECT_EQ(input.get_text(), "hello");
	EXPECT_TRUE(keyboard.typed.empty());
}

TEST(GuiTextInput, MultiByteCharactersAreStoredAsWellFormedUtf8) {
	ScriptedKeyboard keyboard;
	auto             input = text_input(keyboard);

	keyboard.typed = {U'a', U'\u00E3', U'\u20AC', U'\U0001F600'};
	input.handle_input();

	EXPECT_EQ(input.get_text(),
			  "a"
			  "\xC3\xA3"
			  "\xE2\x82\xAC"
			  "\xF0\x9F\x98\x80");
	EXPECT_TRUE(Utf8::is_valid(input.get_text()));
}

// A newline or a tab does not belong in a one-line box, and a surrogate or a value past
// U+10FFFF would make Utf8::encode throw inside the render loop.
TEST(GuiTextInput, ControlCharactersAndInvalidCodePointsAreIgnored) {
	ScriptedKeyboard keyboard;
	auto             input = text_input(keyboard);

	keyboard.typed = {U'\n',
					  U'\t',
					  char32_t{0x1F},
					  char32_t{0x7F},
					  char32_t{0x85},
					  char32_t{0xD800},
					  char32_t{0xDFFF},
					  char32_t{0x110000},
					  U'x'};

	EXPECT_NO_THROW(input.handle_input());
	EXPECT_EQ(input.get_text(), "x");
}

TEST(GuiTextInput, BackspaceRemovesTheLastWholeCharacterNotOneByte) {
	ScriptedKeyboard keyboard;
	auto             input = text_input(keyboard);
	keyboard.typed         = {U'a', U'\u20AC'};
	input.handle_input();

	keyboard.pressed = {Keyboard::Key::BACKSPACE};
	input.handle_input();
	EXPECT_EQ(input.get_text(), "a");
	EXPECT_TRUE(Utf8::is_valid(input.get_text()));

	input.handle_input();
	EXPECT_EQ(input.get_text(), "");
}

TEST(GuiTextInput, BackspaceOnEmptyTextDoesNothing) {
	ScriptedKeyboard keyboard;
	auto             input = text_input(keyboard);

	keyboard.pressed = {Keyboard::Key::BACKSPACE};

	EXPECT_NO_THROW(input.handle_input());
	EXPECT_EQ(input.get_text(), "");
}

// The driver reports a repeat as a press, so holding Backspace deletes one character per frame.
TEST(GuiTextInput, BackspaceRepeatsWhileTheKeyKeepsReportingAPress) {
	ScriptedKeyboard keyboard;
	auto             input = text_input(keyboard);
	keyboard.typed         = {U'a', U'b', U'c'};
	input.handle_input();

	keyboard.pressed = {Keyboard::Key::BACKSPACE};
	input.handle_input();
	input.handle_input();

	EXPECT_EQ(input.get_text(), "a");
}

TEST(GuiTextInput, CharactersAreAppliedBeforeBackspaceInTheSameFrame) {
	ScriptedKeyboard keyboard;
	auto             input = text_input(keyboard);
	keyboard.typed         = {U'a'};
	input.handle_input();

	keyboard.typed   = {U'b'};
	keyboard.pressed = {Keyboard::Key::BACKSPACE};
	input.handle_input();

	EXPECT_EQ(input.get_text(), "a");
}

TEST(GuiTextInput, ASourceMissingAFunctionItUsesIsRejectedAtConstruction) {
	ScriptedKeyboard keyboard;
	auto             without_typing = keyboard.source();
	auto             without_keys   = keyboard.source();
	without_typing.typed_character  = nullptr;
	without_keys.key_pressed        = nullptr;

	const auto make = [](Keyboard::Source source) {
		return LowLevel::TextInput{
			Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{100}, Geometry::Height{30}},
			White,
			White,
			KShared::Math::LV::CT::GreaterThanZeroValue<int>{20},
			std::move(source)};
	};

	EXPECT_THROW(static_cast<void>(make(without_typing)), std::invalid_argument);
	EXPECT_THROW(static_cast<void>(make(without_keys)), std::invalid_argument);
	EXPECT_NO_THROW(static_cast<void>(make(keyboard.source())));
}

TEST(GuiTextInput, SetTextRejectsMalformedUtf8AndKeepsThePreviousText) {
	ScriptedKeyboard keyboard;
	auto             input = text_input(keyboard);
	input.set_text("ok");

	EXPECT_THROW(input.set_text("\xC3"), std::invalid_argument);
	EXPECT_EQ(input.get_text(), "ok");

	input.set_text("n\xC3\xA3o");
	EXPECT_EQ(input.get_text(), "n\xC3\xA3o");
}

// The box keeps the size the layout gives it, whatever the text.
TEST(GuiTextInput, ActsAsAFixedBoxInALayout) {
	ScriptedKeyboard keyboard;
	const auto component = std::make_shared<Components::Component>(Components::AllComponents{text_input(keyboard)});
	Opsiamethystos::Graphics::Panel::Panel panel{
		Geometry::Rectangle{Geometry::Position{0, 0}, Geometry::Width{400}, Geometry::Height{100}}};

	EXPECT_EQ(component->preferred_size().width, 100.0);
	EXPECT_EQ(component->preferred_size().height, 30.0);

	ASSERT_TRUE(panel.add(component));
	panel.set_layout(Layout::row({Layout::fixed(150, component)}, {.cross_align = Layout::CrossAlign::START}));
	ASSERT_TRUE(panel.update().has_value());

	const auto &input = std::get<LowLevel::TextInput>(component->get_data());
	EXPECT_EQ(input.get_bounds().width.value(), 150.0);
	EXPECT_EQ(input.get_bounds().height.value(), 30.0);
}
