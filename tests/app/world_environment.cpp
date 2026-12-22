#include "app/world_environment.hpp"

#include <chrono>
#include <concepts>
#include <cstddef>
#include <gtest/gtest.h>
#include <vector>

namespace {
	template <typename T>
	concept HasPopNFor = requires(T &env, std::size_t n, std::chrono::milliseconds timeout) {
		{ env.pop_n_for(n, timeout) } -> std::same_as<std::vector<KApp::Event>>;
	};

	template <typename T>
	concept HasTryPop = requires(T &env) { env.try_pop(); };

	template <typename T>
	concept HasTakeWorldReceiver = requires(T &env) { env.take_world_receiver(); };

	template <typename T>
	concept HasTakeEventReceiver = requires(T &env) { env.take_event_receiver(); };

	static_assert(HasPopNFor<KApp::WorldEnvironment>);
	static_assert(!HasTryPop<KApp::WorldEnvironment>);
	static_assert(!HasTakeWorldReceiver<KApp::WorldEnvironment>);
	static_assert(!HasTakeEventReceiver<KApp::WorldEnvironment>);

	TEST(WorldEnvironment, exposes_only_pop_n_for_from_event_receiver) {
		EXPECT_TRUE(HasPopNFor<KApp::WorldEnvironment>);
		EXPECT_FALSE(HasTryPop<KApp::WorldEnvironment>);
		EXPECT_FALSE(HasTakeWorldReceiver<KApp::WorldEnvironment>);
		EXPECT_FALSE(HasTakeEventReceiver<KApp::WorldEnvironment>);
	}
} // namespace
