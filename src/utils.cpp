#include <cstdio>
#include <cmath>

#include <array>
#include <vector>
#include <map>
#include <string>
#include <ranges>

#include <fstream>
#include <stdexcept>
#include <functional>
#include <memory>
#include <print>

#include "json.hpp"
#include "utils.hpp"
#include "tosiek.hpp"

std::string lowerCase(std::string before) {
    std::string after = "";
    for (char i : before) {
        after += std::tolower(i);
    }
    return after;
}

int isSubstring(std::string s1, std::string s2) {
    int M = s1.length();
    int N = s2.length();

    for (int i = 0; i <= N - M; i++) {
        int j;
        for (j = 0; j < M; j++)
            if (s2[i + j] != s1[j])
                break;

        if (j == M)
            // right here, i also contains the index of the substring
            // return i;
            return true;
    }
    return false;
}

void pushAllCommands(dpp::cluster& bot) {
    std::vector<dpp::slashcommand> stack;
    auto commandsMap = commands::getCommandsMap(bot);

    std::ifstream file("../config.json");
    nlohmann::json data = nlohmann::json::parse(file);
    long homeGuild = data["home-guild"];

    for (const auto& key : std::views::keys(commandsMap)) {
        stack.push_back(commandsMap[key].command);
    }

    std::println("Following commands should now be available: ");
    for (int i = 0; i < stack.size(); i++) {
        std::println("{}", stack[i].name);
    }
    std::println();

    std::println("Tosiek always prioritizes home-guid!");
    bot.guild_bulk_command_create(stack, homeGuild);
}

uint32_t timeToSeconds(std::string time) {
    /*
    possible units are:
    s ... seconds
    m ... minutes
    h ... hours
    d ... days

    must use full integers
    */

    std::function<uint32_t(uint32_t)> converter;
    switch (time[time.length() - 1]) {
        case 's':
            converter = [](uint32_t s) { return s; };
            break;
        case 'm':
            converter = [](uint32_t s) { return s * 60; };
            break;
        case 'h':
            converter = [](uint32_t s) { return s * 3600; };
            break;
        case 'd':
            converter = [](uint32_t s) { return s * 86400; };
            break;
        default:
            return 0;
    }
    time.erase(time.length() - 1);

    char* err;
    strtol(time.c_str(), &err, 10);
    if (err) return 0;

    return converter([time]() { 
        uint32_t n = 0; 
        for (uint8_t i = time.length() - 1; i >= 0; i--)
            n += (time[i] - '0') * pow(10, time.length() - i - 1);
        return n;
    }());
}

void logSendMessage(const dpp::message_create_t& event) {
    std::println("Message sent by: {} ({}); in server: {}", event.msg.author.id.str(), event.msg.author.get_mention(), event.msg.guild_id.str());
}

std::map<std::string, bool> getProgramParams(int argc, char** argv) {
    std::map<std::string, bool> params = {
        {"develop", false},
    };
    for (uint8_t i = 1; i < argc; i++) {
        auto it = params.find(argv[i]);
        if (it == params.end())
            throw std::invalid_argument("bad parameter");
        it->second = true;
    }
    return params;
}

std::string getPublicIP() {
    std::array<char, 128> buffer;
    std::string result;
    // -s for silent mode, -m 5 for 5-second timeout
    std::unique_ptr<FILE, decltype(&pclose)> pipe(popen("curl -s -m 5 https://ifconfig.me", "r"), pclose);
    
    if (!pipe) {
        throw std::runtime_error("popen() failed!");
    }
    while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
        result += buffer.data();
    }
    return result;
}
