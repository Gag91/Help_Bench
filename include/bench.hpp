#pragma once

#include <string>
#include <vector>

class Bench {
  private:
    const std::string command;

    double time = 0.0;
    double minimum = 0.0;
    double maximum = 0.0;

    int exit_code = 0;

    std::string output;
    std::vector<double> samples;

  public:
    explicit Bench(const std::string &command) : command(command) {}
    ~Bench() = default;

    int run_command();
    int run_command(int runs, int warmups);
    int show_time();

    double get_time() const;
    double get_minimum() const;
    double get_maximum() const;
    int get_exit_code() const;
    std::string get_command() const;
    std::string get_output() const;
    const std::vector<double> &get_samples() const;
};