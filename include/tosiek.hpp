#pragma once

#include <dpp/dpp.h>

#include <map>
#include <string>

#include "utils.hpp"

namespace tosiek {
    void ping(const dpp::slashcommand_t& event, const Config& config);
    void ip(const dpp::slashcommand_t& event, const Config& config);
    void turnOn(const dpp::slashcommand_t& event, const Config& config);
    void turnOff(const dpp::slashcommand_t& event, const Config& config);
    void toggle(const dpp::slashcommand_t& event, const Config& config);
    void reject(const dpp::slashcommand_t& event);
}

namespace commands {
    const std::map<std::string, Command>& getCommandsMap();
}
