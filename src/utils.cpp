#include "utils.hpp"

#include <charconv>
#include <cstdlib>
#include <fstream>
#include <print>
#include <stdexcept>
#include <string_view>
#include <system_error>
#include <vector>

#include "json.hpp"
#include "tosiek.hpp"

namespace {
    std::uint64_t parseSnowflake(const nlohmann::json& value, const std::string& field) {
        if (value.is_string()) {
            const auto text = value.get<std::string>();
            std::uint64_t result = 0;
            const char* begin = text.data();
            const char* end = begin + text.size();
            const auto [ptr, error] = std::from_chars(begin, end, result);

            if (error != std::errc{} || ptr != end || result == 0) {
                throw std::runtime_error(field + " must be a positive Discord ID");
            }
            return result;
        }

        if (value.is_number_unsigned()) {
            const auto result = value.get<std::uint64_t>();
            if (result == 0) {
                throw std::runtime_error(field + " must be a positive Discord ID");
            }
            return result;
        }

        if (value.is_number_integer()) {
            const auto result = value.get<std::int64_t>();
            if (result <= 0) {
                throw std::runtime_error(field + " must be a positive Discord ID");
            }
            return static_cast<std::uint64_t>(result);
        }

        throw std::runtime_error(field + " must be a string or integer Discord ID");
    }
}

std::filesystem::path configPathFromArgs(int argc, char** argv) {
    if (argc == 1) {
        const std::filesystem::path localPath = "config.json";
        if (std::filesystem::exists(localPath)) {
            return localPath;
        }

        const std::filesystem::path legacyPath = "../config.json";
        if (std::filesystem::exists(legacyPath)) {
            return legacyPath;
        }

        return localPath;
    }

    if (argc == 3 && std::string_view(argv[1]) == "--config") {
        return std::filesystem::path(argv[2]);
    }

    throw std::invalid_argument("Usage: tosiek [--config <path>]");
}

Config loadConfig(const std::filesystem::path& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Could not open config file: " + path.string());
    }

    const auto data = nlohmann::json::parse(file);
    Config config;

    if (const char* environmentToken = std::getenv("TOSIEK_BOT_TOKEN");
        environmentToken != nullptr && *environmentToken != '\0') {
        config.token = environmentToken;
    } else {
        const auto& token = data.at("token");
        if (!token.is_string() || token.get<std::string>().empty()) {
            throw std::runtime_error("token must be a non-empty string or TOSIEK_BOT_TOKEN must be set");
        }
        config.token = token.get<std::string>();
    }

    config.homeGuild = parseSnowflake(data.at("home-guild"), "home-guild");

    const auto& whitelist = data.at("whitelist");
    if (!whitelist.is_array() || whitelist.empty()) {
        throw std::runtime_error("whitelist must be a non-empty array of Discord user IDs");
    }

    for (const auto& user : whitelist) {
        if (!user.is_string()) {
            throw std::runtime_error("whitelist entries must be strings");
        }
        config.whitelist.insert(std::to_string(parseSnowflake(user, "whitelist entries")));
    }

    return config;
}

void pushAllCommands(dpp::cluster& bot, const Config& config) {
    const auto& commandMap = commands::getCommandsMap();
    std::vector<dpp::slashcommand> slashCommands;
    slashCommands.reserve(commandMap.size());

    for (const auto& [name, command] : commandMap) {
        slashCommands.emplace_back(name, command.description, bot.me.id);
    }

    std::println("Registering slash commands in the home guild:");
    for (const auto& command : slashCommands) {
        std::println("{}", command.name);
    }

    bot.guild_bulk_command_create(slashCommands, dpp::snowflake(config.homeGuild));
}
