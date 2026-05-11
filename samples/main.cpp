#include <iostream>
#include <fstream>
#include <windows.h>
#include "avl_table.h"
#include "hash_table.h"
#include "array_table.h"
#include "sorted_table.h"

using namespace std;



ArrayTable arrayTable(100);
SortedTable sortedTable(100);
AVLTable avlTable;
HashTable hashTable(100);


ofstream logFile;


Polinom inputPolinom() {
    Polinom p;
    int n;

    cout << "Сколько мономов будет в полиноме? ";
    cin >> n;

    for (int i = 0; i < n; i++) {
        cout << "\nМоном номер " << (i + 1) << ":" << endl;

        double coef;
        int x, y, z;

        cout << "  Введите коэффициент: ";
        cin >> coef;

        cout << "  Введите степень x (0-9): ";
        cin >> x;

        cout << "  Введите степень y (0-9): ";
        cin >> y;

        cout << "  Введите степень z (0-9): ";
        cin >> z;

        p.inputMonom(coef, x, y, z);
    }

    return p;
}


void logOperation(string operation, string key) {
    cout << "\n--- " << operation << " (ключ: \"" << key << "\") ---" << endl;
    cout << "Неупорядоченный массив: " << arrayTable.getOperations() << " операций" << endl;
    cout << "Отсортированный массив: " << sortedTable.getOperations() << " операций" << endl;
    cout << "AVL дерево: " << avlTable.getOperations() << " операций" << endl;
    cout << "Хэш-таблица: " << hashTable.getOperations() << " операций" << endl;

    // Записываем в файл
    if (logFile.is_open()) {
        logFile << "\n" << operation << " (\"" << key << "\")" << endl;
        logFile << "Массив: " << arrayTable.getOperations() << " операций" << endl;
        logFile << "Сорт. массив: " << sortedTable.getOperations() << " операций" << endl;
        logFile << "AVL: " << avlTable.getOperations() << " операций" << endl;
        logFile << "Хэш: " << hashTable.getOperations() << " операций" << endl;
    }
}


void addPolinom() {
    string name;
    cout << "\nВведите имя полинома: ";
    cin >> name;

    Polinom p = inputPolinom();

    cout << "\nПолином: " << p << endl;

    // Добавляем во все 4 таблицы
    arrayTable.insert(name, p);
    sortedTable.insert(name, p);
    avlTable.insert(name, p);
    hashTable.insert(name, p);

    logOperation("Вставка", name);
}


void findPolinom() {
    string name;
    cout << "\nВведите имя полинома для поиска: ";
    cin >> name;

    Polinom result;

    // Ищем в массиве (первой таблице)
    if (arrayTable.find(name, result)) {
        cout << "\nНайдено: " << result << endl;
    }
    else {
        cout << "\nПолином не найден!" << endl;
        return;
    }

    // Ищем в остальных таблицах тоже (для подсчёта операций)
    sortedTable.find(name, result);
    avlTable.find(name, result);
    hashTable.find(name, result);

    logOperation("Поиск", name);
}

void deletePolinom() {
    string name;
    cout << "\nВведите имя полинома для удаления: ";
    cin >> name;

    bool found1 = arrayTable.remove(name);
    bool found2 = sortedTable.remove(name);
    bool found3 = avlTable.remove(name);
    bool found4 = hashTable.remove(name);

    if (found1) {
        cout << "\nПолином удалён!" << endl;
    }
    else {
        cout << "\nПолином не найден!" << endl;
    }

    logOperation("Удаление", name);
}


void doArithmetic() {
    string name1, name2;
    cout << "\nВведите имя первого полинома: ";
    cin >> name1;
    cout << "Введите имя второго полинома: ";
    cin >> name2;

    Polinom p1, p2;

    if (!avlTable.find(name1, p1)) {
        cout << "Полином \"" << name1 << "\" не найден!" << endl;
        return;
    }

    if (!avlTable.find(name2, p2)) {
        cout << "Полином \"" << name2 << "\" не найден!" << endl;
        return;
    }

    cout << "\n" << name1 << " = " << p1 << endl;
    cout << name2 << " = " << p2 << endl;

    cout << "\nВыберите операцию:" << endl;
    cout << "1. Сложение (+)" << endl;
    cout << "2. Вычитание (-)" << endl;
    cout << "3. Умножение (*)" << endl;

    int choice;
    cin >> choice;

    Polinom result;

    if (choice == 1) {
        result = p1 + p2;
        cout << "\nРезультат: " << result << endl;
    }
    else if (choice == 2) {
        result = p1 - p2;
        cout << "\nРезультат: " << result << endl;
    }
    else if (choice == 3) {
        result = p1 * p2;
        cout << "\nРезультат: " << result << endl;
    }
    else {
        cout << "Неверный выбор!" << endl;
        return;
    }

    cout << "\nСохранить результат в таблицы? (1 - да, 0 - нет): ";
    int save;
    cin >> save;

    if (save == 1) {
        string newName;
        cout << "Введите имя для результата: ";
        cin >> newName;

        arrayTable.insert(newName, result);
        sortedTable.insert(newName, result);
        avlTable.insert(newName, result);
        hashTable.insert(newName, result);

        logOperation("Вставка результата", newName);

        cout << "Результат сохранён как \"" << newName << "\"" << endl;
    }
}

// Главное меню
void printMenu() {
    cout << "\n======================================" << endl;
    cout << "  ТАБЛИЦЫ ДЛЯ ХРАНЕНИЯ ПОЛИНОМОВ" << endl;
    cout << "======================================" << endl;
    cout << "1. Добавить полином" << endl;
    cout << "2. Найти полином" << endl;
    cout << "3. Удалить полином" << endl;
    cout << "4. Арифметические операции" << endl;
    cout << "0. Выход" << endl;
    cout << "======================================" << endl;
    cout << "Ваш выбор: ";
}

int main() {
    
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);

   
    logFile.open("log.txt");
    if (logFile.is_open()) {
        logFile << "=== ЛОГ РАБОТЫ С ТАБЛИЦАМИ ===" << endl;
    }

    cout << "Добро пожаловать в программу работы с таблицами!" << endl;
    cout << "\nИспользуются четыре таблицы:" << endl;
    cout << "1. Неупорядоченный массив (линейный поиск)" << endl;
    cout << "2. Отсортированный массив (бинарный поиск)" << endl;
    cout << "3. AVL-дерево (сбалансированное бинарное дерево)" << endl;
    cout << "4. Хэш-таблица (квадратичное пробирование)" << endl;

    cout << "\nКак вводить полиномы:" << endl;
    cout << "- Программа попросит указать количество мономов" << endl;
    cout << "- Для каждого монома нужно ввести:" << endl;
    cout << "  * Коэффициент (например: 3 или -2.5)" << endl;
    cout << "  * Степени x, y, z (числа от 0 до 9)" << endl;

    int choice;

    while (true) {
        printMenu();
        cin >> choice;

        if (choice == 1) {
            addPolinom();
        }
        else if (choice == 2) {
            findPolinom();
        }
        else if (choice == 3) {
            deletePolinom();
        }
        else if (choice == 4) {
            doArithmetic();
        }
        else if (choice == 0) {
            cout << "\nGoodbye,world!" << endl;
            break;
        }
        else {
            cout << "Неверный выбор!" << endl;
        }
    }

    if (logFile.is_open()) {
        logFile.close();
        cout << "\nЛог сохранён в файл log.txt" << endl;
    }

    return 0;
}
