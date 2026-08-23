#include "test_harness.h"

#include "../Combinatorics.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <numeric>
#include <vector>

namespace {

using CBCommon::combinatorics::Combinatorics;
using CBCommon::combinatorics::extended_euclid;
using CBCommon::combinatorics::is_prime;
using CBCommon::combinatorics::mod_inverse;
using CBCommon::combinatorics::mul_;
using CBCommon::combinatorics::pow_mod;

constexpr std::uint32_t mod_ = 1'000'000'007U;

static_assert(pow_mod(3, 4, 17) == 13);
static_assert(pow_mod(9, 0, 17) == 1);
static_assert(is_prime(2));
static_assert(is_prime(97));
static_assert(!is_prime(1));
static_assert(Combinatorics<mod_>::prime_mod_);
static_assert(!Combinatorics<25>::prime_mod_);
static_assert(Combinatorics<17>::pow_mod(3, 4) == 13);

std::uint32_t reference_pow_(
    std::uint32_t base,
    std::uint32_t exponent,
    std::uint32_t modulus
) {
    std::uint64_t result = 1;
    std::uint64_t current = base % modulus;
    for (std::uint32_t i = 0; i < exponent; ++i) {
        result = result * current % modulus;
    }
    return static_cast<std::uint32_t>(result);
}

bool reference_prime_(std::uint32_t value) {
    if (value < 2) return false;
    for (std::uint32_t divisor = 2;
         static_cast<std::uint64_t>(divisor) * divisor <= value;
         ++divisor) {
        if (value % divisor == 0) return false;
    }
    return true;
}

void test_low_level_helpers_() {
    CHECK_EQ(
        (mul_<std::uint32_t, std::uint64_t>(4'000'000'000U, 2U)),
        8'000'000'000ULL
    );

    for (std::uint32_t modulus = 2; modulus <= 97; ++modulus) {
        for (std::uint32_t base = 0; base <= 40; ++base) {
            for (std::uint32_t exponent = 0; exponent <= 20; ++exponent) {
                CHECK_EQ(
                    pow_mod(base, exponent, modulus),
                    reference_pow_(base, exponent, modulus)
                );
            }
        }
    }

    for (std::uint32_t value = 0; value <= 10'000; ++value) {
        CHECK_EQ(is_prime(value), reference_prime_(value));
    }

    constexpr std::array<std::pair<std::int64_t, std::int64_t>, 6> pairs{{
        {1, 1},
        {3, 11},
        {30, 18},
        {240, 46},
        {1'000'000'007, 998'244'353},
        {0, 7},
    }};

    for (const auto& [a, b] : pairs) {
        const auto [x, y] = extended_euclid(a, b);
        CHECK_EQ(a * x + b * y, std::gcd(a, b));
    }

    CHECK_EQ(mod_inverse(3, 11), 4U);
    CHECK_EQ(mod_inverse(3, 11, true), 4U);
    CHECK_EQ(mod_inverse(3, 10), 7U);
    CHECK_EQ(mod_inverse(24, 25), 24U);
    CHECK_EQ(mod_inverse(1, 25), 1U);

#ifndef LOCAL
    CHECK_THROWS_AS(mod_inverse(2, 4), std::invalid_argument);
#endif
}

void test_prime_modulus_tables_() {
    constexpr int maximum_n = 200;
    const Combinatorics<mod_> combinatorics(maximum_n);

    CHECK_EQ(combinatorics.max_n, static_cast<std::size_t>(maximum_n));
    CHECK_EQ(combinatorics.fact.size(), static_cast<std::size_t>(maximum_n + 1));
    CHECK_EQ(combinatorics.inv.size(), static_cast<std::size_t>(maximum_n + 1));
    CHECK_EQ(combinatorics.fact[0], 1U);
    CHECK_EQ(combinatorics.inv[0], 1U);

    std::vector<std::vector<std::uint32_t>> combinations(
        maximum_n + 1,
        std::vector<std::uint32_t>(maximum_n + 1)
    );
    combinations[0][0] = 1;
    for (int n = 1; n <= maximum_n; ++n) {
        combinations[n][0] = combinations[n][n] = 1;
        for (int k = 1; k < n; ++k) {
            combinations[n][k] = static_cast<std::uint32_t>(
                (static_cast<std::uint64_t>(combinations[n - 1][k - 1]) +
                 combinations[n - 1][k]) % mod_
            );
        }
    }

    for (int n = 0; n <= maximum_n; ++n) {
        std::uint64_t permutation = 1;
        for (int k = 0; k <= n; ++k) {
            if (k > 0) {
                permutation = permutation * static_cast<std::uint32_t>(n - k + 1) % mod_;
            }
            CHECK_EQ(combinatorics.arnj(n, k), permutation);
            CHECK_EQ(combinatorics.comb(n, k), combinations[n][k]);
        }
    }

    CHECK_EQ(combinatorics.arnj(-1, 0), 0U);
    CHECK_EQ(combinatorics.arnj(5, -1), 0U);
    CHECK_EQ(combinatorics.arnj(4, 5), 0U);
    CHECK_EQ(combinatorics.comb(-1, 0), 0U);
    CHECK_EQ(combinatorics.comb(5, -1), 0U);
    CHECK_EQ(combinatorics.comb(4, 5), 0U);

    const Combinatorics<7> empty(0);
    CHECK_EQ(empty.fact[0], 1U);
    CHECK_EQ(empty.inv[0], 1U);
    CHECK_EQ(empty.comb(0, 0), 1U);
}

void test_composite_modulus_tables_() {
    const Combinatorics<25> combinatorics(4);
    constexpr std::uint32_t expected_combination[5][5] = {
        {1, 0, 0, 0, 0},
        {1, 1, 0, 0, 0},
        {1, 2, 1, 0, 0},
        {1, 3, 3, 1, 0},
        {1, 4, 6, 4, 1},
    };

    for (int n = 0; n <= 4; ++n) {
        for (int k = 0; k <= n; ++k) {
            CHECK_EQ(combinatorics.comb(n, k), expected_combination[n][k]);
        }
    }
}

void test_release_errors_() {
#ifndef LOCAL
    CHECK_THROWS_AS((Combinatorics<7>{7}), std::invalid_argument);
    CHECK_THROWS_AS((Combinatorics<8>{2}), std::invalid_argument);

    const Combinatorics<mod_> combinatorics(10);
    CHECK_THROWS_AS(combinatorics.arnj(11, 1), std::invalid_argument);
    CHECK_THROWS_AS(combinatorics.comb(11, 1), std::invalid_argument);
#endif
}

} // namespace

int main() {
    return test::run("combinatorics", [] {
        test_low_level_helpers_();
        test_prime_modulus_tables_();
        test_composite_modulus_tables_();
        test_release_errors_();
    });
}
