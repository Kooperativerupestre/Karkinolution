#include "opsiamethystos/shutdown.hpp"

#include <gtest/gtest.h>

int main(int argc, char** argv) {
	testing::InitGoogleTest(&argc, argv);

	const int result = RUN_ALL_TESTS();

	Opsiamethystos::shutdown();

	return result;
}