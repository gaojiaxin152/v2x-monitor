#include "heartbeat.h"
#include <chrono>
#include <iostream>
#include <nlohmann/json.hpp>

void HeartbeatReporter::report() {
    auto ts_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    nlohmann::json j = {
        {"device_id",    cfg_.device_id},
        {"project_id",   cfg_.project_id},
        {"ts_ms",        ts_ms},
        {"agent_status", "running"},
        {"agent_version","0.1.0"}
    };

    std::string topic = "v2x/" + cfg_.project_id + "/" + cfg_.device_id + "/heartbeat";
    mqtt_.publish(topic, j.dump());
    std::cout << "[heartbeat] ts=" << ts_ms << std::endl;
}
