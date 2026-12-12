#pragma once
#include <karkinolution/terrain/rtree/box.hpp>
#include <karkinolution/terrain/soil/soil.hpp>

namespace Karkinolution::Terrain::Trees::RTree {
	enum class NodeType : uint8_t {
		LEAF,
		INTERNAL
	};

	template <typename IdType> struct Node;

	template <typename IdType> struct Entry {
			Box2D                                               box;
			std::variant<IdType, std::unique_ptr<Node<IdType>>> content;
	};

	template <typename IdType> struct Node {
			NodeType                   type;
			std::optional<Box2D>       box;
			std::vector<Entry<IdType>> entries;
	};
} // namespace Karkinolution::Terrain::Trees::RTree
