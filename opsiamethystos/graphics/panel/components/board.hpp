#pragma once

#include "opsiamethystos/graphics/panel/components/base_component.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/circle.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/line.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/rectangle.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/text.hpp"
#include "opsiamethystos/graphics/texture.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"
#include "shared/core/color.hpp"

#include <memory>
#include <string>
#include <type_traits>
#include <variant>
#include <vector>

namespace Opsiamethystos::Graphics::Panel::Components {

	// Board is a free-positioning drawing surface. It owns primitive draw
	// commands rather than layout components and never exposes the renderer in
	// its public interface.
	class Board : public BaseComponent<ComponentType::BOARD> {
		private:

			struct TrianglePrimitive {
					Math::Geometry::Triangle triangle;
					KShared::Colors::Color   color;
			};

			struct ArrowPrimitive {
					Math::Geometry::Position  begin;
					Math::Geometry::Position  end;
					float                     head_length;
					float                     head_half_width;
					Math::Geometry::Thickness thickness;
					KShared::Colors::Color    color;
			};

			struct TexturePrimitive {
					std::shared_ptr<const Graphics::Texture> texture;
					Math::Geometry::Position                 top_left;
					GreaterThanZeroValue<float>              scale;
			};

			using Primitive = std::variant<ArrowPrimitive,
										   LowLevel::Circle,
										   LowLevel::Line,
										   LowLevel::Rectangle,
										   LowLevel::Text,
										   TexturePrimitive,
										   TrianglePrimitive>;

			Math::Geometry::Rectangle bounds_;
			std::vector<Primitive>    primitives_;

			// The primitive must be fully contained before it enters the command list.
			// A failed insertion leaves the board unchanged.
			bool add(Primitive primitive, const Math::Geometry::Rectangle &primitive_bounds);

		public:

			// Containment includes the boundary, so primitives may touch the edge but
			// may not render any part of their geometry outside this rectangle.
			explicit Board(const Math::Geometry::Rectangle &bounds)
				: bounds_(bounds) {}

			[[nodiscard]] Math::Geometry::Rectangle get_bounds() const noexcept {
				return bounds_;
			}

			bool set_slot(const Math::Geometry::Rectangle &slot) noexcept {
				bounds_ = slot;
				return true;
			}

			// Positions are supplied by the caller; Board does not rearrange them.
			bool draw_circle(const Math::Geometry::Circle &circle, const KShared::Colors::Color &color);
			bool draw_triangle(const Math::Geometry::Triangle &triangle, const KShared::Colors::Color &color);
			bool draw_arrow(Math::Geometry::Position      begin,
							Math::Geometry::Position      end,
							float                         head_length,
							float                         head_half_width,
							Math::Geometry::Thickness     thickness,
							const KShared::Colors::Color &color);
			bool draw_line(Math::Geometry::Position      begin,
						   Math::Geometry::Position      end,
						   Math::Geometry::Thickness     thickness,
						   const KShared::Colors::Color &color);
			bool draw_rectangle(const Math::Geometry::Rectangle &rectangle, const KShared::Colors::Color &color);
			bool draw_text(const Math::Geometry::Rectangle &maximum_bounds,
						   std::string                      text,
						   const KShared::Colors::Color    &color,
						   GreaterThanZeroValue<int>        font_size);
			bool draw_texture(std::shared_ptr<const Graphics::Texture> texture,
							  const Math::Geometry::Position          &center,
							  GreaterThanZeroValue<float>              scale);

			[[nodiscard]] std::size_t size() const noexcept {
				return primitives_.size();
			}

			void clear() noexcept {
				primitives_.clear();
			}

			// Drawing follows insertion order; later primitives appear above earlier ones.
			void draw(const Math::Geometry::Position &origin = {0, 0}) const;
	};
} // namespace Opsiamethystos::Graphics::Panel::Components
