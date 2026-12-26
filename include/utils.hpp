#pragma once

#include <dpp/dpp.h>

#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <unordered_set>

#include "home_assistant.hpp"

struct Config {
    std::string token;
    std::uint64_t homeGuild = 0;
    std::unordered_set<std::string> whitelist;
    HomeAssistantConfig homeAssistant;
};

using CommandCallback = std::function<void(const dpp::slashcommand_t&, const Config&)>;

struct Command {
    std::string description;
    CommandCallback callback;
};

std::filesystem::path configPathFromArgs(int argc, char** argv);
Config loadConfig(const std::filesystem::path& path);
void pushAllCommands(dpp::cluster& bot, const Config& config);
