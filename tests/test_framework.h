#pragma once

#include <iostream>
#include <stdexcept>
#include <string>

int graph_tests_passed = 0;
int graph_tests_failed = 0;

#define TEST_CASE(name) void test_##name()

#define RUN_TEST(name) \
    try { \
        std::cout << "[RUN] " << #name << "... "; \
        test_##name(); \
        std::cout << "\033[32mPASSED\033[0m\n"; \
        graph_tests_passed++; \
    } catch (const std::exception& e) { \
        std::cout << "\033[31mFAILED\033[0m\n"; \
        std::cerr << "  Error: " << e.what() << "\n"; \
        graph_tests_failed++; \
    }

#define ASSERT_TRUE(expr) \
    if (!(expr)) throw std::runtime_error(std::string("ASSERT_TRUE failed: ") + #expr)

#define ASSERT_FALSE(expr) \
    if ((expr)) throw std::runtime_error(std::string("ASSERT_FALSE failed: ") + #expr)

#define ASSERT_EQ(a, b) \
    if (!((a) == (b))) throw std::runtime_error(std::string("ASSERT_EQ failed: ") + #a + " != " + #b)

void print_test_results() {
    std::cout << "\n========================================\n";
    std::cout << "Results: \033[32m" << graph_tests_passed
              << " passed\033[0m, \033[31m" << graph_tests_failed << " failed\033[0m\n";
    std::cout << "========================================\n";
}
