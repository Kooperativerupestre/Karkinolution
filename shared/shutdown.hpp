#pragma once

#include "shared/logger.hpp"

namespace KShared {
	void shutdown() {
		kshared_logger.shutdown();
	}
} // namespace KShared