#include "graph_project/Coloring.hpp"

#include <algorithm>
#include <cstdint>

#include "graph_project/Graph.hpp"
#include "NeighborTable.hpp"

struct RecordColoringVertex {
    DynamicArray<VertexId>& vertices;
    std::size_t nextIndex = 0;

    void operator()(VertexId vertex)
    {
        vertices[nextIndex] = vertex;
        ++nextIndex;
    }
};

struct HigherDegreeFirst {
    const NeighborTable& table;

    bool operator()(VertexId left, VertexId right) const
    {
        const std::size_t leftDegree = table.ranges[left].count;
        const std::size_t rightDegree = table.ranges[right].count;
        if (leftDegree != rightDegree) {
            return leftDegree > rightDegree;
        }
        return left < right;
    }
};

static std::expected<void, CoreError> buildNeighborTable(
    const Graph& graph, const DynamicArray<VertexId>& vertices, NeighborTable& table)
{
    const auto rangesReady = table.ranges.resize(graph.vertexSlotCount());
    if (!rangesReady) {
        return rangesReady;
    }

    DynamicArray<std::uint8_t> vertexMarks;
    const auto marksReady = vertexMarks.resize(graph.vertexSlotCount());
    if (!marksReady) {
        return marksReady;
    }

    DynamicArray<VertexId> distinctNeighbors;
    for (std::size_t index = 0; index < vertices.size(); ++index) {
        const VertexId vertex = vertices[index];
        const auto collected = graph.collectDistinctNeighbors(vertex, distinctNeighbors, vertexMarks);
        if (!collected) {
            return collected;
        }

        const std::size_t start = table.neighbors.size();
        for (std::size_t neighborIndex = 0; neighborIndex < distinctNeighbors.size(); ++neighborIndex) {
            const auto added = table.neighbors.pushBack(distinctNeighbors[neighborIndex]);
            if (!added) {
                return added;
            }
        }
        table.ranges[vertex] = NeighborTable::Range{start, distinctNeighbors.size()};
    }
    return {};
}

static std::size_t markNeighborColors(const NeighborTable& table, VertexId vertex,
                                      const DynamicArray<ColorId>& colors, DynamicArray<std::uint8_t>& colorMarks)
{
    const NeighborTable::Range range = table.ranges[vertex];
    std::size_t distinctColors = 0;
    for (std::size_t offset = 0; offset < range.count; ++offset) {
        const VertexId neighbor = table.neighbors[range.start + offset];
        const ColorId color = colors[neighbor];
        if (color != noColor && colorMarks[color] == 0) {
            colorMarks[color] = 1;
            ++distinctColors;
        }
    }
    return distinctColors;
}

static void resetNeighborColors(const NeighborTable& table, VertexId vertex,
                                const DynamicArray<ColorId>& colors, DynamicArray<std::uint8_t>& colorMarks)
{
    const NeighborTable::Range range = table.ranges[vertex];
    for (std::size_t offset = 0; offset < range.count; ++offset) {
        const VertexId neighbor = table.neighbors[range.start + offset];
        const ColorId color = colors[neighbor];
        if (color != noColor) {
            colorMarks[color] = 0;
        }
    }
}

static void assignFirstFreeColor(const NeighborTable& table, VertexId vertex,
                                  ColoringResult& result, DynamicArray<std::uint8_t>& colorMarks)
{
    markNeighborColors(table, vertex, result.colors, colorMarks);

    // With n vertices, the other n - 1 vertices cannot occupy all n colors.
    std::size_t color = 1;
    while (colorMarks[color] != 0) {
        ++color;
    }

    resetNeighborColors(table, vertex, result.colors, colorMarks);
    result.colors[vertex] = static_cast<ColorId>(color);
    if (color > result.colorCount) {
        result.colorCount = color;
    }
}

static VertexId selectDsaturVertex(const DynamicArray<VertexId>& vertices, const NeighborTable& table,
                                    const DynamicArray<ColorId>& colors, DynamicArray<std::uint8_t>& colorMarks)
{
    VertexId bestVertex = noVertex;
    std::size_t bestSaturation = 0;
    std::size_t bestDegree = 0;

    for (std::size_t index = 0; index < vertices.size(); ++index) {
        const VertexId vertex = vertices[index];
        if (colors[vertex] != noColor) {
            continue;
        }

        const std::size_t saturation = markNeighborColors(table, vertex, colors, colorMarks);
        resetNeighborColors(table, vertex, colors, colorMarks);
        const std::size_t degree = table.ranges[vertex].count;

        // Vertices arrive in ID order, so an exact tie keeps the smaller ID.
        if (bestVertex == noVertex || saturation > bestSaturation ||
            (saturation == bestSaturation && degree > bestDegree)) {
            bestVertex = vertex;
            bestSaturation = saturation;
            bestDegree = degree;
        }
    }

    return bestVertex;
}

std::optional<ColorId> ColoringResult::colorOf(VertexId vertex) const
{
    const auto color = colors.tryGet(vertex);
    if (!color || *color == noColor) {
        return std::nullopt;
    }
    return color;
}

std::expected<ColoringResult, CoreError> colorGraph(const Graph& graph, ColoringMethod method)
{
    if (method != ColoringMethod::FirstFitById && method != ColoringMethod::FirstFitByDegree &&
        method != ColoringMethod::Dsatur) {
        return std::unexpected(CoreError::InvalidColoringMethod);
    }

    ColoringResult result;
    const auto colorsReady = result.colors.resize(graph.vertexSlotCount(), noColor);
    if (!colorsReady) {
        return std::unexpected(colorsReady.error());
    }
    if (graph.vertexCount() == 0) {
        return result;
    }

    DynamicArray<VertexId> vertices;
    const auto verticesReady = vertices.resize(graph.vertexCount());
    if (!verticesReady) {
        return std::unexpected(verticesReady.error());
    }
    RecordColoringVertex record{vertices};
    graph.forEachVertex(record);

    NeighborTable table;
    const auto neighborsReady = buildNeighborTable(graph, vertices, table);
    if (!neighborsReady) {
        return std::unexpected(neighborsReady.error());
    }

    DynamicArray<std::uint8_t> colorMarks;
    // The active vertex count is smaller than the slot count, which includes slot 0.
    const auto marksReady = colorMarks.resize(vertices.size() + 1);
    if (!marksReady) {
        return std::unexpected(marksReady.error());
    }

    if (method == ColoringMethod::Dsatur) {
        for (std::size_t count = 0; count < vertices.size(); ++count) {
            const VertexId vertex = selectDsaturVertex(vertices, table, result.colors, colorMarks);
            assignFirstFreeColor(table, vertex, result, colorMarks);
        }
    } else {
        if (method == ColoringMethod::FirstFitByDegree && vertices.size() > 1) {
            VertexId* first = vertices.data();
            std::sort(first, first + vertices.size(), HigherDegreeFirst{table});
        }
        for (std::size_t index = 0; index < vertices.size(); ++index) {
            assignFirstFreeColor(table, vertices[index], result, colorMarks);
        }
    }

    return result;
}
