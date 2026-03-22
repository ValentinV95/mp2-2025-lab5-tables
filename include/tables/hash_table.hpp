#pragma once
#include "containers/vector.hpp"
#include "containers/list.hpp"
#include "tables/itable.hpp"
#include <optional>
#include <limits>

namespace tables {

    template <typename Key,
        typename Value,
        typename Hasher = std::hash<Key>,
        typename Equal = std::equal_to<Key>>
        class HashTable final : public ITable<Key, Value> {
        public:
            struct Bucket;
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

            explicit HashTable(size_type init_capacity = 16,
                const Hasher& hash = Hasher(),
                const Equal& equal = Equal())
                : buckets_(init_capacity)
                , hasher_(hash)
                , key_equal_(equal)
                , init_size_(init_capacity) {
            }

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
                size_type index = get_bucket_index(key);
                const Bucket& bucket = buckets_[index];

                for (const auto& [k, v] : bucket.chain_) {
                    ++count_;
                    if (key_equal_(k, key)) {
                        return v;
                    }
                }
                return std::nullopt;
            }

            void remove(const key_type& key) override {
                size_type index = get_bucket_index(key);
                Bucket& bucket = buckets_[index];

                auto it = bucket.chain_.begin();
                auto end = bucket.chain_.end();
                for (; it != end; ++it) {
                    ++count_;
                    if (key_equal_(it->first, key)) {
                        bucket.chain_.erase(it);
                        --num_elements_;
                        return;
                    }
                }
            }

            bool contains(const key_type& key) const override {
                return find(key).has_value();
            }

            size_type size() const noexcept override { return num_elements_; }
            bool empty() const noexcept override { return num_elements_ == 0; }
            size_type op_count() const noexcept override { return count_; }
            void reset_op_count() noexcept override { count_ = 0; }
            std::string type_name() const noexcept override { return "HashTable"; }
            void clear() noexcept override {
                for (auto& bucket : buckets_) {
                    bucket.chain_.clear();
                }
                num_elements_ = 0;
                split_index_ = 0;
                level_ = 0;
                if (buckets_.size() != init_size_) {
                    buckets_.resize(init_size_);
                }
            }

            class Iterator {
            private:
                using bucket_iterator = typename containers::Vector<Bucket>::iterator;
                using chain_iterator = typename containers::List<value_type>::iterator;
            public:
                using iterator_category = std::forward_iterator_tag;
                using value_type = typename ITable<Key, Value>::value_type;
                using difference_type = ptrdiff_t;
                using pointer = value_type*;
                using reference = value_type&;

                Iterator() = default;

                Iterator(
                    bucket_iterator bucket_it,
                    bucket_iterator bucket_end)
                    : bucket_it_(bucket_it)
                    , bucket_end_(bucket_end) {
                    skip();
                }

                Iterator(const Iterator&) = default;
                Iterator& operator=(const Iterator&) = default;

                reference operator*() const noexcept {
                    return *chain_it_;
                }

                pointer operator->() const noexcept {
                    return &(*chain_it_);
                }

                bool operator==(const Iterator& other) const noexcept {
                    return bucket_it_ == other.bucket_it_ &&
                        (bucket_it_ == bucket_end_ || chain_it_ == other.chain_it_);
                }

                bool operator!=(const Iterator& other) const noexcept {
                    return !(*this == other);
                }

                Iterator& operator++() {
                    if (bucket_it_ == bucket_end_) {
                        return *this;
                    }
                    ++chain_it_;

                    if (chain_it_ == bucket_it_->chain_.end()) {
                        ++bucket_it_;
                        skip();
                    }

                    return *this;
                }

                Iterator operator++(int) {
                    Iterator tmp = *this;
                    ++(*this);
                    return tmp;
                }

            private:
                bucket_iterator bucket_it_;
                bucket_iterator bucket_end_;
                chain_iterator chain_it_;
                void skip() {
                    while (bucket_it_ != bucket_end_ && bucket_it_->chain_.empty()) {
                        ++bucket_it_;
                    }

                    if (bucket_it_ != bucket_end_) {
                        chain_it_ = bucket_it_->chain_.begin();
                    }
                }
            };

            class ConstIterator {
            private:
                using bucket_iterator = typename containers::Vector<Bucket>::const_iterator;
                using chain_iterator = typename containers::List<value_type>::const_iterator;
            public:
                using iterator_category = std::forward_iterator_tag;
                using value_type = typename ITable<Key, Value>::value_type;
                using difference_type = ptrdiff_t;
                using pointer = const value_type*;
                using reference = const value_type&;

                ConstIterator() = default;

                ConstIterator(
                    bucket_iterator bucket_it,
                    bucket_iterator bucket_end)
                    : bucket_it_(bucket_it)
                    , bucket_end_(bucket_end) {
                    while (bucket_it_ != bucket_end_ && bucket_it_->chain_.empty()) {
                        ++bucket_it_;
                    }

                    if (bucket_it_ != bucket_end_) {
                        chain_it_ = bucket_it_->chain_.begin();
                    }
                }

                ConstIterator(const ConstIterator&) = default;
                ConstIterator& operator=(const ConstIterator&) = default;
                ConstIterator(const Iterator& it)
                    : bucket_it_(it.bucket_it_)
                    , bucket_end_(it.bucket_end_)
                    , chain_it_(it.chain_it_) {
                }

                reference operator*() const noexcept {
                    return *chain_it_;
                }

                pointer operator->() const noexcept {
                    return &(*chain_it_);
                }

                bool operator==(const ConstIterator& other) const noexcept {
                    return bucket_it_ == other.bucket_it_ &&
                        (bucket_it_ == bucket_end_ || chain_it_ == other.chain_it_);
                }

                bool operator!=(const ConstIterator& other) const noexcept {
                    return !(*this == other);
                }

                ConstIterator& operator++() {
                    if (bucket_it_ == bucket_end_) {
                        return *this;
                    }

                    ++chain_it_;

                    if (chain_it_ == bucket_it_->chain_.end()) {
                        ++bucket_it_;
                        skip();
                    }

                    return *this;
                }

                ConstIterator operator++(int) {
                    ConstIterator tmp = *this;
                    ++(*this);
                    return tmp;
                }

            private:
                bucket_iterator bucket_it_;
                bucket_iterator bucket_end_;
                chain_iterator chain_it_;
                void skip() {
                    while (bucket_it_ != bucket_end_ && bucket_it_->chain_.empty()) {
                        ++bucket_it_;
                    }

                    if (bucket_it_ != bucket_end_) {
                        chain_it_ = bucket_it_->chain_.begin();
                    }
                }
            };

            using iterator = typename ITable<Key, Value>::iterator;
            using const_iterator = typename ITable<Key, Value>::const_iterator;

            iterator begin() noexcept override {
                return iterator(Iterator(buckets_.begin(), buckets_.end()));
            }

            iterator end() noexcept override {
                return iterator(Iterator(buckets_.end(), buckets_.end()));
            }

            const_iterator begin() const noexcept override {
                return const_iterator(ConstIterator(buckets_.begin(), buckets_.end()));
            }

            const_iterator end() const noexcept override {
                return const_iterator(ConstIterator(buckets_.end(), buckets_.end()));
            }

            const_iterator cbegin() const noexcept override {
                return const_iterator(ConstIterator(buckets_.cbegin(), buckets_.cend()));
            }

            const_iterator cend() const noexcept override {
                return const_iterator(ConstIterator(buckets_.cend(), buckets_.cend()));
            }

        private:
            struct Bucket {
                containers::List<value_type> chain_;
            };

            containers::Vector<Bucket> buckets_;
            Hasher hasher_;
            Equal key_equal_;
            size_type num_elements_ = 0;
            size_type split_index_ = 0;
            size_type level_ = 0;
            size_type init_size_ = 0;

            mutable size_type count_ = 0;

            double load_factor_ = 0.75;

            size_type get_bucket_index(const key_type& key) const noexcept {
                size_type base = init_size_ * (1ull << level_);
                size_type h = hasher_(key) % (base << 1);
                if (h < base) return h;
                else {
                    size_type second = h - base;
                    if (second < split_index_) return h;
                    else return h % base;
                }
            }

            void expand() {
                size_type old_base = init_size_ * (1ull << level_);
                size_type old_split = split_index_;

                buckets_.push_back(Bucket());

                split_index_ = (old_split + 1) % old_base;
                if (split_index_ == 0) {
                    ++level_;
                }

                containers::Vector<value_type> moving;
                moving.reserve(buckets_[old_split].chain_.size());

                auto it = buckets_[old_split].chain_.begin();
                auto end = buckets_[old_split].chain_.end();
                while (it != end) {
                    ++count_;
                    size_type new_index = get_bucket_index(it->first);
                    if (new_index != old_split) {
                        moving.push_back(std::move(*it));
                        it = buckets_[old_split].chain_.erase(it);
                    }
                    else {
                        ++it;
                    }
                }

                for (auto& kv : moving) {
                    ++count_;
                    size_type idx = get_bucket_index(kv.first);
                    buckets_[idx].chain_.push_back(std::move(kv));
                }
            }

            template<typename K, typename V>
            void insert_impl(K&& key, V&& value) {
                ++count_;

                if (num_elements_ > buckets_.size() * load_factor_) {
                    expand();
                }
                size_type index = get_bucket_index(key);
                Bucket& bucket = buckets_[index];

                for (auto&& [k, v] : bucket.chain_) {
                    ++count_;
                    if (key_equal_(k, key)) {
                        v = std::forward<V>(value);
                        return;
                    }
                }

                bucket.chain_.push_back({ std::forward<K>(key), std::forward<V>(value) });
                ++num_elements_;
            }
    };

}