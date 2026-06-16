#include "config.h"
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

bool load_config(const std::string& path, AgentConfig& cfg) {
    std::ifstream f(path);
    if (!f.is_open()) {
        // 环境变量回退（适合容器化场景）
        cfg.device_id  = getenv("V2X_DEVICE_ID")  ? getenv("V2X_DEVICE_ID")  : "device-unknown";
        cfg.project_id = getenv("V2X_PROJECT_ID") ? getenv("V2X_PROJECT_ID") : "project-default";
        cfg.mqtt_broker= getenv("V2X_MQTT_BROKER")? getenv("V2X_MQTT_BROKER"): "tcp://localhost:1883";
        cfg.edge_id    = getenv("V2X_EDGE_ID")    ? getenv("V2X_EDGE_ID")    : "edge-001";
        std::cerr << "[config] file not found, using env vars" << std::endl;
        return true;
    }

    try {
        nlohmann::json j;
        f >> j;

        cfg.device_id            = j.value("device_id", "device-unknown");
        cfg.project_id           = j.value("project_id", "project-default");
        cfg.device_type          = j.value("device_type", "");
        cfg.vendor               = j.value("vendor", "");
        cfg.model                = j.value("model", "");
        cfg.firmware_ver         = j.value("firmware_ver", "");
        cfg.mqtt_broker          = j.value("mqtt_broker", "tcp://localhost:1883");
        cfg.edge_id              = j.value("edge_id", "edge-001");
        cfg.heartbeat_interval_s = j.value("heartbeat_interval_s", 10);
        cfg.metric_interval_s    = j.value("metric_interval_s", 30);
        cfg.cache_max_hours      = j.value("cache_max_hours", 1);
        cfg.cpu_warn_pct         = j.value("cpu_warn_pct", 85.0f);
        cfg.mem_warn_pct         = j.value("mem_warn_pct", 85.0f);
        cfg.disk_warn_pct        = j.value("disk_warn_pct", 80.0f);
        cfg.temp_warn_c          = j.value("temp_warn_c", 70.0f);

        return true;
    } catch (const std::exception& e) {
        std::cerr << "[config] parse error: " << e.what() << std::endl;
        return false;
    }
}
