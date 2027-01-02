#pragma once
#include <shared/math/stats/compile_values.hpp>

using KShared::Math::LV::CT::GreaterThanZeroValue;

namespace Opsiamethystos {


	/*
	A value of 0 is invalid because, in theory, it would simply mean displaying nothing on the screen.
	A value of 1 represents normal zoom, with no magnification.
	A value of 2 represents 2x zoom.

	Historical note: The class's behavior was primarily chosen to match the way Raylib structures this (with the
	addition of a safeguard against non-positive values, since negative zoom values are technically valid in Raylib
	but unnecessary. A value of 0 was also invalidated because it makes no sense for a zoom level).

	Even if Karkinolution eventually switches the Opsiámethystos backend, the class's behavior should remain
	unchanged, since this class will probably be used extensively throughout Opsiámethystos.
	*/

	class Zoom : public GreaterThanZeroValue<float> {
		public:

			using GreaterThanZeroValue::GreaterThanZeroValue;
	};

} // namespace Opsiamethystos