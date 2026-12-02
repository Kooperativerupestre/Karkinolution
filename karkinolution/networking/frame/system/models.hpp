#pragma once

#include "karkinolution/networking/frame/system/contract.hpp"
#include "karkinolution/networking/frame/system/core_aliases.hpp"
#include "shared/functional/unreachable_or_throw.hpp"

#include <stdexcept>
#include <utility>
#include <variant>

namespace Karkinolution {
	namespace Networking {
		namespace Frames::System {
			namespace Models {
				namespace SystemCall {
					// The extra is kept separate from the payload because it changes the fixed frame header.
					struct CreateWorldExtra {
							bool auto_connect;
					};

					using SystemCallExtra = std::variant<CreateWorldExtra, std::monostate>;

					inline void validate_sub_type_and_extra(SystemCallSubTypes sub_type, const SystemCallExtra &extra) {
						if (sub_type == SystemCallSubTypes::CREATE_WORLD
							&& !std::holds_alternative<CreateWorldExtra>(extra)) {
							throw std::invalid_argument("Create world system calls require CreateWorldExtra");
						}
						if (sub_type != SystemCallSubTypes::CREATE_WORLD
							&& !std::holds_alternative<std::monostate>(extra)) {
							throw std::invalid_argument("Only create world system calls may have an extra");
						}
					}

					class Request {
						private:

							DeclaredSize                   declared_size;
							std::vector<std::byte>         payload;
							Frames::System::SystemCall::Id id;
							SystemCallSubTypes             sub_type;
							SystemCallExtra                extra;

						public:

							DeclaredSize get_declared_size() const {
								return declared_size;
							}

							const std::vector<std::byte> &get_payload() const {
								return payload;
							}

							Frames::System::SystemCall::Id get_id() const {
								return id;
							}

							SystemCallSubTypes get_sub_type() const {
								return sub_type;
							}

							const SystemCallExtra &get_extra() const {
								return extra;
							}

							Request(DeclaredSize                   declared_size,
									const std::vector<std::byte>   payload,
									Frames::System::SystemCall::Id id,
									SystemCallSubTypes             sub_type,
									SystemCallExtra                extra = std::monostate{})
								: declared_size(declared_size)
								, payload(payload)
								, id(id)
								, sub_type(sub_type)
								, extra(std::move(extra)) {
								validate_sub_type_and_extra(sub_type, this->extra);
							}
					};
				} // namespace SystemCall

				namespace SystemOutput {
					class Response {
						private:

							DeclaredSize                   declared_size;
							Frames::System::SystemCall::Id call_id;
							std::vector<std::byte>         payload;
							SystemOutputSubTypes           sub_type;

						public:


							Response(DeclaredSize                   declared_size,
									 Frames::System::SystemCall::Id call_id,
									 const std::vector<std::byte>  &payload,
									 SystemOutputSubTypes           sub_type)
								: declared_size(declared_size)
								, call_id(call_id)
								, payload(payload)
								, sub_type(sub_type) {}

							DeclaredSize get_declared_size() const {
								return declared_size;
							}

							const std::vector<std::byte> &get_payload() const {
								return payload;
							}

							Frames::System::SystemCall::Id get_call_id() const {
								return call_id;
							}

							SystemOutputSubTypes get_sub_type() const {
								return sub_type;
							}
					};

				} // namespace SystemOutput

				using FramesVariant = std::variant<SystemCall::Request, SystemOutput::Response>;

				class GenericFrame {
					private:

						FramesVariant data;

					public:

						Type get_type() const {
							if (std::holds_alternative<SystemCall::Request>(data)) {
								return Type::Request;
							} else if (std::holds_alternative<SystemOutput::Response>(data)) {
								return Type::Response;
							}
							KShared::Functional::unreachable_or_throw("Invalid type of Frame (system)");
						}

						DeclaredSize get_declared_size() const {
							const auto type = get_type();

							if (type == Type::Request) {
								return std::get<SystemCall::Request>(data).get_declared_size();
							} else if (type == Type::Response) {
								return std::get<SystemOutput::Response>(data).get_declared_size();
							}
							KShared::Functional::unreachable_or_throw();
						}

						Detail::SubTypeVariant get_sub_type() const {
							const auto type = get_type();

							if (type == Type::Request) {
								return std::get<SystemCall::Request>(data).get_sub_type();
							} else if (type == Type::Response) {
								return std::get<SystemOutput::Response>(data).get_sub_type();
							}
							KShared::Functional::unreachable_or_throw();
						}

						const FramesVariant &get_data() const {
							return data;
						}
				};
			} // namespace Models
		} // namespace Frames::System
	} // namespace Networking
} // namespace Karkinolution
