#include "test_harness.h"

#include "../SegTree.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <limits>
#include <random>
#include <stdexcept>
#include <vector>

namespace {

inline constexpr auto int_sum_merge_ = [](const int& left, const int& right) {
    return left + right;
};

struct LazyNode {
    long long sum = 0;
    long long lazy = 0;
    std::size_t length = 0;
};

void apply_add_(LazyNode& node, long long delta) {
    node.sum += delta * static_cast<long long>(node.length);
    node.lazy += delta;
}

inline constexpr auto lazy_merge_ = [](
    const LazyNode& left,
    const LazyNode& right
) {
    return LazyNode{
        left.sum + right.sum,
        0,
        left.length + right.length,
    };
};

inline int basic_push_calls_ = 0;
inline int range_push_calls_ = 0;
inline int full_push_calls_ = 0;

void propagate_(LazyNode& parent, LazyNode& left, LazyNode& right) {
    if (parent.lazy == 0) return;
    apply_add_(left, parent.lazy);
    apply_add_(right, parent.lazy);
    parent.lazy = 0;
}

inline constexpr auto basic_push_ = [](
    LazyNode& parent,
    LazyNode& left,
    LazyNode& right
) {
    ++basic_push_calls_;
    propagate_(parent, left, right);
};

inline constexpr auto range_push_ = [](
    LazyNode& parent,
    LazyNode& left,
    LazyNode& right,
    std::size_t range_left,
    std::size_t range_right
) {
    ++range_push_calls_;
    CHECK_EQ(parent.length, range_right - range_left + 1);
    propagate_(parent, left, right);
};

inline constexpr auto full_push_ = [](
    LazyNode& parent,
    LazyNode& left,
    LazyNode& right,
    std::size_t node,
    std::size_t range_left,
    std::size_t range_right
) {
    ++full_push_calls_;
    CHECK(node >= 1);
    CHECK_EQ(parent.length, range_right - range_left + 1);
    propagate_(parent, left, right);
};

template<auto Push>
auto make_lazy_tree_(const std::vector<long long>& values) {
    CBCommon::SegTree<LazyNode, lazy_merge_, Push> tree(values.size());
    tree.Build([&](
        LazyNode& node,
        std::size_t tree_node,
        std::size_t left,
        std::size_t right
    ) {
        CHECK(tree_node >= 1);
        CHECK_EQ(left, right);
        node.sum = values[left];
        node.length = 1;
    });
    return tree;
}

template<auto Push>
long long query_sum_(
    CBCommon::SegTree<LazyNode, lazy_merge_, Push>& tree,
    std::size_t left,
    std::size_t right
) {
    return tree.template Query<long long>(
        left,
        right,
        std::plus<long long>{},
        [](const LazyNode& node) { return node.sum; }
    );
}

void test_build_update_and_projection_dispatch_() {
    const std::vector<int> values{3, 1, 4, 1, 5, 9};

    CBCommon::SegTree<int, int_sum_merge_> full_tree(values.size());
    int full_build_calls = 0;
    full_tree.Build([&](
        int& value,
        std::size_t node,
        std::size_t left,
        std::size_t right
    ) {
        CHECK(node >= 1);
        CHECK_EQ(left, right);
        value = values[left];
        ++full_build_calls;
    });
    CHECK_EQ(full_build_calls, static_cast<int>(values.size()));

    CBCommon::SegTree<int, int_sum_merge_> range_tree(values.size());
    int range_build_calls = 0;
    range_tree.Build([&](
        int& value,
        std::size_t left,
        std::size_t right
    ) {
        CHECK_EQ(left, right);
        value = values[left];
        ++range_build_calls;
    });
    CHECK_EQ(range_build_calls, static_cast<int>(values.size()));

    CBCommon::SegTree<int, int_sum_merge_> value_tree(values.size());
    int value_build_calls = 0;
    value_tree.Build([&](int& value) {
        value = 2;
        ++value_build_calls;
    });
    CHECK_EQ(value_build_calls, static_cast<int>(values.size()));
    CHECK_EQ(value_tree.Query(0, values.size() - 1), 12);

    full_tree.Update(2, 2, [&](
        int& value,
        std::size_t node,
        std::size_t left,
        std::size_t right
    ) {
        CHECK(node >= 1);
        CHECK_EQ(left, 2U);
        CHECK_EQ(right, 2U);
        value += 10;
    });
    full_tree.Update(1, 1, [&](
        int& value,
        std::size_t left,
        std::size_t right
    ) {
        CHECK_EQ(left, 1U);
        CHECK_EQ(right, 1U);
        value += 20;
    });
    full_tree.Update(0, 0, [](int& value) { value += 30; });

    CHECK_EQ(full_tree.Query(0, 5), 83);
    CHECK_EQ(
        full_tree.Query<int>(1, 3, std::plus<int>{}),
        36
    );

    bool full_projection_called = false;
    const auto full_projection = full_tree.Query<long long>(
        0,
        5,
        std::plus<long long>{},
        [&](
            const int& value,
            std::size_t node,
            std::size_t left,
            std::size_t right
        ) {
            full_projection_called = true;
            CHECK_EQ(node, 1U);
            CHECK_EQ(left, 0U);
            CHECK_EQ(right, 5U);
            return static_cast<long long>(value);
        }
    );
    CHECK(full_projection_called);
    CHECK_EQ(full_projection, 83LL);

    bool range_projection_called = false;
    const auto range_projection = full_tree.Query<long long>(
        0,
        5,
        std::plus<long long>{},
        [&](const int& value, std::size_t left, std::size_t right) {
            range_projection_called = true;
            CHECK_EQ(left, 0U);
            CHECK_EQ(right, 5U);
            return static_cast<long long>(value);
        }
    );
    CHECK(range_projection_called);
    CHECK_EQ(range_projection, 83LL);

    const auto value_projection = full_tree.Query<long long>(
        2,
        4,
        std::plus<long long>{},
        [](const int& value) { return 2LL * value; }
    );
    CHECK_EQ(value_projection, 40LL);

    CHECK_EQ(range_tree.Query(0, values.size() - 1), 23);
}

template<auto Push>
void trigger_push_signature_() {
    auto tree = make_lazy_tree_<Push>({1, 2, 3, 4});
    tree.Update(0, 3, [](LazyNode& node) { apply_add_(node, 5); });
    CHECK_EQ(query_sum_(tree, 0, 0), 6LL);
    CHECK_EQ(query_sum_(tree, 1, 3), 24LL);
}

void test_push_dispatch_() {
    basic_push_calls_ = 0;
    trigger_push_signature_<basic_push_>();
    CHECK(basic_push_calls_ > 0);

    range_push_calls_ = 0;
    trigger_push_signature_<range_push_>();
    CHECK(range_push_calls_ > 0);

    full_push_calls_ = 0;
    trigger_push_signature_<full_push_>();
    CHECK(full_push_calls_ > 0);
}

void test_randomized_lazy_ranges_() {
    constexpr std::size_t size = 80;
    std::vector<long long> values(size);
    for (std::size_t i = 0; i < size; ++i) {
        values[i] = static_cast<long long>(i) - 20;
    }

    auto tree = make_lazy_tree_<full_push_>(values);
    std::mt19937_64 random(0x5E67'0001ULL);

    for (int operation = 0; operation < 8'000; ++operation) {
        auto left = static_cast<std::size_t>(random() % size);
        auto right = static_cast<std::size_t>(random() % size);
        if (left > right) std::swap(left, right);

        if (random() % 3 != 0) {
            const auto delta = static_cast<long long>(random() % 401) - 200;
            tree.Update(left, right, [&](
                LazyNode& node,
                std::size_t range_left,
                std::size_t range_right
            ) {
                CHECK_EQ(node.length, range_right - range_left + 1);
                apply_add_(node, delta);
            });
            for (std::size_t index = left; index <= right; ++index) {
                values[index] += delta;
            }
        } else {
            long long expected = 0;
            for (std::size_t index = left; index <= right; ++index) {
                expected += values[index];
            }

            CHECK_EQ(query_sum_(tree, left, right), expected);

            const auto aggregate = tree.Query(left, right);
            CHECK_EQ(aggregate.sum, expected);
            CHECK_EQ(aggregate.length, right - left + 1);

            const auto identity_projection = tree.Query<LazyNode>(
                left,
                right,
                lazy_merge_
            );
            CHECK_EQ(identity_projection.sum, expected);
        }
    }
}

void test_release_errors_() {
#ifndef LOCAL
    CHECK_THROWS_AS(
        (CBCommon::SegTree<int, int_sum_merge_>{0}),
        std::invalid_argument
    );
    CHECK_THROWS_AS(
        (CBCommon::SegTree<int, int_sum_merge_>{
            std::numeric_limits<std::size_t>::max() / 4 + 1
        }),
        std::length_error
    );

    CBCommon::SegTree<int, int_sum_merge_> tree(5);
    tree.Build([](int& value) { value = 1; });

    CHECK_THROWS_AS(tree.Update(3, 2, [](int&) {}), std::out_of_range);
    CHECK_THROWS_AS(tree.Update(0, 5, [](int&) {}), std::out_of_range);
    CHECK_THROWS_AS(tree.Query(4, 3), std::out_of_range);
    CHECK_THROWS_AS(tree.Query(0, 5), std::out_of_range);
    CHECK_THROWS_AS(
        tree.Query<int>(0, 5, std::plus<int>{}),
        std::out_of_range
    );
    CHECK_THROWS_AS(
        tree.Query<int>(0, 5, std::plus<int>{}, [](const int& x) {
            return x;
        }),
        std::out_of_range
    );
#endif
}

} // namespace

int main() {
    return test::run("SegTree", [] {
    test_build_update_and_projection_dispatch_();
        test_push_dispatch_();
        test_randomized_lazy_ranges_();
        test_release_errors_();
    });
}
