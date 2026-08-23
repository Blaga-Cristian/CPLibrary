#pragma once

/*
Contract: Combinatorics requires a modulus greater than one, a precomputation
size smaller than the modulus, and an invertible maximum factorial. The latter
condition matters for composite moduli. arnj and comb return zero for negative
arguments or when k exceeds n; otherwise n must be within the precomputed
range. mod_inverse requires coprime arguments. Construction takes linear time
in the requested size, modular powers take logarithmic time, and precomputed
queries take constant time. Invalid checked inputs assert in LOCAL builds and
throw exceptions otherwise.
 */

#include <stdexcept>
#include <vector>
#include <cstdint>
#include <numeric>
#include <cassert>
#include <utility>
#include <cstddef>

namespace CBCommon {

namespace combinatorics {

template<class T, class TMP>
inline constexpr TMP mul_(T const& a, T const& b) {
    return static_cast<TMP>(a) * static_cast<TMP>(b);
}

using value_type = std::uint32_t;
using signed_value_type = std::int32_t;
using tmp_type = std::uint64_t;
using signed_tmp_type = std::int64_t;

inline static constexpr value_type pow_mod(value_type base, value_type exp, value_type Mod) {
    value_type ret = 1;
    for(; exp; exp >>= 1, base = mul_<value_type, tmp_type>(base, base) % Mod)
        if (exp & 1)
            ret = mul_<value_type, tmp_type>(ret, base) % Mod;
    return ret;
}

// Is recrusive, so have to use tmp_type arguments
static constexpr std::pair<signed_tmp_type, signed_tmp_type> extended_euclid(signed_tmp_type a, signed_tmp_type b) {
    if (!b) return {1, 0};
    auto [x, y] = extended_euclid(b, a % b);
    return {y, x - (a / b) * y};
}

static constexpr value_type mod_inverse(value_type base, value_type Mod, bool is_prime = false) {
    #ifdef LOCAL
    assert(std::gcd(base, Mod) == 1);
    #else
    if (std::gcd(base, Mod) != 1) {
        throw std::invalid_argument("base and Mod are not pair-wise prime");
    }
    #endif

    if (is_prime) {
        return pow_mod(base, Mod - 2, Mod);
    }

    auto [ret, _] = extended_euclid(base, Mod);
    ret %= Mod;
    if (ret < 0)ret += Mod;
    return ret;
}

inline constexpr bool is_prime(value_type x) {
    if (x <= 1)return false;
    if (x == 2)return true;
    if (x % 2 == 0)return false;
    
    for (value_type i = 3; mul_<value_type, tmp_type>(i, i) <= x; i += 2) {
        if (x % i == 0)return false;
    }

    return true;
}

template <value_type Mod>
class Combinatorics {
    static_assert(Mod > 1, "Modulus must exceed 1.");
public:

    std::size_t max_n;
    std::vector<value_type> fact, inv;
    inline static constexpr bool prime_mod_ = is_prime(Mod);

    static constexpr value_type pow_mod(value_type base, value_type exp) {
        return combinatorics::pow_mod(base, exp, Mod);
    }

    explicit Combinatorics(std::size_t sz) : max_n(sz) {
        #ifdef LOCAL
        assert(sz < Mod);
        #else
        if (sz >= Mod) {
            throw std::invalid_argument(
                "Precomputation size must be smaller than modulus"
            );
        }
        #endif

        fact.resize(sz + 1), inv.resize(sz + 1);
        
        fact[0] = 1;
        for(std::size_t i = 1; i <= sz; ++i)
            fact[i] = mul_<value_type, tmp_type>(i, fact[i - 1]) % Mod;

        inv[sz] = mod_inverse(fact[sz], Mod, prime_mod_);
        for(std::size_t i = sz; i > 0; --i)
            inv[i - 1] = mul_<value_type, tmp_type>(i, inv[i]) % Mod;
    }

    inline value_type arnj(signed_value_type n, signed_value_type k) const {
        if (n < 0 || k < 0 || n < k)return 0;

        #ifdef LOCAL
        assert(static_cast<value_type>(n) <= max_n);
        #else
        if (static_cast<value_type>(n) > max_n) {
            throw std::invalid_argument("n must be less than the precomputed size.");
        }
        #endif

        return mul_<value_type, tmp_type>(fact[n], inv[n - k]) % Mod;
    }
    
    inline value_type comb(signed_value_type n, signed_value_type k) const {
        if(n < 0 || k < 0 || n < k)return 0;
        return mul_<value_type, tmp_type>(
            arnj(n, k),
            inv[k]
        ) % Mod;
    }

};

}


}
