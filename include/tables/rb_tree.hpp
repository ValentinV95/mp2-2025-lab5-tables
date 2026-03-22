#pragma once
#include "tables/itable.hpp"
#include "containers/stack.hpp"
#include <optional>
#include <limits>

namespace tables {

    template <typename Key,
        typename Value,
        typename Compare = std::less<Key>>
        class RBTreeTable final : public ITable<Key, Value> {
        private:
            struct Node;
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
            using key_compare = Compare;

            RBTreeTable()
                : root_(nullptr)
                , nil_(nullptr)
                , comp_(key_compare())
                , size_(0) {
                init_nil();
            }


            RBTreeTable(const key_compare& comp)
                : root_(nullptr)
                , nil_(nullptr)
                , comp_(comp)
                , size_(0) {
                init_nil();
            }

            ~RBTreeTable() {
                clear();
                delete nil_;
            }

            RBTreeTable(const RBTreeTable&) = delete;
            RBTreeTable& operator=(const RBTreeTable&) = delete;

            RBTreeTable(RBTreeTable&& other) noexcept
                : root_(other.root_)
                , nil_(other.nil_)
                , comp_(std::move(other.comp_))
                , size_(other.size_)
                , count_(other.count_) {
                other.root_ = nullptr;
                other.nil_ = nullptr;
                other.size_ = 0;
                other.count_ = 0;
            }

            RBTreeTable& operator=(RBTreeTable&& other) noexcept {
                RBTreeTable tmp(std::move(other));
                swap(tmp);
                return *this;
            }

            void swap(RBTreeTable& other) noexcept {
                std::swap(root_, other.root_);
                std::swap(nil_, other.nil_);
                std::swap(size_, other.size_);
                std::swap(comp_, other.comp_);
                std::swap(count_, other.count_);
            }

            void clear() noexcept override {
                if (is_nil(root_)) return;

                containers::Stack<Node*> stack;

                stack.push(root_);
                while (!stack.empty()) {
                    Node* node = stack.top();
                    stack.pop();

                    if (!is_nil(node->left_)) stack.push(node->left_);
                    if (!is_nil(node->right_)) stack.push(node->right_);

                    delete node;
                }

                root_ = nil_;
                size_ = 0;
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

                Node* curr = root_;
                while (!is_nil(curr)) {
                    ++count_;
                    if (comp_(key, curr->data_.first)) curr = curr->left_;
                    else if (comp_(curr->data_.first, key)) curr = curr->right_;
                    else return curr->data_.second;
                }
                return std::nullopt;
            }

            void remove(const key_type& key) override {
                Node* z = root_;
                while (!is_nil(z)) {
                    ++count_;
                    if (comp_(key, z->data_.first)) z = z->left_;
                    else if (comp_(z->data_.first, key)) z = z->right_;
                    else break;
                }

                if (is_nil(z)) return;

                Node* y = z;
                Node* x;
                Color y_original_color = y->color_;

                if (z->left_ == nil_) {
                    x = z->right_;
                    transplant(z, z->right_);
                }
                else if (z->right_ == nil_) {
                    x = z->left_;
                    transplant(z, z->left_);
                }
                else {
                    y = minimum(z->right_);
                    y_original_color = y->color_;
                    x = y->right_;

                    if (y->parent_ == z) x->parent_ = y;
                    else {
                        transplant(y, y->right_);
                        y->right_ = z->right_;
                        y->right_->parent_ = y;
                    }

                    transplant(z, y);
                    y->left_ = z->left_;
                    y->left_->parent_ = y;
                    y->color_ = z->color_;
                }

                delete z;
                --size_;

                if (y_original_color == Color::BLACK) remove_fix(x);
            }

            bool contains(const key_type& key) const override {
                return find(key).has_value();
            }

            size_type op_count() const noexcept override { return count_; }
            std::string type_name() const noexcept override { return "RBTreeTable"; }
            void reset_op_count() noexcept override { count_ = 0; }
            bool empty() const noexcept override { return size_ == 0; }
            size_type size() const noexcept override { return size_; }


            class Iterator {
            public:
                using iterator_category = std::forward_iterator_tag;
                using value_type = typename ITable<Key, Value>::value_type;
                using difference_type = ptrdiff_t;
                using pointer = value_type*;
                using reference = value_type&;

                Iterator(Node* node = nullptr, Node* nil = nullptr)
                    : curr_(node), nil_(nil) {
                }

                reference operator*() const noexcept { return curr_->data_; }
                pointer operator->() const noexcept { return &(curr_->data_); }

                bool operator==(const Iterator& other) const noexcept {
                    return curr_ == other.curr_;
                }

                bool operator!=(const Iterator& other) const noexcept {
                    return curr_ != other.curr_;
                }

                Iterator& operator++() noexcept {
                    if (curr_->right_ != nil_) curr_ = minimum(curr_->right_);
                    else {
                        Node* parent = curr_->parent_;
                        while (parent != nil_ && curr_ == parent->right_) {
                            curr_ = parent;
                            parent = parent->parent_;
                        }
                        curr_ = parent;
                    }
                    return *this;
                }

                Iterator operator++(int) noexcept {
                    Iterator tmp = *this;
                    ++(*this);
                    return tmp;
                }


            private:
                Node* curr_;
                Node* nil_;
                Node* minimum(Node* node) noexcept {
                    while (node->left_ != nil_) {
                        node = node->left_;
                    }
                    return node;
                }
            };

            class ConstIterator {
            public:
                using iterator_category = std::forward_iterator_tag;
                using value_type = typename ITable<Key, Value>::value_type;
                using difference_type = ptrdiff_t;
                using pointer = const value_type*;
                using reference = const value_type&;

                ConstIterator(const Node* node = nullptr, const Node* nil = nullptr)
                    : curr_(node), nil_(nil) {
                }

                ConstIterator(const Iterator& it)
                    : curr_(it.node_), nil_(it.nil_) {
                }

                reference operator*() const noexcept { return curr_->data_; }
                pointer operator->() const noexcept { return &(curr_->data_); }

                bool operator==(const ConstIterator& other) const noexcept {
                    return curr_ == other.curr_;
                }

                bool operator!=(const ConstIterator& other) const noexcept {
                    return curr_ != other.curr_;
                }

                ConstIterator& operator++() noexcept {
                    if (curr_->right_ != nil_) {
                        curr_ = minimum(curr_->right_);
                    }
                    else {
                        const Node* parent = curr_->parent_;
                        while (parent != nil_ && curr_ == parent->right_) {
                            curr_ = parent;
                            parent = parent->parent_;
                        }
                        curr_ = parent;
                    }
                    return *this;
                }

                ConstIterator operator++(int) noexcept {
                    ConstIterator tmp = *this;
                    ++(*this);
                    return tmp;
                }

            private:
                const Node* curr_;
                const Node* nil_;
                Node* minimum(Node* node) const noexcept {
                    while (node->left_ != nil_) {
                        node = node->left_;
                    }
                    return node;
                }
            };

            using iterator = typename ITable<Key, Value>::iterator;
            using const_iterator = typename ITable<Key, Value>::const_iterator;

            iterator begin() noexcept override {
                return iterator(Iterator(minimum(root_), nil_));
            }

            iterator end() noexcept override {
                return iterator(Iterator(nil_, nil_));
            }

            const_iterator begin() const noexcept override {
                return const_iterator(ConstIterator(minimum(root_), nil_));
            }

            const_iterator end() const noexcept override {
                return const_iterator(ConstIterator(nil_, nil_));
            }

            const_iterator cbegin() const noexcept override {
                return const_iterator(ConstIterator(minimum(root_), nil_));
            }

            const_iterator cend() const noexcept override {
                return const_iterator(ConstIterator(nil_, nil_));
            }

        private:
            enum class Color { RED, BLACK };
            struct Node {
                value_type data_;
                Node* left_;
                Node* right_;
                Node* parent_;
                Color color_;

                template<typename K, typename V>
                Node(K&& key, V&& value, Color c = Color::RED)
                    : data_(std::forward<K>(key), std::forward<V>(value))
                    , left_(nullptr)
                    , right_(nullptr)
                    , parent_(nullptr)
                    , color_(c) {
                }

                bool is_left_child() const noexcept {
                    return parent_ && this == parent_->left_;
                }

                bool is_right_child() const noexcept {
                    return parent_ && this == parent_->right_;
                }

                Node* grandparent() const noexcept {
                    return parent_ ? parent_->parent_ : nullptr;
                }

                Node* uncle() const noexcept {
                    auto* gp = grandparent();
                    if (!gp) return nullptr;
                    return parent_->is_left_child() ? gp->right_ : gp->left_;
                }

                Node* sibling() const noexcept {
                    if (!parent_) return nullptr;
                    return is_left_child() ? parent_->right_ : parent_->left_;
                }
            };

            Node* root_;
            Node* nil_;
            key_compare comp_;
            size_t size_;
            mutable size_t count_ = 0;

            void init_nil() {
                nil_ = new Node(key_type(), mapped_type(), Color::BLACK);
                nil_->left_ = nil_;
                nil_->right_ = nil_;
                nil_->parent_ = nil_;
                root_ = nil_;
            }

            bool is_nil(Node* node) const noexcept { return node == nil_; }

            template<typename K, typename V>
            Node* create_node(K&& key, V&& value, Color color = Color::RED) {
                Node* node = new Node(std::forward<K>(key), std::forward<V>(value), color);
                node->left_ = nil_;
                node->right_ = nil_;
                node->parent_ = nil_;
                return node;
            }

            template<typename K, typename V>
            void insert_impl(K&& key, V&& value) {
                ++count_;

                auto key_cmp = key;

                Node* parent = nil_;
                Node* curr = root_;

                while (!is_nil(curr)) {
                    ++count_;
                    parent = curr;

                    if (comp_(key_cmp, curr->data_.first)) curr = curr->left_;
                    else if (comp_(curr->data_.first, key_cmp)) curr = curr->right_;
                    else {
                        curr->data_.second = std::forward<V>(value);
                        return;
                    }
                }

                Node* p = create_node(std::forward<K>(key), std::forward<V>(value));
                p->parent_ = parent;

                if (is_nil(parent)) root_ = p;
                else if (comp_(key_cmp, parent->data_.first)) parent->left_ = p;
                else parent->right_ = p;

                ++size_;
                insert_fix(p);
            }

            void left_rotate(Node* x) noexcept {
                ++count_;
                Node* y = x->right_;

                x->right_ = y->left_;
                if (!is_nil(y->left_)) y->left_->parent_ = x;

                y->parent_ = x->parent_;

                if (is_nil(x->parent_)) root_ = y;
                else if (x == x->parent_->left_) x->parent_->left_ = y;
                else x->parent_->right_ = y;

                y->left_ = x;
                x->parent_ = y;
            }

            void right_rotate(Node* y) noexcept {
                ++count_;
                Node* x = y->left_;

                y->left_ = x->right_;
                if (!is_nil(x->right_)) x->right_->parent_ = y;

                x->parent_ = y->parent_;

                if (is_nil(y->parent_)) root_ = x;
                else if (y == y->parent_->right_) y->parent_->right_ = x;
                else y->parent_->left_ = x;

                x->right_ = y;
                y->parent_ = x;
            }

            void insert_fix(Node* z) noexcept {
                while (z->parent_->color_ == Color::RED) {
                    ++count_;
                    if (z->parent_ == z->grandparent()->left_) {
                        Node* y = z->grandparent()->right_;

                        if (y->color_ == Color::RED) {
                            z->parent_->color_ = Color::BLACK;
                            y->color_ = Color::BLACK;
                            z->grandparent()->color_ = Color::RED;
                            z = z->grandparent();
                        }
                        else {
                            if (z == z->parent_->right_) {
                                z = z->parent_;
                                left_rotate(z);
                            }
                            z->parent_->color_ = Color::BLACK;
                            z->grandparent()->color_ = Color::RED;
                            right_rotate(z->grandparent());
                        }
                    }
                    else {
                        Node* y = z->grandparent()->left_;

                        if (y->color_ == Color::RED) {
                            z->parent_->color_ = Color::BLACK;
                            y->color_ = Color::BLACK;
                            z->grandparent()->color_ = Color::RED;
                            z = z->grandparent();
                        }
                        else {
                            if (z == z->parent_->left_) {
                                z = z->parent_;
                                right_rotate(z);
                            }
                            z->parent_->color_ = Color::BLACK;
                            z->grandparent()->color_ = Color::RED;
                            left_rotate(z->grandparent());
                        }
                    }
                }

                root_->color_ = Color::BLACK;
            }

            Node* minimum(Node* node) const noexcept {
                while (!is_nil(node->left_)) {
                    ++count_;
                    node = node->left_;
                }
                return node;
            }

            Node* maximum(Node* node) const noexcept {
                while (!is_nil(node->right_)) {
                    ++count_;
                    node = node->right_;
                }
                return node;
            }

            void transplant(Node* u, Node* v) noexcept {
                ++count_;
                if (u->parent_ == nil_) root_ = v;
                else if (u == u->parent_->left_) u->parent_->left_ = v;
                else u->parent_->right_ = v;

                v->parent_ = u->parent_;
            }

            void remove_fix(Node* x) noexcept {
                while (x != root_ && x->color_ == Color::BLACK) {
                    ++count_;
                    if (x == x->parent_->left_) {
                        Node* w = x->parent_->right_;

                        if (w->color_ == Color::RED) {
                            w->color_ = Color::BLACK;
                            x->parent_->color_ = Color::RED;
                            left_rotate(x->parent_);
                            w = x->parent_->right_;
                        }

                        if (w->left_->color_ == Color::BLACK && w->right_->color_ == Color::BLACK) {
                            w->color_ = Color::RED;
                            x = x->parent_;
                        }
                        else {
                            if (w->right_->color_ == Color::BLACK) {
                                w->left_->color_ = Color::BLACK;
                                w->color_ = Color::RED;
                                right_rotate(w);
                                w = x->parent_->right_;
                            }
                            w->color_ = x->parent_->color_;
                            x->parent_->color_ = Color::BLACK;
                            w->right_->color_ = Color::BLACK;
                            left_rotate(x->parent_);
                            x = root_;
                        }
                    }
                    else {
                        Node* w = x->parent_->left_;

                        if (w->color_ == Color::RED) {
                            w->color_ = Color::BLACK;
                            x->parent_->color_ = Color::RED;
                            right_rotate(x->parent_);
                            w = x->parent_->left_;
                        }

                        if (w->right_->color_ == Color::BLACK && w->left_->color_ == Color::BLACK) {
                            w->color_ = Color::RED;
                            x = x->parent_;
                        }
                        else {
                            if (w->left_->color_ == Color::BLACK) {
                                w->right_->color_ = Color::BLACK;
                                w->color_ = Color::RED;
                                left_rotate(w);
                                w = x->parent_->left_;
                            }
                            w->color_ = x->parent_->color_;
                            x->parent_->color_ = Color::BLACK;
                            w->left_->color_ = Color::BLACK;
                            right_rotate(x->parent_);
                            x = root_;
                        }
                    }
                }
                x->color_ = Color::BLACK;
            }
    };

}