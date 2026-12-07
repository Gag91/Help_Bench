#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

class Parser {
  public:
    struct CommandGroup {
        std::string name;
        std::vector<std::string> cmds;
    };

    struct Config {
        std::vector<std::string> cmds;
        std::vector<CommandGroup> groups;
    };

    Config cfg;
    std::filesystem::path filename;
    int parse();

  private:
    static std::string_view trim_sv(std::string_view s) {
        const auto first = s.find_first_not_of(" \t\r\n");
        if (first == std::string_view::npos)
            return {};

        const auto last = s.find_last_not_of(" \t\r\n");
        return s.substr(first, last - first + 1);
    }
};