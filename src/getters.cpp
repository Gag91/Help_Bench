#include "bench.hpp"

#include <stdexcept>

std::string Bench::get_command() const {
    return command;
}

double Bench::convert_time(double milliseconds, TimeUnit unit) {
    switch (unit) {
        case TimeUnit::Milliseconds:
            return milliseconds;
        case TimeUnit::Seconds:
            return milliseconds / 1000.0;
        case TimeUnit::Minutes:
            return milliseconds / 60000.0;
    }
    throw std::invalid_argument("Unknown time unit.");
}

std::string_view Bench::time_unit_label(TimeUnit unit) {
    switch (unit) {
        case TimeUnit::Milliseconds:
            return "ms";
        case TimeUnit::Seconds:
            return "s";
        case TimeUnit::Minutes:
            return "min";
    }
    throw std::invalid_argument("Unknown time unit.");
}

double Bench::get_time(TimeUnit unit) const {
    return convert_time(time, unit);
}

double Bench::get_minimum(TimeUnit unit) const {
    return convert_time(minimum, unit);
}

double Bench::get_maximum(TimeUnit unit) const {
    return convert_time(maximum, unit);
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