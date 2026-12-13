#include "graph_project/DynamicArray.hpp"

#include <limits>
#include <new>
#include <utility>

#include "graph_project/Graph.hpp"
#include "graph_project/ShortestPaths.hpp"
#include "NeighborTable.hpp"

template<DynamicArrayElement T>
const std::size_t DynamicArray<T>::maxCapacity_ =
    static_cast<std::size_t>(std::numeric_limits<std::ptrdiff_t>::max()) / sizeof(T);

template<DynamicArrayElement T>
DynamicArray<T>::~DynamicArray()
{
    delete[] data_;
}

template<DynamicArrayElement T>
DynamicArray<T>::DynamicArray(DynamicArray&& other) noexcept
{
    swap(other);
}

template<DynamicArrayElement T>
DynamicArray<T>& DynamicArray<T>::operator=(DynamicArray&& other) noexcept
{
    if (this != &other) {
        // The temporary releases our old block when it goes out of scope.
        DynamicArray incoming(std::move(other));
        swap(incoming);
    }
    return *this;
}

template<DynamicArrayElement T>
std::size_t DynamicArray<T>::size() const
{
    return size_;
}

template<DynamicArrayElement T>
std::size_t DynamicArray<T>::capacity() const
{
    return capacity_;
}

template<DynamicArrayElement T>
bool DynamicArray<T>::empty() const
{
    return size_ == 0;
}

template<DynamicArrayElement T>
std::optional<T> DynamicArray<T>::tryGet(std::size_t index) const
{
    if (index >= size_) {
        return std::nullopt;
    }
    return (*this)[index];
}

template<DynamicArrayElement T>
T& DynamicArray<T>::operator[](std::size_t index)
{
    return data_[index];
}

template<DynamicArrayElement T>
const T& DynamicArray<T>::operator[](std::size_t index) const
{
    return data_[index];
}

template<DynamicArrayElement T>
T* DynamicArray<T>::data()
{
    return data_;
}

template<DynamicArrayElement T>
const T* DynamicArray<T>::data() const
{
    return data_;
}

template<DynamicArrayElement T>
std::expected<void, CoreError> DynamicArray<T>::reserve(std::size_t minCapacity)
    requires std::is_nothrow_default_constructible_v<T>
{
    if (minCapacity <= capacity_) {
        return {};
    }
    if (minCapacity > maxCapacity_) {
        return std::unexpected(CoreError::CapacityExceeded);
    }

    std::size_t newCapacity = minCapacity;
    if (capacity_ <= maxCapacity_ / 2) {
        newCapacity = capacity_ * 2;
    }
    if (newCapacity < minCapacity) {
        newCapacity = minCapacity;
    }

    T* newData = new (std::nothrow) T[newCapacity];
    if (newData == nullptr) {
        return std::unexpected(CoreError::OutOfMemory);
    }

    const T* oldData = data_;
    for (std::size_t index = 0; index < size_; ++index) {
        newData[index] = oldData[index];
    }

    delete[] data_;
    data_ = newData;
    capacity_ = newCapacity;
    return {};
}

template<DynamicArrayElement T>
std::expected<void, CoreError> DynamicArray<T>::resize(std::size_t newSize, const T value)
{
    const auto reserved = reserve(newSize);
    if (!reserved) {
        return reserved;
    }
    for (std::size_t index = size_; index < newSize; ++index) {
        data_[index] = value;
    }
    size_ = newSize;
    return {};
}

template<DynamicArrayElement T>
std::expected<void, CoreError> DynamicArray<T>::pushBack(const T value)
{
    if (size_ == maxCapacity_) {
        return std::unexpected(CoreError::CapacityExceeded);
    }
    const auto reserved = reserve(size_ + 1);
    if (!reserved) {
        return reserved;
    }
    data_[size_] = value;
    ++size_;
    return {};
}

template<DynamicArrayElement T>
void DynamicArray<T>::clear()
{
    size_ = 0;
}

template<DynamicArrayElement T>
void DynamicArray<T>::swap(DynamicArray& other) noexcept
{
    std::swap(data_, other.data_);
    std::swap(size_, other.size_);
    std::swap(capacity_, other.capacity_);
}

// VertexId, EdgeId and ColorId share the same element type.
template class DynamicArray<VertexId>;
template class DynamicArray<Distance>;
template class DynamicArray<std::uint8_t>;
template class DynamicArray<Graph::VertexSlot>;
template class DynamicArray<Graph::EdgeSlot>;
template class DynamicArray<NeighborTable::Range>;
template class DynamicArray<PreviousStep>;
