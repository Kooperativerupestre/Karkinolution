#include "opsiamethystos/graphics/panel/components/low_level/drop_box.hpp"

#include "opsiamethystos/graphics/renderer/renderer.hpp"

#include <stdexcept>
#include <utility>

namespace Opsiamethystos::Graphics::Panel::Components::LowLevel {
	namespace {
		constexpr float text_padding = 8.0F;
	} // namespace

	Math::Geometry::Rectangle DropBox::validate_bounds(const Math::Geometry::Rectangle  &bounds,
													   const GreaterThanZeroValue<float> row_height) {
		if (bounds.height.value() <= row_height.value()) {
			throw std::invalid_argument("DropBox bounds must leave space for the field and the ListBox");
		}
		return bounds;
	}

	Math::Geometry::Rectangle DropBox::list_bounds(const Math::Geometry::Rectangle  &bounds,
												   const GreaterThanZeroValue<float> row_height) {
		static_cast<void>(validate_bounds(bounds, row_height));
		const float top = bounds.top().value + row_height.value();
		return Math::Geometry::Rectangle::from_edges(Math::Geometry::Left{bounds.left().value},
													 Math::Geometry::Top{top},
													 Math::Geometry::Right{bounds.right().value},
													 Math::Geometry::Floor{bounds.floor().value});
	}

	DropBox::DropBox(const Math::Geometry::Rectangle                                         &bounds,
					 const std::vector<std::string>                                           labels,
					 const std::size_t                                                        initial_selection,
					 const GreaterThanZeroValue<float>                                        row_height,
					 const GreaterThanZeroValue<int>                                          font_size,
					 const KShared::Colors::Color                                            &background_color,
					 const KShared::Colors::Color                                            &text_color,
					 const KShared::Colors::Color                                            &selected_color,
					 const KShared::Colors::Color                                            &highlight_color,
					 const KShared::Colors::Color                                            &scrollbar_color,
					 Drivers::Mouse::Source                                                   mouse,
					 Drivers::Keyboard::Source                                                keyboard,
					 std::function<Drivers::Font::TextMeasurement(std::string_view, int32_t)> measure)
		: background_(validate_bounds(bounds, row_height), background_color)
		, mouse_(mouse)
		, row_height_(row_height)
		, font_size_(font_size)
		, background_color_(background_color)
		, text_color_(text_color)
		, list_box_(list_bounds(bounds, row_height),
					std::move(labels),
					initial_selection,
					row_height,
					font_size,
					background_color,
					text_color,
					selected_color,
					highlight_color,
					scrollbar_color,
					mouse,
					std::move(keyboard),
					std::move(measure)) {}

	Math::Geometry::Rectangle DropBox::field_bounds() const {
		const auto bounds = background_.get_bounds();
		return Math::Geometry::Rectangle::from_edges(Math::Geometry::Left{bounds.left().value},
													 Math::Geometry::Top{bounds.top().value},
													 Math::Geometry::Right{bounds.right().value},
													 Math::Geometry::Floor{bounds.top().value + row_height_.value()});
	}

	Math::Geometry::Rectangle DropBox::screen_field_bounds(const Math::Geometry::Position &origin) const {
		const auto bounds = field_bounds();
		return {bounds.position + origin, bounds.width, bounds.height};
	}

	std::string DropBox::extract_input() {
		open_ = false;
		return list_box_.get_selected();
	}

	bool DropBox::set_slot(const Math::Geometry::Rectangle &slot) {
		static_cast<void>(validate_bounds(slot, row_height_));
		if (!background_.set_slot(slot)) {
			return false;
		}
		return list_box_.set_slot(list_bounds(slot, row_height_));
	}

	void DropBox::handle_input(const Math::Geometry::Position &origin) {
		if (mouse_.was_pressed(Drivers::Mouse::Buttons::LEFT)) {
			const auto cursor = mouse_.cursor_position();
			if (!open_) {
				open_ = Drivers::Mouse::is_cursor_inside(cursor, screen_field_bounds(origin));
			} else if (!Drivers::Mouse::is_cursor_inside(
						   cursor,
						   Math::Geometry::Rectangle{list_box_.get_bounds().position + origin,
													 list_box_.get_bounds().width,
													 list_box_.get_bounds().height})) {
				open_ = false;
			}
		}

		if (open_) {
			list_box_.handle_input(origin);
		}
	}

	void DropBox::draw(const Math::Geometry::Position &origin) const {
		const auto field        = field_bounds();
		const auto screen_field = screen_field_bounds(origin);
		Renderer::draw_rectangle(screen_field, background_color_);
		const Renderer::Scissor clip{screen_field};
		Renderer::draw_simple_text(
			list_box_.get_selected(),
			Math::Geometry::Position{field.left().value + origin.x + text_padding,
									 field.position.y + origin.y - static_cast<float>(font_size_.value()) / 2.0F},
			font_size_,
			text_color_);

		if (open_) {
			list_box_.draw(origin);
		}
	}

	void DropBox::run(const Math::Geometry::Position &origin) {
		handle_input(origin);
		draw(origin);
	}
} // namespace Opsiamethystos::Graphics::Panel::Components::LowLevel
