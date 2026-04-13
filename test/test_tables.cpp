#include <gtest/gtest.h>
#include "avl_table.h"
#include "hash_table.h"
#include "array_table.h"
#include "sorted_table.h"
#include <string>
using namespace std;

// Тесты для неупорядоченного массива

TEST(ArrayTableTest, InsertAndFind) {
    ArrayTable table(50);
    Polinom p;
    p.inputMonom(3, 2, 0, 0);  // 3x^2

    table.insert("p1", p);

    Polinom result;
    EXPECT_TRUE(table.find("p1", result));
    EXPECT_EQ(p, result);
}

TEST(ArrayTableTest, UpdateExisting) {
    ArrayTable table(50);
    Polinom p1, p2;
    p1.inputMonom(2, 1, 0, 0);  // 2x
    p2.inputMonom(5, 1, 0, 0);  // 5x

    table.insert("test", p1);
    table.insert("test", p2);  // Обновление

    Polinom result;
    table.find("test", result);
    EXPECT_EQ(p2, result);
}

TEST(ArrayTableTest, Remove) {
    ArrayTable table(50);
    Polinom p;
    p.inputMonom(3, 2, 0, 0);

    table.insert("p1", p);
    EXPECT_TRUE(table.remove("p1"));

    Polinom result;
    EXPECT_FALSE(table.find("p1", result));
}

TEST(ArrayTableTest, LinearSearch) {
    ArrayTable table(50);
    Polinom p;
    p.inputMonom(1, 1, 0, 0);

    // Добавляем 10 элементов
    for (int i = 0; i < 10; i++) {
        string key = "p" + to_string(i);
        table.insert(key, p);
    }

    Polinom result;
    table.find("p5", result);

    // Линейный поиск - в худшем случае 10 операций
    EXPECT_LE(table.getOperations(), 10);
}

// Тесты для отсортированного массива

TEST(SortedTableTest, InsertAndFind) {
    SortedTable table(50);
    Polinom p;
    p.inputMonom(3, 2, 0, 0);  // 3x^2

    table.insert("p1", p);

    Polinom result;
    EXPECT_TRUE(table.find("p1", result));
    EXPECT_EQ(p, result);
}

TEST(SortedTableTest, UpdateExisting) {
    SortedTable table(50);
    Polinom p1, p2;
    p1.inputMonom(2, 1, 0, 0);  // 2x
    p2.inputMonom(5, 1, 0, 0);  // 5x

    table.insert("test", p1);
    table.insert("test", p2);  // Обновление

    Polinom result;
    table.find("test", result);
    EXPECT_EQ(p2, result);
}

TEST(SortedTableTest, Remove) {
    SortedTable table(50);
    Polinom p;
    p.inputMonom(3, 2, 0, 0);

    table.insert("p1", p);
    EXPECT_TRUE(table.remove("p1"));

    Polinom result;
    EXPECT_FALSE(table.find("p1", result));
}

TEST(SortedTableTest, BinarySearch) {
    SortedTable table(50);
    Polinom p;
    p.inputMonom(1, 1, 0, 0);

    // Добавляем 10 элементов
    for (int i = 0; i < 10; i++) {
        string key = "p" + to_string(i);
        table.insert(key, p);
    }

    Polinom result;
    table.find("p5", result);

    // Бинарный поиск - log(10) ≈ 4 операции
    EXPECT_LE(table.getOperations(), 5);
}

// Тесты для AVL-дерева

TEST(AVLTableTest, InsertAndFind) {
    AVLTable table;
    Polinom p;
    p.inputMonom(3, 2, 0, 0);  // 3x^2

    table.insert("p1", p);

    Polinom result;
    EXPECT_TRUE(table.find("p1", result));
    EXPECT_EQ(p, result);
}

TEST(AVLTableTest, UpdateExisting) {
    AVLTable table;
    Polinom p1, p2;
    p1.inputMonom(2, 1, 0, 0);  // 2x
    p2.inputMonom(5, 1, 0, 0);  // 5x

    table.insert("test", p1);
    table.insert("test", p2);  // Обновление

    Polinom result;
    table.find("test", result);
    EXPECT_EQ(p2, result);
}

TEST(AVLTableTest, Remove) {
    AVLTable table;
    Polinom p;
    p.inputMonom(3, 2, 0, 0);

    table.insert("p1", p);
    EXPECT_TRUE(table.remove("p1"));

    Polinom result;
    EXPECT_FALSE(table.find("p1", result));
}

TEST(AVLTableTest, RemoveNonExistent) {
    AVLTable table;
    EXPECT_FALSE(table.remove("nonexistent"));
}

TEST(AVLTableTest, MultipleInserts) {
    AVLTable table;
    Polinom p;
    p.inputMonom(1, 1, 0, 0);

    table.insert("a", p);
    table.insert("b", p);
    table.insert("c", p);
    table.insert("d", p);
    table.insert("e", p);

    Polinom result;
    EXPECT_TRUE(table.find("c", result));
}

TEST(AVLTableTest, OperationCount) {
    AVLTable table;
    Polinom p;
    p.inputMonom(5, 2, 0, 0);

    for (int i = 0; i < 10; i++) {
        string key = "p" + to_string(i);
        table.insert(key, p);
    }

    Polinom result;
    table.find("p5", result);

    // AVL дерево должно найти за log(n) операций
    EXPECT_LE(table.getOperations(), 5);
}

// Тесты для хэш-таблицы

TEST(HashTableTest, InsertAndFind) {
    HashTable table(50);
    Polinom p;
    p.inputMonom(3, 2, 0, 0);  // 3x^2

    table.insert("p1", p);

    Polinom result;
    EXPECT_TRUE(table.find("p1", result));
    EXPECT_EQ(p, result);
}

TEST(HashTableTest, UpdateExisting) {
    HashTable table(50);
    Polinom p1, p2;
    p1.inputMonom(2, 1, 0, 0);  // 2x
    p2.inputMonom(5, 1, 0, 0);  // 5x

    table.insert("test", p1);
    table.insert("test", p2);  // Обновление

    Polinom result;
    table.find("test", result);
    EXPECT_EQ(p2, result);
}

TEST(HashTableTest, Remove) {
    HashTable table(50);
    Polinom p;
    p.inputMonom(3, 2, 0, 0);

    table.insert("p1", p);
    EXPECT_TRUE(table.remove("p1"));

    Polinom result;
    EXPECT_FALSE(table.find("p1", result));
}

TEST(HashTableTest, RemoveNonExistent) {
    HashTable table(50);
    EXPECT_FALSE(table.remove("nonexistent"));
}

TEST(HashTableTest, QuadraticProbing) {
    HashTable table(10);  
    Polinom p;
    p.inputMonom(1, 1, 0, 0);

    
    for (int i = 0; i < 8; i++) {
        string key = "p" + to_string(i);
        table.insert(key, p);
    }

    Polinom result;
    EXPECT_TRUE(table.find("p5", result));
}

TEST(HashTableTest, OperationCount) {
    HashTable table(100);
    Polinom p;
    p.inputMonom(5, 2, 0, 0);

    for (int i = 0; i < 20; i++) {
        string key = "pol" + to_string(i);
        table.insert(key, p);
    }

    Polinom result;
    table.find("pol10", result);

    // Хэш-таблица должна найти быстро
    EXPECT_LE(table.getOperations(), 5);
}

// Сравнительные тесты

TEST(ComparisonTest, InsertPerformance) {
    ArrayTable arr(100);
    SortedTable sorted(100);
    AVLTable avl;
    HashTable hash(100);

    Polinom p;
    p.inputMonom(3, 2, 1, 0);

    // Вставляем одинаковые данные
    arr.insert("test", p);
    int arrOps = arr.getOperations();

    sorted.insert("test", p);
    int sortedOps = sorted.getOperations();

    avl.insert("test", p);
    int avlOps = avl.getOperations();

    hash.insert("test", p);
    int hashOps = hash.getOperations();

    // Все таблицы должны работать быстро на одном элементе
    EXPECT_LE(arrOps, 10);
    EXPECT_LE(sortedOps, 10);
    EXPECT_LE(avlOps, 10);
    EXPECT_LE(hashOps, 10);
}

TEST(ComparisonTest, FindPerformance) {
    ArrayTable arr(100);
    SortedTable sorted(100);
    AVLTable avl;
    HashTable hash(100);

    Polinom p;
    p.inputMonom(5, 2, 1, 0);

    // Добавляем 30 элементов
    for (int i = 0; i < 30; i++) {
        string key = "p" + to_string(i);
        arr.insert(key, p);
        sorted.insert(key, p);
        avl.insert(key, p);
        hash.insert(key, p);
    }

    Polinom result;

    arr.find("p15", result);
    int arrOps = arr.getOperations();

    sorted.find("p15", result);
    int sortedOps = sorted.getOperations();

    avl.find("p15", result);
    int avlOps = avl.getOperations();

    hash.find("p15", result);
    int hashOps = hash.getOperations();

    // Сравниваем производительность
    // Бинарный поиск, AVL и хэш должны быть быстрее линейного
    EXPECT_LT(sortedOps, arrOps);
    EXPECT_LT(avlOps, arrOps);
    EXPECT_LT(hashOps, arrOps);
}

TEST(ComparisonTest, DeletePerformance) {
    ArrayTable arr(100);
    SortedTable sorted(100);
    AVLTable avl;
    HashTable hash(100);

    Polinom p;
    p.inputMonom(3, 1, 1, 1);

    // Добавляем элементы
    for (int i = 0; i < 20; i++) {
        string key = "pol" + to_string(i);
        arr.insert(key, p);
        sorted.insert(key, p);
        avl.insert(key, p);
        hash.insert(key, p);
    }

    // Удаляем
    arr.remove("pol10");
    int arrOps = arr.getOperations();

    sorted.remove("pol10");
    int sortedOps = sorted.getOperations();

    avl.remove("pol10");
    int avlOps = avl.getOperations();

    hash.remove("pol10");
    int hashOps = hash.getOperations();

    // Все должны удалить быстро
    EXPECT_LE(arrOps, 25);
    EXPECT_LE(sortedOps, 25);
    EXPECT_LE(avlOps, 10);
    EXPECT_LE(hashOps, 10);
}