
#include <karkinolution/organism/entities/creature/creature.hpp>
#include <karkinolution/organism/entities/embryo/embryo.hpp>
#include <karkinolution/organism/reproduction/uterus/physiology.hpp>
#include <karkinolution/organism/values.hpp>
#include <shared/functional/k_random.hpp>
#include <shared/math/stats/compile_values.hpp>

namespace Karkinolution::Organisms::Entities::Reproduction::Uterus::Physiology {

	NormalizedValue<float>
	embryotrophy_energy(std::mt19937_64 &engine, const Uterus &uterus, const Embryo::Embryo &embryo) {
		float dist = embryo.hungry().ratio().value() - 0.85; // max = 0.15 (1 - 0.85)
		return KRandom::RandomGenerators::generate(engine, 0.85 - dist, 1.0)
			/ uterus.get_pregnant_uterus().embryos_count()
			+ dist;
	}

} // namespace Karkinolution::Organisms::Entities::Reproduction::Uterus::Physiology
