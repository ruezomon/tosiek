#include "tosiek.hpp"

#include <exception>
#include <iostream>
#include <print>
#include <string>
#include <string_view>

#include "home_assistant.hpp"

namespace {
    std::string trim(std::string_view value) {
        const auto first = value.find_first_not_of(" \t\r\n");
        if (first == std::string_view::npos) {
            return {};
        }

        const auto last = value.find_last_not_of(" \t\r\n");
        return std::string(value.substr(first, last - first + 1));
    }

    void editOriginalResponse(const dpp::slashcommand_t& event, std::string_view content, bool ephemeral) {
        dpp::message response;
        response.set_content(content);
        if (ephemeral) {
            response.set_flags(dpp::m_ephemeral);
        }
        event.edit_original_response(response);
    }

    enum class PlugAction {
        On,
        Off,
        Toggle
    };

    std::string plugResultMessage(const homeassistant::Result& result) {
        if (!result.success) {
            return result.error.empty() ? "Could not control the room plug right now." : result.error;
        }
        if (result.state == "on") {
            return "Room plug is now on.";
        }
        if (result.state == "off") {
            return "Room plug is now off.";
        }
        if (result.state == "unavailable") {
            return "Room plug is unavailable.";
        }
        return "Room plug state: " + result.state;
    }

    void runPlugCommand(
        const dpp::slashcommand_t& event,
        const Config& config,
        PlugAction action
    ) {
        if (!config.homeAssistant.enabled) {
            event.reply("Home Assistant integration is not configured.");
            return;
        }
        if (event.owner == nullptr) {
            event.reply("The room plug is unavailable right now.");
            return;
        }

        event.thinking(false);

        try {
            homeassistant::Client client(*event.owner, config.homeAssistant);
            auto callback = [event](const homeassistant::Result& result) {
                editOriginalResponse(event, plugResultMessage(result), false);
            };

            switch (action) {
                case PlugAction::On:
                    client.turnOn(callback);
                    break;
                case PlugAction::Off:
                    client.turnOff(callback);
                    break;
                case PlugAction::Toggle:
                    client.toggle(callback);
                    break;
            }
        } catch (const std::exception& e) {
            std::println(std::cerr, "Could not control the room plug: {}", e.what());
            editOriginalResponse(event, "Could not control the room plug right now.", false);
        } catch (...) {
            std::println(std::cerr, "Could not control the room plug: unknown error");
            editOriginalResponse(event, "Could not control the room plug right now.", false);
        }
    }
}

void tosiek::reject(const dpp::slashcommand_t& event) {
    event.reply("Sorry! Couldn't find that command! This is either an issue on our side, or by Discord :)");
}

void tosiek::ping(const dpp::slashcommand_t& event, const Config&) {
    event.reply("Bot is active and running!");
}

void tosiek::ip(const dpp::slashcommand_t& event, const Config&) {
    if (event.owner == nullptr) {
        event.reply("Couldn't determine the public IP right now. Please try again later.");
        return;
    }

    // Acknowledge immediately; the HTTP request and response edit happen asynchronously.
    event.thinking(true);

    try {
        event.owner->request(
            "https://ifconfig.me",
            dpp::m_get,
            [event](const dpp::http_request_completion_t& response) {
                if (response.error == dpp::h_success && response.status == 200) {
                    const auto address = trim(response.body);
                    if (!address.empty()) {
                        editOriginalResponse(event, address, true);
                        return;
                    }
                }

                editOriginalResponse(event, "Couldn't determine the public IP right now. Please try again later.", true);
            }
        );
    } catch (const std::exception& e) {
        std::println(std::cerr, "Could not request the public IP: {}", e.what());
        editOriginalResponse(event, "Couldn't determine the public IP right now. Please try again later.", true);
    } catch (...) {
        std::println(std::cerr, "Could not request the public IP: unknown error");
        editOriginalResponse(event, "Couldn't determine the public IP right now. Please try again later.", true);
    }
}

void tosiek::turnOn(const dpp::slashcommand_t& event, const Config& config) {
    runPlugCommand(event, config, PlugAction::On);
}

void tosiek::turnOff(const dpp::slashcommand_t& event, const Config& config) {
    runPlugCommand(event, config, PlugAction::Off);
}

void tosiek::toggle(const dpp::slashcommand_t& event, const Config& config) {
    runPlugCommand(event, config, PlugAction::Toggle);
}

const std::map<std::string, Command>& commands::getCommandsMap() {
    static const std::map<std::string, Command> commandMap = {
        {"ping", Command{"Test connection", tosiek::ping}},
        {"ip", Command{"Get the IP of the host-server for this bot", tosiek::ip}},
        {"on", Command{"Turn the room plug on", tosiek::turnOn}},
        {"off", Command{"Turn the room plug off", tosiek::turnOff}},
        {"toggle", Command{"Toggle the room plug", tosiek::toggle}},
    };
    return commandMap;
}
