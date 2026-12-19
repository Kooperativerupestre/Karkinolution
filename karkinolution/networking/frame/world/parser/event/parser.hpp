#pragma once
#include "karkinolution/networking/frame/world/layout.hpp"

#include <cstdint>
#include <karkinolution/networking/frame/world/parser/internal.hpp>
#include <vector>

namespace Karkinolution::Networking::Frames::World::Parser {
	namespace Event {

		constexpr std::uint32_t calculate_declared_size(std::uint32_t payload_size) {
			return Internal::calculate_declared_size(payload_size, Layout::Event::GenericPayload::OFFSET);
		}

		constexpr std::uint32_t calculate_payload_size(std::uint32_t declared_size) {
			return Internal::calculate_payload_size(declared_size, Layout::Event::GenericPayload::OFFSET);
		}

		template <KShared::Binary::ByteRange T> constexpr std::uint32_t calculate_payload_size(const T &bytes) {
			return Internal::calculate_payload_size(bytes, Layout::Event::GenericPayload::OFFSET);
		}

		template <KShared::Binary::ByteRange T> std::vector<std::byte> get_payload(const T &bytes) {
			std::vector<std::byte> payload;

			payload.insert(payload.end(),
						   bytes.begin() + Layout::Event::GenericPayload::OFFSET,
						   bytes.begin() + Layout::Event::GenericPayload::OFFSET
							   + Internal::calculate_payload_size(bytes, Layout::Event::GenericPayload::OFFSET));
			return payload;
		}

		template <KShared::Binary::ByteRange T> Internal::FrameExistence has_frame(const T &bytes) {
			return Internal::has_frame(bytes, Layout::Event::FIXED_HEADER_SIZE);
		}

	} // namespace Event
} // namespace Karkinolution::Networking::Frames::World::Parser
