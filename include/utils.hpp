#pragma once

#include <dpp/dpp.h>

#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <unordered_set>

struct Config {
    std::string token;
    std::uint64_t homeGuild = 0;
    std::unordered_set<std::string> whitelist;
};

using CommandCallback = std::function<void(const dpp::slashcommand_t&)>;

struct Command {
    std::string description;
    CommandCallback callback;
};

std::filesystem::path configPathFromArgs(int argc, char** argv);
Config loadConfig(const std::filesystem::path& path);
void pushAllCommands(dpp::cluster& bot, const Config& config);
