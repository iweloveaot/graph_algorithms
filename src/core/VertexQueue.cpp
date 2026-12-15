#include "graph_project/VertexQueue.hpp"

#include <utility>

VertexQueue::VertexQueue(VertexQueue&& other) noexcept
    : entries_(std::move(other.entries_)), nextToRead_(other.nextToRead_)
{
    other.nextToRead_ = 0;
}

VertexQueue& VertexQueue::operator=(VertexQueue&& other) noexcept
{
    if (this != &other) {
        entries_ = std::move(other.entries_);
        nextToRead_ = other.nextToRead_;
        other.nextToRead_ = 0;
    }
    return *this;
}

std::expected<void, CoreError> VertexQueue::reserve(std::uint64_t elementCount)
{
    return entries_.reserve(elementCount);
}

std::expected<void, CoreError> VertexQueue::push(VertexId vertex)
{
    return entries_.pushBack(vertex);
}

std::optional<VertexId> VertexQueue::tryPop()
{
    const auto vertex = entries_.tryGet(nextToRead_);
    if (!vertex) {
        return std::nullopt;
    }
    ++nextToRead_;
    return vertex->get();
}

bool VertexQueue::empty() const
{
    return size() == 0;
}

std::uint64_t VertexQueue::size() const
{
    return entries_.size() - nextToRead_;
}

void VertexQueue::clear()
{
    entries_.clear();
    nextToRead_ = 0;
}
