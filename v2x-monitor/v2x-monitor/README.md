# 车路云一体化全链路监测系统

> 版本：v0.1 | 状态：MVP 开发中

端-边-云三层架构的全链路监测平台，覆盖路侧设备、边缘节点、云端服务的状态采集、告警、工单闭环。

## 架构概览

```
路侧（Agent C++）→ 边缘（EdgeHub Go）→ 云端（Collector + 告警引擎 + 大屏）
```

## 目录结构

```
v2x-monitor/
├── agent/              # 路侧 C++ 探针
├── edge/               # 边缘服务（Go/Python）
│   ├── edgehub/        # MQTT 汇聚上报
│   ├── adapter-gateway/ # 协议适配网关
│   └── edge-alert/     # 边缘告警
├── cloud/              # 云端服务（Go/Java）
│   ├── collector/      # 数据接入服务
│   ├── alert-engine/   # 告警规则引擎
│   ├── device-manager/ # 设备管理
│   └── web-api/        # 运营管理 REST API
├── frontend/           # Vue3 监控大屏
├── proto/              # Protobuf 数据协议定义
├── deploy/             # 部署配置
│   ├── docker/         # Docker Compose（本地开发）
│   ├── k8s/            # Kubernetes 清单（生产）
│   └── scripts/        # 初始化/运维脚本
└── docs/               # 技术文档
```

## 快速开始（本地开发）

### 前置依赖

- Docker & Docker Compose ≥ 2.0
- Go ≥ 1.21
- Node.js ≥ 18
- CMake ≥ 3.20（编译 Agent）

### 一键启动中间件

```bash
cd deploy/docker
docker compose up -d
```

启动后可用服务：

| 服务 | 地址 |
|------|------|
| Kafka UI | http://localhost:8080 |
| TDengine Web | http://localhost:6041 |
| Redis | localhost:6379 |
| MySQL | localhost:3306 |
| MQTT Broker | localhost:1883 |

### 启动各服务

```bash
# 云端 Collector
cd cloud/collector && go run ./cmd/collector

# 边缘 EdgeHub
cd edge/edgehub && go run ./cmd/edgehub

# 前端大屏
cd frontend && npm install && npm run dev

# Agent（需 Linux 环境）
cd agent && cmake -B build && cmake --build build
```

## MVP V1 验收标准

- [ ] ≥ 1000 设备稳定接入 7 天
- [ ] Agent 内存 ≤ 50MB，CPU ≤ 1%
- [ ] 故障发现时延 P95 ≤ 30s
- [ ] 告警送达 IM/工单 P95 ≤ 10s

## 里程碑

| 阶段 | 目标 | 周期 |
|------|------|------|
| V1 MVP | 设备状态 + 基础告警 + 大屏总览 | 4-6 周 |
| V2 完善 | 链路监测 + 业务追踪 + 告警闭环 | +6-10 周 |
| V3 智能 | AIOps + 自愈 + 预测 | +10 周以上 |

## 贡献指南

请参考 [docs/CONTRIBUTING.md](docs/CONTRIBUTING.md)

## License

Private — 仅限内部使用
