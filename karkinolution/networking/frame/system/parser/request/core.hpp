#pragma once
#include "karkinolution/networking/frame/base/contract.hpp"
#include "karkinolution/networking/frame/system/layout.hpp"
#include "shared/binary/byte_range.hpp"
#include "shared/binary/deserializer.hpp"

#include <karkinolution/networking/frame/system/contract.hpp>
#include <karkinolution/networking/frame/system/parser/internal.hpp>

namespace Karkinolution {
	namespace Networking {
		namespace Frames::System {
			namespace Parser {
				namespace Request {
					template <KShared::Binary::ByteRange T> Base::RequestId get_id(const T &bytes) {
						return KShared::Binary::Deserializer::deserialize<Base::RequestId>(bytes,
																						   Layout::Request::Id::OFFSET);
					}

					template <KShared::Binary::ByteRange T> std::vector<std::byte> generic_get_payload(const T &bytes) {
						std::vector<std::byte> payload;

						payload.insert(
							payload.end(),
							bytes.begin() + Layout::Request::ST::GetAllWorldIds::Payload::OFFSET,
							bytes.begin() + Layout::Request::ST::GetAllWorldIds::Payload::OFFSET
								+ Internal::calculate_payload_size(bytes, Layout::Request::FIXED_HEADER_SIZE));

						return payload;
					}

					constexpr std::uint32_t generic_calculate_declared_size(std::uint32_t payload_size) {
						return Internal::calculate_declared_size(payload_size, Layout::Request::FIXED_HEADER_SIZE);
					}

					constexpr std::uint32_t generic_calculate_payload_size(std::uint32_t declared_size) {
						return Internal::calculate_payload_size(declared_size, Layout::Request::FIXED_HEADER_SIZE);
					}

					template <KShared::Binary::ByteRange T>
					constexpr std::uint32_t generic_calculate_payload_size(const T &bytes) {
						return Internal::calculate_payload_size(bytes, Layout::Request::FIXED_HEADER_SIZE);
					}

					template <KShared::Binary::ByteRange T> Internal::FrameExistence generic_has_frame(const T &bytes) {
						return Internal::has_frame(bytes, Layout::Request::FIXED_HEADER_SIZE);
					}

				} // namespace Request
			} // namespace Parser
		} // namespace Frames::System
	} // namespace Networking
} // namespace Karkinolution