// edge/edgehub — 边缘 MQTT 汇聚服务（Go）
// 职责：
//   - 订阅路侧 Agent 发来的 MQTT 消息
//   - 本地缓存（断网保护）
//   - 批量上报到云端 Collector（HTTP）

package main

import (
	"bytes"
	"context"
	"encoding/json"
	"fmt"
	"log"
	"net/http"
	"os"
	"os/signal"
	"sync"
	"syscall"
	"time"

	mqtt "github.com/eclipse/paho.mqtt.golang"
)

// ── 配置 ──────────────────────────────────────────────

type Config struct {
	MQTTBroker        string
	EdgeID            string
	CollectorEndpoint string
	BatchSize         int
	FlushIntervalMs   int
	CacheMaxItems     int
}

func loadConfig() Config {
	return Config{
		MQTTBroker:        envOrDefault("MQTT_BROKER", "tcp://localhost:1883"),
		EdgeID:            envOrDefault("EDGE_ID", "edge-001"),
		CollectorEndpoint: envOrDefault("COLLECTOR_ENDPOINT", "http://localhost:8090"),
		BatchSize:         100,
		FlushIntervalMs:   5000,
		CacheMaxItems:     100000,
	}
}

func envOrDefault(key, def string) string {
	if v := os.Getenv(key); v != "" {
		return v
	}
	return def
}

// ── 缓存队列（断网本地缓冲）────────────────────────────

type Cache struct {
	mu    sync.Mutex
	items []json.RawMessage
	max   int
}

func (c *Cache) Push(msg json.RawMessage) {
	c.mu.Lock()
	defer c.mu.Unlock()
	if len(c.items) >= c.max {
		// 满了丢最老的
		c.items = c.items[1:]
	}
	c.items = append(c.items, msg)
}

func (c *Cache) Drain(n int) []json.RawMessage {
	c.mu.Lock()
	defer c.mu.Unlock()
	if n > len(c.items) {
		n = len(c.items)
	}
	out := make([]json.RawMessage, n)
	copy(out, c.items[:n])
	c.items = c.items[n:]
	return out
}

func (c *Cache) Len() int {
	c.mu.Lock()
	defer c.mu.Unlock()
	return len(c.items)
}

// ── 上报到 Collector ──────────────────────────────────

type Uploader struct {
	endpoint string
	client   *http.Client
}

func (u *Uploader) Upload(topic string, msgs []json.RawMessage) error {
	if len(msgs) == 0 {
		return nil
	}
	body, _ := json.Marshal(map[string]any{
		"topic":   topic,
		"count":   len(msgs),
		"payload": msgs,
	})
	resp, err := u.client.Post(
		u.endpoint+"/api/v1/edge/batch",
		"application/json",
		bytes.NewReader(body),
	)
	if err != nil {
		return fmt.Errorf("http post: %w", err)
	}
	defer resp.Body.Close()
	if resp.StatusCode >= 400 {
		return fmt.Errorf("collector returned %d", resp.StatusCode)
	}
	return nil
}

// ── MQTT 订阅 ────────────────────────────────────────

// MQTT 主题约定
// v2x/{project_id}/{device_id}/heartbeat
// v2x/{project_id}/{device_id}/metrics
// v2x/{project_id}/{device_id}/alerts

type Hub struct {
	cfg      Config
	cache    *Cache
	uploader *Uploader
}

func (h *Hub) onMessage(_ mqtt.Client, msg mqtt.Message) {
	raw := make(json.RawMessage, len(msg.Payload()))
	copy(raw, msg.Payload())
	h.cache.Push(raw)
}

func (h *Hub) connectMQTT() (mqtt.Client, error) {
	opts := mqtt.NewClientOptions().
		AddBroker(h.cfg.MQTTBroker).
		SetClientID("edgehub-"+h.cfg.EdgeID).
		SetAutoReconnect(true).
		SetConnectRetry(true).
		SetConnectRetryInterval(5 * time.Second).
		SetOnConnectHandler(func(c mqtt.Client) {
			log.Printf("[mqtt] connected to %s", h.cfg.MQTTBroker)
			// 订阅所有项目/设备的数据
			token := c.Subscribe("v2x/#", 1, h.onMessage)
			token.Wait()
			if err := token.Error(); err != nil {
				log.Printf("[mqtt] subscribe error: %v", err)
			}
		}).
		SetConnectionLostHandler(func(_ mqtt.Client, err error) {
			log.Printf("[mqtt] connection lost: %v", err)
		})

	client := mqtt.NewClient(opts)
	token := client.Connect()
	token.Wait()
	return client, token.Error()
}

func (h *Hub) flushLoop(ctx context.Context) {
	ticker := time.NewTicker(time.Duration(h.cfg.FlushIntervalMs) * time.Millisecond)
	defer ticker.Stop()
	for {
		select {
		case <-ctx.Done():
			// 退出前尽力上报剩余缓存
			h.flush()
			return
		case <-ticker.C:
			h.flush()
		}
	}
}

func (h *Hub) flush() {
	for h.cache.Len() > 0 {
		batch := h.cache.Drain(h.cfg.BatchSize)
		if err := h.uploader.Upload("batch", batch); err != nil {
			log.Printf("[flush] upload error: %v, items requeued", err)
			for _, item := range batch {
				h.cache.Push(item)
			}
			return
		}
		log.Printf("[flush] uploaded %d items, cache remaining: %d", len(batch), h.cache.Len())
	}
}

// ── main ──────────────────────────────────────────────

func main() {
	cfg := loadConfig()

	hub := &Hub{
		cfg: cfg,
		cache: &Cache{
			max: cfg.CacheMaxItems,
		},
		uploader: &Uploader{
			endpoint: cfg.CollectorEndpoint,
			client:   &http.Client{Timeout: 10 * time.Second},
		},
	}

	client, err := hub.connectMQTT()
	if err != nil {
		log.Fatalf("failed to connect MQTT: %v", err)
	}
	defer client.Disconnect(500)

	ctx, cancel := context.WithCancel(context.Background())
	go hub.flushLoop(ctx)

	quit := make(chan os.Signal, 1)
	signal.Notify(quit, syscall.SIGINT, syscall.SIGTERM)
	<-quit
	log.Println("EdgeHub shutting down...")
	cancel()
}
