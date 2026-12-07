#include "bench.hpp"

#include "colors.hpp"
#include "process.hpp"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>

int Bench::run_command() {
    return run_command(1, 0);
}

int Bench::run_command(int runs, int warmups) {
    runs = std::max(1, runs);
    warmups = std::max(0, warmups);

    for (int i = 0; i < warmups; ++i)
        Process::run(command);

    samples.clear();
    exit_code = 0;
    output.clear();

    for (int i = 0; i < runs; ++i) {
        const auto start = std::chrono::steady_clock::now();
        const ProcessResult result = Process::run(command);
        const auto end = std::chrono::steady_clock::now();

        const double milliseconds = std::chrono::duration<double, std::milli>(end - start).count();
        samples.push_back(milliseconds);
        exit_code = result.exitCode;
        output = result.output;
    }

    minimum = samples.front();
    maximum = samples.front();
    double total = 0.0;
    for (const double sample : samples) {
        minimum = std::min(minimum, sample);
        maximum = std::max(maximum, sample);
        total += sample;
    }

    time = total / static_cast<double>(samples.size());
    return exit_code;
}

int Bench::show_time() {
    std::cout << std::fixed << std::setprecision(3);
    printlnCl(BRIGHT_CYAN, "Command: ", command);
    printlnCl(BRIGHT_GREEN, "Average: ", time, " ms");
    printlnCl(GREEN, "Min:     ", minimum, " ms");
    printlnCl(YELLOW, "Max:     ", maximum, " ms");
    printlnCl(WHITE, "Runs:    ", samples.size());
    printlnCl(exit_code == 0 ? BRIGHT_GREEN : BRIGHT_RED, "Exit:    ", exit_code);
    return 0;
}