#include "opsiamethystos/graphics/panel/components/medium_level/table.hpp"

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
				 const KShared::Colors::Color         &text_color)
		: bounds_(bounds)
		, row_height_(row_height)
		, font_size_(font_size)
		, headers_(std::move(headers))
		, rows_(std::move(rows))
		, header_color(header_color)
		, cell_color(cell_color)
		, border_color(border_color)
		, text_color(text_color) {
		if (headers_.empty()) {
			throw std::invalid_argument("Table needs at least one column");
		}
		if (bounds_.width.value() < static_cast<double>(headers_.size())
			|| bounds_.height.value() < row_height_.value()) {
			throw std::invalid_argument("Table bounds must fit every column and its header row");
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
		rows_ = std::move(rows);
	}

	const std::vector<std::string> &Table::headers() const noexcept {
		return headers_;
	}

	const std::vector<std::vector<std::string>> &Table::rows() const noexcept {
		return rows_;
	}

	bool Table::set_slot(const Math::Geometry::Rectangle &slot) noexcept {
		if (slot.width.value() < static_cast<double>(headers_.size()) || slot.height < row_height_) {
			return false;
		}
		bounds_ = slot;
		return true;
	}

	void Table::draw_cell(const std::string               &text,
						  const Math::Geometry::Rectangle &cell_bounds,
						  const Math::Geometry::Position  &origin,
						  const KShared::Colors::Color    &fill,
						  const KShared::Colors::Color    &cell_text_color) const {
		const Math::Geometry::Rectangle screen_bounds{cell_bounds.position + origin,
													  cell_bounds.width,
													  cell_bounds.height};
		Render::Scissor                 clip{screen_bounds};
		Render::draw_rectangle(screen_bounds, fill);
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
		const double column_width = bounds_.width.value() / static_cast<double>(headers_.size());
		const auto   make_cell    = [this, column_width](const std::size_t column, const std::size_t row) {
            const double x     = bounds_.left().value + static_cast<double>(column) * column_width;
            const double y     = bounds_.top().value + static_cast<double>(row) * row_height_.value();
            const double width = column + 1 == headers_.size() ? bounds_.right().value - x : column_width;
            return Math::Geometry::Rectangle{
					 {static_cast<float>(x + width / 2.0), static_cast<float>(y + row_height_.value() / 2.0)},
                Math::Geometry::Width{width},
                row_height_};
		};

		for (std::size_t column = 0; column < headers_.size(); ++column) {
			draw_cell(headers_[column], make_cell(column, 0), origin, header_color, text_color);
		}

		const auto visible_row_count = static_cast<std::size_t>(bounds_.height.value() / row_height_.value());
		const auto data_row_count    = visible_row_count > 0 ? visible_row_count - 1 : 0;
		for (std::size_t row = 0; row < std::min(rows_.size(), data_row_count); ++row) {
			for (std::size_t column = 0; column < headers_.size(); ++column) {
				draw_cell(rows_[row][column], make_cell(column, row + 1), origin, cell_color, text_color);
			}
		}
	}
} // namespace Opsiamethystos::Graphics::Panel::Components::MediumLevel
