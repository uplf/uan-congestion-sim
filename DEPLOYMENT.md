# 水声网络拥塞控制仿真系统 - 完整交付文档

**项目名称**: 水声传感器网络拥塞控制仿真
**目标**: 闪耀杯人形机器人应用创意大赛 - 技术验证
**作者**: uplf
**完成日期**: 2025-01-30
**NS-3版本**: 3.36+

---

## 项目概述

本项目实现了一个完整的水声传感器网络仿真系统,用于验证逐跳拥塞控制算法的性能。系统包含以下核心功能:

1. **多层次网络协议栈**: 应用层、网络层、MAC层、物理层
2. **拥塞控制机制**: 节点内、节点间、逐跳拥塞控制
3. **能量管理**: 完整的能量消耗和生命周期模型
4. **性能评估**: PDR、时延、能耗、网络寿命等指标
5. **可视化分析**: 自动生成图表和分析报告

---

## 文件清单

### 核心代码文件
```
uan-congestion-sim/
├── uan-congestion-control.cc    # 主仿真程序 (650行)
├── CMakeLists.txt               # CMake构建配置
└── build.sh                     # 自动化编译脚本
```

### Python分析工具
```
├── plot_results.py              # 结果可视化工具
├── compare_parameters.py        # 参数对比测试工具
```

### 文档文件
```
├── README.md                    # 完整使用指南 (300行)
├── QUICKREF.md                  # 快速参考手册
└── DEPLOYMENT.md                # 本文档
```

---

## 快速开始 (5分钟上手)

### 步骤1: 准备环境

```bash
# 1. 确保已安装NS-3
# 如果没有,执行以下命令:
git clone https://gitlab.com/nsnam/ns-3-dev.git ~/ns-3-dev
cd ~/ns-3-dev
./ns3 configure --enable-examples --enable-tests
./ns3 build

# 2. 安装Python依赖
pip3 install matplotlib numpy
```

### 步骤2: 编译项目

```bash
# 使用自动化脚本(推荐)
./build.sh

# 或手动操作
cp uan-congestion-control.cc ~/ns-3-dev/scratch/
cd ~/ns-3-dev
./ns3 build
```

### 步骤3: 运行仿真

```bash
# 基础运行
cd ~/ns-3-dev
./ns3 run uan-congestion-control

# 带日志运行
NS_LOG=UanCongestionControl ./ns3 run uan-congestion-control
```

### 步骤4: 查看结果

```bash
# 查看统计数据
cat ./uan-results/stats.txt

# 生成可视化图表
python3 plot_results.py

# 查看分析报告
cat ./uan-results/analysis_report.txt
```

**预期输出**:
- 仿真运行约5-10分钟(取决于配置)
- 生成4个数据文件在 `./uan-results/`
- 生成3个图表文件(PNG格式)
- 生成1个文本分析报告

---

## 系统设计详解

### 1. 网络拓扑

```
海面层 (z=0)
  ├─ 汇聚节点1 (固定位置)
  ├─ 汇聚节点2 (固定位置)
  └─ 汇聚节点3 (固定位置)
  
水下层 (-100m ~ -10m)
  ├─ 水下节点1 (移动)
  ├─ 水下节点2 (移动)
  ├─ ...
  └─ 水下节点N (移动)
  
区域: 50km × 50km
通信范围: 20km
```

### 2. 协议栈结构

```
┌─────────────────────────────────┐
│   应用层 (Application Layer)     │
│   - UanSensorApplication        │  生成数据
│   - UanSinkApplication          │  接收数据
├─────────────────────────────────┤
│   网络层 (Network Layer)         │
│   - 地理贪婪转发 (待实现)        │  路由选择
│   - IP协议栈                    │
├─────────────────────────────────┤
│   MAC层 (MAC Layer)             │
│   - Slotted ALOHA               │  信道访问
│   - 拥塞控制队列                 │  流量控制
│   - 重传机制                     │
├─────────────────────────────────┤
│   物理层 (Physical Layer)        │
│   - UAN PHY                     │  信号调制
│   - Thorp噪声模型               │  噪声模拟
│   - 传播衰减模型                 │  信道特性
├─────────────────────────────────┤
│   能量模型 (Energy Model)        │
│   - 发送/接收/空闲能耗           │  能量管理
│   - 能量耗尽检测                 │
└─────────────────────────────────┘
```

### 3. 拥塞控制机制

#### 3.1 节点内拥塞控制
- 基于队列长度的拥塞检测
- 拥塞门限K=1(可调)
- 达到门限时丢弃新到达数据包

#### 3.2 节点间拥塞控制
- MAC层帧头携带拥塞信息
- 包含: 节点ID、队列长度、拥塞标志、剩余能量
- 邻居节点根据拥塞信息决定是否发送

#### 3.3 逐跳拥塞控制
- 拥塞信息逐跳反馈到源节点
- 源节点根据反馈调整发送速率
- 考虑反馈延迟(0.5秒,可调)

### 4. 能量模型

```
能量消耗来源:
1. 发送: TX_POWER × 发送时间
2. 接收: RX_POWER × 接收时间  
3. 空闲: IDLE_POWER × 空闲时间

能量配置:
- 水下节点: 3001 J
- 汇聚节点: 1000 J
- 发送功率: 2 W
- 接收功率: 0.1 W
- 空闲功率: 10 mW

网络寿命:
定义为第一个节点能量耗尽的时间
```

---

## 关键参数配置指南

### 参数分类

#### 1. 网络规模参数
```cpp
// 文件: uan-congestion-control.cc
// 位置: 第20-22行

const uint32_t NUM_SINK_NODES = 3;        
const uint32_t NUM_UNDERWATER_NODES = 50; 
const double AREA_SIZE = 50000.0;         
```

**调优建议**:
- 小规模测试: 3汇聚 + 10水下
- 标准配置: 3汇聚 + 50水下
- 大规模测试: 5汇聚 + 100水下

#### 2. 拥塞控制参数
```cpp
// 位置: 第36-37行

const uint32_t CONGESTION_THRESHOLD_K = 1;
const double CONGESTION_INFO_INTERVAL = 1.0;
```

**K值影响**:
- K=1: 严格控制,低时延,低PDR
- K=2-3: 平衡配置 (推荐)
- K=5+: 宽松控制,高PDR,高时延

#### 3. MAC层参数
```cpp
// 位置: 第30-34行

const double PACKET_SIZE = 1000.0;
const double DATA_RATE = 3000.0;
const double SLOT_TIME = 0.1;
const uint32_t MAX_RETRIES = 3;
```

**重传次数影响**:
- 减少: PDR下降,能耗降低
- 增加: PDR提高,能耗增加

#### 4. 应用层参数
```cpp
// 位置: 第43-44行

const double PACKET_INTERVAL = 10.0;
const double SIMULATION_TIME = 3600.0;
```

**发包间隔影响**:
- 小间隔(1-5s): 高负载,测试压力
- 中间隔(10-15s): 正常负载 (推荐)
- 大间隔(20-30s): 低负载,长寿命

---

## 代码修改点详解

### [MODIFICATION_POINT_1] 拥塞信息传输方式

**位置**: uan-congestion-control.cc, 第98-113行

**当前设计**: 
```cpp
class CongestionHeader : public Header {
    // 在MAC层数据帧头部携带拥塞信息
    uint32_t m_sourceId;
    uint32_t m_queueLength;
    bool m_congested;
    double m_remainingEnergy;
};
```

**修改选项1 - 独立控制包**:
```cpp
// 创建独立的控制包
void SendCongestionPacket() {
    Ptr<Packet> ctrlPacket = Create<Packet>(50);
    CongestionHeader header;
    // 设置拥塞信息
    ctrlPacket->AddHeader(header);
    
    // 周期性发送
    Simulator::Schedule(Seconds(1.0), 
                       &SendCongestionPacket, this);
}
```

**修改选项2 - RTS/CTS携带**:
```cpp
// 需要使用UanMacRc并修改RTS帧
uan.SetMac("ns3::UanMacRc");
// 在RTS帧中添加拥塞信息字段
// 需要修改NS-3源码: src/uan/model/uan-mac-rc.h
```

### [MODIFICATION_POINT_2] 队列/缓存模型

**位置**: uan-congestion-control.cc, 第180-208行

**当前设计**:
```cpp
class CongestionAwareQueue : public Queue<Packet> {
    // FIFO + DropTail
    // 控制包优先级高于数据包
    
    bool Enqueue(Ptr<Packet> packet) {
        if (IsControlPacket(packet)) {
            m_packets.push_front(packet); // 插入队首
        } else if (m_packets.size() < m_congestionThreshold) {
            m_packets.push_back(packet);
        } else {
            return false; // DropTail
        }
    }
};
```

**修改选项1 - 优先级队列**:
```cpp
class PriorityQueue : public Queue<Packet> {
    enum Priority { HIGH, NORMAL, LOW };
    std::map<Priority, std::deque<Ptr<Packet>>> m_queues;
    
    bool Enqueue(Ptr<Packet> packet) {
        Priority p = DeterminePriority(packet);
        if (GetTotalSize() < m_maxPackets) {
            m_queues[p].push_back(packet);
            return true;
        }
        return false;
    }
    
    Ptr<Packet> Dequeue() {
        // 优先从HIGH队列取
        for (auto& kv : m_queues) {
            if (!kv.second.empty()) {
                auto packet = kv.second.front();
                kv.second.pop_front();
                return packet;
            }
        }
        return nullptr;
    }
};
```

**修改选项2 - RED算法**:
```cpp
bool Enqueue(Ptr<Packet> packet) {
    double avgQueueSize = CalculateExponentialAverage();
    
    // RED参数
    const double MIN_TH = 5;
    const double MAX_TH = 15;
    const double MAX_P = 0.1;
    
    if (avgQueueSize < MIN_TH) {
        return EnqueueDirect(packet);
    } else if (avgQueueSize > MAX_TH) {
        return false; // 丢弃
    } else {
        // 概率丢弃
        double pb = MAX_P * (avgQueueSize - MIN_TH) / 
                    (MAX_TH - MIN_TH);
        double pa = pb / (1 - m_count * pb);
        
        if (UniformVariable().GetValue() < pa) {
            return false; // 随机丢弃
        } else {
            m_count++;
            return EnqueueDirect(packet);
        }
    }
}
```

---

## 调试流程详解

### 阶段1: 基础验证 (预计15分钟)

**目标**: 确保代码能够编译和运行

```bash
# 1. 编译测试
cd ~/ns-3-dev
./ns3 configure
./ns3 build

# 期望: 无编译错误,生成可执行文件

# 2. 小规模测试
# 修改参数: NUM_UNDERWATER_NODES = 10
#           SIMULATION_TIME = 60
./ns3 run uan-congestion-control

# 期望: 程序运行完成,无段错误

# 3. 检查输出
ls -lh ./uan-results/
cat ./uan-results/stats.txt

# 期望: 
#   - stats.txt有内容
#   - PDR > 0
#   - 有能量和时延数据
```

### 阶段2: 功能测试 (预计30分钟)

**测试1: 能量模型**
```bash
# 启用能量日志
NS_LOG=BasicEnergySource:UanPhyEnergyModel ./ns3 run uan-congestion-control

# 验证点:
# ✓ 能量持续下降
# ✓ 有节点能量耗尽事件
# ✓ 网络寿命 < 仿真时间
```

**测试2: 拥塞控制**
```bash
# 修改代码添加日志
NS_LOG=CongestionAwareQueue ./ns3 run uan-congestion-control

# 验证点:
# ✓ 队列长度不超过K
# ✓ 拥塞时有丢包
# ✓ 拥塞信息正确传递
```

**测试3: MAC层**
```bash
NS_LOG=UanMacAloha ./ns3 run uan-congestion-control

# 验证点:
# ✓ 碰撞检测工作
# ✓ 重传机制工作
# ✓ 时隙分配正确
```

### 阶段3: 性能测试 (预计1小时)

**测试矩阵**:
```
参数       | 测试值
-----------|------------------
K          | [1, 2, 3, 5, 10]
节点数     | [10, 30, 50, 100]
发包间隔   | [1, 5, 10, 20, 30]
```

**自动化测试**:
```bash
# 使用参数对比脚本
python3 compare_parameters.py

# 生成对比图表
ls comparison_*.png

# 查看对比报告
cat comparison_report.txt
```

### 阶段4: 优化调试 (按需进行)

**使用GDB调试**:
```bash
gdb --args ./build/scratch/ns3.42-uan-congestion-control-debug

(gdb) break CongestionAwareQueue::Enqueue
(gdb) run
(gdb) next
(gdb) print m_packets.size()
(gdb) print m_congestionThreshold
(gdb) continue
```

**使用Valgrind检查内存**:
```bash
valgrind --leak-check=full \
         --show-leak-kinds=all \
         --track-origins=yes \
         --log-file=valgrind.log \
         ./ns3 run uan-congestion-control

# 检查日志
grep "definitely lost" valgrind.log
```

---

## 性能指标解读

### 1. 数据包投递率 (PDR)

**定义**: PDR = (成功接收包数 / 发送包数) × 100%

**评判标准**:
- 优秀: PDR > 90%
- 良好: 80% < PDR ≤ 90%
- 一般: 60% < PDR ≤ 80%
- 较差: PDR ≤ 60%

**影响因素**:
- 拥塞门限K (正相关)
- 节点密度 (先增后减)
- 流量负载 (负相关)
- 重传次数 (正相关)

**优化建议**:
```cpp
// 提高PDR的配置
CONGESTION_THRESHOLD_K = 5;      // 增大K
MAX_RETRIES = 5;                 // 增加重传
PACKET_INTERVAL = 20.0;          // 降低负载
uan.SetMac("ns3::UanMacRc");     // 使用RTS/CTS
```

### 2. 端到端时延

**定义**: 从源节点发送到汇聚节点接收的时间

**评判标准**:
- 优秀: 时延 < 3秒
- 良好: 3秒 < 时延 ≤ 5秒
- 一般: 5秒 < 时延 ≤ 10秒
- 较差: 时延 > 10秒

**组成部分**:
1. 排队时延 (主要)
2. 传播时延 = 距离 / 声速
3. 处理时延 (较小)
4. 重传时延 (如果有)

**优化建议**:
```cpp
// 降低时延的配置
CONGESTION_THRESHOLD_K = 1;      // 减小K
m_maxPackets = 20;               // 小队列
// 实现直接路由,减少跳数
```

### 3. 网络能耗

**定义**: 所有节点消耗的总能量

**评判标准**:
基于能量效率 = 成功传输包数 / 总能耗

**优化建议**:
```cpp
// 降低能耗的配置
TX_POWER = 1.5;                  // 降低发送功率
PACKET_INTERVAL = 20.0;          // 减少发包
MAX_RETRIES = 2;                 // 减少重传
// 实现能量感知路由
```

### 4. 网络生命周期

**定义**: 第一个节点能量耗尽的时间

**评判标准**:
- 优秀: 生命周期 > 0.8 × 仿真时间
- 良好: 0.6 × 仿真时间 < 生命周期 ≤ 0.8 × 仿真时间
- 一般: 0.4 × 仿真时间 < 生命周期 ≤ 0.6 × 仿真时间
- 较差: 生命周期 ≤ 0.4 × 仿真时间

**延长寿命方法**:
1. 增加初始能量
2. 实现负载均衡路由
3. 动态功率控制
4. 节点休眠机制

---

## 常见问题解决方案

### 问题1: 编译错误

**症状**:
```
fatal error: ns3/core-module.h: No such file or directory
```

**原因**: NS-3路径不正确

**解决**:
```bash
# 方法1: 使用scratch目录
cp uan-congestion-control.cc ~/ns-3-dev/scratch/
cd ~/ns-3-dev
./ns3 build

# 方法2: 设置环境变量
export NS3_DIR=/path/to/ns-3-dev
export CPLUS_INCLUDE_PATH=$NS3_DIR/build/include
export LIBRARY_PATH=$NS3_DIR/build/lib
```

### 问题2: PDR为0

**可能原因**:
1. 通信范围设置过小
2. 节点能量快速耗尽
3. 拥塞门限K过小

**诊断步骤**:
```bash
# 1. 检查节点位置和通信范围
NS_LOG=MobilityModel ./ns3 run uan-congestion-control

# 2. 检查能量消耗
NS_LOG=BasicEnergySource ./ns3 run uan-congestion-control

# 3. 检查队列状态
NS_LOG=CongestionAwareQueue ./ns3 run uan-congestion-control
```

**解决方案**:
```cpp
// 增加通信范围
const double COMMUNICATION_RANGE = 30000.0;

// 增加初始能量
const double INITIAL_ENERGY_J = 10000.0;

// 放宽拥塞门限
const uint32_t CONGESTION_THRESHOLD_K = 5;
```

### 问题3: 程序运行缓慢

**原因**:
- 节点数量过多
- 仿真时间过长
- 日志输出过多

**解决方案**:
```cpp
// 1. 减少节点数
const uint32_t NUM_UNDERWATER_NODES = 30;

// 2. 缩短仿真时间(测试用)
const double SIMULATION_TIME = 300.0;  // 5分钟

// 3. 关闭详细日志
// 不使用 NS_LOG 环境变量
```

### 问题4: 内存泄漏

**检测**:
```bash
valgrind --leak-check=full ./ns3 run uan-congestion-control
```

**常见原因**:
1. 忘记调用 `Simulator::Destroy()`
2. 智能指针使用不当
3. 回调函数中的对象生命周期问题

**修复**:
```cpp
// 确保在main()结尾调用
Simulator::Destroy();

// 使用智能指针
Ptr<Packet> packet = Create<Packet>();  // 正确
Packet* packet = new Packet();          // 错误!
```

---

## 进阶功能实现指南

### 功能1: 地理贪婪路由

**设计思路**:
```
对于每个数据包:
1. 获取当前节点位置
2. 获取目标汇聚节点位置
3. 遍历邻居节点(通信范围内)
4. 选择距离目标最近的邻居
5. 考虑节点能量和队列状态
6. 转发到选中的下一跳
```

**实现步骤**:

**步骤1**: 创建路由协议类
```cpp
class GeographicGreedyRouting : public Ipv4RoutingProtocol {
public:
    virtual Ptr<Ipv4Route> 
    RouteOutput(Ptr<Packet> p, 
                const Ipv4Header &header,
                Ptr<NetDevice> oif,
                Socket::SocketErrno &sockerr);
                
private:
    Ptr<Node> SelectNextHop(Vector currentPos,
                           Vector destPos,
                           std::vector<Ptr<Node>> neighbors);
};
```

**步骤2**: 实现下一跳选择
```cpp
Ptr<Node> GeographicGreedyRouting::SelectNextHop(
    Vector currentPos, Vector destPos,
    std::vector<Ptr<Node>> neighbors) 
{
    Ptr<Node> bestNode = nullptr;
    double minDistance = std::numeric_limits<double>::max();
    
    for (auto& neighbor : neighbors) {
        // 获取邻居位置
        Ptr<MobilityModel> mobility = 
            neighbor->GetObject<MobilityModel>();
        Vector neighborPos = mobility->GetPosition();
        
        // 计算到目标的距离
        double dist = CalculateDistance(neighborPos, destPos);
        
        // 检查能量和拥塞状态
        if (HasSufficientEnergy(neighbor) && 
            !IsCongested(neighbor)) {
            if (dist < minDistance) {
                minDistance = dist;
                bestNode = neighbor;
            }
        }
    }
    
    return bestNode;
}
```

**步骤3**: 集成到仿真
```cpp
// 在main()中
GeographicGreedyRoutingHelper geoRouting;
InternetStackHelper internet;
internet.SetRoutingHelper(geoRouting);
internet.Install(allNodes);
```

### 功能2: 动态功率控制

**设计思路**:
```
根据通信距离动态调整发送功率:
- 近距离: 低功率
- 中距离: 中功率
- 远距离: 高功率
```

**实现**:
```cpp
class DynamicPowerControl {
public:
    double CalculateTxPower(double distance) {
        // Friis传输公式
        const double MIN_POWER = 0.5;  // W
        const double MAX_POWER = 2.0;  // W
        const double FREQ = 10000.0;   // Hz
        
        // 根据距离计算所需功率
        double requiredPower = MIN_POWER * 
            std::pow(distance / COMMUNICATION_RANGE, 2);
        
        // 限制在最小和最大功率之间
        return std::min(MAX_POWER, 
                       std::max(MIN_POWER, requiredPower));
    }
};

// 使用
void SendPacket(Ptr<Packet> packet, Ptr<Node> nextHop) {
    double distance = CalculateDistance(
        GetCurrentPosition(), 
        nextHop->GetPosition());
    
    double txPower = powerControl.CalculateTxPower(distance);
    
    // 设置发送功率
    Ptr<UanPhy> phy = device->GetPhy();
    phy->SetTxPowerDb(10 * std::log10(txPower * 1000)); // dBm
    
    // 发送数据包
    device->Send(packet);
}
```

### 功能3: 网络拓扑可视化

**使用NetAnim**:
```cpp
#include "ns3/netanim-module.h"

// 在main()中
AnimationInterface anim("uan-animation.xml");

// 设置节点颜色
for (uint32_t i = 0; i < sinkNodes.GetN(); ++i) {
    anim.UpdateNodeColor(sinkNodes.Get(i), 255, 0, 0); // 红色
}

for (uint32_t i = 0; i < underwaterNodes.GetN(); ++i) {
    anim.UpdateNodeColor(underwaterNodes.Get(i), 0, 0, 255); // 蓝色
}

// 运行仿真后用NetAnim打开XML文件
```

---

## 比赛展示建议

### 演示脚本

**1. 系统介绍 (2分钟)**
```
- 展示网络拓扑图
- 说明拥塞控制机制
- 强调创新点:
  * 逐跳拥塞控制
  * 能量感知
  * 水声信道特性
```

**2. 运行演示 (3分钟)**
```bash
# 实时演示
./ns3 run uan-congestion-control

# 边运行边解说:
- 节点能量变化
- 拥塞控制工作
- 数据包传输过程
```

**3. 结果分析 (3分钟)**
```
- 展示性能图表
- 对比不同配置
- 说明优化方法
```

**4. 创新点总结 (2分钟)**
```
1. 考虑水声信道特性(Thorp模型)
2. 三层拥塞控制(节点内+节点间+逐跳)
3. 能量感知的网络设计
4. 完整的仿真和评估系统
```

### 展示材料清单

**必备**:
- [ ] PPT演示文稿
- [ ] 演示视频(备用)
- [ ] 仿真结果图表
- [ ] 系统架构图
- [ ] 源代码(打印或电子版)

**加分项**:
- [ ] NetAnim动画
- [ ] 实时仿真演示
- [ ] 对比实验数据
- [ ] 理论分析

---

## 后续改进方向

### 短期改进 (1-2周)

1. **完善路由协议**
   - 实现完整的地理贪婪路由
   - 处理路由空洞问题
   - 添加路由缓存

2. **增强拥塞控制**
   - 实现端到端流控
   - 动态调整发送速率
   - 公平性保证

3. **改进可视化**
   - 3D网络拓扑
   - 实时数据流动画
   - 能量热图

### 中期改进 (1-2月)

1. **多种MAC协议对比**
   - ALOHA vs CSMA vs TDMA
   - 性能对比分析
   - 场景适应性研究

2. **复杂场景测试**
   - 节点移动性影响
   - 不同流量模式
   - 网络拓扑变化

3. **与其他协议对比**
   - CODA协议
   - ECODA协议
   - 发表论文

### 长期改进 (3-6月)

1. **硬件原型**
   - 水声通信硬件
   - 实际测试验证
   - 参数校准

2. **机器学习优化**
   - 基于强化学习的路由
   - 拥塞预测
   - 动态参数调整

3. **应用场景扩展**
   - 海洋监测
   - 水下机器人协同
   - 离岸石油平台监控

---

## 参考资料

### 学术论文
1. Underwater Acoustic Sensor Networks: Recent Advances and Future Challenges
2. Hop-by-hop Congestion Control in Underwater Acoustic Networks
3. Energy-Efficient Routing Protocols for Underwater Sensor Networks

### NS-3文档
1. NS-3官方网站: https://www.nsnam.org/
2. UAN模块文档: https://www.nsnam.org/docs/models/html/uan.html
3. NS-3教程: https://www.nsnam.org/documentation/

### 水声通信
1. Principles of Underwater Sound (R. J. Urick)
2. Underwater Acoustic Networking Techniques (Dario Pompili)
3. Acoustic Communications in Water (Xavier Lurton)

---

## 技术支持

### 联系方式
- 项目作者: uplf
- 邮箱: [你的邮箱]
- GitHub: [项目仓库]

### 问题反馈
如遇到问题,请提供:
1. 详细的错误信息
2. NS-3版本
3. 操作系统信息
4. 修改过的参数
5. 重现步骤

---

## 致谢

感谢NS-3开发团队提供优秀的网络仿真平台!
祝你在闪耀杯比赛中取得好成绩! 🏆
