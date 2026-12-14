#include <cstddef>
#include <shared/logger.hpp>

int main() {
	for (std::size_t i = 0; i < 1000; i++) {
		KShared::kshared_logger.log<KShared::LogLevel::Debug>("Whatever");
	}
	return 0;
}