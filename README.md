# UniBench

## Description

UniBench is a simple, header-only library that is designed to make benchmarking C++ code simple by including everything you need in a single header file. Just `#include "unibench.hpp"` it into your project of choice, and you are good to go!

UniBench is compatible with C++11 and above.

## Use
### Overview

For quick reference, here is the basic flow of how to use UniBench:
1. Instantiate a `unibench::Runner`.
2. Provide the `Runner` with `Benchmark` objects that be organized into `Group`s.
3. Start the `Runner` with the `run` method.

### Standalone Benchmarks

Benchmarks can be provided one-by-one to the `Runner`. When instantiating a `Benchmark`, you must provide it with a name and a `Benchmark_Function` (itself an alias for a free-floating `void(*)()` function) at minimum. You can also provide additional arguments to adjust the following:
- The number of iterations an individual benchmark is going to be run. By default, benchmarks are run 10,000 times each.
- What time measurement is used for measuring and outputting to the user. By default, benchmarks are measured using microseconds but can be made to use seconds, milliseconds, or nanoseconds instead.

An instantiated `Benchmark` is passed to the `Runner` via the `add` method, which sees the latter take ownership of the former's contents.

```cpp
#include "unibench.hpp"

static constexpr int g_concat_iterations { 100000 };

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

int main() {
    unibench::Runner runner {};

    constexpr Timer::Measurement nanoseconds { Timer::Measurement::Nanoseconds };

    runner
        .add({ "string_concat_inefficient", string_concat_inefficient, 10, nanoseconds })
        .add({ "string_concat_efficient", string_concat_efficient, 10, nanoseconds });

    return 0;
}
```

### Benchmark Groups

UniBench allows you to divide up benchmarks into groups using the `unibench::Group` type. Simply instantiate a `Group` and use its own `add` method to take ownership of the contents of each `Benchmark` you provide it. Provide the `Group` to the `Runner` using an overload of `add` to have the latter take ownership of the former for running all your benchmark groups in one session. Dividing up your benchmarks into separate groups can be useful for larger projects, with different groups for different parts of your project and different benchmark files representing each group.
  
```cpp
// string_benchmarks.cpp
#include <string>

#include "unibench.hpp"

static constexpr int g_concat_iterations { 100000 };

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

unibench::Group get_string_benchmarks() {
    return unibench::Group { "String Functions" }
        .add({ "string_concat_inefficient", string_concat_inefficient, 10 })
        .add({ "string_concat_efficient", string_concat_efficient, 10 });
}
```

```cpp
// main.cpp
#include "unibench.hpp"

unibench::Group get_string_benchmarks();

int main() {
    unibench::Runner runner {};

    runner.add(get_string_benchmarks());
    runner.run();

    return 0;
}
```

### Alternative Output

By default, a `Runner` outputs to the console, but if you want to output to a different destination instead (like a file), you can pass a pointer to a `std::ostream` object into the `Runner`'s constructor or its `set_output` method. *`Runner` does not take ownership of the `ostream`.*

```cpp
std::ostream file { "output.txt" };

unibench::Runner tests { &file };
```

```cpp
unibench::Runner tests {};

std::ostream file { "output.txt" };

tests.set_output(&file);
```

## Building the Unit Tests

To create and run this project's unit tests, you will need to have [Premake](https://premake.github.io/) installed. If you do, use it to run the `premake5.lua` file with your toolset of choice and run the generated build files in the generated `build/` directory. Below is an example using Makefiles.

```
premake5 gmake
cd build
make config=release
```
