#pragma once
#include "containers/list.hpp"
#include <initializer_list>
#include <type_traits>

template <typename T, typename Compare = std::less<T>>
class SortedList {
public:
    using value_type = T;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using reference = T&;
    using const_reference = const T&;
    using pointer = T*;
    using const_pointer = const T*;

    using iterator = typename List<T>::iterator;
    using const_iterator = typename List<T>::const_iterator;
    using reverse_iterator = typename List<T>::reverse_iterator;
    using const_reverse_iterator = typename List<T>::const_reverse_iterator;

    SortedList() = default;

    template<typename It>
    SortedList(It begin, It end) {
        while (begin != end) {
            list_.push_back(*begin);
            ++begin;
        }
        sort();
    }

    SortedList(std::initializer_list<value_type> init) : SortedList(init.begin(), init.end()) {}

    void clear() noexcept { list_.clear(); }
    bool empty() const noexcept { return list_.empty(); }
    size_type size()  const noexcept { return list_.size(); }
    reference front() { return list_.front(); }
    const_reference front() const { return list_.front(); }
    reference back() { return list_.back(); }
    const_reference back()  const { return list_.back(); }

    iterator insert(const_reference data) {
        auto pos = lower_bound(data);
        return list_.insert(pos, data);
    }

    iterator insert(T&& data) {
        auto pos = lower_bound(data);
        return list_.insert(pos, std::move(data));
    }

    iterator insert_unique(const_reference data) {
        auto pos = lower_bound(data);
        if (pos != end() && !comp_(data, *pos) && !comp_(*pos, data)) {
            return pos;
        }
        return list_.insert(pos, data);
    }

    iterator insert_unique(T&& data) {
        auto pos = lower_bound(data);
        if (pos != end() && !comp_(data, *pos) && !comp_(*pos, data)) {
            return pos;
        }
        return list_.insert(pos, std::move(data));
    }

    iterator find(const_reference key) noexcept {
        for (auto it = begin(), end1 = end(); it != end1; ++it) {
            if (!comp_(*it, key) && !comp_(key, *it)) {
                return it;
            }
        }
        return end();
    }

    const_iterator find(const_reference key) const noexcept {
        for (auto it = begin(), end1 = end(); it != end1; ++it) {
            if (!comp_(*it, key) && !comp_(key, *it)) {
                return it;
            }
        }
        return end();
    }

    iterator erase(iterator pos) noexcept {
        return list_.erase(pos);
    }

    void merge(SortedList&& other) noexcept {
        if (this == &other || other.empty()) return;
        list_.merge(std::move(other.list_), comp_);
    }

    iterator               begin()         noexcept { return list_.begin(); }
    const_iterator         begin()   const noexcept { return list_.begin(); }
    iterator               end()           noexcept { return list_.end(); }
    const_iterator         end()     const noexcept { return list_.end(); }
    const_iterator         cbegin()  const noexcept { return list_.cbegin(); }
    const_iterator         cend()    const noexcept { return list_.cend(); }
    reverse_iterator       rbegin()        noexcept { return list_.rbegin(); }
    const_reverse_iterator rbegin()  const noexcept { return list_.rbegin(); }
    reverse_iterator       rend()          noexcept { return list_.rend(); }
    const_reverse_iterator rend()    const noexcept { return list_.rend(); }
    const_reverse_iterator crbegin() const noexcept { return list_.crbegin(); }
    const_reverse_iterator crend()   const noexcept { return list_.crend(); }


    friend void swap(SortedList& lhs, SortedList& rhs) noexcept {
        swap(lhs.list_, rhs.list_);
    }

private:
    List<value_type> list_;
    Compare comp_;

    iterator lower_bound(const_reference value) noexcept {
        auto it1 = begin();
        auto end1 = end();
        while (it1 != end1 && comp_(*it1, value)) {
            ++it1;
        }
        return it1;
    }

    const_iterator lower_bound(const_reference value) const noexcept {
        auto it1 = begin();
        auto end1 = end();
        while (it1 != end1 && comp_(*it1, value)) {
            ++it1;
        }
        return it1;
    }

    void sort() noexcept {
        list_.sort(comp_);
    }

    void push_back(const_reference data) {
        list_.push_back(data);
    }

    void push_back(T&& data) {
        list_.push_back(std::move(data));
    }
};