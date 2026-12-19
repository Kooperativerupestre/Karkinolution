#pragma once

#include <memory>
#include <string>

namespace Opsiamethystos {


	namespace Graphics {
		class Renderer;

		/*
		The Opsiámethystos Texture will use the PImpl idiom to hide its implementation, following Opsiámethystos' rule
		of avoiding Raylib includes in .hpp files to prevent it from spreading throughout the project. Additionally,
		rendering methods are not part of this class, in order to keep responsibilities separated.

		To allow Renderer to access Texture's internal implementation, there will be a dedicated Impl implementation
		header which MUST NOT BE INCLUDED ANYWHERE ELSE. If possible, create a test to verify that nothing in the app
		(the only component with access to Opsiámethystos) ever includes this header. A quick but useful test. TODO.
		*/

		// Window must be initialized when the texture is created and when it is destroyed.
		class Texture {
			public:

				explicit Texture(const std::string &path, std::string name);
				~Texture();

				Texture(const Texture &)            = delete;
				Texture &operator=(const Texture &) = delete;

				Texture(Texture &&) noexcept;
				Texture &operator=(Texture &&) noexcept;

				[[nodiscard]] const std::string &get_name() const noexcept;
				[[nodiscard]] int                get_width() const noexcept;
				[[nodiscard]] int                get_height() const noexcept;

			private:

				std::string name;
				struct Impl;

				std::unique_ptr<Impl> impl;

				friend class Renderer;
		};
	} // namespace Graphics
} // namespace Opsiamethystos