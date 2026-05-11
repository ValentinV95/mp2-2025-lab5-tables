#ifndef SORTED_TABLE_H
#define SORTED_TABLE_H

#include <string>
#include "polinom.h"

// Запись в отсортированной таблице
struct SortedRecord {
    std::string key;
    Polinom polinom;

    SortedRecord() {}
    SortedRecord(std::string k, Polinom p) {
        key = k;
        polinom = p;
    }
};

// Таблица на основе отсортированного массива
class SortedTable {
private:
    SortedRecord* data;
    int capacity;
    int count;
    int operCount;  

    // Бинарный поиск
    int binarySearch(std::string key);

public:
    SortedTable(int cap = 100);
    ~SortedTable();

    void insert(std::string key, Polinom pol);
    bool find(std::string key, Polinom& result);
    bool remove(std::string key);

    
    int getOperations() { return operCount; }
    void resetOperations() { operCount = 0; }
    int getCount() { return count; }
};

#endif