#ifndef ARRAY_TABLE_H
#define ARRAY_TABLE_H

#include <string>
#include "polinom.h"

// Запись в таблице
struct Record {
    std::string key;
    Polinom polinom;
    bool used;  // Занята ли ячейка

    Record() {
        used = false;
    }
};

// Таблица на основе неупорядоченного массива
class ArrayTable {
private:
    Record* data;
    int capacity;
    int count;
    int operCount;  

public:
    ArrayTable(int cap = 100);
    ~ArrayTable();

    void insert(std::string key, Polinom pol);
    bool find(std::string key, Polinom& result);
    bool remove(std::string key);

    
    int getOperations() { return operCount; }
    void resetOperations() { operCount = 0; }
    int getCount() { return count; }
};

#endif