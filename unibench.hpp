// Project:     UniBench
// Author:      Masked Avus
// Version:     1.0.0
// License:     MIT (see LICENSE.md)

#pragma once

#include <string>
#include <vector>
#include <map>
#include <chrono>
#include <stdexcept>
#include <utility>
#include <iostream>

namespace unibench {

using Benchmark_Function = void(*)();
using Duration = long long;
using Counter_Type = unsigned long long;

class Timer final {
public:
    using Clock = std::chrono::high_resolution_clock;
    using Time_Point = std::chrono::time_point<Clock>;

    enum class Measurement {
        Seconds,
        Milliseconds,
        Microseconds,
        Nanoseconds
    };

    Timer() : m_start_point { Clock::now() } { }
    Timer(Measurement measurement) : m_start_point { Clock::now() }, m_measurement { measurement} { }

    ~Timer() { stop(); }

    Time_Point get_start_point() const { return m_start_point; }
    Time_Point get_end_point() const { return (m_is_running) ? Clock::now() : m_end_point; }
    void set_measurement(Measurement measurement) { m_measurement = measurement; }

    Duration get_elapsed_time() const {
        switch (m_measurement) {
        case Measurement::Seconds:          return calculate_duration<std::chrono::seconds>();
        case Measurement::Milliseconds:     return calculate_duration<std::chrono::milliseconds>();
        case Measurement::Microseconds:     return calculate_duration<std::chrono::microseconds>();
        case Measurement::Nanoseconds:      return calculate_duration<std::chrono::nanoseconds>();
        default:    throw std::runtime_error { "Unknown time measurement used!" };
        }
    }

    bool is_running() const { return m_is_running; }
    bool is_finished() const { return m_is_running == false; }

    void stop() {
        if (m_is_running) {
            m_end_point = Clock::now();
            m_is_running = false;
        }
    }

    void reset() {
        m_start_point = Clock::now();
        m_end_point = m_start_point;
        m_is_running = true;
    }

private:
    Time_Point m_start_point {};
    Time_Point m_end_point {};
    bool m_is_running { true };
    Measurement m_measurement { Measurement::Microseconds };

    // This exists so we have just one function for converting Time_Points to duration values.
    // Only use this with the std::chrono time measurement types.
    template<typename Measurement>
    Duration to_duration(const Time_Point& time_point) const {
        return std::chrono::time_point_cast<Measurement>(time_point)
            .time_since_epoch()
            .count();
    }

    template<typename Measurement>
    Duration calculate_duration() const {
        if (m_is_running) {
            constexpr Duration error { -1 };
            return error;
        }

        const Duration end { to_duration<Measurement>(get_end_point()) };
        const Duration start { to_duration<Measurement>(get_start_point()) };

        return end - start;
    }
};

class Timed_Function final {
public:
    Timed_Function(Benchmark_Function function) : m_function { function } { }

    Duration operator ()(Timer::Measurement measurement) {
        Timer timer { measurement };
        m_timer.reset();

        m_function();

        m_timer.stop();
        return m_timer.get_elapsed_time();
    }

private:
    Timer m_timer {};
    Benchmark_Function m_function {};
};

class Benchmark final {
public:
    enum class Status {
        Pending,
        Done,
        Error
    };

    Benchmark(const std::string& subject, Benchmark_Function function) :
        Benchmark { subject, function, get_default_attempts(), get_default_measurement() } { }

    Benchmark(const std::string& subject, Benchmark_Function function, Counter_Type attempts) :
        Benchmark { subject, function, attempts, get_default_measurement() } { }

    Benchmark(
        const std::string& subject,
        Benchmark_Function function,
        Timer::Measurement measurement
        ) :
        Benchmark { subject, function, get_default_attempts(), measurement } { }

    Benchmark(
        const std::string& subject,
        Benchmark_Function function,
        Counter_Type attempts,
        Timer::Measurement measurement
        ) :
        m_function { function },
        m_subject { subject },
        m_max_attempts { attempts },
        m_measurement { measurement } { }
    
    const std::string& get_subject_name() const { return m_subject; }
    Duration get_attempts_run() const { return m_current_attempts; }
    Duration get_target_attempts() const { return m_max_attempts; }
    Duration get_max_elapsed_time() const { return m_max_elapsed_time; }
    Duration get_min_elapsed_time() const { return m_min_elapsed_time; }
    Duration get_average_elapsed_time() const { return m_average_elapsed_time; }
    Status get_status() const { return m_status; }
    Timer::Measurement get_measurement() const { return m_measurement; }
    
    Status operator ()() {
        reset();

        try {
            for (Counter_Type i { m_current_attempts }; i < m_max_attempts; ++i) {
                const Duration elapsed_time { m_function(m_measurement) };
                
                if (elapsed_time > m_max_elapsed_time) {
                    m_max_elapsed_time = elapsed_time;
                }
                // Not an if else so we take the first iteration into account.
                if ((elapsed_time < m_min_elapsed_time) || (m_min_elapsed_time == 0)) {
                    m_min_elapsed_time = elapsed_time;
                }

                m_combined_elapsed_time += elapsed_time;
                
                ++m_current_attempts;
            }
        }
        catch (...) {
            m_status = Status::Error;
            return m_status;
        }

        if (m_max_attempts == 0) {
            throw std::runtime_error {
                "Attempted to divide by the number of max attempts, but the number of max attempts is 0."
            };
        }

        m_average_elapsed_time = m_combined_elapsed_time / m_max_attempts;
        m_status = Status::Done;

        return m_status;
    }
    
private:
    Timed_Function m_function;
    std::string m_subject {};
    Counter_Type m_max_attempts {};
    Counter_Type m_current_attempts {};
    Duration m_max_elapsed_time {};
    Duration m_min_elapsed_time {};
    Duration m_average_elapsed_time {};
    Duration m_combined_elapsed_time {};
    Timer::Measurement m_measurement {};
    Status m_status { Status::Pending };
    
    void reset() {
        m_current_attempts = 0;
        m_max_elapsed_time = 0;
        m_min_elapsed_time = 0;
        m_average_elapsed_time = 0;
        m_combined_elapsed_time = 0;
        m_status = Status::Pending;
    }

    inline static constexpr Counter_Type get_default_attempts() { return 10000; }
    inline static constexpr Timer::Measurement get_default_measurement() {
        return Timer::Measurement::Microseconds;
    }
};

class Group final {
public:
    using Iterator = std::vector<Benchmark>::iterator;
    using Const_Iterator = std::vector<Benchmark>::const_iterator;

    Group(const std::string& name) : m_name { name } { }
    
    const std::string& get_name() const { return m_name; }
    
    Group& add(Benchmark&& benchmark) {
        m_benchmarks.emplace_back(std::move(benchmark));

        return *this;
    }

    void run() {
        for (Benchmark& benchmark : m_benchmarks) {
            if (benchmark() != Benchmark::Status::Done) {
                return;
            }
        }
    }

    Iterator begin() { return m_benchmarks.begin(); }
    Iterator end() { return m_benchmarks.end(); }

    Const_Iterator begin() const { return m_benchmarks.begin(); }
    Const_Iterator end() const { return m_benchmarks.end(); }

    Const_Iterator cbegin() const { return m_benchmarks.cbegin(); }
    Const_Iterator cend() const { return m_benchmarks.cend(); }

private:
    std::string m_name {};
    std::vector<Benchmark> m_benchmarks {};
};

class Output final {
public:
    Output() = default;
    Output(std::ostream* output_stream) : m_output_stream { output_stream } { }

    void set_output_stream(std::ostream* output_stream) { m_output_stream = output_stream; }

    void print(const Group& benchmark_group) {
        print_separators();

        if (!benchmark_group.get_name().empty()) {
            (*m_output_stream) << benchmark_group.get_name() << '\n';
        }

        for (auto& benchmark : benchmark_group) {
            print(benchmark);
        }
    }

    void print_separators() {
        constexpr std::size_t count { 50 };
        constexpr char separator { '-' };

        for (std::size_t i {}; i < count; ++i) {
            (*m_output_stream) << separator;
        }

        (*m_output_stream) << '\n';
    }

private:
    std::ostream* m_output_stream { &std::cout };

    static const char* get_measurement_name(Timer::Measurement measurement) {
        switch (measurement) {
        case Timer::Measurement::Seconds:       return "seconds";
        case Timer::Measurement::Milliseconds:  return "milliseconds";
        case Timer::Measurement::Microseconds:  return "microseconds";
        case Timer::Measurement::Nanoseconds:   return "nanoseconds";
        default:    throw std::runtime_error { "Unknown time measurement!" };
        }
    }

    void print(const Benchmark& benchmark) {
        const Benchmark::Status status { benchmark.get_status() };
        const char* measurement { get_measurement_name(benchmark.get_measurement()) };

        if (status == Benchmark::Status::Pending) {
            (*m_output_stream)
                << "| " << benchmark.get_subject_name() << '\n'
                << "|   Error:       Benchmark not run\n";
        }
        else if (status == Benchmark::Status::Error) {
            (*m_output_stream)
                << "| " << benchmark.get_subject_name() << '\n'
                << "|   Error:       Exception thrown (benchmark cancelled)\n"
                << "|   Iterations:  " << benchmark.get_attempts_run() << " / " << benchmark.get_target_attempts() << '\n';
        }
        else {
            (*m_output_stream)
                << "| " << benchmark.get_subject_name() << '\n'
                << "|   Iterations:  " << benchmark.get_attempts_run() << ' ' << measurement << '\n'
                << "|   Average:     " << benchmark.get_average_elapsed_time() << ' ' << measurement << '\n'
                << "|   Minimum:     " << benchmark.get_min_elapsed_time() << ' ' << measurement << '\n'
                << "|   Maximum:     " << benchmark.get_max_elapsed_time() << ' ' << measurement << '\n';
        }
    }
};

class Runner final {
public:
    Runner() = default;
    Runner(std::ostream* output_stream) : m_output { output_stream } { }

    Runner& set_output(std::ostream* output_stream) {
        m_output.set_output_stream(output_stream);
        return *this;
    }

    Runner& add(Benchmark&& benchmark) {
        m_ungrouped_group.add(std::move(benchmark));
        return *this;
    }

    Runner& add(Group&& group) {
        if (group.get_name().empty()) {
            for (Benchmark& benchmark : group) {
                add(std::move(benchmark));
            }
        }
        else {
            m_benchmark_groups.emplace(group.get_name(), std::move(group));
        }

        return *this;
    }

    void run() {
        m_ungrouped_group.run();
        m_output.print(m_ungrouped_group);

        for (auto& pairs : m_benchmark_groups) {
            Group& benchmark_group { pairs.second };

            benchmark_group.run();

            m_output.print(benchmark_group);
        }

        m_output.print_separators();
    }

private:
    std::map<std::string, Group> m_benchmark_groups {};
    Group m_ungrouped_group { "" };
    Output m_output {};
};

}
