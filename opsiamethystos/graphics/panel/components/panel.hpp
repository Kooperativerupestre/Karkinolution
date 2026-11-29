#pragma once

#include "opsiamethystos/graphics/panel/components/low_level/circle.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/rectangle.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"
#include "shared/core/color.hpp"

namespace Opsiamethystos {
	namespace Graphics {
		namespace Panel {
			namespace Components {

				class Panel {
					private:

						const LowLevel::Rectangle form_;

					public:

						explicit Panel(const LowLevel::Rectangle &form)
							: form_(form) {}

						[[nodiscard]]
						bool can_contain(const LowLevel::Rectangle &component) const {
							return Math::Geometry::can_contain(form_.get_bounds(), component.get_bounds());
						}

						[[nodiscard]]
						bool can_contain(const LowLevel::Circle &component) const {
							return Math::Geometry::can_contain(form_.get_bounds(), component.get_bounds());
						}

						void draw_bounds(Math::Geometry::Thickness thickness) const;
						void fill_background(const KShared::Colors::Color &color) const;
				};
			} // namespace Components
		} // namespace Panel
	} // namespace Graphics
} // namespace Opsiamethystos