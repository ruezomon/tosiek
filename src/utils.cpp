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

    bool validHttpUrl(const std::string& url) {
        const auto schemeEnd = url.find("://");
        if (schemeEnd == std::string::npos || schemeEnd + 3 >= url.size()) {
            return false;
        }

        const auto scheme = url.substr(0, schemeEnd);
        return scheme == "http" || scheme == "https";
    }

    bool validEntityId(const std::string& entityId) {
        if (!entityId.starts_with("switch.") || entityId.size() <= 7) {
            return false;
        }
        return entityId.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_.") == std::string::npos;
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

    std::string configuredToken;
    if (data.contains("token")) {
        if (!data["token"].is_string()) {
            throw std::runtime_error("token must be a string in config.json");
        }
        configuredToken = data["token"].get<std::string>();
    }

    if (const char* environmentToken = std::getenv("TOSIEK_BOT_TOKEN");
        environmentToken != nullptr && *environmentToken != '\0') {
        config.token = environmentToken;
    } else {
        config.token = configuredToken;
    }
    if (config.token.empty()) {
        throw std::runtime_error("token must be set in config.json or TOSIEK_BOT_TOKEN must be set");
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

    if (data.contains("home-assistant")) {
        const auto& homeAssistant = data.at("home-assistant");
        if (!homeAssistant.is_object()) {
            throw std::runtime_error("home-assistant must be an object");
        }

        config.homeAssistant.url = homeAssistant.at("url").get<std::string>();
        config.homeAssistant.plugEntityId = homeAssistant.at("plug-entity").get<std::string>();

        if (!validHttpUrl(config.homeAssistant.url)) {
            throw std::runtime_error("home-assistant.url must be a valid HTTP(S) URL");
        }
        if (!validEntityId(config.homeAssistant.plugEntityId)) {
            throw std::runtime_error("home-assistant.plug-entity must be a valid switch entity ID");
        }

        std::string configuredHomeAssistantToken;
        if (homeAssistant.contains("token")) {
            if (!homeAssistant["token"].is_string()) {
                throw std::runtime_error("home-assistant.token must be a string");
            }
            configuredHomeAssistantToken = homeAssistant["token"].get<std::string>();
        }

        if (const char* environmentToken = std::getenv("TOSIEK_HA_TOKEN");
            environmentToken != nullptr && *environmentToken != '\0') {
            config.homeAssistant.token = environmentToken;
        } else {
            config.homeAssistant.token = configuredHomeAssistantToken;
        }
        if (config.homeAssistant.token.empty()) {
            throw std::runtime_error(
                "home-assistant.token must be set in config.json or TOSIEK_HA_TOKEN must be set"
            );
        }
        config.homeAssistant.enabled = true;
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
