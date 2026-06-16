#pragma once
#include "config.h"
#include "mqtt_client.h"

class HeartbeatReporter {
public:
    HeartbeatReporter(const AgentConfig& cfg, MqttClient& mqtt)
        : cfg_(cfg), mqtt_(mqtt) {}

    void report();

private:
    const AgentConfig& cfg_;
    MqttClient&        mqtt_;
};
