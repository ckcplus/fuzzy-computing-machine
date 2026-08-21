#pragma once

#include <cstddef>
#include <iterator>

namespace stdext {

template <typename T>
class checked_array_iterator {
public:
    using iterator_category = std::random_access_iterator_tag;
    using value_type = T;
    using difference_type = std::ptrdiff_t;
    using pointer = T*;
    using reference = T&;

    checked_array_iterator(T* ptr, std::size_t size, std::size_t index = 0)
        : m_ptr(ptr), m_size(size), m_index(index) {}

    checked_array_iterator& operator++() { ++m_index; return *this; }
    checked_array_iterator operator++(int) { auto t = *this; ++m_index; return t; }
    checked_array_iterator& operator--() { --m_index; return *this; }
    checked_array_iterator operator--(int) { auto t = *this; --m_index; return t; }
    checked_array_iterator& operator+=(std::ptrdiff_t n) { m_index += static_cast<std::size_t>(n); return *this; }
    checked_array_iterator& operator-=(std::ptrdiff_t n) { m_index -= static_cast<std::size_t>(n); return *this; }

    reference operator*() const { return m_ptr[m_index]; }
    pointer operator->() const { return m_ptr + m_index; }
    reference operator[](std::ptrdiff_t n) const { return m_ptr[m_index + n]; }

    bool operator==(const checked_array_iterator& o) const { return m_ptr == o.m_ptr && m_index == o.m_index; }
    bool operator!=(const checked_array_iterator& o) const { return !(*this == o); }
    bool operator<(const checked_array_iterator& o) const { return m_index < o.m_index; }
    bool operator>(const checked_array_iterator& o) const { return o < *this; }
    bool operator<=(const checked_array_iterator& o) const { return !(o < *this); }
    bool operator>=(const checked_array_iterator& o) const { return !(*this < o); }

    std::size_t base() const { return m_index; }

private:
    T* m_ptr;
    std::size_t m_size;
    std::size_t m_index;
};

template <typename T>
checked_array_iterator<T> make_checked_array_iterator(T* ptr, std::size_t size, std::size_t index = 0) {
    return checked_array_iterator<T>(ptr, size, index);
}

template <typename T>
class unchecked_array_iterator {
public:
    using iterator_category = std::random_access_iterator_tag;
    using value_type = T;
    using difference_type = std::ptrdiff_t;
    using pointer = T*;
    using reference = T&;

    unchecked_array_iterator(T* ptr, std::size_t index = 0)
        : m_ptr(ptr), m_index(index) {}

    unchecked_array_iterator& operator++() { ++m_index; return *this; }
    unchecked_array_iterator operator++(int) { auto t = *this; ++m_index; return t; }
    unchecked_array_iterator& operator--() { --m_index; return *this; }
    unchecked_array_iterator operator--(int) { auto t = *this; --m_index; return t; }
    unchecked_array_iterator& operator+=(std::ptrdiff_t n) { m_index += static_cast<std::size_t>(n); return *this; }
    unchecked_array_iterator& operator-=(std::ptrdiff_t n) { m_index -= static_cast<std::size_t>(n); return *this; }

    reference operator*() const { return m_ptr[m_index]; }
    pointer operator->() const { return m_ptr + m_index; }
    reference operator[](std::ptrdiff_t n) const { return m_ptr[m_index + n]; }

    bool operator==(const unchecked_array_iterator& o) const { return m_ptr == o.m_ptr && m_index == o.m_index; }
    bool operator!=(const unchecked_array_iterator& o) const { return !(*this == o); }

private:
    T* m_ptr;
    std::size_t m_index;
};

template <typename T>
unchecked_array_iterator<T> make_unchecked_array_iterator(T* ptr, std::size_t index = 0) {
    return unchecked_array_iterator<T>(ptr, index);
}

} // namespace stdext
