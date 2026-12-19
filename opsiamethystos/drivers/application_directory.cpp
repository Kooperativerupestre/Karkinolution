#include <filesystem>
#include <opsiamethystos/drivers/application_directory.hpp>
#include <raylib.h>

namespace Opsiamethystos {
	std::filesystem::path Drivers::application_directory() {
		return std::filesystem::path{GetApplicationDirectory()};
	}
} // namespace Opsiamethystos