#include "parser.hpp"
#include "utils.hpp"

#include <fstream>
#include <utility>

int Parser::parse() {
    cfg = {};
    std::ifstream file(filename, std::ios::binary);
    if (!file) {
        print_error("Could not open file: '" + filename.string() + "'.");
        return 1;
    }

    std::string line;
    CommandGroup *current_group = nullptr;
    bool group_has_braces = false;
    size_t line_number = 0;

    while (std::getline(file, line)) {
        ++line_number;
        std::string_view trimmed = trim_sv(line);
        if (trimmed.empty() || trimmed.front() == '#')
            continue;

        if (trimmed == "}") {
            if (group_has_braces) {
                current_group = nullptr;
                group_has_braces = false;
            }
            continue;
        }

        if (trimmed.starts_with("Commands:")) {
            std::string_view name = trim_sv(trimmed.substr(9));
            const bool opens_block = !name.empty() && name.back() == '{';
            if (opens_block)
                name = trim_sv(name.substr(0, name.size() - 1));
            if (name.empty()) {
                print_error("Missing command group name at " + filename.string() +
                            ":" + std::to_string(line_number) + ".");
                return 1;
            }
            for (const auto &group : cfg.groups) {
                if (group.name == name) {
                    print_error("Duplicate command group '" + std::string(name) +
                                "' in '" + filename.string() + "'.");
                    return 1;
                }
            }
            cfg.groups.push_back({std::string(name), {}});
            current_group = &cfg.groups.back();
            group_has_braces = opens_block;
            continue;
        }

        if (trimmed == "Commands {") {
            cfg.groups.push_back({"benchmark", {}});
            current_group = &cfg.groups.back();
            group_has_braces = true;
            continue;
        }

        if (trimmed.starts_with("Command:"))
            trimmed = trim_sv(trimmed.substr(8));

        if (trimmed.empty())
            continue;
        if (current_group)
            current_group->cmds.emplace_back(trimmed);
        else
            cfg.cmds.emplace_back(trimmed);
    }

    if (group_has_braces) {
        print_error("Unclosed command group in '" + filename.string() + "'.");
        return 1;
    }

    if (!cfg.cmds.empty())
        cfg.groups.insert(cfg.groups.begin(), {"default", std::move(cfg.cmds)});

    for (const auto &group : cfg.groups) {
        if (group.cmds.empty()) {
            print_error("Command group '" + group.name + "' has no commands.");
            return 1;
        }
    }
    return 0;
}