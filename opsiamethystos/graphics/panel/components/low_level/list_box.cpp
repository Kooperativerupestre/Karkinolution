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
		constexpr float text_padding            = 8.0F;
		constexpr float scrollbar_width         = 12.0F;
		constexpr float scrollbar_minimum_thumb = 20.0F;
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
					 const KShared::Colors::Color     &scrollbar_color,
					 Drivers::Mouse::Source            mouse,
					 Drivers::Keyboard::Source         keyboard)
		: background_(bounds, background_color)
		, labels_(std::move(labels))
		, selected_index_(initial_selection)
		, highlighted_index_(initial_selection)
		, row_height_(row_height)
		, font_size_(font_size)
		, keyboard_(std::move(keyboard))
		, mouse_(std::move(mouse))
		, text_color_(text_color)
		, selected_color_(selected_color)
		, highlight_color_(highlight_color)
		, scrollbar_color_(scrollbar_color) {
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
		if (!mouse_.is_down) {
			throw std::invalid_argument("ListBox needs Mouse::Source::is_down");
		}
		if (!keyboard_.key_pressed) {
			throw std::invalid_argument("ListBox needs Keyboard::Source::key_pressed");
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

	Math::Geometry::Rectangle ListBox::content_viewport() const {
		const auto bounds = background_.get_bounds();
		if (maximum_scroll() == 0.0F) {
			return bounds;
		}
		return Math::Geometry::Rectangle::from_edges(Math::Geometry::Left{bounds.left().value},
													 Math::Geometry::Top{bounds.top().value},
													 Math::Geometry::Right{bounds.right().value - scrollbar_width},
													 Math::Geometry::Floor{bounds.floor().value});
	}

	Math::Geometry::Rectangle ListBox::scrollbar_track() const {
		const auto bounds = background_.get_bounds();
		return Math::Geometry::Rectangle::from_edges(Math::Geometry::Left{bounds.right().value - scrollbar_width},
													 Math::Geometry::Top{bounds.top().value},
													 Math::Geometry::Right{bounds.right().value},
													 Math::Geometry::Floor{bounds.floor().value});
	}

	Math::Geometry::Rectangle ListBox::scrollbar_thumb() const {
		const auto  track           = scrollbar_track();
		const float track_height    = static_cast<float>(track.height.value());
		const float content_height  = static_cast<float>(labels_.size()) * row_height_.value();
		const float viewport_height = static_cast<float>(background_.get_bounds().height.value());
		const float fraction        = viewport_height / content_height;
		const float thumb_height = std::min(track_height, std::max(scrollbar_minimum_thumb, track_height * fraction));
		const float travel       = track_height - thumb_height;
		const float maximum      = maximum_scroll();
		const float top          = track.top().value + (maximum == 0.0F ? 0.0F : travel * vertical_scroll_ / maximum);
		return Math::Geometry::Rectangle::from_edges(Math::Geometry::Left{track.left().value},
													 Math::Geometry::Top{top},
													 Math::Geometry::Right{track.right().value},
													 Math::Geometry::Floor{top + thumb_height});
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

	void ListBox::update_scrollbar_drag(const Math::Geometry::Position &origin) {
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

	void ListBox::handle_scrollbar_press(const Math::Geometry::Position &origin) {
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

		const float viewport = static_cast<float>(background_.get_bounds().height.value());
		vertical_scroll_ += cursor.y < screen_thumb.top().value ? -viewport : viewport;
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
			selected_index_    = row;
			highlighted_index_ = row;
		}
	}

	void ListBox::handle_keyboard() {
		if (!focused_) {
			return;
		}

		if (keyboard_.key_pressed(Drivers::Keyboard::Key::UP)) {
			if (highlighted_index_ > 0) {
				--highlighted_index_;
			}
		}
		if (keyboard_.key_pressed(Drivers::Keyboard::Key::DOWN)) {
			if (highlighted_index_ + 1 < labels_.size()) {
				++highlighted_index_;
			}
		}
		if (keyboard_.key_pressed(Drivers::Keyboard::Key::ENTER)) {
			selected_index_ = highlighted_index_;
		}
	}

	void ListBox::handle_input(const Math::Geometry::Position &origin) {
		if (mouse_.was_pressed(Drivers::Mouse::Buttons::LEFT)) {
			focused_ = Drivers::Mouse::is_cursor_inside(mouse_.cursor_position(), screen_bounds(origin));
		}
		update_scrollbar_drag(origin);
		if (dragging_scrollbar_) {
			return;
		}
		scroll_from_wheel(origin);
		handle_scrollbar_press(origin);
		if (mouse_.was_pressed(Drivers::Mouse::Buttons::LEFT)
			&& Drivers::Mouse::is_cursor_inside(mouse_.cursor_position(), screen_bounds(origin))) {
			if (!(maximum_scroll() > 0.0F
				  && Drivers::Mouse::is_cursor_inside(mouse_.cursor_position(),
													  Math::Geometry::Rectangle{scrollbar_track().position + origin,
																				scrollbar_track().width,
																				scrollbar_track().height}))) {
				select_row_at_cursor(origin);
			}
		}
		handle_keyboard();
	}

	void ListBox::draw(const Math::Geometry::Position &origin) const {
		const auto bounds   = background_.get_bounds();
		const auto viewport = content_viewport();
		background_.draw(origin);

		const Render::Scissor clip{
			Math::Geometry::Rectangle{viewport.position + origin, viewport.width, viewport.height}};
		for (std::size_t index = 0; index < labels_.size(); ++index) {
			const float row_top =
				bounds.top().value + static_cast<float>(index) * row_height_.value() - vertical_scroll_;
			const auto row =
				Math::Geometry::Rectangle::from_edges(Math::Geometry::Left{viewport.left().value},
													  Math::Geometry::Top{row_top},
													  Math::Geometry::Right{viewport.right().value},
													  Math::Geometry::Floor{row_top + row_height_.value()});

			if (index == selected_index_) {
				Render::draw_rectangle(Math::Geometry::Rectangle{row.position + origin, row.width, row.height},
									   selected_color_);
			} else if (index == highlighted_index_ && focused_) {
				Render::draw_rectangle(Math::Geometry::Rectangle{row.position + origin, row.width, row.height},
									   highlight_color_);
			}

			Render::draw_simple_text(
				labels_[index],
				Math::Geometry::Position{row.left().value + text_padding + origin.x,
										 row.position.y + origin.y - static_cast<float>(font_size_.value()) / 2.0F},
				font_size_,
				text_color_);
		}

		if (maximum_scroll() > 0.0F) {
			const auto track = scrollbar_track();
			const auto thumb = scrollbar_thumb();
			Render::draw_rectangle(Math::Geometry::Rectangle{track.position + origin, track.width, track.height},
								   scrollbar_color_.with_alpha(KShared::Colors::Components::Alpha{0.25F}));
			Render::draw_rectangle(Math::Geometry::Rectangle{thumb.position + origin, thumb.width, thumb.height},
								   scrollbar_color_);
		}
	}

	std::optional<Math::Geometry::Rectangle> ListBox::get_scrollbar_track_bounds() const {
		if (maximum_scroll() == 0.0F) {
			return std::nullopt;
		}
		return scrollbar_track();
	}

	std::optional<Math::Geometry::Rectangle> ListBox::get_scrollbar_thumb_bounds() const {
		if (maximum_scroll() == 0.0F) {
			return std::nullopt;
		}
		return scrollbar_thumb();
	}

	void ListBox::run(const Math::Geometry::Position &origin) {
		handle_input(origin);
		draw(origin);
	}
} // namespace Opsiamethystos::Graphics::Panel::Components::LowLevel
