#pragma once
#include <optional>
#include <shared/math/units.hpp>

namespace Karkinolution {
	namespace World {

		struct WorldPreset {
				std::optional<int>         seed;
				KShared::Math::Units::Size size;
				float                      epsilon;
		};
	} // namespace World
} // namespace Karkinolution
