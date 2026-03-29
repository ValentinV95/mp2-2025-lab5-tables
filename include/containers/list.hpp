#pragma once
#include <utility>
#include <stdexcept>
#include <initializer_list>
#include <type_traits>
#include <memory>
#include <iterator>

namespace containers {

template <typename T, typename Allocator = std::allocator<T>>
class List {
private:
    struct Node;
public:
    using value_type = T;
    using allocator_type = Allocator;
    using size_type = size_t;
    using difference_type = ptrdiff_t;
    using reference = T&;
    using const_reference = const T&;
    using pointer = typename std::allocator_traits<Allocator>::pointer;
    using const_pointer = typename std::allocator_traits<Allocator>::const_pointer;

    using NodeType = Node;
    using NodeAllocator = typename std::allocator_traits<Allocator>::
        template rebind_alloc<NodeType>;
    using AllocTraits = std::allocator_traits<NodeAllocator>;

    class Iterator {
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = T;
        using difference_type = ptrdiff_t;
        using pointer = T*;
        using reference = T&;

        Iterator(NodeType* node = nullptr) : curr_(node) {}
        Iterator(const Iterator&) = default;
        Iterator& operator=(const Iterator&) = default;
        reference operator*() const noexcept { return curr_->data_; }
        pointer operator->() const noexcept { return &curr_->data_; }

        Iterator& operator++() noexcept {
            curr_ = curr_->next_;
            return *this;
        }

        Iterator operator++(int) noexcept {
            Iterator tmp = *this;
            ++(*this);
            return tmp;
        }

        Iterator& operator--() noexcept {
            curr_ = curr_->prev_;
            return *this;
        }

        Iterator operator--(int) noexcept {
            Iterator tmp = *this;
            --(*this);
            return tmp;
        }

        bool operator==(const Iterator& other) const noexcept {
            return curr_ == other.curr_;
        }

        bool operator!=(const Iterator& other) const noexcept {
            return curr_ != other.curr_;
        }

    private:
        NodeType* curr_;

        friend class List;
    };

    class ConstIterator {
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = T;
        using difference_type = ptrdiff_t;
        using pointer = const T*;
        using reference = const T&;

        ConstIterator(const NodeType* node = nullptr) : curr_(node) {}
        ConstIterator(const ConstIterator&) = default;
        ConstIterator& operator=(const ConstIterator&) = default;
        const_reference operator*() const noexcept { return curr_->data_; }
        const_pointer operator->() const noexcept { return &curr_->data_; }

        ConstIterator& operator++() noexcept {
            curr_ = curr_->next_;
            return *this;
        }

        ConstIterator operator++(int) noexcept {
            ConstIterator tmp = *this;
            ++(*this);
            return tmp;
        }

        ConstIterator& operator--() noexcept {
            curr_ = curr_->prev_;
            return *this;
        }

        ConstIterator operator--(int) noexcept {
            ConstIterator tmp = *this;
            --(*this);
            return tmp;
        }

        bool operator==(const ConstIterator& other) const noexcept {
            return curr_ == other.curr_;
        }

        bool operator!=(const ConstIterator& other) const noexcept {
            return curr_ != other.curr_;
        }
    private:
        const NodeType* curr_;

        friend class List;
    };

    using iterator = Iterator;
    using const_iterator = ConstIterator;

    List() : node_allocator_(), size_(0) {
        sentinel_.next_ = sentinel_.prev_ = &sentinel_;
    }

    List(const allocator_type& alloc)
        : node_allocator_(alloc), size_(0) {
        sentinel_.next_ = sentinel_.prev_ = &sentinel_;
    }

    template <typename Iter>
    List(Iter first, Iter last) : List() {
        insert(first, last);
    }

    List(std::initializer_list<value_type> init)
        : List(init.begin(), init.end()) {
    }

    List(const List& other)
        : node_allocator_(
            AllocTraits::select_on_container_copy_construction(
                other.node_allocator_
            )
        ), size_(0) {
        sentinel_.next_ = sentinel_.prev_ = &sentinel_;
        copy_nodes_from(other);
    }
    List(const List& other, const allocator_type& alloc)
        : node_allocator_(alloc), size_(0) {
        sentinel_.next_ = sentinel_.prev_ = &sentinel_;
        copy_nodes_from(other);
    }

    List(List&& other) noexcept
        : node_allocator_(std::move(other.node_allocator_)),
        size_(other.size_) {
        if (!other.empty()) {
            sentinel_.next_ = other.sentinel_.next_;
            sentinel_.prev_ = other.sentinel_.prev_;
            sentinel_.next_->prev_ = &sentinel_;
            sentinel_.prev_->next_ = &sentinel_;

            other.sentinel_.next_ = &other.sentinel_;
            other.sentinel_.prev_ = &other.sentinel_;
            other.size_ = 0;
        }
        else {
            sentinel_.next_ = sentinel_.prev_ = &sentinel_;
        }
    }
    List(List&& other, const allocator_type& alloc)
        : node_allocator_(alloc), size_(0) {
        if (node_allocator_ == other.node_allocator_) {
            sentinel_.next_ = other.sentinel_.next_;
            sentinel_.prev_ = other.sentinel_.prev_;
            if (!other.empty()) {
                sentinel_.next_->prev_ = &sentinel_;
                sentinel_.prev_->next_ = &sentinel_;
            }
            size_ = other.size_;
            other.sentinel_.next_ = &other.sentinel_;
            other.sentinel_.prev_ = &other.sentinel_;
            other.size_ = 0;
        } else {
            sentinel_.next_ = sentinel_.prev_ = &sentinel_;
            copy_nodes_from(other);
            other.clear();
        }
    }

    List& operator=(const List& other) {
        if constexpr (AllocTraits::propagate_on_container_copy_assignment::value) {
            List tmp(other);
            swap(*this, tmp);
        } else if (node_allocator_ == other.node_allocator_) {
            List tmp(other);
            swap(*this, tmp);
        } else {
            clear();
            copy_nodes_from(other); 
        }
        return *this;
    }

    List& operator=(List&& other) noexcept {
        List tmp(std::move(other));
        swap(*this, tmp);
        return *this;
    }
    ~List() { clear(); }

    void clear() noexcept {
        Node* curr = sentinel_.next_;
        while (curr != &sentinel_) {
            Node* next = curr->next_;
            destroy_node(curr);
            curr = next;
        }
        sentinel_.next_ = sentinel_.prev_ = &sentinel_;
        size_ = 0;
    }


    bool            empty() const noexcept { return size_ == 0; }
    size_type       size()  const noexcept { return size_; }
    reference       front()       noexcept { return sentinel_.next_->data_; }
    const_reference front() const noexcept { return sentinel_.next_->data_; }
    reference       back()        noexcept { return sentinel_.prev_->data_; }
    const_reference back()  const noexcept { return sentinel_.prev_->data_; }
    allocator_type  get_allocator() const noexcept { return allocator_type(node_allocator_); }

    iterator        begin()         noexcept { return iterator(sentinel_.next_); }
    iterator        end()           noexcept { return iterator(&sentinel_); }
    const_iterator  begin()   const noexcept { return const_iterator(sentinel_.next_); }
    const_iterator  end()     const noexcept { return const_iterator(&sentinel_); }
    const_iterator  cbegin()  const noexcept { return const_iterator(sentinel_.next_); }
    const_iterator  cend()    const noexcept { return const_iterator(&sentinel_); }

    friend void swap(List& lhs, List& rhs) noexcept {
        if (&lhs == &rhs) return;

        std::swap(lhs.sentinel_.next_, rhs.sentinel_.next_);
        std::swap(lhs.sentinel_.prev_, rhs.sentinel_.prev_);
        std::swap(lhs.size_, rhs.size_);

        if constexpr (AllocTraits::propagate_on_container_swap::value) {
            swap(lhs.node_allocator_, rhs.node_allocator_);
        }

        if (!lhs.empty()) {
            lhs.sentinel_.next_->prev_ = &lhs.sentinel_;
            lhs.sentinel_.prev_->next_ = &lhs.sentinel_;
        } else {
            lhs.sentinel_.next_ = &lhs.sentinel_;
            lhs.sentinel_.prev_ = &lhs.sentinel_;
        }

        if (!rhs.empty()) {
            rhs.sentinel_.next_->prev_ = &rhs.sentinel_;
            rhs.sentinel_.prev_->next_ = &rhs.sentinel_;
        } else {
            rhs.sentinel_.next_ = &rhs.sentinel_;
            rhs.sentinel_.prev_ = &rhs.sentinel_;
        }
    }

private:

    NodeType* create_node() {
        NodeType* p = AllocTraits::allocate(node_allocator_, 1);
        AllocTraits::construct(node_allocator_, p);
        return p;
    }

    template<typename... Args>
    NodeType* create_node(Args&&... args) {
        NodeType* p = AllocTraits::allocate(node_allocator_, 1);
        AllocTraits::construct(node_allocator_, p, std::forward<Args>(args)...);
        return p;
    }

    void destroy_node(Node* p) noexcept {
        AllocTraits::destroy(node_allocator_, p);
        AllocTraits::deallocate(node_allocator_, p, 1);
    }

    void copy_nodes_from(const List& other) {
        NodeType* curr = other.sentinel_.next_;
        NodeType* copy_prev = &sentinel_;
        try {
            while (curr != &other.sentinel_) {
                Node* p = create_node(curr->data_);
                copy_prev->next_ = p;
                p->prev_ = copy_prev;
                p->next_ = &sentinel_;
                copy_prev = p;

                curr = curr->next_;
                ++size_;
            }
        }
        catch (...) {
            clear();
            throw;
        }

        sentinel_.prev_ = copy_prev;
        copy_prev->next_ = &sentinel_;
    }

public:

    template <typename Iter>
    void insert(Iter first, Iter last) {
        while (first != last) {
            push_back(*first++);
        }
    }

    template<typename... Args>
    reference emplace_back(Args&&... args) {
        NodeType* p = create_node(std::forward<Args>(args)...);
        p->next_ = &sentinel_;
        p->prev_ = sentinel_.prev_;
        sentinel_.prev_->next_ = p;
        sentinel_.prev_ = p;
        ++size_;
        return p->data_;
    }

    template<typename... Args>
    reference emplace_front(Args&&... args) {
        NodeType* p = create_node(std::forward<Args>(args)...);
        p->next_ = sentinel_.next_;
        p->prev_ = &sentinel_;
        sentinel_.next_->prev_ = p;
        sentinel_.next_ = p;
        ++size_;
        return p->data_;
    }

    template<typename... Args>
    iterator emplace(iterator pos, Args&&... args) {
        NodeType* p = create_node(std::forward<Args>(args)...);
        NodeType* next_node = pos.curr_;
        NodeType* prev_node = next_node->prev_;

        p->next_ = next_node;
        p->prev_ = prev_node;
        prev_node->next_ = p;
        next_node->prev_ = p;

        ++size_;
        return iterator(p);
    }

    void push_back(const_reference data) { emplace_back(data); }
    void push_front(const_reference data) { emplace_front(data); }
    void push_back(T&& data) { emplace_back(std::move(data)); }
    void push_front(T&& data) { emplace_front(std::move(data)); }
    iterator insert(iterator pos, const_reference data) { return emplace(pos, data); }
    iterator insert(iterator pos, T&& data) { return emplace(pos, std::move(data)); }

    void pop_back() noexcept {
        NodeType* p = sentinel_.prev_;
        p->prev_->next_ = &sentinel_;
        sentinel_.prev_ = p->prev_;

        destroy_node(p);
        --size_;
    }
    void pop_front() noexcept {
        NodeType* p = sentinel_.next_;
        sentinel_.next_ = p->next_;
        p->next_->prev_ = &sentinel_;

        destroy_node(p);
        --size_;
    }

    iterator erase(iterator pos) noexcept {
        if (pos.curr_ == &sentinel_) {
            return end();
        }

        NodeType* p = pos.curr_;
        iterator next_it(p->next_);

        p->prev_->next_ = p->next_;
        p->next_->prev_ = p->prev_;

        destroy_node(p);
        --size_;
        return next_it;
    }


private:

    template<typename Compare = std::less<T>>
    NodeType* merge_sort(NodeType* head, Compare comp) noexcept {
        if (!head || head->next_ == &sentinel_) {
            return head;
        }

        NodeType* slow = head;
        NodeType* fast = head->next_;
        while (fast != &sentinel_ && fast->next_ != &sentinel_) {
            slow = slow->next_;
            fast = fast->next_->next_;
        }

        NodeType* mid = slow->next_;
        slow->next_ = &sentinel_;
        if (mid != &sentinel_) {
            mid->prev_ = nullptr;
        }

        NodeType* left = merge_sort(head, comp);
        NodeType* right = merge_sort(mid, comp);

        if (!left) return right;
        if (!right) return left;

        NodeType* res = nullptr;
        if (comp(left->data_, right->data_)) {
            res = left;
            left = left->next_;
        } else {
            res = right;
            right = right->next_;
        }

        NodeType* tail = res;
        tail->next_ = nullptr;
        tail->prev_ = nullptr;

        while (left != &sentinel_ && right != &sentinel_) {
            if (comp(left->data_, right->data_)) {
                tail->next_ = left;
                left->prev_ = tail;
                left = left->next_;
            } else {
                tail->next_ = right;
                right->prev_ = tail;
                right = right->next_;
            }
            tail = tail->next_;
            tail->next_ = nullptr;
        }

        if (left != &sentinel_) {
            tail->next_ = left;
            left->prev_ = tail;
            while (tail->next_ != &sentinel_) {
                tail = tail->next_;
            }
        } else if (right != &sentinel_) {
            tail->next_ = right;
            right->prev_ = tail;
            while (tail->next_ != &sentinel_) {
                tail = tail->next_;
            }
        }

        return res;
    }

public:

    template<typename Compare = std::less<value_type>>
    void sort(Compare comp) noexcept {
        if (size_ <= 1) {
            return;
        }

        NodeType* new_head = merge_sort<Compare>(sentinel_.next_, comp);

        sentinel_.next_ = new_head;
        if (new_head) {
            new_head->prev_ = &sentinel_;

            NodeType* curr = new_head;
            while (curr->next_ != &sentinel_) {
                curr = curr->next_;
            }
            sentinel_.prev_ = curr;
            curr->next_ = &sentinel_;
        }
    }
    void sort() noexcept { sort(std::less<value_type>{}); }

    template<typename Compare = std::less<value_type>>
    bool is_sorted(Compare comp) const noexcept {
        if (size_ <= 1) {
            return true;
        }

        NodeType* curr = sentinel_.next_;
        while (curr->next_ != &sentinel_) {
            if (comp(curr->next_->data_, curr->data_)) {
                return false;
            }
            curr = curr->next_;
        }
        return true;
    }

    template<typename Compare = std::less<value_type>>
    void merge(List&& other, Compare comp) noexcept {
        if (this == &other) return;
        if (!is_sorted(comp) || !other.is_sorted(comp)) return;

        NodeType* this_curr = sentinel_.next_;
        NodeType* other_curr = other.sentinel_.next_;
        while (this_curr != &sentinel_ && other_curr != &other.sentinel_) {
            if (comp(other_curr->data_, this_curr->data_)) {
                NodeType* next_other = other_curr->next_;
                other_curr->prev_ = this_curr->prev_;
                other_curr->next_ = this_curr;
                this_curr->prev_->next_ = other_curr;
                this_curr->prev_ = other_curr;
                other_curr = next_other;
                ++size_;
                --other.size_;
            }
            else {
                this_curr = this_curr->next_;
            }
        }
        while (other_curr != &other.sentinel_) {
            Node* next_other = other_curr->next_;
            other_curr->prev_ = sentinel_.prev_;
            other_curr->next_ = &sentinel_;
            sentinel_.prev_->next_ = other_curr;
            sentinel_.prev_ = other_curr;
            other_curr = next_other;
            ++size_;
            --other.size_;
        }
        other.sentinel_.next_ = &other.sentinel_;
        other.sentinel_.prev_ = &other.sentinel_;
    }

private:
    struct Node {
        value_type data_;
        NodeType* next_;
        NodeType* prev_;

        Node() : data_(), next_(this), prev_(this) {}

        template<typename... Args>
        Node(Args&&... args) : data_(std::forward<Args>(args)...), next_(nullptr), prev_(nullptr) {}
    };

    NodeType sentinel_;
    size_type size_;
    NodeAllocator node_allocator_;
};

}