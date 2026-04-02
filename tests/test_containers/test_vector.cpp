#include "containers/vector.hpp"
#include <gtest/gtest.h>
#include <gtest/internal/gtest-type-util.h>
#include <string>
#include <type_traits>
#include <utility>
#include <memory>
#include <stdexcept>
#include <algorithm>
#include <cstdint>
#include <vector>
#include <iterator>

namespace {

    struct Tracker {
        static size_t copy_count_;
        static size_t move_count_;
        static size_t default_count_;
        static size_t destruct_count_;

        size_t value_;

        Tracker() : value_(0) { ++default_count_; }
        Tracker(size_t v) : value_(v) { ++default_count_; }
        Tracker(const Tracker& other) : value_(other.value_) { ++copy_count_; }
        Tracker(Tracker&& other) noexcept : value_(std::exchange(other.value_, 0)) { ++move_count_; }
        ~Tracker() { ++destruct_count_; }

        Tracker& operator=(const Tracker& other) {
            if (this != &other) {
                value_ = other.value_;
                ++copy_count_;
            }
            return *this;
        }

        Tracker& operator=(Tracker&& other) noexcept {
            if (this != &other) {
                value_ = std::exchange(other.value_, 0);
                ++move_count_;
            }
            return *this;
        }

        bool operator==(const Tracker& other) const noexcept { return value_ == other.value_; }
        bool operator!=(const Tracker& other) const noexcept { return !(*this == other); }

        static void reset_counts() {
            copy_count_ = move_count_ = default_count_ = destruct_count_ = 0;
        }
    };

    size_t Tracker::copy_count_ = 0;
    size_t Tracker::move_count_ = 0;
    size_t Tracker::default_count_ = 0;
    size_t Tracker::destruct_count_ = 0;

    struct ThrowingType {
        static bool should_throw_;
        size_t value_;

        ThrowingType(size_t v = 0) : value_(v) {
            if (should_throw_) throw std::runtime_error("Construction failed");
        }

        ThrowingType(const ThrowingType& other) : value_(other.value_) {
            if (should_throw_) throw std::runtime_error("Copy construction failed");
        }

        ThrowingType& operator=(const ThrowingType& other) {
            if (this != &other) {
                value_ = other.value_;
                if (should_throw_) throw std::runtime_error("Copy assignment failed");
            }
            return *this;
        }

        ThrowingType(ThrowingType&& other) noexcept(false) : value_(other.value_) {
            if (should_throw_) throw std::runtime_error("Move construction failed");
        }

        ThrowingType& operator=(ThrowingType&& other) noexcept(false) {
            if (this != &other) {
                value_ = other.value_;
                if (should_throw_) throw std::runtime_error("Move assignment failed");
            }
            return *this;
        }

        bool operator==(const ThrowingType& other) const { return value_ == other.value_; }
    };

    bool ThrowingType::should_throw_ = false;

    class Matrix {
    public:
        Matrix(size_t rows = 5, size_t cols = 5) : data_(rows * cols), rows_(rows), cols_(cols) {}

        bool operator==(const Matrix& other) const {
            if (rows_ != other.rows_ || cols_ != other.cols_) return false;
            return std::equal(data_.begin(), data_.end(), other.data_.begin());
        }

        bool operator!=(const Matrix& other) const { return !(*this == other); }

    private:
        containers::Vector<double> data_;
        size_t rows_;
        size_t cols_;
    };

    template <typename T>
    std::vector<T> create_sequence(size_t n) {
        std::vector<T> result(n);
        if constexpr (std::is_same_v<T, std::string>) {
            std::transform(result.begin(), result.end(), result.begin(),
                [i = 0](auto&) mutable { return std::string(1, 'a' + (i++ % 26)); });
        } else if constexpr (std::is_same_v<T, std::pair<int32_t, int32_t>>) {
            std::transform(result.begin(), result.end(), result.begin(),
                [i = 0](auto&) mutable { return std::make_pair(i, i++); });
        } else {
            std::fill(result.begin(), result.end(), T{});
        }
        return result;
    }

    template<typename T>
    class VectorTest : public ::testing::Test {
    protected:
        T create() {
            if constexpr (std::is_same_v<T, Matrix>) {
                return Matrix(5, 5);
            } else if constexpr (std::is_same_v<T, std::string>) {
                return std::string(100, 'x');
            } else if constexpr (std::is_same_v<T, std::pair<int32_t, int32_t>>) {
                return std::make_pair(42, 42);
            } else {
                return T();
            }
        }

        std::vector<T> create_sequence(size_t n) {
            return ::create_sequence<T>(n);
        }
    };

    using MyTypes = ::testing::Types<std::string, Matrix, std::pair<int32_t, int32_t>, Tracker>;
}


TYPED_TEST_SUITE(VectorTest, MyTypes);

TYPED_TEST(VectorTest, can_create_empty_vector) {
    ASSERT_NO_THROW(containers::Vector<TypeParam> vec);
    containers::Vector<TypeParam> vec;
    ASSERT_EQ(vec.size(), 0);
    ASSERT_TRUE(vec.empty());
    ASSERT_EQ(vec.capacity(), 0);
}

TYPED_TEST(VectorTest, can_create_vector_with_size) {
    containers::Vector<TypeParam> vec(5);
    ASSERT_EQ(vec.size(), 5);
    ASSERT_GE(vec.capacity(), 5);
}

TYPED_TEST(VectorTest, can_create_vector_with_size_and_value) {
    TypeParam obj = this->create();
    containers::Vector<TypeParam> vec(5, obj);
    ASSERT_EQ(vec.size(), 5);
    ASSERT_TRUE(std::all_of(vec.begin(), vec.end(), 
        [&obj](const auto& elem) {
        return elem == obj;
        }));
}

TYPED_TEST(VectorTest, can_create_vector_from_initializer_list) {
    auto seq = this->create_sequence(5);
    containers::Vector<TypeParam> vec = { seq[0], seq[1], seq[2], seq[3], seq[4] };
    ASSERT_EQ(vec.size(), 5);
    ASSERT_TRUE(std::equal(vec.begin(), vec.end(), seq.begin()));
}

TYPED_TEST(VectorTest, can_copy_vector) {
    containers::Vector<TypeParam> vec1;
    TypeParam obj = this->create();
    vec1.push_back(obj);

    containers::Vector<TypeParam> vec2(vec1);
    ASSERT_EQ(vec2.size(), 1);
    ASSERT_EQ(vec2[0], obj);
    ASSERT_EQ(vec1.size(), 1);
}

TYPED_TEST(VectorTest, can_move_vector) {
    containers::Vector<TypeParam> vec1;
    TypeParam obj = this->create();
    vec1.push_back(obj);
    auto* old_data = vec1.data();

    containers::Vector<TypeParam> vec2(std::move(vec1));
    ASSERT_EQ(vec2.size(), 1);
    ASSERT_EQ(vec2[0], obj);
    ASSERT_EQ(vec1.size(), 0);
    ASSERT_EQ(vec1.data(), nullptr);
    ASSERT_EQ(vec2.data(), old_data);
}

TEST(VectorExceptionTest, out_of_range_on_at) {
    containers::Vector<size_t> vec;
    ASSERT_THROW(vec.at(0), std::out_of_range);

    vec.push_back(1);
    ASSERT_THROW(vec.at(1), std::out_of_range);
    ASSERT_NO_THROW(vec.at(0));
}

TEST(VectorExceptionTest, out_of_range_on_front_back) {
    containers::Vector<size_t> vec;
    ASSERT_THROW(vec.front(), std::out_of_range);
    ASSERT_THROW(vec.back(), std::out_of_range);

    vec.push_back(1);
    ASSERT_NO_THROW(vec.front());
    ASSERT_NO_THROW(vec.back());
}

TEST(VectorExceptionTest, pop_back_on_empty_throws) {
    containers::Vector<size_t> vec;
    ASSERT_THROW(vec.pop_back(), std::out_of_range);

    vec.push_back(1);
    ASSERT_NO_THROW(vec.pop_back());
    ASSERT_THROW(vec.pop_back(), std::out_of_range);
}

TEST(VectorExceptionTest, strong_exception_guarantee_on_push_back) {
    containers::Vector<ThrowingType> vec;
    vec.reserve(1);
    vec.push_back(ThrowingType(1));

    ThrowingType::should_throw_ = true;

    ASSERT_THROW(vec.push_back(ThrowingType(2)), std::runtime_error);
    ASSERT_EQ(vec.size(), 1);
    ASSERT_EQ(vec[0].value_, 1);

    ThrowingType::should_throw_ = false;
}

TYPED_TEST(VectorTest, can_push_back_elements) {
    containers::Vector<TypeParam> vec;
    TypeParam obj = this->create();

    ASSERT_NO_THROW(vec.push_back(obj));
    ASSERT_EQ(vec.size(), 1);
    ASSERT_EQ(vec[0], obj);

    TypeParam obj2 = this->create();
    vec.push_back(obj2);
    ASSERT_EQ(vec.size(), 2);
    ASSERT_EQ(vec[1], obj2);
}

TYPED_TEST(VectorTest, can_push_back_move) {
    containers::Vector<TypeParam> vec;
    TypeParam obj = this->create();

    vec.push_back(std::move(obj));
    ASSERT_EQ(vec.size(), 1);
}

TYPED_TEST(VectorTest, can_emplace_back_elements) {
    containers::Vector<TypeParam> vec;
    TypeParam obj = this->create();

    ASSERT_NO_THROW(vec.emplace_back(obj));
    ASSERT_EQ(vec.size(), 1);
    ASSERT_EQ(vec[0], obj);
}

TYPED_TEST(VectorTest, can_insert_at_beginning) {
    containers::Vector<TypeParam> vec;
    TypeParam obj1 = this->create();
    TypeParam obj2 = this->create();

    vec.push_back(obj1);
    auto it = vec.insert(vec.begin(), obj2);

    ASSERT_EQ(vec.size(), 2);
    ASSERT_EQ(vec[0], obj2);
    ASSERT_EQ(vec[1], obj1);
    ASSERT_EQ(it, vec.begin());
}

TYPED_TEST(VectorTest, can_insert_in_middle) {
    auto seq = this->create_sequence(5);
    containers::Vector<TypeParam> vec;
    std::copy_n(seq.begin(), 2, std::back_inserter(vec));
    std::copy_n(seq.begin() + 3, 2, std::back_inserter(vec));

    auto it = vec.insert(vec.begin() + 2, seq[2]);

    ASSERT_EQ(vec.size(), 5);
    ASSERT_TRUE(std::equal(vec.begin(), vec.end(), seq.begin()));
    ASSERT_EQ(it, vec.begin() + 2);
}

TYPED_TEST(VectorTest, can_erase_elements) {
    containers::Vector<TypeParam> vec;
    TypeParam obj = this->create();
    vec.push_back(obj);

    auto it = vec.erase(vec.begin());
    ASSERT_EQ(vec.size(), 0);
    ASSERT_EQ(it, vec.end());
}

TYPED_TEST(VectorTest, can_erase_in_middle) {
    auto seq = this->create_sequence(5);
    containers::Vector<TypeParam> vec;
    std::copy(seq.begin(), seq.end(), std::back_inserter(vec));

    auto it = vec.erase(vec.begin() + 2);

    ASSERT_EQ(vec.size(), 4);
    ASSERT_EQ(vec[0], seq[0]);
    ASSERT_EQ(vec[1], seq[1]);
    ASSERT_EQ(vec[2], seq[3]);
    ASSERT_EQ(vec[3], seq[4]);
    ASSERT_EQ(it, vec.begin() + 2);
}

TYPED_TEST(VectorTest, can_pop_back) {
    containers::Vector<TypeParam> vec;
    TypeParam obj = this->create();
    vec.push_back(obj);

    ASSERT_NO_THROW(vec.pop_back());
    ASSERT_EQ(vec.size(), 0);
}

TYPED_TEST(VectorTest, can_clear_vector) {
    containers::Vector<TypeParam> vec;
    vec.push_back(this->create());
    vec.push_back(this->create());

    ASSERT_NO_THROW(vec.clear());
    ASSERT_TRUE(vec.empty());
}

TYPED_TEST(VectorTest, can_reserve_capacity) {
    containers::Vector<TypeParam> vec;
    ASSERT_NO_THROW(vec.reserve(10));
    ASSERT_GE(vec.capacity(), 10);
    ASSERT_EQ(vec.size(), 0);

    vec.reserve(5);
    ASSERT_GE(vec.capacity(), 10);
}

TYPED_TEST(VectorTest, can_shrink_to_fit) {
    containers::Vector<TypeParam> vec;
    vec.push_back(this->create());
    vec.reserve(100);

    size_t old_cap = vec.capacity();
    ASSERT_GE(old_cap, 100);

    vec.shrink_to_fit();
    ASSERT_LE(vec.capacity(), old_cap);
    ASSERT_GE(vec.capacity(), vec.size());
    ASSERT_EQ(vec.size(), 1);
}

TYPED_TEST(VectorTest, resize_increases_size) {
    containers::Vector<TypeParam> vec;
    TypeParam obj = this->create();

    vec.resize(5, obj);
    ASSERT_EQ(vec.size(), 5);
    ASSERT_TRUE(std::all_of(vec.begin(), vec.end(), 
        [&obj](const auto& elem) {
        return elem == obj;
        }));
}

TYPED_TEST(VectorTest, resize_decreases_size) {
    containers::Vector<TypeParam> vec;
    auto seq = this->create_sequence(10);
    std::copy(seq.begin(), seq.end(), std::back_inserter(vec));

    vec.resize(3);
    ASSERT_EQ(vec.size(), 3);
    ASSERT_TRUE(std::equal(vec.begin(), vec.end(), seq.begin()));
}

TYPED_TEST(VectorTest, can_access_front_and_back) {
    auto seq = this->create_sequence(2);
    containers::Vector<TypeParam> vec;
    std::copy(seq.begin(), seq.end(), std::back_inserter(vec));

    ASSERT_EQ(vec.front(), seq[0]);
    ASSERT_EQ(vec.back(), seq[1]);
}

TYPED_TEST(VectorTest, can_get_data_pointer) {
    containers::Vector<TypeParam> vec;
    vec.push_back(this->create());

    TypeParam* data = vec.data();
    ASSERT_NE(data, nullptr);
    ASSERT_EQ(*data, vec[0]);

    const auto& const_vec = vec;
    const TypeParam* const_data = const_vec.data();
    ASSERT_EQ(const_data, data);
}

TYPED_TEST(VectorTest, iterators_work) {
    auto seq = this->create_sequence(2);
    containers::Vector<TypeParam> vec;
    std::copy(seq.begin(), seq.end(), std::back_inserter(vec));

    auto it = vec.begin();
    ASSERT_EQ(*it, seq[0]);
    ++it;
    ASSERT_EQ(*it, seq[1]);
    ++it;
    ASSERT_EQ(it, vec.end());
}

TYPED_TEST(VectorTest, const_iterators_work) {
    containers::Vector<TypeParam> vec;
    vec.push_back(this->create());

    const auto& const_vec = vec;
    auto it = const_vec.begin();
    ASSERT_EQ(*it, vec[0]);
    ++it;
    ASSERT_EQ(it, const_vec.end());
}

TYPED_TEST(VectorTest, iterator_random_access) {
    auto seq = this->create_sequence(5);
    containers::Vector<TypeParam> vec;
    std::copy(seq.begin(), seq.end(), std::back_inserter(vec));

    auto it = vec.begin();
    it += 2;
    ASSERT_EQ(*it, seq[2]);

    auto it2 = it - 1;
    ASSERT_EQ(*it2, seq[1]);

    auto diff = it - vec.begin();
    ASSERT_EQ(diff, 2);

    ASSERT_LT(vec.begin(), it);
    ASSERT_GT(vec.end(), it);

    ASSERT_EQ(it[0], seq[2]);
    ASSERT_EQ(it[1], seq[3]);

    it -= 1;
    ASSERT_EQ(*it, seq[1]);
    it += 2;
    ASSERT_EQ(*it, seq[3]);
}

TYPED_TEST(VectorTest, can_swap_vectors) {
    containers::Vector<TypeParam> vec1;
    TypeParam obj1 = this->create();
    vec1.push_back(obj1);

    containers::Vector<TypeParam> vec2;
    TypeParam obj2 = this->create();
    vec2.push_back(obj2);

    auto* data1 = vec1.data();
    auto* data2 = vec2.data();

    std::swap(vec1, vec2);

    ASSERT_EQ(vec1.size(), 1);
    ASSERT_EQ(vec1[0], obj2);
    ASSERT_EQ(vec1.data(), data2);

    ASSERT_EQ(vec2.size(), 1);
    ASSERT_EQ(vec2[0], obj1);
    ASSERT_EQ(vec2.data(), data1);
}

TEST(VectorPerformanceTest, move_semantics_efficiency) {
    Tracker::reset_counts();
    containers::Vector<Tracker> vec;

    Tracker t1(1), t2(2);
    vec.push_back(std::move(t1));
    vec.push_back(std::move(t2));

    EXPECT_EQ(Tracker::copy_count_, 0);

    Tracker::reset_counts();
    containers::Vector<Tracker> vec2(std::move(vec));

    EXPECT_EQ(Tracker::copy_count_, 0);
}

TEST(VectorMoveOnlyTest, can_store_unique_ptr) {
    containers::Vector<std::unique_ptr<int32_t>> vec;
    vec.push_back(std::make_unique<int32_t>(42));
    vec.push_back(std::make_unique<int32_t>(43));

    ASSERT_EQ(*vec[0], 42);
    ASSERT_EQ(*vec[1], 43);

    containers::Vector<std::unique_ptr<int32_t>> vec2(std::move(vec));
    ASSERT_EQ(vec2.size(), 2);
    ASSERT_EQ(*vec2[0], 42);
    ASSERT_EQ(vec.size(), 0);
}

TEST(VectorMoveOnlyTest, can_insert_move_only) {
    containers::Vector<std::unique_ptr<int32_t>> vec;
    auto ptr = std::make_unique<int32_t>(42);

    vec.insert(vec.begin(), std::move(ptr));
    ASSERT_EQ(vec.size(), 1);
    ASSERT_EQ(*vec[0], 42);
    ASSERT_EQ(ptr, nullptr);
}

TEST(VectorMoveOnlyTest, can_emplace_back_move_only) {
    containers::Vector<std::unique_ptr<int32_t>> vec;
    vec.emplace_back(std::make_unique<int32_t>(42));
    ASSERT_EQ(vec.size(), 1);
    ASSERT_EQ(*vec[0], 42);
}

