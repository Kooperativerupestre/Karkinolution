#pragma once
#include <shared/math/stats/compile_values.hpp>
using KShared::Math::LV::CT::LimitedValue;

namespace Opsiamethystos {

	class Degree : public LimitedValue<Degree, float, 360.0f, 0.0f> {
		public:


			Degree(float value)
				: LimitedValue(360.0f) {}
	};
} // namespace Opsiamethystos