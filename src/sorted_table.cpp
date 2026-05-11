#include "sorted_table.h"
#include <iostream>
using namespace std;

SortedTable::SortedTable(int cap) {
    capacity = cap;
    count = 0;
    operCount = 0;
    data = new SortedRecord[capacity];
}

SortedTable::~SortedTable() {
    delete[] data;
}

int SortedTable::binarySearch(string key) {
    int left = 0;
    int right = count - 1;

    while (left <= right) {
        operCount++;
        int mid = (left + right) / 2;

        if (data[mid].key == key) {
            return mid;
        }

        if (data[mid].key < key) {
            left = mid + 1;
        }
        else {
            right = mid - 1;
        }
    }

    return -1;  // Не найдено
}

void SortedTable::insert(string key, Polinom pol) {

    if (count >= capacity) {
        cout << "Ошибка: таблица заполнена!" << endl;
        return;
    }

    int left = 0;
    int right = count - 1;
    int pos = 0; 

    while (left <= right) {
        operCount++; 
        int mid = left + (right - left) / 2;

        if (data[mid].key == key) {
            
            data[mid].polinom = pol;
            return;
        }

        operCount++;
        if (data[mid].key < key) {
            left = mid + 1;
        }
        else {
            right = mid - 1;
        }
    }

    pos = left;

    for (int i = count; i > pos; i--) {
        operCount++; 
        data[i] = data[i - 1];
    }

    
    data[pos].key = key;
    data[pos].polinom = pol;
    count++;
}

bool SortedTable::find(string key, Polinom& result) {
    operCount = 0;

    int pos = binarySearch(key);
    if (pos != -1) {
        result = data[pos].polinom;
        return true;
    }

    return false;
}

bool SortedTable::remove(string key) {
    operCount = 0;

    int pos = binarySearch(key);
    if (pos == -1) {
        return false;
    }

    // Сдвигаем элементы влево
    for (int i = pos; i < count - 1; i++) {
        operCount++;
        data[i] = data[i + 1];
    }

    count--;
    return true;
}