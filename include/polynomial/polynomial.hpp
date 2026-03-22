#pragma once
#include "containers/sorted_list.hpp"

class Polynomial {
public:
    struct Variable {
        char name_;
        int power_;
    };
    struct VariableCompare {
        bool operator()(const Variable& v1, const Variable& v2) const noexcept { return v1.name_ < v2.name_; }
    };
    struct VariableValue {
        char name_;
        double value_;
    };
    struct VariableValueCompare {
        bool operator()(const VariableValue& a, const VariableValue& b) const noexcept { return a.name_ < b.name_; }
    };

    class Monom {
    public:
        Monom(double coeff = 1.0, std::initializer_list<Variable> vars = {});
        Monom(const std::string& str);

        Monom& operator*=(double scalar) noexcept;
        Monom& operator*=(const Monom& other);

        double coefficient() const noexcept { return coefficient_; }
        const containers::SortedList<Variable, VariableCompare>& variables() const noexcept { return variables_; }

        void set_coefficient(double coeff) noexcept { coefficient_ = coeff; }
        void add_variable(const Variable& var);

        int total_deg() const noexcept;
        bool is_similar(const Monom& other) const noexcept;
        bool is_zero() const noexcept;

    private:
        double coefficient_;
        containers::SortedList<Variable, VariableCompare> variables_;

        void parse_from_string(const std::string& str);
    };

    struct MonomCompare {
        bool operator()(const Monom& m1, const Monom& m2) const noexcept;
    };

    Polynomial() = default;
    Polynomial(const Monom& monom);
    Polynomial(std::initializer_list<Monom> init);
    Polynomial(const std::string& str);

    Polynomial& operator+=(const Monom& rhs);
    Polynomial& operator-=(const Monom& rhs);
    Polynomial& operator+=(const Polynomial& rhs);
    Polynomial& operator-=(const Polynomial& rhs);
    Polynomial& operator*=(double scalar) noexcept;
    Polynomial& operator*=(const Monom& rhs) noexcept;
    Polynomial& operator*=(const Polynomial& rhs);

    auto begin()        noexcept { return polynomial_.begin(); }
    auto end()          noexcept { return polynomial_.end(); }
    auto begin()  const noexcept { return polynomial_.cbegin(); }
    auto end()    const noexcept { return polynomial_.cend(); }
    auto cbegin() const noexcept { return polynomial_.cbegin(); }
    auto cend()   const noexcept { return polynomial_.cend(); }

    bool is_zero() const noexcept { return polynomial_.empty(); };
    size_t term_count() const noexcept { return polynomial_.size(); };
    int deg() const;
    containers::SortedList<char> get_variables() const;
    double calculate(const containers::SortedList<VariableValue, VariableValueCompare>& values) const noexcept;

private:
    containers::SortedList<Monom, MonomCompare> polynomial_;

    void combine_like_terms() noexcept;
    void normalize() noexcept;
    void parse_from_string(const std::string& str);
};

bool operator==(const Polynomial::Monom& m1, const Polynomial::Monom& m2) noexcept;
bool operator!=(const Polynomial::Monom& m1, const Polynomial::Monom& m2) noexcept;

bool operator==(const Polynomial& p1, const Polynomial& p2) noexcept;
bool operator!=(const Polynomial& p1, const Polynomial& p2) noexcept;

Polynomial::Monom operator*(double scalar, const Polynomial::Monom& other) noexcept;
Polynomial::Monom operator*(Polynomial::Monom other, double scalar) noexcept;
Polynomial::Monom operator*(Polynomial::Monom lhs, const Polynomial::Monom& rhs) noexcept;

Polynomial operator+(Polynomial lhs, const Polynomial& rhs);
Polynomial operator-(Polynomial lhs, const Polynomial& rhs);
Polynomial operator*(Polynomial lhs, double scalar) noexcept;
Polynomial operator*(double scalar, const Polynomial& rhs) noexcept;
Polynomial operator*(Polynomial lhs, const Polynomial::Monom& rhs);
Polynomial operator*(const Polynomial::Monom& lhs, const Polynomial& rhs);
Polynomial operator*(Polynomial lhs, const Polynomial& rhs);
std::ostream& operator<<(std::ostream& ostr, const Polynomial& p);