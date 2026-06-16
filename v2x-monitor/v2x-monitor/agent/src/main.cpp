// agent/src/main.cpp
// 路侧 Agent 主入口
// 职责：心跳上报、系统指标采集、MQTT 上报、断网缓存

#include <iostream>
#include <thread>
#include <atomic>
#include <csignal>
#include <chrono>

#include "config.h"
#include "heartbeat.h"
#include "metrics.h"
#include "mqtt_client.h"

static std::atomic<bool> g_running{true};

void signal_handler(int) {
    std::cout << "[agent] received shutdown signal" << std::endl;
    g_running = false;
}

int main(int argc, char* argv[]) {
    std::signal(SIGINT,  signal_handler);
    std::signal(SIGTERM, signal_handler);

    // 加载配置
    std::string cfg_path = "/etc/v2x-agent/agent.json";
    if (argc > 1) cfg_path = argv[1];

    AgentConfig cfg;
    if (!load_config(cfg_path, cfg)) {
        std::cerr << "[agent] failed to load config: " << cfg_path << std::endl;
        return 1;
    }

    std::cout << "[agent] starting device_id=" << cfg.device_id
              << " project=" << cfg.project_id << std::endl;

    // 初始化 MQTT 客户端
    MqttClient mqtt(cfg.device_id, cfg.mqtt_broker);
    if (!mqtt.connect()) {
        std::cerr << "[agent] failed to connect MQTT broker: " << cfg.mqtt_broker << std::endl;
        // 不退出，使用本地缓存模式
    }

    HeartbeatReporter heartbeat(cfg, mqtt);
    MetricsCollector  metrics(cfg, mqtt);

    // 心跳线程
    std::thread heartbeat_thread([&]() {
        while (g_running) {
            heartbeat.report();
            std::this_thread::sleep_for(
                std::chrono::seconds(cfg.heartbeat_interval_s));
        }
    });

    // 指标采集线程
    std::thread metrics_thread([&]() {
        while (g_running) {
            metrics.collect_and_report();
            std::this_thread::sleep_for(
                std::chrono::seconds(cfg.metric_interval_s));
        }
    });

    // 主线程等待退出信号
    while (g_running) {
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }

    std::cout << "[agent] shutting down..." << std::endl;
    heartbeat_thread.join();
    metrics_thread.join();
    mqtt.disconnect();
    std::cout << "[agent] bye." << std::endl;
    return 0;
}
