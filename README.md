# 水声网络拥塞控制仿真 - 配置与调试指南

**项目**: 闪耀杯人形机器人应用创意大赛 - 水声网络仿真
**作者**: uplf
**日期**: 2025-01-30

---

## 目录

1. [快速开始](#快速开始)
2. [系统架构](#系统架构)
3. [参数配置](#参数配置)
4. [可修改点说明](#可修改点说明)
5. [调试步骤](#调试步骤)
6. [常见问题](#常见问题)
7. [性能优化建议](#性能优化建议)

---

## 快速开始

### 前置条件

1. **安装NS-3** (版本 3.36 或更高)
   ```bash
   # 下载NS-3
   git clone https://gitlab.com/nsnam/ns-3-dev.git
   cd ns-3-dev
   
   # 配置
   ./ns3 configure --enable-examples --enable-tests
   
   # 编译
   ./ns3 build
   ```

2. **安装Python依赖** (用于结果可视化)
   ```bash
   pip3 install matplotlib numpy
   ```

### 编译和运行

**方法1: 使用NS-3 scratch目录 (推荐)**

```bash
# 1. 使用自动化脚本
./build.sh

# 2. 或手动操作
cp uan-congestion-control.cc ~/ns-3-dev/scratch/
cd ~/ns-3-dev
./ns3 build
./ns3 run uan-congestion-control
```

### 查看结果

```bash
# 查看统计结果
cat ./uan-results/stats.txt

# 生成图表
python3 plot_results.py

# 查看分析报告
cat ./uan-results/analysis_report.txt
```

---

## 系统架构

### 模块组成

```
水声网络仿真系统
├── 应用层 (Application)
│   ├── UanSensorApplication   # 源节点数据生成
│   └── UanSinkApplication     # 汇聚节点数据接收
│
├── 网络层 (Network)
│   └── 地理贪婪路由 (待实现)
│
├── MAC/链路层 (MAC/Link)
│   ├── Slotted ALOHA         # MAC协议
│   ├── CongestionHeader      # 拥塞信息头
│   └── CongestionAwareQueue  # 拥塞感知队列
│
├── 物理层 (Physical)
│   ├── UAN PHY              # 水声物理层
│   ├── Thorp噪声模型        # 噪声建模
│   └── 传播模型             # 信道传播
│
├── 能量模型 (Energy)
│   ├── BasicEnergySource    # 能量源
│   └── UanPhyEnergyModel    # PHY能量消耗
│
└── 移动性模型 (Mobility)
    ├── ConstantPosition     # 汇聚节点(固定)
    └── RandomWaypoint       # 水下节点(移动)
```

---

## 参数配置

### 1. 网络拓扑参数

```cpp
// 文件位置: uan-congestion-control.cc, 第20-22行

const uint32_t NUM_SINK_NODES = 3;        // 汇聚节点数量
const uint32_t NUM_UNDERWATER_NODES = 50; // 水下节点数量
const double AREA_SIZE = 50000.0;         // 网络区域 50km×50km
```

### 2. 能量参数

```cpp
const double TX_POWER = 2.0;              // 发送功率 2W
const double RX_POWER = 0.1;              // 接收功率 0.1W
const double IDLE_POWER = 10e-3;          // 空闲功率 10mW
const double INITIAL_ENERGY_J = 3001.0;   // 水下节点初始能量
const double SINK_ENERGY_J = 1000.0;      // 汇聚节点初始能量
```

### 3. 拥塞控制参数

```cpp
const uint32_t CONGESTION_THRESHOLD_K = 1; // 拥塞门限
const double CONGESTION_INFO_INTERVAL = 1.0; // 拥塞信息交换间隔
```

---

## 可修改点说明

### MODIFICATION_POINT_1: 拥塞信息传输方式

**位置**: uan-congestion-control.cc, 第98-113行

**当前设计**: MAC层数据帧头携带拥塞信息

**修改选项**:
1. 独立控制包
2. RTS/CTS帧携带
3. 信标帧携带

### MODIFICATION_POINT_2: 队列/缓存模型

**位置**: uan-congestion-control.cc, 第180-208行

**当前设计**: FIFO + DropTail + 控制包优先级

**修改选项**:
1. 优先级队列
2. RED (Random Early Detection)
3. 动态反馈延迟调整

---

## 调试步骤

### 第一阶段: 基础功能验证

1. **编译测试**
   ```bash
   cd ~/ns-3-dev
   ./ns3 build
   ```

2. **小规模运行**
   - 修改节点数为10
   - 仿真时间设为60秒
   - 验证程序能正常运行

3. **检查输出**
   - 确认stats.txt存在
   - 验证energy.txt有数据
   - 检查delay.txt有记录

### 第二阶段: 功能模块测试

1. **能量模型测试**
   ```bash
   NS_LOG=BasicEnergySource ./ns3 run uan-congestion-control
   ```

2. **拥塞控制测试**
   - 观察队列长度变化
   - 验证拥塞丢包机制
   - 检查拥塞信息传递

3. **MAC层测试**
   - 检查碰撞检测
   - 验证重传机制
   - 观察时隙分配

### 第三阶段: 性能测试

1. **拥塞门限K影响测试**
2. **节点密度影响测试**
3. **流量负载影响测试**

### 第四阶段: 结果验证

1. 生成可视化图表
2. 检查指标合理性
3. 进行对比分析

---

## 常见问题

### Q1: 编译错误 - 找不到NS-3头文件

**解决**: 确保在NS-3目录下编译,或正确设置环境变量

### Q2: 运行错误 - 段错误

**调试**: 使用GDB或valgrind定位问题

### Q3: PDR为0或非常低

**解决**: 
- 增加通信范围
- 增加初始能量
- 放宽拥塞门限
- 减少发包频率

### Q4: 能量消耗过快

**优化**:
- 降低发送功率
- 减少重传次数
- 降低空闲功率

### Q5: 时延过大

**优化**:
- 减小队列大小
- 使用更高效MAC协议
- 优化路由算法

---

## 性能优化建议

### 推荐配置

**平衡配置** (推荐用于比赛):
```cpp
const uint32_t NUM_UNDERWATER_NODES = 50;
const uint32_t CONGESTION_THRESHOLD_K = 2;
const double INITIAL_ENERGY_J = 5000.0;
const double TX_POWER = 1.8;
const uint32_t MAX_RETRIES = 3;
const double PACKET_INTERVAL = 15.0;
```

---

## 下一步工作

1. 实现地理贪婪路由
2. 完善拥塞控制机制
3. 增强可视化功能
4. 性能对比分析

---

**祝你比赛顺利! 🎉**
