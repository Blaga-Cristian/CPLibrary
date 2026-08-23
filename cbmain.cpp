#include <bits/stdc++.h>

#define LOCAL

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

/*
Contract: the tree has positive size, uses zero-based indices, and accepts
inclusive ranges. Build initializes the leaves before logical use. MERGE must
associatively combine its arguments in left-to-right order. An update callback
must keep the aggregate for its complete segment current and record any lazy
state needed by descendants. Before descent, PUSH must apply pending state to
both children and clear it from the parent without making the parent aggregate
stale. Callbacks may optionally receive segment bounds and the internal node
index. Build is linear; constant-time callbacks give logarithmic range updates
and queries. Invalid checked inputs assert in LOCAL builds and throw otherwise.
 */

#include <vector>
#include <cassert>
#include <limits>
#include <stdexcept>
#include <cstddef>
#include <type_traits>


/*
Contract: dependent_false is intended for static assertions whose result must
depend on a template parameter. identity_projection returns a value copy of its
argument. no_op accepts and ignores arguments of any type and never throws.
 */

#include <type_traits>

namespace CBCommon {

template<class...>
struct dependent_false : std::false_type {};

struct identity_projection_t {
	template<class T>
	constexpr T operator () (const T& val) const {return val;}
};
inline constexpr identity_projection_t identity_projection{};

struct no_op_t {
	template<class ...Args>
	constexpr void operator () (Args&&...) const noexcept {}
};
inline constexpr no_op_t no_op{};

}

#ifdef LOCAL
#define SEG_TREE_AT(i) tree_[i]
#else
#define SEG_TREE_AT(i) tree_.at(i)
#endif

namespace CBCommon {

template<class T, auto MERGE = CBCommon::no_op, auto PUSH = CBCommon::no_op>
class SegTree { 
private:
    static std::size_t get_storage_size(std::size_t size) {
        #ifdef LOCAL
        assert(size > 0);
        assert(size <= std::numeric_limits<std::size_t>::max() / 4);
        #else
        if(size == 0) {
            throw std::invalid_argument("SegTree size must be positive");
        }
        if(size > std::numeric_limits<std::size_t>::max() / 4) {
            throw std::length_error("SegTree size is too large");
        }
        #endif
        return 4 * size;
    }

    std::size_t size_;
    std::vector<T> tree_;

    inline void call_push(T& p, T& l, T& r, std::size_t nod, std::size_t st, std::size_t dr) {
        if constexpr(std::is_invocable_v<const decltype(PUSH)&, T&, T&, T&, std::size_t, std::size_t, std::size_t>) {
            PUSH(p, l, r, nod, st, dr);
        } else if constexpr(std::is_invocable_v<const decltype(PUSH)&, T&, T&, T&, std::size_t, std::size_t>) {
            PUSH(p, l, r, st, dr);
        } else if constexpr(std::is_invocable_v<const decltype(PUSH)&, T&, T&, T&>) {
            PUSH(p, l, r);
        } else {
            static_assert(CBCommon::dependent_false<const decltype(PUSH)&>::value, "Bad PUSH signature");
        }
    }

    template<class APPLY>
    inline void call_update(const APPLY& f, T& x, std::size_t nod, std::size_t st, std::size_t dr) {
        if constexpr(std::is_invocable_v<const APPLY&, T&, std::size_t, std::size_t, std::size_t>) {
            f(x, nod, st, dr);
        } else if constexpr (std::is_invocable_v<const APPLY&, T&, std::size_t, std::size_t>) {
            f(x, st, dr);
        } else if constexpr (std::is_invocable_v<const APPLY&, T&>) {
            f(x);
        } else {
            static_assert(CBCommon::dependent_false<APPLY>::value, "Bad update callback signature");
        }
    }
    template<class APPLY>
    void update_impl(std::size_t l, std::size_t r, const APPLY& f, std::size_t nod, std::size_t st, std::size_t dr) {
        if(l <= st && dr <= r) {
            call_update(f, SEG_TREE_AT(nod), nod, st, dr);
            return;
        }
        if(st != dr)call_push(SEG_TREE_AT(nod), SEG_TREE_AT(nod << 1), SEG_TREE_AT(nod << 1 | 1), nod, st, dr);
        std::size_t m = st + (dr - st) / 2;
        if(l <= m)update_impl(l, r, f, nod << 1, st, m);
        if(r > m)update_impl(l, r, f, nod << 1 | 1, m + 1, dr);
        SEG_TREE_AT(nod) = MERGE(SEG_TREE_AT(nod << 1), SEG_TREE_AT(nod << 1 | 1));
    }

    template<class R, class PROJ> 
    inline R call_project(const PROJ& p, const T& x, std::size_t nod, std::size_t st, std::size_t dr) {
        if constexpr(std::is_invocable_r_v<R, const PROJ&, const T&, std::size_t, std::size_t, std::size_t>) {
            return p(x, nod, st, dr);
        } else if constexpr(std::is_invocable_r_v<R, const PROJ&, const T&, std::size_t, std::size_t>) {
            return p(x, st, dr);
        } else if constexpr(std::is_invocable_r_v<R, const PROJ&, const T&>) {
            return p(x);
        } else {
            static_assert(CBCommon::dependent_false<PROJ>::value, "Bad project callback signature");
        }
    }
    template<class R, class COMBINE, class PROJ>
    R query_impl(std::size_t l, std::size_t r, const COMBINE& f, const PROJ& p, std::size_t nod, std::size_t st, std::size_t dr) {
        if(l <= st && dr <= r) {
            return call_project<R>(p, SEG_TREE_AT(nod), nod, st, dr);
        }
        if(st != dr)call_push(SEG_TREE_AT(nod), SEG_TREE_AT(nod << 1), SEG_TREE_AT(nod << 1 | 1), nod, st, dr);
        std::size_t m = st + (dr - st) / 2;
        if(r <= m)return query_impl<R>(l, r, f, p, nod << 1, st, m);
        else if(l > m)return query_impl<R>(l, r, f, p, nod << 1 | 1, m + 1, dr);
        return f(query_impl<R>(l, r, f, p, nod << 1, st, m), query_impl<R>(l, r, f, p, nod << 1 | 1, m + 1, dr));
    }

    template<class APPLY> 
    void build_impl(const APPLY& apply, std::size_t nod, std::size_t st, std::size_t dr) {
        if(st == dr) {
            call_update(apply, SEG_TREE_AT(nod), nod, st, dr);
            return;
        }
        std::size_t m = st + (dr - st) / 2;
        build_impl(apply, nod << 1, st, m);
        build_impl(apply, nod << 1 | 1, m + 1, dr);
        SEG_TREE_AT(nod) = MERGE(SEG_TREE_AT(nod << 1), SEG_TREE_AT(nod << 1 | 1));
    }

public:

    explicit SegTree(std::size_t size) 
    : size_{size}, tree_(get_storage_size(size)) 
    {}

    template<class APPLY>
    void Build(const APPLY& apply) {
        build_impl(apply, 1, 0, size_ - 1);
    }

    template<class APPLY>
    void Update(std::size_t l, std::size_t r, const APPLY& f) {
        #ifdef LOCAL
        assert(l < size_);
        assert(r < size_);
        assert(l <= r);
        #else 
        if(l > r || r >= size_) {
            throw std::out_of_range("Bad SegTree range");
        }
        #endif
        update_impl(l, r, f, 1, 0, size_ - 1);
    }

    template<class R, class COMBINE, class PROJ>
    R Query(std::size_t l, std::size_t r, const COMBINE& f, const PROJ& p) {
        #ifdef LOCAL
        assert(l < size_);
        assert(r < size_);
        assert(l <= r);
        #else
        if(l > r || r >= size_) {
            throw std::out_of_range("Bad SegTree range");
        }
        #endif
        return query_impl<R>(l, r, f, p, 1, 0, size_ - 1);
    }

    template<class R, class COMBINE>
    R Query(std::size_t l, std::size_t r, const COMBINE& f) {
        #ifdef LOCAL
        assert(l < size_);
        assert(r < size_);
        assert(l <= r);
        #else 
        if(l > r || r >= size_) {
            throw std::out_of_range("Bad SegTree range");
        }
        #endif
        return query_impl<R>(l, r, f, CBCommon::identity_projection, 1, 0, size_ - 1);
    }

    T Query(std::size_t l, std::size_t r) {
        #ifdef LOCAL
        assert(l < size_);
        assert(r < size_);
        assert(l <= r);
        #else 
        if(l > r || r >= size_) {
            throw std::out_of_range("Bad SegTree range");
        }
        #endif
        return query_impl<T>(l, r, MERGE, CBCommon::identity_projection, 1, 0, size_ - 1);
    }
};
} // CBCommon

#undef SEG_TREE_AT

/*
Contract: a D-dimensional tree is constructed with exactly D positive extents
and uses zero-based coordinates. Update applies the supplied mutation to every
Fenwick bucket containing the point. Query returns the inclusive prefix ending
at the supplied point. The projection maps a stored value to the result type,
and combine must associate those results correctly. A default-constructed T
represents an empty aggregate. Update and query are logarithmic in every
dimension. Invalid checked inputs assert in LOCAL builds and throw otherwise.
 */

#include <vector>
#include <stdexcept>
#include <limits>
#include <cassert>
#include <type_traits>
#include <cstddef>


#ifdef LOCAL 
#define FENWICK_TREE_AT(i) tree_[i]
#else
#define FENWICK_TREE_AT(i) tree_.at(i)
#endif

namespace CBCommon {

template<std::size_t D, class T>
class FenwickTree { 
private:

    static std::size_t get_storage_size(std::size_t size) {
        #ifdef LOCAL
        assert(size > 0);
        assert(size < std::numeric_limits<std::size_t>::max());
        #else 
        if(size == 0) {
            throw std::invalid_argument("FenwickTree size must be positive");
        }
        if(size >= std::numeric_limits<std::size_t>::max()) {
            throw std::length_error("FenwickTree size is too large");
        }
        #endif

        return size + 1;
    }

    std::size_t size_;
    std::vector<FenwickTree<D - 1, T>> tree_;

    template<class F, class ...Args>
    void update_impl(const F& f, std::size_t p, Args ...args) {
        ++ p;
        for(; p <= size_; p += p & -p)
            FENWICK_TREE_AT(p).Update(f, args...);
    }

    template<class R, class COMBINE, class PROJ, class ...Args>
    R query_impl(const COMBINE& combine, const PROJ& proj, std::size_t p, Args ...args) {
        ++ p;
        auto ret = FENWICK_TREE_AT(p).template Query<R>(combine, proj, args...);
        p -= p & -p;
        for(; p; p -= p & -p)
            ret = combine(FENWICK_TREE_AT(p).template Query<R>(combine, proj, args...), ret);
        return ret;
    }

public:

    template<class ...Sizes>
    explicit FenwickTree(std::size_t size, Sizes ...sizes)
    : size_{size} {
        static_assert(sizeof...(Sizes) == D - 1, "Wrong number of dimensions");

        std::size_t storage_size = get_storage_size(size);
        tree_.reserve(storage_size);

        for(std::size_t i = 0; i < storage_size; ++i) {
            tree_.emplace_back(sizes...);
        }
    }

    template<class F, class ...Args>
    void Update(const F& f, std::size_t p, Args ...args) {
        #ifdef LOCAL
        assert(p < size_);
        #else 
        if (p >= size_) {
            throw std::out_of_range("Bad FenwickTree update point");
        } 
        #endif
        static_assert(sizeof...(Args) == D - 1, "Wrong number of coordinates");
        update_impl(f, p, args...);
    }

    template<class R, class COMBINE, class PROJ, class ...Args>
    requires std::is_invocable_r_v<R, const PROJ&, const T&>
    R Query(const COMBINE& combine, const PROJ& proj, std::size_t p, Args ...args) {
        #ifdef LOCAL
        assert(p < size_);
        #else 
        if (p >= size_) {
            throw std::out_of_range("Bad FenwickTree query point");
        }
        #endif
        static_assert(sizeof...(Args) == D - 1, "Wrong number of coordinates");
        return query_impl<R>(combine, proj, p, args...);
    }

    template<class R, class COMBINE, class ...Args>
    R Query(const COMBINE& combine, std::size_t p, Args ...args) {
        #ifdef LOCAL
        assert(p < size_);
        #else
        if (p >= size_) {
            throw std::out_of_range("Bad FenwickTree query point");
        }
        #endif
        static_assert(sizeof...(Args) == D - 1, "Wrong number of coordinates");
        return query_impl<R>(combine, CBCommon::identity_projection, p, args...);
    }
};

template<class T> 
class FenwickTree<0, T> {
private:

    T tree_;

    template<class F>
    inline void call_update(const F& f) {
        if constexpr(std::is_invocable_v<const F&, T&>) {
            f(tree_);
        } else {
            static_assert(CBCommon::dependent_false<F>::value, "Bad update callback signature");
        }
    }
    template<class F>
    void update_impl(const F& f) {
        call_update(f);
    }
    

    template<class R, class PROJ>
    inline R call_proj(const PROJ& proj) {
        if constexpr(std::is_invocable_r_v<R, const PROJ&, const T&>) {
            return proj(tree_);
        } else {
            static_assert(CBCommon::dependent_false<PROJ>::value, "Bad projection callback signature");
        }
    }
    template<class R, class PROJ>
    R query_impl(const PROJ& proj) {
        return call_proj<R>(proj);
    }

public:
    FenwickTree() 
    : tree_{} {}

    template<class F>
    void Update(const F& f) {
        update_impl(f);
    }

    template<class R, class COMBINE, class PROJ>
    R Query(const COMBINE&, const PROJ& proj) {
        return query_impl<R>(proj);
    }

    template<class R, class COMBINE> 
    R Query(const COMBINE&) {
        return query_impl<R>(CBCommon::identity_projection);
    }
};
} // CBCommon

#undef FENWICK_TREE_AT

/*
Contract: this is an intrusive treap, so the caller owns every node and must
keep it alive at a stable address. combine requires every left element to
precede every right element. A default-constructed T represents a null subtree,
and val must always contain the logically current subtree aggregate. RECALC
returns the new value after child links change. Before structural descent, PUSH
must propagate pending state to non-null children and clear it from the current
node without making its aggregate stale. lsplit and rsplit use element counts;
split3 uses half-open boundaries, while query uses an inclusive range and
reassembles the tree. Operations take logarithmic expected time and linear
worst-case time. Invalid checked ranges assert in LOCAL builds and throw
otherwise.
 */

#include <random>
#include <stdexcept>
#include <utility>
#include <cassert>
#include <array>
#include <cstddef>


namespace CBCommon {

template<class T, auto RECALC = CBCommon::no_op, auto PUSH = CBCommon::no_op>
class Treap {
private:

	inline static thread_local std::mt19937_64 rng_{
		std::random_device{}()
	};
	std::mt19937_64::result_type priority_ = rng_();

	std::size_t size_;

	static void recalc_size_(Treap* node) {
		if (node == nullptr) return;
		node->size_ = size(node->l) + 1 + size(node->r);
	}

public:
	// Have to make the children public to allow reflection operations
	Treap *l = nullptr, *r = nullptr;
	T val;

	template<class R>
	explicit Treap(R&& val) : 
		size_{1},
		val(std::forward<R>(val))
		{}

	explicit Treap() :
		size_{1}, val{} {}

	Treap(const Treap&) = delete;
	Treap(Treap&&) = delete;
	Treap& operator = (const Treap&) = delete;
	Treap& operator = (Treap&&) = delete;


	friend std::size_t size(const Treap* node) noexcept {
		if (node == nullptr)
			return 0;
		return node->size_;
	}

	friend T get(const Treap* node) {
		if (node == nullptr)
			return T{};
		return node->val;
	}

	friend T& v(Treap* node) {
		#ifdef LOCAL
		assert(node != nullptr);
		#else
		if (node == nullptr)
			throw std::invalid_argument("Bad pointer value");
		#endif
		return node->val;
	}

	friend const T& v(const Treap* node) {
		#ifdef LOCAL
		assert(node != nullptr);
		#else
		if (node == nullptr)
			throw std::invalid_argument("Bad pointer value");
		#endif
		return node->val;
	}

	friend auto combine(Treap* left_node, Treap* right_node) {
		if (left_node == nullptr)return right_node;
		if (right_node == nullptr)return left_node;

		if (left_node->priority_ > right_node->priority_) {
			PUSH(left_node);
			left_node->r = combine(left_node->r, right_node);
			recalc_size_(left_node);
			
			left_node->val = RECALC(left_node);
			return left_node;
		} else {
			PUSH(right_node);
			right_node->l = combine(left_node, right_node->l);
			recalc_size_(right_node);
			
			right_node->val = RECALC(right_node);
			return right_node;
		}
	}

	friend std::pair<Treap*, Treap*> lsplit(Treap* node, std::size_t in_left) {
		#ifdef LOCAL
		assert(in_left <= size(node));
		#else
		if (in_left > size(node)) {
			throw std::out_of_range("Number of elements in the resulting part exceeds the number of elements in the whole.");
		}
		#endif

		if (in_left == 0)return {nullptr, node};
		if (size(node) == in_left)return {node, nullptr};

		PUSH(node);

		if (size(node->l) >= in_left) {
			auto [l, r] = lsplit(node->l, in_left);
			node->l = r;
			recalc_size_(node);
			node->val = RECALC(node);
			return {l, node};
		} else {
			auto [l, r] = lsplit(node->r, in_left - size(node->l) - 1);
			node->r = l;
			recalc_size_(node);
			node->val = RECALC(node);
			return {node, r};
		}
	}

	friend auto rsplit(Treap* node, std::size_t in_right) {
		#ifdef LOCAL
		assert(in_right <= size(node));
		#else 
		if (in_right > size(node)) {
			throw std::out_of_range("Number of elements in the resulting part exceeds the number of elements in the whole.");
		}
		#endif

		return lsplit(node, size(node) - in_right);
	}



	using triple = std::array<Treap*, 3>;

	friend triple split3(Treap* node, std::size_t left_split, std::size_t right_split) {
		const auto node_count = size(node);

		#ifdef LOCAL
		assert(left_split <= right_split);
		assert(right_split <= node_count);
		#else
		if (left_split > right_split ||
			right_split > node_count) {
			throw std::out_of_range(
				"Bad Treap split range"
			);
		}
		#endif

		auto [left, center_and_right] = lsplit(node, left_split);

		auto [center, right] = lsplit(center_and_right, right_split - left_split);

		return {left, center, right};
	}

	friend Treap* combine3(triple node) {
		return combine(combine(node[0], node[1]), node[2]);
	}

	friend T query(Treap*& node, std::size_t l, std::size_t r) {
		const auto node_count = size(node);
		
        #ifdef LOCAL
        assert(l < node_count);
        assert(r < node_count);
        assert(l <= r);
        #else 
        if(l > r || r >= node_count) {
            throw std::out_of_range("Bad Treap range");
        }
        #endif

		auto tmp = split3(node, l, r + 1);
		T ret = v(tmp[1]);
		node = combine3(tmp);
		return ret;
	}
};
} // CBCommon


int main() {
	return 0;
}
