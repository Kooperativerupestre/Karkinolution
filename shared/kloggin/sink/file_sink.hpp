#pragma once

#include "shared/functional/scope_guard.hpp"

#include <filesystem>
#include <fstream>
#include <shared/filesystem/methods.hpp>
#include <shared/kloggin/sink/sink_interface.hpp>
#include <stdexcept>
#include <string>
#include <string_view>

namespace KShared {
	namespace KLoggin {
		namespace Sink {

			struct Mb {
					int value;
			};

			template <Mb          max_bytes_per_file           = Mb{5},
					  std::size_t max_backup_files             = 3,
					  bool        clear_existing_file_on_start = false>
			class FileSink {
				private:

					std::ofstream         file;
					std::filesystem::path path_;

					std::size_t current_file_size = 0;

					void close_file() {
						file.close();
					}

					void open_file() {
						file.open(path_, std::ios::out | std::ios::app);
						if (!file.is_open()) {
							throw std::runtime_error("Failed to reopen log file: " + path_.string());
						}
					}

					void rotate() {
						close_file();

						Functional::ScopeGuard opener([this]() {
							open_file();
						});


						if (max_backup_files == 0) {
							FileSystem::remove(path_.string());
							current_file_size = 0;
							return;
						}

						const auto oldest = path_.string() + "." + std::to_string(max_backup_files);

						FileSystem::remove(oldest);

						for (std::size_t i = max_backup_files; i > 1; i--) {
							const auto source = path_.string() + "." + std::to_string(i - 1);


							const auto destination = path_.string() + "." + std::to_string(i);

							if (FileSystem::exists(source)) {
								std::filesystem::rename(source, destination);
							}
						}
						if (FileSystem::exists(path_.string())) {
							std::filesystem::rename(path_, path_.string() + ".1");
						}


						current_file_size = 0;
					}

					bool need_rotation() const {

						return current_file_size > 0 && current_file_size > max_bytes_per_file.value;
					}

					bool need_rotation(std::size_t entry_size) {
						return current_file_size > 0
							&& (current_file_size > max_bytes_per_file.value
								|| entry_size > max_bytes_per_file.value - current_file_size);
					}


				public:

					explicit FileSink(const std::filesystem::path &path)
						: file(path, std::ios::out | (clear_existing_file_on_start ? std::ios::trunc : std::ios::app))
						, path_(path) {

						if constexpr (!clear_existing_file_on_start) {
							if (FileSystem::exists(path.string())) {
								current_file_size = std::filesystem::file_size(path);
							}
						}

						if (!file.is_open()) {
							throw std::runtime_error("Failed to open log file: " + path.string());
						}
					}

					void write(const std::string_view message) {
						const std::size_t entry_size = message.size() + 1;
						if (need_rotation(entry_size)) {
							rotate();
						}

						file << message << "\n";
						file.flush();

						if (!file.good()) {
							throw std::runtime_error("Failed to write on log file: " + path_.string());
						}
						current_file_size += entry_size;
					}
			};
		} // namespace Sink
	} // namespace KLoggin
} // namespace KShared
