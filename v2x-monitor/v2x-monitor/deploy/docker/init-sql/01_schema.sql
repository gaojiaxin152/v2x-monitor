-- 车路云全链路监测系统 — 初始化 DDL
-- 执行环境: MySQL 8.0

CREATE DATABASE IF NOT EXISTS v2x_monitor DEFAULT CHARACTER SET utf8mb4;
USE v2x_monitor;

-- ── 设备表 ────────────────────────────────────────────
CREATE TABLE IF NOT EXISTS devices (
  id           BIGINT       NOT NULL AUTO_INCREMENT PRIMARY KEY,
  device_id    VARCHAR(64)  NOT NULL UNIQUE COMMENT '设备唯一 ID',
  project_id   VARCHAR(64)  NOT NULL COMMENT '所属项目',
  device_type  VARCHAR(32)  NOT NULL COMMENT 'camera|radar_mm|radar_lidar|rsu|mec|switch|obu',
  vendor       VARCHAR(64)  COMMENT '厂商',
  model        VARCHAR(64)  COMMENT '型号',
  firmware_ver VARCHAR(32)  COMMENT '固件版本',
  ip_addr      VARCHAR(45)  COMMENT 'IPv4/IPv6',
  mac_addr     VARCHAR(17)  COMMENT 'MAC 地址',
  location_name VARCHAR(128) COMMENT '路口/路段名',
  latitude     DECIMAL(10,7),
  longitude    DECIMAL(10,7),
  status       VARCHAR(16)  NOT NULL DEFAULT 'offline' COMMENT 'online|offline|degraded',
  last_heartbeat_at DATETIME(3) COMMENT '最近心跳时刻',
  agent_version VARCHAR(32),
  created_at   DATETIME(3)  NOT NULL DEFAULT CURRENT_TIMESTAMP(3),
  updated_at   DATETIME(3)  NOT NULL DEFAULT CURRENT_TIMESTAMP(3) ON UPDATE CURRENT_TIMESTAMP(3),
  INDEX idx_project (project_id),
  INDEX idx_status  (status),
  INDEX idx_type    (device_type)
) ENGINE=InnoDB COMMENT='路侧/边缘设备注册表';

-- ── 告警表 ────────────────────────────────────────────
CREATE TABLE IF NOT EXISTS alerts (
  id           BIGINT       NOT NULL AUTO_INCREMENT PRIMARY KEY,
  alert_id     VARCHAR(64)  NOT NULL UNIQUE,
  project_id   VARCHAR(64)  NOT NULL,
  target_id    VARCHAR(64)  NOT NULL COMMENT '关联设备/链路/服务 ID',
  target_type  VARCHAR(16)  NOT NULL COMMENT 'device|link|service',
  level        TINYINT      NOT NULL COMMENT '0=P0,1=P1,2=P2,3=P3',
  status       VARCHAR(16)  NOT NULL DEFAULT 'firing' COMMENT 'firing|ack|closed',
  rule_id      VARCHAR(64)  COMMENT '触发规则 ID',
  title        VARCHAR(256) NOT NULL,
  description  TEXT,
  root_cause   VARCHAR(128) COMMENT '根因标签',
  assignee     VARCHAR(64)  COMMENT '处置人',
  ticket_id    VARCHAR(64)  COMMENT '工单 ID',
  start_ts     DATETIME(3)  NOT NULL,
  end_ts       DATETIME(3),
  ack_at       DATETIME(3),
  closed_at    DATETIME(3),
  created_at   DATETIME(3)  NOT NULL DEFAULT CURRENT_TIMESTAMP(3),
  updated_at   DATETIME(3)  NOT NULL DEFAULT CURRENT_TIMESTAMP(3) ON UPDATE CURRENT_TIMESTAMP(3),
  INDEX idx_project_status (project_id, status),
  INDEX idx_target   (target_id),
  INDEX idx_level    (level),
  INDEX idx_start_ts (start_ts)
) ENGINE=InnoDB COMMENT='告警记录表';

-- ── 告警规则表 ────────────────────────────────────────
CREATE TABLE IF NOT EXISTS alert_rules (
  id           BIGINT       NOT NULL AUTO_INCREMENT PRIMARY KEY,
  rule_id      VARCHAR(64)  NOT NULL UNIQUE,
  project_id   VARCHAR(64)  NOT NULL,
  name         VARCHAR(128) NOT NULL,
  description  TEXT,
  metric_name  VARCHAR(128) NOT NULL COMMENT '监控的指标名',
  condition    VARCHAR(32)  NOT NULL COMMENT '>|<|>=|<=|==|!=',
  threshold    DOUBLE       NOT NULL,
  duration_s   INT          NOT NULL DEFAULT 30 COMMENT '持续时长(秒)才告警',
  level        TINYINT      NOT NULL DEFAULT 1,
  enabled      TINYINT(1)   NOT NULL DEFAULT 1,
  device_type  VARCHAR(32)  COMMENT '适用的设备类型，NULL 表示全部',
  created_at   DATETIME(3)  NOT NULL DEFAULT CURRENT_TIMESTAMP(3),
  updated_at   DATETIME(3)  NOT NULL DEFAULT CURRENT_TIMESTAMP(3) ON UPDATE CURRENT_TIMESTAMP(3),
  INDEX idx_project_enabled (project_id, enabled)
) ENGINE=InnoDB COMMENT='告警规则配置';

-- ── 项目表 ────────────────────────────────────────────
CREATE TABLE IF NOT EXISTS projects (
  id           BIGINT       NOT NULL AUTO_INCREMENT PRIMARY KEY,
  project_id   VARCHAR(64)  NOT NULL UNIQUE,
  name         VARCHAR(128) NOT NULL,
  description  TEXT,
  region       VARCHAR(64)  COMMENT '所在区域',
  dingtalk_webhook VARCHAR(512) COMMENT '钉钉告警 Webhook',
  feishu_webhook   VARCHAR(512) COMMENT '飞书告警 Webhook',
  created_at   DATETIME(3)  NOT NULL DEFAULT CURRENT_TIMESTAMP(3),
  updated_at   DATETIME(3)  NOT NULL DEFAULT CURRENT_TIMESTAMP(3) ON UPDATE CURRENT_TIMESTAMP(3)
) ENGINE=InnoDB COMMENT='项目配置表';

-- ── 预置默认规则 ──────────────────────────────────────
INSERT INTO alert_rules (rule_id, project_id, name, metric_name, condition, threshold, duration_s, level) VALUES
  ('rule-cpu-high',    '*', 'CPU 使用率过高',     'cpu_usage_pct',    '>=', 90,  60, 1),
  ('rule-mem-high',    '*', '内存使用率过高',      'mem_usage_pct',    '>=', 90,  60, 1),
  ('rule-disk-high',   '*', '磁盘使用率过高',      'disk_usage_pct',   '>=', 85, 300, 2),
  ('rule-temp-high',   '*', '设备温度过高',        'temperature_c',    '>=', 75,  30, 1),
  ('rule-offline',     '*', '设备离线',           'heartbeat_online',  '==',  0,  30, 0),
  ('rule-loss-warn',   '*', '丢包率警告',          'packet_loss_pct',  '>=',  1,  60, 2),
  ('rule-loss-crit',   '*', '丢包率严重',          'packet_loss_pct',  '>=',  5,  30, 1),
  ('rule-latency-warn','*', '延迟警告',            'latency_p50_ms',   '>=', 50,  60, 2),
  ('rule-latency-crit','*', '延迟严重',            'latency_p50_ms',   '>=',200,  30, 1)
ON DUPLICATE KEY UPDATE updated_at = NOW(3);
