#include <dpp/dpp.h>

#include <exception>
#include <iostream>
#include <print>
#include <string>

#include "tosiek.hpp"
#include "utils.hpp"

int main(int argc, char** argv) {
    try {
        const Config config = loadConfig(configPathFromArgs(argc, argv));
        dpp::cluster bot(config.token, dpp::i_default_intents);

        bot.on_log([](const dpp::log_t& event) {
            std::println("{}", event.message);
        });

        bot.on_slashcommand([&config](const dpp::slashcommand_t& event) {
            const std::string request = event.command.get_command_name();
            const std::string author = event.command.get_issuing_user().id.str();

            if (!config.whitelist.contains(author)) {
                std::println("Rejected {} for unauthorized user {}", request, author);

                dpp::message response;
                response.set_content("You are not authorized to use this bot.");
                response.set_flags(dpp::m_ephemeral);
                event.reply(response);
                return;
            }

            const auto& commandMap = commands::getCommandsMap();
            const auto command = commandMap.find(request);
            if (command == commandMap.end()) {
                tosiek::reject(event);
                std::println("Tried executing {}, but couldn't find command! ({})", request, author);
                return;
            }

            try {
                command->second.callback(event, config);
                std::println("executed {} on behalf of {}", request, author);
            } catch (const std::exception& e) {
                std::println(std::cerr, "Command {} failed: {}", request, e.what());
                event.reply("Something went wrong while executing that command.");
            } catch (...) {
                std::println(std::cerr, "Command {} failed: unknown error", request);
                event.reply("Something went wrong while executing that command.");
            }
        });

        bot.on_ready([&bot, &config](const dpp::ready_t&) {
            if (dpp::run_once<struct register_bot_commands>()) {
                pushAllCommands(bot, config);
            }
        });

        bot.start(dpp::st_wait);
    } catch (const std::exception& e) {
        std::println(std::cerr, "Fatal error: {}", e.what());
        return 1;
    }

    return 0;
}
