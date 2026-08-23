#include "test_harness.h"

#include "../Treap.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <random>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace {

struct TreapValue {
    long long single = 0;
    long long sum = 0;
    long long add = 0;
    long long assigned = 0;
    bool has_assignment = false;

    TreapValue() = default;

    explicit TreapValue(long long value) : single(value), sum(value) {}
};

template<class Node>
void apply_assignment_(Node* node, long long value) {
    if (node == nullptr) return;

    auto& data = v(node);
    data.single = value;
    data.sum = value * static_cast<long long>(size(node));
    data.add = 0;
    data.assigned = value;
    data.has_assignment = true;
}

template<class Node>
void apply_addition_(Node* node, long long delta) {
    if (node == nullptr) return;

    auto& data = v(node);
    data.single += delta;
    data.sum += delta * static_cast<long long>(size(node));
    if (data.has_assignment) {
        data.assigned += delta;
    } else {
        data.add += delta;
    }
}

inline constexpr auto treap_recalc_ = []<class Node>(Node* node) {
    auto result = v(node);
    result.sum = get(node->l).sum + result.single + get(node->r).sum;
    return result;
};

inline constexpr auto treap_push_ = []<class Node>(Node* node) {
    if (node == nullptr) return;

    const auto pending = v(node);
    if (pending.has_assignment) {
        apply_assignment_(node->l, pending.assigned);
        apply_assignment_(node->r, pending.assigned);
    }
    if (pending.add != 0) {
        apply_addition_(node->l, pending.add);
        apply_addition_(node->r, pending.add);
    }

    v(node).has_assignment = false;
    v(node).add = 0;
};

using Node = CBCommon::Treap<TreapValue, treap_recalc_, treap_push_>;

static_assert(!std::is_copy_constructible_v<Node>);
static_assert(!std::is_move_constructible_v<Node>);
static_assert(!std::is_copy_assignable_v<Node>);
static_assert(!std::is_move_assignable_v<Node>);

struct OwnedTreap {
    std::vector<std::unique_ptr<Node>> nodes;
    Node* root = nullptr;

    explicit OwnedTreap(const std::vector<long long>& values) {
        nodes.reserve(values.size());
        for (const auto value : values) {
            nodes.push_back(std::make_unique<Node>(TreapValue{value}));
            root = combine(root, nodes.back().get());
        }
    }
};

void collect_(Node* node, std::vector<long long>& output) {
    if (node == nullptr) return;
    treap_push_(node);
    collect_(node->l, output);
    output.push_back(v(node).single);
    collect_(node->r, output);
}

std::vector<long long> materialize_(Node* root) {
    std::vector<long long> result;
    result.reserve(size(root));
    collect_(root, result);
    return result;
}

void range_add_(Node*& root, std::size_t left, std::size_t right, long long delta) {
    auto parts = split3(root, left, right + 1);
    apply_addition_(parts[1], delta);
    root = combine3(parts);
}

void range_assign_(
    Node*& root,
    std::size_t left,
    std::size_t right,
    long long value
) {
    auto parts = split3(root, left, right + 1);
    apply_assignment_(parts[1], value);
    root = combine3(parts);
}

long long reference_sum_(
    const std::vector<long long>& values,
    std::size_t left,
    std::size_t right
) {
    long long result = 0;
    for (std::size_t index = left; index <= right; ++index) {
        result += values[index];
    }
    return result;
}

void test_construction_and_accessors_() {
    Node default_node;
    CHECK_EQ(size(&default_node), 1U);
    CHECK_EQ(v(&default_node).sum, 0LL);

    TreapValue initial{17};
    Node forwarded_node(initial);
    CHECK_EQ(v(&forwarded_node).single, 17LL);
    v(&forwarded_node).single = 19;
    CHECK_EQ(v(&forwarded_node).single, 19LL);

    const Node& const_node = forwarded_node;
    CHECK_EQ(v(&const_node).single, 19LL);

    const Node* null_node = nullptr;
    CHECK_EQ(size(null_node), 0U);
    CHECK_EQ(get(null_node).sum, 0LL);
}

void test_combine_and_splits_() {
    OwnedTreap tree({1, 2, 3, 4, 5, 6});
    CHECK_EQ(size(tree.root), 6U);
    CHECK_EQ(v(tree.root).sum, 21LL);
    CHECK_EQ(materialize_(tree.root), std::vector<long long>({1, 2, 3, 4, 5, 6}));

    auto [empty_left, all_right] = lsplit(tree.root, 0);
    CHECK(empty_left == nullptr);
    tree.root = combine(empty_left, all_right);

    auto [all_left, empty_right] = lsplit(tree.root, size(tree.root));
    CHECK(empty_right == nullptr);
    tree.root = combine(all_left, empty_right);

    auto [left, right] = lsplit(tree.root, 2);
    CHECK_EQ(materialize_(left), std::vector<long long>({1, 2}));
    CHECK_EQ(materialize_(right), std::vector<long long>({3, 4, 5, 6}));
    tree.root = combine(left, right);

    auto [prefix, suffix] = rsplit(tree.root, 2);
    CHECK_EQ(materialize_(prefix), std::vector<long long>({1, 2, 3, 4}));
    CHECK_EQ(materialize_(suffix), std::vector<long long>({5, 6}));
    tree.root = combine(prefix, suffix);

    auto parts = split3(tree.root, 1, 5);
    CHECK_EQ(materialize_(parts[0]), std::vector<long long>({1}));
    CHECK_EQ(materialize_(parts[1]), std::vector<long long>({2, 3, 4, 5}));
    CHECK_EQ(materialize_(parts[2]), std::vector<long long>({6}));
    tree.root = combine3(parts);

    CHECK_EQ(query(tree.root, 1, 4).sum, 14LL);
    CHECK_EQ(materialize_(tree.root), std::vector<long long>({1, 2, 3, 4, 5, 6}));
}

void test_lazy_updates_and_assignment_to_zero_() {
    OwnedTreap tree({1, 2, 3, 4, 5, 6});

    range_add_(tree.root, 1, 4, 10);
    CHECK_EQ(materialize_(tree.root), std::vector<long long>({1, 12, 13, 14, 15, 6}));
    CHECK_EQ(query(tree.root, 0, 5).sum, 61LL);

    range_assign_(tree.root, 2, 4, 0);
    CHECK_EQ(materialize_(tree.root), std::vector<long long>({1, 12, 0, 0, 0, 6}));
    CHECK_EQ(query(tree.root, 1, 4).sum, 12LL);

    range_add_(tree.root, 3, 5, -7);
    CHECK_EQ(materialize_(tree.root), std::vector<long long>({1, 12, 0, -7, -7, -1}));
    CHECK_EQ(v(tree.root).sum, -2LL);
}

void test_randomized_against_vector_() {
    constexpr std::size_t count = 80;
    std::vector<long long> values(count);
    for (std::size_t index = 0; index < count; ++index) {
        values[index] = static_cast<long long>(index % 17) - 8;
    }

    OwnedTreap tree(values);
    std::mt19937_64 random(0x7EA9'0001ULL);

    for (int operation = 0; operation < 10'000; ++operation) {
        auto left = static_cast<std::size_t>(random() % count);
        auto right = static_cast<std::size_t>(random() % count);
        if (left > right) std::swap(left, right);

        switch (random() % 4) {
        case 0: {
            const auto value = static_cast<long long>(random() % 101) - 50;
            range_assign_(tree.root, left, right, value);
            for (std::size_t index = left; index <= right; ++index) {
                values[index] = value;
            }
            break;
        }
        case 1:
        case 2: {
            const auto delta = static_cast<long long>(random() % 101) - 50;
            range_add_(tree.root, left, right, delta);
            for (std::size_t index = left; index <= right; ++index) {
                values[index] += delta;
            }
            break;
        }
        default:
            CHECK_EQ(query(tree.root, left, right).sum, reference_sum_(values, left, right));
            break;
        }

        CHECK_EQ(size(tree.root), count);
        CHECK_EQ(v(tree.root).sum, reference_sum_(values, 0, count - 1));
        if (operation % 100 == 0) {
            CHECK_EQ(materialize_(tree.root), values);
        }
    }

    CHECK_EQ(materialize_(tree.root), values);
}

#ifndef LOCAL
void test_release_errors_() {
    OwnedTreap tree({1, 2, 3});
    Node* null_node = nullptr;
    const Node* const_null_node = nullptr;

    CHECK_THROWS_AS(v(null_node), std::invalid_argument);
    CHECK_THROWS_AS(v(const_null_node), std::invalid_argument);
    CHECK_THROWS_AS(lsplit(tree.root, 4), std::out_of_range);
    CHECK_THROWS_AS(rsplit(tree.root, 4), std::out_of_range);
    CHECK_THROWS_AS(split3(tree.root, 2, 1), std::out_of_range);
    CHECK_THROWS_AS(split3(tree.root, 0, 4), std::out_of_range);
    CHECK_THROWS_AS(query(tree.root, 2, 1), std::out_of_range);
    CHECK_THROWS_AS(query(tree.root, 0, 3), std::out_of_range);
}
#endif

void run_all_() {
    test_construction_and_accessors_();
    test_combine_and_splits_();
    test_lazy_updates_and_assignment_to_zero_();
    test_randomized_against_vector_();
#ifndef LOCAL
    test_release_errors_();
#endif
}

} // namespace

int main() {
    return test::run("Treap", run_all_);
}
