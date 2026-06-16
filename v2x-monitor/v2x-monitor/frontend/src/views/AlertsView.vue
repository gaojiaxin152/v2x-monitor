<template>
  <div style="padding:24px">
    <el-card header="告警记录">
      <el-form inline style="margin-bottom:12px">
        <el-form-item label="级别">
          <el-select v-model="filterLevel" clearable placeholder="全部" style="width:100px">
            <el-option label="P0" value="P0" />
            <el-option label="P1" value="P1" />
            <el-option label="P2" value="P2" />
            <el-option label="P3" value="P3" />
          </el-select>
        </el-form-item>
        <el-form-item label="状态">
          <el-select v-model="filterStatus" clearable placeholder="全部" style="width:100px">
            <el-option label="firing" value="firing" />
            <el-option label="ack"    value="ack" />
            <el-option label="closed" value="closed" />
          </el-select>
        </el-form-item>
        <el-form-item>
          <el-button type="primary" @click="load">查询</el-button>
        </el-form-item>
      </el-form>

      <el-table :data="filtered" stripe border size="small">
        <el-table-column prop="alert_id"   label="告警 ID"  width="280" />
        <el-table-column prop="level"      label="级别"     width="60">
          <template #default="{ row }">
            <el-tag :type="tagType(row.level)" size="small">{{ row.level }}</el-tag>
          </template>
        </el-table-column>
        <el-table-column prop="title"      label="标题"     min-width="200" />
        <el-table-column prop="device_id"  label="设备"     width="150" />
        <el-table-column prop="start_time" label="触发时间" width="160" />
        <el-table-column prop="status"     label="状态"     width="80" />
        <el-table-column prop="assignee"   label="处置人"   width="100" />
      </el-table>
    </el-card>
  </div>
</template>

<script setup lang="ts">
import { ref, computed } from 'vue'

const filterLevel  = ref('')
const filterStatus = ref('')

const alerts = ref([
  { alert_id: '7f3a...', level: 'P0', title: '设备离线', device_id: 'device-rsu-003',
    start_time: '10:02:15', status: 'firing', assignee: '' },
  { alert_id: '2b1c...', level: 'P1', title: 'CPU 使用率过高', device_id: 'device-mec-001',
    start_time: '09:58:40', status: 'ack', assignee: '张三' },
])

const filtered = computed(() =>
  alerts.value.filter(a =>
    (!filterLevel.value  || a.level  === filterLevel.value) &&
    (!filterStatus.value || a.status === filterStatus.value)
  )
)

function tagType(level: string) {
  return { P0: 'danger', P1: 'warning', P2: '', P3: 'info' }[level] ?? ''
}

function load() { /* TODO: fetch /api/v1/alerts */ }
</script>
