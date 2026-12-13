#pragma once

#include <cstddef>
#include <expected>
#include <optional>

#include "graph_project/DynamicArray.hpp"
#include "graph_project/Types.hpp"

class Graph;

enum class ColoringMethod {
    FirstFitById,
    FirstFitByDegree,
    Dsatur
};

struct ColoringResult {
    // Indexed by vertex ID. Slot 0 and deleted vertices have color noColor.
    DynamicArray<ColorId> colors;
    std::size_t colorCount = 0;

    std::optional<ColorId> colorOf(VertexId vertex) const;
};

std::expected<ColoringResult, CoreError> colorGraph(const Graph& graph, ColoringMethod method);
