#pragma once

#include "app/aliases.hpp"
#include "app/graphics/drawer.hpp"
#include "app/world_types.hpp"
#include "opsiamethystos/math/geometry/geometry.hpp"

#include <memory>
#include <string>
#include <vector>

namespace KApp::Tabs::Creatures {

	class CreaturesTabViewer {
		private:

			std::shared_ptr<Component>  sprite_board_component_;
			std::shared_ptr<Component>  table_component_;
			std::shared_ptr<Component>  details_table_component_;
			std::shared_ptr<Component>  id_input_component_;
			Graphics::CreatureSpriteMap creature_sprites_;
			std::vector<Creature>       current_world_creatures_;

			void                              update_details(const std::string &entered_id);
			static std::shared_ptr<Component> make_table(float                              width,
														 float                              height,
														 std::vector<std::string>           headers,
														 std::vector<Math::Geometry::Width> column_widths);

		public:

			CreaturesTabViewer();

			[[nodiscard]] Panel create_panel() const;
			void                run(const std::vector<Creature> &creatures);
	};

} // namespace KApp::Tabs::Creatures
