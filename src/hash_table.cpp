#include "hash_table.h"
#include <iostream>
using namespace std;

HashTable::HashTable(int size) {
    tableSize = size;
    elemCount = 0;
    operCount = 0;
    table = new HashCell[tableSize];
}

HashTable::~HashTable() {
    delete[] table;
}

int HashTable::hashFunction(string key) {
    int hashValue = 0;
    
   
    for (int i = 0; i < key.length(); i++) {
        hashValue = (hashValue * 31 + key[i]) % tableSize;
    }
    
    return hashValue;
}

void HashTable::insert(string key, Polinom pol) {
    operCount = 0;
    
    int hash = hashFunction(key);
    operCount++;
    
    // Квадратичное пробирование: h(k, i) = (hash + i*i) % size
    int i = 0;
    while (i < tableSize) {
        int index = (hash + i * i) % tableSize;
        operCount++;
        
        // Если ячейка пустая или удалённая - можем вставить
        if (table[index].status == EMPTY || table[index].status == DELETED) {
            table[index].key = key;
            table[index].polinom = pol;
            table[index].status = OCCUPIED;
            elemCount++;
            return;
        }
        
        // Если ключ уже есть - обновляем
        if (table[index].status == OCCUPIED && table[index].key == key) {
            table[index].polinom = pol;
            return;
        }
        
        i++;
    }
    
    // Таблица заполнена
    cout << "Ошибка: хэш-таблица заполнена!" << endl;
}

bool HashTable::find(string key, Polinom& result) {
    operCount = 0;
    
    int hash = hashFunction(key);
    operCount++;
    
    
    int i = 0;
    while (i < tableSize) {
        int index = (hash + i * i) % tableSize;
        operCount++;
        
        // Если пустая ячейка - элемента нет
        if (table[index].status == EMPTY) {
            return false;
        }
        
        // Если нашли - возвращаем
        if (table[index].status == OCCUPIED && table[index].key == key) {
            result = table[index].polinom;
            return true;
        }
        
        i++;
    }
    
    return false;
}

bool HashTable::remove(string key) {
    operCount = 0;
    
    int hash = hashFunction(key);
    operCount++;
    
    
    int i = 0;
    while (i < tableSize) {
        int index = (hash + i * i) % tableSize;
        operCount++;
        
        // Если пустая ячейка - элемента нет
        if (table[index].status == EMPTY) {
            return false;
        }
        
        // Если нашли - помечаем как DELETED
        if (table[index].status == OCCUPIED && table[index].key == key) {
            table[index].status = DELETED;
            elemCount--;
            return true;
        }
        
        i++;
    }
    
    return false;
}
