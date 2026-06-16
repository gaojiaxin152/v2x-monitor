#pragma once
#include <string>

struct AgentConfig {
    std::string device_id;
    std::string project_id;
    std::string device_type;   // camera|radar_mm|radar_lidar|rsu|mec|switch
    std::string vendor;
    std::string model;
    std::string firmware_ver;
    std::string mqtt_broker;   // tcp://host:1883
    std::string edge_id;

    int heartbeat_interval_s = 10;
    int metric_interval_s    = 30;
    int cache_max_hours      = 1;

    // 阈值（本地告警用）
    float cpu_warn_pct  = 85.0f;
    float mem_warn_pct  = 85.0f;
    float disk_warn_pct = 80.0f;
    float temp_warn_c   = 70.0f;
};

bool load_config(const std::string& path, AgentConfig& cfg);
