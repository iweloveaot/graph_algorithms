#include "graph_project/detail/ShortestPathsSearch.hpp"

#include <utility>

bool ShortestPathsSearch::wasActive(VertexId vertex) const
{
    return result_.wasActive(vertex);
}

Distance ShortestPathsSearch::distance(VertexId vertex) const
{
    return result_.distances_[vertex];
}

void ShortestPathsSearch::recordStep(VertexId vertex, Distance distance, VertexId previousVertex, EdgeId edge)
{
    result_.distances_[vertex] = distance;
    result_.previous_[vertex] = PreviousStep{previousVertex, edge};
}

ShortestPathsResult ShortestPathsSearch::takeResult()
{
    return std::move(result_);
}
