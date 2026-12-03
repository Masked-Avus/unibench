#include "unibench.hpp"

#include <string>
#include <vector>
#include <list>
#include <exception>
#include <iostream>
#include <fstream>

static constexpr int g_concat_iterations { 100000 };
static constexpr int g_sum_iterations { 100000 };
static constexpr int g_collection_iterations { 100000000 };

static void string_concat_inefficient() {
    std::string buffer {};

    for (int i {}; i < g_concat_iterations; ++i) {
        const std::string buffer_copy { buffer };
        std::string addition { "Q" };
        buffer = buffer_copy + addition;
    }
}

static void string_concat_efficient() {
    std::string buffer {};
    buffer.reserve(g_concat_iterations);

    for (int i {}; i < g_concat_iterations; ++i) {
        buffer.push_back('Q');
    }
}

static void bad_function() {
    throw std::exception {};
}

static void sum_inefficient() {
    std::vector<int> values {};

    for (int i {}; i < g_sum_iterations; ++i) {
        values.push_back(i);
    }

    int sum {};

    while (values.size()) {
        sum += values.back();
        values.pop_back();
    }

    // This is just to make the compiler be quiet about unused variables.
    for (int i {}; i < sum; ++i) { }
}

static void sum_efficient() {
    int sum {};

    for (int i {}; i < g_sum_iterations; ++i) {
        sum += i;
    }

    // This is just to make the compiler be quiet about unused variables.
    for (int i {}; i < sum; ++i) { }
}

static void build_collection_inefficient() {
    std::list<int> integers {};

    for (int i {}; i < g_collection_iterations; ++i) {
        integers.push_back(i);
    }

    // This is just to make the compiler be quiet about unused variables.
    for (std::size_t i {}; i < integers.size(); ++i) { }
}

static void build_collection_efficient() {
    std::vector<int> integers(g_collection_iterations);

    for (int i {}; i < g_collection_iterations; ++i) {
        integers.push_back(i);
    }

    // This is just to make the compiler be quiet about unused variables.
    for (std::size_t i {}; i < integers.size(); ++i) { }
}

static unibench::Group get_test_group() {
    constexpr unibench::Timer::Measurement measurement { unibench::Timer::Measurement::Nanoseconds };

    return unibench::Group { "Test-Group" }
        .add({ "sum_inefficient", sum_inefficient, measurement })
        .add({ "sum_efficient", sum_efficient, measurement })
        .add({ "build_collection_inefficient", build_collection_inefficient, 2, measurement })
        .add({ "build_collection_efficient", build_collection_efficient, 2, measurement });
}

static void console_output() {
    unibench::Runner benchmarks { &std::cout };

    benchmarks
        .add(unibench::Benchmark { "string_concat_inefficient", string_concat_inefficient, 2 })
        .add(unibench::Benchmark { "string_concat_efficient", string_concat_efficient, 2 })
        .add(unibench::Benchmark { "bad_function", bad_function })
        .add(get_test_group())
        .run();
}

static void file_output() {
    std::ofstream output_file { "benchmark.txt" };
    unibench::Runner benchmarks { &output_file };

    benchmarks
        .add(unibench::Benchmark { "string_concat_inefficient", string_concat_inefficient, 2 })
        .add(unibench::Benchmark { "string_concat_efficient", string_concat_efficient, 2 })
        .add(unibench::Benchmark { "bad_function", bad_function })
        .add(get_test_group())
        .run();
}

int main() {
    console_output();
    file_output();
    return 0;
}
