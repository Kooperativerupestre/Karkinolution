#include "opsiamethystos/graphics/renderer/renderer.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"

#include <cmath>
#include <opsiamethystos/graphics/panel/components/low_level/line.hpp>

namespace Opsiamethystos::Graphics::Panel::Components {

	LowLevel::Line::Line(Opsiamethystos::Math::Geometry::Position  begin,
						 Opsiamethystos::Math::Geometry::Position  end,
						 Opsiamethystos::Math::Geometry::Thickness thickness,
						 const KShared::Colors::Color             &color)
		: begin_(begin)
		, end_(end)
		, thickness_(thickness)
		, color(color) {}

	Opsiamethystos::Math::Geometry::Rectangle LowLevel::Line::get_bounds() const {
		const float half_thickness = static_cast<float>(thickness_.value()) / 2.0f;
		const float delta_x        = std::abs(end_.x - begin_.x);
		const float delta_y        = std::abs(end_.y - begin_.y);

		return {{(begin_.x + end_.x) / 2.0f, (begin_.y + end_.y) / 2.0f},
				Opsiamethystos::Math::Geometry::Width{delta_x + 2.0f * half_thickness},
				Opsiamethystos::Math::Geometry::Height{delta_y + 2.0f * half_thickness}};
	}

	void LowLevel::Line::draw() const {
		draw({0, 0});
	}

	void LowLevel::Line::draw(const Math::Geometry::Position &origin) const {

		Renderer::draw_line(Math::Geometry::Position{begin_.x + origin.x, begin_.y + origin.y},
							Math::Geometry::Position{end_.x + origin.x, end_.y + origin.y},
							thickness_,
							color);
	}

} // namespace Opsiamethystos::Graphics::Panel::Components
