#pragma once
#include "containers/vector.hpp"
#include "tables/itable.hpp"
#include <optional>

namespace tables {

    template <typename Key, typename Value>
    class UnsortedArrayTable final : public ITable<Key, Value> {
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
            for (const auto& [k, v] : data_) {
                ++count_;
                if (k == key) {
                    return v;
                }
            }
            return std::nullopt;
        }

        void remove(const key_type& key) override {
            for (auto it = data_.begin(), end_it = data_.end(); it != end_it; ++it) {
                ++count_;
                if (it->first == key) {
                    data_.erase(it);
                    return;
                }
            }
        }

        bool contains(const key_type& key) const override {
            return find(key).has_value();
        }

        size_type op_count() const noexcept override { return count_; }
        std::string type_name() const noexcept override { return "UnsortedArrayTable"; }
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
        containers::Vector<value_type> data_;
        mutable size_type count_ = 0;

        template<typename K, typename V>
        void insert_impl(K&& key, V&& value) {
            for (auto&& [k, v] : data_) {
                ++count_;
                if (k == key) {
                    v = std::forward<V>(value);
                    return;
                }
            }
            data_.push_back({ std::forward<K>(key), std::forward<V>(value) });
        }
    };

}