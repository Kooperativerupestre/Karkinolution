#pragma once

#include "opsiamethystos/math/geometry/geometry.hpp"

#include <concepts>
#include <functional>
#include <opsiamethystos/degree.hpp>
#include <opsiamethystos/zoom.hpp>

namespace Opsiamethystos {
	namespace Graphics {
		class Camera2D {
			private:

				Math::Geometry::Position position_; // camera position on the screen
				Math::Geometry::Position
					   focus_;    // represents the position of the drawn objects that will be the focus/target
				Zoom   zoom_;     // camera zoom
				Degree rotation_; // camera rotation

			public:

				Camera2D(Math::Geometry::Position position, Math::Geometry::Position focus, Zoom zoom, Degree rotation);

				// camera position on the screen
				Math::Geometry::Position position() const {
					return position_;
				}

				// represents the position of the drawn objects that will be the focus/target
				Math::Geometry::Position focus() const {
					return focus_;
				}

				// camera zoom
				Zoom zoom() const {
					return zoom_;
				}

				// camera rotation
				Degree rotation() const {
					return rotation_;
				}

				Camera2D(const Camera2D &)            = delete;
				Camera2D &operator=(const Camera2D &) = delete;
		};

		// Camera2DMode encapsulates the camera mode through RAII behavior, where initializing the class already
		class Camera2DMode {
			public:

				explicit Camera2DMode(const Camera2D &camera);

				~Camera2DMode();

				Camera2DMode(const Camera2DMode &)            = delete;
				Camera2DMode &operator=(const Camera2DMode &) = delete;
		};

		template <std::invocable... DrawThese>

		void with_camera_2d(const Camera2D &camera, DrawThese &&... draw_functions) {
			Camera2DMode mode(camera);
			(std::invoke(std::forward<DrawThese>(draw_functions)), ...);
			// there is no need to explicitly release the mode because we can rely on RAII,
			// which will automatically destroy it when the function finishes
		}

	} // namespace Graphics
} // namespace Opsiamethystos