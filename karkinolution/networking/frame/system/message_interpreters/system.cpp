#include "karkinolution/networking/frame/system/message_interpreters/system.hpp"

#include "shared/binary/byte_utils.hpp"
#include "shared/binary/deserializer.hpp"
#include "shared/binary/serializer.hpp"

namespace Karkinolution::Networking::Frames::System::MessageInterpreters {
	namespace Request {
		std::array<std::byte, SRI::Layout::Handshake::TOTAL_SIZE>
		SRI::make_handshake(KShared::Core::Id::BaseIdType client_id) {
			std::array<std::byte, SRI::Layout::Handshake::TOTAL_SIZE> bytes{};
			KShared::Binary::Utils::append_bytes(bytes,
												 KShared::Binary::Serializer::serialize(client_id),
												 SRI::Layout::Handshake::ClientId::OFFSET);
			return bytes;
		}

		std::array<std::byte, SRI::Layout::Config::TOTAL_SIZE>
		SRI::make_config(std::optional<Karkinolution::World::WorldId> world_id) {
			std::array<std::byte, SRI::Layout::Config::TOTAL_SIZE> bytes{};
			KShared::Binary::Utils::append_bytes(bytes,
												 KShared::Binary::Serializer::serialize(world_id.has_value()),
												 SRI::Layout::Config::HasWorldId::OFFSET);
			KShared::Binary::Utils::append_bytes(
				bytes,
				KShared::Binary::Serializer::serialize(world_id.value_or(Karkinolution::World::WorldId{})),
				SRI::Layout::Config::WorldId::OFFSET);
			return bytes;
		}

		Interpreter::WorldPreset::SRI::Bytes SRI::make_create_world(const Karkinolution::World::WorldPreset &preset) {
			return Interpreter::WorldPreset::SRI::serialize(preset);
		}

		std::optional<Karkinolution::World::WorldId> DSI::get_config(const std::vector<std::byte> &bytes,
																	 std::size_t                   offset) {
			const bool has_world_id =
				KShared::Binary::Deserializer::read_bool(bytes, offset + SRI::Layout::Config::HasWorldId::OFFSET);
			const auto world_id = KShared::Binary::Deserializer::deserialize<Karkinolution::World::WorldId>(
				bytes,
				offset + SRI::Layout::Config::WorldId::OFFSET);
			if (!has_world_id) {
				return std::nullopt;
			}
			return world_id;
		}

		Karkinolution::World::WorldPreset DSI::get_create_world(const std::vector<std::byte> &bytes,
																std::size_t                   offset) {
			return Interpreter::WorldPreset::DSI::deserialize(bytes, offset);
		}

		KShared::Core::Id::BaseIdType DSI::get_handshake(const std::vector<std::byte> &bytes, std::size_t offset) {
			return KShared::Binary::Deserializer::deserialize<KShared::Core::Id::BaseIdType>(
				bytes,
				offset + SRI::Layout::Handshake::ClientId::OFFSET);
		}
	} // namespace Request

	namespace DSI {
		Models::WorldCreatedOutput get_world_created(const std::vector<std::byte> &bytes, std::size_t offset) {
			const bool has_world_id =
				KShared::Binary::Deserializer::read_bool(bytes, offset + Layout::WorldCreated::HasWorldId::OFFSET);
			const auto world_id = KShared::Binary::Deserializer::deserialize<Karkinolution::World::WorldId>(
				bytes,
				offset + Layout::WorldCreated::WorldId::OFFSET);
			if (!has_world_id) {
				return {.world_id = std::nullopt};
			}
			return {.world_id = world_id};
		}
	} // namespace DSI

	namespace Response::SRI {
		std::array<std::byte, Layout::ResponseHandshake::TOTAL_SIZE> make_handshake(ConnectionId connection_id) {
			std::array<std::byte, Layout::ResponseHandshake::TOTAL_SIZE> bytes{};
			KShared::Binary::Utils::append_bytes(bytes, KShared::Binary::Serializer::serialize(connection_id), 0);
			return bytes;
		}

		std::array<std::byte,
				   ::Karkinolution::Networking::Frames::System::Interpreter::SRI::Layout::ConfigOutput::TotalSize>
		make_config_output(const ConfigOutput &output) {
			return Interpreter::SRI::serialize(output);
		}

		std::array<std::byte, Layout::WorldCreated::TOTAL_SIZE>
		make_world_created(const Models::WorldCreatedOutput &output) {
			std::array<std::byte, Layout::WorldCreated::TOTAL_SIZE> bytes{};
			KShared::Binary::Utils::append_bytes(bytes,
												 KShared::Binary::Serializer::serialize(output.world_id.has_value()),
												 Layout::WorldCreated::HasWorldId::OFFSET);
			KShared::Binary::Utils::append_bytes(
				bytes,
				KShared::Binary::Serializer::serialize(output.world_id.value_or(Karkinolution::World::WorldId{})),
				Layout::WorldCreated::WorldId::OFFSET);
			return bytes;
		}
	} // namespace Response::SRI

	namespace Response::DSI {
		ConnectionId get_handshake(const std::vector<std::byte> &bytes, std::size_t offset) {
			return KShared::Binary::Deserializer::deserialize<ConnectionId>(bytes, offset);
		}
	} // namespace Response::DSI
} // namespace Karkinolution::Networking::Frames::System::MessageInterpreters
