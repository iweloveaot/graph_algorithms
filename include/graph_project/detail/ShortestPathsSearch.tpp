struct RecordPathVertex {
    DynamicArray<std::uint8_t>& active;

    void operator()(VertexId vertex) const
    {
        active[vertex] = 1;
    }
};

template<class TWeight>
std::expected<void, CoreError> ShortestPathsSearch::initialize(const Graph<TWeight>& graph, VertexId source, DistanceUnit unit)
{
    if (!graph.hasVertex(source)) {
        return std::unexpected(CoreError::InvalidVertex);
    }

    const std::uint64_t slotCount = graph.vertexSlotCount();
    const auto activeReady = result_.activeAtStart_.resize(slotCount);
    if (!activeReady) {
        return activeReady;
    }
    const auto distancesReady = result_.distances_.resize(slotCount, unreachable);
    if (!distancesReady) {
        return distancesReady;
    }
    const auto previousReady = result_.previous_.resize(slotCount);
    if (!previousReady) {
        return previousReady;
    }

    graph.forEachVertex(RecordPathVertex{result_.activeAtStart_});
    result_.source_ = source;
    result_.unit_ = unit;
    result_.activeVertexCount_ = graph.vertexCount();
    result_.distances_[source] = 0;
    return {};
}
