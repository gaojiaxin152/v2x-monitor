#pragma once
#include <string>
#include <vector>
#include <mutex>

struct MqttClientImpl;

class MqttClient {
public:
    explicit MqttClient(const std::string& client_id, const std::string& broker);
    ~MqttClient();

    bool connect();
    void disconnect();
    bool publish(const std::string& topic, const std::string& payload, int qos = 1);
    bool is_connected() const;

    // 本地缓存（断网时入队，重连后批量发送）
    void flush_cache();

private:
    std::string client_id_;
    std::string broker_;
    MqttClientImpl* impl_ = nullptr;

    std::mutex              cache_mu_;
    std::vector<std::pair<std::string,std::string>> cache_;  // {topic, payload}
    static constexpr size_t MAX_CACHE = 36000;  // ~1h @10s间隔
};
