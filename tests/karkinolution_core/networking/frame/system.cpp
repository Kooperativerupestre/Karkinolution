#include "karkinolution/networking/frame/system/message_interpreters/system.hpp"

#include "karkinolution/networking/frame/base/contract.hpp"
#include "karkinolution/networking/frame/system/interpreter.hpp"
#include "karkinolution/networking/frame/system/motor.hpp"
#include "karkinolution/networking/frame/system/parser/internal.hpp"
#include "karkinolution/networking/frame/system/parser/parser.hpp"

#include <gtest/gtest.h>

namespace {
	using namespace Karkinolution::Networking::Frames::System;

	constexpr Karkinolution::Networking::Frames::Base::RequestId request_id = 42;
} // namespace

TEST(SystemFrames, RawSystemCallRoundTripsItsTypeSubtypeIdAndPayload) {
	const auto payload = MessageInterpreters::Request::SRI::make_config(123);
	const auto raw     = Motor::make_raw_system_call(SystemCallSubTypes::CONFIG, request_id, payload);

	ASSERT_EQ(Parser::has_frame(raw), Parser::Internal::FrameExistence::YES);
	const auto parsed = Parser::parse_system_call_frame(raw);

	EXPECT_EQ(parsed.get_id(), request_id);
	EXPECT_EQ(parsed.get_sub_type(), SystemCallSubTypes::CONFIG);
	EXPECT_EQ(MessageInterpreters::Request::DSI::get_config(parsed.get_payload()), 123);
}

TEST(SystemFrames, ConfigRequestRoundTripsAnEmptyWorldId) {
	const auto payload = MessageInterpreters::Request::SRI::make_config(std::nullopt);
	const auto raw     = Motor::make_raw_system_call(SystemCallSubTypes::CONFIG, request_id, payload);

	ASSERT_EQ(Parser::has_frame(raw), Parser::Internal::FrameExistence::YES);
	const auto parsed = Parser::parse_system_call_frame(raw);
	EXPECT_FALSE(MessageInterpreters::Request::DSI::get_config(parsed.get_payload()).has_value());
}

TEST(SystemFrames, HandshakeSystemCallRoundTripsClientIdPayload) {
	const auto raw = Motor::make_raw_system_call(SystemCallSubTypes::HANDSHAKE,
												 request_id,
												 MessageInterpreters::Request::SRI::make_handshake(17));

	ASSERT_EQ(Parser::has_frame(raw), Parser::Internal::FrameExistence::YES);
	const auto parsed = Parser::parse_system_call_frame(raw);

	EXPECT_EQ(parsed.get_id(), request_id);
	EXPECT_EQ(parsed.get_sub_type(), SystemCallSubTypes::HANDSHAKE);
	EXPECT_EQ(MessageInterpreters::Request::DSI::get_handshake(parsed.get_payload()), 17);
}

TEST(SystemFrames, RawSystemOutputRoundTripsItsTypeSubtypeCallIdAndPayload) {
	const auto payload = MessageInterpreters::Response::SRI::make_config_output({.could_connect = true});
	const auto raw     = Motor::make_raw_system_output(SystemOutputSubTypes::ConfigOutput, request_id, payload);

	ASSERT_EQ(Parser::has_frame(raw), Parser::Internal::FrameExistence::YES);
	const auto parsed = Parser::parse_system_output_frame(raw);

	EXPECT_EQ(parsed.get_call_id(), request_id);
	EXPECT_EQ(parsed.get_sub_type(), SystemOutputSubTypes::ConfigOutput);
	EXPECT_TRUE(Interpreter::DSI::get_config_output(parsed.get_payload()).could_connect);
}

TEST(SystemFrames, CreateWorldPreservesItsAutoConnectHeaderAndPresetPayload) {
	const Karkinolution::World::WorldPreset preset{
		.seed    = 42,
		.size    = {.width = KShared::Math::Units::Width{100.0}, .height = KShared::Math::Units::Height{200.0}},
		.epsilon = 5.0f};
	const auto payload = MessageInterpreters::Request::SRI::make_create_world(preset);
	const auto raw     = Motor::make_raw_system_call(SystemCallSubTypes::CREATE_WORLD,
                                                 request_id,
                                                 payload,
                                                 Models::Request::CreateWorldExtra{.auto_connect = true});

	ASSERT_EQ(Parser::has_frame(raw), Parser::Internal::FrameExistence::YES);
	const auto parsed = Parser::parse_system_call_frame(raw);
	ASSERT_TRUE(std::holds_alternative<Models::Request::CreateWorldExtra>(parsed.get_extra()));
	EXPECT_TRUE(std::get<Models::Request::CreateWorldExtra>(parsed.get_extra()).auto_connect);
	EXPECT_EQ(MessageInterpreters::Request::DSI::get_create_world(parsed.get_payload()).seed, preset.seed);
	EXPECT_DOUBLE_EQ(MessageInterpreters::Request::DSI::get_create_world(parsed.get_payload()).size.width.value,
					 preset.size.width.value);
}

TEST(SystemFrames, CreateWorldPreservesAnAbsentPresetSeed) {
	const Karkinolution::World::WorldPreset preset{
		.size    = {.width = KShared::Math::Units::Width{100.0}, .height = KShared::Math::Units::Height{200.0}},
		.epsilon = 5.0f};
	const auto encoded = Interpreter::WorldPreset::SRI::serialize(preset);
	const auto decoded =
		Interpreter::WorldPreset::DSI::deserialize(std::vector<std::byte>{encoded.begin(), encoded.end()});

	EXPECT_FALSE(decoded.seed.has_value());
}

TEST(SystemFrames, WorldCreatedOutputRoundTripsWorldIdWhenCreationSucceeds) {
	const Karkinolution::World::WorldId world_id = 42;
	const auto payload = MessageInterpreters::Response::SRI::make_world_created({.world_id = world_id});
	const auto raw     = Motor::make_raw_system_output(SystemOutputSubTypes::WorldCreated, request_id, payload);

	ASSERT_EQ(Parser::has_frame(raw), Parser::Internal::FrameExistence::YES);
	const auto parsed = Parser::parse_system_output_frame(raw);
	EXPECT_EQ(parsed.get_sub_type(), SystemOutputSubTypes::WorldCreated);
	EXPECT_EQ(MessageInterpreters::DSI::get_world_created(parsed.get_payload()).world_id, world_id);
}

TEST(SystemFrames, WorldCreatedOutputRoundTripsNoIdWhenCreationFails) {
	const auto payload = MessageInterpreters::Response::SRI::make_world_created({.world_id = std::nullopt});
	const auto raw     = Motor::make_raw_system_output(SystemOutputSubTypes::WorldCreated, request_id, payload);

	ASSERT_EQ(Parser::has_frame(raw), Parser::Internal::FrameExistence::YES);
	const auto parsed = Parser::parse_system_output_frame(raw);
	EXPECT_EQ(parsed.get_sub_type(), SystemOutputSubTypes::WorldCreated);
	EXPECT_FALSE(MessageInterpreters::DSI::get_world_created(parsed.get_payload()).world_id.has_value());
}
