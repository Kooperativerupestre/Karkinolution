#include "opsiamethystos/graphics/panel/components/medium_level/table.hpp"

#include <gtest/gtest.h>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using Opsiamethystos::Drivers::Keyboard::Key;
using Opsiamethystos::Drivers::Mouse::Buttons;
using namespace Opsiamethystos::Graphics::Panel::Components::MediumLevel;
using KShared::Colors::Presets::Black;
using KShared::Colors::Presets::DarkGray;
using KShared::Colors::Presets::Gray;
using KShared::Colors::Presets::Navy;
using KShared::Colors::Presets::White;
using Opsiamethystos::Math::Geometry::Height;
using Opsiamethystos::Math::Geometry::Position;
using Opsiamethystos::Math::Geometry::Rectangle;
using Opsiamethystos::Math::Geometry::Width;

namespace {
	struct ScriptedMouse {
			Position cursor{0, 0};
			bool     left_went_down = false;
			bool     left_down      = false;
			float    wheel          = 0.0F;

			Opsiamethystos::Drivers::Mouse::Source source() {
				return {.cursor_position =
							[this] {
								return cursor;
							},
						.was_pressed =
							[this](const Buttons button) {
								return left_went_down && button == Buttons::LEFT;
							},
						.is_down =
							[this](const Buttons button) {
								return left_down && button == Buttons::LEFT;
							},
						.wheel_move =
							[this] {
								return wheel;
							}};
			}
	};

	// Scripted arrow and Shift states make keyboard selection deterministic without a window.
	struct ScriptedKeyboard {
			bool        left    = false;
			bool        right   = false;
			bool        up      = false;
			bool        down    = false;
			bool        shift   = false;
			bool        control = false;
			bool        copy    = false;
			std::string clipboard;

			Opsiamethystos::Drivers::Keyboard::Source source() {
				return {.key_pressed =
							[this](const Key key) {
								switch (key) {
									case Key::LEFT:
										return left;
									case Key::RIGHT:
										return right;
									case Key::UP:
										return up;
									case Key::DOWN:
										return down;
									case Key::C:
										return copy;
									default:
										return false;
								}
							},
						.shift_down =
							[this] {
								return shift;
							},
						.control_down =
							[this] {
								return control;
							},
						.set_clipboard_text =
							[this](const std::string_view text) {
								clipboard.assign(text);
							}};
			}
	};

	// Keep repeated geometry setup consistent so tests focus on the table invariant under test.
	Rectangle bounds(const double width = 400.0, const double height = 200.0) {
		return {Position{200, 100}, Width{width}, Height{height}};
	}

	// Scripted input and explicit compact widths preserve predictable cell targets without a graphics window.
	Table make_scrollable_table(ScriptedMouse     &mouse,
								const std::size_t  row_count     = 5,
								ScriptedKeyboard*  keyboard      = nullptr,
								std::vector<Width> column_widths = {Width{90}, Width{90}}) {
		std::vector<std::vector<std::string>> rows;
		for (std::size_t row = 0; row < row_count; ++row) {
			rows.push_back({"row " + std::to_string(row), "value " + std::to_string(row)});
		}
		return Table{Rectangle{Position{0, 0}, Width{200}, Height{100}},
					 {"Name", "Value"},
					 std::move(rows),
					 Height{20},
					 KShared::Math::LV::CT::GreaterThanZeroValue<int>{12},
					 Navy,
					 White,
					 Gray,
					 Black,
					 DarkGray,
					 mouse.source(),
					 KShared::Colors::Presets::Blue,
					 keyboard == nullptr ? Opsiamethystos::Drivers::Keyboard::raylib_source() : keyboard->source(),
					 std::move(column_widths)};
	}

	// Keep wide-table tests concise while allowing each test to choose the width configuration.
	Table make_wide_table(ScriptedMouse    &mouse,
						  ScriptedKeyboard &keyboard,
						  const std::size_t column_count,
						  const std::size_t row_count = 5) {
		std::vector<std::string>              headers;
		std::vector<Width>                    widths;
		std::vector<std::vector<std::string>> rows(row_count);
		for (std::size_t column = 0; column < column_count; ++column) {
			headers.push_back("Column " + std::to_string(column));
			widths.emplace_back(Width{180});
			for (std::size_t row = 0; row < row_count; ++row) {
				rows[row].push_back("R" + std::to_string(row) + "C" + std::to_string(column));
			}
		}
		return Table{Rectangle{Position{0, 0}, Width{200}, Height{100}},
					 std::move(headers),
					 std::move(rows),
					 Height{20},
					 KShared::Math::LV::CT::GreaterThanZeroValue<int>{12},
					 Navy,
					 White,
					 Gray,
					 Black,
					 DarkGray,
					 mouse.source(),
					 KShared::Colors::Presets::Blue,
					 keyboard.source(),
					 std::move(widths)};
	}

	void scroll_by_wheel(Table &table, ScriptedMouse &mouse, const float amount) {
		mouse.cursor = {100, 100};
		mouse.wheel  = amount;
		table.handle_input({100, 100});
		mouse.wheel = 0.0F;
	}

	void click(Table &table, ScriptedMouse &mouse, const Position &position) {
		mouse.cursor         = position;
		mouse.left_went_down = true;
		mouse.left_down      = true;
		table.handle_input({100, 100});
		mouse.left_went_down = false;
		mouse.left_down      = false;
		table.handle_input({100, 100});
	}
} // namespace

TEST(Table, StoresNamedColumnsAndApplicationSuppliedRows) {
	Table table{bounds(), {"Name", "Species"}, {{"Ari", "Crab"}, {"Mira", "Fish"}}};

	EXPECT_EQ(table.headers(), (std::vector<std::string>{"Name", "Species"}));
	EXPECT_EQ(table.rows(), (std::vector<std::vector<std::string>>{{"Ari", "Crab"}, {"Mira", "Fish"}}));
	EXPECT_EQ(table.get_bounds(), bounds());
}

TEST(Table, RequiresAtLeastOneNamedColumn) {
	EXPECT_THROW((Table{bounds(), {}, {}}), std::invalid_argument);
}

TEST(Table, RequiresSpaceForAHeaderAndScrollableBodyViewport) {
	EXPECT_THROW((Table{bounds(400.0, 36.0), {"Name"}, {}}), std::invalid_argument);
}

TEST(Table, RejectsRowsThatDoNotMatchTheColumnCount) {
	EXPECT_THROW((Table{bounds(), {"Name", "Species"}, {{"Ari"}}}), std::invalid_argument);
	EXPECT_THROW((Table{bounds(), {"Name"}, {{"Ari", "Crab"}}}), std::invalid_argument);
}

TEST(Table, RejectsInvalidReplacementWithoutChangingExistingRows) {
	Table table{bounds(), {"Name", "Species"}, {{"Ari", "Crab"}}};

	EXPECT_THROW(table.set_rows({{"Mira"}}), std::invalid_argument);
	EXPECT_EQ(table.rows(), (std::vector<std::vector<std::string>>{{"Ari", "Crab"}}));
}

TEST(Table, AcceptsAnEmptyDatasetAndAnEmptyReplacement) {
	Table table{bounds(), {"Name", "Species"}, {}};

	EXPECT_TRUE(table.rows().empty());
	table.set_rows({});
	EXPECT_TRUE(table.rows().empty());
}

TEST(Table, RefusesSlotsThatCannotFitAColumnPixelHeaderAndBodyViewport) {
	Table      table{bounds(), {"Name", "Species"}, {{"Ari", "Crab"}}, Height{36}};
	const auto original_bounds = table.get_bounds();

	EXPECT_FALSE(table.set_slot(bounds(0.5, 100.0)));
	EXPECT_FALSE(table.set_slot(bounds(400.0, 20.0)));
	EXPECT_EQ(table.get_bounds(), original_bounds);
}

TEST(TableScrolling, ScrollbarAppearsOnlyWhenRowsOverflowAndStartsBelowTheFixedHeader) {
	ScriptedMouse mouse;
	const auto    fits      = make_scrollable_table(mouse, 4);
	const auto    overflows = make_scrollable_table(mouse);

	EXPECT_FALSE(fits.get_scrollbar_track_bounds().has_value());
	EXPECT_FALSE(fits.get_scrollbar_thumb_bounds().has_value());
	ASSERT_TRUE(overflows.get_scrollbar_track_bounds().has_value());
	ASSERT_TRUE(overflows.get_scrollbar_thumb_bounds().has_value());
	EXPECT_FLOAT_EQ(overflows.get_scrollbar_track_bounds()->top().value, -30.0F);
}

TEST(TableScrolling, WheelMovesRowsAndDoesNothingOutsideTheTable) {
	ScriptedMouse mouse;
	auto          table = make_scrollable_table(mouse);

	scroll_by_wheel(table, mouse, -1.0F);
	EXPECT_FLOAT_EQ(table.get_vertical_scroll(), 20.0F);

	mouse.cursor = {500, 500};
	mouse.wheel  = -1.0F;
	table.handle_input({100, 100});
	EXPECT_FLOAT_EQ(table.get_vertical_scroll(), 20.0F);
}

TEST(TableScrolling, WheelClampsAtBothEndsOfTheRows) {
	ScriptedMouse mouse;
	auto          table = make_scrollable_table(mouse, 12);

	scroll_by_wheel(table, mouse, -100.0F);
	EXPECT_FLOAT_EQ(table.get_vertical_scroll(), 160.0F);

	scroll_by_wheel(table, mouse, 100.0F);
	EXPECT_FLOAT_EQ(table.get_vertical_scroll(), 0.0F);
}

TEST(TableScrolling, ClickingTheTrackPagesByOneVisibleBody) {
	ScriptedMouse mouse;
	auto          table = make_scrollable_table(mouse);

	click(table, mouse, {195, 140});

	EXPECT_FLOAT_EQ(table.get_vertical_scroll(), 20.0F);
}

TEST(TableScrolling, ThumbPositionFollowsTheContentOffsetWithoutChangingItsSize) {
	ScriptedMouse mouse;
	auto          table         = make_scrollable_table(mouse, 12);
	const auto    initial_thumb = table.get_scrollbar_thumb_bounds().value();
	scroll_by_wheel(table, mouse, -0.5F);
	const auto scrolled_thumb = table.get_scrollbar_thumb_bounds().value();

	EXPECT_GT(scrolled_thumb.top().value, initial_thumb.top().value);
	EXPECT_FLOAT_EQ(scrolled_thumb.height.value(), initial_thumb.height.value());
}

TEST(TableScrolling, DraggingTheThumbClampsOutsideTheTrackAndStopsOnRelease) {
	ScriptedMouse mouse;
	auto          table = make_scrollable_table(mouse);

	mouse.cursor         = {195, 80};
	mouse.left_went_down = true;
	mouse.left_down      = true;
	table.handle_input({100, 100});
	mouse.left_went_down = false;
	mouse.cursor         = {195, 1000};
	table.handle_input({100, 100});
	EXPECT_FLOAT_EQ(table.get_vertical_scroll(), 20.0F);

	mouse.left_down = false;
	table.handle_input({100, 100});
	const float released_scroll = table.get_vertical_scroll();
	mouse.cursor                = {195, 80};
	table.handle_input({100, 100});
	EXPECT_FLOAT_EQ(table.get_vertical_scroll(), released_scroll);
}

TEST(TableScrolling, ReplacingRowsClampsScrollAndRemovesAnObsoleteScrollbar) {
	ScriptedMouse mouse;
	auto          table = make_scrollable_table(mouse);
	scroll_by_wheel(table, mouse, -100.0F);
	ASSERT_GT(table.get_vertical_scroll(), 0.0F);

	table.set_rows({{"one", "1"}, {"two", "2"}});

	EXPECT_FLOAT_EQ(table.get_vertical_scroll(), 0.0F);
	EXPECT_FALSE(table.get_scrollbar_track_bounds().has_value());
}

TEST(TableScrolling, ResizingTheSlotClampsTheOffsetAndPreservesTheViewportInvariant) {
	ScriptedMouse mouse;
	auto          table = make_scrollable_table(mouse, 12);
	scroll_by_wheel(table, mouse, -100.0F);
	ASSERT_GT(table.get_vertical_scroll(), 0.0F);

	ASSERT_TRUE(table.set_slot(Rectangle{Position{0, 0}, Width{200}, Height{140}}));

	EXPECT_FLOAT_EQ(table.get_vertical_scroll(), 120.0F);
	EXPECT_FLOAT_EQ(table.get_scrollbar_track_bounds()->top().value, -50.0F);
	EXPECT_FALSE(table.set_slot(Rectangle{Position{0, 0}, Width{200}, Height{20}}));
}

TEST(TableSelection, ClickingSelectsOneCellWithoutChangingItsData) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table         = make_scrollable_table(mouse, 5, &keyboard);
	const auto       original_rows = table.rows();

	click(table, mouse, {40, 80});

	EXPECT_EQ(table.get_selection(), (CellRange{CellIndex{0, 0}, CellIndex{0, 0}}));
	EXPECT_EQ(table.get_active_cell(), (CellIndex{0, 0}));
	EXPECT_EQ(table.rows(), original_rows);
}

TEST(TableSelection, DragSelectsAnInclusiveRectangleOfDataCells) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table         = make_scrollable_table(mouse, 5, &keyboard);
	const auto       original_rows = table.rows();

	mouse.cursor         = {40, 80};
	mouse.left_went_down = true;
	mouse.left_down      = true;
	table.handle_input({100, 100});
	mouse.left_went_down = false;
	mouse.cursor         = {130, 120};
	table.handle_input({100, 100});
	mouse.left_down = false;
	table.handle_input({100, 100});

	EXPECT_EQ(table.get_selection(), (CellRange{CellIndex{0, 0}, CellIndex{2, 1}}));
	EXPECT_EQ(table.rows(), original_rows);
}

TEST(TableSelection, DragSelectionCanIncludeColumnTitlesAndDataRows) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table = make_scrollable_table(mouse, 5, &keyboard);

	mouse.cursor         = {130, 60};
	mouse.left_went_down = true;
	mouse.left_down      = true;
	table.handle_input({100, 100});
	mouse.left_went_down = false;
	mouse.cursor         = {40, 100};
	table.handle_input({100, 100});
	mouse.left_down = false;
	table.handle_input({100, 100});

	EXPECT_EQ(table.get_selection(), (CellRange{CellIndex{-1, 0}, CellIndex{1, 1}}));
	EXPECT_EQ(table.get_active_cell(), (CellIndex{1, 0}));
}

TEST(TableSelection, ArrowWithoutShiftMovesTheActiveCellAndCollapsesTheRange) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table = make_scrollable_table(mouse, 5, &keyboard);
	mouse.cursor           = {40, 80};
	mouse.left_went_down   = true;
	mouse.left_down        = true;
	table.handle_input({100, 100});
	mouse.left_went_down = false;
	mouse.cursor         = {130, 100};
	table.handle_input({100, 100});
	mouse.left_down = false;
	table.handle_input({100, 100});
	const auto original_rows = table.rows();

	keyboard.up = true;
	table.handle_input({100, 100});
	keyboard.up = false;

	EXPECT_EQ(table.get_active_cell(), (CellIndex{0, 1}));
	EXPECT_EQ(table.get_selection(), (CellRange{CellIndex{0, 1}, CellIndex{0, 1}}));
	EXPECT_EQ(table.rows(), original_rows);
}

TEST(TableSelection, ShiftAndArrowsExtendTheInclusiveRectangleFromItsAnchor) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table = make_scrollable_table(mouse, 5, &keyboard);
	click(table, mouse, {40, 80});

	keyboard.right = true;
	keyboard.shift = true;
	table.handle_input({100, 100});
	keyboard.right = false;
	keyboard.down  = true;
	table.handle_input({100, 100});
	keyboard.down  = false;
	keyboard.shift = false;

	EXPECT_EQ(table.get_active_cell(), (CellIndex{1, 1}));
	EXPECT_EQ(table.get_selection(), (CellRange{CellIndex{0, 0}, CellIndex{1, 1}}));
}

TEST(TableSelection, ArrowKeysMoveBetweenTheFixedHeaderAndDataRows) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table = make_scrollable_table(mouse, 5, &keyboard);
	click(table, mouse, {40, 60});

	keyboard.down = true;
	table.handle_input({100, 100});
	keyboard.down = false;
	EXPECT_EQ(table.get_active_cell(), (CellIndex{0, 0}));

	keyboard.up = true;
	table.handle_input({100, 100});
	keyboard.up = false;
	EXPECT_EQ(table.get_active_cell(), (CellIndex{-1, 0}));
}

TEST(TableSelection, KeyboardNavigationScrollsTheActiveRowIntoView) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table = make_scrollable_table(mouse, 12, &keyboard);
	click(table, mouse, {40, 80});

	for (int row = 0; row < 8; ++row) {
		keyboard.down = true;
		table.handle_input({100, 100});
	}
	keyboard.down = false;

	EXPECT_EQ(table.get_active_cell(), (CellIndex{8, 0}));
	EXPECT_FLOAT_EQ(table.get_vertical_scroll(), 100.0F);
}

TEST(TableSelection, ClickingOutsideDropsKeyboardFocusButKeepsTheSelection) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table = make_scrollable_table(mouse, 5, &keyboard);
	click(table, mouse, {40, 80});
	mouse.cursor         = {500, 500};
	mouse.left_went_down = true;
	mouse.left_down      = true;
	table.handle_input({100, 100});
	mouse.left_went_down = false;
	mouse.left_down      = false;
	const auto selection = table.get_selection();

	keyboard.down = true;
	table.handle_input({100, 100});

	EXPECT_EQ(table.get_selection(), selection);
	EXPECT_EQ(table.get_active_cell(), (CellIndex{0, 0}));
}

TEST(TableSelection, ReplacingRowsClampsSelectionToTheRemainingCells) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table = make_scrollable_table(mouse, 12, &keyboard);
	click(table, mouse, {40, 80});
	for (int row = 0; row < 8; ++row) {
		keyboard.down = true;
		table.handle_input({100, 100});
	}
	keyboard.down = false;

	table.set_rows({{"one", "1"}, {"two", "2"}});

	EXPECT_EQ(table.get_active_cell(), (CellIndex{1, 0}));
	EXPECT_EQ(table.get_selection(), (CellRange{CellIndex{1, 0}, CellIndex{1, 0}}));
}

TEST(TableClipboard, ControlCCopiesOneSelectedCellWithoutChangingTableData) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table         = make_scrollable_table(mouse, 5, &keyboard);
	const auto       original_rows = table.rows();
	click(table, mouse, {40, 80});

	keyboard.control = true;
	keyboard.copy    = true;
	table.handle_input({100, 100});

	EXPECT_EQ(keyboard.clipboard, "row 0");
	EXPECT_EQ(table.rows(), original_rows);
}

TEST(TableClipboard, ControlCCopiesEveryCellInTheSelectedRectangleAsTsv) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table = make_scrollable_table(mouse, 5, &keyboard);

	mouse.cursor         = {40, 80};
	mouse.left_went_down = true;
	mouse.left_down      = true;
	table.handle_input({100, 100});
	mouse.left_went_down = false;
	mouse.cursor         = {130, 120};
	table.handle_input({100, 100});
	mouse.left_down = false;
	table.handle_input({100, 100});

	keyboard.control = true;
	keyboard.copy    = true;
	table.handle_input({100, 100});

	EXPECT_EQ(keyboard.clipboard, "row 0\tvalue 0\nrow 1\tvalue 1\nrow 2\tvalue 2");
	EXPECT_EQ(table.get_selection(), (CellRange{CellIndex{0, 0}, CellIndex{2, 1}}));
}

TEST(TableClipboard, ControlCCopiesColumnTitlesWhenTheSelectionIncludesTheHeader) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table = make_scrollable_table(mouse, 5, &keyboard);

	mouse.cursor         = {130, 60};
	mouse.left_went_down = true;
	mouse.left_down      = true;
	table.handle_input({100, 100});
	mouse.left_went_down = false;
	mouse.cursor         = {40, 80};
	table.handle_input({100, 100});
	mouse.left_down = false;
	table.handle_input({100, 100});

	keyboard.control = true;
	keyboard.copy    = true;
	table.handle_input({100, 100});

	EXPECT_EQ(keyboard.clipboard, "Name\tValue\nrow 0\tvalue 0");
}

TEST(TableClipboard, ControlCWithoutControlDoesNotReplaceClipboardText) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table = make_scrollable_table(mouse, 5, &keyboard);
	click(table, mouse, {40, 80});
	keyboard.clipboard = "existing clipboard";
	keyboard.copy      = true;

	table.handle_input({100, 100});

	EXPECT_EQ(keyboard.clipboard, "existing clipboard");
}

TEST(TableHorizontalScrolling, DefaultsToOneHundredEightyPixelColumns) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	Table            table{Rectangle{Position{0, 0}, Width{200}, Height{100}},
						   {"Name", "Value"},
						   {{"Ari", "Crab"}},
                Height{20},
                KShared::Math::LV::CT::GreaterThanZeroValue<int>{12},
                Navy,
                White,
                Gray,
                Black,
                DarkGray,
                mouse.source(),
                KShared::Colors::Presets::Blue,
                keyboard.source()};

	ASSERT_TRUE(table.get_horizontal_scrollbar_track_bounds());
	EXPECT_FLOAT_EQ(table.get_horizontal_scrollbar_track_bounds()->width.value(), 200.0F);
	EXPECT_FLOAT_EQ(table.get_horizontal_scroll(), 0.0F);
	mouse.cursor   = {100, 100};
	mouse.wheel    = -100.0F;
	keyboard.shift = true;
	table.handle_input({100, 100});
	EXPECT_FLOAT_EQ(table.get_horizontal_scroll(), 160.0F);
}

TEST(TableHorizontalScrolling, ConfiguredWidthsMustMatchTheColumnCount) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;

	EXPECT_THROW(make_scrollable_table(mouse, 1, &keyboard, {Width{100}}), std::invalid_argument);
	EXPECT_THROW(make_scrollable_table(mouse, 1, &keyboard, {Width{std::numeric_limits<double>::max()}, Width{180}}),
				 std::invalid_argument);
}

TEST(TableHorizontalScrolling, ShiftWheelMovesHorizontallyAndRegularWheelMovesVertically) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table = make_wide_table(mouse, keyboard, 2);
	mouse.cursor           = {100, 100};
	mouse.wheel            = -1.0F;
	keyboard.shift         = true;
	table.handle_input({100, 100});

	EXPECT_FLOAT_EQ(table.get_horizontal_scroll(), 40.0F);
	EXPECT_FLOAT_EQ(table.get_vertical_scroll(), 0.0F);

	keyboard.shift = false;
	table.handle_input({100, 100});
	EXPECT_FLOAT_EQ(table.get_horizontal_scroll(), 40.0F);
	EXPECT_FLOAT_EQ(table.get_vertical_scroll(), 20.0F);
}

TEST(TableHorizontalScrolling, DraggingTheThumbClampsToTheLastColumn) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table = make_wide_table(mouse, keyboard, 2, 1);
	const auto       thumb = *table.get_horizontal_scrollbar_thumb_bounds();
	mouse.cursor           = {thumb.position.x + 100.0F, thumb.position.y + 100.0F};
	mouse.left_went_down   = true;
	mouse.left_down        = true;
	table.handle_input({100, 100});
	mouse.left_went_down = false;
	mouse.cursor.x       = 10000.0F;
	table.handle_input({100, 100});

	EXPECT_FLOAT_EQ(table.get_horizontal_scroll(), 160.0F);

	mouse.left_down = false;
	table.handle_input({100, 100});
}

TEST(TableHorizontalScrolling, HorizontalAndVerticalTracksMeetWithoutOverlapping) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table      = make_wide_table(mouse, keyboard, 2, 12);
	const auto       horizontal = table.get_horizontal_scrollbar_track_bounds();
	const auto       vertical   = table.get_scrollbar_track_bounds();

	ASSERT_TRUE(horizontal);
	ASSERT_TRUE(vertical);
	EXPECT_FLOAT_EQ(horizontal->right().value, vertical->left().value);
	EXPECT_FLOAT_EQ(horizontal->top().value, vertical->floor().value);
}

TEST(TableHorizontalScrolling, EachScrollbarCanRevealOverflowOnTheOtherAxis) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             horizontal_triggers_vertical = make_wide_table(mouse, keyboard, 2, 4);
	ASSERT_TRUE(horizontal_triggers_vertical.get_horizontal_scrollbar_track_bounds());
	EXPECT_TRUE(horizontal_triggers_vertical.get_scrollbar_track_bounds());

	auto vertical_triggers_horizontal = make_scrollable_table(mouse, 5, &keyboard, {Width{95}, Width{95}});
	ASSERT_TRUE(vertical_triggers_horizontal.get_scrollbar_track_bounds());
	EXPECT_TRUE(vertical_triggers_horizontal.get_horizontal_scrollbar_track_bounds());
}

TEST(TableHorizontalScrolling, ClickingTheTrackPagesByOneVisibleWidthAndClampsAtTheEnd) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table = make_wide_table(mouse, keyboard, 2, 1);
	const auto       track = *table.get_horizontal_scrollbar_track_bounds();
	mouse.cursor           = {track.right().value + 99.0F, track.top().value + 100.0F};
	mouse.left_went_down   = true;
	table.handle_input({100, 100});

	EXPECT_FLOAT_EQ(table.get_horizontal_scroll(), 160.0F);
	EXPECT_TRUE(table.get_horizontal_scrollbar_track_bounds().has_value());

	mouse.left_went_down = false;
	mouse.left_down      = false;
	table.handle_input({100, 100});
}

TEST(TableHorizontalScrolling, ScrolledHeaderAndClipboardUseTheSameColumnMapping) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table = make_wide_table(mouse, keyboard, 3, 1);
	mouse.cursor           = {100, 100};
	mouse.wheel            = -5.0F;
	keyboard.shift         = true;
	table.handle_input({100, 100});
	mouse.wheel    = 0.0F;
	keyboard.shift = false;
	click(table, mouse, {20, 60});

	keyboard.control = true;
	keyboard.copy    = true;
	table.handle_input({100, 100});

	EXPECT_EQ(table.get_active_cell(), (CellIndex{-1, 1}));
	EXPECT_EQ(keyboard.clipboard, "Column 1");
}

TEST(TableHorizontalScrolling, ReplacingRowsAndResizingTheSlotClampTheHorizontalOffset) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table = make_scrollable_table(mouse, 5, &keyboard, {Width{95}, Width{95}});
	mouse.cursor           = {100, 100};
	mouse.wheel            = -4.0F;
	keyboard.shift         = true;
	table.handle_input({100, 100});
	ASSERT_GT(table.get_horizontal_scroll(), 0.0F);

	table.set_rows({{"only", "one"}});
	EXPECT_FLOAT_EQ(table.get_horizontal_scroll(), 0.0F);
	EXPECT_FALSE(table.get_horizontal_scrollbar_track_bounds());

	auto wide_table = make_wide_table(mouse, keyboard, 2, 1);
	mouse.wheel     = -4.0F;
	wide_table.handle_input({100, 100});
	ASSERT_GT(wide_table.get_horizontal_scroll(), 0.0F);
	ASSERT_TRUE(wide_table.set_slot(Rectangle{Position{0, 0}, Width{400}, Height{100}}));
	EXPECT_FLOAT_EQ(wide_table.get_horizontal_scroll(), 0.0F);
	EXPECT_FALSE(wide_table.get_horizontal_scrollbar_track_bounds());
}

TEST(TableHorizontalScrolling, HitTestingUsesTheScrolledColumnCoordinates) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table = make_wide_table(mouse, keyboard, 3, 1);
	mouse.cursor           = {100, 100};
	mouse.wheel            = -5.0F;
	keyboard.shift         = true;
	table.handle_input({100, 100});
	mouse.wheel    = 0.0F;
	keyboard.shift = false;

	click(table, mouse, {20, 80});

	EXPECT_EQ(table.get_active_cell(), (CellIndex{0, 1}));
}

TEST(TableHorizontalScrolling, ArrowNavigationKeepsTheActiveColumnVisible) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table = make_wide_table(mouse, keyboard, 5, 12);
	click(table, mouse, {20, 80});

	for (int column = 0; column < 4; ++column) {
		keyboard.right = true;
		table.handle_input({100, 100});
	}
	keyboard.right = false;

	EXPECT_EQ(table.get_active_cell(), (CellIndex{0, 4}));
	EXPECT_FLOAT_EQ(table.get_horizontal_scroll(), 712.0F);
}

TEST(TableColumnResizing, RuntimeWidthUpdatesAddAndRemoveHorizontalOverflow) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table = make_scrollable_table(mouse, 5, &keyboard, {Width{90}, Width{90}});
	ASSERT_TRUE(table.get_scrollbar_track_bounds());
	EXPECT_FALSE(table.get_horizontal_scrollbar_track_bounds());

	ASSERT_TRUE(table.set_column_width(0, Width{100}));
	EXPECT_TRUE(table.get_horizontal_scrollbar_track_bounds());

	ASSERT_TRUE(table.set_column_width(0, Width{90}));
	EXPECT_FALSE(table.get_horizontal_scrollbar_track_bounds());
}

TEST(TableColumnResizing, RejectedWidthsPreserveExistingGeometryAndOffsets) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table = make_wide_table(mouse, keyboard, 2, 1);
	const auto       track = table.get_horizontal_scrollbar_track_bounds();
	const auto       thumb = table.get_horizontal_scrollbar_thumb_bounds();

	EXPECT_FALSE(table.set_column_width(2, Width{120}));
	EXPECT_FALSE(table.set_column_width(0, Width{0}));
	EXPECT_FALSE(table.set_column_width(0, Width{std::numeric_limits<double>::max()}));

	EXPECT_EQ(table.get_horizontal_scrollbar_track_bounds(), track);
	EXPECT_EQ(table.get_horizontal_scrollbar_thumb_bounds(), thumb);
	EXPECT_FLOAT_EQ(table.get_horizontal_scroll(), 0.0F);
}

TEST(TableColumnResizing, RuntimeWidthChangesKeepCellIndicesAlignedWithTheNewEdges) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table = make_scrollable_table(mouse, 5, &keyboard);
	ASSERT_TRUE(table.set_column_width(0, Width{120}));

	click(table, mouse, {100, 80});
	EXPECT_EQ(table.get_active_cell(), (CellIndex{0, 0}));
	click(table, mouse, {130, 80});
	EXPECT_EQ(table.get_active_cell(), (CellIndex{0, 1}));
}

TEST(TableColumnResizing, RuntimeWidthChangesClampBothAxesWhenScrollbarVisibilityChanges) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table = make_scrollable_table(mouse, 5, &keyboard, {Width{95}, Width{95}});
	mouse.cursor           = {100, 100};
	mouse.wheel            = -100.0F;
	table.handle_input({100, 100});
	ASSERT_GT(table.get_vertical_scroll(), 20.0F);

	keyboard.shift = true;
	table.handle_input({100, 100});
	EXPECT_FLOAT_EQ(table.get_horizontal_scroll(), 2.0F);

	mouse.wheel = 0.0F;
	ASSERT_TRUE(table.set_column_width(0, Width{90}));
	EXPECT_FLOAT_EQ(table.get_horizontal_scroll(), 0.0F);
	EXPECT_FLOAT_EQ(table.get_vertical_scroll(), 20.0F);
	EXPECT_FALSE(table.get_horizontal_scrollbar_track_bounds());
}

TEST(TableColumnResizing, HeaderGripChangesOnlyItsSectionAndKeepsSelection) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table = make_scrollable_table(mouse, 5, &keyboard);
	click(table, mouse, {40, 80});
	ASSERT_EQ(table.get_active_cell(), (CellIndex{0, 0}));
	const auto selection = table.get_selection();

	mouse.cursor         = {90, 60};
	mouse.left_went_down = true;
	mouse.left_down      = true;
	table.handle_input({100, 100});
	mouse.left_went_down = false;
	mouse.cursor         = {110, 60};
	table.handle_input({100, 100});
	mouse.left_down = false;
	table.handle_input({100, 100});

	EXPECT_EQ(table.get_active_cell(), (CellIndex{0, 0}));
	EXPECT_EQ(table.get_selection(), selection);
	EXPECT_TRUE(table.get_horizontal_scrollbar_track_bounds());
	click(table, mouse, {109, 80});
	EXPECT_EQ(table.get_active_cell(), (CellIndex{0, 0}));
	click(table, mouse, {111, 80});
	EXPECT_EQ(table.get_active_cell(), (CellIndex{0, 1}));
}

TEST(TableColumnResizing, HeaderGripContinuesOutsideTheTableAndEndsOnRelease) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table = make_scrollable_table(mouse, 5, &keyboard);
	click(table, mouse, {40, 80});

	mouse.cursor         = {90, 60};
	mouse.left_went_down = true;
	mouse.left_down      = true;
	table.handle_input({100, 100});
	mouse.left_went_down = false;
	mouse.cursor         = {420, 60};
	table.handle_input({100, 100});
	EXPECT_TRUE(table.get_horizontal_scrollbar_track_bounds());

	mouse.left_down = false;
	table.handle_input({100, 100});
	click(table, mouse, {100, 100});
	EXPECT_EQ(table.get_active_cell(), (CellIndex{1, 0}));
}

TEST(TableColumnResizing, HeaderGripUsesTheColumnMinimumWhenDraggedPastItsLeftEdge) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table = make_scrollable_table(mouse, 5, &keyboard);

	mouse.cursor         = {90, 60};
	mouse.left_went_down = true;
	mouse.left_down      = true;
	table.handle_input({100, 100});
	mouse.left_went_down = false;
	mouse.cursor         = {-200, 60};
	table.handle_input({100, 100});
	mouse.left_down = false;
	table.handle_input({100, 100});

	click(table, mouse, {2, 80});
	EXPECT_EQ(table.get_active_cell(), (CellIndex{0, 1}));
}

TEST(TableColumnResizing, HeaderGripDoesNotStartOutsideItsHitRadius) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table = make_scrollable_table(mouse, 5, &keyboard);

	mouse.cursor         = {95, 60};
	mouse.left_went_down = true;
	mouse.left_down      = true;
	table.handle_input({100, 100});
	mouse.left_went_down = false;
	mouse.cursor         = {120, 60};
	table.handle_input({100, 100});
	mouse.left_down = false;
	table.handle_input({100, 100});

	EXPECT_FALSE(table.get_horizontal_scrollbar_track_bounds());
	EXPECT_EQ(table.get_active_cell(), (CellIndex{.row = -1, .column = 1}));
}

TEST(TableColumnResizing, RightEdgeOfLastSectionResizesThatSection) {
	ScriptedMouse    mouse;
	ScriptedKeyboard keyboard;
	auto             table = make_scrollable_table(mouse, 5, &keyboard);

	mouse.cursor         = {180, 60};
	mouse.left_went_down = true;
	mouse.left_down      = true;
	table.handle_input({100, 100});
	mouse.left_went_down = false;
	mouse.cursor         = {200, 60};
	table.handle_input({100, 100});
	mouse.left_down = false;
	table.handle_input({100, 100});

	EXPECT_TRUE(table.get_horizontal_scrollbar_track_bounds());
	click(table, mouse, {95, 80});
	EXPECT_EQ(table.get_active_cell(), (CellIndex{0, 1}));
}
