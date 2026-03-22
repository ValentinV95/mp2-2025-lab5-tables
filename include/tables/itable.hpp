#pragma once
#include <optional>

namespace tables {

    template <typename Key, typename Value>
    class ITable {
    public:
        using key_type = Key;
        using mapped_type = Value;
        using value_type = std::pair<Key, Value>;
        using size_type = size_t;
        using difference_type = ptrdiff_t;
        using reference = value_type&;
        using const_reference = const value_type&;
        using pointer = value_type*;
        using const_pointer = const value_type*;

        template<typename ValueType, typename Reference, typename Pointer>
        class basic_iterator {
        public:
            using iterator_category = std::forward_iterator_tag;
            using value_type = ValueType;
            using difference_type = ptrdiff_t;
            using pointer = Pointer;
            using reference = Reference;

            basic_iterator() = default;

            template<typename It>
            basic_iterator(It it) : pimpl_(std::make_unique<Model<It>>(std::move(it))) {}

            basic_iterator(const basic_iterator& other)
                : pimpl_(other.pimpl_ ? other.pimpl_->clone() : nullptr) {
            }
            basic_iterator& operator=(const basic_iterator& other) {
                if (this == &other) {
                    return *this;
                }
                pimpl_ = other.pimpl_ ? other.pimpl_->clone() : nullptr;
                return *this;
            }

            basic_iterator(basic_iterator&&) noexcept = default;
            basic_iterator& operator=(basic_iterator&&) noexcept = default;

            basic_iterator& operator++() noexcept {
                pimpl_->inc();
                return *this;
            }

            basic_iterator operator++(int) noexcept {
                basic_iterator tmp = *this;
                pimpl_->inc();
                return tmp;
            }

            Reference operator*() const noexcept { return pimpl_->deref(); }

            Pointer operator->() const noexcept { return &pimpl_->deref(); }

            bool operator==(const basic_iterator& other) const noexcept {
                return pimpl_->eq(*other.pimpl_);
            }

            bool operator!=(const basic_iterator& other) const noexcept {
                return !(*this == other);
            }

        protected:
            struct Concept {
                virtual ~Concept() = default;
                virtual void inc() noexcept = 0;
                virtual bool eq(const Concept& other) const noexcept = 0;
                virtual Reference deref() const noexcept = 0;
                virtual std::unique_ptr<Concept> clone() const = 0;
            };

            template<typename It>
            struct Model final : Concept {
                It it;

                Model(It it) : it(std::move(it)) {}

                void inc() noexcept override { ++it; }

                bool eq(const Concept& other) const noexcept override {
                    return it == static_cast<const Model&>(other).it;
                }

                Reference deref() const noexcept override { return *it; }

                std::unique_ptr<Concept> clone() const override {
                    return std::make_unique<Model>(it);
                }
            };

            std::unique_ptr<Concept> pimpl_;
        };

        using iterator = basic_iterator<value_type, reference, pointer>;
        using const_iterator = basic_iterator<const value_type, const_reference, const_pointer>;

        virtual ~ITable() = default;

        virtual void insert(const key_type& key, const mapped_type& value) = 0;
        virtual void insert(key_type&& key, const mapped_type& value) = 0;
        virtual void insert(const key_type& key, mapped_type&& value) = 0;
        virtual void insert(key_type&& key, mapped_type&& value) = 0;
        virtual std::optional<mapped_type> find(const key_type& key) const = 0;
        virtual void remove(const key_type& key) = 0;
        virtual bool contains(const key_type& key) const = 0;

        virtual size_type size() const noexcept = 0;
        virtual bool empty() const noexcept = 0;
        virtual size_type op_count() const noexcept = 0;
        virtual void reset_op_count() noexcept = 0;
        virtual std::string type_name() const noexcept = 0;
        virtual void clear() noexcept = 0;

        virtual iterator begin() noexcept = 0;
        virtual iterator end() noexcept = 0;
        virtual const_iterator begin() const noexcept = 0;
        virtual const_iterator end() const noexcept = 0;
        virtual const_iterator cbegin() const noexcept = 0;
        virtual const_iterator cend() const noexcept = 0;
    };

}