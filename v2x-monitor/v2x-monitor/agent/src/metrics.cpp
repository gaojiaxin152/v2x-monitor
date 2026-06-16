#include "metrics.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <chrono>
#include <thread>
#include <nlohmann/json.hpp>

// ── CPU 使用率（两次采样差值）─────────────────────────

struct CpuStat {
    long long user=0, nice=0, system=0, idle=0, iowait=0, irq=0, softirq=0;
};

static CpuStat read_cpu_stat() {
    CpuStat s;
    std::ifstream f("/proc/stat");
    std::string line;
    while (std::getline(f, line)) {
        if (line.rfind("cpu ", 0) == 0) {
            std::istringstream ss(line.substr(4));
            ss >> s.user >> s.nice >> s.system >> s.idle >> s.iowait >> s.irq >> s.softirq;
            break;
        }
    }
    return s;
}

double MetricsCollector::read_cpu() {
    auto a = read_cpu_stat();
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    auto b = read_cpu_stat();

    long long idle_a  = a.idle + a.iowait;
    long long idle_b  = b.idle + b.iowait;
    long long total_a = a.user + a.nice + a.system + a.idle + a.iowait + a.irq + a.softirq;
    long long total_b = b.user + b.nice + b.system + b.idle + b.iowait + b.irq + b.softirq;

    long long d_total = total_b - total_a;
    long long d_idle  = idle_b  - idle_a;
    if (d_total == 0) return 0;
    return 100.0 * (d_total - d_idle) / d_total;
}

// ── 内存 (/proc/meminfo) ──────────────────────────────

static void read_meminfo(double& total_mb, double& avail_mb, double& usage_pct) {
    std::ifstream f("/proc/meminfo");
    long long total = 0, avail = 0;
    std::string key;
    long long val;
    std::string unit;
    while (f >> key >> val >> unit) {
        if (key == "MemTotal:") total = val;
        if (key == "MemAvailable:") avail = val;
    }
    total_mb   = total / 1024.0;
    avail_mb   = avail / 1024.0;
    usage_pct  = total > 0 ? 100.0 * (total - avail) / total : 0;
}

// ── 磁盘 (statvfs) ────────────────────────────────────

#include <sys/statvfs.h>
static void read_disk(double& total_gb, double& usage_pct) {
    struct statvfs st{};
    if (statvfs("/", &st) == 0) {
        long long total = (long long)st.f_blocks * st.f_frsize;
        long long free_ = (long long)st.f_bfree  * st.f_frsize;
        total_gb  = total / 1e9;
        usage_pct = total > 0 ? 100.0 * (total - free_) / total : 0;
    }
}

// ── 温度 (/sys/class/thermal) ─────────────────────────

double MetricsCollector::read_temperature() {
    // 尝试多个常见路径
    const char* paths[] = {
        "/sys/class/thermal/thermal_zone0/temp",
        "/sys/class/thermal/thermal_zone1/temp",
        nullptr
    };
    for (int i = 0; paths[i]; ++i) {
        std::ifstream f(paths[i]);
        if (f) {
            long val; f >> val;
            return val / 1000.0;  // 单位 milli-celsius
        }
    }
    return -1;
}

// ── 负载 (/proc/loadavg) ──────────────────────────────

static double read_loadavg() {
    std::ifstream f("/proc/loadavg");
    double load1; f >> load1;
    return load1;
}

// ── 采集汇总 ──────────────────────────────────────────

SystemMetrics MetricsCollector::collect() {
    SystemMetrics m;
    m.cpu_usage_pct  = read_cpu();
    m.temperature_c  = read_temperature();
    m.load_1min      = read_loadavg();
    read_meminfo(m.mem_total_mb, m.mem_avail_mb, m.mem_usage_pct);
    read_disk(m.disk_total_gb, m.disk_usage_pct);
    return m;
}

// ── JSON 序列化 ───────────────────────────────────────

std::string MetricsCollector::to_json(const SystemMetrics& m) {
    using nlohmann::json;
    auto ts_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    json j = {
        {"device_id",   cfg_.device_id},
        {"project_id",  cfg_.project_id},
        {"ts_ms",       ts_ms},
        {"type",        "resource"},
        {"agent_version", "0.1.0"},
        {"edge_id",     cfg_.edge_id},
        {"kv", {
            {"cpu_usage_pct",  m.cpu_usage_pct},
            {"mem_usage_pct",  m.mem_usage_pct},
            {"mem_total_mb",   m.mem_total_mb},
            {"mem_avail_mb",   m.mem_avail_mb},
            {"disk_usage_pct", m.disk_usage_pct},
            {"disk_total_gb",  m.disk_total_gb},
            {"load_1min",      m.load_1min},
            {"temperature_c",  m.temperature_c},
        }}
    };
    return j.dump();
}

// ── 上报 ──────────────────────────────────────────────

void MetricsCollector::collect_and_report() {
    SystemMetrics m = collect();
    std::string payload = to_json(m);
    std::string topic = "v2x/" + cfg_.project_id + "/" + cfg_.device_id + "/metrics";
    mqtt_.publish(topic, payload);
    std::cout << "[metrics] cpu=" << m.cpu_usage_pct
              << "% mem=" << m.mem_usage_pct
              << "% disk=" << m.disk_usage_pct
              << "% temp=" << m.temperature_c << "C" << std::endl;
}
