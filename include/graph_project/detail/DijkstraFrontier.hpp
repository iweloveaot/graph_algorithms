#pragma once

#include <expected>
#include <optional>

#include "graph_project/Types.hpp"
#include "rbTree.h"

struct FrontierKey {
    Distance distance = 0;
    VertexId vertex = noVertex;

    bool operator<(const FrontierKey& other) const;
};

class DijkstraFrontier {
public:
    bool empty() const;
    void insert(FrontierKey key);
    std::expected<void, CoreError> replace(FrontierKey oldKey, FrontierKey newKey);
    std::expected<std::optional<FrontierKey>, CoreError> tryPopMin();

private:
    RedBlackTree<FrontierKey, VertexId> tree_;
};
