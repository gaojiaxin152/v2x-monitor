<template>
  <div class="dashboard">
    <!-- KPI 卡片 -->
    <el-row :gutter="16" class="kpi-row">
      <el-col :span="6" v-for="kpi in kpis" :key="kpi.label">
        <el-card class="kpi-card" shadow="hover">
          <div class="kpi-value" :style="{ color: kpi.color }">{{ kpi.value }}</div>
          <div class="kpi-label">{{ kpi.label }}</div>
        </el-card>
      </el-col>
    </el-row>

    <!-- 在线率趋势 + 告警分布 -->
    <el-row :gutter="16" class="chart-row">
      <el-col :span="14">
        <el-card header="设备在线率趋势（近 1 小时）">
          <v-chart :option="onlineRateOption" style="height:280px" autoresize />
        </el-card>
      </el-col>
      <el-col :span="10">
        <el-card header="告警级别分布">
          <v-chart :option="alertDistOption" style="height:280px" autoresize />
        </el-card>
      </el-col>
    </el-row>

    <!-- P0/P1 活跃告警 -->
    <el-card header="活跃告警（P0 / P1）" class="alert-table-card">
      <el-table :data="activeAlerts" stripe border size="small">
        <el-table-column prop="level" label="级别" width="70">
          <template #default="{ row }">
            <el-tag :type="levelTagType(row.level)" size="small">{{ row.level }}</el-tag>
          </template>
        </el-table-column>
        <el-table-column prop="title"       label="标题"     min-width="200" />
        <el-table-column prop="device_id"   label="设备 ID"  width="160" />
        <el-table-column prop="start_time"  label="触发时间" width="160" />
        <el-table-column prop="status"      label="状态"     width="80">
          <template #default="{ row }">
            <el-tag :type="row.status === 'firing' ? 'danger' : 'info'" size="small">
              {{ row.status }}
            </el-tag>
          </template>
        </el-table-column>
        <el-table-column label="操作" width="120" fixed="right">
          <template #default="{ row }">
            <el-button size="small" @click="ackAlert(row)">确认</el-button>
          </template>
        </el-table-column>
      </el-table>
    </el-card>
  </div>
</template>

<script setup lang="ts">
import { ref, computed, onMounted, onUnmounted } from 'vue'
import VChart from 'vue-echarts'
import { use } from 'echarts/core'
import { LineChart, PieChart } from 'echarts/charts'
import { GridComponent, TooltipComponent, LegendComponent, TitleComponent } from 'echarts/components'
import { CanvasRenderer } from 'echarts/renderers'
import axios from 'axios'

use([LineChart, PieChart, GridComponent, TooltipComponent, LegendComponent, TitleComponent, CanvasRenderer])

// ── 模拟数据（联调时替换为真实 API）─────────────────────
const kpis = ref([
  { label: '设备总数',   value: '1,024',  color: '#409EFF' },
  { label: '在线设备',   value: '1,001',  color: '#67C23A' },
  { label: '活跃告警',   value: '3',      color: '#F56C6C' },
  { label: '今日在线率', value: '97.8%',  color: '#E6A23C' },
])

const activeAlerts = ref([
  { level: 'P0', title: '设备离线', device_id: 'device-rsu-003', start_time: '10:02:15', status: 'firing' },
  { level: 'P1', title: 'CPU 使用率过高', device_id: 'device-mec-001', start_time: '09:58:40', status: 'firing' },
  { level: 'P1', title: '磁盘使用率过高', device_id: 'device-cam-012', start_time: '09:30:00', status: 'ack' },
])

// ── 图表配置 ──────────────────────────────────────────

const hours = Array.from({ length: 12 }, (_, i) => {
  const d = new Date(); d.setMinutes(d.getMinutes() - (11 - i) * 5)
  return d.toTimeString().slice(0, 5)
})

const onlineRateOption = computed(() => ({
  tooltip: { trigger: 'axis' },
  grid: { left: 40, right: 20, top: 20, bottom: 30 },
  xAxis: { type: 'category', data: hours, axisLabel: { fontSize: 11 } },
  yAxis: { type: 'value', min: 90, max: 100, axisLabel: { formatter: '{value}%' } },
  series: [{
    name: '在线率',
    type: 'line',
    smooth: true,
    data: [98.2, 97.8, 98.5, 99.0, 98.1, 97.5, 98.8, 99.1, 97.9, 98.3, 97.8, 98.0],
    lineStyle: { color: '#409EFF', width: 2 },
    areaStyle: { color: 'rgba(64,158,255,0.12)' },
    symbol: 'none',
  }]
}))

const alertDistOption = computed(() => ({
  tooltip: { trigger: 'item' },
  legend: { bottom: 0 },
  series: [{
    type: 'pie',
    radius: ['40%', '70%'],
    center: ['50%', '45%'],
    data: [
      { value: 1, name: 'P0 紧急', itemStyle: { color: '#F56C6C' } },
      { value: 2, name: 'P1 严重', itemStyle: { color: '#E6A23C' } },
      { value: 5, name: 'P2 警告', itemStyle: { color: '#409EFF' } },
      { value: 12, name: 'P3 提示', itemStyle: { color: '#909399' } },
    ],
    label: { show: false },
  }]
}))

// ── 操作 ──────────────────────────────────────────────

function levelTagType(level: string) {
  return { P0: 'danger', P1: 'warning', P2: '', P3: 'info' }[level] ?? ''
}

async function ackAlert(row: any) {
  // TODO: 调用 /api/v1/alerts/{id}/ack
  row.status = 'ack'
}

// ── 定时刷新 ──────────────────────────────────────────

let timer: number
onMounted(() => { timer = window.setInterval(() => { /* fetchData() */ }, 30_000) })
onUnmounted(() => clearInterval(timer))
</script>

<style scoped>
.dashboard { padding: 16px; background: #f0f2f5; min-height: 100vh; }
.kpi-row   { margin-bottom: 16px; }
.chart-row { margin-bottom: 16px; }
.kpi-card  { text-align: center; padding: 8px; }
.kpi-value { font-size: 28px; font-weight: 700; margin-bottom: 4px; }
.kpi-label { font-size: 13px; color: #606266; }
.alert-table-card { margin-top: 0; }
</style>
