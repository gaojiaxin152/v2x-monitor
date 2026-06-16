// cloud/collector — 数据接入服务（Go）
// 职责: 接收 Agent/EdgeHub 上报的指标、心跳、告警，写入 Kafka

package main

import (
	"context"
	"encoding/json"
	"log"
	"net/http"
	"os"
	"os/signal"
	"syscall"
	"time"

	"github.com/IBM/sarama"
	"github.com/gin-gonic/gin"
)

// ── 配置 ──────────────────────────────────────────────

type Config struct {
	ListenAddr    string
	KafkaBrokers  []string
	TopicMetrics  string
	TopicAlerts   string
	TopicHeartbeat string
}

func loadConfig() Config {
	brokers := os.Getenv("KAFKA_BROKERS")
	if brokers == "" {
		brokers = "localhost:9092"
	}
	return Config{
		ListenAddr:     envOrDefault("LISTEN_ADDR", ":8090"),
		KafkaBrokers:   []string{brokers},
		TopicMetrics:   "v2x.metrics",
		TopicAlerts:    "v2x.alerts",
		TopicHeartbeat: "v2x.heartbeat",
	}
}

func envOrDefault(key, def string) string {
	if v := os.Getenv(key); v != "" {
		return v
	}
	return def
}

// ── Kafka Producer ────────────────────────────────────

type Producer struct {
	p sarama.SyncProducer
}

func NewProducer(brokers []string) (*Producer, error) {
	cfg := sarama.NewConfig()
	cfg.Producer.Return.Successes = true
	cfg.Producer.RequiredAcks = sarama.WaitForLocal
	cfg.Producer.Retry.Max = 3
	p, err := sarama.NewSyncProducer(brokers, cfg)
	if err != nil {
		return nil, err
	}
	return &Producer{p: p}, nil
}

func (p *Producer) Send(topic string, key string, payload any) error {
	b, err := json.Marshal(payload)
	if err != nil {
		return err
	}
	msg := &sarama.ProducerMessage{
		Topic: topic,
		Key:   sarama.StringEncoder(key),
		Value: sarama.ByteEncoder(b),
	}
	_, _, err = p.p.SendMessage(msg)
	return err
}

func (p *Producer) Close() { _ = p.p.Close() }

// ── HTTP 请求/响应 DTO ────────────────────────────────

type HeartbeatRequest struct {
	DeviceID    string `json:"device_id" binding:"required"`
	ProjectID   string `json:"project_id" binding:"required"`
	TsMs        int64  `json:"ts_ms"`
	AgentStatus string `json:"agent_status"`
}

type MetricReportRequest struct {
	DeviceID     string             `json:"device_id" binding:"required"`
	ProjectID    string             `json:"project_id" binding:"required"`
	TsMs         int64              `json:"ts_ms"`
	Type         string             `json:"type"` // heartbeat|resource|network|business
	KV           map[string]float64 `json:"kv"`
	AgentVersion string             `json:"agent_version"`
	EdgeID       string             `json:"edge_id"`
}

type AlertRequest struct {
	AlertID     string `json:"alert_id" binding:"required"`
	DeviceID    string `json:"device_id" binding:"required"`
	ProjectID   string `json:"project_id" binding:"required"`
	Level       string `json:"level"` // P0|P1|P2|P3
	Title       string `json:"title"`
	Description string `json:"description"`
	TsMs        int64  `json:"ts_ms"`
}

type DeviceRegisterRequest struct {
	DeviceID     string  `json:"device_id" binding:"required"`
	ProjectID    string  `json:"project_id" binding:"required"`
	DeviceType   string  `json:"device_type"`
	Vendor       string  `json:"vendor"`
	Model        string  `json:"model"`
	FirmwareVer  string  `json:"firmware_ver"`
	IPAddr       string  `json:"ip_addr"`
	MACAddr      string  `json:"mac_addr"`
	LocationName string  `json:"location_name"`
	Latitude     float64 `json:"latitude"`
	Longitude    float64 `json:"longitude"`
	AgentVersion string  `json:"agent_version"`
}

// ── Handlers ──────────────────────────────────────────

type Handler struct {
	producer *Producer
	cfg      Config
}

func (h *Handler) Register(c *gin.Context) {
	var req DeviceRegisterRequest
	if err := c.ShouldBindJSON(&req); err != nil {
		c.JSON(http.StatusBadRequest, gin.H{"error": err.Error()})
		return
	}
	// TODO: 持久化到 MySQL (device-manager 服务负责)
	log.Printf("[register] device=%s type=%s project=%s", req.DeviceID, req.DeviceType, req.ProjectID)
	c.JSON(http.StatusOK, gin.H{
		"success":   true,
		"device_id": req.DeviceID,
		"config": gin.H{
			"heartbeat_interval_s": 10,
			"metric_interval_s":    30,
		},
	})
}

func (h *Handler) Heartbeat(c *gin.Context) {
	deviceID := c.Param("id")
	var req HeartbeatRequest
	if err := c.ShouldBindJSON(&req); err != nil {
		c.JSON(http.StatusBadRequest, gin.H{"error": err.Error()})
		return
	}
	req.DeviceID = deviceID
	if req.TsMs == 0 {
		req.TsMs = time.Now().UnixMilli()
	}
	if err := h.producer.Send(h.cfg.TopicHeartbeat, deviceID, req); err != nil {
		log.Printf("[heartbeat] kafka error: %v", err)
		c.JSON(http.StatusInternalServerError, gin.H{"error": "kafka write failed"})
		return
	}
	c.JSON(http.StatusOK, gin.H{"config_changed": false})
}

func (h *Handler) Metrics(c *gin.Context) {
	deviceID := c.Param("id")
	var req MetricReportRequest
	if err := c.ShouldBindJSON(&req); err != nil {
		c.JSON(http.StatusBadRequest, gin.H{"error": err.Error()})
		return
	}
	req.DeviceID = deviceID
	if req.TsMs == 0 {
		req.TsMs = time.Now().UnixMilli()
	}
	if err := h.producer.Send(h.cfg.TopicMetrics, deviceID, req); err != nil {
		log.Printf("[metrics] kafka error: %v", err)
		c.JSON(http.StatusInternalServerError, gin.H{"error": "kafka write failed"})
		return
	}
	c.JSON(http.StatusOK, gin.H{"success": true})
}

func (h *Handler) Alert(c *gin.Context) {
	deviceID := c.Param("id")
	var req AlertRequest
	if err := c.ShouldBindJSON(&req); err != nil {
		c.JSON(http.StatusBadRequest, gin.H{"error": err.Error()})
		return
	}
	req.DeviceID = deviceID
	if req.TsMs == 0 {
		req.TsMs = time.Now().UnixMilli()
	}
	if err := h.producer.Send(h.cfg.TopicAlerts, req.AlertID, req); err != nil {
		log.Printf("[alert] kafka error: %v", err)
		c.JSON(http.StatusInternalServerError, gin.H{"error": "kafka write failed"})
		return
	}
	c.JSON(http.StatusOK, gin.H{"success": true})
}

func (h *Handler) Health(c *gin.Context) {
	c.JSON(http.StatusOK, gin.H{"status": "ok", "ts": time.Now().UnixMilli()})
}

// ── 路由注册 ──────────────────────────────────────────

func setupRouter(h *Handler) *gin.Engine {
	r := gin.New()
	r.Use(gin.Logger(), gin.Recovery())

	v1 := r.Group("/api/v1")
	{
		v1.GET("/health", h.Health)
		v1.POST("/devices/register", h.Register)
		v1.POST("/devices/:id/heartbeat", h.Heartbeat)
		v1.POST("/devices/:id/metrics", h.Metrics)
		v1.POST("/devices/:id/alerts", h.Alert)
	}
	return r
}

// ── main ──────────────────────────────────────────────

func main() {
	cfg := loadConfig()

	producer, err := NewProducer(cfg.KafkaBrokers)
	if err != nil {
		log.Fatalf("failed to create kafka producer: %v", err)
	}
	defer producer.Close()

	h := &Handler{producer: producer, cfg: cfg}
	router := setupRouter(h)

	srv := &http.Server{
		Addr:         cfg.ListenAddr,
		Handler:      router,
		ReadTimeout:  5 * time.Second,
		WriteTimeout: 10 * time.Second,
	}

	go func() {
		log.Printf("Collector listening on %s", cfg.ListenAddr)
		if err := srv.ListenAndServe(); err != nil && err != http.ErrServerClosed {
			log.Fatalf("listen error: %v", err)
		}
	}()

	quit := make(chan os.Signal, 1)
	signal.Notify(quit, syscall.SIGINT, syscall.SIGTERM)
	<-quit
	log.Println("Shutting down...")

	ctx, cancel := context.WithTimeout(context.Background(), 5*time.Second)
	defer cancel()
	_ = srv.Shutdown(ctx)
}
