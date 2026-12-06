#pragma once
#include <shared/math/units.hpp>

namespace Karkinolution {
	namespace World {

		struct WorldPreset {
				int                        seed;
				KShared::Math::Units::Size size;
				float                      epsilon;
		};
	} // namespace World
} // namespace Karkinolution