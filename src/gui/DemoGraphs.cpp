#include "DemoGraphs.hpp"

#include "GraphDocument.hpp"

struct DemoEdge {
    VertexId first;
    VertexId second;
    Weight weight = defaultWeight;
};

static std::expected<void, CoreError> addDemoVertices(
    GraphDocument& document, const QPointF* positions, int count)
{
    for (int index = 0; index < count; ++index) {
        const QString label(QChar(static_cast<char16_t>(u'A' + index)));
        const auto added = document.addVertex(positions[index], label);
        if (!added) {
            return std::unexpected(added.error());
        }
    }
    return {};
}

static std::expected<void, CoreError> addDemoEdges(
    GraphDocument& document, const DemoEdge* edges, int count)
{
    for (int index = 0; index < count; ++index) {
        const DemoEdge& edge = edges[index];
        const auto added = document.addEdge(edge.first, edge.second, edge.weight);
        if (!added) {
            return std::unexpected(added.error());
        }
    }
    return {};
}

static constexpr int cityRows = 4;
static constexpr int cityColumns = 6;

static VertexId cityVertex(int row, int column)
{
    return static_cast<VertexId>(row * cityColumns + column + 1);
}

static std::expected<void, CoreError> buildCityNetwork(GraphDocument& document)
{
    QPointF positions[cityRows * cityColumns];
    for (int row = 0; row < cityRows; ++row) {
        for (int column = 0; column < cityColumns; ++column) {
            positions[cityVertex(row, column) - 1] = QPointF(-235 + column * 94, -147 + row * 98);
        }
    }
    const auto vertices = addDemoVertices(document, positions, cityRows * cityColumns);
    if (!vertices) {
        return vertices;
    }

    // The bottom row and the left column form a longer, low-cost route.
    for (int row = 0; row < cityRows; ++row) {
        for (int column = 0; column < cityColumns - 1; ++column) {
            Weight weight = 6 + (row + column) % 4;
            if (row == cityRows - 1) {
                weight = 1;
            }
            const auto added = document.addEdge(cityVertex(row, column), cityVertex(row, column + 1), weight);
            if (!added) {
                return std::unexpected(added.error());
            }
        }
    }
    for (int row = 0; row < cityRows - 1; ++row) {
        for (int column = 0; column < cityColumns; ++column) {
            Weight weight = 6 + (2 * row + column) % 4;
            if (column == 0) {
                weight = 1;
            }
            const auto added = document.addEdge(cityVertex(row, column), cityVertex(row + 1, column), weight);
            if (!added) {
                return std::unexpected(added.error());
            }
        }
    }

    const DemoEdge shortcuts[] = {
        {1, 8, 11}, {3, 8, 12}, {5, 12, 15}, {8, 15, 12},
        {9, 16, 13}, {15, 22, 13}, {16, 23, 14}, {17, 24, 15}
    };
    return addDemoEdges(document, shortcuts, 8);
}

QString demoName(DemoKind kind)
{
    switch (kind) {
    case DemoKind::Coloring:
        return QStringLiteral("Цикл для раскраски");
    case DemoKind::WeightedTriangle:
        return QStringLiteral("Взвешенный треугольник");
    case DemoKind::ParallelEdges:
        return QStringLiteral("Параллельные рёбра");
    case DemoKind::CityNetwork:
        return QStringLiteral("Городская сеть (24 вершины)");
    }
    return {};
}

std::expected<void, CoreError> buildDemo(DemoKind kind, GraphDocument& document)
{
    switch (kind) {
    case DemoKind::Coloring: {
        const QPointF positions[] = {{0, -160}, {0, 160}, {-164, 83}, {164, -83}, {164, 83}, {-164, -83}};
        const DemoEdge edges[] = {{1, 4}, {4, 5}, {5, 2}, {2, 3}, {3, 6}, {6, 1}};
        const auto added = addDemoVertices(document, positions, 6);
        if (!added) {
            return added;
        }
        return addDemoEdges(document, edges, 6);
    }
    case DemoKind::WeightedTriangle: {
        const QPointF positions[] = {{-175, 96}, {0, -126}, {175, 96}};
        const DemoEdge edges[] = {{1, 3, 10}, {1, 2, 2}, {2, 3, 3}};
        const auto added = addDemoVertices(document, positions, 3);
        if (!added) {
            return added;
        }
        return addDemoEdges(document, edges, 3);
    }
    case DemoKind::ParallelEdges: {
        const QPointF positions[] = {{-190, -46}, {0, -46}, {190, -46}, {0, 137}};
        const DemoEdge edges[] = {{1, 2, 8}, {1, 2, 3}, {2, 3, 2}};
        const auto added = addDemoVertices(document, positions, 4);
        if (!added) {
            return added;
        }
        return addDemoEdges(document, edges, 3);
    }
    case DemoKind::CityNetwork:
        return buildCityNetwork(document);
    }
    return {};
}
