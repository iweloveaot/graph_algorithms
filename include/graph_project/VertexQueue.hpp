#pragma once

#include <cstddef>
#include <expected>
#include <optional>

#include "graph_project/DynamicArray.hpp"
#include "graph_project/Types.hpp"

class VertexQueue {
public:
    VertexQueue() = default;
    VertexQueue(VertexQueue&& other) noexcept;
    VertexQueue& operator=(VertexQueue&& other) noexcept;

    std::expected<void, CoreError> reserve(std::size_t elementCount);
    std::expected<void, CoreError> push(VertexId vertex);
    std::optional<VertexId> tryPop();
    bool empty() const;
    std::size_t size() const;
    void clear();

private:
    DynamicArray<VertexId> entries_;
    std::size_t nextToRead_ = 0;
};
