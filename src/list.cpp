#include "list.h"
#include <cmath>
using namespace std;

// создаем пустой список
List::List() {
    head = new Monom();
}

// Конструктор копирования
List::List(const List& other) {
    head = new Monom();
    Monom* curr = other.head->next;
    Monom* tail = head;

    
    while (curr != nullptr) {
        tail->next = new Monom(curr->degree, curr->coef);
        tail = tail->next;
        curr = curr->next;
    }
}

// Деструктор
List::~List() {
    clear();
    delete head;
}

List& List::operator=(const List& other) {
    // Проверка на самоприсваивание 
    if (this == &other) {
        return *this;
    }

    clear();

    Monom* curr = other.head->next;
    Monom* tail = head;

    while (curr != nullptr) {
        tail->next = new Monom(curr->degree, curr->coef);
        tail = tail->next;
        curr = curr->next;
    }

    return *this;
}

// Вставка с сохранением порядка
void List::insertSorted(int degree, double coef) {
    // Не добавляем мономы с нулевым коэффициентом
    if (fabs(coef) < 0.0000001) {  
        return;
    }

    Monom* prev = head;
    Monom* curr = head->next;

    // Ищем место для вставки (по убыванию степеней)
    while (curr != nullptr && curr->degree > degree) {
        prev = curr;
        curr = curr->next;
    }

    // Если нашли моном с такой же степенью - складываем коэффициенты
    if (curr != nullptr && curr->degree == degree) {
        curr->coef = curr->coef + coef;  

        
        if (fabs(curr->coef) < 0.0000001) {
            prev->next = curr->next;
            delete curr;
        }
    }
    else {
        
        Monom* newMonom = new Monom(degree, coef, curr);
        prev->next = newMonom;
    }
}


void List::clear() {
    Monom* curr = head->next;

    while (curr != nullptr) {
        Monom* temp = curr;
        curr = curr->next;
        delete temp;
    }

    head->next = nullptr;
}

// Проверка на пустоту
bool List::isEmpty() {
    if (head->next == nullptr) {
        return true;
    }
    return false;  
}


void List::print() {
    Monom* curr = head->next;

    // Если список пустой
    if (curr == nullptr) {
        cout << "0";
        return;
    }

    bool first = true;  

    while (curr != nullptr) {
       
        if (first == false && curr->coef > 0) {
            cout << " + ";
        }
        if (first == false && curr->coef < 0) {
            cout << " - ";
        }
        if (first == true && curr->coef < 0) {
            cout << "-";
        }

        
        double absCoef = fabs(curr->coef);

        // Разбираем степень
        int x = curr->degree / 100;
        int y = (curr->degree % 100) / 10;
        int z = curr->degree % 10;

        // Выводим коэффициент (если не 1, или если это константа)
        if (absCoef != 1.0 || (x == 0 && y == 0 && z == 0)) {
            cout << absCoef;
        }

        
        if (x > 0) {
            cout << "x";
            if (x > 1) {
                cout << "^" << x;
            }
        }

        if (y > 0) {
            cout << "y";
            if (y > 1) {
                cout << "^" << y;
            }
        }

        if (z > 0) {
            cout << "z";
            if (z > 1) {
                cout << "^" << z;
            }
        }

        first = false;
        curr = curr->next;
    }
}