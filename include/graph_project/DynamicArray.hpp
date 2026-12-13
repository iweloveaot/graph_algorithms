#pragma once

#include <cstddef>
#include <expected>
#include <optional>
#include <type_traits>

#include "graph_project/Types.hpp"

template<class T>
concept DynamicArrayElement = std::is_nothrow_copy_constructible_v<T> &&
                              std::is_nothrow_copy_assignable_v<T> &&
                              std::is_nothrow_destructible_v<T>;

template<DynamicArrayElement T>
class DynamicArray {
public:
    DynamicArray() = default;
    ~DynamicArray();

    DynamicArray(const DynamicArray&) = delete;
    DynamicArray& operator=(const DynamicArray&) = delete;

    DynamicArray(DynamicArray&& other) noexcept;
    DynamicArray& operator=(DynamicArray&& other) noexcept;

    std::size_t size() const;
    std::size_t capacity() const;
    bool empty() const;

    std::optional<T> tryGet(std::size_t index) const;

    // Precondition: index < size(). Use tryGet to read an unchecked index.
    T& operator[](std::size_t index);
    const T& operator[](std::size_t index) const;

    T* data();
    const T* data() const;

    std::expected<void, CoreError> reserve(std::size_t minCapacity)
        requires std::is_nothrow_default_constructible_v<T>;
    std::expected<void, CoreError> resize(std::size_t newSize, const T value = T{});
    std::expected<void, CoreError> pushBack(const T value);

    void clear();
    void swap(DynamicArray& other) noexcept;

private:
    static const std::size_t maxCapacity_;

    T* data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;
};
