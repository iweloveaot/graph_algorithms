#pragma once

#include <cstdint>

#include "graph_project/DynamicArray.hpp"
#include "graph_project/Types.hpp"

struct NeighborTable {
    struct Range {
        std::uint64_t start = 0;
        std::uint32_t count = 0;
    };

    // All neighbors are stored in one array. Each vertex ID selects its own range.
    DynamicArray<VertexId> neighbors;
    DynamicArray<Range> ranges;
};
