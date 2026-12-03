#include "unibench.hpp"

#include <string>
#include <iostream>

static constexpr int g_iterations { 100000 };

static void string_concat_inefficient() {
    std::string buffer {};

    for (int i {}; i < g_iterations; ++i) {
        const std::string buffer_copy { buffer };
        std::string addition { "Q" };
        buffer = buffer_copy + addition;
    }
}

static void string_concat_efficient() {
    std::string buffer {};
    buffer.reserve(g_iterations);

    for (int i {}; i < g_iterations; ++i) {
        buffer.push_back('Q');
    }
}

int main() {
    unibench::Runner benchmarks {};

    benchmarks
        .add(unibench::Benchmark { "string_concat_inefficient", string_concat_inefficient, 2 })
        .add(unibench::Benchmark { "string_concat_efficient", string_concat_efficient, 2 })
        .run();

    return 0;
}
