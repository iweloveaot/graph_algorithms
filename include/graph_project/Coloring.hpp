#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "graph_project/DynamicArray.hpp"
#include "graph_project/Graph.hpp"
#include "graph_project/Types.hpp"

enum class ColoringMethod {
    FirstFitById,
    FirstFitByDegree,
    Dsatur
};

struct ColoringResult {
    // Indexed by vertex ID. Slot 0 and deleted vertices have color noColor.
    DynamicArray<ColorId> colors;
    std::uint32_t colorCount = 0;

    std::optional<ColorId> colorOf(VertexId vertex) const;
};

template<class TWeight>
std::expected<ColoringResult, CoreError> colorGraph(const Graph<TWeight>& graph, ColoringMethod method);

#include "Coloring.tpp"
