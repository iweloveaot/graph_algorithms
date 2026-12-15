#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "graph_project/DynamicArray.hpp"
#include "graph_project/Types.hpp"

class VertexQueue {
public:
    VertexQueue() = default;
    VertexQueue(VertexQueue&& other) noexcept;
    VertexQueue& operator=(VertexQueue&& other) noexcept;

    std::expected<void, CoreError> reserve(std::uint64_t elementCount);
    std::expected<void, CoreError> push(VertexId vertex);
    std::optional<VertexId> tryPop();
    bool empty() const;
    std::uint64_t size() const;
    void clear();

private:
    DynamicArray<VertexId> entries_;
    std::uint64_t nextToRead_ = 0;
};
