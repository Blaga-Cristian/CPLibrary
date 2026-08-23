#pragma once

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

#include "__common.h"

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
