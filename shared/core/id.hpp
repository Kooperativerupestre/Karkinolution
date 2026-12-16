#pragma once
#include <cstdint>
#include <random>
#include <shared/functional/k_random.hpp>

namespace KShared {
	namespace Core {
		namespace Id {
			// However, all IDs are restricted to 1 < id < max(type), as this provides clearer semantics for
			// identifiers (avoiding negative IDs and starting from 0). Logically, using uint64_t would make more
			// sense, though.
			//
			// The BaseIdType identifier was originally a uint64_t. However, when the project still used Godot, it
			// was discovered that Godot did not properly handle uint64_t, requiring the type to be changed to
			// int64_t. Godot has since been removed from the project, but since int64_t had already become
			// standardized across documentation and files, the type was not reverted to its original form.
			using BaseIdType = int64_t;

			// respects the invariant: 1 < id < max(type)

			inline BaseIdType gen_id() {
				std::uniform_int_distribution<BaseIdType> dist(1, std::numeric_limits<BaseIdType>::max());
				return dist(KShared::Functional::KRandom::kglobal_engine.engine());
			}

			template <std::uniform_random_bit_generator Engine> inline BaseIdType gen_id(Engine &engine) {
				std::uniform_int_distribution<BaseIdType> dist(1, std::numeric_limits<BaseIdType>::max());
				return dist(engine);
			}
		} // namespace Id
	} // namespace Core
} // namespace KShared
