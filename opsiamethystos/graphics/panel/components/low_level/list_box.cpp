#include "opsiamethystos/graphics/panel/components/low_level/list_box.hpp"

#include "opsiamethystos/graphics/panel/components/utf8.hpp"
#include "opsiamethystos/graphics/renderer/renderer.hpp"
#include "opsiamethystos/logger.hpp"

#include <algorithm>
#include <stdexcept>
#include <unordered_set>
#include <utility>

namespace Opsiamethystos::Graphics::Panel::Components::LowLevel {
	namespace {
		constexpr float text_padding            = 8.0F;
		constexpr float scrollbar_width         = 12.0F;
		constexpr float scrollbar_height        = 12.0F;
		constexpr float scrollbar_minimum_thumb = 20.0F;
	} // namespace

	ListBox::ListBox(const Math::Geometry::Rectangle                                         &bounds,
					 std::vector<std::string>                                                 labels,
					 const std::size_t                                                        initial_selection,
					 const GreaterThanZeroValue<float>                                        row_height,
					 const GreaterThanZeroValue<int>                                          font_size,
					 std::optional<KShared::Colors::Color>                                    background_color,
					 const KShared::Colors::Color                                            &text_color,
					 const KShared::Colors::Color                                            &selected_color,
					 const KShared::Colors::Color                                            &highlight_color,
					 const KShared::Colors::Color                                            &scrollbar_color,
					 Drivers::Mouse::Source                                                   mouse,
					 Drivers::Keyboard::Source                                                keyboard,
					 std::function<Drivers::Font::TextMeasurement(std::string_view, int32_t)> measure)
		: background_(bounds, background_color.value_or(KShared::Colors::Presets::Black))
		, background_color_(std::move(background_color))
		, labels_(std::move(labels))
		, selected_index_(initial_selection)
		, highlighted_index_(initial_selection)
		, row_height_(row_height)
		, font_size_(font_size)
		, keyboard_(std::move(keyboard))
		, mouse_(std::move(mouse))
		, measure_(std::move(measure))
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
		if (!measure_) {
			throw std::invalid_argument("ListBox needs a text measure function");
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

	std::pair<bool, bool> ListBox::scrollbar_state() const {
		const auto bounds         = background_.get_bounds();
		const auto content_height = static_cast<float>(labels_.size()) * row_height_.value();
		float      content_width  = 0.0F;
		for (const auto &label : labels_) {
			content_width = std::max(content_width, measure_(label, font_size_.value()).width + 2.0F * text_padding);
		}

		bool vertical   = false;
		bool horizontal = false;
		for (int iteration = 0; iteration < 3; ++iteration) {
			const float viewport_width = static_cast<float>(bounds.width.value()) - (vertical ? scrollbar_width : 0.0F);
			const float viewport_height =
				static_cast<float>(bounds.height.value()) - (horizontal ? scrollbar_height : 0.0F);
			const bool next_horizontal = content_width > viewport_width;
			const bool next_vertical   = content_height > viewport_height;
			if (next_vertical == vertical && next_horizontal == horizontal) {
				break;
			}
			vertical   = next_vertical;
			horizontal = next_horizontal;
		}
		return {vertical, horizontal};
	}

	bool ListBox::has_horizontal_scroll() const {
		return scrollbar_state().second;
	}

	bool ListBox::has_vertical_scroll() const {
		return scrollbar_state().first;
	}

	Math::Geometry::Rectangle ListBox::content_viewport() const {
		const auto [vertical, horizontal] = scrollbar_state();
		const auto bounds                 = background_.get_bounds();
		return Math::Geometry::Rectangle::from_edges(
			Math::Geometry::Left{bounds.left().value},
			Math::Geometry::Top{bounds.top().value},
			Math::Geometry::Right{bounds.right().value - (vertical ? scrollbar_width : 0.0F)},
			Math::Geometry::Floor{bounds.floor().value - (horizontal ? scrollbar_height : 0.0F)});
	}

	Math::Geometry::Rectangle ListBox::scrollbar_track() const {
		const auto bounds = background_.get_bounds();
		return Math::Geometry::Rectangle::from_edges(
			Math::Geometry::Left{bounds.right().value - scrollbar_width},
			Math::Geometry::Top{bounds.top().value},
			Math::Geometry::Right{bounds.right().value},
			Math::Geometry::Floor{bounds.floor().value - (has_horizontal_scroll() ? scrollbar_height : 0.0F)});
	}

	Math::Geometry::Rectangle ListBox::horizontal_scrollbar_track() const {
		const auto bounds = background_.get_bounds();
		return Math::Geometry::Rectangle::from_edges(
			Math::Geometry::Left{bounds.left().value},
			Math::Geometry::Top{bounds.floor().value - scrollbar_height},
			Math::Geometry::Right{bounds.right().value - (has_vertical_scroll() ? scrollbar_width : 0.0F)},
			Math::Geometry::Floor{bounds.floor().value});
	}

	Math::Geometry::Rectangle ListBox::scrollbar_thumb() const {
		const auto  track           = scrollbar_track();
		const float track_height    = static_cast<float>(track.height.value());
		const float content_height  = static_cast<float>(labels_.size()) * row_height_.value();
		const float viewport_height = static_cast<float>(content_viewport().height.value());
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

	Math::Geometry::Rectangle ListBox::horizontal_scrollbar_thumb() const {
		const auto  track          = horizontal_scrollbar_track();
		const float track_width    = static_cast<float>(track.width.value());
		const float content_width  = maximum_horizontal_scroll() + static_cast<float>(content_viewport().width.value());
		const float viewport_width = static_cast<float>(content_viewport().width.value());
		const float fraction       = viewport_width / content_width;
		const float thumb_width    = std::min(track_width, std::max(scrollbar_minimum_thumb, track_width * fraction));
		const float travel         = track_width - thumb_width;
		const float maximum        = maximum_horizontal_scroll();
		const float left = track.left().value + (maximum == 0.0F ? 0.0F : travel * horizontal_scroll_ / maximum);
		return Math::Geometry::Rectangle::from_edges(Math::Geometry::Left{left},
													 Math::Geometry::Top{track.top().value},
													 Math::Geometry::Right{left + thumb_width},
													 Math::Geometry::Floor{track.floor().value});
	}

	float ListBox::maximum_scroll() const {
		const auto content_height = static_cast<float>(labels_.size()) * row_height_.value();
		return std::max(0.0F, content_height - static_cast<float>(content_viewport().height.value()));
	}

	float ListBox::maximum_horizontal_scroll() const {
		float content_width = 0.0F;
		for (const auto &label : labels_) {
			content_width = std::max(content_width, measure_(label, font_size_.value()).width + 2.0F * text_padding);
		}
		return std::max(0.0F, content_width - static_cast<float>(content_viewport().width.value()));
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

	void ListBox::update_horizontal_scrollbar_drag(const Math::Geometry::Position &origin) {
		if (!dragging_horizontal_scrollbar_) {
			return;
		}
		if (!mouse_.is_down(Drivers::Mouse::Buttons::LEFT)) {
			dragging_horizontal_scrollbar_ = false;
			return;
		}

		const auto  track        = horizontal_scrollbar_track();
		const auto  thumb        = horizontal_scrollbar_thumb();
		const float track_left   = track.left().value + origin.x;
		const float travel       = static_cast<float>(track.width.value() - thumb.width.value());
		const float desired_left = mouse_.cursor_position().x - horizontal_scrollbar_drag_offset_;
		const float thumb_left   = std::clamp(desired_left, track_left, track_left + travel);
		if (travel > 0.0F) {
			horizontal_scroll_ = (thumb_left - track_left) / travel * maximum_horizontal_scroll();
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

	void ListBox::handle_horizontal_scrollbar_press(const Math::Geometry::Position &origin) {
		if (!mouse_.was_pressed(Drivers::Mouse::Buttons::LEFT) || !has_horizontal_scroll()) {
			return;
		}

		const auto cursor       = mouse_.cursor_position();
		const auto track        = horizontal_scrollbar_track();
		const auto thumb        = horizontal_scrollbar_thumb();
		const auto screen_track = Math::Geometry::Rectangle{track.position + origin, track.width, track.height};
		const auto screen_thumb = Math::Geometry::Rectangle{thumb.position + origin, thumb.width, thumb.height};
		if (!Drivers::Mouse::is_cursor_inside(cursor, screen_track)) {
			return;
		}

		if (Drivers::Mouse::is_cursor_inside(cursor, screen_thumb)) {
			dragging_horizontal_scrollbar_    = true;
			horizontal_scrollbar_drag_offset_ = cursor.x - screen_thumb.left().value;
			return;
		}

		const float viewport = static_cast<float>(content_viewport().width.value());
		horizontal_scroll_ += cursor.x < screen_thumb.left().value ? -viewport : viewport;
		horizontal_scroll_ = std::clamp(horizontal_scroll_, 0.0F, maximum_horizontal_scroll());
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

		bool highlight_moved = false;
		if (keyboard_.key_pressed(Drivers::Keyboard::Key::UP)) {
			if (highlighted_index_ > 0) {
				--highlighted_index_;
				highlight_moved = true;
			}
		}
		if (keyboard_.key_pressed(Drivers::Keyboard::Key::DOWN)) {
			if (highlighted_index_ + 1 < labels_.size()) {
				++highlighted_index_;
				highlight_moved = true;
			}
		}
		if (highlight_moved) {
			keep_highlighted_row_visible();
		}
		if (keyboard_.key_pressed(Drivers::Keyboard::Key::ENTER)) {
			selected_index_ = highlighted_index_;
		}
	}

	void ListBox::keep_highlighted_row_visible() {
		const float row_top         = static_cast<float>(highlighted_index_) * row_height_.value();
		const float row_bottom      = row_top + row_height_.value();
		const float viewport_height = static_cast<float>(content_viewport().height.value());
		if (row_top < vertical_scroll_) {
			vertical_scroll_ = row_top;
		} else if (row_bottom > vertical_scroll_ + viewport_height) {
			vertical_scroll_ = row_bottom - viewport_height;
		}
		vertical_scroll_ = std::clamp(vertical_scroll_, 0.0F, maximum_scroll());
	}

	void ListBox::handle_input(const Math::Geometry::Position &origin) {
		if (mouse_.was_pressed(Drivers::Mouse::Buttons::LEFT)) {
			focused_ = Drivers::Mouse::is_cursor_inside(mouse_.cursor_position(), screen_bounds(origin));
		}
		update_scrollbar_drag(origin);
		if (dragging_scrollbar_) {
			return;
		}
		update_horizontal_scrollbar_drag(origin);
		if (dragging_horizontal_scrollbar_) {
			return;
		}
		scroll_from_wheel(origin);
		handle_scrollbar_press(origin);
		handle_horizontal_scrollbar_press(origin);
		if (mouse_.was_pressed(Drivers::Mouse::Buttons::LEFT)
			&& Drivers::Mouse::is_cursor_inside(mouse_.cursor_position(), screen_bounds(origin))) {
			const auto cursor           = mouse_.cursor_position();
			const auto vertical_track   = Math::Geometry::Rectangle{scrollbar_track().position + origin,
                                                                  scrollbar_track().width,
                                                                  scrollbar_track().height};
			const auto horizontal_track = Math::Geometry::Rectangle{horizontal_scrollbar_track().position + origin,
																	horizontal_scrollbar_track().width,
																	horizontal_scrollbar_track().height};
			const bool on_vertical_track =
				has_vertical_scroll() && Drivers::Mouse::is_cursor_inside(cursor, vertical_track);
			const bool on_horizontal_track =
				has_horizontal_scroll() && Drivers::Mouse::is_cursor_inside(cursor, horizontal_track);
			if (!on_vertical_track && !on_horizontal_track) {
				select_row_at_cursor(origin);
			}
		}
		handle_keyboard();
	}

	void ListBox::draw(const Math::Geometry::Position &origin) const {
		const auto bounds   = background_.get_bounds();
		const auto viewport = content_viewport();
		if (background_color_) {
			background_.draw(origin);
		}

		const Renderer::Scissor clip{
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
				Renderer::draw_rectangle(Math::Geometry::Rectangle{row.position + origin, row.width, row.height},
										 selected_color_);
			} else if (index == highlighted_index_ && focused_) {
				Renderer::draw_rectangle(Math::Geometry::Rectangle{row.position + origin, row.width, row.height},
										 highlight_color_);
			}

			Renderer::draw_simple_text(
				labels_[index],
				Math::Geometry::Position{row.left().value + text_padding + origin.x - horizontal_scroll_,
										 row.position.y + origin.y - static_cast<float>(font_size_.value()) / 2.0F},
				font_size_,
				text_color_);
		}

		if (maximum_scroll() > 0.0F) {
			const auto track = scrollbar_track();
			const auto thumb = scrollbar_thumb();
			Renderer::draw_rectangle(Math::Geometry::Rectangle{track.position + origin, track.width, track.height},
									 scrollbar_color_.with_alpha(KShared::Colors::Components::Alpha{0.25F}));
			Renderer::draw_rectangle(Math::Geometry::Rectangle{thumb.position + origin, thumb.width, thumb.height},
									 scrollbar_color_);
		}

		if (has_horizontal_scroll()) {
			const auto track = horizontal_scrollbar_track();
			const auto thumb = horizontal_scrollbar_thumb();
			Renderer::draw_rectangle(Math::Geometry::Rectangle{track.position + origin, track.width, track.height},
									 scrollbar_color_.with_alpha(KShared::Colors::Components::Alpha{0.25F}));
			Renderer::draw_rectangle(Math::Geometry::Rectangle{thumb.position + origin, thumb.width, thumb.height},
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

	std::optional<Math::Geometry::Rectangle> ListBox::get_horizontal_scrollbar_track_bounds() const {
		if (!has_horizontal_scroll()) {
			return std::nullopt;
		}
		return horizontal_scrollbar_track();
	}

	std::optional<Math::Geometry::Rectangle> ListBox::get_horizontal_scrollbar_thumb_bounds() const {
		if (!has_horizontal_scroll()) {
			return std::nullopt;
		}
		return horizontal_scrollbar_thumb();
	}

	void ListBox::run(const Math::Geometry::Position &origin) {
		handle_input(origin);
		draw(origin);
	}
} // namespace Opsiamethystos::Graphics::Panel::Components::LowLevel
