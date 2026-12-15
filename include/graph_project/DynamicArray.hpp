#pragma once

#include <cstdint>
#include <expected>
#include <functional>
#include <optional>

#include "graph_project/Types.hpp"

// Elements must support default construction and copy assignment.
template<class T>
class DynamicArray {
public:
    DynamicArray() = default;
    ~DynamicArray();

    DynamicArray(const DynamicArray&) = delete;
    DynamicArray& operator=(const DynamicArray&) = delete;

    DynamicArray(DynamicArray&& other) noexcept;
    DynamicArray& operator=(DynamicArray&& other) noexcept;

    std::uint64_t size() const;
    std::uint64_t capacity() const;
    bool empty() const;

    std::expected<void, CoreError> copyFrom(const DynamicArray& other);
    std::optional<std::reference_wrapper<const T>> tryGet(std::uint64_t index) const;

    T& operator[](std::uint64_t index);
    const T& operator[](std::uint64_t index) const;

    T* data();
    const T* data() const;

    std::expected<void, CoreError> reserve(std::uint64_t minCapacity);
    std::expected<void, CoreError> resize(std::uint64_t newSize);
    std::expected<void, CoreError> resize(std::uint64_t newSize, const T& value);
    std::expected<void, CoreError> pushBack(const T& value);

    void clear();
    void swap(DynamicArray& other) noexcept;

private:
    static const std::uint64_t maxCapacity_;
    std::uint64_t expandedCapacity(std::uint64_t required) const;
    // The destination is an empty temporary array.
    std::expected<void, CoreError> copyDataTo(DynamicArray& copy, std::uint64_t capacity) const;

    T* data_ = nullptr;
    std::uint64_t size_ = 0;
    std::uint64_t capacity_ = 0;
};

#include "DynamicArray.tpp"
