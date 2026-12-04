#include "shared/functional/unique_gift.hpp"

#include <gtest/gtest.h>

using KShared::Functional::UniqueGiftStateMachine;

// Verifies that a new state machine starts available and permits only available-state transitions.
TEST(UniqueGiftStateMachineTest, StartsAvailableAndAllowsOnlyAvailableTransitions) {
	UniqueGiftStateMachine state;

	EXPECT_TRUE(state.is_available());
	EXPECT_FALSE(state.was_taken());
	EXPECT_FALSE(state.was_extracted());
	EXPECT_FALSE(state.is_closed());
	EXPECT_TRUE(state.can_be_made_closed());
	EXPECT_TRUE(state.can_be_made_extracted());
	EXPECT_TRUE(state.can_be_made_taken());
	EXPECT_FALSE(state.can_be_made_available());
}

// Verifies that a taken state permits only the transition back to available.
TEST(UniqueGiftStateMachineTest, TakenStateCanOnlyReturnToAvailable) {
	UniqueGiftStateMachine state;

	ASSERT_TRUE(state.make_taken());
	EXPECT_TRUE(state.was_taken());
	EXPECT_FALSE(state.is_available());
	EXPECT_FALSE(state.was_extracted());
	EXPECT_FALSE(state.is_closed());
	EXPECT_FALSE(state.can_be_made_closed());
	EXPECT_FALSE(state.can_be_made_extracted());
	EXPECT_FALSE(state.can_be_made_taken());
	EXPECT_TRUE(state.can_be_made_available());

	EXPECT_FALSE(state.make_taken());
	EXPECT_FALSE(state.make_closed());
	EXPECT_FALSE(state.make_extracted());
	ASSERT_TRUE(state.make_available());
	EXPECT_TRUE(state.is_available());
	EXPECT_FALSE(state.can_be_made_available());
}

// Verifies that closed and extracted states reject every further transition.
TEST(UniqueGiftStateMachineTest, ClosedAndExtractedStatesAreTerminal) {
	UniqueGiftStateMachine closed;
	ASSERT_TRUE(closed.make_closed());

	EXPECT_TRUE(closed.is_closed());
	EXPECT_FALSE(closed.is_available());
	EXPECT_FALSE(closed.was_taken());
	EXPECT_FALSE(closed.was_extracted());
	EXPECT_FALSE(closed.can_be_made_closed());
	EXPECT_FALSE(closed.can_be_made_extracted());
	EXPECT_FALSE(closed.can_be_made_taken());
	EXPECT_FALSE(closed.can_be_made_available());
	EXPECT_FALSE(closed.make_closed());
	EXPECT_FALSE(closed.make_extracted());
	EXPECT_FALSE(closed.make_taken());
	EXPECT_FALSE(closed.make_available());

	UniqueGiftStateMachine extracted;
	ASSERT_TRUE(extracted.make_extracted());

	EXPECT_TRUE(extracted.was_extracted());
	EXPECT_FALSE(extracted.is_available());
	EXPECT_FALSE(extracted.was_taken());
	EXPECT_FALSE(extracted.is_closed());
	EXPECT_FALSE(extracted.can_be_made_closed());
	EXPECT_FALSE(extracted.can_be_made_extracted());
	EXPECT_FALSE(extracted.can_be_made_taken());
	EXPECT_FALSE(extracted.can_be_made_available());
	EXPECT_FALSE(extracted.make_closed());
	EXPECT_FALSE(extracted.make_extracted());
	EXPECT_FALSE(extracted.make_taken());
	EXPECT_FALSE(extracted.make_available());
}

// Verifies that returning a taken state to available permits a terminal transition.
TEST(UniqueGiftStateMachineTest, ReturningToAvailableEnablesExactlyOneNewTransition) {
	UniqueGiftStateMachine state;

	ASSERT_TRUE(state.make_taken());
	ASSERT_TRUE(state.make_available());
	EXPECT_TRUE(state.can_be_made_closed());
	EXPECT_TRUE(state.can_be_made_extracted());
	EXPECT_TRUE(state.can_be_made_taken());

	ASSERT_TRUE(state.make_extracted());
	EXPECT_FALSE(state.make_available());
	EXPECT_FALSE(state.make_taken());
}

// Verifies that only an extracted state can become valueless and that the result is terminal.
TEST(UniqueGiftStateMachineTest, ValuelessStateCanOnlyFollowExtractionAndIsTerminal) {
	UniqueGiftStateMachine state;

	EXPECT_FALSE(state.can_be_made_valueless_by_move_exception());
	EXPECT_FALSE(state.make_valueless_by_move_exception());
	ASSERT_TRUE(state.make_extracted());
	EXPECT_TRUE(state.can_be_made_valueless_by_move_exception());
	ASSERT_TRUE(state.make_valueless_by_move_exception());

	EXPECT_TRUE(state.is_valueless_by_move_exception());
	EXPECT_TRUE(state.is_unusable());
	EXPECT_FALSE(state.is_available());
	EXPECT_FALSE(state.was_taken());
	EXPECT_FALSE(state.was_extracted());
	EXPECT_FALSE(state.is_closed());
	EXPECT_FALSE(state.can_be_made_valueless_by_move_exception());
	EXPECT_FALSE(state.make_valueless_by_move_exception());
	EXPECT_FALSE(state.make_available());
	EXPECT_FALSE(state.make_closed());
	EXPECT_FALSE(state.make_extracted());
	EXPECT_FALSE(state.make_taken());
}
