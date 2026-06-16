"""
edge/edge-alert/alert_engine.py
边缘告警引擎（Python）
职责：
  - 消费 MQTT metrics 消息
  - 应用阈值规则，生成边缘侧告警
  - 通过 HTTP 上报告警到云端 Collector
"""

import os
import json
import time
import uuid
import logging
import threading
import requests
import paho.mqtt.client as mqtt

logging.basicConfig(
    level=logging.INFO,
    format="%(asctime)s [%(levelname)s] %(message)s"
)
log = logging.getLogger("edge-alert")

# ── 配置 ──────────────────────────────────────────────

MQTT_BROKER        = os.getenv("MQTT_BROKER", "localhost")
MQTT_PORT          = int(os.getenv("MQTT_PORT", "1883"))
COLLECTOR_ENDPOINT = os.getenv("COLLECTOR_ENDPOINT", "http://localhost:8090")
EDGE_ID            = os.getenv("EDGE_ID", "edge-001")

# ── 告警规则（可从 Collector 动态拉取） ───────────────

DEFAULT_RULES = [
    {"metric": "cpu_usage_pct",  "op": ">=", "threshold": 90,  "level": "P1",
     "title": "CPU 使用率过高", "duration_s": 60},
    {"metric": "mem_usage_pct",  "op": ">=", "threshold": 90,  "level": "P1",
     "title": "内存使用率过高", "duration_s": 60},
    {"metric": "disk_usage_pct", "op": ">=", "threshold": 85,  "level": "P2",
     "title": "磁盘使用率过高", "duration_s": 300},
    {"metric": "temperature_c",  "op": ">=", "threshold": 75,  "level": "P1",
     "title": "设备温度过高",   "duration_s": 30},
]

# ── 告警状态（防重复） ────────────────────────────────

class AlertState:
    def __init__(self):
        self._lock = threading.Lock()
        # key: (device_id, rule_metric) -> {"firing": bool, "alert_id": str, "start_ts": float, "count": int}
        self._state: dict = {}

    def check(self, device_id: str, metric: str, value: float, rule: dict, ts_ms: int) -> dict | None:
        """
        返回需要发送的告警 dict，或 None
        规则：连续满足 duration_s 秒后首次触发，告警不重复发送
        """
        key = (device_id, metric)
        op  = rule["op"]
        thr = rule["threshold"]
        triggered = self._eval(value, op, thr)

        with self._lock:
            state = self._state.get(key, {"firing": False, "alert_id": None,
                                          "start_ts": None, "count": 0})
            if triggered:
                if state["start_ts"] is None:
                    state["start_ts"] = time.time()
                    state["count"]    = 1
                else:
                    state["count"] += 1

                duration_met = (time.time() - state["start_ts"]) >= rule["duration_s"]
                if duration_met and not state["firing"]:
                    # 首次触发
                    alert_id = str(uuid.uuid4())
                    state["firing"]   = True
                    state["alert_id"] = alert_id
                    self._state[key]  = state
                    return {
                        "alert_id":   alert_id,
                        "device_id":  device_id,
                        "level":      rule["level"],
                        "title":      rule["title"],
                        "description": f"{metric}={value:.1f} {op} {thr}",
                        "ts_ms":      ts_ms,
                    }
            else:
                # 恢复
                if state["firing"]:
                    log.info("[alert] RECOVER device=%s metric=%s", device_id, metric)
                state = {"firing": False, "alert_id": None, "start_ts": None, "count": 0}
            self._state[key] = state
        return None

    @staticmethod
    def _eval(value: float, op: str, threshold: float) -> bool:
        return {
            ">=": value >= threshold,
            ">":  value >  threshold,
            "<=": value <= threshold,
            "<":  value <  threshold,
            "==": value == threshold,
            "!=": value != threshold,
        }.get(op, False)


# ── MQTT → 告警引擎 ───────────────────────────────────

class EdgeAlertEngine:
    def __init__(self):
        self.alert_state = AlertState()
        self.rules = DEFAULT_RULES
        self.session = requests.Session()

    def on_message(self, _client, _userdata, msg):
        try:
            payload = json.loads(msg.payload)
        except json.JSONDecodeError:
            return

        # 只处理 metrics 消息
        if not msg.topic.endswith("/metrics"):
            return

        device_id = payload.get("device_id")
        kv        = payload.get("kv", {})
        ts_ms     = payload.get("ts_ms", int(time.time() * 1000))

        if not device_id:
            return

        for rule in self.rules:
            metric = rule["metric"]
            if metric not in kv:
                continue
            alert = self.alert_state.check(device_id, metric, kv[metric], rule, ts_ms)
            if alert:
                self._send_alert(alert, payload.get("project_id", "unknown"))

    def _send_alert(self, alert: dict, project_id: str):
        log.warning("[alert] FIRING device=%s level=%s title=%s",
                    alert["device_id"], alert["level"], alert["title"])
        url = f"{COLLECTOR_ENDPOINT}/api/v1/devices/{alert['device_id']}/alerts"
        alert["project_id"] = project_id
        try:
            resp = self.session.post(url, json=alert, timeout=5)
            if resp.status_code >= 400:
                log.error("[alert] upload failed status=%d", resp.status_code)
        except requests.RequestException as e:
            log.error("[alert] upload error: %s", e)

    def run(self):
        client = mqtt.Client(client_id=f"edge-alert-{EDGE_ID}")
        client.on_message = self.on_message

        client.connect(MQTT_BROKER, MQTT_PORT, keepalive=60)
        client.subscribe("v2x/#", qos=1)
        log.info("EdgeAlertEngine started, mqtt=%s:%d", MQTT_BROKER, MQTT_PORT)
        client.loop_forever()


if __name__ == "__main__":
    EdgeAlertEngine().run()
