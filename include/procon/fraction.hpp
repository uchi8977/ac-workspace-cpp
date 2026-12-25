#ifndef PROCON_FRACTION_HPP
#define PROCON_FRACTION_HPP

#include <compare>
#include <limits>
#include <ostream>
#include <stdexcept>

// Stores a reduced fraction with a positive denominator.
class Fraction {
    // With 64-bit components and positive denominators, even the sum of
    // two cross products fits in a signed 128-bit integer.
    using Wide = __int128;
    static_assert(std::numeric_limits<long long>::digits <= 63);

    long long numerator_ = 0;
    long long denominator_ = 1;

    static constexpr long long checked_narrow(Wide value) {
        if (value < std::numeric_limits<long long>::min() ||
            value > std::numeric_limits<long long>::max()) {
            throw std::overflow_error("Fraction result is out of range");
        }
        return static_cast<long long>(value);
    }

    static constexpr Fraction from_ratio(Wide numerator, Wide denominator) {
        if (denominator == 0) {
            throw std::domain_error("Fraction denominator is zero");
        }
        if (denominator < 0) {
            numerator = -numerator;
            denominator = -denominator;
        }

        Wide divisor = denominator;
        Wide remainder = (numerator < 0 ? -numerator : numerator) % denominator;
        while (remainder != 0) {
            const Wide next = divisor % remainder;
            divisor = remainder;
            remainder = next;
        }

        Fraction result;
        result.numerator_ = checked_narrow(numerator / divisor);
        result.denominator_ = checked_narrow(denominator / divisor);
        return result;
    }

   public:
    constexpr Fraction() noexcept = default;

    constexpr explicit Fraction(long long numerator) noexcept
        : numerator_(numerator) {}

    constexpr Fraction(long long numerator, long long denominator)
        : Fraction(from_ratio(numerator, denominator)) {}

    constexpr long long numerator() const noexcept { return numerator_; }
    constexpr long long denominator() const noexcept { return denominator_; }

    friend constexpr bool operator==(const Fraction&,
                                     const Fraction&) noexcept = default;

    friend constexpr std::strong_ordering operator<=>(Fraction lhs,
                                                      Fraction rhs) noexcept {
        return (Wide{lhs.numerator_} * rhs.denominator_) <=>
               (Wide{rhs.numerator_} * lhs.denominator_);
    }

    constexpr Fraction operator-() const {
        Fraction result = *this;
        result.numerator_ = checked_narrow(-Wide{numerator_});
        return result;
    }

    friend constexpr Fraction operator+(Fraction lhs, Fraction rhs) {
        return from_ratio(Wide{lhs.numerator_} * rhs.denominator_ +
                              Wide{rhs.numerator_} * lhs.denominator_,
                          Wide{lhs.denominator_} * rhs.denominator_);
    }

    friend constexpr Fraction operator-(Fraction lhs, Fraction rhs) {
        return from_ratio(Wide{lhs.numerator_} * rhs.denominator_ -
                              Wide{rhs.numerator_} * lhs.denominator_,
                          Wide{lhs.denominator_} * rhs.denominator_);
    }

    friend constexpr Fraction operator*(Fraction lhs, Fraction rhs) {
        return from_ratio(Wide{lhs.numerator_} * rhs.numerator_,
                          Wide{lhs.denominator_} * rhs.denominator_);
    }

    friend constexpr Fraction operator/(Fraction lhs, Fraction rhs) {
        return from_ratio(Wide{lhs.numerator_} * rhs.denominator_,
                          Wide{lhs.denominator_} * rhs.numerator_);
    }

    constexpr Fraction& operator+=(Fraction rhs) { return *this = *this + rhs; }
    constexpr Fraction& operator-=(Fraction rhs) { return *this = *this - rhs; }
    constexpr Fraction& operator*=(Fraction rhs) { return *this = *this * rhs; }
    constexpr Fraction& operator/=(Fraction rhs) { return *this = *this / rhs; }

    friend std::ostream& operator<<(std::ostream& out, Fraction value) {
        return out << value.numerator_ << '/' << value.denominator_;
    }
};

#endif  // PROCON_FRACTION_HPP
