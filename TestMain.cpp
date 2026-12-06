#include <exception>
#include <iostream>

#include "TestFramework.h"

int main() {
    int passed = 0;
    int failed = 0;

    for (const auto& test : testing::registry()) {
        try {
            test.body();
            ++passed;
            std::cout << "[ PASS ] " << test.name << '\n';
        } catch (const testing::AssertionFailure& failure) {
            ++failed;
            std::cout << "[ FAIL ] " << test.name << "\n         " << failure.message << '\n';
        } catch (const std::exception& error) {
            ++failed;
            std::cout << "[ FAIL ] " << test.name << "\n         unexpected exception: "
                      << error.what() << '\n';
        }
    }

    std::cout << "\n" << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
