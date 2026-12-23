#include <gtest/gtest.h>
#include <shared/functional/quadtree.hpp>
#include <vector>

using namespace KShared::Functional::Quadtree;

namespace {
	Quadtree<int> make_small_quadtree() {
		return Quadtree<int>{AABB{Position{-100.0, -100.0}, Position{100, 100}}};
	}

	AABB make_random_aabb(double min, double max) {
		return AABB{Position{min, min}, Position{max, max}};
	}
} // namespace

TEST(Quadtree, duplicated_ids_are_allowed) {
	auto quadtree = make_small_quadtree();

	quadtree.add(3, make_random_aabb(-10, 10));
	quadtree.add(3, make_random_aabb(-10, 10));
}

TEST(Quadtree, if_find_one_stop_really_exclude_one_id) {
	auto quadtree = make_small_quadtree();


	quadtree.add(3, make_random_aabb(-10, 10));
	quadtree.add(3, make_random_aabb(-5, 5));

	auto id = quadtree.if_find_one_stop(make_random_aabb(-4, 11), 3);

	EXPECT_FALSE(id);

	quadtree.add(4, make_random_aabb(-5, 5));

	id = quadtree.if_find_one_stop(make_random_aabb(-4, 11), 3);
	EXPECT_TRUE(id);
	EXPECT_EQ(id.value(), 4);
}

TEST(Quadtree, if_find_one_stop_really_exclude_many_ids) {
	auto quadtree = make_small_quadtree();

	quadtree.add(3, make_random_aabb(-10, 10));
	quadtree.add(4, make_random_aabb(-10, 10));
	quadtree.add(5, make_random_aabb(-5, 7));

	auto id = quadtree.if_find_one_stop(make_random_aabb(-20, 15), std::vector<int>{3, 4, 5});

	EXPECT_FALSE(id);

	quadtree.add(6, make_random_aabb(-10, 10));

	id = quadtree.if_find_one_stop(make_random_aabb(-20, 15), std::vector<int>{3, 4, 5});

	EXPECT_TRUE(id);
	EXPECT_EQ(id.value(), 6);
}

TEST(Quadtree, if_find_one_stop_exclude_none_ids_if_the_excluded_ids_is_empty) {
	auto quadtree = make_small_quadtree();

	quadtree.add(3, make_random_aabb(-10, 10));
	quadtree.add(4, make_random_aabb(-10, 10));
	quadtree.add(5, make_random_aabb(-5, 7));

	auto id = quadtree.if_find_one_stop(make_random_aabb(-20, 20), std::vector<int>{});

	EXPECT_TRUE(id);
	EXPECT_TRUE(id.value() == 3 || id.value() == 4 || id.value() == 5);
}
