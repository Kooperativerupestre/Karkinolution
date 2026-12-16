#include "opsiamethystos/graphics/panel/components/medium_level/table.hpp"

#include "opsiamethystos/drivers/mouse.hpp"
#include "opsiamethystos/graphics/render/render.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace Opsiamethystos::Graphics::Panel::Components::MediumLevel {
	Table::Table(const Math::Geometry::Rectangle      &bounds,
				 std::vector<std::string>              headers,
				 std::vector<std::vector<std::string>> rows,
				 Math::Geometry::Height                row_height,
				 GreaterThanZeroValue<int>             font_size,
				 const KShared::Colors::Color         &header_color,
				 const KShared::Colors::Color         &cell_color,
				 const KShared::Colors::Color         &border_color,
				 const KShared::Colors::Color         &text_color,
				 const KShared::Colors::Color         &scrollbar_color,
				 Drivers::Mouse::Source                mouse,
				 const KShared::Colors::Color         &selection_color,
				 Drivers::Keyboard::Source             keyboard)
		: bounds_(bounds)
		, row_height_(row_height)
		, font_size_(font_size)
		, headers_(std::move(headers))
		, rows_(std::move(rows))
		, header_color(header_color)
		, cell_color(cell_color)
		, border_color(border_color)
		, text_color(text_color)
		, scrollbar_color(scrollbar_color)
		, selection_color(selection_color)
		, mouse_(std::move(mouse))
		, keyboard_(std::move(keyboard)) {
		if (headers_.empty()) {
			throw std::invalid_argument("Table needs at least one column");
		}
		if (bounds_.width.value() < static_cast<double>(headers_.size())
			|| bounds_.height.value() <= row_height_.value()) {
			throw std::invalid_argument("Table bounds must fit every column, the header, and a body viewport");
		}
		if (!mouse_.cursor_position || !mouse_.was_pressed || !mouse_.is_down || !mouse_.wheel_move) {
			throw std::invalid_argument("Table needs a complete Mouse::Source");
		}
		if (!keyboard_.key_pressed || !keyboard_.shift_down) {
			throw std::invalid_argument("Table needs Keyboard::Source::key_pressed and shift_down");
		}
		if (!keyboard_.control_down || !keyboard_.set_clipboard_text) {
			throw std::invalid_argument("Table needs Keyboard::Source::control_down and set_clipboard_text");
		}
		validate_rows(rows_);
	}

	void Table::validate_rows(const std::vector<std::vector<std::string>> &rows) const {
		for (const auto &row : rows) {
			if (row.size() != headers_.size()) {
				throw std::invalid_argument("Every Table row must match the number of columns");
			}
		}
	}

	Math::Geometry::Rectangle Table::get_bounds() const noexcept {
		return bounds_;
	}

	void Table::set_rows(std::vector<std::vector<std::string>> rows) {
		validate_rows(rows);
		rows_               = std::move(rows);
		vertical_scroll_    = std::min(vertical_scroll_, maximum_scroll());
		const auto last_row = rows_.empty() ? std::ptrdiff_t{-1} : static_cast<std::ptrdiff_t>(rows_.size() - 1U);
		if (active_cell_) {
			active_cell_->row = std::clamp(active_cell_->row, std::ptrdiff_t{-1}, last_row);
		}
		if (selection_anchor_) {
			selection_anchor_->row = std::clamp(selection_anchor_->row, std::ptrdiff_t{-1}, last_row);
		}
		dragging_selection_ = false;
		keep_active_cell_visible();
		if (maximum_scroll() == 0.0F) {
			dragging_scrollbar_ = false;
		}
	}

	const std::vector<std::string> &Table::headers() const noexcept {
		return headers_;
	}

	const std::vector<std::vector<std::string>> &Table::rows() const noexcept {
		return rows_;
	}

	float Table::get_vertical_scroll() const noexcept {
		return vertical_scroll_;
	}

	std::optional<Math::Geometry::Rectangle> Table::get_scrollbar_track_bounds() const {
		if (maximum_scroll() == 0.0F) {
			return std::nullopt;
		}
		return scrollbar_track();
	}

	std::optional<Math::Geometry::Rectangle> Table::get_scrollbar_thumb_bounds() const {
		if (maximum_scroll() == 0.0F) {
			return std::nullopt;
		}
		return scrollbar_thumb();
	}

	std::optional<CellRange> Table::get_selection() const {
		return selected_range();
	}

	std::optional<CellIndex> Table::get_active_cell() const {
		return active_cell_;
	}

	bool Table::set_slot(const Math::Geometry::Rectangle &slot) noexcept {
		if (slot.width.value() < static_cast<double>(headers_.size()) || slot.height <= row_height_) {
			return false;
		}
		bounds_          = slot;
		vertical_scroll_ = std::min(vertical_scroll_, maximum_scroll());
		keep_active_cell_visible();
		if (maximum_scroll() == 0.0F) {
			dragging_scrollbar_ = false;
		}
		return true;
	}

	Math::Geometry::Rectangle Table::content_viewport() const {
		const float width =
			static_cast<float>(bounds_.width.value()) - (maximum_scroll() > 0.0F ? scrollbar_width() : 0.0F);
		return Math::Geometry::Rectangle::from_edges(
			Math::Geometry::Left{bounds_.left().value},
			Math::Geometry::Top{bounds_.top().value + static_cast<float>(row_height_.value())},
			Math::Geometry::Right{bounds_.left().value + width},
			Math::Geometry::Floor{bounds_.floor().value});
	}

	float Table::maximum_scroll() const {
		const float content_height  = static_cast<float>(rows_.size()) * static_cast<float>(row_height_.value());
		const float viewport_height = static_cast<float>(bounds_.height.value() - row_height_.value());
		return std::max(0.0F, content_height - viewport_height);
	}

	float Table::scrollbar_width() const {
		const float minimum_column_width =
			static_cast<float>(bounds_.width.value()) / static_cast<float>(headers_.size() + 1U);
		return std::min(12.0F, minimum_column_width);
	}

	Math::Geometry::Rectangle Table::scrollbar_track() const {
		const auto viewport = content_viewport();
		return Math::Geometry::Rectangle::from_edges(Math::Geometry::Left{viewport.right().value},
													 Math::Geometry::Top{viewport.top().value},
													 Math::Geometry::Right{bounds_.right().value},
													 Math::Geometry::Floor{viewport.floor().value});
	}

	Math::Geometry::Rectangle Table::scrollbar_thumb() const {
		const auto  track           = scrollbar_track();
		const float track_height    = static_cast<float>(track.height.value());
		const float content_height  = static_cast<float>(rows_.size()) * static_cast<float>(row_height_.value());
		const float viewport_height = static_cast<float>(content_viewport().height.value());
		const float minimum_thumb   = std::min(20.0F, track_height / 2.0F);
		const float thumb_height    = std::max(minimum_thumb, track_height * viewport_height / content_height);
		const float travel          = track_height - thumb_height;
		const float top             = track.top().value + travel * vertical_scroll_ / maximum_scroll();
		return Math::Geometry::Rectangle::from_edges(Math::Geometry::Left{track.left().value},
													 Math::Geometry::Top{top},
													 Math::Geometry::Right{track.right().value},
													 Math::Geometry::Floor{top + thumb_height});
	}

	void Table::scroll_from_wheel(const Math::Geometry::Position &origin) {
		const auto screen_bounds = Math::Geometry::Rectangle{bounds_.position + origin, bounds_.width, bounds_.height};
		if (!Drivers::Mouse::is_cursor_inside(mouse_.cursor_position(), screen_bounds)) {
			return;
		}

		vertical_scroll_ -= mouse_.wheel_move() * static_cast<float>(row_height_.value());
		vertical_scroll_ = std::clamp(vertical_scroll_, 0.0F, maximum_scroll());
	}

	void Table::update_scrollbar_drag(const Math::Geometry::Position &origin) {
		if (!dragging_scrollbar_) {
			return;
		}
		if (!mouse_.is_down(Drivers::Mouse::Buttons::LEFT)) {
			dragging_scrollbar_ = false;
			return;
		}

		const auto  track       = scrollbar_track();
		const auto  thumb       = scrollbar_thumb();
		const float track_top   = track.top().value + origin.y;
		const float travel      = static_cast<float>(track.height.value() - thumb.height.value());
		const float desired_top = mouse_.cursor_position().y - scrollbar_drag_offset_;
		const float thumb_top   = std::clamp(desired_top, track_top, track_top + travel);
		if (travel > 0.0F) {
			vertical_scroll_ = (thumb_top - track_top) / travel * maximum_scroll();
		}
	}

	void Table::handle_scrollbar_press(const Math::Geometry::Position &origin) {
		if (!mouse_.was_pressed(Drivers::Mouse::Buttons::LEFT) || maximum_scroll() == 0.0F) {
			return;
		}

		const auto cursor       = mouse_.cursor_position();
		const auto track        = scrollbar_track();
		const auto thumb        = scrollbar_thumb();
		const auto screen_track = Math::Geometry::Rectangle{track.position + origin, track.width, track.height};
		const auto screen_thumb = Math::Geometry::Rectangle{thumb.position + origin, thumb.width, thumb.height};
		if (!Drivers::Mouse::is_cursor_inside(cursor, screen_track)) {
			return;
		}

		if (Drivers::Mouse::is_cursor_inside(cursor, screen_thumb)) {
			dragging_scrollbar_    = true;
			scrollbar_drag_offset_ = cursor.y - screen_thumb.top().value;
			return;
		}

		const float viewport = static_cast<float>(content_viewport().height.value());
		vertical_scroll_ += cursor.y < screen_thumb.top().value ? -viewport : viewport;
		vertical_scroll_ = std::clamp(vertical_scroll_, 0.0F, maximum_scroll());
	}

	std::optional<CellIndex> Table::cell_at_cursor(const Math::Geometry::Position &cursor,
												   const Math::Geometry::Position &origin) const {
		const auto  viewport     = content_viewport();
		const float column_width = static_cast<float>(viewport.width.value()) / static_cast<float>(headers_.size());
		const float local_x      = cursor.x - origin.x - bounds_.left().value;
		if (local_x < 0.0F || local_x >= viewport.width.value()) {
			return std::nullopt;
		}
		const auto  column        = std::min(headers_.size() - 1U, static_cast<std::size_t>(local_x / column_width));
		const float local_y       = cursor.y - origin.y;
		const float header_bottom = bounds_.top().value + static_cast<float>(row_height_.value());
		if (local_y >= bounds_.top().value && local_y < header_bottom) {
			return CellIndex{.row = -1, .column = column};
		}

		const auto screen_viewport =
			Math::Geometry::Rectangle{viewport.position + origin, viewport.width, viewport.height};
		if (!Drivers::Mouse::is_cursor_inside(cursor, screen_viewport)) {
			return std::nullopt;
		}
		const float content_y = local_y - viewport.top().value + vertical_scroll_;
		const auto  row       = static_cast<std::size_t>(content_y / static_cast<float>(row_height_.value()));
		if (row >= rows_.size()) {
			return std::nullopt;
		}
		return CellIndex{.row = static_cast<std::ptrdiff_t>(row), .column = column};
	}

	void Table::update_selection_drag(const Math::Geometry::Position &origin) {
		if (!dragging_selection_) {
			return;
		}
		if (const auto cell = cell_at_cursor(mouse_.cursor_position(), origin)) {
			active_cell_ = cell;
		}
		if (!mouse_.is_down(Drivers::Mouse::Buttons::LEFT)) {
			dragging_selection_ = false;
		}
	}

	void Table::handle_keyboard() {
		if (!focused_ || !active_cell_) {
			return;
		}
		if (keyboard_.control_down() && keyboard_.key_pressed(Drivers::Keyboard::Key::C)) {
			copy_selection_to_clipboard();
			return;
		}

		CellIndex  next     = active_cell_.value();
		const auto last_row = rows_.empty() ? std::ptrdiff_t{-1} : static_cast<std::ptrdiff_t>(rows_.size() - 1U);
		if (keyboard_.key_pressed(Drivers::Keyboard::Key::LEFT)) {
			if (next.column > 0) {
				--next.column;
			}
		} else if (keyboard_.key_pressed(Drivers::Keyboard::Key::RIGHT)) {
			if (next.column + 1U < headers_.size()) {
				++next.column;
			}
		} else if (keyboard_.key_pressed(Drivers::Keyboard::Key::UP)) {
			if (next.row > -1) {
				--next.row;
			}
		} else if (keyboard_.key_pressed(Drivers::Keyboard::Key::DOWN)) {
			if (next.row < last_row) {
				++next.row;
			}
		} else {
			return;
		}

		if (keyboard_.shift_down()) {
			if (!selection_anchor_) {
				selection_anchor_ = active_cell_;
			}
		} else {
			selection_anchor_ = next;
		}
		active_cell_ = next;
		keep_active_cell_visible();
	}

	void Table::copy_selection_to_clipboard() const {
		const auto range = selected_range();
		if (!range) {
			return;
		}

		std::string text;
		for (auto row = range->top_left.row; row <= range->bottom_right.row; ++row) {
			if (row != range->top_left.row) {
				text.push_back('\n');
			}
			for (auto column = range->top_left.column; column <= range->bottom_right.column; ++column) {
				if (column != range->top_left.column) {
					text.push_back('\t');
				}
				if (row == -1) {
					text.append(headers_[column]);
				} else {
					text.append(rows_[static_cast<std::size_t>(row)][column]);
				}
			}
		}
		keyboard_.set_clipboard_text(text);
	}

	void Table::keep_active_cell_visible() {
		if (!active_cell_ || active_cell_->row < 0) {
			return;
		}

		const float row_top         = static_cast<float>(active_cell_->row) * static_cast<float>(row_height_.value());
		const float row_bottom      = row_top + static_cast<float>(row_height_.value());
		const float viewport_height = static_cast<float>(content_viewport().height.value());
		if (row_top < vertical_scroll_) {
			vertical_scroll_ = row_top;
		} else if (row_bottom > vertical_scroll_ + viewport_height) {
			vertical_scroll_ = row_bottom - viewport_height;
		}
		vertical_scroll_ = std::clamp(vertical_scroll_, 0.0F, maximum_scroll());
	}

	std::optional<CellRange> Table::selected_range() const {
		if (!selection_anchor_ || !active_cell_) {
			return std::nullopt;
		}
		return CellRange{.top_left = CellIndex{.row    = std::min(selection_anchor_->row, active_cell_->row),
											   .column = std::min(selection_anchor_->column, active_cell_->column)},
						 .bottom_right =
							 CellIndex{.row    = std::max(selection_anchor_->row, active_cell_->row),
									   .column = std::max(selection_anchor_->column, active_cell_->column)}};
	}

	bool Table::is_selected(const CellIndex cell) const {
		const auto range = selected_range();
		return range && cell.row >= range->top_left.row && cell.row <= range->bottom_right.row
			&& cell.column >= range->top_left.column && cell.column <= range->bottom_right.column;
	}

	void Table::handle_input(const Math::Geometry::Position &origin) {
		update_scrollbar_drag(origin);
		if (dragging_scrollbar_) {
			return;
		}
		update_selection_drag(origin);
		if (dragging_selection_) {
			return;
		}
		scroll_from_wheel(origin);
		if (mouse_.was_pressed(Drivers::Mouse::Buttons::LEFT)) {
			const auto cursor       = mouse_.cursor_position();
			const bool on_scrollbar = [&] {
				if (maximum_scroll() == 0.0F) {
					return false;
				}
				const auto track = scrollbar_track();
				return Drivers::Mouse::is_cursor_inside(
					cursor,
					Math::Geometry::Rectangle{track.position + origin, track.width, track.height});
			}();
			if (on_scrollbar) {
				handle_scrollbar_press(origin);
			} else if (const auto cell = cell_at_cursor(cursor, origin)) {
				focused_            = true;
				selection_anchor_   = cell;
				active_cell_        = cell;
				dragging_selection_ = mouse_.is_down(Drivers::Mouse::Buttons::LEFT);
			} else {
				focused_ = false;
			}
		}
		handle_keyboard();
	}

	void Table::draw_cell(const std::string               &text,
						  const Math::Geometry::Rectangle &cell_bounds,
						  const Math::Geometry::Rectangle &clip_bounds,
						  const Math::Geometry::Position  &origin,
						  const KShared::Colors::Color    &fill,
						  const KShared::Colors::Color    &cell_text_color,
						  const bool                       selected) const {
		const Math::Geometry::Rectangle screen_bounds{cell_bounds.position + origin,
													  cell_bounds.width,
													  cell_bounds.height};
		const auto                      screen_clip = Math::Geometry::Rectangle::from_edges(
            Math::Geometry::Left{std::max(screen_bounds.left().value, clip_bounds.left().value + origin.x)},
            Math::Geometry::Top{std::max(screen_bounds.top().value, clip_bounds.top().value + origin.y)},
            Math::Geometry::Right{std::min(screen_bounds.right().value, clip_bounds.right().value + origin.x)},
            Math::Geometry::Floor{std::min(screen_bounds.floor().value, clip_bounds.floor().value + origin.y)});
		Render::Scissor clip{screen_clip};
		Render::draw_rectangle(screen_bounds, fill);
		if (selected) {
			Render::draw_rectangle(screen_bounds,
								   selection_color.with_alpha(KShared::Colors::Components::Alpha{0.45F}));
		}
		Render::draw_simple_text(
			text,
			{screen_bounds.left().value + 8.0F,
			 screen_bounds.top().value
				 + (static_cast<float>(row_height_.value()) - static_cast<float>(font_size_.value())) / 2.0F},
			font_size_,
			cell_text_color);
		Render::draw_rectangle_lines(screen_bounds, Math::Geometry::Thickness{1.0}, border_color);
	}

	void Table::draw() const {
		draw({0, 0});
	}

	void Table::draw(const Math::Geometry::Position &origin) const {
		const auto  viewport     = content_viewport();
		const float header_width = static_cast<float>(viewport.width.value());
		const float column_width = header_width / static_cast<float>(headers_.size());
		const auto  make_cell    = [this, column_width, header_width](const std::size_t column, const float top) {
            const float x = bounds_.left().value + static_cast<float>(column) * column_width;
            const float width = column + 1U == headers_.size() ? bounds_.left().value + header_width - x : column_width;
            return Math::Geometry::Rectangle{{x + width / 2.0F, top + static_cast<float>(row_height_.value()) / 2.0F},
                                             Math::Geometry::Width{width},
                                             row_height_};
		};
		const auto header_bounds = Math::Geometry::Rectangle::from_edges(
			Math::Geometry::Left{bounds_.left().value},
			Math::Geometry::Top{bounds_.top().value},
			Math::Geometry::Right{bounds_.left().value + header_width},
			Math::Geometry::Floor{bounds_.top().value + static_cast<float>(row_height_.value())});
		for (std::size_t column = 0; column < headers_.size(); ++column) {
			draw_cell(headers_[column],
					  make_cell(column, bounds_.top().value),
					  header_bounds,
					  origin,
					  header_color,
					  text_color,
					  is_selected(CellIndex{.row = -1, .column = column}));
		}

		const auto first_row = static_cast<std::size_t>(vertical_scroll_ / static_cast<float>(row_height_.value()));
		const auto row_end =
			std::min(rows_.size(),
					 static_cast<std::size_t>(std::ceil((vertical_scroll_ + static_cast<float>(viewport.height.value()))
														/ static_cast<float>(row_height_.value()))));
		for (std::size_t row = first_row; row < row_end; ++row) {
			const float row_top = viewport.top().value
				+ static_cast<float>(row) * static_cast<float>(row_height_.value()) - vertical_scroll_;
			for (std::size_t column = 0; column < headers_.size(); ++column) {
				draw_cell(rows_[row][column],
						  make_cell(column, row_top),
						  viewport,
						  origin,
						  cell_color,
						  text_color,
						  is_selected(CellIndex{.row = static_cast<std::ptrdiff_t>(row), .column = column}));
			}
		}

		if (maximum_scroll() > 0.0F) {
			const auto track = scrollbar_track();
			const auto thumb = scrollbar_thumb();
			Render::draw_rectangle(Math::Geometry::Rectangle{track.position + origin, track.width, track.height},
								   scrollbar_color.with_alpha(KShared::Colors::Components::Alpha{0.25F}));
			Render::draw_rectangle(Math::Geometry::Rectangle{thumb.position + origin, thumb.width, thumb.height},
								   scrollbar_color);
		}
	}

	void Table::run(const Math::Geometry::Position &origin) {
		handle_input(origin);
		draw(origin);
	}
} // namespace Opsiamethystos::Graphics::Panel::Components::MediumLevel
