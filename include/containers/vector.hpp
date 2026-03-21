#pragma once

#include <initializer_list>
#include <exception>
#include <stdexcept>
#include <utility>
#include <algorithm>
#include <memory>
#include <iterator>

template<typename T>
class Vector {
public:
	using value_type = T;
	using size_type = std::size_t;
	using difference_type = std::ptrdiff_t;
	using reference = T&;
	using const_reference = const T&;
	using pointer = T*;
	using const_pointer = const T*;

	class Iterator {
	public:
		using iterator_category = std::random_access_iterator_tag;
		using value_type = T;
		using difference_type = std::ptrdiff_t;
		using pointer = T*;
		using reference = T&;

		Iterator(pointer ptr = nullptr) : ptr_(ptr) {}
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

		bool operator==(const Iterator& other) const noexcept { return ptr_ == other.ptr_; }
		bool operator!=(const Iterator& other) const noexcept { return ptr_ != other.ptr_; }
		bool operator<(const Iterator& other) const noexcept { return ptr_ < other.ptr_; }
		bool operator>(const Iterator& other) const noexcept { return ptr_ > other.ptr_; }
		bool operator<=(const Iterator& other) const noexcept { return ptr_ <= other.ptr_; }
		bool operator>=(const Iterator& other) const noexcept { return ptr_ >= other.ptr_; }

	private:
		pointer ptr_;
		friend class Vector<value_type>;
	};

	class ConstIterator {
	public:
		using iterator_category = std::random_access_iterator_tag;
		using value_type = T;
		using difference_type = std::ptrdiff_t;
		using pointer = const T*;
		using reference = const T&;

		ConstIterator(const_pointer ptr = nullptr) : ptr_(ptr) {}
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

		bool operator==(const ConstIterator& other) const noexcept { return ptr_ == other.ptr_; }
		bool operator!=(const ConstIterator& other) const noexcept { return ptr_ != other.ptr_; }
		bool operator<(const ConstIterator& other) const noexcept { return ptr_ < other.ptr_; }
		bool operator>(const ConstIterator& other) const noexcept { return ptr_ > other.ptr_; }
		bool operator<=(const ConstIterator& other) const noexcept { return ptr_ <= other.ptr_; }
		bool operator>=(const ConstIterator& other) const noexcept { return ptr_ >= other.ptr_; }

	private:
		pointer ptr_;
		friend class Vector<value_type>;
	};

	using iterator = Iterator;
	using const_iterator = ConstIterator;

	Vector() = default;
	Vector(size_type n) : buf_(n) {
		std::uninitialized_value_construct_n(buf_.begin_, n);
		buf_.end_ = buf_.begin_ + n;
	}
	Vector(const Vector& other) {
		Buffer new_buf(other.size());
		std::uninitialized_copy(other.begin(), other.end(), new_buf.begin_);
		new_buf.end_ = new_buf.begin_ + other.size();
		buf_ = std::move(new_buf);
	}
	Vector(Vector&& other) noexcept : buf_(std::move(other.buf_)) {}
	template<typename Iter>
	Vector(Iter first, Iter last) {
		auto n = std::distance(first, last);
		reserve(n);
		std::uninitialized_copy(first, last, buf_.begin_);
		buf_.end_ += n;
	}
	Vector(std::initializer_list<value_type> init) : Vector(init.begin(), init.end()) {}
	~Vector() { clear(); }

	Vector& operator=(const Vector& other) {
		Vector tmp(other);
		swap(*this, tmp);
		return *this;
	}
	Vector& operator=(Vector&& other) noexcept {
		buf_ = std::move(other.buf_);
		return *this;
	}

	void reserve(size_type new_cap) {
		if (new_cap <= capacity()) return;

		Buffer new_buf(new_cap);
		buf_.move_elements_to(new_buf);
		buf_.destroy_all();
		Buffer::swap(buf_, new_buf);
	}

	void resize(size_type count, const_reference value) {
		if (count < size()) {
			std::destroy(buf_.begin_ + count, buf_.end_);
			buf_.end_ = buf_.begin_ + count;
		}
		else if (count > size()) {
			if (count > capacity()) {
				reserve(count);
				for (size_type i = size(); i < count; ++i) {
					std::construct_at(buf_.end_, value);
					++buf_.end_;
				}
			}
		}
	}

	void resize(size_type count) {
		resize(count, value_type());
	}

	template<typename... Args>
	void emplace_back(Args&&... args) {
		if (buf_.end_ == buf_.capacity_) {
			reallocate_and_construct(buf_.end_, std::forward<Args>(args)...);
		}
		else {
			std::construct_at(buf_.end_, std::forward<Args>(args)...);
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
			reallocate_and_construct(buf_.begin_ + index, std::forward<Args>(args)...);
		}
		else {
			if (index < size()) {
				std::construct_at(buf_.end_, std::move_if_noexcept(*(buf_.end_ - 1)));
				++buf_.end_;

				std::move_backward(buf_.begin_ + index, buf_.end_ - 2, buf_.end_ - 1);

				std::destroy_at(buf_.begin_ + index);
				std::construct_at(buf_.begin_ + index, std::forward<Args>(args)...);
			}
			else {
				std::construct_at(buf_.end_, std::forward<Args>(args)...);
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

		Buffer new_buf(size());
		buf_.move_elements_to(new_buf);
		buf_.destroy_all();
		Buffer::swap(buf_, new_buf);
	}

	iterator erase(const_iterator pos) {
		pointer erase_pos = buf_.begin_ + (pos - cbegin());
		if (erase_pos != buf_.end_ - 1) {
			std::move(erase_pos + 1, buf_.end_, erase_pos);
		}
		--buf_.end_;
		std::destroy_at(buf_.end_);
		return iterator(erase_pos);
	}

	void pop_back() {
		if (empty()) throw std::out_of_range("Vector::pop_back on empty vector");
		--buf_.end_;
		std::destroy_at(buf_.end_);
	}

	void clear() noexcept {
		std::destroy(buf_.begin_, buf_.end_);
		buf_.end_ = buf_.begin_;
	}

	size_type size() const noexcept { return buf_.size(); }
	size_type capacity() const noexcept { return buf_.capacity(); }
	bool empty() const noexcept { return buf_.empty(); }
	T& operator[](size_type index) noexcept { return buf_.begin_[index]; }
	const T& operator[](size_type index) const noexcept { return buf_.begin_[index]; }
	T& at(size_type index) {
		if (index >= size()) throw std::out_of_range("Vector::at - index out of range");
		return buf_.begin_[index];
	}
	const T& at(size_type index) const {
		if (index >= size()) throw std::out_of_range("Vector::at - index out of range");
		return buf_.begin_[index];
	}
	T* data() noexcept { return buf_.data(); }
	const T* data() const noexcept { return buf_.data(); }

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

	friend void swap(Vector& lhs, Vector& rhs) noexcept {
		Buffer::swap(lhs.buf_, rhs.buf_);
	}

	const_iterator begin() const noexcept { return const_iterator(buf_.begin_); }
	const_iterator end() const noexcept { return const_iterator(buf_.end_); }
	const_iterator cbegin() const noexcept { return begin(); }
	const_iterator cend() const noexcept { return end(); }
	iterator begin() noexcept { return iterator(buf_.begin_); }
	iterator end() noexcept { return iterator(buf_.end_); }

private:

	static pointer allocate(size_type n) {
		return n != 0 ? static_cast<T*>(::operator new(sizeof(value_type) * n)) : nullptr;
	}
	static void deallocate(pointer ptr) noexcept {
		if (ptr) {
			::operator delete(ptr);
		}
	}

	struct Buffer {
		pointer begin_ = nullptr;
		pointer end_ = nullptr;
		pointer capacity_ = nullptr;

		Buffer() = default;

		explicit Buffer(size_type n) : begin_(allocate(n)), end_(begin_), capacity_(begin_ + n) {}

		void destroy_all() noexcept {
			std::destroy(begin_, end_);
			end_ = begin_;
		}

		~Buffer() {
			destroy_all();
			deallocate(begin_);
		}

		Buffer(const Buffer&) = delete;
		Buffer& operator=(const Buffer&) = delete;

		Buffer(Buffer&& other) noexcept
			: begin_(std::exchange(other.begin_, nullptr))
			, end_(std::exchange(other.end_, nullptr))
			, capacity_(std::exchange(other.capacity_, nullptr)) {
		}

		Buffer& operator=(Buffer&& other) noexcept {
			Buffer tmp(std::move(other));
			swap(*this, tmp);
			return *this;
		}

		void move_elements_to(Buffer& dest) {
			try {
				std::uninitialized_move(begin_, end_, dest.begin_);
				dest.end_ = dest.begin_ + size();
			}
			catch (...) {
				std::destroy(dest.begin_, dest.end_);
				throw;
			}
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

	template<typename... Args>
	void reallocate_and_construct(pointer pos, Args&&... args) {
		size_type new_cap = capacity() == 0 ? 1 : capacity() * 2;
		size_type index = pos - buf_.begin_;

		Buffer new_buf(new_cap);

		try {
			std::uninitialized_move(buf_.begin_, buf_.begin_ + index, new_buf.begin_);

			std::construct_at(new_buf.begin_ + index, std::forward<Args>(args)...);

			std::uninitialized_move(buf_.begin_ + index, buf_.end_,
				new_buf.begin_ + index + 1);

			new_buf.end_ = new_buf.begin_ + size() + 1;
		}
		catch (...) {
			std::destroy(new_buf.begin_, new_buf.end_);
			throw;
		}

		std::destroy(buf_.begin_, buf_.end_);
		Buffer::swap(buf_, new_buf);
	}
};

