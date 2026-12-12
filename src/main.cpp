#include "bench.hpp"
#include "parser.hpp"
#include "process.hpp"
#include "utils.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

constexpr std::string_view version = "1.0.0";

int help() {
    constexpr std::string_view text = R"(Help_Bench - Benchmark commands
Usage: hbench [options] <command>
       hbench -f <filename> [options]

Commands:
  <command>           Benchmark the command (quote arguments as one command)

File format:
  Command: <command>
  Commands {
    <command 1>
    <command 2>
  }

Options:
  -f, --file <file>   Read commands from a benchmark file
  -n, --runs <count>  Number of measured runs (default: 1)
  -w, --warmup <count> Number of unmeasured warm-up runs (default: 0)
  -u, --unit <unit>   Display times in ms, s, or min (default: ms)
      --csv <file>    Export results to CSV
      --json <file>   Export results to JSON
  -h, --help          Show this help message
  -l, --license       Show license information
  -v, --version       Show version information
      --dumpversion   Show the version number)";
    std::cout << text << '\n';
    return 0;
}

int license() {
    constexpr std::string_view text = R"(MIT License

Copyright (c) 2026 Xavi99

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.)";
    std::cout << text << '\n';
    return 0;
}

int version_info() {
    std::cout << "Help_Bench\n"
              << "Version: " << version << '\n'
              << "Author: Xavi99\n"
              << "This program is licensed under the MIT License.\n";
    return 0;
}

bool parse_positive(const std::string &text, int &value) {
    try {
        std::size_t used = 0;
        const long parsed = std::stol(text, &used);
        if (used != text.size() || parsed < 0 ||
            parsed > std::numeric_limits<int>::max())
            return false;

        value = static_cast<int>(parsed);
        return true;
    } catch (...) {
        return false;
    }
}

bool parse_run_count(const std::string &text, int &value) {
    if (!parse_positive(text, value) || value < 1)
        return false;
    return true;
}

bool parse_time_unit(std::string_view text, TimeUnit &unit) {
    std::string normalized(text);
    std::transform(normalized.begin(), normalized.end(), normalized.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    if (normalized == "ms" || normalized == "millisecond" || normalized == "milliseconds") {
        unit = TimeUnit::Milliseconds;
        return true;
    }
    if (normalized == "s" || normalized == "sec" || normalized == "second" || normalized == "seconds") {
        unit = TimeUnit::Seconds;
        return true;
    }
    if (normalized == "min" || normalized == "minute" || normalized == "minutes") {
        unit = TimeUnit::Minutes;
        return true;
    }
    return false;
}

std::string csv_escape(const std::string &value) {
    std::string result = "\"";
    for (char ch : value) {
        if (ch == '"')
            result += "\"\"";
        else
            result += ch;
    }
    result += "\"";
    return result;
}

std::string json_escape(const std::string &value) {
    std::ostringstream out;
    for (unsigned char ch : value) {
        switch (ch) {
            case '"':
                out << "\\\"";
                break;
            case '\\':
                out << "\\\\";
                break;
            case '\b':
                out << "\\b";
                break;
            case '\f':
                out << "\\f";
                break;
            case '\n':
                out << "\\n";
                break;
            case '\r':
                out << "\\r";
                break;
            case '\t':
                out << "\\t";
                break;
            default:
                out << static_cast<char>(ch);
        }
    }
    return out.str();
}

std::string command_executable(std::string_view command) {
    while (!command.empty() && (command.front() == ' ' || command.front() == '\t'))
        command.remove_prefix(1);
    if (command.empty())
        return {};

    if (command.front() == '"' || command.front() == '\'') {
        const char quote = command.front();
        command.remove_prefix(1);

        const std::size_t end = command.find(quote);
        return std::string(command.substr(0, end));
    }

    const std::size_t end = command.find_first_of(" \t");
    return std::string(command.substr(0, end));
}

bool is_shell_builtin(const std::string &name) {
#ifdef _WIN32
    constexpr std::string_view builtins[] = {
        "call", "cd", "chdir", "cls", "color", "copy", "date", "del",
        "dir", "echo", "endlocal", "erase", "exit", "for", "ftype",
        "if", "md", "mkdir", "mklink", "move", "path", "pause", "popd",
        "prompt", "pushd", "rd", "rem", "ren", "rename", "rmdir", "set",
        "setlocal", "start", "time", "title", "type", "ver", "verify", "vol"};
#else
    constexpr std::string_view builtins[] = {
        ".", "[", "alias", "bg", "break", "cd", "command", "continue",
        "echo", "eval", "exec", "exit", "export", "fg", "jobs", "printf",
        "pwd", "read", "return", "set", "shift", "test", "times", "trap",
        "type", "ulimit", "umask", "unalias", "unset", "wait"};
#endif
    std::string lower_name = name;
    std::transform(lower_name.begin(), lower_name.end(), lower_name.begin(), [](unsigned char ch) -> char {
        return static_cast<char>(std::tolower(ch));
    });
    return std::any_of(std::begin(builtins), std::end(builtins), [&](std::string_view builtin) -> bool {
        return builtin == lower_name;
    });
}

void print_suite_line(const std::string &name, const std::string &status, Color color, const std::string &detail) {
    std::cout << "  " << std::left << std::setw(20) << name << ' ';
    printCl(color, status);

    if (!detail.empty())
        std::cout << "  " << detail;
    std::cout << '\n';
}

std::string format_duration(double seconds, TimeUnit unit) {
    double value = seconds;
    std::string_view label;
    switch (unit) {
        case TimeUnit::Milliseconds:
            value *= 1000.0;
            label = "ms";
            break;
        case TimeUnit::Seconds:
            label = "s";
            break;
        case TimeUnit::Minutes:
            value /= 60.0;
            label = "min";
            break;
        default:
            throw std::invalid_argument("Unknown time unit.");
    }

    std::ostringstream out;
    out << std::fixed << std::setprecision(2) << value << ' ' << label;
    return out.str();
}

int write_csv(const std::filesystem::path &path, const std::vector<Bench *> &results) {
    std::ofstream file(path);
    if (!file) {
        print_error("Could not write CSV report: '" + path.string() + "'.");
        return 1;
    }

    file << "command,average_ms,min_ms,max_ms,runs,exit_code\n";
    for (const Bench *bench : results) {
        file << csv_escape(bench->get_command()) << ','
             << bench->get_time() << ','
             << bench->get_minimum() << ','
             << bench->get_maximum() << ','
             << bench->get_samples().size() << ','
             << bench->get_exit_code() << '\n';
    }
    if (!file) {
        print_error("Failed while writing CSV report: '" + path.string() + "'.");
        return 1;
    }

    return 0;
}

int write_json(const std::filesystem::path &path, const std::vector<Bench *> &results) {
    std::ofstream file(path);
    if (!file) {
        print_error("Could not write JSON report: '" + path.string() + "'.");
        return 1;
    }

    file << "[\n";
    for (std::size_t i = 0; i < results.size(); ++i) {
        const Bench *bench = results[i];
        file << "  {\n"
             << "    \"command\": \"" << json_escape(bench->get_command()) << "\",\n"
             << "    \"average_ms\": " << bench->get_time() << ",\n"
             << "    \"min_ms\": " << bench->get_minimum() << ",\n"
             << "    \"max_ms\": " << bench->get_maximum() << ",\n"
             << "    \"runs\": " << bench->get_samples().size() << ",\n"
             << "    \"exit_code\": " << bench->get_exit_code() << "\n"
             << "  }";
        if (i + 1 < results.size())
            file << ',';
        file << '\n';
    }
    file << "]\n";
    if (!file) {
        print_error("Failed while writing JSON report: '" + path.string() + "'.");
        return 1;
    }

    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 2)
        return help();

    std::string file_name;
    std::string csv_name;
    std::string json_name;
    int runs = 1;
    int warmups = 0;
    TimeUnit time_unit = TimeUnit::Milliseconds;
    std::vector<std::string> command_parts;

    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "-h" || arg == "--help")
            return help();
        if (arg == "-l" || arg == "--license")
            return license();
        if (arg == "-v" || arg == "--version")
            return version_info();
        if (arg == "--dumpversion") {
            std::cout << version << '\n';
            return 0;
        }

        if (arg == "-f" || arg == "--file") {
            if (++i >= argc) {
                print_error("Missing filename after '" + std::string(arg) + "'.");
                return 1;
            }
            file_name = argv[i];
            continue;
        }

        if (arg == "-n" || arg == "--runs") {
            if (++i >= argc) {
                print_error("Missing run count after '" + std::string(arg) + "'.");
                return 1;
            }
            if (!parse_run_count(argv[i], runs)) {
                print_error("Run count must be a positive integer.");
                return 1;
            }
            continue;
        }

        if (arg == "-w" || arg == "--warmup") {
            if (++i >= argc) {
                print_error("Missing warm-up count after '" + std::string(arg) + "'.");
                return 1;
            }
            if (!parse_positive(argv[i], warmups)) {
                print_error("Warm-up count must be a non-negative integer.");
                return 1;
            }
            continue;
        }

        if (arg == "-u" || arg == "--unit") {
            if (++i >= argc) {
                print_error("Missing unit after '" + std::string(arg) + "'. Choose ms, s, or min.");
                return 1;
            }
            if (!parse_time_unit(argv[i], time_unit)) {
                print_error("Unknown time unit '" + std::string(argv[i]) + "'. Choose ms, s, or min.");
                return 1;
            }
            continue;
        }

        if (arg == "--csv") {
            if (++i >= argc) {
                print_error("Missing filename after '--csv'.");
                return 1;
            }
            csv_name = argv[i];
            continue;
        }

        if (arg == "--json") {
            if (++i >= argc) {
                print_error("Missing filename after '--json'.");
                return 1;
            }
            json_name = argv[i];
            continue;
        }

        if (!arg.empty() && arg.front() == '-')
            return help();
        command_parts.emplace_back(argv[i]);
    }

    std::vector<Parser::CommandGroup> groups;
    std::vector<std::string> commands;
    bool suite_mode = false;

    if (!file_name.empty()) {
        Parser parser;
        parser.filename = file_name;
        if (parser.parse() != 0)
            return 1;

        groups = std::move(parser.cfg.groups);
        if (groups.empty()) {
            print_error("No commands found in '" + file_name + "'.");
            return 1;
        }
        suite_mode = true;
    } else if (!command_parts.empty()) {
        std::stringstream command;
        for (std::size_t i = 0; i < command_parts.size(); ++i) {
            if (i > 0)
                command << ' ';
            command << command_parts[i];
        }

        commands.push_back(command.str());
    } else {
        print_error("Provide a command or use '--file <filename>'.");
        return help();
    }

    std::size_t bench_count = commands.size();
    if (suite_mode) {
        bench_count = 0;
        for (const auto &group : groups)
            bench_count += group.cmds.size();
    }

    std::vector<Bench> bench_objects;
    std::vector<Bench *> results;
    bench_objects.reserve(bench_count);
    results.reserve(bench_count);

    int overall_exit = 0;
    if (suite_mode) {
        printlnCl(CYAN, "[Help_Bench] Test suite: ", groups.size(), " config", groups.size() == 1 ? "" : "s", "\n");
        int passed = 0;
        int failed = 0;
        int skipped = 0;
        double total_seconds = 0.0;

        for (const auto &group : groups) {
            std::string missing;
            for (const auto &command : group.cmds) {
                const std::string executable = command_executable(command);
                if (!executable.empty() && !is_shell_builtin(executable) && !Process::exists(executable)) {
                    missing = "command '" + executable + "' not found";
                    break;
                }
            }
            if (!missing.empty()) {
                ++skipped;
                print_suite_line(group.name, "SKIP", YELLOW, missing);
                continue;
            }

            const auto start = std::chrono::steady_clock::now();
            int group_exit = 0;
            std::string failure;
            for (const auto &command : group.cmds) {
                bench_objects.emplace_back(command);
                Bench &bench = bench_objects.back();
                if (bench.run_command(runs, warmups) != 0) {
                    group_exit = bench.get_exit_code();
                    failure = "exit code " + std::to_string(group_exit);
                }
                results.push_back(&bench);
            }

            const auto end = std::chrono::steady_clock::now();
            const double seconds = std::chrono::duration<double>(end - start).count();
            total_seconds += seconds;

            if (group_exit == 0) {
                ++passed;
                print_suite_line(group.name, "PASS", GREEN, format_duration(seconds, time_unit));
            } else {
                ++failed;
                overall_exit = 1;
                print_suite_line(group.name, "FAIL", RED,
                                 failure + "  " + format_duration(seconds, time_unit));
            }
        }

        std::cout << '\n';
        printCl(GREEN, "  ", passed, " passed");
        printCl(failed == 0 ? GREEN : RED, "  ", failed, " failed");
        printCl(skipped == 0 ? GREEN : YELLOW, "  ", skipped, " skipped");
        printlnCl(failed == 0 ? GREEN : RED, "  ", format_duration(total_seconds, time_unit), " total");
    } else {
        for (std::size_t i = 0; i < commands.size(); ++i) {
            const std::string &command = commands[i];
            bench_objects.emplace_back(command);
            Bench &bench = bench_objects.back();
            if (bench.run_command(runs, warmups) != 0)
                overall_exit = 1;
            bench.show_time(time_unit);
            results.push_back(&bench);

            if (i + 1 < commands.size())
                std::cout << '\n';
        }
    }

    if (!csv_name.empty()) {
        if (write_csv(csv_name, results) != 0)
            overall_exit = 1;
    }
    if (!json_name.empty()) {
        if (write_json(json_name, results) != 0)
            overall_exit = 1;
    }

    return overall_exit;
}