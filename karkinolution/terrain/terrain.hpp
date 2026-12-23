#pragma once
#include "karkinolution/terrain/rtree/service.hpp"
#include "shared/math/units.hpp"

#include <karkinolution/terrain/rtree/rtree.hpp>
#include <karkinolution/terrain/soil/soil.hpp>

namespace Karkinolution {
	namespace Terrain {
		class Territory : public Trees::RSTService<Soil::SoilPieceId, Soil::SoilPiece> {
			public:

				using RSTService<Soil::SoilPieceId, Soil::SoilPiece>::RSTService;

				bool can_contain(const KShared::Math::Units::Size &s) const {
					return size().can_contain(s);
				}
		};

	} // namespace Terrain
} // namespace Karkinolution
