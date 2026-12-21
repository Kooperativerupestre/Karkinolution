#pragma once

#include "opsiamethystos/graphics/panel/components/board.hpp"
#include "opsiamethystos/graphics/panel/components/identity.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/button.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/circle.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/circle_label.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/drop_box.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/label.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/line.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/list_box.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/rectangle.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/text.hpp"
#include "opsiamethystos/graphics/panel/components/low_level/text_input.hpp"
#include "opsiamethystos/graphics/panel/components/medium_level/console.hpp"
#include "opsiamethystos/graphics/panel/components/medium_level/grid.hpp"
#include "opsiamethystos/graphics/panel/components/medium_level/table.hpp"
#include "opsiamethystos/graphics/panel/layout/layout.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"

#include <algorithm>
#include <concepts>
#include <type_traits>
#include <typeindex>
#include <utility>
#include <variant>

namespace Opsiamethystos::Graphics::Panel {
	class Panel;
} // namespace Opsiamethystos::Graphics::Panel

namespace Opsiamethystos {
	namespace Graphics {
		namespace Panel {
			namespace Components {

				using AllComponents = std::variant<LowLevel::Button::RectangleButton,
												   Board,
												   LowLevel::Circle,
												   LowLevel::CircleLabel,
												   LowLevel::Line,
												   LowLevel::Rectangle,
												   LowLevel::RectangleLabel,
												   LowLevel::Text,
												   LowLevel::TextInput,
												   LowLevel::ListBox,
												   LowLevel::DropBox,
												   MediumLevel::Grid,
												   MediumLevel::Table,
												   MediumLevel::Console>;
				using Bound         = std::variant<Math::Geometry::Circle, Math::Geometry::Rectangle>;

				// Type-erased wrapper around every concrete component. It implements
				// Layout::Participant, so a component can be placed in a layout declaration directly.
				class Component : public Layout::Participant {
					private:

						AllComponents data_;

						// Slot mutation is centralized here so the panel cannot update the index
						// without updating the component, or vice versa. Components that do not
						// accept rectangular layout slots fail instead of being silently mutated.
						bool set_slot(const Math::Geometry::Rectangle &slot) {
							return std::visit(
								[&slot](auto &component) {
									if constexpr (requires { component.set_slot(slot); }) {
										return component.set_slot(slot);
									} else {
										return false;
									}
								},
								data_);
						}

						friend class Opsiamethystos::Graphics::Panel::Panel;

					public:

						explicit Component(AllComponents data)
							: data_(std::move(data)) {}

						[[nodiscard]]
						ComponentId get_id() const {
							return std::visit(
								[](const auto &component) {
									return component.get_id();
								},
								data_);
						}

						[[nodiscard]]
						Layout::Size preferred_size() const override {
							return std::visit(
								[](const auto &bound) -> Layout::Size {
									if constexpr (std::same_as<std::remove_cvref_t<decltype(bound)>,
															   Math::Geometry::Circle>) {
										const double diameter = static_cast<double>(bound.radius.value()) * 2.0;
										return {diameter, diameter};
									} else {
										return {static_cast<double>(bound.width.value()),
												static_cast<double>(bound.height.value())};
									}
								},
								get_current_bounds());
						}

						[[nodiscard]]
						ComponentId layout_id() const override {
							return get_id();
						}

						[[nodiscard]]
						Bound get_bounds() const {
							return std::visit(
								[](const auto &component) -> Bound {
									using Bounds = std::remove_cvref_t<decltype(component.get_bounds())>;
									return Bound{std::in_place_type<Bounds>, component.get_bounds()};
								},
								data_);
						}

						// Some components, notably Text, have a measured current shape inside
						// a larger indexed/layout bound. Consumers use this for exact rendering
						// or hit testing without weakening the stable outer bound.
						[[nodiscard]]
						Bound get_current_bounds() const {
							return std::visit(
								[](const auto &component) -> Bound {
									if constexpr (requires { component.get_current_bounds(); }) {
										using Bounds = std::remove_cvref_t<decltype(component.get_current_bounds())>;
										return Bound{std::in_place_type<Bounds>, component.get_current_bounds()};
									} else {
										using Bounds = std::remove_cvref_t<decltype(component.get_bounds())>;
										return Bound{std::in_place_type<Bounds>, component.get_bounds()};
									}
								},
								data_);
						}

						// The quadtree is intentionally rectangular. A circle therefore contributes
						// its conservative AABB; exact circle/rectangle intersection is checked by
						// Panel after the broad-phase query.
						[[nodiscard]] Math::Geometry::Rectangle get_index_bounds() const {
							return std::visit(
								[](const auto &component) -> Math::Geometry::Rectangle {
									using Bounds = std::remove_cvref_t<decltype(component.get_bounds())>;
									if constexpr (std::same_as<Bounds, Math::Geometry::Circle>) {
										const auto   circle = component.get_bounds();
										const double diameter =
											std::max(1e-6, static_cast<double>(circle.radius.value()) * 2.0);
										return {circle.position,
												Math::Geometry::Width{diameter},
												Math::Geometry::Height{diameter}};
									} else {
										return component.get_bounds();
									}
								},
								data_);
						}

						[[nodiscard]]
						std::type_index get_bound_type() const {
							return std::visit(
								[](const auto &component) {
									return std::type_index(
										typeid(std::remove_cvref_t<decltype(component.get_bounds())>));
								},
								data_);
						}

						// Rendering code receives the closed variant read-only. Mutation remains
						// private so Panel can preserve component/index consistency.
						[[nodiscard]]
						const AllComponents &get_data() const noexcept {
							return data_;
						}

						[[nodiscard]]
						AllComponents &get_data() noexcept {
							return data_;
						}
				};
			} // namespace Components
		} // namespace Panel
	} // namespace Graphics
} // namespace Opsiamethystos
