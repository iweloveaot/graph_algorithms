#include <algorithm>
#include <new>
#include <utility>

template<class T>
const std::uint64_t DynamicArray<T>::maxCapacity_ =
    std::min<std::uint64_t>(SIZE_MAX, PTRDIFF_MAX) / sizeof(T);

template<class T>
DynamicArray<T>::~DynamicArray()
{
    delete[] data_;
}

template<class T>
DynamicArray<T>::DynamicArray(DynamicArray&& other) noexcept
{
    swap(other);
}

template<class T>
DynamicArray<T>& DynamicArray<T>::operator=(DynamicArray&& other) noexcept
{
    if (this != &other) {
        DynamicArray incoming(std::move(other));
        swap(incoming);
    }
    return *this;
}

template<class T>
std::uint64_t DynamicArray<T>::size() const
{
    return size_;
}

template<class T>
std::uint64_t DynamicArray<T>::capacity() const
{
    return capacity_;
}

template<class T>
bool DynamicArray<T>::empty() const
{
    return size_ == 0;
}

template<class T>
std::optional<std::reference_wrapper<const T>> DynamicArray<T>::tryGet(std::uint64_t index) const
{
    if (index >= size_) {
        return std::nullopt;
    }
    return std::cref(data_[index]);
}

template<class T>
T& DynamicArray<T>::operator[](std::uint64_t index)
{
    return data_[index];
}

template<class T>
const T& DynamicArray<T>::operator[](std::uint64_t index) const
{
    return data_[index];
}

template<class T>
T* DynamicArray<T>::data()
{
    return data_;
}

template<class T>
const T* DynamicArray<T>::data() const
{
    return data_;
}

template<class T>
std::uint64_t DynamicArray<T>::expandedCapacity(std::uint64_t required) const
{
    if (capacity_ > maxCapacity_ / 2) {
        return required;
    }
    return std::max(required, capacity_ * 2);
}

template<class T>
std::expected<void, CoreError> DynamicArray<T>::copyDataTo(DynamicArray& copy, std::uint64_t capacity) const
{
    if (capacity == 0) {
        return {};
    }
    try {
        copy.data_ = new (std::nothrow) T[capacity]();
        if (copy.data_ == nullptr) {
            return std::unexpected(CoreError::OutOfMemory);
        }
        copy.capacity_ = capacity;
        const T* source = data_;
        for (std::uint64_t index = 0; index < size_; ++index) {
            copy[index] = source[index];
        }
        copy.size_ = size_;
        return {};
    } catch (const std::bad_alloc&) {
        return std::unexpected(CoreError::OutOfMemory);
    } catch (...) {
        return std::unexpected(CoreError::ElementOperationFailed);
    }
}

template<class T>
std::expected<void, CoreError> DynamicArray<T>::copyFrom(const DynamicArray& other)
{
    if (this == &other) {
        return {};
    }
    DynamicArray copy;
    const auto copied = other.copyDataTo(copy, other.size_);
    if (!copied) {
        return copied;
    }
    swap(copy);
    return {};
}

template<class T>
std::expected<void, CoreError> DynamicArray<T>::reserve(std::uint64_t minCapacity)
{
    if (minCapacity <= capacity_) {
        return {};
    }
    if (minCapacity > maxCapacity_) {
        return std::unexpected(CoreError::CapacityExceeded);
    }

    DynamicArray copy;
    const auto copied = copyDataTo(copy, expandedCapacity(minCapacity));
    if (!copied) {
        return copied;
    }
    swap(copy);
    return {};
}

template<class T>
std::expected<void, CoreError> DynamicArray<T>::resize(std::uint64_t newSize)
{
    if (newSize <= size_) {
        size_ = newSize;
        return {};
    }
    if (newSize > maxCapacity_) {
        return std::unexpected(CoreError::CapacityExceeded);
    }
    try {
        const T value{};
        return resize(newSize, value);
    } catch (const std::bad_alloc&) {
        return std::unexpected(CoreError::OutOfMemory);
    } catch (...) {
        return std::unexpected(CoreError::ElementOperationFailed);
    }
}

template<class T>
std::expected<void, CoreError> DynamicArray<T>::resize(std::uint64_t newSize, const T& value)
{
    if (newSize > maxCapacity_) {
        return std::unexpected(CoreError::CapacityExceeded);
    }
    try {
        if (newSize > capacity_) {
            DynamicArray copy;
            const auto copied = copyDataTo(copy, expandedCapacity(newSize));
            if (!copied) {
                return copied;
            }
            // Keep the old buffer alive until all uses of value have finished.
            for (std::uint64_t index = size_; index < newSize; ++index) {
                copy[index] = value;
            }
            copy.size_ = newSize;
            swap(copy);
            return {};
        }
        for (std::uint64_t index = size_; index < newSize; ++index) {
            data_[index] = value;
        }
        size_ = newSize;
        return {};
    } catch (const std::bad_alloc&) {
        return std::unexpected(CoreError::OutOfMemory);
    } catch (...) {
        return std::unexpected(CoreError::ElementOperationFailed);
    }
}

template<class T>
std::expected<void, CoreError> DynamicArray<T>::pushBack(const T& value)
{
    if (size_ == maxCapacity_) {
        return std::unexpected(CoreError::CapacityExceeded);
    }
    return resize(size_ + 1, value);
}

template<class T>
void DynamicArray<T>::clear()
{
    size_ = 0;
}

template<class T>
void DynamicArray<T>::swap(DynamicArray& other) noexcept
{
    std::swap(data_, other.data_);
    std::swap(size_, other.size_);
    std::swap(capacity_, other.capacity_);
}
