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
#include <algorithm>
#include <numeric>
#include <iterator>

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

template <typename Iter>
polynomial::Monomial::Monomial(double coeff, Iter vars_begin, Iter vars_end)
    : coefficient_(coeff) {
    for (auto it = vars_begin; it != vars_end; ++it) {
        if (it->power_ < 0) {
            throw std::invalid_argument("Negative power in variable");
        }
        add_variable(*it);
    }
}

polynomial::Monomial::Monomial(double coeff, std::initializer_list<Variable> vars)
    : Monomial(coeff, vars.begin(), vars.end()) {}

void polynomial::Monomial::parse_from_string(const std::string& str) {
    if (str.empty()) {
        throw std::invalid_argument("Empty string");
    }

    std::string s = str;
    s.erase(std::remove(s.begin(), s.end(), ' '), s.end());

    auto it = s.cbegin();
    auto end = s.cend();

    bool negative = false;
    if (it != end && (*it == '+' || *it == '-')) {
        negative = (*it == '-');
        ++it;
    }

    bool has_explicit_coefficient = false;
	if (it != end && (std::isdigit(*it) || *it == '.')) {
        auto start = it;
        it = std::find_if(it, end, 
            [](uint8_t c) { return !std::isdigit(c) && c != '.'; });
        coefficient_ = std::stod(std::string(start, it));
        has_explicit_coefficient = true;
    }

    if (negative) {
        coefficient_ = -coefficient_;
    }

    while (it != end) {
        if (*it == '*') {
            ++it;
            continue;
        }
        if (!std::isalpha(*it)) {
            throw std::invalid_argument("Invalid variable name");
        }
        uint8_t var_name = *it;
        ++it;
        int32_t power = 1;
        if (it != end && *it == '^') {
            ++it;
            if (it == end || !std::isdigit(*it)) {
                throw std::invalid_argument("Invalid power after '^'");
            }
            auto power_start = it;
            it = std::find_if(it, end, [](uint8_t c) { return !std::isdigit(c); });
            power = std::stoi(std::string(power_start, it));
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

void polynomial::Monomial::normalize() noexcept {
    if (is_zero()) {
        variables_.clear();
        return;
    }
    auto it = variables_.begin();
    auto end = variables_.end();
    while (it != end) {
        auto next = std::next(it);
        while (next != end && next->name_ == it->name_) {
            it->power_ += next->power_;
            next = variables_.erase(next);
        }
        if (it->power_ == 0) {
            it = variables_.erase(it);
        } else {
            ++it;
        }
    }
}

polynomial::Monomial::Monomial(const std::string& str)
    : coefficient_(1.0) {
    parse_from_string(str);
}

int32_t polynomial::Monomial::total_deg() const noexcept {
    return std::accumulate(variables_.cbegin(), variables_.cend(), 0, 
        [](int32_t sum, const Variable& var) {
        return sum + var.power_;
    });
}

bool polynomial::Monomial::is_similar(const Monomial& other) const noexcept {
    return variables_.size() == other.variables_.size() &&
           std::equal(variables_.cbegin(), variables_.cend(), other.variables_.cbegin(),
               [](const Variable& v1, const Variable& v2) {
                   return v1.name_ == v2.name_ && v1.power_ == v2.power_;
               });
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

polynomial::Monomial& polynomial::Monomial::operator*=(Monomial other) noexcept {
    if (variables_.empty() && other.variables_.empty()) {
        return *this;
    }
    *this *= other.coefficient_;
    variables_.merge(std::move(other.variables_));
    normalize();
    return *this;
}

polynomial::Monomial polynomial::operator*(Monomial other, double scalar) noexcept {
    return other *= scalar;
}

polynomial::Monomial polynomial::operator*(double scalar, const Monomial& other) noexcept {
    return other * scalar;
}

polynomial::Monomial polynomial::operator*(Monomial lhs, Monomial rhs) noexcept {
    return lhs *= std::move(rhs);
}

bool polynomial::operator==(const Monomial& m1, const Monomial& m2) noexcept {
    return (std::abs(m1.coefficient() - m2.coefficient()) < std::numeric_limits<double>::epsilon())
        && m1.is_similar(m2);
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