#pragma once

#include "karkinolution/terrain/rtree/box.hpp"
#include "karkinolution/terrain/rtree/node.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <memory>
#include <numeric>
#include <optional>
#include <shared/math/physic/vec/model.hpp>
#include <utility>
#include <variant>
#include <vector>

/*
	When I wrote this, only God and I knew how it worked.

	Today, only God knows.

	Good luck.
*/

// ============================================================
// RStarTreeMotor
// ============================================================

namespace Karkinolution::Terrain::Trees::RTree {
	template <typename Id> struct OrphanEntry {
			Entry<Id> entry;
			size_t    depth;
	};

	enum class SplitRootOutput : uint8_t {
		RIGHT,
		LEFT
	};

	struct FindSplitOutput {
			size_t best_index;
			double total_score;
			double best_area;
			double best_overlap;
	};

	template <typename Id> struct GetBestOrdenationOutput {
			size_t                                         best_index;
			std::vector<std::reference_wrapper<Entry<Id>>> entries;
	};

	template <typename Id> struct SplitOutput {
			std::vector<std::reference_wrapper<Entry<Id>>> left;
			std::vector<std::reference_wrapper<Entry<Id>>> right;
	};

	template <typename Id> struct FindSoilPieceOutput {
			std::vector<std::reference_wrapper<Node<Id>>> path;
			std::optional<size_t>                         index = std::nullopt;
			bool                                          found;
	};

	struct _Internal_FindSoilPieceOutput {
			bool                  found;
			std::optional<size_t> index = std::nullopt;
	};

	template <typename Id>

	class Motor {
		public:

			Box2D calculate_mbr(const std::vector<Entry<Id>> &entries, size_t begin, size_t end) {
				Box2D mbr = entries[begin].box;

				for (size_t i = begin + 1; i < end; i++) {
					mbr = Box2DMotor::combine(mbr, entries[i].box);
				}

				return mbr;
			}

			Box2D
			calculate_mbr(const std::vector<std::reference_wrapper<Entry<Id>>> &entries, size_t begin, size_t end) {
				Box2D mbr = entries[begin].get().box;

				for (size_t i = begin + 1; i < end; i++) {
					mbr = Box2DMotor::combine(mbr, entries[i].get().box);
				}

				return mbr;
			}

			double compute_axis_margin_score(const std::vector<std::reference_wrapper<Entry<Id>>> &entries,
											 size_t                                                min_entries) {
				size_t size = entries.size();

				std::vector<Box2D> prefix;
				std::vector<Box2D> suffix;

				prefix.reserve(size);
				suffix.reserve(size);

				prefix.resize(size);
				suffix.resize(size);

				prefix[0]        = entries[0].get().box;
				suffix[size - 1] = entries[size - 1].get().box;

				for (size_t i = size - 1; i > 0; i--) {
					suffix[i - 1] = Box2DMotor::combine(suffix[i], entries[i - 1].get().box);
				}

				for (size_t i = 1; i < size; i++) {
					prefix[i] = Box2DMotor::combine(prefix[i - 1], entries[i].get().box);
				}

				size_t best_index = min_entries;

				double best_score = prefix[best_index - 1].margin() + suffix[best_index].margin();

				double total_score = best_score;

				double best_area_sum = prefix[best_index - 1].area() + suffix[best_index].area();

				for (size_t i = min_entries + 1; i <= size - min_entries; i++) {

					const double current_score = prefix[i - 1].margin() + suffix[i].margin();

					const double current_area = prefix[i - 1].area() + suffix[i].area();

					total_score += current_score;

					if (current_score < best_score || (current_score == best_score && current_area < best_area_sum)) {

						best_score    = current_score;
						best_index    = i;
						best_area_sum = current_area;
					}
				}

				return total_score;
			}

			FindSplitOutput find_best_split_intersection(std::vector<std::reference_wrapper<Entry<Id>>> &entries,
														 size_t                                          min_entries) {

				size_t size = entries.size();

				std::vector<Box2D> prefix;
				std::vector<Box2D> suffix;

				prefix.reserve(size);
				suffix.reserve(size);

				prefix.resize(size);
				suffix.resize(size);

				prefix[0]        = entries[0].get().box;
				suffix[size - 1] = entries[size - 1].get().box;

				for (size_t i = size - 1; i > 0; i--) {
					suffix[i - 1] = Box2DMotor::combine(suffix[i], entries[i - 1].get().box);
				}

				for (size_t i = 1; i < size; i++) {
					prefix[i] = Box2DMotor::combine(prefix[i - 1], entries[i].get().box);
				}

				size_t best_index = min_entries;

				double best_score = Box2DMotor::overlap_area(prefix[best_index - 1], suffix[best_index]);

				double total_score = best_score;

				double best_area_sum = prefix[best_index - 1].area() + suffix[best_index].area();

				double current_score;
				double current_area;

				for (size_t i = min_entries + 1; i <= size - min_entries; i++) {

					current_score = Box2DMotor::overlap_area(prefix[i - 1], suffix[i]);

					current_area = prefix[i - 1].area() + suffix[i].area();

					total_score += current_score;

					if (current_score < best_score || (current_score == best_score && current_area < best_area_sum)) {

						best_score    = current_score;
						best_index    = i;
						best_area_sum = current_area;
					}
				}

				return {.best_index   = best_index,
						.total_score  = total_score,
						.best_area    = best_area_sum,
						.best_overlap = best_score};
			}

			FindSplitOutput find_best_split_intersection(std::vector<Entry<Id>> &entries, size_t min_entries) {

				std::vector<std::reference_wrapper<Entry<Id>>> pointers;
				pointers.reserve(entries.size());

				for (auto &entry : entries) {
					pointers.push_back(entry);
				}

				return find_best_split_intersection(pointers, min_entries);
			}

		private:

			using OrderedEntries = std::array<std::array<std::vector<std::reference_wrapper<Entry<Id>>>, 2>, 2>;

			void order_by_max_x(OrderedEntries &ordenations) {
				std::ranges::sort(
					ordenations[index(KShared::Math::Vec::Axis::X)][index(Bound::MAX)],
					[](const std::reference_wrapper<Entry<Id>> A, const std::reference_wrapper<Entry<Id>> B) {
						return std::pair{A.get().box.max.x, A.get().box.min.x}
						< std::pair{B.get().box.max.x, B.get().box.min.x};
					});
			}

			void order_by_min_x(OrderedEntries &ordenations) {


				std::ranges::sort(
					ordenations[index(KShared::Math::Vec::Axis::X)][index(Bound::MIN)],
					[](const std::reference_wrapper<Entry<Id>> A, const std::reference_wrapper<Entry<Id>> B) {
						return std::pair{A.get().box.min.x, A.get().box.max.x}
						< std::pair{B.get().box.min.x, B.get().box.max.x};
					});
			}

			void order_by_max_y(OrderedEntries &ordenations) {
				std::ranges::sort(
					ordenations[index(KShared::Math::Vec::Axis::Y)][index(Bound::MAX)],
					[](const std::reference_wrapper<Entry<Id>> A, const std::reference_wrapper<Entry<Id>> B) {
						return std::pair{A.get().box.max.y, A.get().box.min.y}
						< std::pair{B.get().box.max.y, B.get().box.min.y};
					});
			}

			void order_by_min_y(OrderedEntries &ordenations) {
				std::ranges::sort(
					ordenations[index(KShared::Math::Vec::Axis::Y)][index(Bound::MIN)],
					[](const std::reference_wrapper<Entry<Id>> A, const std::reference_wrapper<Entry<Id>> B) {
						return std::pair{A.get().box.min.y, A.get().box.max.y}
						< std::pair{B.get().box.min.y, B.get().box.max.y};
					});
			}

			double get_axis_score(const OrderedEntries &entries, size_t min_entries, KShared::Math::Vec::Axis axis) {
				return compute_axis_margin_score(entries[index(axis)][index(Bound::MAX)], min_entries)
					+ compute_axis_margin_score(entries[index(axis)][index(Bound::MIN)], min_entries);
			}

		public:

			GetBestOrdenationOutput<Id> get_best_ordenation(std::vector<Entry<Id>> &entries, size_t min_entries) {

				OrderedEntries ordenations;

				for (auto &entry : entries) {
					ordenations[index(KShared::Math::Vec::Axis::X)][index(Bound::MAX)].push_back(entry);
					ordenations[index(KShared::Math::Vec::Axis::X)][index(Bound::MIN)].push_back(entry);

					ordenations[index(KShared::Math::Vec::Axis::Y)][index(Bound::MAX)].push_back(entry);
					ordenations[index(KShared::Math::Vec::Axis::Y)][index(Bound::MIN)].push_back(entry);
				}

				order_by_max_x(ordenations);
				order_by_min_x(ordenations);
				order_by_max_y(ordenations);
				order_by_min_y(ordenations);

				double x_score = get_axis_score(ordenations, min_entries, KShared::Math::Vec::Axis::X);
				double y_score = get_axis_score(ordenations, min_entries, KShared::Math::Vec::Axis::Y);

				auto best_axis = x_score < y_score ? KShared::Math::Vec::Axis::X : KShared::Math::Vec::Axis::Y;

				auto &axis_orders = ordenations[index(best_axis)];


				std::vector<std::reference_wrapper<Entry<Id>>>* best_ptr = nullptr;
				FindSplitOutput                                 best{};

				for (auto &ordering : axis_orders) {
					FindSplitOutput result = find_best_split_intersection(ordering, min_entries);

					if (best_ptr == nullptr || result.best_overlap < best.best_overlap
						|| (result.best_overlap == best.best_overlap && result.best_area < best.best_area)) {
						best     = result;
						best_ptr = &ordering;
					}
				}
				return {.best_index = best.best_index, .entries = *best_ptr};
			}

			SplitOutput<Id> split(std::vector<Entry<Id>> &entries, size_t min_entries) {

				auto best_ordenation = get_best_ordenation(entries, min_entries).entries;

				size_t split_index = find_best_split_intersection(best_ordenation, min_entries).best_index;

				std::vector<std::reference_wrapper<Entry<Id>>> right;
				std::vector<std::reference_wrapper<Entry<Id>>> left;

				for (size_t i = 0; i < best_ordenation.size(); i++) {
					if (i < split_index) {
						left.push_back(best_ordenation[i]);
					} else {
						right.push_back(best_ordenation[i]);
					}
				}

				return {.left = left, .right = right};
			}
	};

} // namespace Karkinolution::Terrain::Trees::RTree

// ============================================================
// RStarTree
// ============================================================

namespace Karkinolution::Terrain::Trees::RTree {

	template <typename Id> class RStarTree {
		public:

			static constexpr size_t MAX_ENTRIES                  = 8;
			static constexpr size_t MIN_ENTRIES                  = 3;
			static constexpr size_t MIN_P_ENLARGEMENT_CANDITATES = 32;

			RStarTree();

			void insert(Id id, const Box2D &box, bool already_reinserted = false);

			std::vector<Id> find(const Box2D &box) const;

			bool remove(Id id);
			bool exists(Id id) const;

			std::vector<Id> get_all_ids() const;
			int             size() const;
			void            clear();

			const Node<Id> &root() const {
				return *root_.get();
			}

		private:

			std::unique_ptr<Node<Id>> root_;
			Motor<Id>                 motor;

			void get_all_ids(std::vector<Id> &ids, const Node<Id> &node) const;

			void size(int &count, const Node<Id> &node) const;

			void split(Node<Id> &leaf, Node<Id>* parent);

			std::optional<std::reference_wrapper<Entry<Id>>> split_root(Node<Id>                &old_root,
																		std::optional<Node<Id>*> target = std::nullopt);

			std::vector<Id> find(const Box2D &box, const std::vector<Entry<Id>> &entries, std::vector<Id> &ids) const;

			_Internal_FindSoilPieceOutput find_node(Id id, std::vector<std::reference_wrapper<Node<Id>>> &path);

			void
			insert_entry(Entry<Id> entry, std::vector<std::reference_wrapper<Node<Id>>> path, bool already_reinserted);

			size_t choose_by_enlargement(Node<Id> &node, const Box2D &box);

			size_t choose_by_overlap(Node<Id> &node, const Box2D &box);

			void choose_leaf(std::vector<std::reference_wrapper<Node<Id>>> &nodes, const Box2D &box);

			void reinsert_orphan(Entry<Id> entry, size_t depth);

			void
			choose_node_at_depth(std::vector<std::reference_wrapper<Node<Id>>> &nodes, const Box2D &box, size_t depth);

			void refresh_mbrs(Node<Id> &node);
			void refresh_path_mbrs(std::vector<std::reference_wrapper<Node<Id>>> &path);

			FindSoilPieceOutput<Id> find(Id id);

			bool   exists_impl(const Node<Id> &node, Id id) const;
			size_t leaf_depth() const;

			// ============================================================
			// RStarTree implementation
			// ============================================================
	};

	template <typename Id>
	RStarTree<Id>::RStarTree()
		: root_(std::make_unique<Node<Id>>(Node<Id>{.type = NodeType::LEAF, .box = std::nullopt, .entries = {}})) {}

	template <typename Id> size_t RStarTree<Id>::choose_by_enlargement(Node<Id> &node, const Box2D &box) {

		size_t best_index = 0;

		double best_enlargement = Box2DMotor::enlargement(node.entries[0].box, box);

		double best_area = node.entries[0].box.area();

		for (size_t i = 1; i < node.entries.size(); i++) {
			const Box2D &entry_box = node.entries[i].box;

			const double current_enlargement = Box2DMotor::enlargement(entry_box, box);

			const double current_area = entry_box.area();

			if (current_enlargement < best_enlargement
				|| (current_enlargement == best_enlargement && current_area < best_area)) {

				best_enlargement = current_enlargement;
				best_area        = current_area;
				best_index       = i;
			}
		}

		return best_index;
	}

	template <typename Id> size_t RStarTree<Id>::choose_by_overlap(Node<Id> &node, const Box2D &box) {

		auto &node_children      = node.entries;
		auto  node_children_size = node_children.size();

		std::vector<std::reference_wrapper<Entry<Id>>> entries;
		entries.reserve(node_children_size);

		std::vector<double> enlargement_list;
		enlargement_list.reserve(node_children_size);

		for (auto &entry : node_children) {
			entries.push_back(entry);
			enlargement_list.push_back(Box2DMotor::enlargement(entry.box, box));
		}

		std::vector<size_t> indices(entries.size());

		std::iota(indices.begin(), indices.end(), 0);

		std::sort(indices.begin(), indices.end(), [&](size_t a, size_t b) {
			return enlargement_list[a] < enlargement_list[b];
		});

		size_t best_index   = 0;
		double best_overlap = std::numeric_limits<double>::max();

		for (size_t k = 0; k < MIN_P_ENLARGEMENT_CANDITATES && k < indices.size(); k++) {

			size_t j = indices[k];

			const auto box_expanded = Box2DMotor::combine(node_children[j].box, box);

			double current_overlap = 0;
			double new_overlap     = 0;

			for (size_t i = 0; i < node_children_size; i++) {

				if (i == j) {
					continue;
				}

				current_overlap += Box2DMotor::overlap_area(entries[j].get().box, node_children[i].box);

				new_overlap += Box2DMotor::overlap_area(box_expanded, node_children[i].box);
			}

			const double delta_overlap = new_overlap - current_overlap;

			if (delta_overlap < best_overlap) {
				best_index   = j;
				best_overlap = delta_overlap;
			}
		}

		return best_index;
	}

	template <typename Id> size_t RStarTree<Id>::leaf_depth() const {
		size_t          depth = 0;
		const Node<Id>* node  = root_.get();

		while (node->type != NodeType::LEAF) {
			node = std::get<std::unique_ptr<Node<Id>>>(node->entries[0].content).get();
			++depth;
		}
		return depth;
	}

	template <typename Id>
	void RStarTree<Id>::choose_leaf(std::vector<std::reference_wrapper<Node<Id>>> &nodes, const Box2D &box) {

		auto &last_node = nodes.back().get();

		if (last_node.type == NodeType::LEAF) {
			return;
		}

		bool children_are_leaves = false;

		if (std::holds_alternative<std::unique_ptr<Node<Id>>>(last_node.entries[0].content)) {

			auto &first_child = *std::get<std::unique_ptr<Node<Id>>>(last_node.entries[0].content);

			children_are_leaves = first_child.type == NodeType::LEAF;
		}

		size_t best_index =
			children_are_leaves ? choose_by_overlap(last_node, box) : choose_by_enlargement(last_node, box);

		Node<Id> &child = *std::get<std::unique_ptr<Node<Id>>>(last_node.entries[best_index].content);

		nodes.push_back(child);

		choose_leaf(nodes, box);
	}

	template <typename Id> void RStarTree<Id>::split(Node<Id> &node, Node<Id>* parent) {

		const NodeType node_type = node.type;

		auto split_output = motor.split(node.entries, MIN_ENTRIES);

		std::vector<Entry<Id>> left_entries;
		std::vector<Entry<Id>> right_entries;

		left_entries.reserve(split_output.left.size());
		right_entries.reserve(split_output.right.size());

		for (auto entry : split_output.left) {
			left_entries.push_back(std::move(entry.get()));
		}

		for (auto entry : split_output.right) {
			right_entries.push_back(std::move(entry.get()));
		}

		node.type    = node_type;
		node.entries = std::move(left_entries);

		if (node.entries.empty()) {
			node.box = std::nullopt;
		} else {
			node.box = motor.calculate_mbr(node.entries, 0, node.entries.size());
		}

		auto right_node = std::make_unique<Node<Id>>();

		right_node->type    = node_type;
		right_node->entries = std::move(right_entries);
		right_node->box     = motor.calculate_mbr(right_node->entries, 0, right_node->entries.size());

		bool found = false;

		for (auto &entry : parent->entries) {

			if (std::holds_alternative<std::unique_ptr<Node<Id>>>(entry.content)) {

				auto &child = std::get<std::unique_ptr<Node<Id>>>(entry.content);

				if (child.get() == &node) {

					entry.box = node.box.value();

					found = true;
					break;
				}
			}
		}

		if (!found) {
			throw KShared::Errors::SimulationError("Node must be in parent");
		}

		parent->entries.push_back(Entry<Id>{.box = right_node->box.value(), .content = std::move(right_node)});
	}

	template <typename Id>
	std::optional<std::reference_wrapper<Entry<Id>>> RStarTree<Id>::split_root(Node<Id>                &old_root,
																			   std::optional<Node<Id>*> target) {

		const NodeType node_type = old_root.type;

		auto split_output = motor.split(old_root.entries, MIN_ENTRIES);

		std::optional<SplitRootOutput> output = std::nullopt;

		if (target.has_value()) {
			for (const auto &entry : split_output.left) {
				if (std::holds_alternative<std::unique_ptr<Node<Id>>>(entry.get().content)) {
					output = SplitRootOutput::LEFT;
				}
			}

			for (const auto &entry : split_output.right) {
				if (std::holds_alternative<std::unique_ptr<Node<Id>>>(entry.get().content)) {
					output = SplitRootOutput::RIGHT;
				}
			}
		}

		std::vector<Entry<Id>> left_entries;
		std::vector<Entry<Id>> right_entries;

		left_entries.reserve(split_output.left.size());
		right_entries.reserve(split_output.right.size());

		for (auto entry : split_output.left) {
			left_entries.push_back(std::move(entry.get()));
		}

		for (auto entry : split_output.right) {
			right_entries.push_back(std::move(entry.get()));
		}

		auto left_node = std::make_unique<Node<Id>>();

		left_node->type    = node_type;
		left_node->entries = std::move(left_entries);
		left_node->box     = motor.calculate_mbr(left_node->entries, 0, left_node->entries.size());

		auto right_node = std::make_unique<Node<Id>>();

		right_node->type    = node_type;
		right_node->entries = std::move(right_entries);
		right_node->box     = motor.calculate_mbr(right_node->entries, 0, right_node->entries.size());

		// Keep the existing root object alive.
		old_root.type = NodeType::INTERNAL;
		old_root.entries.clear();

		old_root.entries.push_back(Entry<Id>{.box = left_node->box.value(), .content = std::move(left_node)});

		old_root.entries.push_back(Entry<Id>{.box = right_node->box.value(), .content = std::move(right_node)});

		old_root.box = motor.calculate_mbr(old_root.entries, 0, old_root.entries.size());

		if (!target.has_value()) {
			return std::nullopt;
		}

		if (output == SplitRootOutput::LEFT) {
			return std::ref(old_root.entries[0]);
		} else {
			return std::ref(old_root.entries[1]);
		}
	}

	template <typename Id>
	void RStarTree<Id>::insert_entry(Entry<Id>                                     entry,
									 std::vector<std::reference_wrapper<Node<Id>>> path,
									 bool                                          already_reinserted) {

		auto &leaf = path.back().get();

		size_t path_size = path.size();

		std::vector<OrphanEntry<Id>> removed_entries;

		leaf.entries.push_back(std::move(entry));

		size_t size = leaf.entries.size();

		if (size > MAX_ENTRIES) {
			if (already_reinserted) {
				if (path_size > 1) {
					auto &parent = path[path_size - 2].get();
					split(leaf, &parent);
				} else {
					split_root(leaf, std::nullopt);
				}
			} else {
				auto node_center = motor.calculate_mbr(leaf.entries, 0, size).center();

				std::vector<size_t> ordered_indices(size);

				std::iota(ordered_indices.begin(), ordered_indices.end(), 0);

				std::ranges::sort(ordered_indices, [&](size_t a, size_t b) {
					return leaf.entries[a].box.center().distance_squared_to(node_center)
						> leaf.entries[b].box.center().distance_squared_to(node_center);
				});

				size_t count_to_remove = std::round(0.3f * MAX_ENTRIES);

				std::vector<size_t> indices_to_remove(ordered_indices.begin(),
													  ordered_indices.begin() + count_to_remove);

				std::ranges::sort(indices_to_remove, std::greater<>());

				for (size_t idx : indices_to_remove) {
					removed_entries.push_back(OrphanEntry{std::move(leaf.entries[idx]), path.size() - 1});

					leaf.entries.erase(leaf.entries.begin() + idx);
				}

				leaf.box = motor.calculate_mbr(leaf.entries, 0, leaf.entries.size());
			}
		}

		if (path.size() > 1) {
			for (size_t i = path.size() - 2; i > 0; i--) {

				auto &node = path[i].get();

				if (node.entries.size() > MAX_ENTRIES) {
					auto &parent = path[i - 1].get();
					split(node, &parent);
				}
			}
		}
		const size_t depth_when_removed = path_size - 1;
		for (auto &e : removed_entries) {
			const size_t shift = leaf_depth() - depth_when_removed;
			reinsert_orphan(std::move(e.entry), e.depth + shift);
		}

		if (root_->entries.size() > MAX_ENTRIES) {
			auto entry = split_root(*root_, &path[1].get());

			auto &split_entry = entry->get();

			auto* split_node = std::get<std::unique_ptr<Node<Id>>>(split_entry.content).get();

			path.insert(path.begin() + 1, *split_node);
		}


		refresh_path_mbrs(path);
	}

	template <typename Id> void RStarTree<Id>::insert(Id id, const Box2D &box, bool already_reinserted) {

		std::vector<std::reference_wrapper<Node<Id>>> path{*root_};

		choose_leaf(path, box);

		insert_entry(Entry<Id>{.box = box, .content = id}, std::move(path), already_reinserted);
	}

	template <typename Id> void RStarTree<Id>::reinsert_orphan(Entry<Id> entry, size_t depth) {

		std::vector<std::reference_wrapper<Node<Id>>> path{*root_};

		choose_node_at_depth(path, entry.box, depth);

		insert_entry(std::move(entry), std::move(path), true);
	}

	template <typename Id>
	void RStarTree<Id>::choose_node_at_depth(std::vector<std::reference_wrapper<Node<Id>>> &nodes,
											 const Box2D                                   &box,
											 size_t                                         depth) {

		while (nodes.size() - 1 < depth) {
			Node<Id> &node = nodes.back().get();

			bool children_are_leaves = false;

			if (!node.entries.empty() && std::holds_alternative<std::unique_ptr<Node<Id>>>(node.entries[0].content)) {

				const auto &first_child = *std::get<std::unique_ptr<Node<Id>>>(node.entries[0].content);

				children_are_leaves = first_child.type == NodeType::LEAF;
			}

			size_t best_index = children_are_leaves ? choose_by_overlap(node, box) : choose_by_enlargement(node, box);

			nodes.push_back(*std::get<std::unique_ptr<Node<Id>>>(node.entries[best_index].content));
		}
	}

	template <typename Id> void RStarTree<Id>::refresh_mbrs(Node<Id> &node) {

		if (node.entries.empty()) {
			node.box = std::nullopt;
			return;
		}

		node.box = motor.calculate_mbr(node.entries, 0, node.entries.size());
	}

	template <typename Id> void RStarTree<Id>::refresh_path_mbrs(std::vector<std::reference_wrapper<Node<Id>>> &path) {
		if (path.empty()) {
			return;
		}

		for (size_t i = path.size(); i-- > 0;) {
			Node<Id> &node = path[i].get();

			refresh_mbrs(node);
			if (i == 0) {
				continue;
			}

			Node<Id> &parent = path[i - 1].get();

			for (auto &entry : parent.entries) {
				if (std::holds_alternative<std::unique_ptr<Node<Id>>>(entry.content)
					&& std::get<std::unique_ptr<Node<Id>>>(entry.content).get() == &node) {

					if (node.box.has_value()) {
						entry.box = node.box.value();
					}
					break;
				}
			}
		}
	}

	template <typename Id> std::vector<Id> RStarTree<Id>::find(const Box2D &box) const {

		std::vector<Id> ids;

		for (const auto &entry : root_->entries) {
			if (Box2DMotor::intersect(box, entry.box)) {

				if (std::holds_alternative<Id>(entry.content)) {

					ids.push_back(std::get<Id>(entry.content));

				} else {
					find(box, std::get<std::unique_ptr<Node<Id>>>(entry.content)->entries, ids);
				}
			}
		}

		return ids;
	}

	template <typename Id>
	std::vector<Id>
	RStarTree<Id>::find(const Box2D &box, const std::vector<Entry<Id>> &entries, std::vector<Id> &ids) const {

		for (const auto &entry : entries) {
			if (Box2DMotor::intersect(box, entry.box)) {

				if (std::holds_alternative<Id>(entry.content)) {

					ids.push_back(std::get<Id>(entry.content));

				} else {
					find(box, std::get<std::unique_ptr<Node<Id>>>(entry.content)->entries, ids);
				}
			}
		}
		return ids;
	}

	template <typename Id> FindSoilPieceOutput<Id> RStarTree<Id>::find(Id id) {
		std::vector<std::reference_wrapper<Node<Id>>> path{*root_};

		auto output = find_node(id, path);

		return {.path = path, .index = output.index, .found = output.found};
	}

	template <typename Id>
	_Internal_FindSoilPieceOutput RStarTree<Id>::find_node(Id id, std::vector<std::reference_wrapper<Node<Id>>> &path) {

		for (size_t i = 0; i < path.back().get().entries.size(); i++) {

			auto &entry = path.back().get().entries[i];

			if (std::holds_alternative<Id>(entry.content)) {

				if (std::get<Id>(entry.content) == id) {

					return {.found = true, .index = i};
				}

			} else {
				auto &node = *std::get<std::unique_ptr<Node<Id>>>(entry.content);

				path.push_back(node);

				auto output = find_node(id, path);

				if (output.found) {
					return {.found = true, .index = output.index};
				}

				path.erase(path.end() - 1);
			}
		}

		return {.found = false};
	}

	template <typename Id> bool RStarTree<Id>::remove(Id id) {

		auto find_output = find(id);

		if (!find_output.found) {
			return false;
		}

		auto &path = find_output.path;

		auto &path_entries = path.back().get().entries;

		std::vector<OrphanEntry<Id>> orphaned_entries;

		path_entries.erase(path_entries.begin() + find_output.index.value());

		for (size_t i = path.size() - 1; i > 0; i--) {

			auto &node   = path[i].get();
			auto &parent = path[i - 1].get();

			const auto node_size = node.entries.size();

			if (node_size < MIN_ENTRIES) {

				for (size_t n_i = node_size; n_i-- > 0;) {

					orphaned_entries.push_back(OrphanEntry{.entry = std::move(node.entries[n_i]), .depth = i});

					node.entries.erase(node.entries.begin() + n_i);
				}

				for (size_t p_i = parent.entries.size(); p_i-- > 0;) {

					if (std::holds_alternative<std::unique_ptr<Node<Id>>>(parent.entries[p_i].content)
						&& &*std::get<std::unique_ptr<Node<Id>>>(parent.entries[p_i].content) == &node) {

						parent.entries.erase(parent.entries.begin() + p_i);

						break;
					}
				}

				refresh_mbrs(parent);

			} else {

				refresh_mbrs(node);
			}
		}

		/*
		 * The root was not part of the upward loop.
		 * Refresh it while `path` is still irrelevant to structural
		 * changes.
		 */
		refresh_mbrs(*root_);

		/*
		 * Every orphan insertion creates its own path from the
		 * current root, so the old removal path is never reused
		 * after structural changes.
		 */
		for (auto &entry : orphaned_entries) {

			if (std::holds_alternative<Id>(entry.entry.content)) {

				insert(std::get<Id>(entry.entry.content), entry.entry.box, false);

			} else {

				reinsert_orphan(std::move(entry.entry), entry.depth);
			}
		}

		/*
		 * Collapse a root with a single child, but keep the root
		 * object itself alive.
		 */
		if (root_->entries.size() == 1
			&& std::holds_alternative<std::unique_ptr<Node<Id>>>(root_->entries.back().content)) {

			auto new_root = std::move(std::get<std::unique_ptr<Node<Id>>>(root_->entries.back().content));

			root_->type    = new_root->type;
			root_->box     = new_root->box;
			root_->entries = std::move(new_root->entries);
		}

		return true;
	}

	template <typename Id> bool RStarTree<Id>::exists(Id id) const {

		return exists_impl(*root_, id);
	}

	template <typename Id> bool RStarTree<Id>::exists_impl(const Node<Id> &node, Id id) const {

		for (const auto &entry : node.entries) {
			if (std::holds_alternative<Id>(entry.content)) {

				if (std::get<Id>(entry.content) == id) {
					return true;
				}

			} else {
				const auto &child = *std::get<std::unique_ptr<Node<Id>>>(entry.content);

				if (exists_impl(child, id)) {
					return true;
				}
			}
		}

		return false;
	}

	template <typename Id> void RStarTree<Id>::clear() {
		root_->box = Box2D{Vec2{0.0, 0.0}, Vec2{0.0, 0.0}};
		root_->entries.clear();
		root_->type = NodeType::LEAF;
	}

	template <typename Id> std::vector<Id> RStarTree<Id>::get_all_ids() const {
		std::vector<Id> ids;

		get_all_ids(ids, root());
		return ids;
	}

	template <typename Id> int RStarTree<Id>::size() const {
		int count = 0;
		size(count, root());
		return count;
	}

	template <typename Id> void RStarTree<Id>::size(int &count, const Node<Id> &node) const {
		if (node.type == NodeType::LEAF) {
			count += node.entries.size();
		} else {
			for (const Entry<Id> &entry : node.entries) {
				assert(std::holds_alternative<std::unique_ptr<Node<Id>>>(entry.content));
				size(count, *std::get<std::unique_ptr<Node<Id>>>(entry.content));
			}
		}
	}

	template <typename Id> void RStarTree<Id>::get_all_ids(std::vector<Id> &ids, const Node<Id> &node) const {

		if (node.type == NodeType::LEAF) {
			for (const Entry<Id> &entry : node.entries) {
				ids.push_back(std::get<Id>(entry.content));
			}
		} else {
			for (const Entry<Id> &entry : node.entries) {
				assert(std::holds_alternative<std::unique_ptr<Node<Id>>>(entry.content));
				get_all_ids(ids, *std::get<std::unique_ptr<Node<Id>>>(entry.content));
			}
		}
	}
} // namespace Karkinolution::Terrain::Trees::RTree
