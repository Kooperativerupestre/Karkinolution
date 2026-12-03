#pragma once
#include "karkinolution/networking/frame/base/contract.hpp"
#include "karkinolution/networking/frame/base/parser.hpp"
#include "karkinolution/networking/frame/system/contract.hpp"
#include "karkinolution/networking/frame/world/contract.hpp"
#include "shared/binary/byte_range.hpp"
#include "shared/core/error.hpp"

#include <cstddef>
#include <cstdint>
#include <karkinolution/networking/frame/system/parser/parser.hpp>
#include <karkinolution/networking/frame/world/parser/parser.hpp>
#include <karkinolution/networking/scope/layout.hpp>
#include <optional>
#include <shared/functional/unreachable_or_throw.hpp>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace Karkinolution {
	namespace Networking {
		namespace Frames {
			using Base::FrameExistence;

			class Analyzer {
				public:

					template <Scope::Scope scope, KShared::Binary::ByteRange T>
					FrameExistence static has_frame(const T &bytes) {
						if (scope == Scope::Scope::WORLD) {
							return Frames::World::Parser::has_frame(bytes);
						} else if (scope == Scope::Scope::SERVER) {
							return Frames::System::Parser::has_frame(bytes);
						}
						KShared::Functional::unreachable_or_throw();
					}

					template <Scope::Scope scope, KShared::Binary::ByteRange T>
					static std::uint32_t get_size_of_frame(const T &declared_size) {
						if (scope == Scope::Scope::SERVER) {
							return Frames::System::Parser::get_frame_size(declared_size);
						} else if (scope == Scope::Scope::WORLD) {
							return Frames::World::Parser::get_frame_size(declared_size);
						}
						KShared::Functional::unreachable_or_throw();
					}

					template <Scope::Scope scope, KShared::Binary::ByteRange T>
					static std::optional<std::size_t> get_end_of_frame(const T &bytes) {
						const auto has_frame_output = has_frame<scope>(bytes);

						if (has_frame_output != FrameExistence::YES) {
							return std::nullopt;
						}
						return get_size_of_frame<scope>(bytes);
					}

					template <Scope::Scope scope>
					static bool has_declared_size(std::size_t buffer_size, std::size_t new_bytes_size) {
						if (scope == Scope::Scope::SERVER) {
							return buffer_size + new_bytes_size >= Frames::System::Layout::DeclaredSize::END;
						} else if (scope == Scope::Scope::WORLD) {
							return buffer_size + new_bytes_size >= Frames::World::Layout::DeclaredSize::END;
						}
						KShared::Functional::unreachable_or_throw();
					}

					template <Scope::Scope scope> static bool has_declared_size(std::size_t buffer_size) {
						if (scope == Scope::Scope::SERVER) {
							return buffer_size >= Frames::System::Layout::DeclaredSize::END;
						} else if (scope == Scope::Scope::WORLD) {
							return buffer_size >= Frames::World::Layout::DeclaredSize::END;
						}
						KShared::Functional::unreachable_or_throw();
					}

					template <Scope::Scope scope, KShared::Binary::ByteRange T>
					static std::optional<std::vector<std::byte>> get_frame(const T &bytes) {
						if (has_frame<scope>(bytes) != FrameExistence::YES) {
							return std::nullopt;
						}
						if constexpr (scope == Scope::Scope::WORLD) {
							return Frames::World::Parser::get_frame(bytes);
						} else if (scope == Scope::Scope::SERVER) {
							return Frames::System::Parser::get_frame(bytes);
						}
						KShared::Functional::unreachable_or_throw();
					}

					template <KShared::Binary::ByteRange T>
					void static must_have_type(const T &bytes, Frames::System::Type type, const std::string &message) {
						const auto real_type = Frames::Base::Parser::get_type<Frames::System::Type>(bytes);

						if (std::get<Frames::System::Type>(real_type) != type) {
							throw KShared::Errors::SimulationError(message);
						}
					}

					template <KShared::Binary::ByteRange T>
					void static must_have_type(const T &bytes, Frames::World::Type type, const std::string &message) {
						const auto real_type = Frames::Base::Parser::get_type<Frames::World::Type>(bytes);

						if (std::get<Frames::World::Type>(real_type) != type) {
							throw KShared::Errors::SimulationError(message);
						}
					}
			};
		} // namespace Frames
	} // namespace Networking
} // namespace Karkinolution