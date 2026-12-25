#include <dpp/dpp.h>

#include <vector>
#include <iostream>
#include <stdexcept>
#include <map>
#include <string>
#include <print>

#include "json.hpp"
#include "utils.hpp"
#include "tosiek.hpp"

// main
int main(int argc, char** argv) {

    // --- initialization ---
    std::ifstream file("../config.json");
    nlohmann::json data = nlohmann::json::parse(file);
    const std::string BOT_TOKEN = data["token"];
    dpp::cluster bot(BOT_TOKEN, dpp::i_default_intents | dpp::i_message_content);
    // ----------------------
    
    bot.on_log(dpp::utility::cout_logger());

    bot.on_message_create([&bot](const dpp::message_create_t& event) {
        // nothing yet
    });

    bot.on_slashcommand([&bot](const dpp::slashcommand_t& event) {
        dpp::command_interaction cmd_data = event.command.get_command_interaction();
        std::string request = event.command.get_command_name();
        std::string author = event.command.get_issuing_user().id.str();

        if (author != "1574884601652838421") { // TODO: add whitelist to config.json
            std::println("user outside of whitelisted userspace tried executing {}", request);
        }

        try {
            commands::getCommandsMap(bot).at(request).callback(event, cmd_data);
            std::println("executed {} on behalf of {}", request, author);

        } catch (const std::out_of_range& e) {
            tosiek::reject(event);
            std::println("tried executing {}, but couldn't find command! ({})", request, author);
        }
    });

    bot.on_ready([&bot](const dpp::ready_t& event) {
        if (dpp::run_once<struct register_bot_commands>()) {
            pushAllCommands(bot);
        }
    });

    bot.start(dpp::st_wait);
    return 0;
}