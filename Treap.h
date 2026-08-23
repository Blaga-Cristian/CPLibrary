#pragma once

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

#include "__common.h"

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
