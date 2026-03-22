#include "polynomial/polynomial.hpp"
#include "containers/sorted_list.hpp"
#include <limits>
#include <string>
#include <iostream>
#include <cctype>
#include <cmath>
#include <initializer_list>
#include <memory>
#include <stdexcept>
#include <cstdlib>
#include <algorithm>

bool Polynomial::MonomCompare::operator()(const Monom& m1, const Monom& m2) const noexcept {
    int m1_deg = m1.total_deg();
    int m2_deg = m2.total_deg();
    if (m1_deg != m2_deg) {
        return m1_deg > m2_deg;
    }

    auto iter_m1 = m1.variables().cbegin();
    auto iter_m2 = m2.variables().cbegin();
    auto end_m1 = m1.variables().cend();
    auto end_m2 = m2.variables().cend();

    while (iter_m1 != end_m1 && iter_m2 != end_m2) {
        if (iter_m1->name_ != iter_m2->name_) {
            return iter_m1->name_ < iter_m2->name_;
        }
        if (iter_m1->power_ != iter_m2->power_) {
            return iter_m1->power_ < iter_m2->power_;
        }
        ++iter_m1;
        ++iter_m2;
    }
    return m1.coefficient() < m2.coefficient();
}

void Polynomial::Monom::add_variable(const Variable& var) {
    if (var.power_ == 0) return;

    Variable new_var{ var.name_,var.power_ };

    Variable key{ var.name_,0 };
    auto it = variables_.find(key);

    if (it != variables_.end()) {
        Variable updated = *it;
        updated.power_ += var.power_;

        variables_.erase(it);
        if (updated.power_ != 0) {
            variables_.insert(updated);
        }
    }
    else {
        variables_.insert(new_var);
    }
}

Polynomial::Monom::Monom(double coeff, std::initializer_list<Variable> vars)
    : coefficient_(coeff) {
    for (const auto& var : vars) {
        if (var.power_ < 0) {
            throw std::invalid_argument("Negative power in variable");
        }
        add_variable(var);
    }
}

void Polynomial::Monom::parse_from_string(const std::string& str) {
    if (str.empty()) {
        throw std::invalid_argument("Empty string");
    }

    std::string s = str;
    s.erase(std::remove(s.begin(), s.end(), ' '), s.end());

    size_t i = 0;
    bool has_explicit_coefficient = false;
    bool negative = false;

    if (s[i] == '+' || s[i] == '-') {
        negative = (s[i] == '-');
        ++i;
    }

    if (i < s.size() && (std::isdigit(s[i]) || s[i] == '.')) {
        size_t start = i;
        while (i < s.size() && std::isdigit(s[i])) {
            ++i;
        }

        if (i < s.size() && s[i] == '.') {
            ++i;
            while (i < s.size() && std::isdigit(s[i])) {
                ++i;
            }
        }

        coefficient_ = std::stod(s.substr(start, i - start));
        has_explicit_coefficient = true;
    }

    if (negative) {
        coefficient_ = -coefficient_;
    }

    while (i < s.size()) {
        if (s[i] == '*') {
            ++i;
            continue;
        }

        if (!std::isalpha(s[i])) {
            throw std::invalid_argument("Invalid variable name");
        }

        char var_name = s[i];
        ++i;
        int power = 1;

        if (i < s.size() && s[i] == '^') {
            ++i;
            if (i >= s.size() || !std::isdigit(s[i])) {
                throw std::invalid_argument("Invalid power after '^'");
            }

            size_t power_start = i;
            while (i < s.size() && std::isdigit(s[i])) {
                ++i;
            }
            power = std::stoi(s.substr(power_start, i - power_start));
        }

        add_variable({ var_name, power });
    }

    if (is_zero()) {
        variables_.clear();
    }

    if (!has_explicit_coefficient && variables_.empty()) {
        throw std::invalid_argument("Invalid monom format");
    }
}

Polynomial::Monom::Monom(const std::string& str)
    : coefficient_(1.0) {
    parse_from_string(str);
}

int Polynomial::Monom::total_deg() const noexcept {
    int deg = 0;
    for (const auto& var : variables_) {
        deg += var.power_;
    }
    return deg;
}

bool Polynomial::Monom::is_similar(const Monom& other) const noexcept {
    if (variables_.size() != other.variables_.size()) {
        return false;
    }

    auto iter1 = variables_.begin();
    auto iter2 = other.variables_.begin();
    auto end1 = variables_.end();

    while (iter1 != end1) {
        if (iter1->name_ != iter2->name_ || iter1->power_ != iter2->power_) {
            return false;
        }
        ++iter1;
        ++iter2;
    }
    return true;
}

bool Polynomial::Monom::is_zero() const noexcept { return std::abs(coefficient_) < std::numeric_limits<double>::epsilon(); }

Polynomial::Monom& Polynomial::Monom::operator*=(double scalar) noexcept {
    if (std::abs(scalar) < std::numeric_limits<double>::epsilon()) {
        variables_.clear();
        return *this;
    }

    if (std::abs(scalar - 1.0) < std::numeric_limits<double>::epsilon()) {
        return *this;
    }
    coefficient_ *= scalar;
    return *this;
}

Polynomial::Monom& Polynomial::Monom::operator*=(const Monom& other) {
    if (std::abs(other.coefficient()) < std::numeric_limits<double>::epsilon()) {
        variables_.clear();
        return *this;
    }
    if (variables_.empty() && other.variables_.empty()) {
        return *this;
    }

    coefficient_ *= other.coefficient();

    containers::SortedList<Variable, VariableCompare> res;
    auto iter1 = variables_.cbegin();
    auto iter2 = other.variables_.cbegin();
    auto end1 = variables_.cend();
    auto end2 = other.variables_.cend();

    while (iter1 != end1 && iter2 != end2) {
        if (iter1->name_ < iter2->name_) {
            res.insert(*iter1);
            ++iter1;
        }
        else if (iter1->name_ > iter2->name_) {
            res.insert(*iter2);
            ++iter2;
        }
        else {
            int new_pow = iter1->power_ + iter2->power_;
            if (new_pow != 0) {
                res.insert({ iter1->name_, new_pow });
            }
            ++iter1;
            ++iter2;
        }
    }

    while (iter1 != end1) {
        res.insert(*iter1);
        ++iter1;
    }

    while (iter2 != end2) {
        res.insert(*iter2);
        ++iter2;
    }
    variables_ = std::move(res);
    return *this;
}

Polynomial::Monom operator*(Polynomial::Monom other, double scalar) noexcept {
    return other *= scalar;
}

Polynomial::Monom operator*(double scalar, const Polynomial::Monom& other) noexcept {
    return other * scalar;
}

Polynomial::Monom operator*(Polynomial::Monom lhs, const Polynomial::Monom& rhs) noexcept {
    return lhs *= rhs;
}

bool operator==(const Polynomial::Monom& m1, const Polynomial::Monom& m2) noexcept {
    if (std::abs(m1.coefficient() - m2.coefficient()) > std::numeric_limits<double>::epsilon()) {
        return false;
    }
    return m1.is_similar(m2);
}

bool operator!=(const Polynomial::Monom& m1, const Polynomial::Monom& m2) noexcept {
    return !(m1 == m2);
}

std::ostream& operator<<(std::ostream& ostr, const Polynomial::Monom& m) {
    if (m.is_zero()) {
        ostr << "0";
        return ostr;
    }

    if (m.coefficient() == -1.0 && !m.variables().empty()) {
        ostr << "-";
    }
    else if (m.variables().empty() || m.coefficient() != 1.0) {
        ostr << m.coefficient();
    }

    for (const auto& var : m.variables()) {
        ostr << var.name_;
        if (var.power_ != 1) {
            ostr << "^" << var.power_;
        }
    }
    return ostr;
}

void Polynomial::combine_like_terms() noexcept {
    if (polynomial_.empty()) return;

    auto it = polynomial_.begin();
    auto end = polynomial_.end();
    auto next = it;
    ++next;

    while (next != end) {
        if (it->is_similar(*next)) {
            it->set_coefficient(it->coefficient() + next->coefficient());
            next = polynomial_.erase(next);

            if (it->is_zero()) {
                it = polynomial_.erase(it);
                if (it == end) {
                    break;
                }
                next = it;
                ++next;
            }
        }
        else {
            ++it;
            ++next;
        }

    }
}

void Polynomial::normalize() noexcept {
    if (polynomial_.empty()) return;
    combine_like_terms();
}

Polynomial::Polynomial(const Polynomial::Monom& monom) {
    if (!monom.is_zero()) {
        polynomial_.insert(monom);
    }
}

Polynomial::Polynomial(std::initializer_list<Polynomial::Monom> init)
    : polynomial_(init.begin(), init.end()) {
    normalize();
}

void Polynomial::parse_from_string(const std::string& str) {
    std::string s = str;
    s.erase(std::remove(s.begin(), s.end(), ' '), s.end());
    size_t curr_pos = 0;
    while (curr_pos < s.length()) {
        size_t next_pos = curr_pos + 1;
        while (next_pos < s.length() && s[next_pos] != '+' && s[next_pos] != '-') {
            ++next_pos;
        }
        std::string monom_str = s.substr(curr_pos, next_pos - curr_pos);
        if (!monom_str.empty()) {
            polynomial_.insert(Monom(monom_str));
        }
        curr_pos = next_pos;
    }
}

Polynomial::Polynomial(const std::string& str) {
    parse_from_string(str);
    normalize();
}

Polynomial& Polynomial::operator+=(const Monom& rhs) {
    if (rhs.is_zero()) return *this;
    polynomial_.insert(rhs);
    normalize();
    return *this;
}

Polynomial& Polynomial::operator-=(const Monom& rhs) {
    return *this += (-1.0) * rhs;
}

Polynomial& Polynomial::operator+=(const Polynomial& rhs) {
    if (rhs.is_zero()) return *this;
    if (is_zero()) {
        *this = rhs;
        return *this;
    }

    auto temp{ rhs.polynomial_ };
    polynomial_.merge(std::move(temp));
    normalize();

    return *this;
}

Polynomial& Polynomial::operator-=(const Polynomial& rhs) {
    return *this += (-1) * rhs;
}

Polynomial& Polynomial::operator*=(double scalar) noexcept {
    if (std::abs(scalar) < std::numeric_limits<double>::epsilon()) {
        polynomial_.clear();
        return *this;
    }

    if (std::abs(scalar - 1.0) < std::numeric_limits<double>::epsilon()) {
        return *this;
    }

    for (auto& monom : polynomial_) {
        monom *= scalar;
    }

    normalize();
    return *this;
}

Polynomial& Polynomial::operator*=(const Monom& rhs) noexcept {
    if (rhs.is_zero()) {
        polynomial_.clear();
        return *this;
    }

    for (auto& monom : polynomial_) {
        monom *= rhs;
    }

    normalize();
    return *this;
}

Polynomial& Polynomial::operator*=(const Polynomial& rhs) {
    if (rhs.is_zero()) {
        polynomial_.clear();
        return *this;
    }

    containers::SortedList<Monom, MonomCompare> temp;
    for (const auto& monom1 : polynomial_) {
        for (const auto& monom2 : rhs.polynomial_) {
            temp.insert(monom1 * monom2);
        }
    }

    polynomial_ = std::move(temp);
    normalize();
    return *this;
}

Polynomial operator+(Polynomial lhs, const Polynomial& rhs) {
    return lhs += rhs;
}

Polynomial operator-(Polynomial lhs, const Polynomial& rhs) {
    return lhs -= rhs;
}

Polynomial operator*(Polynomial lhs, double scalar) noexcept {
    return lhs *= scalar;
}

Polynomial operator*(double scalar, const Polynomial& rhs) noexcept {
    return rhs * scalar;
}

Polynomial operator*(Polynomial lhs, const Polynomial::Monom& rhs) {
    return lhs *= rhs;
}

Polynomial operator*(const Polynomial::Monom& lhs, const Polynomial& rhs) {
    return rhs * lhs;
}

Polynomial operator*(Polynomial lhs, const Polynomial& rhs) {
    return lhs *= rhs;
}

bool operator==(const Polynomial& p1, const Polynomial& p2) noexcept {
    if (p1.term_count() != p2.term_count()) {
        return false;
    }
    return std::equal(p1.cbegin(), p1.cend(), p2.cbegin(), p2.cend());
}

bool operator!=(const Polynomial& p1, const Polynomial& p2) noexcept {
    return !(p1 == p2);
}

std::ostream& operator<<(std::ostream& ostr, const Polynomial& p) {
    if (p.is_zero()) {
        ostr << "0";
        return ostr;
    }

    bool first = true;
    for (const auto& monom : p) {
        if (first) {
            ostr << monom;
            first = false;
            continue;
        }

        if (monom.coefficient() >= 0.0) {
            ostr << " + " << monom;
        }
        else {
            Polynomial::Monom tmp = monom;
            tmp.set_coefficient(-tmp.coefficient());
            ostr << " - " << tmp;
        }
    }

    return ostr;
}

int Polynomial::deg() const {
    if (polynomial_.empty()) return 0;
    return polynomial_.front().total_deg();
}

containers::SortedList<char> Polynomial::get_variables() const {
    containers::SortedList<char> res;
    for (const auto& monom : polynomial_) {
        for (const auto& var : monom.variables()) {
            res.insert_unique(var.name_);
        }
    }
    return res;
}

double Polynomial::calculate(const containers::SortedList<VariableValue, VariableValueCompare>& values) const noexcept {
    if (is_zero()) return 0.0;

    double res = 0.0;
    for (const auto& monom : polynomial_) {
        double term_value = monom.coefficient();
        bool term_valid = true;

        for (const auto& var : monom.variables()) {
            VariableValue key{ var.name_, 0.0 };
            auto it = values.find(key);

            if (it != values.end()) {
                term_value *= std::pow(it->value_, var.power_);
            }
            else {
                term_valid = false;
                break;
            }
        }

        if (term_valid) {
            res += term_value;
        }
    }

    return res;
}