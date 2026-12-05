#pragma once
#include "shared/core/error.hpp"
#include "shared/functional/optional_reference.hpp"

#include <cassert>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <optional>
#include <shared/functional/terminate.hpp>
#include <type_traits>
#include <utility>

namespace KShared {
	namespace Functional {
		class BadGiftAccess : public Errors::SimulationError {
			public:

				explicit BadGiftAccess(const std::string &message)
					: Errors::SimulationError(message) {}
		};
		template <typename T> class UniqueGift;

		/**
		 * @brief Provides exclusive temporary access to an owned object.
		 *
		 * @tparam T Type of the owned object.
		 *
		 * @details
		 * UniqueGift maintains ownership of the underlying object while
		 * allowing temporary exclusive access through GiftLease.
		 *
		 * Only one GiftLease may be active at a time.
		 *
		 * @warning
		 * UniqueGift must outlive every GiftLease obtained from it.
		 *
		 * @note
		 * This class provides runtime exclusivity, but does not prevent
		 * references or pointers from escaping the lifetime of a lease.
		 */
		template <typename T> class UniqueGift;

		// These checks ensure that state-changing functions cannot leave the object in an invalid state if moving
		// throws.

		// GiftLease must not have a noexcept constructor. State changes that depend on its construction must roll back
		// if construction fails.
		template <typename T> class GiftLease {
				friend class UniqueGift<std::remove_const_t<T>>;

			private:

				const UniqueGift<std::remove_const_t<T>> &original_gift;
				OptionalReference<T>                      ref;

				GiftLease(const UniqueGift<std::remove_const_t<T>> &original, T &value)
					: original_gift(original)
					, ref(value) {}

			public:

				GiftLease(GiftLease &&other) noexcept
					: original_gift(other.original_gift)
					, ref(std::move(other.ref)) {}

				GiftLease(const GiftLease &)            = delete;
				GiftLease &operator=(const GiftLease &) = delete;
				GiftLease &operator=(GiftLease &&)      = delete;

				~GiftLease();

				T &get() {
					if (!ref.has_reference()) {
						throw BadGiftAccess("GiftLease::get() called on a lease that was already given back");
					}
					return ref.reference();
				}

				const T &get() const {
					if (!ref.has_reference()) {
						throw BadGiftAccess("GiftLease::get() called on a lease that was already given back");
					}
					return ref.reference();
				}

				bool has_gift() const {
					return ref.has_reference();
				}

				bool release();

				T* operator->() {
					return ref.get();
				}

				const T* operator->() const {
					return ref.get();
				}
		};

		enum class UniqueGiftState : uint8_t {
			Taken,
			Available,
			// The stored value has been removed; the gift is unusable.
			Extracted,
			// Prevents new awaiters and makes the gift unusable; close before destruction.
			Closed,
			// A move operation failed during extraction, leaving the gift unusable.
			ValuelessByMoveException
		};

		class UniqueGiftStateMachine {
			private:

				UniqueGiftState state = UniqueGiftState::Available;


			public:

				UniqueGiftStateMachine() {}

				bool is_available() const {
					return state == UniqueGiftState::Available;
				}

				bool was_extracted() const {
					return state == UniqueGiftState::Extracted;
				}

				bool was_taken() const {
					return state == UniqueGiftState::Taken;
				}

				bool is_closed() const {
					return state == UniqueGiftState::Closed;
				}

				bool is_valueless_by_move_exception() const {
					return state == UniqueGiftState::ValuelessByMoveException;
				}

				// It can only be closed while available.
				bool can_be_made_closed() const {
					return is_available();
				}

				// It can only be extracted while available.
				bool can_be_made_extracted() const {
					return is_available();
				}

				// It can only be taken while available.
				bool can_be_made_taken() const {
					return is_available();
				}

				// It can only become available again after being taken.
				bool can_be_made_available() const {
					return was_taken();
				}

				// Extraction first marks the gift as extracted; only then can its move fail.
				bool can_be_made_valueless_by_move_exception() const {
					return was_extracted();
				}

				bool make_closed() {
					if (!can_be_made_closed()) {
						return false;
					}
					state = UniqueGiftState::Closed;
					return true;
				}

				bool make_extracted() {
					if (!can_be_made_extracted()) {
						return false;
					}
					state = UniqueGiftState::Extracted;
					return true;
				}

				bool make_taken() {
					if (!can_be_made_taken()) {
						return false;
					}
					state = UniqueGiftState::Taken;
					return true;
				}

				bool make_available() {
					if (!can_be_made_available()) {
						return false;
					}
					state = UniqueGiftState::Available;
					return true;
				}

				bool make_valueless_by_move_exception() {
					if (!can_be_made_valueless_by_move_exception()) {
						return false;
					}
					state = UniqueGiftState::ValuelessByMoveException;
					return true;
				}

				bool is_unusable() const {
					return is_closed() || was_extracted() || is_valueless_by_move_exception();
				}
		};

		template <typename T> class UniqueGift {

				template <typename> friend class GiftLease;

			private:

				mutable std::mutex mutex;
				T                  value;

				mutable UniqueGiftStateMachine  state_;
				mutable std::condition_variable awaiter;

				template <typename GiftType> void give_back(GiftLease<GiftType> &gift_lease) const {
					static_assert(std::is_same_v<T, std::remove_const_t<GiftType>>);
					assert(&gift_lease.original_gift == this && "give_back called with lease from another gift");
					{
						std::lock_guard lock{mutex};
						gift_lease.ref.reset();
						const auto has_made = state_.make_available();
						assert(has_made);
					}
					awaiter.notify_all();
				}

				void must_be_takeable_unlocked_() const {
					if (!state_.can_be_made_taken()) {
						throw BadGiftAccess("Cannot take a gift if it cannot be takeable");
					}
				}

				void must_be_extractable_unlocked_() const {
					if (!state_.can_be_made_extracted()) {
						throw BadGiftAccess("Cannot extract a gift if it cannot be extractable");
					}
				}


			public:

				UniqueGift(const UniqueGift &)            = delete;
				UniqueGift &operator=(const UniqueGift &) = delete;
				UniqueGift(UniqueGift &&)                 = delete;
				UniqueGift &operator=(UniqueGift &&)      = delete;

				UniqueGift(T &&value)
					: value(std::move(value)) {}

				~UniqueGift() {
					if (state_.was_taken()) {
						terminate("Tried to delete an UniqueGift while it was taken");
					}
				}

				bool is_available() const {
					std::lock_guard lock{mutex};
					return state_.is_available();
				}

				bool was_taken() const {
					std::lock_guard lock{mutex};
					return state_.was_taken();
				}

				bool was_extracted() const {
					std::lock_guard lock{mutex};
					return state_.was_extracted();
				}

				bool is_unusable() const {
					std::lock_guard lock{mutex};
					return state_.is_unusable();
				}

				bool is_takeable() const {
					std::lock_guard lock{mutex};
					return state_.can_be_made_taken();
				}

				bool is_valueless_by_move_exception() const {
					std::lock_guard lock{mutex};
					return state_.is_valueless_by_move_exception();
				}

				// Closes the gift to future acquisitions. It succeeds only while available; call it successfully before
				// destruction to prevent waiting threads from obtaining a new lease.
				bool close() {
					std::lock_guard lock{mutex};

					const auto has_made = state_.make_closed();
					return has_made;
				}

				// Extract the stored value and leave the gift unusable.
				T extract() {
					std::lock_guard lock{mutex};

					must_be_extractable_unlocked_();
					const auto has_made = state_.make_extracted();
					assert(has_made);

					awaiter.notify_all();
					try {
						return std::move(value);
					} catch (...) {
						const auto has_made = state_.make_valueless_by_move_exception();
						assert(has_made);
						throw;
					}
				}

				GiftLease<T> take() {
					{
						std::lock_guard lock{mutex};

						must_be_takeable_unlocked_();
						const auto has_made = state_.make_taken();
						assert(has_made);
					}
					try {
						return GiftLease<T>{*this, value};
					} catch (...) {
						{
							std::lock_guard lock{mutex};
							const auto      has_made = state_.make_available();
							assert(has_made);
						}
						awaiter.notify_all();
						throw;
					}
				}

				GiftLease<const T> take() const {
					{
						std::lock_guard lock{mutex};

						must_be_takeable_unlocked_();
						const auto has_made = state_.make_taken();
						assert(has_made);
					}
					try {
						return GiftLease<const T>{*this, value};
					} catch (...) {
						{
							std::lock_guard lock{mutex};
							const auto      has_made = state_.make_available();
							assert(has_made);
						}
						awaiter.notify_all();
						throw;
					}
				}

				std::optional<GiftLease<T>> await_and_take(std::chrono::seconds timeout = std::chrono::seconds{5}) {
					std::unique_lock lock{mutex};


					if (!awaiter.wait_for(lock, timeout, [this] {
							return !state_.was_taken();
						})) {
						return std::nullopt;
					}

					if (state_.is_unusable()) {
						return std::nullopt;
					}

					const auto has_made = state_.make_taken();
					assert(has_made);
					try {

						return GiftLease<T>{*this, value};
					} catch (...) {
						const auto has_made = state_.make_available();
						assert(has_made);
						lock.unlock();
						awaiter.notify_all();
						throw;
					}
				}

				std::optional<GiftLease<const T>> await_and_take(std::chrono::seconds timeout = std::chrono::seconds{
																	 5}) const {
					std::unique_lock lock{mutex};

					if (!awaiter.wait_for(lock, timeout, [this] {
							return !state_.was_taken();
						})) {
						return std::nullopt;
					}

					if (state_.is_unusable()) {
						return std::nullopt;
					}
					const auto has_made = state_.make_taken();
					assert(has_made);
					try {
						return GiftLease<const T>{*this, value};
					} catch (...) {
						const auto has_made = state_.make_available();
						assert(has_made);
						lock.unlock();
						awaiter.notify_all();
						throw;
					}
				}
		};

		template <typename T> GiftLease<T>::~GiftLease() {
			if (ref.has_reference()) {
				original_gift.give_back(*this);
			}
		}

		template <typename T> bool GiftLease<T>::release() {
			if (ref.has_reference()) {
				original_gift.give_back(*this);
				return true;
			}
			return false;
		}
	} // namespace Functional
} // namespace KShared
