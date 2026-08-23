#pragma once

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

#include "__common.h"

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
