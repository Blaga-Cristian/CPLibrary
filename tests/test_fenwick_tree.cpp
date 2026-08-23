#include "test_harness.h"

#include "../FenwickTree.h"

#include <array>
#include <cstddef>
#include <functional>
#include <limits>
#include <random>
#include <stdexcept>
#include <vector>

namespace {

using CBCommon::FenwickTree;

struct Statistics {
    long long sum = 0;
    int count = 0;
};

void test_zero_dimensional_leaf_() {
    FenwickTree<0, int> leaf;
    const auto combine = std::plus<int>{};

    CHECK_EQ(leaf.Query<int>(combine), 0);

    leaf.Update([](int& value) { value += 7; });
    CHECK_EQ(leaf.Query<int>(combine), 7);

    CHECK_EQ(
        leaf.Query<long long>(
            std::plus<long long>{},
            [](const int& value) { return 3LL * value; }
        ),
        21LL
    );
}

void test_one_dimensional_prefixes_() {
    constexpr std::size_t size = 64;
    FenwickTree<1, long long> tree(size);
    std::vector<long long> values(size);

    std::mt19937_64 random(0xF312'0001ULL);
    for (int operation = 0; operation < 2'000; ++operation) {
        const auto point = static_cast<std::size_t>(random() % size);
        const auto delta = static_cast<long long>(random() % 2'001) - 1'000;

        values[point] += delta;
        tree.Update([&](long long& value) { value += delta; }, point);

        const auto end = static_cast<std::size_t>(random() % size);
        long long expected = 0;
        for (std::size_t index = 0; index <= end; ++index) {
            expected += values[index];
        }

        CHECK_EQ(
            tree.Query<long long>(std::plus<long long>{}, end),
            expected
        );
    }
}

void test_projection_overload_() {
    FenwickTree<1, Statistics> tree(5);

    tree.Update([](Statistics& value) {
        value.sum += 10;
        ++value.count;
    }, 1);
    tree.Update([](Statistics& value) {
        value.sum += 7;
        ++value.count;
    }, 3);
    tree.Update([](Statistics& value) {
        value.sum += 4;
        ++value.count;
    }, 3);

    const auto project_sum = [](const Statistics& value) {
        return value.sum;
    };
    const auto project_count = [](const Statistics& value) {
        return value.count;
    };

    CHECK_EQ(
        tree.Query<long long>(std::plus<long long>{}, project_sum, 4),
        21LL
    );
    CHECK_EQ(
        tree.Query<int>(std::plus<int>{}, project_count, 2),
        1
    );
    CHECK_EQ(
        tree.Query<int>(std::plus<int>{}, project_count, 4),
        3
    );
}

void test_two_dimensional_prefixes_() {
    constexpr std::size_t rows = 11;
    constexpr std::size_t columns = 13;
    FenwickTree<2, long long> tree(rows, columns);
    std::array<std::array<long long, columns>, rows> values{};

    std::mt19937_64 random(0xF312'0002ULL);
    for (int operation = 0; operation < 1'500; ++operation) {
        const auto row = static_cast<std::size_t>(random() % rows);
        const auto column = static_cast<std::size_t>(random() % columns);
        const auto delta = static_cast<long long>(random() % 101) - 50;

        values[row][column] += delta;
        tree.Update(
            [&](long long& value) { value += delta; },
            row,
            column
        );

        const auto query_row = static_cast<std::size_t>(random() % rows);
        const auto query_column = static_cast<std::size_t>(random() % columns);
        long long expected = 0;
        for (std::size_t i = 0; i <= query_row; ++i) {
            for (std::size_t j = 0; j <= query_column; ++j) {
                expected += values[i][j];
            }
        }

        CHECK_EQ(
            tree.Query<long long>(
                std::plus<long long>{},
                query_row,
                query_column
            ),
            expected
        );
    }
}

void test_three_dimensional_prefixes_() {
    constexpr std::size_t x_size = 5;
    constexpr std::size_t y_size = 4;
    constexpr std::size_t z_size = 6;
    FenwickTree<3, long long> tree(x_size, y_size, z_size);

    long long values[x_size][y_size][z_size]{};
    std::mt19937_64 random(0xF312'0003ULL);

    for (int operation = 0; operation < 500; ++operation) {
        const auto x = static_cast<std::size_t>(random() % x_size);
        const auto y = static_cast<std::size_t>(random() % y_size);
        const auto z = static_cast<std::size_t>(random() % z_size);
        const auto delta = static_cast<long long>(random() % 51) - 25;

        values[x][y][z] += delta;
        tree.Update(
            [&](long long& value) { value += delta; },
            x,
            y,
            z
        );

        const auto query_x = static_cast<std::size_t>(random() % x_size);
        const auto query_y = static_cast<std::size_t>(random() % y_size);
        const auto query_z = static_cast<std::size_t>(random() % z_size);
        long long expected = 0;
        for (std::size_t i = 0; i <= query_x; ++i) {
            for (std::size_t j = 0; j <= query_y; ++j) {
                for (std::size_t k = 0; k <= query_z; ++k) {
                    expected += values[i][j][k];
                }
            }
        }

        CHECK_EQ(
            tree.Query<long long>(
                std::plus<long long>{},
                query_x,
                query_y,
                query_z
            ),
            expected
        );
    }
}

void test_release_errors_() {
#ifndef LOCAL
    CHECK_THROWS_AS((FenwickTree<1, int>{0}), std::invalid_argument);
    CHECK_THROWS_AS(
        (FenwickTree<1, int>{std::numeric_limits<std::size_t>::max()}),
        std::length_error
    );

    FenwickTree<2, int> tree(3, 4);
    CHECK_THROWS_AS(
        tree.Update([](int& value) { ++value; }, 3, 0),
        std::out_of_range
    );
    CHECK_THROWS_AS(
        tree.Update([](int& value) { ++value; }, 0, 4),
        std::out_of_range
    );
    CHECK_THROWS_AS(
        tree.Query<int>(std::plus<int>{}, 3, 0),
        std::out_of_range
    );
    CHECK_THROWS_AS(
        tree.Query<int>(std::plus<int>{}, 0, 4),
        std::out_of_range
    );
#endif
}

} // namespace

int main() {
    return test::run("FenwickTree", [] {
        test_zero_dimensional_leaf_();
        test_one_dimensional_prefixes_();
        test_projection_overload_();
        test_two_dimensional_prefixes_();
        test_three_dimensional_prefixes_();
        test_release_errors_();
    });
}
