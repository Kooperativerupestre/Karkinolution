#pragma once

#include <string_view>

namespace KShared {
	namespace FileSystem {
		bool exists(std::string_view path);
		bool remove(std::string_view path);
	} // namespace FileSystem
} // namespace KShared