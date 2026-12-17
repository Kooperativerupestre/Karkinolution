#pragma once
#include "shared/logger.hpp"
#include "shared/math/physic/vec/model.hpp"
#include "shared/math/stats/compile_values.hpp"

#include <array>
#include <cstdint>
#include <format>
#include <optional>
#include <random>
#include <ranges>
#include <stdexcept>
#include <type_traits>
#include <vector>

using KShared::Math::LV::CT::NormalizedValue;
using KShared::Math::Vec::Vec2;
using KShared::Math::Vec::Vec2Like;

namespace KShared {
	namespace Functional {

		namespace KRandom {

			// This class standardizes logging for the project's random-number-generator seeds and provides
			// customization options for reproducible sequences, as requested by issue #8. It does not provide
			// data-race protection because KShared is currently the only user that generates IDs, and its ID
			// generation is thread-confined in Opsiamethystos and Core. Synchronization must be added if those
			// modules begin generating IDs concurrently.

			class RandomEngineGenerator {
				public:

					using Seed = std::mt19937_64::result_type;

				private:

					Seed            seed_;
					std::mt19937_64 engine_;

					static Seed generate_seed() {
						std::random_device rd;

						std::seed_seq seed_sequence{rd(), rd(), rd(), rd(), rd(), rd(), rd(), rd(), rd(), rd()};


						// We explicitly use uint32_t here to avoid internal type conversion warnings caused by MSVC.
						// The
						// size is 2 so that the result can be converted to uint64_t.
						std::array<uint32_t, 2> result;

						seed_sequence.generate(result.begin(), result.end());

						std::uint64_t converted_seed = (static_cast<std::uint64_t>(result[0]) << 32) | result[1];
						return converted_seed;
					}

				public:

					explicit RandomEngineGenerator(std::optional<Seed> seed = std::nullopt)
						: seed_(seed.value_or(generate_seed()))
						, engine_(seed_) {
						kshared_logger.log<LogLevel::Info>(
							std::format("Random engine initialized with seed = {}", seed_));
					}

					Seed seed() const noexcept {
						return seed_;
					}

					std::mt19937_64 &engine() noexcept {
						return engine_;
					}
			};

			inline auto kglobal_engine = RandomEngineGenerator{};

			template <std::ranges::random_access_range Range> decltype(auto) choice(Range &&range) {
				if (std::ranges::empty(range)) {
					throw std::invalid_argument("Cannot choose from an empty range");
				}
				std::uniform_int_distribution<size_t> dist(0, std::ranges::size(range) - 1);
				return range[dist(kglobal_engine.engine())];
			}

			template <std::uniform_random_bit_generator Engine, std::ranges::forward_range Range>
			decltype(auto) choice(Engine &engine, Range &&range) {
				const auto size = std::ranges::distance(range);
				if (size <= 0) {
					throw std::invalid_argument("Cannot choose from an empty range");
				}
				std::uniform_int_distribution<std::ranges::range_difference_t<Range>> dist(0, size - 1);
				auto                                                                  it = std::ranges::begin(range);
				std::ranges::advance(it, dist(engine));
				return *it;
			}

			template <std::uniform_random_bit_generator Engine, typename T>
			T choice(Engine &engine, std::initializer_list<T> list) {
				if (list.size() == 0) {
					throw std::invalid_argument("Cannot choose from an empty list");
				}
				std::uniform_int_distribution<size_t> dist(0, list.size() - 1);
				return *(list.begin() + dist(engine));
			}

			template <std::ranges::forward_range Range>
				requires(!std::ranges::random_access_range<Range> && std::ranges::sized_range<Range>)
			decltype(auto) choice(Range &&range) {
				if (std::ranges::empty(range)) {
					throw std::invalid_argument("Cannot choose from an empty range");
				}
				std::uniform_int_distribution<size_t> dist(0, std::ranges::size(range) - 1);

				auto it = std::ranges::begin(range);
				std::ranges::advance(it, dist(kglobal_engine.engine()));

				return *it;
			}

			template <std::ranges::forward_range Range>
				requires(!std::ranges::random_access_range<Range> && !std::ranges::sized_range<Range>)
			decltype(auto) choice(Range &&range) {
				auto size = std::ranges::distance(range);
				if (size <= 0) {
					throw std::invalid_argument("Cannot choose from an empty range");
				}

				std::uniform_int_distribution<std::ranges::range_difference_t<Range>> dist(0, size - 1);

				auto it = std::ranges::begin(range);
				std::ranges::advance(it, dist(kglobal_engine.engine()));

				return *it;
			}

			template <typename T> T choice(std::initializer_list<T> list) {
				if (list.size() == 0) {
					throw std::invalid_argument("Cannot choose from an empty list");
				}
				std::uniform_int_distribution<size_t> dist(0, list.size() - 1);
				return *(list.begin() + dist(kglobal_engine.engine()));
			}

			template <typename ItemsContainer, typename WeightsContainer>
			auto choices(ItemsContainer &&items, WeightsContainer &&weights, size_t k) {
				using PlainItems = std::remove_reference_t<ItemsContainer>;
				using ItemType   = typename PlainItems::value_type;

				size_t num_items   = std::distance(std::begin(items), std::end(items));
				size_t num_weights = std::distance(std::begin(weights), std::end(weights));

				if (num_items != num_weights) {
					throw std::invalid_argument("Items and weights size mismatch");
				}

				if (k == 0) {
					return std::vector<ItemType>{};
				}

				if (num_items == 0) {
					throw std::invalid_argument("Cannot choose from empty items");
				}

				double sum = 0.0;
				for (auto it = std::begin(weights); it != std::end(weights); ++it) {
					if (*it < 0) {
						throw std::invalid_argument("Weights must be non-negative");
					}
					sum += static_cast<double>(*it);
				}
				if (sum <= 0.0) {
					throw std::invalid_argument("Sum of weights must be positive");
				}

				std::vector<ItemType> selected;
				selected.reserve(k);

				std::discrete_distribution<size_t> dist(std::begin(weights), std::end(weights));

				for (size_t i = 0; i < k; ++i) {
					size_t sampled_index = dist(kglobal_engine.engine());

					auto it = std::begin(items);
					std::advance(it, sampled_index);

					selected.push_back(*it);
				}

				return selected;
			}

			template <std::uniform_random_bit_generator Engine, typename ItemsContainer, typename WeightsContainer>
			auto choices(Engine &engine, ItemsContainer &&items, WeightsContainer &&weights, size_t k) {
				using ItemType = typename std::remove_reference_t<ItemsContainer>::value_type;
				if (std::ranges::distance(items) != std::ranges::distance(weights)) {
					throw std::invalid_argument("Items and weights size mismatch");
				}
				if (k == 0) {
					return std::vector<ItemType>{};
				}
				if (std::ranges::empty(items)) {
					throw std::invalid_argument("Cannot choose from empty items");
				}
				double total_weight = 0.0;
				for (const auto weight : weights) {
					if (weight < 0) {
						throw std::invalid_argument("Weights must be non-negative");
					}
					total_weight += static_cast<double>(weight);
				}
				if (total_weight <= 0.0) {
					throw std::invalid_argument("Sum of weights must be positive");
				}
				std::discrete_distribution<size_t> dist(std::ranges::begin(weights), std::ranges::end(weights));
				std::vector<ItemType>              selected;
				selected.reserve(k);
				for (size_t i = 0; i < k; ++i) {
					auto it = std::ranges::begin(items);
					std::ranges::advance(it,
										 static_cast<std::ranges::range_difference_t<ItemsContainer>>(dist(engine)));
					selected.push_back(*it);
				}
				return selected;
			}

			template <typename ItemsContainer> auto choices(const ItemsContainer &items, size_t k) {
				using ItemType = std::decay_t<decltype(*std::begin(items))>;

				size_t num_items = std::distance(std::begin(items), std::end(items));

				if (num_items == 0 || k == 0) {
					return std::vector<ItemType>{};
				}

				std::vector<double> uniform_weights(num_items, 1.0);
				return choices(items, uniform_weights, k);
			}

			template <typename T, typename U>
				requires(!std::uniform_random_bit_generator<std::remove_cvref_t<T>>)
			bool choice_bool(T true_weight, U false_weight) {
				auto weights = {true_weight, false_weight};
				return choices(std::array<bool, 2>{true, false}, weights, 1)[0];
			}

			template <std::uniform_random_bit_generator Engine, typename T, typename U>
			bool choice_bool(Engine &engine, T true_weight, U false_weight) {
				return choices(engine, std::array<bool, 2>{true, false}, std::array{true_weight, false_weight}, 1)[0];
			}

			template <std::uniform_random_bit_generator Engine, typename T>
			bool choice_bool(Engine &engine, T true_weight) {
				return choice_bool(engine, true_weight, 1 - true_weight);
			}

			template <typename T> bool choice_bool(const std::array<T, 2> &weights) {
				return choices(std::array<bool, 2>{true, false}, weights, 1)[0];
			}

			template <typename T> bool choice_bool(T true_weight) {
				return choices(std::array<bool, 2>{true, false}, std::array<T, 2>{true_weight, 1 - true_weight}, 1)[0];
			}

			template <typename T>
			bool choice_bool(const NormalizedValue<T> &true_weight, const NormalizedValue<T> &v2) {
				return choices(std::array<bool, 2>{true, false},
							   std::array<T, 2>{true_weight.value(), v2.value()},
							   1)[0];
			}

			template <typename T> bool choice_bool(const NormalizedValue<float> &true_weight) {
				return choices(std::array<bool, 2>{true, false},
							   std::array<float, 2>{true_weight.value(), 1.0f - true_weight.value()},
							   1)[0];
			}

			struct SuppressContext {
					NormalizedValue<float> chance_of_v1_being_suppressed;
					NormalizedValue<float> chance_of_v2_being_suppressed;

					float suppressed_multiplier;
			};

			enum class SupressOneOutput : uint8_t {
				V1_HAS_SUPRESSED,
				V2_HAS_SUPRESSED,
				NOTHING_HAS_SUPRESSED
			};

			enum class SuppressTwoOutput : uint8_t {
				V1_HAS_SUPRESSED,
				V2_HAS_SUPRESSED,
				NOTHING_HAS_SUPRESSED,
				ALL_VALUES_HAS_SUPRESSED
			};

			namespace RandomGenerators {
				template <std::floating_point T> T generate(T min, T max) {
					return std::uniform_real_distribution<T>{min, max}(kglobal_engine.engine());
				}

				template <std::integral T> T generate(T min, T max) {
					return std::uniform_int_distribution<T>{min, max}(kglobal_engine.engine());
				}

				template <std::uniform_random_bit_generator Engine, std::floating_point T>
				T generate(Engine &engine, T min, T max) {
					return std::uniform_real_distribution<T>{min, max}(engine);
				}

				template <std::uniform_random_bit_generator Engine, std::integral T>
				T generate(Engine &engine, T min, T max) {
					return std::uniform_int_distribution<T>{min, max}(engine);
				}

				inline Vec2 generate(const Vec2 &min, const Vec2 &max) {
					return Vec2{generate(min.x, max.x), generate(min.y, max.y)};
				}

				template <std::floating_point T> T generate() {
					const auto limit     = std::numeric_limits<T>();
					const auto magnitude = std::uniform_real_distribution<T>(0, limit.max())(kglobal_engine.engine());
					return std::bernoulli_distribution(0.5)(kglobal_engine.engine()) ? -magnitude : magnitude;
				}

				template <std::integral T> T generate() {
					const auto limit = std::numeric_limits<T>();
					using DistributionType =
						std::conditional_t<std::is_same_v<T, char> || std::is_same_v<T, signed char>
											   || std::is_same_v<T, unsigned char> || std::is_same_v<T, wchar_t>
											   || std::is_same_v<T, char8_t> || std::is_same_v<T, char16_t>
											   || std::is_same_v<T, char32_t>,
										   std::conditional_t<std::is_signed_v<T>, int, unsigned int>,
										   T>;
					return static_cast<T>(std::uniform_int_distribution<DistributionType>(
						static_cast<DistributionType>(limit.lowest()),
						static_cast<DistributionType>(limit.max()))(kglobal_engine.engine()));
				}

				template <Vec2Like T> Vec2 generate() {
					return Vec2{generate<double>(), generate<double>()};
				}

				template <typename T, typename U> float inheritance(T v1, U v2) {
					float bias = generate(0.0f, 1.0f);
					return v1 + (v2 - v1) * bias;
				}

				template <std::uniform_random_bit_generator Engine, typename T, typename U>
				float inheritance(Engine &engine, T v1, U v2) {
					const float bias = generate(engine, 0.0f, 1.0f);
					return v1 + (v2 - v1) * bias;
				}

				template <typename T, typename U> float inheritance(T v1, U v2, float bias) {
					return v1 + (v2 - v1) * bias;
				}

				template <typename T, typename U>
				SupressOneOutput suppress_one(T &v1, U &v2, const SuppressContext &context) {
					if (choice_bool(context.chance_of_v1_being_suppressed.value())) {
						v1 *= context.suppressed_multiplier;
						return SupressOneOutput::V1_HAS_SUPRESSED;
					} else if (choice_bool(context.chance_of_v2_being_suppressed.value())) {
						v2 *= context.suppressed_multiplier;
						return SupressOneOutput::V2_HAS_SUPRESSED;
					} else {
						return SupressOneOutput::NOTHING_HAS_SUPRESSED;
					}
				}

				template <std::uniform_random_bit_generator Engine, typename T, typename U>
				SupressOneOutput suppress_one(Engine &engine, T &v1, U &v2, const SuppressContext &context) {
					if (choice_bool(engine, context.chance_of_v1_being_suppressed.value())) {
						v1 *= context.suppressed_multiplier;
						return SupressOneOutput::V1_HAS_SUPRESSED;
					} else if (choice_bool(engine, context.chance_of_v2_being_suppressed.value())) {
						v2 *= context.suppressed_multiplier;
						return SupressOneOutput::V2_HAS_SUPRESSED;
					} else {
						return SupressOneOutput::NOTHING_HAS_SUPRESSED;
					}
				}

				template <typename T, typename U>
				SuppressTwoOutput suppress_two(T &v1, U &v2, const SuppressContext &context) {
					bool v1_has_suppressed = choice_bool(context.chance_of_v1_being_suppressed);
					bool v2_has_suppressed = choice_bool(context.chance_of_v2_being_suppressed);

					if (v1_has_suppressed) {
						v1 *= context.suppressed_multiplier;
					}

					if (v2_has_suppressed) {
						v2 *= context.suppressed_multiplier;
					}

					if (v1_has_suppressed && v2_has_suppressed) {
						return SuppressTwoOutput::ALL_VALUES_HAS_SUPRESSED;
					} else if (v1_has_suppressed) {
						return SuppressTwoOutput::V1_HAS_SUPRESSED;
					} else if (v2_has_suppressed) {
						return SuppressTwoOutput::V2_HAS_SUPRESSED;
					} else {
						return SuppressTwoOutput::NOTHING_HAS_SUPRESSED;
					}
				}
			} // namespace RandomGenerators
		} // namespace KRandom


	} // namespace Functional
} // namespace KShared
