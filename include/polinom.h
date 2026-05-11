#ifndef POLINOM_H
#define POLINOM_H

#include "list.h"
#include <string>


class Polinom {
private:
    List monoms;  

public:
    Polinom();
    Polinom(const Polinom& other);
    ~Polinom();

    Polinom& operator=(const Polinom& other);

    // Арифметические операции
    Polinom operator+(const Polinom& other);  
    Polinom operator-(const Polinom& other);
    Polinom operator*(double k);
    Polinom operator*(const Polinom& other);

    // Сравнение
    bool operator==(const Polinom& other) const;  
    bool operator!=(const Polinom& other) const;  

    
    friend std::ostream& operator<<(std::ostream& os, const Polinom& p); 

    // Методы
    void addMonom(int degree, double coef);
    bool isEmpty();
    void clear();

    
    void inputMonom(double coef, int x, int y, int z);
};

#endif