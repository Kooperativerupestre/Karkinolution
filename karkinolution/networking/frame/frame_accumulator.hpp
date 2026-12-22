#pragma once
#include "karkinolution/networking/frame/analyzer.hpp"
#include "karkinolution/networking/frame/base/contract.hpp"
#include "karkinolution/networking/frame/world/contract.hpp"
#include "karkinolution/networking/frame/world/parser/internal.hpp"
#include "karkinolution/networking/frame/world/parser/parser.hpp"

#include <bit>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <karkinolution/networking/frame/system/parser/parser.hpp>
#include <karkinolution/networking/frame/world/layout.hpp>
#include <karkinolution/networking/scope/layout.hpp>
#include <optional>
#include <span>
#include <vector>

namespace Karkinolution::Networking::Frames {
	using Base::FrameExistence;
	enum class PlacesOfEndOfFrame : uint8_t {
		BUFFER,
		NEW_BYTES
	};

	struct EndOfFrame {
			std::size_t        index;
			PlacesOfEndOfFrame place;
	};

	template <Scope::Scope T> class FrameAccumulator {
		public:


			static constexpr std::size_t MAX_BYTES = 8192 * 2;

		private:

			std::deque<std::byte> buffer;


		public:

			FrameAccumulator() {}

			void clear() {
				buffer.clear();
			}

			bool constexpr empty() const {
				return buffer.empty();
			}

			bool constexpr exceed_max_size() const {
				return buffer.size() + 1 >= MAX_BYTES;
			}

			bool constexpr exceed_max_size(std::size_t new_bytes_size) const {
				return buffer.size() + new_bytes_size > MAX_BYTES;
			}

			std::size_t constexpr size() const {
				return buffer.size();
			}

			bool add(std::byte new_byte) {
				if (exceed_max_size()) {
					return false;
				}
				buffer.push_back(new_byte);
				return true;
			}

			bool add(std::span<const std::byte> new_bytes) {
				if (exceed_max_size(new_bytes.size())) {
					return false;
				}
				buffer.insert(buffer.end(), new_bytes.begin(), new_bytes.end());
				return true;
			}

			// verify the total size of the new bytes before adding
			bool add(const std::vector<std::byte> &new_bytes) {
				return add(std::span<const std::byte>{new_bytes});
			}

			FrameExistence has_frame() const {
				return Frames::Analyzer::has_frame<T>(buffer);
			}

			// get_size_of_frame only works when declared_size is set and depends solely on it.
			std::uint32_t get_size_of_frame() const {
				return Frames::Analyzer::get_size_of_frame<T>(buffer);
			}

			std::optional<std::vector<std::byte>> pop_frame() {
				std::optional<std::vector<std::byte>> frame = Frames::Analyzer::get_frame<T>(buffer);
				if (frame) {
					for (std::size_t i = 0; i < frame.value().size(); i++) {
						buffer.pop_front();
					}
				}
				return frame;
			}

			// This function only works when the frame starts at an index within this buffer.
			std::optional<std::size_t> get_end_of_frame() const {
				return Frames::Analyzer::get_end_of_frame<T>(buffer);
			}

			bool has_declared_size(std::size_t new_bytes_size) const {
				return Frames::Analyzer::has_declared_size<T>(buffer.size(), new_bytes_size);
			}

			bool has_declared_size() const {
				return Frames::Analyzer::has_declared_size<T>(buffer.size());
			}

			// This function works differently. It first checks whether the buffer contains a complete Frame, then
			// checks whether the newly received bytes complete the Frame as well. See the implementation for more
			// details.
			std::optional<EndOfFrame> get_end_of_frame(std::span<const std::byte> new_bytes) {
				const auto buffer_try = get_end_of_frame();
				// First, it uses the other overload of the function to check whether the frame is already complete in
				// the buffer.
				if (buffer_try) {
					return EndOfFrame{.index = buffer_try.value(), .place = PlacesOfEndOfFrame::BUFFER};
				}

				// Here, we check whether the declared size has been fully received, by checking if the buffer combined
				// with the new bytes is enough to complete it.

				if (!has_declared_size(new_bytes.size())) {
					return std::nullopt;
				}

				std::vector<std::byte> bytes = {};
				bytes.reserve(sizeof(uint32_t));

				if (has_declared_size()) {
					// If the declared size is already fully present in the buffer, we only retrieve the bytes needed to
					// construct it, avoiding unnecessary copies.
					bytes.insert(bytes.end(), buffer.begin(), buffer.begin() + sizeof(uint32_t));

				} else {
					// If the declared size is not present, the buffer contains fewer bytes than needed to construct it,
					// so we can simply append all of them. However, we must also append the necessary bytes from
					// new_bytes so that they are included as well.
					bytes.insert(bytes.end(), buffer.begin(), buffer.end());
					bytes.insert(bytes.end(),
								 new_bytes.begin(),
								 new_bytes.begin() + (sizeof(uint32_t) - buffer.size()));
				}

				assert(bytes.size() == 4);

				const auto size_of_frame    = Frames::Analyzer::get_size_of_frame<T>(bytes);
				const auto accumulated_size = buffer.size() + new_bytes.size();


				if (accumulated_size < size_of_frame) {
					return std::nullopt;
				}

				// Logically, if the frame starts in the buffer but does not end there, the buffer size must be smaller
				// than the total frame size.
				assert(size_of_frame > buffer.size());
				// The difference between the frame size and the buffer size represents the index in new_bytes where the
				// frame ends.
				return EndOfFrame{.index = size_of_frame - buffer.size(), .place = PlacesOfEndOfFrame::NEW_BYTES};
			}
	};
} // namespace Karkinolution::Networking::Frames
