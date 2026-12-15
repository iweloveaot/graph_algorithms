#include "graph_project/detail/DijkstraFrontier.hpp"

bool FrontierKey::operator<(const FrontierKey& other) const
{
    if (distance != other.distance) {
        return distance < other.distance;
    }
    return vertex < other.vertex;
}

bool DijkstraFrontier::empty() const
{
    return tree_.empty();
}

void DijkstraFrontier::insert(FrontierKey key)
{
    tree_.insert(key, key.vertex);
}

std::expected<void, CoreError> DijkstraFrontier::replace(FrontierKey oldKey, FrontierKey newKey)
{
    if (oldKey.vertex != newKey.vertex || newKey.distance >= oldKey.distance) {
        return std::unexpected(CoreError::InvalidFrontier);
    }
    if (!tree_.erase(oldKey)) {
        return std::unexpected(CoreError::InvalidFrontier);
    }
    insert(newKey);
    return {};
}

std::expected<std::optional<FrontierKey>, CoreError> DijkstraFrontier::tryPopMin()
{
    if (empty()) {
        return std::optional<FrontierKey>{};
    }

    const auto* node = tree_.get_root();
    const auto* nil = tree_.get_nil();
    while (node->left != nil) {
        node = node->left;
    }

    // Erasing the entry destroys its node, so copy the key first.
    const FrontierKey key = node->key;
    if (!tree_.erase(key)) {
        return std::unexpected(CoreError::InvalidFrontier);
    }
    return std::optional<FrontierKey>{key};
}
