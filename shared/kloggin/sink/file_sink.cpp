#include <shared/functional/scope_guard.hpp>
#include <shared/kloggin/sink/file_sink.hpp>
#include <stdexcept>
#include <string_view>

namespace KShared {
	namespace KLoggin {
		namespace Sink {
			void FileSink::close_file() {
				file.close();
			}

			void FileSink::open_file() {
				file.open(path_, std::ios::out | std::ios::app);
				if (!file.is_open()) {
					throw std::runtime_error("Failed to reopen log file: " + path_.string());
				}
			}

			void FileSink::rotate() {
				close_file();

				Functional::ScopeGuard opener([this]() {
					open_file();
				});


				if (max_backup_files_ == 0) {
					FileSystem::remove(path_.string());
					current_file_size = 0;
					return;
				}

				const auto oldest = path_.string() + "." + std::to_string(max_backup_files_);

				FileSystem::remove(oldest);

				for (std::size_t i = max_backup_files_; i > 1; i--) {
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

			bool FileSink::need_rotation() const {
				return current_file_size > 0 && current_file_size > max_bytes_per_file_.value;
			}

			bool FileSink::need_rotation(std::size_t entry_size) const {
				return current_file_size > 0
					&& (current_file_size > max_bytes_per_file_.value
						|| entry_size > max_bytes_per_file_.value - current_file_size);
			}

			void FileSink::write(const std::string_view message) {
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

		} // namespace Sink
	} // namespace KLoggin
} // namespace KShared