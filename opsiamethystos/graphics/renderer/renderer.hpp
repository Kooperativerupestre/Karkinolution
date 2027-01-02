#pragma once
#include "opsiamethystos/graphics/texture.hpp"
#include "shared/core/color.hpp"
#include "shared/math/stats/compile_values.hpp"

#include <functional>
#include <opsiamethystos/graphics/models/models.hpp>
#include <opsiamethystos/math/geometry/geometry.hpp>
#include <string>

namespace Opsiamethystos::Graphics {
	/*
	Even though all methods are static, Render is not a namespace (not anymore, since it used to be one), because
	Render needs to be a friend of the Texture class so it can access its underlying implementation in order to
	render the texture.
	This would be impossible with a namespace.

*/

	class RotationMeasure : public GenericLimitedValue<float, 360.0f, 0.0f> {
		public:

			using GenericLimitedValue::GenericLimitedValue;
	};

	class Renderer {
		public:

			class Scissor {
				public:

					explicit Scissor(const Math::Geometry::Rectangle &rectangle);
					~Scissor();

					Scissor(const Scissor &)            = delete;
					Scissor &operator=(const Scissor &) = delete;
			};

			// Rectangle geometry uses center positions; rendering converts it to Raylib's top-left origin.
			static void draw_rectangle(const Math::Geometry::Rectangle &rectangle, const KShared::Colors::Color &color);
			static void draw_rectangle_lines(const Math::Geometry::Rectangle &rectangle,
											 const Math::Geometry::Thickness &thickness,
											 const KShared::Colors::Color    &color);

			// [4 ~ 12] is well for segments
			// the minimum is clamped to 4 because is the miminum of raylib
			static void draw_rounded_rectangle(const Math::Geometry::Rectangle      &rectangle,
											   const NormalizedValue<float>          roundness,
											   const GenericLimitedValue<int, 60, 4> segments,
											   const KShared::Colors::Color         &color);
			static void draw_rounded_rectangle_lines(const Math::Geometry::Rectangle      &rectangle,
													 const NormalizedValue<float>          roundness,
													 const GenericLimitedValue<int, 60, 4> segments,
													 const Math::Geometry::Thickness      &thickness,
													 const KShared::Colors::Color         &color);
			static void draw_circle(const Math::Geometry::Circle &circle, const KShared::Colors::Color &color);

			static void draw_ring(const Math::Geometry::Radius    &radius,
								  const Math::Geometry::Position  &position,
								  const Math::Geometry::Thickness &thickness,
								  const KShared::Colors::Color    &color);
			static void draw_ring(const Math::Geometry::Circle    &circle,
								  const Math::Geometry::Thickness &thickness,
								  const KShared::Colors::Color    &color);
			static void draw_line(const Math::Geometry::Position  &begin,
								  const Math::Geometry::Position  &end,
								  const Math::Geometry::Thickness &thickness,
								  const KShared::Colors::Color    &color);
			static void draw_arrow(const Math::Geometry::Position  &begin,
								   const Math::Geometry::Position  &end,
								   float                            head_length,
								   float                            head_half_width,
								   const Math::Geometry::Thickness &thickness,
								   const KShared::Colors::Color    &color);
			static void draw_triangle(const Math::Geometry::Triangle &triangle, const KShared::Colors::Color &color);
			static void draw_triangle_lines(const Math::Geometry::Triangle  &triangle,
											const Math::Geometry::Thickness &thickness,
											const KShared::Colors::Color    &color);
			static void draw_simple_text(const std::string               &string,
										 const Math::Geometry::Position  &position,
										 const GreaterThanZeroValue<int> &font_size,
										 const KShared::Colors::Color    &color);
			static void draw_simple_text(const Graphics::Models::SimpleText &simple_text);
			// Draws the texture while preserving its original tint.
			static void draw_texture(const Graphics::Texture &texture, const Math::Geometry::Position &position);
			// Draws the texture while preserving its original tint.
			static void draw_texture(const Graphics::Texture &texture, float x_pos, float y_pos);

			// Draws the texture with tint
			static void draw_texture(const Graphics::Texture        &texture,
									 const Math::Geometry::Position &position,
									 const KShared::Colors::Color   &tint);

			// Draws the texture with a configurable scale multiplier for its dimensions,
			// rotation (measured in degrees, clockwise), and tint.
			static void draw_texture(const Graphics::Texture        &texture,
									 const Math::Geometry::Position &position,
									 RotationMeasure                 rotation,
									 GreaterThanZeroValue<float>     scale,
									 const KShared::Colors::Color   &tint);

			// Draws the texture with a configurable scale multiplier for its dimensions
			// and rotation (measured in degrees, clockwise, preserving the texture's original tint.
			static void draw_texture(const Graphics::Texture        &texture,
									 const Math::Geometry::Position &position,
									 RotationMeasure                 rotation,
									 GreaterThanZeroValue<float>     scale);
	};

	using Scissor = Renderer::Scissor;

	template <std::invocable... DrawThese>
	void with_scissor(const Math::Geometry::Rectangle &bounds, DrawThese &&... draw_functions) {
		Scissor{bounds};

		(std::invoke(std::forward<DrawThese>(draw_functions)), ...);
	}
} // namespace Opsiamethystos::Graphics
