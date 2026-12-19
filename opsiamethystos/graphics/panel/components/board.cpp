#include "opsiamethystos/graphics/panel/components/board.hpp"

#include <algorithm>
#include <cmath>
#include <opsiamethystos/graphics/renderer/renderer.hpp>
#include <utility>

namespace Opsiamethystos::Graphics::Panel::Components {
	bool Board::add(Primitive primitive, const Math::Geometry::Rectangle &primitive_bounds) {
		if (!Math::Geometry::can_contain(bounds_, primitive_bounds)) {
			return false;
		}

		primitives_.push_back(std::move(primitive));
		return true;
	}

	bool Board::draw_circle(const Math::Geometry::Circle &circle, const KShared::Colors::Color &color) {
		const Math::Geometry::Rectangle bounds{
			circle.position,
			Math::Geometry::Width{static_cast<double>(circle.radius.value()) * 2.0},
			Math::Geometry::Height{static_cast<double>(circle.radius.value()) * 2.0}};
		return add(LowLevel::Circle{circle, color}, bounds);
	}

	bool Board::draw_triangle(const Math::Geometry::Triangle &triangle, const KShared::Colors::Color &color) {
		const float left  = std::min({triangle.a.x, triangle.b.x, triangle.c.x});
		const float right = std::max({triangle.a.x, triangle.b.x, triangle.c.x});
		const float top   = std::min({triangle.a.y, triangle.b.y, triangle.c.y});
		const float floor = std::max({triangle.a.y, triangle.b.y, triangle.c.y});
		if (left == right || top == floor) {
			return false;
		}

		const Math::Geometry::Rectangle bounds{Math::Geometry::Position{(left + right) / 2.0F, (top + floor) / 2.0F},
											   Math::Geometry::Width{static_cast<double>(right - left)},
											   Math::Geometry::Height{static_cast<double>(floor - top)}};
		return add(TrianglePrimitive{triangle, color}, bounds);
	}

	bool Board::draw_arrow(Math::Geometry::Position      begin,
						   Math::Geometry::Position      end,
						   const float                   head_length,
						   const float                   head_half_width,
						   Math::Geometry::Thickness     thickness,
						   const KShared::Colors::Color &color) {
		const auto direction = end - begin;
		const auto length    = direction.length();
		if (length <= 0.0F) {
			return false;
		}

		const auto unit      = direction / length;
		const auto normal    = Math::Geometry::Position{-unit.y, unit.x};
		const auto head_base = end - unit * head_length;
		const auto triangle =
			Math::Geometry::Triangle{end, head_base + normal * head_half_width, head_base - normal * head_half_width};

		const float half_thickness = static_cast<float>(thickness.value()) / 2.0F;
		const float left           = std::min({begin.x, triangle.a.x, triangle.b.x, triangle.c.x}) - half_thickness;
		const float right          = std::max({begin.x, triangle.a.x, triangle.b.x, triangle.c.x}) + half_thickness;
		const float top            = std::min({begin.y, triangle.a.y, triangle.b.y, triangle.c.y}) - half_thickness;
		const float floor          = std::max({begin.y, triangle.a.y, triangle.b.y, triangle.c.y}) + half_thickness;
		const Math::Geometry::Rectangle bounds{Math::Geometry::Position{(left + right) / 2.0F, (top + floor) / 2.0F},
											   Math::Geometry::Width{static_cast<double>(right - left)},
											   Math::Geometry::Height{static_cast<double>(floor - top)}};
		return add(ArrowPrimitive{begin, end, head_length, head_half_width, thickness, color}, bounds);
	}

	bool Board::draw_line(Math::Geometry::Position      begin,
						  Math::Geometry::Position      end,
						  Math::Geometry::Thickness     thickness,
						  const KShared::Colors::Color &color) {
		LowLevel::Line line{begin, end, thickness, color};
		const auto     bounds = line.get_bounds();
		return add(std::move(line), bounds);
	}

	bool Board::draw_rectangle(const Math::Geometry::Rectangle &rectangle, const KShared::Colors::Color &color) {
		return add(LowLevel::Rectangle{rectangle, color}, rectangle);
	}

	bool Board::draw_text(const Math::Geometry::Rectangle &maximum_bounds,
						  std::string                      text,
						  const KShared::Colors::Color    &color,
						  GreaterThanZeroValue<int>        font_size) {
		return add(LowLevel::Text{maximum_bounds, std::move(text), color, font_size}, maximum_bounds);
	}

	bool Board::draw_texture(std::shared_ptr<const Graphics::Texture> texture,
							 const Math::Geometry::Position          &center,
							 const GreaterThanZeroValue<float>        scale) {
		if (!texture || texture->get_width() <= 0 || texture->get_height() <= 0) {
			return false;
		}

		const float                     scaled_width  = static_cast<float>(texture->get_width()) * scale.value();
		const float                     scaled_height = static_cast<float>(texture->get_height()) * scale.value();
		const Math::Geometry::Position  top_left{center.x - scaled_width / 2.0F, center.y - scaled_height / 2.0F};
		const Math::Geometry::Rectangle bounds{center,
											   Math::Geometry::Width{static_cast<double>(scaled_width)},
											   Math::Geometry::Height{static_cast<double>(scaled_height)}};
		return add(TexturePrimitive{std::move(texture), top_left, scale}, bounds);
	}

	void Board::draw(const Math::Geometry::Position &origin) const {
		for (const auto &primitive : primitives_) {
			std::visit(
				[&origin](const auto &drawable) {
					if constexpr (requires { drawable.draw(origin); }) {
						drawable.draw(origin);
					} else if constexpr (std::is_same_v<std::remove_cvref_t<decltype(drawable)>, TrianglePrimitive>) {
						Renderer::draw_triangle(
							Math::Geometry::Triangle{
								{drawable.triangle.a.x + origin.x, drawable.triangle.a.y + origin.y},
								{drawable.triangle.b.x + origin.x, drawable.triangle.b.y + origin.y},
								{drawable.triangle.c.x + origin.x, drawable.triangle.c.y + origin.y}},
							drawable.color);
					} else if constexpr (std::is_same_v<std::remove_cvref_t<decltype(drawable)>, ArrowPrimitive>) {
						Renderer::draw_arrow(drawable.begin + origin,
											 drawable.end + origin,
											 drawable.head_length,
											 drawable.head_half_width,
											 drawable.thickness,
											 drawable.color);
					} else if constexpr (std::is_same_v<std::remove_cvref_t<decltype(drawable)>, TexturePrimitive>) {
						Renderer::draw_texture(*drawable.texture,
											   {drawable.top_left.x + origin.x, drawable.top_left.y + origin.y},
											   RotationMeasure{0.0F},
											   drawable.scale);
					}
				},
				primitive);
		}
	}
} // namespace Opsiamethystos::Graphics::Panel::Components
