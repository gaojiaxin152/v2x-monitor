<template>
  <el-container style="height:100vh">
    <el-aside width="200px" style="background:#001529">
      <div style="color:#fff;font-size:15px;font-weight:700;padding:20px 16px;border-bottom:1px solid #112233">
        🛣️ 车路云监测
      </div>
      <el-menu
        :default-active="$route.path"
        router
        background-color="#001529"
        text-color="#ffffffa0"
        active-text-color="#409EFF"
      >
        <el-menu-item index="/">
          <el-icon><DataAnalysis /></el-icon> 总览大屏
        </el-menu-item>
        <el-menu-item index="/devices">
          <el-icon><Monitor /></el-icon> 设备管理
        </el-menu-item>
        <el-menu-item index="/alerts">
          <el-icon><Bell /></el-icon> 告警中心
        </el-menu-item>
      </el-menu>
    </el-aside>

    <el-container>
      <el-header style="background:#fff;border-bottom:1px solid #eee;line-height:60px;font-size:14px;color:#606266;padding:0 20px">
        车路云一体化全链路监测系统 &nbsp;|&nbsp; MVP v0.1
        <span style="float:right;color:#67C23A">● 系统运行中</span>
      </el-header>
      <el-main style="padding:0;background:#f0f2f5">
        <router-view />
      </el-main>
    </el-container>
  </el-container>
</template>

<script setup lang="ts">
import { DataAnalysis, Monitor, Bell } from '@element-plus/icons-vue'
</script>
