#pragma once

#include "graph_project/Types.hpp"

enum class EditorTool { SelectMove, AddVertex, AddEdge, PickSource, PickTarget };
enum class SelectionKind { None, Vertex, Edge };
enum class PathMethod { Bfs, Dijkstra };
enum class DemoKind { Coloring, WeightedTriangle, ParallelEdges, CityNetwork };

struct Selection {
    SelectionKind kind = SelectionKind::None;
    std::uint32_t id = 0;
};
