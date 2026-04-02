#include <gtest/gtest.h>
#include "containers/sorted_list.hpp"

namespace {

    TEST(SortedListTest, empty_is_empty) {
        containers::SortedList<int> list;
        EXPECT_TRUE(list.empty());
    }

    TEST(SortedListTest, empty_has_zero_size) {
        containers::SortedList<int> list;
        EXPECT_EQ(list.size(), 0);
    }

    TEST(SortedListTest, with_elements_is_not_empty) {
        containers::SortedList<int> list = { 1,5,6,3,4 };
        EXPECT_FALSE(list.empty());
    }

    TEST(SortedListTest, with_elements_has_size) {
        containers::SortedList<int> list = { 1,2,3,4 };
        EXPECT_EQ(list.size(), 4);
    }

    TEST(SortedListTest, single_element_list) {
        containers::SortedList<int> list = { 42 };
        EXPECT_FALSE(list.empty());
        EXPECT_EQ(list.size(), 1);
        EXPECT_EQ(list.front(), 42);
        EXPECT_EQ(list.back(), 42);
    }


    TEST(SortedListTest, front_is_correct) {
        containers::SortedList<int> list = { 1,2,3,4 };
        EXPECT_EQ(list.front(), 1);
    }

    TEST(SortedListTest, back_is_correct) {
        containers::SortedList<int> list = { 1,2,3,4 };
        EXPECT_EQ(list.back(), 4);
    }

    TEST(SortedListTest, can_insert_elements) {
        containers::SortedList<int> list;
        list.insert(2);
        list.insert(1);
        EXPECT_EQ(list.front(), 1);
        EXPECT_EQ(list.back(), 2);
    }

    TEST(SortedListTest, insert_duplicate_values) {
        containers::SortedList<int> list = { 1, 2, 2, 2, 3 };
        auto it = list.begin();
        EXPECT_EQ(*it++, 1);
        EXPECT_EQ(*it++, 2);
        EXPECT_EQ(*it++, 2);
        EXPECT_EQ(*it++, 2);
        EXPECT_EQ(*it++, 3);
    }

    TEST(SortedListTest, insert_same_value_multiple_times) {
        containers::SortedList<int> list;
        list.insert(5);
        list.insert(5);
        list.insert(5);
        EXPECT_EQ(list.size(), 3);
    }

    TEST(SortedListTest, insert_unique_does_not_save_duplicates) {
        containers::SortedList<int> list;
        list.insert_unique(1);
        list.insert_unique(2);
        list.insert_unique(2);
        list.insert_unique(2);
        list.insert_unique(3);
        list.insert_unique(4);
        int i = 0;
        for (const auto& x : list) {
            EXPECT_EQ(x, i + 1);
            ++i;
        }
    }

    TEST(SortedListTest, can_erase_elements) {
        containers::SortedList<int> list = { 1,2,3,4,5,6 };
        auto it = list.begin();
        auto end = list.end();
        list.erase(it);
        int i = 1;
        for (it = list.begin(); it != end; ++it) {
            EXPECT_EQ(*it, i + 1);
            ++i;
        }
    }

    TEST(SortedListTest, erase_from_empty_list) {
        containers::SortedList<int> list;
        EXPECT_NO_THROW(list.erase(list.begin()));
    }

    TEST(SortedListTest, erase_all_elements) {
        containers::SortedList<int> list = { 1, 2, 3 };
        auto it = list.begin();
        auto end = list.end();
        while (it != end) {
            it = list.erase(it);
        }
        EXPECT_TRUE(list.empty());
        EXPECT_EQ(list.size(), 0);
    }

    TEST(SortedListTest, erase_last_element) {
        containers::SortedList<int> list = { 1, 2, 3 };
        auto it = --list.end();
        list.erase(it);
        EXPECT_EQ(list.back(), 2);
        EXPECT_EQ(list.size(), 2);
    }

    TEST(SortedListTest, cleared_is_empty) {
        containers::SortedList<int> list = { 1,2,3,4,5 };
        list.clear();
        EXPECT_TRUE(list.empty());
    }

    TEST(SortedListTest, cleared_is_zero_size) {
        containers::SortedList<int> list = { 1,2,3,4,5 };
        list.clear();
        EXPECT_EQ(list.size(), 0);
    }

    TEST(SortedListTest, can_work_with_iterators) {
        containers::SortedList<int> list;
        for (size_t i = 0; i < 10; ++i) {
            list.insert(i + 1);
        }
        int i = 0;
        auto begin = list.begin();
        auto end = list.end();
        for (auto it = begin; it != end; ++it) {
            EXPECT_EQ(*it, i + 1);
            ++i;
        }
    }

    TEST(SortedListTest, iterator_invalidation) {
        containers::SortedList<int> list = { 1, 2, 3, 4, 5 };
        auto it = list.begin();
        ++it;
        list.erase(list.begin());
        EXPECT_EQ(*it, 2);
    }

    TEST(SortedListTest, const_iterators) {
        const containers::SortedList<int> list = { 1, 2, 3, 4 };
        int sum = 0;
        for (const auto& val : list) {
            sum += val;
        }
        EXPECT_EQ(sum, 10);
    }

    TEST(SortedListTest, find_existing_element) {
        containers::SortedList<int> list = { 1, 2, 3, 4, 5 };
        auto it = list.find(3);
        ASSERT_NE(it, list.end());
        EXPECT_EQ(*it, 3);
    }

    TEST(SortedListTest, find_non_existing_element) {
        containers::SortedList<int> list = { 1, 2, 3, 4, 5 };
        auto it = list.find(42);
        EXPECT_EQ(it, list.end());
    }

    TEST(SortedListTest, find_in_empty_list) {
        containers::SortedList<int> list;
        auto it = list.find(1);
        EXPECT_EQ(it, list.end());
    }

    TEST(SortedListTest, elements_are_sorted_with_other_comparator) {
        containers::SortedList<int, std::greater<int>> list = { 6,3,2,5,4,1 };
        int i = 6;
        auto it = list.begin();
        auto end = list.end();
        for (; it != end; ++it) {
            EXPECT_EQ(*it, i);
            --i;
        }
    }

    TEST(SortedListTest, copy_constructor) {
        containers::SortedList<int> list = { 1,2,3,4,5 };
        containers::SortedList<int> list1(list);
        auto it1 = list.begin();
        auto it2 = list1.begin();
        auto end1 = list.end();
        auto end2 = list.end();
        while (it1 != end1 && it2 != end2) {
            EXPECT_EQ(*it1, *it2);
            ++it1;
            ++it2;
        }
    }

    TEST(SortedListTest, copy_assign_constructor) {
        containers::SortedList<int> list = { 1,2,3,4,5 }, list1;
        list1 = list;
        auto it1 = list.begin();
        auto it2 = list1.begin();
        auto end1 = list.end();
        auto end2 = list1.end();
        while (it1 != end1 && it2 != end2) {
            EXPECT_EQ(*it1, *it2);
            ++it1;
            ++it2;
        }
    }

    TEST(SortedListTest, move_constructor) {
        containers::SortedList<int> list1 = { 1, 2, 3, 4, 5 };
        containers::SortedList<int> list2(std::move(list1));

        EXPECT_TRUE(list1.empty());
        EXPECT_EQ(list2.size(), 5);
        int i = 1;
        for (const auto& val : list2) {
            EXPECT_EQ(val, i++);
        }
    }

    TEST(SortedListTest, move_assignment) {
        containers::SortedList<int> list1 = { 1, 2, 3 };
        containers::SortedList<int> list2 = { 4, 5, 6 };

        list2 = std::move(list1);

        EXPECT_TRUE(list1.empty());
        EXPECT_EQ(list2.size(), 3);
        int i = 1;
        for (const auto& val : list2) {
            EXPECT_EQ(val, i++);
        }
    }

    TEST(SortedListTest, can_sort_elements) {
        containers::SortedList<int> list;
        const int N = 10'000;

        for (int i = N; i >= 0; --i) {
            list.insert(i);
        }

        int i = 0;
        for (const auto& x : list) {
            EXPECT_EQ(x, i);
            ++i;
        }
    }

    TEST(SortedListTest, merge_sorted_lists) {
        containers::SortedList<int> list1 = { 1,3,5,7,9 };
        containers::SortedList<int> list2 = { 0,2,4,6,8 };

        list1.merge(std::move(list2));

        EXPECT_EQ(list1.size(), 10);
        EXPECT_TRUE(list2.empty());

        int i = 0;
        for (const auto& x : list1) {
            EXPECT_EQ(x, i);
            ++i;
        }
    }

}