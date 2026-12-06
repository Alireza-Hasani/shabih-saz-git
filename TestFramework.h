#pragma once

// A tiny self-contained test framework (no external dependency).
//
//   TEST(Suite, Name) { ASSERT_EQ(expected, actual); }
//
// Macros: ASSERT_TRUE, ASSERT_FALSE, ASSERT_EQ, ASSERT_THROWS(ExceptionType, statement),
//         ASSERT_NO_THROW(statement)
// Tip: a comma inside a macro argument must be inside parentheses,
// e.g. ASSERT_EQ(Names({"a", "b"}), fs.ls()).

#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace testing {

struct AssertionFailure {
    std::string message;
};

struct TestCase {
    std::string name;
    std::function<void()> body;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

struct Registrar {
    Registrar(const std::string& name, std::function<void()> body) {
        registry().push_back({name, std::move(body)});
    }
};

[[noreturn]] inline void fail(const char* file, int line, const std::string& message) {
    std::ostringstream stream;
    stream << file << ":" << line << ": " << message;
    throw AssertionFailure{stream.str()};
}

template <typename T>
std::string show(const T& value) {
    std::ostringstream stream;
    stream << value;
    return stream.str();
}

inline std::string show(bool value) {
    return value ? "true" : "false";
}

template <typename T>
std::string show(const std::vector<T>& values) {
    std::string text = "[";
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i > 0) {
            text += ", ";
        }
        text += show(values[i]);
    }
    return text + "]";
}

}  // namespace testing

#define TEST_FAIL_(message)                                          \
    do {                                                             \
        std::ostringstream stream_;                                  \
        stream_ << message;                                          \
        ::testing::fail(__FILE__, __LINE__, stream_.str());          \
    } while (0)

#define TEST(suite, name)                                                                  \
    static void suite##_##name();                                                          \
    static ::testing::Registrar suite##_##name##_registrar(#suite "." #name, suite##_##name); \
    static void suite##_##name()

#define ASSERT_TRUE(condition)                                       \
    do {                                                             \
        if (!(condition)) {                                          \
            TEST_FAIL_("ASSERT_TRUE(" #condition ") failed");        \
        }                                                            \
    } while (0)

#define ASSERT_FALSE(condition)                                      \
    do {                                                             \
        if (condition) {                                             \
            TEST_FAIL_("ASSERT_FALSE(" #condition ") failed");       \
        }                                                            \
    } while (0)

#define ASSERT_EQ(expected, actual)                                                       \
    do {                                                                                  \
        auto&& expected_ = (expected);                                                    \
        auto&& actual_ = (actual);                                                        \
        if (!(expected_ == actual_)) {                                                    \
            TEST_FAIL_("expected " << ::testing::show(expected_) << " but got "           \
                                   << ::testing::show(actual_) << "   [" #expected        \
                                   " == " #actual "]");                                   \
        }                                                                                 \
    } while (0)

#define ASSERT_THROWS(ExceptionType, ...)                                                  \
    do {                                                                                   \
        bool thrown_ = false;                                                              \
        try {                                                                              \
            __VA_ARGS__;                                                                   \
        } catch (const ExceptionType&) {                                                   \
            thrown_ = true;                                                                \
        } catch (const std::exception& other_) {                                           \
            TEST_FAIL_("expected " #ExceptionType " but got a different exception: "       \
                       << other_.what());                                                  \
        }                                                                                  \
        if (!thrown_) {                                                                    \
            TEST_FAIL_("expected " #ExceptionType " but nothing was thrown");              \
        }                                                                                  \
    } while (0)

#define ASSERT_NO_THROW(...)                                                               \
    do {                                                                                   \
        try {                                                                              \
            __VA_ARGS__;                                                                   \
        } catch (const std::exception& error_) {                                           \
            TEST_FAIL_("unexpected exception: " << error_.what());                         \
        }                                                                                  \
    } while (0)
