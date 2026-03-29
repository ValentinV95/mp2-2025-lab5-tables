#pragma once

#include <initializer_list>
#include <exception>
#include <stdexcept>
#include <utility>
#include <algorithm>
#include <memory>
#include <iterator>
#include <compare>

namespace containers {

template<typename T, typename Allocator = std::allocator<T>>
class Vector {
public:
    using value_type = T;
    using allocator_type = Allocator;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using reference = T&;
    using const_reference = const T&;
    using pointer = typename std::allocator_traits<Allocator>::pointer;
    using const_pointer = typename std::allocator_traits<Allocator>::const_pointer;

    using AllocTraits = std::allocator_traits<Allocator>;

    class Iterator {
    public:
        using iterator_category = std::random_access_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = T*;
        using reference = T&;

        Iterator(const Iterator&) = default;
        Iterator& operator=(const Iterator&) = default;

        reference operator*() const { return *ptr_; }
        pointer operator->() const { return ptr_; }
        reference operator[](difference_type n) const noexcept { return ptr_[n]; }
        Iterator& operator++() noexcept { ++ptr_; return *this; }
        Iterator operator++(int) noexcept { Iterator temp = *this; ++ptr_; return temp; }
        Iterator& operator--() noexcept { --ptr_; return *this; }
        Iterator operator--(int) noexcept { Iterator temp = *this; --ptr_; return temp; }
        Iterator operator+(difference_type n) const noexcept { return Iterator(ptr_ + n); }
        Iterator operator-(difference_type n) const noexcept { return Iterator(ptr_ - n); }
        Iterator& operator+=(difference_type n) noexcept { ptr_ += n; return *this; }
        Iterator& operator-=(difference_type n) noexcept { ptr_ -= n; return *this; }
        difference_type operator-(const Iterator& other) const noexcept { return ptr_ - other.ptr_; }

        auto operator<=>(const Iterator&) const noexcept = default;

    private:
        pointer ptr_;
        Iterator(pointer ptr = nullptr) : ptr_(ptr) {}
        friend class Vector;
    };

    class ConstIterator {
    public:
        using iterator_category = std::random_access_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = const T*;
        using reference = const T&;

        ConstIterator(const ConstIterator&) = default;
        ConstIterator& operator=(const ConstIterator&) = default;
        ConstIterator(const Iterator& it) : ptr_(&(*it)) {}

        const_reference operator*() const { return *ptr_; }
        const_pointer operator->() const { return ptr_; }
        const_reference operator[](difference_type n) const noexcept { return ptr_[n]; }
        ConstIterator& operator++() noexcept { ++ptr_; return *this; }
        ConstIterator operator++(int) noexcept { ConstIterator temp = *this; ++ptr_; return temp; }
        ConstIterator& operator--() noexcept { --ptr_; return *this; }
        ConstIterator operator--(int) noexcept { ConstIterator temp = *this; --ptr_; return temp; }
        ConstIterator operator+(difference_type n) const noexcept { return ConstIterator(ptr_ + n); }
        ConstIterator operator-(difference_type n) const noexcept { return ConstIterator(ptr_ - n); }
        ConstIterator& operator+=(difference_type n) noexcept { ptr_ += n; return *this; }
        ConstIterator& operator-=(difference_type n) noexcept { ptr_ -= n; return *this; }
        difference_type operator-(const ConstIterator& other) const noexcept { return ptr_ - other.ptr_; }

        auto operator<=>(const ConstIterator&) const noexcept = default;

    private:
        const_pointer ptr_;
        ConstIterator(const_pointer ptr = nullptr) : ptr_(ptr) {}
        friend class Vector;
    };

    using iterator = Iterator;
    using const_iterator = ConstIterator;

    Vector() : allocator_() {
        buf_.begin_ = buf_.end_ = buf_.capacity_ = nullptr;
    }

    Vector(const allocator_type& alloc) : allocator_(alloc) {
        buf_.begin_ = buf_.end_ = buf_.capacity_ = nullptr;
    }

    Vector(size_type n, const allocator_type& alloc = allocator_type())
        : allocator_(alloc) {
        allocate_and_construct_n(n, value_type());
    }

    Vector(size_type n, const_reference value, const allocator_type& alloc = allocator_type())
        : allocator_(alloc) {
        allocate_and_construct_n(n, value);
    }

    Vector(const Vector& other)
        : allocator_(AllocTraits::select_on_container_copy_construction(other.allocator_)) {
        allocate_and_copy(other.begin(), other.end());
    }

    Vector(const Vector& other, const allocator_type& alloc)
        : allocator_(alloc) {
        allocate_and_copy(other.begin(), other.end());
    }

    Vector(Vector&& other) noexcept
        : allocator_(std::move(other.allocator_))
        , buf_(std::move(other.buf_)) {
        other.buf_.begin_ = other.buf_.end_ = other.buf_.capacity_ = nullptr;
    }

    Vector(Vector&& other, const allocator_type& alloc)
        : allocator_(alloc) {
        if (allocator_ == other.allocator_) {
            buf_ = std::move(other.buf_);
            other.buf_.begin_ = other.buf_.end_ = other.buf_.capacity_ = nullptr;
        } else {
            allocate_and_copy(std::make_move_iterator(other.begin()),
                std::make_move_iterator(other.end()));
            other.clear();
        }
    }

    template<typename Iter>
    Vector(Iter first, Iter last, const allocator_type& alloc = allocator_type())
        : allocator_(alloc) {
        allocate_and_copy(first, last);
    }

    Vector(std::initializer_list<value_type> init,
        const allocator_type& alloc = allocator_type())
        : Vector(init.begin(), init.end(), alloc) {
    }

    ~Vector() {
        clear();
        deallocate(buf_.begin_, capacity());
    }

    Vector& operator=(const Vector& other) {
        if (this == &other) {
            return *this;
        }
        if constexpr (AllocTraits::propagate_on_container_copy_assignment::value) {
            if (allocator_ != other.allocator_) {
                clear();
                deallocate(buf_.begin_, capacity());
                allocator_ = other.allocator_;
                buf_.begin_ = buf_.end_ = buf_.capacity_ = nullptr;
            }
        }
        if (capacity() >= other.size()) {
            pointer new_end = std::uninitialized_copy(other.begin(), other.end(), buf_.begin_);
            destroy_range(buf_.end_, new_end);
            buf_.end_ = new_end;
        } else {
            Vector tmp(other, allocator_);
            swap(*this, tmp);
        }
        return *this;
    }

    Vector& operator=(Vector&& other) noexcept {
        if (this == &other) {
            return *this;
        }
        if constexpr (AllocTraits::propagate_on_container_move_assignment::value) {
            clear();
            deallocate(buf_.begin_, capacity());
            allocator_ = std::move(other.allocator_);
            buf_ = std::move(other.buf_);
            other.buf_.begin_ = other.buf_.end_ = other.buf_.capacity_ = nullptr;
        } else {
            if (allocator_ == other.allocator_) {
                clear();
                deallocate(buf_.begin_, capacity());
                buf_ = std::move(other.buf_);
                other.buf_.begin_ = other.buf_.end_ = other.buf_.capacity_ = nullptr;
            } else {
                if (capacity() >= other.size()) {
                    pointer new_end = std::uninitialized_move(other.begin(), other.end(), buf_.begin_);
                    destroy_range(buf_.end_, new_end);
                    buf_.end_ = new_end;
                    other.clear();
                } else {
                    Vector tmp(std::move(other), allocator_);
                    swap(*this, tmp);
                }
            }
        }
        return *this;
    }

    allocator_type get_allocator() const noexcept {
        return allocator_;
    }

    void reserve(size_type new_cap) {
        if (new_cap <= capacity()) return;
        reallocate(new_cap);
    }

    void resize(size_type count, const_reference value) {
        if (count < size()) {
            destroy_range(buf_.begin_ + count, buf_.end_);
            buf_.end_ = buf_.begin_ + count;
        } else if (count > size()) {
            if (count > capacity()) {
                reserve(count);
            }
            construct_range(buf_.end_, buf_.begin_ + count, value);
            buf_.end_ = buf_.begin_ + count;
        }
    }

    void resize(size_type count) {
        resize(count, value_type());
    }

    template<typename... Args>
    void emplace_back(Args&&... args) {
        if (buf_.end_ == buf_.capacity_) {
            reallocate_and_construct_at(size(), std::forward<Args>(args)...);
        } else {
            construct_at(buf_.end_, std::forward<Args>(args)...);
            ++buf_.end_;
        }
    }

    void push_back(const_reference value) {
        emplace_back(value);
    }

    void push_back(T&& value) {
        emplace_back(std::move(value));
    }

    template<typename... Args>
    iterator emplace(const_iterator pos, Args&&... args) {
        if (pos < cbegin() || pos > cend()) {
            throw std::out_of_range("Vector::emplace - iterator out of range");
        }
        size_type index = pos - cbegin();

        if (buf_.end_ == buf_.capacity_) {
            reallocate_and_construct_at(index, std::forward<Args>(args)...);
        } else {
            if (index < size()) {
                construct_at(buf_.end_, std::move_if_noexcept(*(buf_.end_ - 1)));
                ++buf_.end_;

                std::move_backward(buf_.begin_ + index, buf_.end_ - 2, buf_.end_ - 1);

                destroy_at(buf_.begin_ + index);
                construct_at(buf_.begin_ + index, std::forward<Args>(args)...);
            } else {
                construct_at(buf_.end_, std::forward<Args>(args)...);
                ++buf_.end_;
            }
        }

        return iterator(buf_.begin_ + index);
    }

    iterator insert(const_iterator pos, const_reference value) {
        return emplace(pos, value);
    }

    iterator insert(const_iterator pos, T&& value) {
        return emplace(pos, std::move(value));
    }

    void shrink_to_fit() {
        if (capacity() == size() || empty()) {
            return;
        }
        reallocate(size());
    }

    iterator erase(const_iterator pos) {
        pointer erase_pos = buf_.begin_ + (pos - cbegin());
        if (erase_pos != buf_.end_ - 1) {
            std::move(erase_pos + 1, buf_.end_, erase_pos);
        }
        --buf_.end_;
        destroy_at(buf_.end_);
        return iterator(erase_pos);
    }

    void pop_back() {
        if (empty()) throw std::out_of_range("Vector::pop_back on empty vector");
        --buf_.end_;
        destroy_at(buf_.end_);
    }

    void clear() noexcept {
        destroy_range(buf_.begin_, buf_.end_);
        buf_.end_ = buf_.begin_;
    }

    size_type size() const noexcept { return buf_.size(); }
    size_type capacity() const noexcept { return buf_.capacity(); }
    bool empty() const noexcept { return buf_.empty(); }

    reference operator[](size_type index) noexcept { return buf_.begin_[index]; }
    const_reference operator[](size_type index) const noexcept { return buf_.begin_[index]; }

    reference at(size_type index) {
        if (index >= size()) throw std::out_of_range("Vector::at - index out of range");
        return buf_.begin_[index];
    }

    const_reference at(size_type index) const {
        if (index >= size()) throw std::out_of_range("Vector::at - index out of range");
        return buf_.begin_[index];
    }

    pointer data() noexcept { return buf_.data(); }
    const_pointer data() const noexcept { return buf_.data(); }

    reference front() {
        if (empty()) throw std::out_of_range("Vector::front on empty vector");
        return buf_.begin_[0];
    }

    const_reference front() const {
        if (empty()) throw std::out_of_range("Vector::front on empty vector");
        return buf_.begin_[0];
    }

    reference back() {
        if (empty()) throw std::out_of_range("Vector::back on empty vector");
        return *(buf_.end_ - 1);
    }

    const_reference back() const {
        if (empty()) throw std::out_of_range("Vector::back on empty vector");
        return *(buf_.end_ - 1);
    }

    const_iterator begin() const noexcept { return const_iterator(buf_.begin_); }
    const_iterator end() const noexcept { return const_iterator(buf_.end_); }
    const_iterator cbegin() const noexcept { return begin(); }
    const_iterator cend() const noexcept { return end(); }
    iterator begin() noexcept { return iterator(buf_.begin_); }
    iterator end() noexcept { return iterator(buf_.end_); }

    friend void swap(Vector& lhs, Vector& rhs) noexcept {
        if constexpr (AllocTraits::propagate_on_container_swap::value) {
            std::swap(lhs.allocator_, rhs.allocator_);
        }
        Buffer::swap(lhs.buf_, rhs.buf_);
    }

private:
    Allocator allocator_;

    struct Buffer {
        pointer begin_ = nullptr;
        pointer end_ = nullptr;
        pointer capacity_ = nullptr;

        Buffer() = default;

        ~Buffer() = default;

        Buffer(const Buffer&) = delete;
        Buffer& operator=(const Buffer&) = delete;

        Buffer(Buffer&& other) noexcept
            : begin_(std::exchange(other.begin_, nullptr))
            , end_(std::exchange(other.end_, nullptr))
            , capacity_(std::exchange(other.capacity_, nullptr)) {
        }

        Buffer& operator=(Buffer&& other) noexcept {
            if (this == &other) {
                return *this;
            }
            begin_ = std::exchange(other.begin_, nullptr);
            end_ = std::exchange(other.end_, nullptr);
            capacity_ = std::exchange(other.capacity_, nullptr);
            return *this;
        }

        size_type size() const noexcept { return end_ - begin_; }
        size_type capacity() const noexcept { return capacity_ - begin_; }
        pointer data() noexcept { return begin_; }
        const_pointer data() const noexcept { return begin_; }
        bool empty() const noexcept { return begin_ == end_; }

        static void swap(Buffer& lhs, Buffer& rhs) noexcept {
            std::swap(lhs.begin_, rhs.begin_);
            std::swap(lhs.end_, rhs.end_);
            std::swap(lhs.capacity_, rhs.capacity_);
        }
    } buf_;

    pointer allocate(size_type n) {
        return n != 0 ? AllocTraits::allocate(allocator_, n) : nullptr;
    }

    void deallocate(pointer ptr, size_type n) noexcept {
        if (ptr && n > 0) {
            AllocTraits::deallocate(allocator_, ptr, n);
        }
    }

    template<typename... Args>
    void construct_at(pointer ptr, Args&&... args) {
        AllocTraits::construct(allocator_, ptr, std::forward<Args>(args)...);
    }

    void destroy_at(pointer ptr) noexcept {
        AllocTraits::destroy(allocator_, ptr);
    }

    void destroy_range(pointer first, pointer last) noexcept {
        for (pointer p = first; p != last; ++p) {
            destroy_at(p);
        }
    }

    template<typename Iter>
    void construct_range(pointer first, pointer last, Iter iter) {
        pointer current = first;
        try {
            while (current != last) {
                construct_at(current, *iter);
                ++current;
                ++iter;
            }
        }
        catch (...) {
            destroy_range(first, current);
            throw;
        }
    }

    void construct_range(pointer first, pointer last, const_reference value) {
        pointer current = first;
        try {
            while (current != last) {
                construct_at(current, value);
                ++current;
            }
        }
        catch (...) {
            destroy_range(first, current);
            throw;
        }
    }

    void allocate_and_construct_n(size_type n, const_reference value) {
        if (n == 0) {
            buf_.begin_ = buf_.end_ = buf_.capacity_ = nullptr;
            return;
        }

        buf_.begin_ = allocate(n);
        buf_.capacity_ = buf_.begin_ + n;
        buf_.end_ = buf_.begin_;

        try {
            construct_range(buf_.begin_, buf_.begin_ + n, value);
            buf_.end_ = buf_.begin_ + n;
        }
        catch (...) {
            deallocate(buf_.begin_, n);
            throw;
        }
    }

    template<typename Iter>
    void allocate_and_copy(Iter first, Iter last) {
        auto n = std::distance(first, last);
        if (n == 0) {
            buf_.begin_ = buf_.end_ = buf_.capacity_ = nullptr;
            return;
        }

        buf_.begin_ = allocate(static_cast<size_type>(n));
        buf_.capacity_ = buf_.begin_ + n;
        buf_.end_ = buf_.begin_;

        try {
            construct_range(buf_.begin_, buf_.begin_ + n, first);
            buf_.end_ = buf_.begin_ + n;
        }
        catch (...) {
            deallocate(buf_.begin_, static_cast<size_type>(n));
            throw;
        }
    }

    void reallocate(size_type new_cap) {
        pointer new_begin = allocate(new_cap);
        pointer new_end = new_begin;

        try {
            new_end = std::uninitialized_move(buf_.begin_, buf_.end_, new_begin);
        }
        catch (...) {
            deallocate(new_begin, new_cap);
            throw;
        }

        destroy_range(buf_.begin_, buf_.end_);
        deallocate(buf_.begin_, capacity());

        buf_.begin_ = new_begin;
        buf_.end_ = new_end;
        buf_.capacity_ = new_begin + new_cap;
    }

    template<typename... Args>
    void reallocate_and_construct_at(size_type index, Args&&... args) {
        size_type new_cap = capacity() == 0 ? 1 : capacity() * 2;
        pointer new_begin = allocate(new_cap);
        pointer new_end = new_begin;

        try {
            new_end = std::uninitialized_move(buf_.begin_, buf_.begin_ + index, new_begin);
            construct_at(new_end, std::forward<Args>(args)...);
            ++new_end;
            new_end = std::uninitialized_move(buf_.begin_ + index, buf_.end_, new_end);
        }
        catch (...) {
            destroy_range(new_begin, new_end);
            deallocate(new_begin, new_cap);
            throw;
        }

        destroy_range(buf_.begin_, buf_.end_);
        deallocate(buf_.begin_, capacity());

        buf_.begin_ = new_begin;
        buf_.end_ = new_end;
        buf_.capacity_ = new_begin + new_cap;
    }
};

}