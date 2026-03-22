#pragma once
#include "containers/vector.hpp"
#include "tables/itable.hpp"
#include <optional>

namespace tables {

    template <typename Key, typename Value>
    class SortedArrayTable final : public ITable<Key, Value> {
    public:
        using key_type = typename ITable<Key, Value>::key_type;
        using mapped_type = typename ITable<Key, Value>::mapped_type;
        using value_type = typename ITable<Key, Value>::value_type;
        using size_type = typename ITable<Key, Value>::size_type;
        using difference_type = typename ITable<Key, Value>::difference_type;
        using reference = typename ITable<Key, Value>::reference;
        using const_reference = typename ITable<Key, Value>::const_reference;
        using pointer = typename ITable<Key, Value>::pointer;
        using const_pointer = typename ITable<Key, Value>::const_pointer;

        using iterator = typename ITable<Key, Value>::iterator;
        using const_iterator = typename ITable<Key, Value>::const_iterator;

        void insert(const key_type& key, const mapped_type& value) override {
            insert_impl(key, value);
        }
        void insert(key_type&& key, const mapped_type& value) override {
            insert_impl(std::move(key), value);
        }
        void insert(const key_type& key, mapped_type&& value) override {
            insert_impl(key, std::move(value));
        }
        void insert(key_type&& key, mapped_type&& value) override {
            insert_impl(std::move(key), std::move(value));
        }

        std::optional<mapped_type> find(const key_type& key) const override {
            auto pos = lower_bound(data_.cbegin(), data_.cend(), key);
            if (pos != data_.cend() && pos->first == key) {
                return pos->second;
            }
            return std::nullopt;
        }

        void remove(const key_type& key) override {
            auto pos = lower_bound(data_.begin(), data_.end(), key);
            if (pos != data_.end() && pos->first == key) {
                data_.erase(pos);
            }
        }

        bool contains(const key_type& key) const override {
            return find(key).has_value();
        }

        size_type op_count() const noexcept override { return count_; }
        std::string type_name() const noexcept override { return "SortedArrayTable"; }
        void reset_op_count() noexcept override { count_ = 0; }
        bool empty() const noexcept override { return data_.empty(); }
        size_type size() const noexcept override { return data_.size(); }
        void clear() noexcept override { data_.clear(); }


        iterator begin() noexcept override {
            return iterator(data_.begin());
        }

        iterator end() noexcept override {
            return iterator(data_.end());
        }

        const_iterator begin() const noexcept override {
            return const_iterator(data_.begin());
        }

        const_iterator end() const noexcept override {
            return const_iterator(data_.end());
        }

        const_iterator cbegin() const noexcept override {
            return const_iterator(data_.cbegin());
        }

        const_iterator cend() const noexcept override {
            return const_iterator(data_.cend());
        }

    private:
        using VecIterator = typename containers::Vector<value_type>::iterator;
        using ConstVecIterator = typename containers::Vector<value_type>::const_iterator;

        containers::Vector<value_type> data_;
        mutable size_type count_ = 0;

        VecIterator lower_bound(VecIterator first, VecIterator last, const key_type& key) {
            auto count = std::distance(first, last);
            while (count > 0) {
                ++count_;
                auto step = count / 2;
                auto mid = first + step;

                if (mid->first < key) {
                    first = mid + 1;
                    count -= step + 1;
                }
                else {
                    count = step;
                }
            }
            return first;
        }

        ConstVecIterator lower_bound(ConstVecIterator first, ConstVecIterator last, const key_type& key) const {
            auto count = std::distance(first, last);
            while (count > 0) {
                ++count_;
                auto step = count / 2;
                auto mid = first + step;

                if (mid->first < key) {
                    first = mid + 1;
                    count -= step + 1;
                }
                else {
                    count = step;
                }
            }
            return first;
        }

        template<typename K, typename V>
        void insert_impl(K&& key, V&& value) {
            VecIterator pos = lower_bound(data_.begin(), data_.end(), key);
            if (pos != data_.end() && pos->first == key) {
                pos->second = std::forward<V>(value);
                return;
            }
            data_.insert(pos, { std::forward<K>(key), std::forward<V>(value) });
        }
    };

}