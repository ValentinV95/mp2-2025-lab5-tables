#include "polynomial/monomial.hpp"
#include <limits>
#include <string>
#include <iostream>
#include <cctype>
#include <initializer_list>
#include <memory>
#include <stdexcept>
#include <cstdlib>
#include <utility>
#include <cstdint>

bool polynomial::MonomialCompare::operator()(const Monomial& m1, const Monomial& m2) const noexcept {
    int32_t m1_deg = m1.total_deg();
    int32_t m2_deg = m2.total_deg();
    if (m1_deg != m2_deg) {
        return m1_deg > m2_deg;
    }

    auto iter_m1 = m1.cbegin();
    auto iter_m2 = m2.cbegin();
    auto end_m1 = m1.cend();
    auto end_m2 = m2.cend();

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

void polynomial::Monomial::add_variable(const Variable& var) {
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
    } else {
        variables_.insert(new_var);
    }
}

polynomial::Monomial::Monomial(double coeff, std::initializer_list<Variable> vars)
    : coefficient_(coeff) {
    for (const auto& var : vars) {
        if (var.power_ < 0) {
            throw std::invalid_argument("Negative power in variable");
        }
        add_variable(var);
    }
}

void polynomial::Monomial::parse_from_string(const std::string& str) {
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

        uint8_t var_name = s[i];
        ++i;
        int32_t power = 1;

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

polynomial::Monomial::Monomial(const std::string& str)
    : coefficient_(1.0) {
    parse_from_string(str);
}

int32_t polynomial::Monomial::total_deg() const noexcept {
    int32_t deg = 0;
    for (const auto& var : variables_) {
        deg += var.power_;
    }
    return deg;
}

bool polynomial::Monomial::is_similar(const Monomial& other) const noexcept {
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

polynomial::Monomial& polynomial::Monomial::operator*=(double scalar) noexcept {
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

polynomial::Monomial& polynomial::Monomial::operator*=(const Monomial& other) {
    if (std::abs(other.coefficient()) < std::numeric_limits<double>::epsilon()) {
        variables_.clear();
        return *this;
    }
    if (variables_.empty() && other.variables_.empty()) {
        return *this;
    }

    coefficient_ *= other.coefficient_;

    variables_t res;
    auto iter1 = variables_.cbegin();
    auto iter2 = other.variables_.cbegin();
    auto end1 = variables_.cend();
    auto end2 = other.variables_.cend();

    while (iter1 != end1 && iter2 != end2) {
        if (iter1->name_ < iter2->name_) {
            res.insert(*iter1);
            ++iter1;
        } else if (iter1->name_ > iter2->name_) {
            res.insert(*iter2);
            ++iter2;
        } else {
            int32_t new_pow = iter1->power_ + iter2->power_;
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

polynomial::Monomial polynomial::operator*(Monomial other, double scalar) noexcept {
    return other *= scalar;
}

polynomial::Monomial polynomial::operator*(double scalar, const Monomial& other) noexcept {
    return other * scalar;
}

polynomial::Monomial polynomial::operator*(Monomial lhs, const Monomial& rhs) noexcept {
    return lhs *= rhs;
}

bool polynomial::operator==(const Monomial& m1, const Monomial& m2) noexcept {
    if (std::abs(m1.coefficient() - m2.coefficient()) > std::numeric_limits<double>::epsilon()) {
        return false;
    }
    return m1.is_similar(m2);
}

bool polynomial::operator!=(const Monomial& m1, const Monomial& m2) noexcept {
    return !(m1 == m2);
}

std::ostream& polynomial::operator<<(std::ostream& ostr, const polynomial::Monomial& m) {
    if (m.is_zero()) {
        ostr << "0";
        return ostr;
    }

    if (m.coefficient() == -1.0 && m.has_variables()) {
        ostr << "-";
    } else if (!m.has_variables() || m.coefficient() != 1.0) {
        ostr << m.coefficient();
    }

    for (const auto& var : m) {
        ostr << var.name_;
        if (var.power_ != 1) {
            ostr << "^" << var.power_;
        }
    }
    return ostr;
}