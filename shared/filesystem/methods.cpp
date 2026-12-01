#include <filesystem>
#include <shared/filesystem/methods.hpp>

namespace KShared {
	bool FileSystem::exists(std::string_view path) {
		return std::filesystem::exists(path);
	}

	bool FileSystem::remove(std::string_view path) {
		return std::filesystem::remove(path);
	}


} // namespace KShared