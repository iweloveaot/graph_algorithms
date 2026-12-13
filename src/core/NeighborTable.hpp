#pragma once

#include <cstddef>

#include "graph_project/DynamicArray.hpp"
#include "graph_project/Types.hpp"

struct NeighborTable {
    struct Range {
        std::size_t start = 0;
        std::size_t count = 0;
    };

    // All neighbors are stored in one array. Each vertex ID selects its own range.
    DynamicArray<VertexId> neighbors;
    DynamicArray<Range> ranges;
};
