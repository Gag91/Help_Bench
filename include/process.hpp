#pragma once

#include <string>

struct ProcessResult {
    int exitCode = 0;
    std::string output;
};

class Process {
  public:
    static ProcessResult run(const std::string &commandLine);
    static bool exists(const std::string &name);
};