#pragma once
#include "opsiamethystos/graphics/texture.hpp"

#include <raylib.h>
#include <string>

// This is the internal implementation of Texture. Do not include it anywhere except in renderer.cpp
namespace Opsiamethystos {
	namespace Graphics {
		struct Texture::Impl {
				Texture2D texture{};

				explicit Impl(const std::string &path);
				~Impl();
		};
	} // namespace Graphics
} // namespace Opsiamethystos