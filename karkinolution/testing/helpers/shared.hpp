#pragma once

#include "shared/core/error.hpp"

#include <shared/functional/k_random.hpp>
#include <string>
#include <vector>

namespace Karkinolution::Testing::Shared {

	inline std::string random_string() {
		static constexpr char CHARSET[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";

		std::uniform_int_distribution<size_t> length_dist(1, 64);
		std::uniform_int_distribution<size_t> char_dist(0, sizeof(CHARSET) - 2);

		std::string result;
		size_t      length = length_dist(KShared::Functional::KRandom::kglobal_engine.engine());
		result.reserve(length);

		for (size_t i = 0; i < length; i++) {
			result.push_back(CHARSET[char_dist(KShared::Functional::KRandom::kglobal_engine.engine())]);
		}

		return result;
	}

	template <typename Container> void append_to_buffer(std::vector<std::byte> &buffer, const Container &bytes) {
		for (const auto &byte : bytes) {
			buffer.push_back(static_cast<std::byte>(byte));
		}
	}

	inline void append_to_buffer(std::vector<std::byte> &buffer, std::byte byte) {
		buffer.push_back(byte);
	}

	inline void add_trash(std::vector<std::byte> &bytes, std::size_t i = 1) {
		if (i < 1) {
			throw KShared::Errors::SimulationError("Invalid number of trash additions");
		}

		for (size_t j = 0; j < 7; j++) {
			bytes.push_back(
				static_cast<std::byte>(KShared::Functional::KRandom::RandomGenerators::generate<uint8_t>()));
		}
	}

} // namespace Karkinolution::Testing::Shared
