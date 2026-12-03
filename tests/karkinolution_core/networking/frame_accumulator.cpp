#include "karkinolution/networking/frame/frame_accumulator.hpp"

#include "karkinolution/networking/frame/world/core_aliases.hpp"
#include "karkinolution/networking/frame/world/models.hpp"
#include "karkinolution/networking/scope/layout.hpp"

#include <gtest/gtest.h>
#include <karkinolution/networking/frame/world/motor.hpp>
#include <vector>

using namespace Karkinolution;

std::vector<std::byte> make_random_raw_request() {
	return Karkinolution::Networking::Frames::World::Motor::make_request_raw_bytes(
		Karkinolution::Networking::Frames::World::RequestSubTypes::CREATE,
		3,
		Karkinolution::Networking::Frames::World::Resource::CORPSE,
		std::vector<std::byte>{static_cast<std::byte>(0x01)},
		Karkinolution::Networking::Frames::World::Models::Request::CreateExtra{});
}

TEST(FrameAccumulator, FindsFrameEndWithCompleteOrAdditionalBytes) {

	{
		const std::vector<std::byte> incomplete_declared_size{std::byte{0x1}};

		EXPECT_ANY_THROW(Networking::Frames::Analyzer::get_size_of_frame<Networking::Scope::Scope::SERVER>(
			incomplete_declared_size));
		EXPECT_ANY_THROW(
			Networking::Frames::Analyzer::get_size_of_frame<Networking::Scope::Scope::WORLD>(incomplete_declared_size));

		// Tests whether a frame with an incomplete declared size throws an error when we try to retrieve its bytes.
	}

	{
		const auto raw_request = make_random_raw_request();
		const auto end_of_frame =
			Networking::Frames::Analyzer::get_end_of_frame<Networking::Scope::Scope::WORLD>(raw_request);
		ASSERT_TRUE(end_of_frame);
		EXPECT_EQ(raw_request.size(), end_of_frame.value());
	}

	{
		// Tests whether the end of an already complete frame in the buffer remains restricted to its actual end,
		// even when new bytes are added.

		Networking::Frames::FrameAccumulator<Networking::Scope::Scope::WORLD> buffer;
		std::vector<std::byte>                                                new_bytes;

		new_bytes.push_back(static_cast<std::byte>(0x02));
		new_bytes.push_back(static_cast<std::byte>(0x03));
		new_bytes.push_back(static_cast<std::byte>(0x04));

		const auto raw_frame = make_random_raw_request();


		ASSERT_TRUE(buffer.add(raw_frame));
		const auto expected_end_of_buffer = buffer.size();
		ASSERT_TRUE(buffer.add(std::byte{0x03}));
		// Add garbage to the buffer, ensuring that the result is based on the actual frame position rather than simply
		// the end of the buffer.

		const auto end_of_frame = buffer.get_end_of_frame(new_bytes);

		ASSERT_TRUE(end_of_frame);
		ASSERT_EQ(end_of_frame.value().place, Networking::Frames::PlacesOfEndOfFrame::BUFFER);
		ASSERT_EQ(end_of_frame->index, expected_end_of_buffer);
	}
}