# UniBench

## Description

UniBench is a simple header-only library that is designed to make benchmarking C++ code simple by including everything you need in a single header file. Just `#include` it into your project of choice, and you are good to go!

UniBench is compatible with C++11 and above.

## Use

1. Create a `unibench::Runner`.
2. Provide the `Runner` with `Benchmark` objects that, themselves, can be organized into `Group`s.
3. Run the `Runner`.
4. Output the results.
