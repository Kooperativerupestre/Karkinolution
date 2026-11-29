#pragma once

#include "opsiamethystos/graphics/panel/components/identity.hpp"

namespace Opsiamethystos {
	namespace Graphics {
		namespace Panel {
			namespace Components {
				template <ComponentType T> class BaseComponent {
					private:

						ComponentId id_ = gen_id(T);

					public:

						const ComponentId &get_id() const noexcept {
							return id_;
						}

						const ComponentId &id() const noexcept {
							return get_id();
						}
				};
			} // namespace Components
		} // namespace Panel
	} // namespace Graphics
} // namespace Opsiamethystos