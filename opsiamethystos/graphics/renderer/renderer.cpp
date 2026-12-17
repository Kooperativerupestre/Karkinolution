#include "opsiamethystos/drivers/font.hpp"
#include "opsiamethystos/graphics/panel/colors.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"
#include "shared/core/color.hpp"
#include "shared/math/stats/compile_values.hpp"

#include <cmath>
#include <opsiamethystos/graphics/internal/texture_impl.hpp>
#include <opsiamethystos/graphics/renderer/renderer.hpp>
#include <opsiamethystos/graphics/texture.hpp>
#include <raylib.h>

namespace Opsiamethystos::Graphics {
	Renderer::Scissor::Scissor(const Math::Geometry::Rectangle &rectangle) {
		const int left   = static_cast<int>(std::floor(rectangle.left().value));
		const int top    = static_cast<int>(std::floor(rectangle.top().value));
		const int right  = static_cast<int>(std::ceil(rectangle.right().value));
		const int bottom = static_cast<int>(std::ceil(rectangle.floor().value));
		BeginScissorMode(left, top, right - left, bottom - top);
	}

	Renderer::Scissor::~Scissor() {
		EndScissorMode();
	}

	void Renderer::draw_line(const Math::Geometry::Position  &begin,
							 const Math::Geometry::Position  &end,
							 const Math::Geometry::Thickness &thickness,
							 const KShared::Colors::Color    &color) {
		DrawLineEx(Vector2{begin.x, begin.y},
				   Vector2{end.x, end.y},
				   thickness.value(),
				   Opsiamethystos::Graphics::Panel::Colors::translate(color));
	}

	void Renderer::draw_arrow(const Math::Geometry::Position  &begin,
							  const Math::Geometry::Position  &end,
							  const float                      head_length,
							  const float                      head_half_width,
							  const Math::Geometry::Thickness &thickness,
							  const KShared::Colors::Color    &color) {
		const Math::Geometry::Position direction = end - begin;
		const float                    length    = direction.length();
		if (length <= 0.0F) {
			return;
		}

		const Math::Geometry::Position unit = direction / length;
		const Math::Geometry::Position normal{-unit.y, unit.x};
		const Math::Geometry::Position head_base = end - unit * head_length;

		draw_line(begin, head_base, thickness, color);
		draw_triangle({end, head_base + normal * head_half_width, head_base - normal * head_half_width}, color);
	}

	void Renderer::draw_rectangle(const Math::Geometry::Rectangle &rectangle, const KShared::Colors::Color &color) {
		DrawRectangle(rectangle.left().value,
					  rectangle.top().value,
					  rectangle.width.value(),
					  rectangle.height.value(),
					  Opsiamethystos::Graphics::Panel::Colors::translate(color));
	}

	void Renderer::draw_rectangle_lines(const Math::Geometry::Rectangle &rectangle,
										const Math::Geometry::Thickness &thickness,
										const KShared::Colors::Color    &color) {
		DrawRectangleLinesEx(Rectangle{.x      = rectangle.left().value,
									   .y      = rectangle.top().value,
									   .width  = static_cast<float>(rectangle.width.value()),
									   .height = static_cast<float>(rectangle.height.value())},
							 thickness.value(),
							 Opsiamethystos::Graphics::Panel::Colors::translate(color));
	}

	void Renderer::draw_rounded_rectangle(const Math::Geometry::Rectangle      &rectangle,
										  const NormalizedValue<float>          roundness,
										  const GenericLimitedValue<int, 60, 4> segments,
										  const KShared::Colors::Color         &color) {
		DrawRectangleRounded(Rectangle{.x      = rectangle.position.x,
									   .y      = rectangle.position.y,
									   .width  = static_cast<float>(rectangle.width.value()),
									   .height = static_cast<float>(rectangle.height.value())},
							 roundness.value(),
							 segments.value(),
							 Opsiamethystos::Graphics::Panel::Colors::translate(color));
	}

	void Renderer::draw_rounded_rectangle_lines(const Math::Geometry::Rectangle      &rectangle,
												const NormalizedValue<float>          roundness,
												const GenericLimitedValue<int, 60, 4> segments,
												const Math::Geometry::Thickness      &thickness,
												const KShared::Colors::Color         &color) {
		DrawRectangleRoundedLinesEx(Rectangle{.x      = rectangle.position.x,
											  .y      = rectangle.position.y,
											  .width  = static_cast<float>(rectangle.width.value()),
											  .height = static_cast<float>(rectangle.height.value())},
									roundness.value(),
									segments.value(),
									thickness.value(),
									Graphics::Panel::Colors::translate(color));
	}

	void Renderer::draw_circle(const Math::Geometry::Circle &circle, const KShared::Colors::Color &color) {
		DrawCircle(circle.position.x,
				   circle.position.y,
				   circle.radius.value(),
				   Opsiamethystos::Graphics::Panel::Colors::translate(color));
	}

	void Renderer::draw_ring(const Math::Geometry::Radius    &radius,
							 const Math::Geometry::Position  &position,
							 const Math::Geometry::Thickness &thickness,
							 const KShared::Colors::Color    &color) {
		DrawRing(Vector2{position.x, position.y},
				 (radius - thickness.value()).value(),
				 radius.value(),
				 0.0f,
				 360.0f,
				 36,
				 Opsiamethystos::Graphics::Panel::Colors::translate(color));
	}

	void Renderer::draw_ring(const Math::Geometry::Circle    &circle,
							 const Math::Geometry::Thickness &thickness,
							 const KShared::Colors::Color    &color) {
		draw_ring(circle.radius, circle.position, thickness, color);
	}

	void Renderer::draw_triangle(const Math::Geometry::Triangle &triangle, const KShared::Colors::Color &color) {
		DrawTriangle(Vector2{triangle.a.x, triangle.a.y},
					 Vector2{triangle.b.x, triangle.b.y},
					 Vector2{triangle.c.x, triangle.c.y},
					 Opsiamethystos::Graphics::Panel::Colors::translate(color));
	}

	void Renderer::draw_triangle_lines(const Math::Geometry::Triangle  &triangle,
									   const Math::Geometry::Thickness &thickness,
									   const KShared::Colors::Color    &color) {
		draw_line(triangle.a, triangle.b, thickness, color);
		draw_line(triangle.b, triangle.c, thickness, color);
		draw_line(triangle.c, triangle.a, thickness, color);
	}

	void Renderer::draw_simple_text(const std::string               &string,
									const Math::Geometry::Position  &position,
									const GreaterThanZeroValue<int> &font_size,
									const KShared::Colors::Color    &color) {
		Drivers::Font::draw_text(string, position, font_size.value(), color);
	}

	void Renderer::draw_simple_text(const Graphics::Models::SimpleText &simple_text) {
		draw_simple_text(simple_text.text, simple_text.position, simple_text.font_size, simple_text.color);
	}

	void Renderer::draw_texture(const Graphics::Texture &texture, const Math::Geometry::Position &position) {
		// White here means that the default tint should be preserved.
		DrawTexture(texture.impl->texture, position.x, position.y, WHITE);
	}

	void Renderer::draw_texture(const Graphics::Texture &texture, float x_pos, float y_pos) {
		draw_texture(texture, Math::Geometry::Position{x_pos, y_pos});
	}

	void Renderer::draw_texture(const Graphics::Texture        &texture,
								const Math::Geometry::Position &position,
								const KShared::Colors::Color   &tint) {
		DrawTexture(texture.impl->texture, position.x, position.y, Panel::Colors::translate(tint));
	}

	void Renderer::draw_texture(const Graphics::Texture                 &texture,
								const Math::Geometry::Position          &position,
								GenericLimitedValue<float, 360.0f, 0.1f> rotation,
								GreaterThanZeroValue<float>              scale,
								const KShared::Colors::Color            &tint) {
		DrawTextureEx(texture.impl->texture,
					  Vector2{position.x, position.y},
					  rotation.value(),
					  scale.value(),
					  Panel::Colors::translate(tint));
	}

	void Renderer::draw_texture(const Graphics::Texture                 &texture,
								const Math::Geometry::Position          &position,
								GenericLimitedValue<float, 360.0f, 0.1f> rotation,
								GreaterThanZeroValue<float>              scale) {
		// White here means that the default tint should be preserved.
		draw_texture(texture, position, rotation, scale, KShared::Colors::Presets::White);
	}
} // namespace Opsiamethystos::Graphics