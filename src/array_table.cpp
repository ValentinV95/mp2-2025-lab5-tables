#include "array_table.h"
#include <iostream>
using namespace std;

ArrayTable::ArrayTable(int cap) {
    capacity = cap;
    count = 0;
    operCount = 0;
    data = new Record[capacity];
}

ArrayTable::~ArrayTable() {
    delete[] data;
}

void ArrayTable::insert(string key, Polinom pol) {
 
    for (int i = 0; i < count; i++) {
        operCount++; 
        if (data[i].key == key) {
          
            data[i].polinom = pol;
            return;
        }
    }

    if (count >= capacity) {
        cout << "Ошибка: таблица заполнена!" << endl;
        return;
    }

    data[count].key = key;
    data[count].polinom = pol;
    data[count].used = true; 
    count++;
}

bool ArrayTable::find(string key, Polinom& result) {
    operCount = 0;

    // Линейный поиск
    for (int i = 0; i < capacity; i++) {
        operCount++;
        if (data[i].used == true && data[i].key == key) {
            result = data[i].polinom;
            return true;
        }
    }

    return false;
}

bool ArrayTable::remove(string key) {
    operCount = 0;

    for (int i = 0; i < capacity; i++) {
        operCount++;
        if (data[i].used == true && data[i].key == key) {
            data[i].used = false;
            count--;
            return true;
        }
    }

    return false;
}