#include "opsiamethystos/graphics/panel/components/low_level/list_box.hpp"

#include "opsiamethystos/graphics/panel/components/utf8.hpp"
#include "opsiamethystos/graphics/render/render.hpp"
#include "opsiamethystos/logger.hpp"

#include <algorithm>
#include <stdexcept>
#include <unordered_set>
#include <utility>

namespace Opsiamethystos::Graphics::Panel::Components::LowLevel {
	namespace {
		constexpr float text_padding = 8.0F;
	} // namespace

	ListBox::ListBox(const Math::Geometry::Rectangle  &bounds,
					 std::vector<std::string>          labels,
					 const std::size_t                 initial_selection,
					 const GreaterThanZeroValue<float> row_height,
					 const GreaterThanZeroValue<int>   font_size,
					 const KShared::Colors::Color     &background_color,
					 const KShared::Colors::Color     &text_color,
					 const KShared::Colors::Color     &selected_color,
					 const KShared::Colors::Color     &highlight_color,
					 Drivers::Mouse::Source            mouse)
		: background_(bounds, background_color)
		, labels_(std::move(labels))
		, selected_index_(initial_selection)
		, row_height_(row_height)
		, font_size_(font_size)
		, mouse_(std::move(mouse))
		, text_color_(text_color)
		, selected_color_(selected_color)
		, highlight_color_(highlight_color) {
		if (labels_.empty()) {
			throw std::invalid_argument("ListBox needs at least one label");
		}
		if (selected_index_ >= labels_.size()) {
			throw std::invalid_argument("ListBox initial selection is outside the labels");
		}
		if (!mouse_.cursor_position) {
			throw std::invalid_argument("ListBox needs Mouse::Source::cursor_position");
		}
		if (!mouse_.was_pressed) {
			throw std::invalid_argument("ListBox needs Mouse::Source::was_pressed");
		}
		if (!mouse_.wheel_move) {
			throw std::invalid_argument("ListBox needs Mouse::Source::wheel_move");
		}

		std::unordered_set<std::string> unique_labels;
		unique_labels.reserve(labels_.size());
		for (const auto &label : labels_) {
			if (!Utf8::is_valid(label)) {
				throw std::invalid_argument("ListBox labels must be well-formed UTF-8");
			}
			if (!unique_labels.insert(label).second) {
				throw std::invalid_argument("ListBox labels must be unique");
			}
		}

		if (selected_color_ == highlight_color_) {
			opsiamethystos_logger.log<KShared::KLoggin::Level::Warning>(
				"ListBox selected and highlighted colors are equal; use different colors to distinguish them");
		}
		if (background_.get_bounds().height.value() < row_height_.value()) {
			opsiamethystos_logger.log<KShared::KLoggin::Level::Warning>(
				"ListBox height is smaller than one row; the row will be clipped");
		}
	}

	Math::Geometry::Rectangle ListBox::screen_bounds(const Math::Geometry::Position &origin) const {
		const auto bounds = background_.get_bounds();
		return {bounds.position + origin, bounds.width, bounds.height};
	}

	float ListBox::maximum_scroll() const noexcept {
		const auto content_height = static_cast<float>(labels_.size()) * row_height_.value();
		return std::max(0.0F, content_height - static_cast<float>(background_.get_bounds().height.value()));
	}

	void ListBox::scroll_from_wheel(const Math::Geometry::Position &origin) {
		if (!Drivers::Mouse::is_cursor_inside(mouse_.cursor_position(), screen_bounds(origin))) {
			return;
		}

		vertical_scroll_ -= mouse_.wheel_move() * row_height_.value();
		vertical_scroll_ = std::clamp(vertical_scroll_, 0.0F, maximum_scroll());
	}

	void ListBox::select_row_at_cursor(const Math::Geometry::Position &origin) {
		const auto cursor  = mouse_.cursor_position();
		const auto bounds  = background_.get_bounds();
		const auto local_y = cursor.y - origin.y - bounds.top().value;
		if (local_y < 0.0F || local_y >= bounds.height.value()) {
			return;
		}

		const auto row = static_cast<std::size_t>((local_y + vertical_scroll_) / row_height_.value());
		if (row < labels_.size()) {
			selected_index_ = row;
		}
	}

	void ListBox::handle_input(const Math::Geometry::Position &origin) {
		scroll_from_wheel(origin);
		if (!mouse_.was_pressed(Drivers::Mouse::Buttons::LEFT)) {
			return;
		}
		if (Drivers::Mouse::is_cursor_inside(mouse_.cursor_position(), screen_bounds(origin))) {
			select_row_at_cursor(origin);
		}
	}

	void ListBox::draw(const Math::Geometry::Position &origin) const {
		const auto bounds = background_.get_bounds();
		background_.draw(origin);

		const Render::Scissor clip{screen_bounds(origin)};
		for (std::size_t index = 0; index < labels_.size(); ++index) {
			const float row_top =
				bounds.top().value + static_cast<float>(index) * row_height_.value() - vertical_scroll_;
			const auto row =
				Math::Geometry::Rectangle::from_edges(Math::Geometry::Left{bounds.left().value},
													  Math::Geometry::Top{row_top},
													  Math::Geometry::Right{bounds.right().value},
													  Math::Geometry::Floor{row_top + row_height_.value()});

			if (index == selected_index_) {
				Render::draw_rectangle(Math::Geometry::Rectangle{row.position + origin, row.width, row.height},
									   selected_color_);
			}

			Render::draw_simple_text(
				labels_[index],
				Math::Geometry::Position{row.left().value + text_padding + origin.x,
										 row.position.y + origin.y - static_cast<float>(font_size_.value()) / 2.0F},
				font_size_,
				text_color_);
		}
	}

	void ListBox::run(const Math::Geometry::Position &origin) {
		handle_input(origin);
		draw(origin);
	}
} // namespace Opsiamethystos::Graphics::Panel::Components::LowLevel
