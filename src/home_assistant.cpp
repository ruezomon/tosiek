#include "home_assistant.hpp"

#include <chrono>
#include <thread>
#include <utility>

#include "json.hpp"

namespace {
    bool successful(const dpp::http_request_completion_t& response) {
        return response.error == dpp::h_success && response.status >= 200 && response.status < 300;
    }

    std::string httpError(const dpp::http_request_completion_t& response, const std::string& action) {
        if (response.status == 401 || response.status == 403) {
            return "Home Assistant authorization failed. Check TOSIEK_HA_TOKEN.";
        }
        if (response.status == 404) {
            return "Home Assistant could not find the plug or API endpoint.";
        }
        if (response.status != 0) {
            return "Home Assistant returned HTTP " + std::to_string(response.status) + " while trying to " + action + ".";
        }
        return "Could not connect to Home Assistant while trying to " + action + ".";
    }

    dpp::http_headers authorizationHeaders(const HomeAssistantConfig& config) {
        return {{"Authorization", "Bearer " + config.token}};
    }
}

namespace homeassistant {
    Client::Client(dpp::cluster& cluster, const HomeAssistantConfig& config)
        : cluster_(&cluster), config_(config) {
        while (!config_.url.empty() && config_.url.back() == '/') {
            config_.url.pop_back();
        }
    }

    void Client::turnOn(Callback callback) const {
        callService("turn_on", "on", std::move(callback));
    }

    void Client::turnOff(Callback callback) const {
        callService("turn_off", "off", std::move(callback));
    }

    void Client::toggle(Callback callback) const {
        getState([client = *this, callback = std::move(callback)](const Result& initial) mutable {
            if (!initial.success) {
                callback(initial);
                return;
            }
            if (initial.state != "on" && initial.state != "off") {
                callback(Result{false, "", "Could not determine the current plug state before toggling."});
                return;
            }

            const auto expectedState = initial.state == "on" ? "off" : "on";
            client.callService("toggle", expectedState, std::move(callback));
        });
    }

    void Client::getState(Callback callback) const {
        fetchState(std::move(callback), false);
    }

    void Client::callService(
        const std::string& service,
        const std::string& expectedState,
        Callback callback
    ) const {
        const nlohmann::json payload = {{"entity_id", config_.plugEntityId}};
        const auto body = payload.dump();
        const auto headers = authorizationHeaders(config_);

        const auto url = config_.url + "/api/services/switch/" + service;
        cluster_->request(
            url,
            dpp::m_post,
            [client = *this, callback = std::move(callback), expectedState](const dpp::http_request_completion_t& response) mutable {
                if (!successful(response)) {
                    callback(Result{false, "", httpError(response, "update the plug")});
                    return;
                }

                // Home Assistant may publish the new state shortly after the service response.
                client.fetchState(std::move(callback), true, expectedState, 0);
            },
            body,
            "application/json",
            headers
        );
    }

    void Client::fetchState(
        Callback callback,
        bool afterCommand,
        const std::string& expectedState,
        int attempt
    ) const {
        const auto url = config_.url + "/api/states/" + config_.plugEntityId;
        const auto headers = authorizationHeaders(config_);

        cluster_->request(
            url,
            dpp::m_get,
            [client = *this, callback = std::move(callback), afterCommand, expectedState, attempt](const dpp::http_request_completion_t& response) mutable {
                const auto confirmationError = "The command was sent, but I couldn't confirm the plug's state.";

                if (!successful(response)) {
                    callback(Result{
                        false,
                        "",
                        afterCommand ? confirmationError : httpError(response, "read the plug state")
                    });
                    return;
                }

                try {
                    const auto data = nlohmann::json::parse(response.body);
                    if (!data.contains("state") || !data["state"].is_string()) {
                        callback(Result{
                            false,
                            "",
                            afterCommand ? confirmationError : "Home Assistant returned an invalid plug state."
                        });
                        return;
                    }

                    const auto state = data["state"].get<std::string>();
                    if (afterCommand && !expectedState.empty() && state != expectedState) {
                        if (attempt < 4) {
                            std::this_thread::sleep_for(std::chrono::milliseconds(500));
                            client.fetchState(std::move(callback), true, expectedState, attempt + 1);
                        } else {
                            callback(Result{
                                false,
                                state,
                                "The command was sent, but the plug did not reach the expected state (currently " + state + ")."
                            });
                        }
                        return;
                    }

                    callback(Result{true, state, ""});
                } catch (...) {
                    callback(Result{
                        false,
                        "",
                        afterCommand ? confirmationError : "Could not parse Home Assistant's response."
                    });
                }
            },
            "",
            "application/json",
            headers
        );
    }
}
