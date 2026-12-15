#include "graph_project/Coloring.hpp"

std::optional<ColorId> ColoringResult::colorOf(VertexId vertex) const
{
    const auto color = colors.tryGet(vertex);
    if (!color || color->get() == noColor) {
        return std::nullopt;
    }
    return color->get();
}
