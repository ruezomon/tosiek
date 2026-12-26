#pragma once

#include <dpp/dpp.h>

#include <functional>
#include <string>

struct HomeAssistantConfig {
    bool enabled = false;
    std::string url;
    std::string token;
    std::string plugEntityId;
};

namespace homeassistant {
    struct Result {
        bool success = false;
        std::string state;
        std::string error;
    };

    using Callback = std::function<void(const Result&)>;

    class Client {
    public:
        Client(dpp::cluster& cluster, const HomeAssistantConfig& config);

        void turnOn(Callback callback) const;
        void turnOff(Callback callback) const;
        void toggle(Callback callback) const;
        void getState(Callback callback) const;

    private:
        void callService(
            const std::string& service,
            const std::string& expectedState,
            Callback callback
        ) const;
        void fetchState(
            Callback callback,
            bool afterCommand,
            const std::string& expectedState = "",
            int attempt = 0
        ) const;

        dpp::cluster* cluster_;
        HomeAssistantConfig config_;
    };
}
