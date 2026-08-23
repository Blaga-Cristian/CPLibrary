#include "test_harness.h"

#include "../__common.h"

#include <string>
#include <type_traits>

namespace {

void test_type_utilities_() {
    static_assert(!CBCommon::dependent_false<int>::value);
    static_assert(!CBCommon::dependent_false<int, double>::value);
    static_assert(
        std::is_same_v<
            decltype(CBCommon::identity_projection(7)),
            int
        >
    );

    constexpr int projected = CBCommon::identity_projection(42);
    static_assert(projected == 42);

    CHECK_EQ(CBCommon::identity_projection(std::string("library")), "library");

    int value = 11;
    static_assert(noexcept(CBCommon::no_op(value, 3, "ignored")));
    CBCommon::no_op(value, 3, "ignored");
    CHECK_EQ(value, 11);
}

} // namespace

int main() {
    return test::run("common utilities", [] {
        test_type_utilities_();
    });
}
