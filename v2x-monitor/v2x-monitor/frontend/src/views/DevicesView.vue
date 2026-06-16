<template>
  <div style="padding:24px">
    <el-card header="设备列表">
      <el-table :data="devices" stripe border>
        <el-table-column prop="device_id"    label="设备 ID"   width="160" />
        <el-table-column prop="device_type"  label="类型"      width="100" />
        <el-table-column prop="location_name" label="位置"     min-width="160" />
        <el-table-column prop="status"       label="状态"      width="90">
          <template #default="{ row }">
            <el-badge :type="row.status === 'online' ? 'success' : 'danger'" is-dot />
            {{ row.status }}
          </template>
        </el-table-column>
        <el-table-column prop="last_heartbeat_at" label="最近心跳" width="160" />
        <el-table-column prop="ip_addr"      label="IP"        width="130" />
      </el-table>
    </el-card>
  </div>
</template>

<script setup lang="ts">
import { ref } from 'vue'

// TODO: 从 /api/v1/devices 加载
const devices = ref([
  { device_id: 'device-rsu-001', device_type: 'RSU', location_name: '长安路口-北',
    status: 'online', last_heartbeat_at: '10:05:02', ip_addr: '192.168.1.11' },
  { device_id: 'device-cam-001', device_type: '摄像头', location_name: '长安路口-南',
    status: 'online', last_heartbeat_at: '10:05:01', ip_addr: '192.168.1.21' },
  { device_id: 'device-rsu-003', device_type: 'RSU', location_name: '中山路口-东',
    status: 'offline', last_heartbeat_at: '09:58:10', ip_addr: '192.168.2.11' },
])
</script>
