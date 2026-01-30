# 水声网络拥塞控制仿真 - 快速参考卡

## 🎯 核心参数对照表

### 网络拓扑参数
| 参数名称 | 代码变量 | 默认值 | 图片参数 | 说明 |
|---------|---------|-------|---------|------|
| 部署方式 | NETWORK_RANGE | 50km×50km | 50km*50km | 内随机部署 |
| 汇聚节点数 | NUM_SINK_NODES | 3 | 3 | 海面汇聚节点 |
| 水下节点数 | NUM_UNDERWATER_NODES | 50 | 50 | 传感器节点 |

### 移动模型参数
| 参数 | 代码变量 | 默认值 | 图片参数 |
|-----|---------|-------|---------|
| 移动模型 | MOBILITY_MODEL | RandomWalk2d | 定点为建筑做随机移动 |
| 平均速度 | AVG_SPEED | 3 m/s | 0-6m/s (取中值) |

### 能量模型参数
| 参数 | 代码变量 | 默认值 | 图片参数 |
|-----|---------|-------|---------|
| 初始能量 | INITIAL_ENERGY | 300 J | 300J |
| 发送功率 | TX_POWER | 2 W | 2W |
| 接收功率 | RX_POWER | 0.1 W | 0.1W |
| 空闲功率 | IDLE_POWER | 0.01 W | 10mW |

### 通信参数
| 参数 | 代码变量 | 默认值 | 图片参数 |
|-----|---------|-------|---------|
| 数据包大小 | PACKET_SIZE | 1000 bytes | 1000bytes |
| 传输速率 | DATA_RATE | 3 kbps | 3kbps |
| 频率范围 | FREQ_MIN/MAX | 5-15 kHz | 5-15 kHz |
| 声速 | SOUND_SPEED | 1500 m/s | 1500m/s |
| 发送间隔 | APP_INTERVAL | 10 s | 平均10s每次 |
| 通信半径 | - | 20 km | 20km |

### 物理层参数
| 参数 | 说明 | 值 |
|-----|------|---|
| 传播模型 | Thorp模型 | k=1.5 |
| 噪声模型 | 综合噪声 | 湍流+航运+波浪+热 |
| 信道模型 | Thorp模型 | 吸收+扩散 |

### 拥塞控制参数
| 参数 | 代码变量 | 默认值 | 说明 |
|-----|---------|-------|------|
| 拥塞门限K | CONGESTION_THRESHOLD_K | 1 | 最多缓存1包 |
| 最大队列长度 | MAX_QUEUE_SIZE | 10 | 队列缓冲大小 |
| 最大重传次数 | MAX_RETRIES | 3 | MAC层重传 |

## 🔧 关键代码位置速查

### 1. 拥塞信息携带 (MAC层)
**文件**: `src/uan-congestion-control.cc`  
**函数**: `CongestionAwareApplication::SendPacket()`  
**行数**: ~230-240  
**标记**: `[可修改区域] 在MAC层帧中携带拥塞信息`

### 2. 队列优先级管理
**文件**: `src/uan-congestion-control.cc`  
**类**: `CongestionAwareQueue`  
**行数**: ~560-650  
**标记**: `[可修改区域] 自定义队列类`

### 3. 拥塞反馈机制
**文件**: `src/uan-congestion-control.cc`  
**函数**: `CongestionAwareApplication::HandleRead()`  
**行数**: ~280-310  
**标记**: `[可修改区域] 从接收到的包中提取拥塞信息`

### 4. 节点内拥塞控制
**文件**: `src/uan-congestion-control.cc`  
**函数**: `CongestionAwareApplication::SendPacket()`  
**行数**: ~200-220  
**标记**: `[可修改区域] 节点内拥塞控制`

### 5. MAC层协议
**文件**: `src/uan-congestion-control.cc`  
**函数**: `main()`  
**行数**: ~850-860  
**标记**: `[可修改区域] 这里使用简化的MAC层`

### 6. 路由协议
**文件**: `src/uan-congestion-control.cc`  
**函数**: `main()`  
**行数**: ~880-895  
**标记**: `[可修改区域] 配置地理贪婪路由`

## 📊 性能指标计算公式

### 1. 数据包投递率 (PDR)
```
PDR = (接收包数 / 发送包数) × 100%
代码: g_stats.GetPDR()
```

### 2. 网络总能耗 (EC)
```
EC = Σ(初始能量 - 剩余能量) for all nodes
代码: g_stats.totalEnergy
```

### 3. 平均端到端时延
```
AvgDelay = Σ(接收时间 - 发送时间) / 接收包数
代码: g_stats.GetAvgDelay()
```

### 4. 网络生命周期
```
Lifetime = 首个节点能量耗尽的时间
代码: g_stats.networkLifetime
```

## 🚀 常用命令速查

### 编译
```bash
# 方法1: NS-3 waf (推荐)
cd ns-3-dev
./ns3 configure --enable-examples
./ns3 build

# 方法2: CMake
mkdir build && cd build
cmake ..
make
```

### 运行
```bash
# 默认参数
./ns3 run uan-congestion-control

# 自定义参数
./scripts/run_simulation.sh --nodes=100 --sinks=5 --time=7200

# 带日志
NS_LOG=UanCongestionControl=level_all ./ns3 run uan-congestion-control
```

### 分析
```bash
# 数据分析
python3 scripts/analyze_results.py

# 查看结果
cat data/results.txt
cat data/analysis_report.txt
```

### 调试
```bash
# GDB调试
./ns3 --run uan-congestion-control --command-template="gdb --args %s"

# 可视化 (需要PyViz)
./ns3 --run uan-congestion-control --vis
```

## 🔍 故障排查清单

### 问题1: 编译错误
- [ ] 检查NS-3版本 (>=3.35)
- [ ] 检查C++编译器 (支持C++17)
- [ ] 确认所有NS-3模块已安装
- [ ] 清除构建缓存: `./ns3 clean`

### 问题2: PDR过低
- [ ] 检查通信范围是否合理
- [ ] 验证路由配置
- [ ] 查看能量是否过早耗尽
- [ ] 检查拥塞门限K是否过小

### 问题3: 仿真速度慢
- [ ] 减少节点数量
- [ ] 降低日志级别
- [ ] 调整时间分辨率
- [ ] 使用优化编译: `-O3`

### 问题4: 内存不足
- [ ] 减少仿真时间
- [ ] 减少节点数量
- [ ] 清理历史数据包

## 📝 修改检查清单

### 添加新功能前
- [ ] 阅读相关代码段
- [ ] 理解现有实现逻辑
- [ ] 确定修改范围
- [ ] 备份原始代码

### 修改后
- [ ] 编译通过
- [ ] 基本功能测试
- [ ] 性能指标正常
- [ ] 更新注释
- [ ] 记录修改日志

## 💡 优化建议

### 性能优化
1. 使用对象池减少内存分配
2. 批量处理数据包
3. 优化日志输出
4. 使用快速随机数生成器

### 准确性提升
1. 实现完整的Slotted ALOHA
2. 添加信道估计
3. 考虑多普勒效应
4. 实现精确的能量模型

### 可维护性
1. 模块化设计
2. 添加单元测试
3. 完善文档
4. 使用版本控制

## 📞 获取帮助

### NS-3资源
- 官方文档: https://www.nsnam.org/documentation/
- 邮件列表: ns-users@googlegroups.com
- 论坛: https://groups.google.com/g/ns-3-users

### 本项目
- 查看README.md详细说明
- 检查代码注释
- 查阅logs/simulation.log日志

---

**提示**: 将此文件打印出来或保存为PDF,方便随时查阅!
