#include "polinom.h"
#include <iostream>
#include <cmath>
using namespace std;


Polinom::Polinom() {
    
}


Polinom::Polinom(const Polinom& other) {
    monoms = other.monoms;
}


Polinom::~Polinom() {
    
}


Polinom& Polinom::operator=(const Polinom& other) {
    if (this == &other) {
        return *this;
    }
    monoms = other.monoms;
    return *this;
}

// Добавить моном в полином
void Polinom::addMonom(int degree, double coef) {
    // Проверяем степени
    int x = degree / 100;
    int y = (degree % 100) / 10;
    int z = degree % 10;

    
    if (x > 9 || y > 9 || z > 9) {
        cout << "Ошибка! Степень переменной не может быть больше 9!" << endl;
        return;
    }

    monoms.insertSorted(degree, coef);
}


void Polinom::inputMonom(double coef, int x, int y, int z) {
    if (x > 9 || y > 9 || z > 9 || x < 0 || y < 0 || z < 0) {
        cout << "Ошибка! Степени должны быть от 0 до 9!" << endl;
        return;
    }

    int degree = x * 100 + y * 10 + z;
    addMonom(degree, coef);
}


Polinom Polinom::operator+(const Polinom& other) {
    Polinom result;

    
    Monom* curr = monoms.head->next;
    while (curr != nullptr) {
        result.addMonom(curr->degree, curr->coef);
        curr = curr->next;
    }

    
    curr = other.monoms.head->next;
    while (curr != nullptr) {
        result.addMonom(curr->degree, curr->coef);
        curr = curr->next;
    }

    return result;
}


Polinom Polinom::operator-(const Polinom& other) {
    Polinom result;

    
    Monom* curr = monoms.head->next;
    while (curr != nullptr) {
        result.addMonom(curr->degree, curr->coef);
        curr = curr->next;
    }

    
    curr = other.monoms.head->next;
    while (curr != nullptr) {
        result.addMonom(curr->degree, -curr->coef);  
        curr = curr->next;
    }

    return result;
}


Polinom Polinom::operator*(double k) {
    Polinom result;

    Monom* curr = monoms.head->next;
    while (curr != nullptr) {
        result.addMonom(curr->degree, curr->coef * k);
        curr = curr->next;
    }

    return result;
}


Polinom Polinom::operator*(const Polinom& other) {
    Polinom result;

   
    Monom* curr1 = monoms.head->next;
    while (curr1 != nullptr) {
        Monom* curr2 = other.monoms.head->next;

        while (curr2 != nullptr) {
            
            int x1 = curr1->degree / 100;
            int y1 = (curr1->degree % 100) / 10;
            int z1 = curr1->degree % 10;

            
            int x2 = curr2->degree / 100;
            int y2 = (curr2->degree % 100) / 10;
            int z2 = curr2->degree % 10;

            
            int newX = x1 + x2;
            int newY = y1 + y2;
            int newZ = z1 + z2;

            // Проверяем на превышение
            if (newX > 9 || newY > 9 || newZ > 9) {
                cout << "Ошибка! При умножении степень превысила 9!" << endl;
                cout << "Возвращаю пустой полином." << endl;
                Polinom empty;
                return empty;
            }

            
            double newCoef = curr1->coef * curr2->coef;

            
            int newDegree = newX * 100 + newY * 10 + newZ;

            
            result.addMonom(newDegree, newCoef);

            curr2 = curr2->next;
        }

        curr1 = curr1->next;
    }

    return result;
}


bool Polinom::operator==(const Polinom& other) const {
    Monom* curr1 = monoms.head->next;
    Monom* curr2 = other.monoms.head->next;

    // Идем по двум спискам параллельно
    while (curr1 != nullptr && curr2 != nullptr) {
        
        if (curr1->degree != curr2->degree) {
            return false;
        }

        
        if (fabs(curr1->coef - curr2->coef) > 0.0000001) {
            return false;
        }

        curr1 = curr1->next;
        curr2 = curr2->next;
    }

    
    if (curr1 != nullptr || curr2 != nullptr) {
        return false;
    }

    return true;
}


bool Polinom::operator!=(const Polinom& other) const {
    return !(*this == other);
}


ostream& operator<<(ostream& os, const Polinom& p) {
    
    const_cast<Polinom&>(p).monoms.print();
    return os;
}


bool Polinom::isEmpty() {
    return monoms.isEmpty();
}


void Polinom::clear() {
    monoms.clear();
}