#pragma once

#include <cmath>
#include <cstddef>
#include <exception>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

namespace test {

inline std::size_t checks_ = 0;

[[noreturn]] inline void fail(
    const std::string& message,
    const char* file,
    int line
) {
    std::ostringstream out;
    out << file << ':' << line << ": " << message;
    throw std::runtime_error(out.str());
}

inline void check(
    bool condition,
    const char* expression,
    const char* file,
    int line
) {
    ++checks_;
    if (!condition) {
        fail(std::string("check failed: ") + expression, file, line);
    }
}

template<class L, class R>
void check_equal(
    const L& left,
    const R& right,
    const char* left_expression,
    const char* right_expression,
    const char* file,
    int line
) {
    ++checks_;
    if (!(left == right)) {
        fail(
            std::string("expected ") + left_expression + " == " +
                right_expression,
            file,
            line
        );
    }
}

template<class L, class R, class E>
void check_near(
    const L& left,
    const R& right,
    const E& epsilon,
    const char* left_expression,
    const char* right_expression,
    const char* file,
    int line
) {
    ++checks_;
    if (std::abs(left - right) > epsilon) {
        fail(
            std::string("expected ") + left_expression + " ~= " +
                right_expression,
            file,
            line
        );
    }
}

template<class Exception, class F>
void check_throws(
    F&& function,
    const char* expression,
    const char* exception_name,
    const char* file,
    int line
) {
    ++checks_;
    try {
        std::forward<F>(function)();
    } catch (const Exception&) {
        return;
    } catch (...) {
        fail(
            std::string(expression) + " threw a different exception than " +
                exception_name,
            file,
            line
        );
    }

    fail(
        std::string(expression) + " did not throw " + exception_name,
        file,
        line
    );
}

template<class F>
int run(const char* suite_name, F&& function) {
    checks_ = 0;
    try {
        std::forward<F>(function)();
        std::cout << "[PASS] " << suite_name << " (" << checks_
                  << " checks)\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "[FAIL] " << suite_name << ": " << error.what()
                  << '\n';
        return 1;
    } catch (...) {
        std::cerr << "[FAIL] " << suite_name
                  << ": non-standard exception\n";
        return 1;
    }
}

} // namespace test

#define CHECK(expression)                                                     \
    ::test::check(                                                            \
        static_cast<bool>(expression),                                        \
        #expression,                                                          \
        __FILE__,                                                             \
        __LINE__                                                              \
    )

#define CHECK_EQ(left, right)                                                 \
    ::test::check_equal(                                                      \
        (left),                                                               \
        (right),                                                              \
        #left,                                                                \
        #right,                                                               \
        __FILE__,                                                             \
        __LINE__                                                              \
    )

#define CHECK_NEAR(left, right, epsilon)                                      \
    ::test::check_near(                                                       \
        (left),                                                               \
        (right),                                                              \
        (epsilon),                                                            \
        #left,                                                                \
        #right,                                                               \
        __FILE__,                                                             \
        __LINE__                                                              \
    )

#define CHECK_THROWS_AS(expression, exception_type)                           \
    ::test::check_throws<exception_type>(                                     \
        [&] { static_cast<void>(expression); },                               \
        #expression,                                                          \
        #exception_type,                                                      \
        __FILE__,                                                             \
        __LINE__                                                              \
    )
