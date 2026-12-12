#pragma once

#include <string>
#include <string_view>
#include <vector>

enum class TimeUnit {
    Milliseconds,
    Seconds,
    Minutes
};

class Bench {
  private:
    const std::string command;

    double time = 0.0;
    double minimum = 0.0;
    double maximum = 0.0;

    int exit_code = 0;

    std::string output;
    std::vector<double> samples;

    static double convert_time(double milliseconds, TimeUnit unit);
    static std::string_view time_unit_label(TimeUnit unit);

  public:
    explicit Bench(const std::string &command) : command(command) {}
    ~Bench() = default;

    int run_command();
    int run_command(int runs, int warmups);
    int show_time(TimeUnit unit = TimeUnit::Milliseconds);

    double get_time(TimeUnit unit = TimeUnit::Milliseconds) const;
    double get_minimum(TimeUnit unit = TimeUnit::Milliseconds) const;
    double get_maximum(TimeUnit unit = TimeUnit::Milliseconds) const;
    int get_exit_code() const;
    std::string get_command() const;
    std::string get_output() const;
    const std::vector<double> &get_samples() const;
};