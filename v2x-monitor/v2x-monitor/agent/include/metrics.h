#pragma once
#include "config.h"
#include "mqtt_client.h"
#include <string>
#include <map>

struct SystemMetrics {
    double cpu_usage_pct   = 0;
    double mem_usage_pct   = 0;
    double mem_total_mb    = 0;
    double mem_avail_mb    = 0;
    double disk_usage_pct  = 0;
    double disk_total_gb   = 0;
    double load_1min       = 0;
    double temperature_c   = -1;  // -1 表示不支持
    // 网口
    double net_rx_bps      = 0;
    double net_tx_bps      = 0;
    int    net_up          = 1;   // 1=up, 0=down
    // 关键进程
    int    proc_count      = 0;
};

class MetricsCollector {
public:
    MetricsCollector(const AgentConfig& cfg, MqttClient& mqtt)
        : cfg_(cfg), mqtt_(mqtt) {}

    void collect_and_report();

private:
    AgentConfig& cfg_;
    MqttClient&  mqtt_;
    SystemMetrics prev_{};
    bool          first_ = true;

    SystemMetrics collect();
    std::string   to_json(const SystemMetrics& m);
    double        read_cpu();
    double        read_temperature();
};
