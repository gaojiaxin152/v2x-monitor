#include "mqtt_client.h"
#include <mosquitto.h>
#include <iostream>

struct MqttClientImpl {
    struct mosquitto* mosq = nullptr;
    bool connected = false;
};

MqttClient::MqttClient(const std::string& client_id, const std::string& broker)
    : client_id_(client_id), broker_(broker) {
    mosquitto_lib_init();
    impl_ = new MqttClientImpl();
    impl_->mosq = mosquitto_new(client_id_.c_str(), true, this);
}

MqttClient::~MqttClient() {
    if (impl_) {
        if (impl_->mosq) mosquitto_destroy(impl_->mosq);
        delete impl_;
    }
    mosquitto_lib_cleanup();
}

static void on_connect_cb(struct mosquitto*, void* obj, int rc) {
    auto* self = static_cast<MqttClient*>(obj);
    if (rc == 0) {
        std::cout << "[mqtt] connected" << std::endl;
        self->flush_cache();
    } else {
        std::cerr << "[mqtt] connect failed rc=" << rc << std::endl;
    }
}

static void on_disconnect_cb(struct mosquitto*, void*, int) {
    std::cerr << "[mqtt] disconnected, will auto-reconnect" << std::endl;
}

bool MqttClient::connect() {
    if (!impl_->mosq) return false;
    mosquitto_connect_callback_set(impl_->mosq, on_connect_cb);
    mosquitto_disconnect_callback_set(impl_->mosq, on_disconnect_cb);

    // 解析 broker URL: tcp://host:port
    std::string host = broker_;
    int port = 1883;
    if (host.rfind("tcp://", 0) == 0) host = host.substr(6);
    auto colon = host.rfind(':');
    if (colon != std::string::npos) {
        port = std::stoi(host.substr(colon + 1));
        host = host.substr(0, colon);
    }

    int rc = mosquitto_connect_async(impl_->mosq, host.c_str(), port, 60);
    if (rc != MOSQ_ERR_SUCCESS) {
        std::cerr << "[mqtt] connect_async error: " << mosquitto_strerror(rc) << std::endl;
        return false;
    }
    mosquitto_loop_start(impl_->mosq);
    return true;
}

void MqttClient::disconnect() {
    if (impl_->mosq) {
        mosquitto_loop_stop(impl_->mosq, true);
        mosquitto_disconnect(impl_->mosq);
    }
}

bool MqttClient::is_connected() const {
    return impl_ && impl_->connected;
}

bool MqttClient::publish(const std::string& topic, const std::string& payload, int qos) {
    if (!impl_->mosq || !impl_->connected) {
        // 缓存
        std::lock_guard<std::mutex> lock(cache_mu_);
        if (cache_.size() < MAX_CACHE) {
            cache_.push_back({topic, payload});
        }
        return false;
    }
    int rc = mosquitto_publish(impl_->mosq, nullptr,
                               topic.c_str(),
                               static_cast<int>(payload.size()),
                               payload.data(),
                               qos, false);
    return rc == MOSQ_ERR_SUCCESS;
}

void MqttClient::flush_cache() {
    std::lock_guard<std::mutex> lock(cache_mu_);
    size_t sent = 0;
    for (auto& [t, p] : cache_) {
        mosquitto_publish(impl_->mosq, nullptr,
                          t.c_str(), static_cast<int>(p.size()), p.data(), 1, false);
        ++sent;
    }
    if (sent > 0) {
        std::cout << "[mqtt] flushed " << sent << " cached messages" << std::endl;
    }
    cache_.clear();
}
