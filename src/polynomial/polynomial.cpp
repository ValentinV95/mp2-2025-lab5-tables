#include "polynomial/polynomial.hpp"
#include "polynomial/monomial.hpp"
#include "containers/sorted_list.hpp"
#include "containers/vector.hpp"
#include <limits>
#include <string>
#include <iostream>
#include <initializer_list>
#include <memory>
#include <cstdlib>
#include <algorithm>
#include <utility>
#include <cstdint>
#include <iterator>

void polynomial::Polynomial::combine_like_terms() noexcept {
    if (monomials_.empty()) return;

    auto it = monomials_.begin();
    auto end = monomials_.end();

    while(it != end) {
        auto next = std::next(it);
        while (next != end && it->is_similar(*next)) {
            it->set_coefficient(it->coefficient() + next->coefficient());
            next = monomials_.erase(next);
        }
        if (it->is_zero()) {
            it = monomials_.erase(it);
        } else {
            ++it;
        }
    }
}

polynomial::Polynomial::Polynomial(const polynomial::Monomial& monom) {
    if (!monom.is_zero()) {
        monomials_.insert(monom);
    }
}

template <typename Iter>
polynomial::Polynomial::Polynomial(Iter monoms_begin, Iter monoms_end)
    : monomials_(monoms_begin, monoms_end) {
    combine_like_terms();
}

polynomial::Polynomial::Polynomial(std::initializer_list<Monomial> init)
    : Polynomial(init.begin(), init.end()) {
}

void polynomial::Polynomial::parse_from_string(const std::string& str) {
    std::string s = str;
    s.erase(std::remove(s.begin(), s.end(), ' '), s.end());

    size_t count = std::count_if(s.begin(), s.end(), 
        [](uint8_t c) { return c == '+' || c == '-'; });
    containers::Vector<std::string> temp;
    temp.reserve(count + 1);

    auto start = s.begin();
    auto end = s.end();
    while (start != end) {
        auto next = std::find_if(std::next(start), end, 
            [](uint8_t c) { return c == '+' || c == '-'; });
        temp.push_back(std::string(start, next));
        start = next;
    }
	monomials_ = std::move(monomials_t(temp.begin(), temp.end()));
    combine_like_terms();
}

polynomial::Polynomial::Polynomial(const std::string& str) {
    parse_from_string(str);
    combine_like_terms();
}

containers::SortedList<uint8_t> polynomial::Polynomial::get_variables() const noexcept {
    containers::SortedList<uint8_t> temp;
    for (const auto& monom : monomials_) {
        for (const auto& var : monom) {
            temp.insert_unique(var.name_);
        }
    }
    return temp;
}

polynomial::Polynomial& polynomial::Polynomial::operator+=(Monomial rhs) {
    if (rhs.is_zero()) return *this;
    monomials_.insert(std::move(rhs));
    combine_like_terms();
    return *this;
}

polynomial::Polynomial& polynomial::Polynomial::operator-=(Monomial rhs) {
    return *this += (-1.0) * std::move(rhs);
}

polynomial::Polynomial& polynomial::Polynomial::operator+=(Polynomial rhs) {
    if (rhs.is_zero()) return *this;
    monomials_.merge(std::move(rhs.monomials_));
    combine_like_terms();
    return *this;
}

polynomial::Polynomial& polynomial::Polynomial::operator-=(Polynomial rhs) {
    return *this += (-1.0) * std::move(rhs);
}

polynomial::Polynomial& polynomial::Polynomial::operator*=(double scalar) noexcept {
    constexpr double eps = std::numeric_limits<double>::epsilon();
    if (std::abs(scalar) < eps) {
        monomials_.clear();
        return *this;
    }
    if (std::abs(scalar - 1.0) > eps) {
		std::for_each(monomials_.begin(), monomials_.end(), 
            [scalar](auto& m) { m *= scalar; });
        combine_like_terms();
    }

    return *this;
}

polynomial::Polynomial& polynomial::Polynomial::operator*=(const Monomial& rhs) noexcept {
    if (rhs.is_zero()) {
        monomials_.clear();
        return *this;
    }
    std::for_each(monomials_.begin(), monomials_.end(), 
        [&rhs](auto& m) { m *= rhs; });
    combine_like_terms();
    return *this;
}

polynomial::Polynomial& polynomial::Polynomial::operator*=(Monomial&& rhs) noexcept {
    if (rhs.is_zero()) {
        monomials_.clear();
        return *this;
    }
    const auto& rhs_copy = rhs;
    std::for_each(monomials_.begin(), monomials_.end(), 
        [&rhs_copy](auto& m) { m *= rhs_copy; });
    combine_like_terms();
    return *this;
}

polynomial::Polynomial& polynomial::Polynomial::operator*=(Polynomial rhs) {
    if (rhs.is_zero()) {
        monomials_.clear();
        return *this;
    }
    containers::Vector<Monomial> temp;
    temp.reserve(monomials_.size() * rhs.monomials_.size());
    for (const auto& monom1 : monomials_) {
        for (const auto& monom2 : rhs.monomials_) {
            temp.push_back(monom1 * monom2);
        }
    }
    monomials_ = std::move(monomials_t(temp.begin(), temp.end()));
    combine_like_terms();
    return *this;
}

polynomial::Polynomial polynomial::operator+(Polynomial lhs, Polynomial rhs) {
    return lhs += std::move(rhs);
}

polynomial::Polynomial polynomial::operator-(Polynomial lhs, Polynomial rhs) {
    return lhs -= std::move(rhs);
}

polynomial::Polynomial polynomial::operator*(Polynomial lhs, double scalar) noexcept {
    return lhs *= scalar;
}

polynomial::Polynomial polynomial::operator*(double scalar, Polynomial rhs) noexcept {
    return rhs * scalar;
}

polynomial::Polynomial polynomial::operator*(Polynomial lhs, Monomial rhs) {
    return lhs *= std::move(rhs);
}

polynomial::Polynomial polynomial::operator*(Monomial lhs, Polynomial rhs) {
    return rhs *= std::move(lhs);
}

polynomial::Polynomial polynomial::operator*(Polynomial lhs, Polynomial rhs) {
    return lhs *= std::move(rhs);
}

bool polynomial::operator==(const Polynomial& p1, const Polynomial& p2) noexcept {
    return p1.term_count() == p2.term_count() && 
        std::equal(p1.cbegin(), p1.cend(), p2.cbegin(), p2.cend());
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