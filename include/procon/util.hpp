#ifndef PROCON_UTIL_HPP
#define PROCON_UTIL_HPP

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <stdexcept>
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

#endif
