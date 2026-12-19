#include "opsiamethystos/error.hpp"

#include <opsiamethystos/graphics/internal/texture_impl.hpp>
#include <opsiamethystos/graphics/texture.hpp>
#include <raylib.h>
#include <string>

namespace Opsiamethystos {


	namespace Graphics {
		Texture::Impl::Impl(const std::string &path)
			: texture(LoadTexture(path.c_str())) {
			if (!IsTextureValid(texture)) {
				throw OpsiamethystosError{"Failed to load texture"};
			}
			SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
		}

		Texture::Texture(const std::string &path, std::string name)
			: impl(std::make_unique<Texture::Impl>(path))
			, name(name) {}

		Texture::Impl::~Impl() {
			UnloadTexture(texture);
		}

		Texture::~Texture() = default;

		Texture::Texture(Texture &&other) noexcept = default;

		Texture &Texture::operator=(Texture &&other) noexcept = default;

		[[nodiscard]] const std::string &Texture::get_name() const noexcept {
			return name;
		}

		[[nodiscard]] int Texture::get_width() const noexcept {
			return impl->texture.width;
		}

		[[nodiscard]] int Texture::get_height() const noexcept {
			return impl->texture.height;
		}

	} // namespace Graphics
} // namespace Opsiamethystos