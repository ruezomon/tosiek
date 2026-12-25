#include "tosiek.hpp"

#include <exception>
#include <iostream>
#include <print>
#include <string>
#include <string_view>

namespace {
    std::string trim(std::string_view value) {
        const auto first = value.find_first_not_of(" \t\r\n");
        if (first == std::string_view::npos) {
            return {};
        }

        const auto last = value.find_last_not_of(" \t\r\n");
        return std::string(value.substr(first, last - first + 1));
    }

    void editOriginalResponse(const dpp::slashcommand_t& event, std::string_view content) {
        dpp::message response;
        response.set_content(content);
        response.set_flags(dpp::m_ephemeral);
        event.edit_original_response(response);
    }
}

void tosiek::reject(const dpp::slashcommand_t& event) {
    event.reply("Sorry! Couldn't find that command! This is either an issue on our side, or by Discord :)");
}

void tosiek::ping(const dpp::slashcommand_t& event) {
    event.reply("Bot is active and running!");
}

void tosiek::ip(const dpp::slashcommand_t& event) {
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
                        editOriginalResponse(event, address);
                        return;
                    }
                }

                editOriginalResponse(event, "Couldn't determine the public IP right now. Please try again later.");
            }
        );
    } catch (const std::exception& e) {
        std::println(std::cerr, "Could not request the public IP: {}", e.what());
        editOriginalResponse(event, "Couldn't determine the public IP right now. Please try again later.");
    } catch (...) {
        std::println(std::cerr, "Could not request the public IP: unknown error");
        editOriginalResponse(event, "Couldn't determine the public IP right now. Please try again later.");
    }
}

const std::map<std::string, Command>& commands::getCommandsMap() {
    static const std::map<std::string, Command> commandMap = {
        {"ping", Command{"Test connection", tosiek::ping}},
        {"ip", Command{"Get the IP of the host-server for this bot", tosiek::ip}},
    };
    return commandMap;
}
