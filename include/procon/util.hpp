#ifndef PROCON_UTIL_HPP
#define PROCON_UTIL_HPP

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <numeric>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

inline long long isqrt_aux(int shift, long long n) {
    if (shift == 0) {
        return 1;
    }

    const int sub_shift = (shift - 1) / 2;
    const long long root = isqrt_aux(shift / 2, n >> (2 * sub_shift + 2));
    return (root << sub_shift) + (n >> (sub_shift + 2)) / root;
}

inline long long isqrt(long long n) {
    if (n < 0) {
        throw std::domain_error("isqrt requires a nonnegative argument");
    }
    if (n == 0) {
        return 0;
    }

    const auto bit_width = std::bit_width(static_cast<unsigned long long>(n));
    const int shift = (static_cast<int>(bit_width) - 1) / 2;
    const long long root = isqrt_aux(shift, n);
    return n / root < root ? root - 1 : root;
}

inline long long ipow(long long base, long long exponent) {
    if (exponent < 0) {
        throw std::domain_error("ipow requires a nonnegative exponent");
    }

    const auto multiply = [](long long a, long long b) {
        long long product;
        if (__builtin_mul_overflow(a, b, &product)) {
            throw std::overflow_error("ipow result is out of range");
        }
        return product;
    };

    long long result = 1;
    while (exponent > 0) {
        if (exponent % 2 != 0) {
            result = multiply(result, base);
        }
        exponent /= 2;
        if (exponent > 0) {
            base = multiply(base, base);
        }
    }
    return result;
}

inline std::vector<long long> enumerate_primes(long long n) {
    if (n < 2) {
        return {};
    }

    constexpr long long block_size = 32LL * 1024;
    const long long odd_count = (n - 1) / 2;
    const long long root = isqrt(n);

    struct Strike {
        long long prime;
        long long next_index;
    };
    std::vector<Strike> strikes;
    std::vector<unsigned char> small_composite(
        static_cast<std::size_t>(root + 1));
    for (long long prime = 3; prime <= root; prime += 2) {
        if (small_composite[static_cast<std::size_t>(prime)]) {
            continue;
        }
        const long long square = prime * prime;
        strikes.push_back({prime, (square - 3) / 2});
        for (long long multiple = square; multiple <= root;
             multiple += 2 * prime) {
            small_composite[static_cast<std::size_t>(multiple)] = 1;
        }
    }

    std::vector<long long> primes;
    if (n >= 10000) {
        const double limit = static_cast<double>(n);
        const double estimate = limit / (std::log(limit) - 1.2);
        if (estimate < static_cast<double>(primes.max_size())) {
            primes.reserve(static_cast<std::size_t>(estimate));
        }
    }
    primes.push_back(2);

    std::array<unsigned char, block_size> composite;
    std::size_t active_count = 0;
    for (long long block_begin = 0; block_begin < odd_count;
         block_begin += block_size) {
        const long long block_length =
            std::min(block_size, odd_count - block_begin);
        std::fill_n(composite.data(), block_length, 0);

        while (active_count < strikes.size() &&
               strikes[active_count].next_index < block_begin + block_length) {
            ++active_count;
        }
        for (std::size_t i = 0; i < active_count; ++i) {
            auto& [prime, next_index] = strikes[i];
            long long index = next_index - block_begin;
            for (; index < block_length; index += prime) {
                composite[static_cast<std::size_t>(index)] = 1;
            }
            next_index = block_begin + index;
        }
        for (long long index = 0; index < block_length; ++index) {
            if (!composite[static_cast<std::size_t>(index)]) {
                primes.push_back(2 * (block_begin + index) + 3);
            }
        }
    }
    return primes;
}

namespace procon_detail {

inline constexpr std::array small_primes{
    2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37,
};

inline long long multiply_mod(long long a, long long b, long long mod) {
    const __int128 product = static_cast<__int128>(a) * b;
    return static_cast<long long>(product % mod);
}

inline bool is_prime(long long n) {
    if (n < 2) {
        return false;
    }
    for (const int prime : small_primes) {
        if (n % prime == 0) {
            return n == prime;
        }
    }

    const int shifts = std::countr_zero(static_cast<unsigned long long>(n - 1));
    const long long odd_part = (n - 1) >> shifts;
    for (const int prime : small_primes) {
        long long value = 1;
        long long power = prime;
        for (long long exponent = odd_part; exponent > 0; exponent >>= 1) {
            if (exponent % 2 != 0) {
                value = multiply_mod(value, power, n);
            }
            power = multiply_mod(power, power, n);
        }
        if (value == 1) {
            continue;
        }
        for (int i = 1; i < shifts && value != n - 1; ++i) {
            value = multiply_mod(value, value, n);
        }
        if (value != n - 1) {
            return false;
        }
    }
    return true;
}

inline long long pollard_rho(long long n) {
    constexpr int batch_size = 128;
    constexpr int max_cycle_length = 1 << 18;
    thread_local std::mt19937_64 random;
    std::uniform_int_distribution<long long> pick(1, n - 1);

    for (;;) {
        const long long constant = pick(random);
        const auto advance = [n, constant](long long x) {
            const __int128 value = static_cast<__int128>(x) * x + constant;
            return static_cast<long long>(value % n);
        };

        long long position = pick(random);
        long long checkpoint = position;
        long long batch_start = position;
        long long divisor = 1;
        for (int length = 1; length <= max_cycle_length && divisor == 1;
             length *= 2) {
            checkpoint = position;
            for (int i = 0; i < length; ++i) {
                position = advance(position);
            }
            for (int offset = 0; offset < length && divisor == 1;
                 offset += batch_size) {
                batch_start = position;
                long long product = 1;
                const int count = std::min(batch_size, length - offset);
                for (int i = 0; i < count; ++i) {
                    position = advance(position);
                    const long long distance = std::abs(position - checkpoint);
                    product = multiply_mod(product, distance, n);
                }
                divisor = std::gcd(product, n);
            }
        }

        if (divisor == n) {
            do {
                batch_start = advance(batch_start);
                divisor = std::gcd(std::abs(batch_start - checkpoint), n);
            } while (divisor == 1);
        }
        if (divisor > 1 && divisor < n) {
            return divisor;
        }
    }
}

}

inline std::vector<std::pair<long long, int>> prime_factorize(long long n) {
    if (n < 1) {
        throw std::domain_error("prime_factorize requires n >= 1");
    }

    std::vector<long long> factors;
    for (const int prime : procon_detail::small_primes) {
        if (prime > n) {
            break;
        }
        while (n % prime == 0) {
            factors.push_back(prime);
            n /= prime;
        }
    }

    const auto split = [&factors](const auto& self, long long value) -> void {
        if (procon_detail::is_prime(value)) {
            factors.push_back(value);
            return;
        }
        const long long divisor = procon_detail::pollard_rho(value);
        self(self, divisor);
        self(self, value / divisor);
    };
    if (n > 1) {
        split(split, n);
    }

    std::sort(factors.begin(), factors.end());
    std::vector<std::pair<long long, int>> result;
    for (const long long prime : factors) {
        if (!result.empty() && result.back().first == prime) {
            ++result.back().second;
        } else {
            result.emplace_back(prime, 1);
        }
    }
    return result;
}

inline long long ncr_mod(long long n, long long r, long long m) {
    if (n < 0 || m <= 0) {
        throw std::domain_error("ncr_mod requires n >= 0 and m > 0");
    }
    if (r < 0 || r > n || m == 1) {
        return 0;
    }

    r = std::min(r, n - r);
    if (r == 0) {
        return 1;
    }
    if (r == 1) {
        return n % m;
    }

    const long long base = n - r;
    std::vector<long long> numerator(static_cast<std::size_t>(r));
    for (long long i = 0; i < r; ++i) {
        numerator[static_cast<std::size_t>(i)] = base + i + 1;
    }

    for (const long long prime : enumerate_primes(r)) {
        long long exponent = 0;
        for (long long quotient = r / prime; quotient > 0; quotient /= prime) {
            exponent += quotient;
        }
        const long long first_multiple = prime - 1 - base % prime;
        for (long long i = first_multiple; exponent > 0; i += prime) {
            auto& term = numerator[static_cast<std::size_t>(i)];
            while (exponent > 0 && term % prime == 0) {
                term /= prime;
                --exponent;
            }
        }
    }

    long long result = 1;
    for (const long long term : numerator) {
        result = procon_detail::multiply_mod(result, term, m);
    }
    return result;
}

template <class Mint>
inline Mint ncr_mod(long long n, long long r) {
    return Mint(ncr_mod(n, r, Mint::mod()));
}

template <class Mint>
    requires requires(const Mint& value) {
        value.val();
        Mint::mod();
    }
inline Mint ncr_mod(Mint n, Mint r) {
    return ncr_mod<Mint>(n.val(), r.val());
}

class NcrMod {
public:
    NcrMod(long long max_n, long long modulus) : max_n_(max_n), modulus_(modulus) {
        if (max_n < 0 || modulus <= 0) {
            throw std::domain_error("NcrMod requires max_n >= 0 and modulus > 0");
        }
        if (modulus == 1) {
            return;
        }
        if (static_cast<unsigned long long>(max_n) >= factorial_.max_size()) {
            throw std::length_error("NcrMod table is too large");
        }

        const auto limit = static_cast<std::size_t>(max_n);
        factorial_.resize(limit + 1, 1);
        inverse_factorial_.resize(limit + 1);

        // Use the inverse table as scratch space for the coprime part of each i.
        std::iota(inverse_factorial_.begin(), inverse_factorial_.end(), 0LL);
        long long remaining_modulus = modulus;
        for (long long prime = 2; prime <= max_n && remaining_modulus > 1; ++prime) {
            if (remaining_modulus % prime != 0) {
                continue;
            }
            do {
                remaining_modulus /= prime;
            } while (remaining_modulus % prime == 0);

            const auto step = static_cast<std::size_t>(prime);
            PrimeFactor factor{step, std::vector<std::size_t>(limit / step + 1), {1}};
            for (std::size_t i = 1; i < factor.exponents.size(); ++i) {
                auto& unit = inverse_factorial_[i * step];
                do {
                    unit /= prime;
                } while (unit % prime == 0);
                // v_p((i * p)!) = i + v_p(i!).
                factor.exponents[i] = i + factor.exponents[i / step];
            }
            // Each power of p up through max_n contributes at most one to v_p(nCr).
            for (long long quotient = max_n / prime; quotient > 0; quotient /= prime) {
                factor.powers.push_back(procon_detail::multiply_mod(
                    factor.powers.back(), prime, modulus));
            }
            factors_.push_back(std::move(factor));
        }

        for (std::size_t i = 1; i <= limit; ++i) {
            factorial_[i] = procon_detail::multiply_mod(
                factorial_[i - 1], inverse_factorial_[i], modulus);
        }
        long long inverse = invert(factorial_.back());
        for (std::size_t i = limit; i > 0; --i) {
            const long long unit = inverse_factorial_[i];
            inverse_factorial_[i] = inverse;
            inverse = procon_detail::multiply_mod(inverse, unit, modulus);
        }
        inverse_factorial_[0] = inverse;
    }

    long long operator()(long long n, long long r) const {
        if (n < 0) {
            throw std::domain_error("NcrMod requires n >= 0");
        }
        if (n > max_n_) {
            throw std::out_of_range("NcrMod requires n <= max_n");
        }
        if (r < 0 || r > n || modulus_ == 1) {
            return 0;
        }

        const auto total = static_cast<std::size_t>(n);
        const auto chosen = static_cast<std::size_t>(r);
        const auto unchosen = total - chosen;
        long long result = procon_detail::multiply_mod(
            factorial_[total], inverse_factorial_[chosen], modulus_);
        result = procon_detail::multiply_mod(result, inverse_factorial_[unchosen], modulus_);
        for (const auto& [prime, exponents, powers] : factors_) {
            const auto exponent = exponents[total / prime] -
                                  exponents[chosen / prime] - exponents[unchosen / prime];
            result = procon_detail::multiply_mod(result, powers[exponent], modulus_);
        }
        return result;
    }

private:
    struct PrimeFactor {
        std::size_t prime;
        std::vector<std::size_t> exponents;
        std::vector<long long> powers;
    };

    // The stripped factorial is coprime to the modulus.
    long long invert(long long value) const {
        long long remainder = modulus_;
        __int128 coefficient = 0;
        __int128 next_coefficient = 1;
        while (value != 0) {
            const long long quotient = remainder / value;
            const long long next_remainder = remainder % value;
            const __int128 following_coefficient = coefficient - quotient * next_coefficient;
            remainder = value;
            value = next_remainder;
            coefficient = next_coefficient;
            next_coefficient = following_coefficient;
        }
        if (coefficient < 0) {
            coefficient += modulus_;
        }
        return static_cast<long long>(coefficient);
    }

    long long max_n_;
    long long modulus_;
    std::vector<long long> factorial_;
    std::vector<long long> inverse_factorial_;
    std::vector<PrimeFactor> factors_;
};

#endif
