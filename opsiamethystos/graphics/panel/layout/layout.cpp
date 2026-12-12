#include "opsiamethystos/graphics/panel/layout/layout.hpp"

#include <algorithm>
#include <cmath>
#include <memory>
#include <stdexcept>
#include <unordered_set>

namespace Opsiamethystos {
	namespace Graphics {
		namespace Panel {
			namespace Layout {
				namespace {
					// Math::Geometry::Width and Height reject non-positive values. The layout
					// therefore keeps a minimum slot extent so that an over-constrained
					// panel can still return valid rectangles; overflowed reports that
					// the requested arrangement could not fit without this safeguard.
					constexpr double minimum_extent = 1.0;

					struct AxisBox {
							double start;
							double end;
					};

					// Padding can make an inner axis empty or inverted. Clamp its center
					// into the parent axis and preserve the minimum representable extent.
					AxisBox clamp_axis(const AxisBox axis, const AxisBox boundary, bool &overflowed) {
						const double available = axis.end - axis.start;
						if (available >= minimum_extent) {
							return axis;
						}

						overflowed          = true;
						const double center = std::clamp((axis.start + axis.end) / 2.0,
														 boundary.start + minimum_extent / 2.0,
														 boundary.end - minimum_extent / 2.0);
						return {center - minimum_extent / 2.0, center + minimum_extent / 2.0};
					}

					// Slots are clamped independently on each axis. This preserves the
					// no-shrink policy for fixed/content children while guaranteeing that
					// every assignment remains contained by its parent.
					AxisBox clamp_slot(AxisBox slot, const AxisBox container, bool &overflowed) {
						const double available = container.end - container.start;
						if (available < minimum_extent) {
							return clamp_axis(container, container, overflowed);
						}

						if (slot.end <= container.start || slot.start >= container.end) {
							overflowed = true;
							return {container.start, container.start + minimum_extent};
						}

						if (slot.start < container.start) {
							const double extent = std::min(slot.end - slot.start, available);
							slot.start          = container.start;
							slot.end            = container.start + extent;
							overflowed          = true;
						}
						if (slot.end > container.end) {
							const double extent = std::min(slot.end - slot.start, available);
							slot.end            = container.end;
							slot.start          = container.end - extent;
							overflowed          = true;
						}

						if (slot.end - slot.start < minimum_extent) {
							overflowed = true;
							return {slot.start, std::min(slot.start + minimum_extent, container.end)};
						}
						return slot;
					}

					Size measure_node(const Node &node);

					// The size a child asks for. Only Content children carry a minimum, which turns
					// the measurement into a floor so changing content does not move its neighbours.
					Size measure_child(const Child &child) {
						Size measured = child.node ? measure_node(*child.node) : Size{};
						if (const auto* content = std::get_if<Content>(&child.policy)) {
							measured.width  = std::max(measured.width, content->minimum.width);
							measured.height = std::max(measured.height, content->minimum.height);
						}
						return measured;
					}

					// Container measurements are computed bottom-up so nested content nodes
					// receive a valid cross-axis extent during the top-down layout pass.
					Size measure_node(const Node &node) {
						return std::visit(
							[](const auto &value) -> Size {
								using Value = std::remove_cvref_t<decltype(value)>;
								if constexpr (std::same_as<Value, Leaf>) {
									return value.measure ? value.measure() : Size{};
								} else {
									Size size{};
									for (const auto &child : value.children) {
										const auto child_size = measure_child(child);
										if (value.direction == Direction::HORIZONTAL) {
											size.width += child_size.width;
											size.height = std::max(size.height, child_size.height);
										} else {
											size.width = std::max(size.width, child_size.width);
											size.height += child_size.height;
										}
									}
									const auto spacing = value.spacing
										* static_cast<double>(value.children.empty() ? 0 : value.children.size() - 1);
									if (value.direction == Direction::HORIZONTAL) {
										size.width += spacing + value.padding.left + value.padding.right;
										size.height += value.padding.top + value.padding.floor;
									} else {
										size.width += value.padding.left + value.padding.right;
										size.height += spacing + value.padding.top + value.padding.floor;
									}
									return size;
								}
							},
							node.value);
					}

					void append_node(const Node &node, const Edges &box, LayoutResult &result);

					// Stack arrangement is a two-step calculation:
					// 1. resolve mandatory extents and total spacing;
					// 2. distribute the remaining main-axis space by fill weight.
					// Keeping these steps separate makes fixed/content children stable
					// when the container is too small.
					void append_stack(const Stack &stack, const Edges &box, LayoutResult &result) {
						const Edges inner_edges{box.left + stack.padding.left,
												box.top + stack.padding.top,
												box.right - stack.padding.right,
												box.floor - stack.padding.floor};
						// Swapping which edge pair is called main/cross lets VStack and
						// HStack share all policy, spacing, and clamping logic.
						const bool    vertical = stack.direction == Direction::VERTICAL;
						const AxisBox main{vertical ? inner_edges.top : inner_edges.left,
										   vertical ? inner_edges.floor : inner_edges.right};
						const AxisBox cross{vertical ? inner_edges.left : inner_edges.top,
											vertical ? inner_edges.right : inner_edges.floor};
						const AxisBox boundary{vertical ? box.top : box.left, vertical ? box.floor : box.right};
						const AxisBox main_box = clamp_axis(main, boundary, result.overflowed);
						const AxisBox cross_box =
							clamp_axis(cross,
									   {vertical ? box.left : box.top, vertical ? box.right : box.floor},
									   result.overflowed);
						const double available = main_box.end - main_box.start;

						std::vector<double> extents(stack.children.size());
						double              fixed_total = 0.0;
						double              fill_weight = 0.0;
						for (std::size_t index = 0; index < stack.children.size(); ++index) {
							const auto &child = stack.children[index];
							std::visit(
								[&](const auto &policy) {
									using Policy = std::remove_cvref_t<decltype(policy)>;
									if constexpr (std::same_as<Policy, Fixed>) {
										extents[index] = std::max(minimum_extent, policy.extent);
										fixed_total += extents[index];
									} else if constexpr (std::same_as<Policy, Content>) {
										const auto measured = measure_child(child);
										extents[index] =
											std::max(minimum_extent, vertical ? measured.height : measured.width);
										fixed_total += extents[index];
									} else {
										fill_weight += std::max(0.0, policy.weight);
									}
								},
								child.policy);
						}

						const double spacing_total =
							stack.spacing * static_cast<double>(stack.children.empty() ? 0 : stack.children.size() - 1);
						// Negative remaining space is reported as overflow rather than used
						// to shrink fixed/content children. Fill children receive no share
						// when mandatory content already consumed the available space.
						const double remaining = std::max(0.0, available - fixed_total - spacing_total);
						if (fixed_total + spacing_total > available) {
							result.overflowed = true;
						}

						// A proportional split may be fractional. Keeping doubles here avoids
						// gaps caused by per-child integer truncation; pixel snapping, if
						// desired, belongs at the final rendering boundary.
						for (std::size_t index = 0; index < stack.children.size(); ++index) {
							if (const auto* fill = std::get_if<Fill>(&stack.children[index].policy)) {
								extents[index] = fill_weight > 0.0
									? remaining * std::max(0.0, fill->weight) / fill_weight
									: minimum_extent;
							}
						}

						double cursor = main_box.start;
						for (std::size_t index = 0; index < stack.children.size(); ++index) {
							const auto  &child           = stack.children[index];
							const Size   measured        = measure_child(child);
							const double preferred_cross = child.node ? (vertical ? measured.width : measured.height)
																	  : cross_box.end - cross_box.start;
							AxisBox      child_cross     = cross_box;
							// Cross-axis alignment changes only the child box on the secondary
							// axis. Its main-axis extent remains the result of policy resolution.
							if (stack.cross_align != CrossAlign::STRETCH) {
								const double extent = std::min(preferred_cross, cross_box.end - cross_box.start);
								const double offset = stack.cross_align == CrossAlign::START ? 0.0
									: stack.cross_align == CrossAlign::CENTER
									? (cross_box.end - cross_box.start - extent) / 2.0
									: cross_box.end - cross_box.start - extent;
								child_cross         = {cross_box.start + offset, cross_box.start + offset + extent};
							}

							const AxisBox child_main =
								clamp_slot({cursor, cursor + extents[index]}, main_box, result.overflowed);
							const Edges child_box = vertical
								? Edges{child_cross.start, child_main.start, child_cross.end, child_main.end}
								: Edges{child_main.start, child_cross.start, child_main.end, child_cross.end};
							if (child.node) {
								append_node(*child.node, child_box, result);
							}
							cursor += extents[index] + stack.spacing;
						}
					}

					// Recursion passes edges down to containers and collects a flat list
					// at leaves. The panel can later apply that list transactionally.
					void append_node(const Node &node, const Edges &box, LayoutResult &result) {
						std::visit(
							[&](const auto &value) {
								using Value = std::remove_cvref_t<decltype(value)>;
								if constexpr (std::same_as<Value, Leaf>) {
									// This is the single edge-to-center conversion point. Keeping it
									// here prevents different layout branches from deriving centers
									// with subtly different rounding or Y-axis rules.
									result.assignments.push_back(
										{value.id,
										 Math::Geometry::Rectangle::from_edges(
											 Math::Geometry::Left{static_cast<float>(box.left)},
											 Math::Geometry::Top{static_cast<float>(box.top)},
											 Math::Geometry::Right{static_cast<float>(box.right)},
											 Math::Geometry::Floor{static_cast<float>(box.floor)})});
								} else {
									append_stack(value, box, result);
								}
							},
							node.value);
					}

					bool is_non_negative(const double value) {
						return std::isfinite(value) && value >= 0.0;
					}

					void validate_policy(const SizePolicy &policy) {
						if (const auto* fixed = std::get_if<Fixed>(&policy);
							fixed != nullptr && !(std::isfinite(fixed->extent) && fixed->extent > 0.0)) {
							throw std::invalid_argument("layout Fixed extent must be finite and greater than zero");
						}
						if (const auto* content = std::get_if<Content>(&policy); content != nullptr
							&& !(is_non_negative(content->minimum.width) && is_non_negative(content->minimum.height))) {
							throw std::invalid_argument("layout Content minimum must be finite and non-negative");
						}
						if (const auto* fill = std::get_if<Fill>(&policy);
							fill != nullptr && !is_non_negative(fill->weight)) {
							throw std::invalid_argument("layout Fill weight must be finite and non-negative");
						}
					}

					void validate_node(const Node &node, std::unordered_set<Components::ComponentId> &seen) {
						if (const auto* leaf = std::get_if<Leaf>(&node.value)) {
							if (!seen.insert(leaf->id).second) {
								throw std::invalid_argument("layout lists the same component in more than one leaf");
							}
							return;
						}

						const auto &stack   = std::get<Stack>(node.value);
						const auto &padding = stack.padding;
						if (!is_non_negative(stack.spacing)) {
							throw std::invalid_argument("layout spacing must be finite and non-negative");
						}
						if (!is_non_negative(padding.left) || !is_non_negative(padding.top)
							|| !is_non_negative(padding.right) || !is_non_negative(padding.floor)) {
							throw std::invalid_argument("layout padding must be finite and non-negative");
						}

						for (const auto &child : stack.children) {
							if (!child.node) {
								throw std::invalid_argument("layout child has no node");
							}
							validate_policy(child.policy);
							validate_node(*child.node, seen);
						}
					}

					Child make_child(const SizePolicy &policy, Node node) {
						validate_policy(policy);
						return {policy, std::make_shared<const Node>(std::move(node))};
					}

					Node
					make_stack(const Direction direction, std::vector<Child> children, const StackOptions &options) {
						Node node{Stack{.direction   = direction,
										.padding     = options.padding,
										.spacing     = options.spacing,
										.cross_align = options.cross_align,
										.children    = std::move(children)}};
						validate(node);
						return node;
					}
				} // namespace

				Node leaf(std::shared_ptr<const Participant> participant) {
					if (!participant) {
						throw std::invalid_argument("layout leaf needs a participant");
					}
					const auto id = participant->layout_id();
					return Node{Leaf{id, [participant = std::move(participant)] {
										 return participant->preferred_size();
									 }}};
				}

				Node leaf(std::shared_ptr<const Participant> participant, const Size size) {
					if (!participant) {
						throw std::invalid_argument("layout leaf needs a participant");
					}
					if (!is_non_negative(size.width) || !is_non_negative(size.height)) {
						throw std::invalid_argument("layout leaf size must be finite and non-negative");
					}
					return Node{Leaf{participant->layout_id(), [size] {
										 return size;
									 }}};
				}

				Child fixed(const double extent, Node node) {
					return make_child(Fixed{extent}, std::move(node));
				}

				Child fixed(const double extent, std::shared_ptr<const Participant> participant) {
					return fixed(extent, leaf(std::move(participant)));
				}

				Child content(Node node, const Size minimum) {
					return make_child(Content{minimum}, std::move(node));
				}

				Child content(std::shared_ptr<const Participant> participant, const Size minimum) {
					return content(leaf(std::move(participant)), minimum);
				}

				Child fill(Node node, const double weight) {
					return make_child(Fill{weight}, std::move(node));
				}

				Child fill(std::shared_ptr<const Participant> participant, const double weight) {
					return fill(leaf(std::move(participant)), weight);
				}

				Node row(std::vector<Child> children, StackOptions options) {
					return make_stack(Direction::HORIZONTAL, std::move(children), options);
				}

				Node column(std::vector<Child> children, StackOptions options) {
					return make_stack(Direction::VERTICAL, std::move(children), options);
				}

				void validate(const Node &root) {
					std::unordered_set<Components::ComponentId> seen;
					validate_node(root, seen);
				}

				LayoutResult layout(const Edges &box, const Node &root) {
					// The result is local state only: identical input trees and boxes
					// always produce identical assignment order and overflow status.
					LayoutResult result;
					append_node(root, box, result);
					return result;
				}
			} // namespace Layout
		} // namespace Panel
	} // namespace Graphics
} // namespace Opsiamethystos
