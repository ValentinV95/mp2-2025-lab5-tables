#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include <string>
#include "polinom.h"

// Статусы ячеек хэш-таблицы
enum CellStatus {
    EMPTY,      
    OCCUPIED,   
    DELETED     //(нужно для квадратичного пробирования)
};


struct HashCell {
    std::string key;
    Polinom polinom;
    CellStatus status;
    
    HashCell() {
        status = EMPTY;
    }
};


class HashTable {
private:
    HashCell* table;
    int tableSize;
    int elemCount;  
    int operCount;  
    
    
    int hashFunction(std::string key);
    
public:
    HashTable(int size = 100);
    ~HashTable();
    
    void insert(std::string key, Polinom pol);
    bool find(std::string key, Polinom& result);
    bool remove(std::string key);
    
    
    int getOperations() { return operCount; }
    void resetOperations() { operCount = 0; }
    int getCount() { return elemCount; }
};

#endif
