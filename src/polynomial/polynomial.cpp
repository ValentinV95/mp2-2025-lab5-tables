#include "polynomial/polynomial.hpp"
#include "polynomial/monomial.hpp"
#include "containers/sorted_list.hpp"
#include <limits>
#include <string>
#include <iostream>
#include <initializer_list>
#include <memory>
#include <cstdlib>
#include <algorithm>
#include <utility>
#include <cstdint>

void polynomial::Polynomial::combine_like_terms() noexcept {
    if (monomials_.empty()) return;

    auto it = monomials_.begin();
    auto end = monomials_.end();
    auto next = it;
    ++next;

    while (next != end) {
        if (it->is_similar(*next)) {
            it->set_coefficient(it->coefficient() + next->coefficient());
            next = monomials_.erase(next);

            if (it->is_zero()) {
                it = monomials_.erase(it);
                if (it == end) {
                    break;
                }
                next = it;
                ++next;
            }
        } else {
            ++it;
            ++next;
        }

    }
}

polynomial::Polynomial::Polynomial(const polynomial::Monomial& monom) {
    if (!monom.is_zero()) {
        monomials_.insert(monom);
    }
}

polynomial::Polynomial::Polynomial(std::initializer_list<polynomial::Monomial> init)
    : monomials_(init.begin(), init.end()) {
    combine_like_terms();
}

void polynomial::Polynomial::parse_from_string(const std::string& str) {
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
            monomials_.insert(Monomial(monom_str));
        }
        curr_pos = next_pos;
    }
}

polynomial::Polynomial::Polynomial(const std::string& str) {
    parse_from_string(str);
    combine_like_terms();
}

containers::SortedList<uint8_t> polynomial::Polynomial::get_variables() const noexcept {
    containers::SortedList<uint8_t> vars;
    for (const auto& monom : monomials_) {
        for (const auto& var : monom) {
            vars.insert_unique(var.name_);
        }
    }
    return vars;
}

polynomial::Polynomial& polynomial::Polynomial::operator+=(const Monomial& rhs) {
    if (rhs.is_zero()) return *this;
    monomials_.insert(rhs);
    combine_like_terms();
    return *this;
}

polynomial::Polynomial& polynomial::Polynomial::operator-=(const Monomial& rhs) {
    return *this += (-1.0) * rhs;
}

polynomial::Polynomial& polynomial::Polynomial::operator+=(const Polynomial& rhs) {
    if (rhs.is_zero()) return *this;
    auto temp{ rhs.monomials_ };
    monomials_.merge(std::move(temp));
    combine_like_terms();
    return *this;
}

polynomial::Polynomial& polynomial::Polynomial::operator-=(const Polynomial& rhs) {
    return *this += (-1) * rhs;
}

polynomial::Polynomial& polynomial::Polynomial::operator*=(double scalar) noexcept {
    if (std::abs(scalar) < std::numeric_limits<double>::epsilon()) {
        monomials_.clear();
        return *this;
    }
    if (std::abs(scalar - 1.0) < std::numeric_limits<double>::epsilon()) {
        return *this;
    }

    for (auto& monom : monomials_) {
        monom *= scalar;
    }
    combine_like_terms();
    return *this;
}

polynomial::Polynomial& polynomial::Polynomial::operator*=(const Monomial& rhs) noexcept {
    if (rhs.is_zero()) {
        monomials_.clear();
        return *this;
    }

    for (auto& monom : monomials_) {
        monom *= rhs;
    }
    combine_like_terms();
    return *this;
}

polynomial::Polynomial& polynomial::Polynomial::operator*=(const Polynomial& rhs) {
    if (rhs.is_zero()) {
        monomials_.clear();
        return *this;
    }

    monomials_t temp;
    for (const auto& monom1 : monomials_) {
        for (const auto& monom2 : rhs.monomials_) {
            temp.insert(monom1 * monom2);
        }
    }
    monomials_ = std::move(temp);
    combine_like_terms();
    return *this;
}

polynomial::Polynomial polynomial::operator+(Polynomial lhs, const Polynomial& rhs) {
    return lhs += rhs;
}

polynomial::Polynomial polynomial::operator-(Polynomial lhs, const Polynomial& rhs) {
    return lhs -= rhs;
}

polynomial::Polynomial polynomial::operator*(Polynomial lhs, double scalar) noexcept {
    return lhs *= scalar;
}

polynomial::Polynomial polynomial::operator*(double scalar, const Polynomial& rhs) noexcept {
    return rhs * scalar;
}

polynomial::Polynomial polynomial::operator*(Polynomial lhs, const Monomial& rhs) {
    return lhs *= rhs;
}

polynomial::Polynomial polynomial::operator*(const Monomial& lhs, const Polynomial& rhs) {
    return rhs * lhs;
}

polynomial::Polynomial polynomial::operator*(Polynomial lhs, const Polynomial& rhs) {
    return lhs *= rhs;
}

bool polynomial::operator==(const Polynomial& p1, const Polynomial& p2) noexcept {
    if (p1.term_count() != p2.term_count()) {
        return false;
    }
    return std::equal(p1.cbegin(), p1.cend(), p2.cbegin(), p2.cend());
}

bool polynomial::operator!=(const Polynomial& p1, const Polynomial& p2) noexcept {
    return !(p1 == p2);
}

std::ostream& polynomial::operator<<(std::ostream& ostr, const polynomial::Polynomial& p) {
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
        } else {
            auto temp = monom;
            temp.set_coefficient(-temp.coefficient());
            ostr << " - " << temp;
        }
    }

    return ostr;
}