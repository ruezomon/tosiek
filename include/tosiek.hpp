#pragma once

#include <dpp/dpp.h>

#include <map>
#include <string>

#include "utils.hpp"

namespace tosiek {
    void ping(const dpp::slashcommand_t& event);
    void ip(const dpp::slashcommand_t& event);
    void reject(const dpp::slashcommand_t& event);
}

namespace commands {
    const std::map<std::string, Command>& getCommandsMap();
}
