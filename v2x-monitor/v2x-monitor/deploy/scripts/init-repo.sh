#!/bin/bash
# deploy/scripts/init-repo.sh
# 初始化本地 Git 仓库并推送到 GitHub
# 用法: bash deploy/scripts/init-repo.sh <github-remote-url>
# 示例: bash deploy/scripts/init-repo.sh git@github.com:your-org/v2x-monitor.git

set -e

REMOTE_URL="${1}"
ROOT_DIR="$(cd "$(dirname "$0")/../.." && pwd)"

echo "====================================="
echo "  车路云全链路监测系统 — 仓库初始化"
echo "====================================="
echo "项目根目录: $ROOT_DIR"

cd "$ROOT_DIR"

# 初始化 Git
if [ ! -d ".git" ]; then
  git init
  echo "✅ git init 完成"
else
  echo "ℹ️  已有 .git，跳过 init"
fi

# 首次 commit
git add -A
git commit -m "feat: 初始化车路云全链路监测系统 MVP v0.1

包含:
- Agent (C++ Linux 路侧探针)
- EdgeHub (Go MQTT 汇聚服务)
- EdgeAlert (Python 边缘告警引擎)
- Collector (Go 云端数据接入)
- Frontend (Vue3 监控大屏)
- Protobuf 协议定义
- Docker Compose 本地开发环境
- K8s 部署清单
- GitHub Actions CI" || echo "ℹ️  无变更，跳过 commit"

# 推送
if [ -n "$REMOTE_URL" ]; then
  git remote remove origin 2>/dev/null || true
  git remote add origin "$REMOTE_URL"
  git branch -M main
  git push -u origin main
  echo "✅ 已推送到 $REMOTE_URL"
else
  echo ""
  echo "⚠️  未提供远端 URL，仅完成本地 commit。"
  echo "    推送命令:"
  echo "    git remote add origin <your-github-url>"
  echo "    git branch -M main"
  echo "    git push -u origin main"
fi

echo ""
echo "====================================="
echo "  完成！本地查看:"
echo "  git log --oneline"
echo "====================================="
