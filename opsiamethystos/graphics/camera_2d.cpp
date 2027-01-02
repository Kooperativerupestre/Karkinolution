#include <opsiamethystos/graphics/camera_2d.hpp>
#include <raylib.h>

Opsiamethystos::Graphics::Camera2DMode::Camera2DMode(const Opsiamethystos::Graphics::Camera2D &camera) {
	BeginMode2D(::Camera2D{.offset   = {camera.position().x, camera.position().y},
						   .target   = {camera.focus().x, camera.focus().y},
						   .rotation = camera.rotation().value(),
						   .zoom     = camera.zoom().value()});
}

Opsiamethystos::Graphics::Camera2D::Camera2D(Math::Geometry::Position position,
											 Math::Geometry::Position focus,
											 Zoom                     zoom,
											 Degree                   rotation)
	: position_(std::move(position))
	, focus_(std::move(focus))
	, zoom_(std::move(zoom))
	, rotation_(std::move(rotation)) {}

namespace Opsiamethystos {

	Graphics::Camera2DMode::~Camera2DMode() {
		EndMode2D();
	}
} // namespace Opsiamethystos