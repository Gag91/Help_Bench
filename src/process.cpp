#include "process.hpp"

#include <array>
#include <cstdio>
#include <format>
#include <string>

#ifdef _WIN32
#define POPEN _popen
#define PCLOSE _pclose
#else
#define POPEN popen
#define PCLOSE pclose
#include <sys/wait.h>
#endif

ProcessResult Process::run(const std::string &commandLine) {
    ProcessResult r;

    std::string cmd = commandLine + " 2>&1";

    FILE *pipe = POPEN(cmd.c_str(), "r");
    if (!pipe) {
        r.exitCode = -1;
        return r;
    }

    std::array<char, 4096> buffer;
    while (std::fgets(buffer.data(), static_cast<int>(buffer.size()), pipe))
        r.output += buffer.data();

    int rc = PCLOSE(pipe);

#ifdef _WIN32
    r.exitCode = rc;
#else
    r.exitCode = WIFEXITED(rc) ? WEXITSTATUS(rc) : rc;
#endif

    return r;
}

bool Process::exists(const std::string &name) {
    std::string command;
#ifdef _WIN32
    command = std::format("where \"{}\" >nul 2>&1", name);
#else
    command = std::format("command -v \"{}\" >/dev/null 2>&1", name);
#endif
    auto result = Process::run(command);
    return result.exitCode == 0;
}