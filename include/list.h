#ifndef LIST_H
#define LIST_H

#include <iostream>

// хранение одного монома полинома
struct Monom {
    int degree;     // Степень в "свернутом" виде (xyz)
    double coef;    // Коэффициент
    Monom* next;    // Указатель на следующий моном

    // Конструктор
    Monom(int deg = 0, double c = 0.0, Monom* n = nullptr)
        : degree(deg), coef(c), next(n) {
    }
};

class List {
private:
    Monom* head;  

public:
    List();
    List(const List& other);
    ~List();

    List& operator=(const List& other);

    // Основные методы
    void insertSorted(int degree, double coef);  // Вставка с сохранением порядка
    void clear();                                 
    bool isEmpty();                               

    
    friend class Polinom;

    
    void print();  
};

#endif