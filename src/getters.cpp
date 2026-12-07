#include "bench.hpp"

std::string Bench::get_command() const {
    return command;
}

double Bench::get_time() const {
    return time;
}

double Bench::get_minimum() const {
    return minimum;
}

double Bench::get_maximum() const {
    return maximum;
}

int Bench::get_exit_code() const {
    return exit_code;
}

std::string Bench::get_output() const {
    return output;
}

const std::vector<double> &Bench::get_samples() const {
    return samples;
}