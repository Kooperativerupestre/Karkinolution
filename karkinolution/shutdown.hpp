#pragma once

#include "karkinolution/logger.hpp"

namespace Karkinolution {
	void shutdown() {
		logger.shutdown();
	}
} // namespace Karkinolution