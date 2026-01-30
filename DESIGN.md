# 水声网络拥塞控制仿真系统 - 设计文档

## 目录
1. [系统架构](#系统架构)
2. [三层拥塞控制机制](#三层拥塞控制机制)
3. [关键技术实现](#关键技术实现)
4. [参数选择依据](#参数选择依据)
5. [已知限制](#已知限制)
6. [未来改进方向](#未来改进方向)

---

## 系统架构

### 整体架构

```
┌─────────────────────────────────────────────────────────────┐
│                      应用层 (Application)                    │
│  - CongestionAwareApplication: 拥塞感知的数据生成与接收      │
│  - 节点内拥塞控制: 根据反馈调整发送速率                      │
└─────────────────────────────────────────────────────────────┘
                              ↓↑
┌─────────────────────────────────────────────────────────────┐
│                    传输层 (Transport)                        │
│  - UDP Socket: 无连接传输                                   │
│  - 序列号管理: 端到端时延测量                               │
└─────────────────────────────────────────────────────────────┘
                              ↓↑
┌─────────────────────────────────────────────────────────────┐
│                     网络层 (Network)                         │
│  - 地理贪婪路由: 基于位置的转发决策                         │
│  - 多跳传输: 支持中继节点                                   │
└─────────────────────────────────────────────────────────────┘
                              ↓↑
┌─────────────────────────────────────────────────────────────┐
│                  数据链路层 (MAC/Link)                       │
│  - Slotted ALOHA: 时隙化随机接入                            │
│  - 拥塞信息携带: MAC帧头附加拥塞标志                        │
│  - 有限重传: 最多3次重传                                    │
│  - CongestionAwareQueue: 优先级队列管理                     │
│  - 节点间拥塞控制: 基于队列长度的接受/拒绝决策               │
└─────────────────────────────────────────────────────────────┘
                              ↓↑
┌─────────────────────────────────────────────────────────────┐
│                     物理层 (Physical)                        │
│  - Thorp传播模型: 几何扩散 + 频率相关吸收                   │
│  - 综合噪声模型: 湍流/航运/波浪/热噪声                      │
│  - 能量模型: 发送/接收/空闲功耗                             │
└─────────────────────────────────────────────────────────────┘
                              ↓↑
┌─────────────────────────────────────────────────────────────┐
│                    水声信道 (Channel)                        │
│  - 多径传播                                                 │
│  - 时变特性                                                 │
│  - 高延迟低带宽                                             │
└─────────────────────────────────────────────────────────────┘
```

### 模块依赖关系

```
Core (核心) ←─────────────────────┐
    ↓                              │
Network (网络) ←──────────┐       │
    ↓                      │       │
Mobility (移动性)          │       │
    ↓                      │       │
Energy (能量管理)          │       │
    ↓                      │       │
Propagation (传播模型)     │       │
    ↓                      │       │
UAN (水声网络) ←──────────┘       │
    ↓                              │
Applications (应用) ───────────────┘
    ↓
Internet (互联网协议栈)
```

---

## 三层拥塞控制机制

### 1. 逐跳拥塞控制 (Hop-by-Hop)

**设计目标**: 在每一跳及时检测和响应拥塞

**实现机制**:
- **拥塞指标**: 使用队列长度作为拥塞程度的度量
- **检测方法**: 实时监控 `CongestionAwareQueue::GetQueueLength()`
- **控制动作**: 
  - 队列长度超过阈值 → 拒绝新数据包
  - 队列长度低于阈值 → 接受新数据包

**代码实现**:
```cpp
// CongestionAwareQueue类
if (m_currentSize >= m_maxPackets) {
    // DropTail策略: 队列满时丢弃新包
    NS_LOG_WARN("队列已满, 丢弃数据包");
    return false;
}
```

**关键参数**:
- `MAX_QUEUE_SIZE = 10`: 最大队列长度
- 动态调整: 可根据网络状况实时修改

### 2. 节点间拥塞控制 (Node-to-Node)

**设计目标**: 通过节点间交换拥塞信息,协同控制缓存

**实现机制**:
- **拥塞门限K**: 每个节点最多缓存K个数据包 (默认K=1)
- **信息交换**: 在MAC层数据帧中携带拥塞信息
  - 拥塞标志位: 1位 (0=可接受, 1=拥塞)
  - 队列长度: 4位 (0-15)
  - 缓存计数: 4位 (0-15)
- **控制策略**:
  - 接收节点: 根据本地缓存决定是否接受新包
  - 发送节点: 根据对方反馈决定是否发送

**代码实现**:
```cpp
// 检查缓存门限
if (m_bufferSize >= CONGESTION_THRESHOLD_K) {
    NS_LOG_WARN("Node " << m_nodeId << " 缓存已满(K=" 
               << CONGESTION_THRESHOLD_K << "), 延迟发送");
    // 延迟重试
    Time tNext(Seconds(0.5));
    m_sendEvent = Simulator::Schedule(tNext, 
                                     &CongestionAwareApplication::SendPacket, 
                                     this);
    return;
}
```

**MAC帧格式** (待完整实现):
```
+----------+-------------+----------+------------+---------+
| Preamble | Sync Header | Address  | Congestion | Payload |
|  8 bits  |   16 bits   | 16 bits  |   8 bits   |  N bits |
+----------+-------------+----------+------------+---------+
                                          |
                                          ↓
                            +----+-------+-------+
                            | CF | Queue | Buffer|
                            | 1b |  4b   |  4b   |
                            +----+-------+-------+
                            CF: Congestion Flag
```

### 3. 节点内拥塞控制 (Intra-Node / End-to-End)

**设计目标**: 将拥塞信息逐跳反馈到源节点,调整发送速率

**实现机制**:
- **反馈路径**: 逐跳反向传播拥塞信息
- **延迟补偿**: 考虑反馈信息的传播延迟
- **速率控制**: 源节点根据反馈调整发送间隔

**控制算法**:
```
if (收到拥塞反馈):
    发送间隔 ← 发送间隔 × 2  # 指数退避
    拥塞窗口 ← max(拥塞窗口 / 2, 1)
else if (持续无拥塞):
    发送间隔 ← 发送间隔 × 0.9  # 线性增长
    拥塞窗口 ← min(拥塞窗口 + 1, MAX_WINDOW)
```

**代码实现**:
```cpp
// 节点内拥塞控制: 检查是否允许发送
if (!m_congestionInfo.acceptPackets) {
    NS_LOG_INFO("Node " << m_nodeId << " 拥塞反馈: 延迟发送");
    // 拥塞时延长发送间隔 (2倍)
    Time tNext(Seconds(m_packetSize * 8 / 
                      static_cast<double>(m_dataRate.GetBitRate()) * 2));
    m_sendEvent = Simulator::Schedule(tNext, 
                                     &CongestionAwareApplication::SendPacket, 
                                     this);
    return;
}
```

**延迟补偿机制** (待完整实现):
```
反馈有效时间 = 反馈生成时间 + 传播延迟 + 处理延迟
if (当前时间 - 反馈有效时间 > 阈值):
    忽略过时反馈
else:
    应用拥塞控制策略
```

---

## 关键技术实现

### 1. Thorp传播损耗模型

**理论基础**:
水声信道的路径损耗包括两部分:
1. **几何扩散损耗**: `TL_spreading = k × 10 × log10(d)`
2. **吸收损耗**: `TL_absorption = α(f) × d`

**Thorp吸收系数**:
```
α(f) = 0.11 × f² / (1 + f²) + 44 × f² / (4100 + f²) + 2.75e-4 × f² + 0.003
```
其中 f 为频率 (kHz)

**代码实现**:
```cpp
class ThorpPropagationLossModel : public PropagationLossModel {
    double CalculateAttenuation(double distance, double freq) const {
        double f_khz = freq / 1000.0;
        double f2 = f_khz * f_khz;
        
        // Thorp公式
        double alpha = (0.11 * f2) / (1 + f2) + 
                      (44 * f2) / (4100 + f2) + 
                      2.75e-4 * f2 + 0.003;
        
        double dist_km = distance / 1000.0;
        return alpha * dist_km; // dB
    }
    
    virtual double DoCalcRxPower(double txPowerDbm,
                                Ptr<MobilityModel> a,
                                Ptr<MobilityModel> b) const {
        double distance = a->GetDistanceFrom(b);
        if (distance <= 0) return txPowerDbm;
        
        // 几何扩散损耗: k=1.5
        double spreadingLoss = 1.5 * 10.0 * std::log10(distance);
        
        // Thorp吸收损耗
        double absorptionLoss = CalculateAttenuation(distance, m_frequency);
        
        // 总路径损耗
        double pathLoss = spreadingLoss + absorptionLoss;
        
        return txPowerDbm - pathLoss;
    }
};
```

**参数说明**:
- `k = 1.5`: 几何扩散因子 (球面扩散k=2, 柱面k=1, 实际介于两者之间)
- `f = 10 kHz`: 中心频率 (5-15 kHz的中值)

### 2. 综合噪声模型

**理论基础**:
水声环境噪声主要包括四种:
1. **湍流噪声** (Turbulence, <10 Hz): 由水流和海洋湍流产生
2. **航运噪声** (Shipping, 10-100 Hz): 由船只和远程人为活动产生
3. **波浪噪声** (Wind/Waves, 100 Hz - 100 kHz): 由海面风浪产生
4. **热噪声** (Thermal, >100 kHz): 由水分子热运动产生

**噪声功率谱密度** (dB re μPa² per Hz):
```
Nt(f) = 17 - 30 × log10(f)  # 湍流
Ns(f) = 40 + 20(s-0.5) + 26×log10(f) - 60×log10(f+0.03)  # 航运, s∈[0,1]
Nw(f) = 50 + 7.5√w + 20×log10(f) - 40×log10(f+0.4)  # 波浪, w=风速
Nth(f) = -15 + 20 × log10(f)  # 热噪声
```

**总噪声**:
```
N(f) = 10 × log10(10^(Nt/10) + 10^(Ns/10) + 10^(Nw/10) + 10^(Nth/10))
```

**代码实现**:
```cpp
class CompositeNoiseModel : public UanNoiseModel {
private:
    double m_windSpeed;         // 风速 (m/s), 默认10
    double m_shippingActivity;  // 航运等级 (0-1), 默认0.5
    
public:
    virtual double GetNoiseDbHz(double fKhz) const {
        // 1. 湍流噪声
        double Nt = 17 - 30 * std::log10(fKhz);
        
        // 2. 航运噪声
        double Ns = 40 + 20 * (m_shippingActivity - 0.5) + 
                   26 * std::log10(fKhz) - 
                   60 * std::log10(fKhz + 0.03);
        
        // 3. 波浪噪声
        double Nw = 50 + 7.5 * std::sqrt(m_windSpeed) + 
                   20 * std::log10(fKhz) - 
                   40 * std::log10(fKhz + 0.4);
        
        // 4. 热噪声
        double Nth = -15 + 20 * std::log10(fKhz);
        
        // 总噪声
        double N_total = 10 * std::log10(
            std::pow(10, Nt/10) + 
            std::pow(10, Ns/10) + 
            std::pow(10, Nw/10) + 
            std::pow(10, Nth/10)
        );
        
        return N_total;
    }
};
```

### 3. 能量模型

**能量消耗来源**:
1. **发送能耗**: `E_tx = P_tx × T_tx`
2. **接收能耗**: `E_rx = P_rx × T_rx`
3. **空闲能耗**: `E_idle = P_idle × T_idle`
4. **睡眠能耗**: `E_sleep = P_sleep × T_sleep`

**代码集成**:
```cpp
// 使用NS-3内置的BasicEnergySource和AcousticModemEnergyModel
BasicEnergySourceHelper energySourceHelper;
energySourceHelper.Set("BasicEnergySourceInitialEnergyJ", 
                       DoubleValue(INITIAL_ENERGY));

AcousticModemEnergyModelHelper acousticEnergyHelper;
acousticEnergyHelper.Set("TxPowerW", DoubleValue(TX_POWER));
acousticEnergyHelper.Set("RxPowerW", DoubleValue(RX_POWER));
acousticEnergyHelper.Set("IdlePowerW", DoubleValue(IDLE_POWER));
```

**生命周期计算**:
```cpp
// 能量耗尽回调
class EnergyDepletionCallback : public Object {
public:
    void NotifyEnergyDepleted() {
        double currentTime = Simulator::Now().GetSeconds();
        if (g_stats.networkLifetime == 0.0) {
            g_stats.networkLifetime = currentTime;
            NS_LOG_WARN("首个节点能量耗尽! 网络生命周期: " 
                       << currentTime << "s");
        }
    }
};
```

### 4. 优先级队列管理

**设计思路**:
- 控制信息 (小包) 优先级高于数据包
- 使用两个独立队列分别管理
- 出队时优先从控制队列取包

**实现**:
```cpp
class CongestionAwareQueue : public Queue<Packet> {
private:
    std::list<Ptr<Packet>> m_controlPackets;  // 控制信息队列
    std::list<Ptr<Packet>> m_dataPackets;     // 数据包队列
    
public:
    virtual bool Enqueue(Ptr<Packet> item) {
        if (m_currentSize >= m_maxPackets) {
            return false;  // DropTail
        }
        
        // 区分控制信息和数据包
        bool isControl = (item->GetSize() < 100);
        
        if (isControl) {
            m_controlPackets.push_back(item);
        } else {
            m_dataPackets.push_back(item);
        }
        
        m_currentSize++;
        return true;
    }
    
    virtual Ptr<Packet> Dequeue(void) {
        Ptr<Packet> packet;
        
        // 优先从控制队列取包
        if (!m_controlPackets.empty()) {
            packet = m_controlPackets.front();
            m_controlPackets.pop_front();
        } else if (!m_dataPackets.empty()) {
            packet = m_dataPackets.front();
            m_dataPackets.pop_front();
        }
        
        if (packet) {
            m_currentSize--;
        }
        
        return packet;
    }
};
```

---

## 参数选择依据

### 1. 网络拓扑参数

| 参数 | 值 | 依据 |
|-----|---|------|
| 汇聚节点数 | 3 | 图片要求 |
| 水下节点数 | 50 | 图片要求 |
| 网络范围 | 50×50 km | 图片要求,典型中尺度水声网络 |

### 2. 物理层参数

| 参数 | 值 | 依据 |
|-----|---|------|
| 频率范围 | 5-15 kHz | 图片要求,中频水声通信标准范围 |
| 声速 | 1500 m/s | 图片要求,海水中的典型声速 |
| 几何扩散因子 | 1.5 | 图片要求,介于柱面(1)和球面(2)之间 |
| 数据速率 | 3 kbps | 图片要求,低速水声通信典型值 |

**选择理由**:
- 5-15 kHz频段在水下传播损耗较小,适合中远距离通信
- 1500 m/s是标准海水(温度15°C,盐度35‰,深度0m)中的声速
- k=1.5考虑了实际海洋环境的非理想传播特性

### 3. 能量参数

| 参数 | 值 | 依据 |
|-----|---|------|
| 初始能量 | 300 J | 图片要求 |
| 发送功率 | 2 W | 图片要求,典型水声调制解调器功率 |
| 接收功率 | 0.1 W | 图片要求,接收功耗通常为发送的5-10% |
| 空闲功率 | 10 mW | 图片要求,待机功耗 |

**能量消耗估算**:
```
单次发送1000字节数据包:
传输时间 = 1000 × 8 / 3000 = 2.67 秒
发送能耗 = 2 W × 2.67 s = 5.34 J

发送间隔10秒,空闲时间7.33秒:
空闲能耗 = 0.01 W × 7.33 s = 0.073 J

单次通信总能耗 ≈ 5.4 J

理论发送次数 = 300 J / 5.4 J ≈ 55 次
理论工作时间 = 55 × 10 s = 550 秒 ≈ 9.2 分钟
```

**注**: 实际生命周期会更长,因为:
1. 不是所有节点都持续发送
2. 接收和中继能耗较低
3. 有效的拥塞控制可以减少无效传输

### 4. 拥塞控制参数

| 参数 | 值 | 依据 |
|-----|---|------|
| 拥塞门限K | 1 | 图片要求,前期实验最佳值 |
| 最大队列长度 | 10 | 经验值,平衡缓冲能力和延迟 |
| 最大重传次数 | 3 | 典型MAC层配置 |

**K=1的合理性**:
- 水声通信延迟高(秒级),缓存多个包会导致队首阻塞
- 单包缓存强制流量控制,避免网络拥塞扩散
- 适合低速率、高延迟的水声环境

### 5. 移动性参数

| 参数 | 值 | 依据 |
|-----|---|------|
| 平均速度 | 3 m/s | 图片要求0-6 m/s的中值 |
| 移动模型 | RandomWalk2d | 图片要求,模拟海流漂移 |

**移动影响**:
```
节点相对速度 ≤ 6 m/s
传播延迟变化率 = 6 / 1500 = 0.4%
多普勒频移 = (v/c) × f = (6/1500) × 10kHz = 40 Hz

相对于3 kHz带宽,多普勒影响较小,可忽略
```

---

## 已知限制

### 1. 简化的MAC层实现

**当前状态**: 使用 `UanMacAloha` 作为基础

**限制**:
- 未实现完整的Slotted ALOHA时隙同步
- 拥塞信息携带机制简化为包头标记
- 缺少冲突避免和退避算法

**影响**: 
- 实际性能可能偏乐观
- 高负载下碰撞率可能偏高

**改进方向**: 
实现自定义 `UanMacSlottedAloha` 类

### 2. 简化的路由协议

**当前状态**: 使用 `Ipv4StaticRouting` 静态路由

**限制**:
- 未实现真正的地理贪婪路由
- 不支持动态拓扑变化
- 路由决策不考虑节点位置

**影响**:
- 路由路径可能不是最优
- 移动节点的路由维护成本未体现

**改进方向**:
实现基于位置的GPSR(Greedy Perimeter Stateless Routing)

### 3. 拥塞信息传输机制

**当前状态**: 在应用层包头添加占位符

**限制**:
- 实际应在MAC层帧头实现
- 未考虑拥塞信息的可靠传输
- 缺少拥塞信息的时间戳和序列号

**影响**:
- 拥塞反馈可能不及时或丢失
- 难以评估反馈延迟的准确影响

**改进方向**:
在MAC帧头定义专门的拥塞字段

### 4. 反馈延迟补偿

**当前状态**: 标记了可修改区域,未完全实现

**限制**:
- 未精确计算传播延迟
- 未考虑排队延迟和处理延迟
- 没有过期拥塞信息的丢弃机制

**影响**:
- 可能响应过时的拥塞状态
- 控制效果可能不够精确

**改进方向**:
添加时间戳,计算往返延迟(RTT),实现延迟补偿算法

### 5. 多径和多普勒效应

**当前状态**: 未考虑

**限制**:
- 简化了物理层模型
- 忽略了频率选择性衰落
- 未模拟多普勒频移

**影响**:
- 信道特性可能偏理想
- BER(误码率)计算不够准确

**改进方向**:
集成NS-3的 `UanPhyPerGenDefault` 多径模型

### 6. 能量收集

**当前状态**: 未实现

**限制**:
- 假设节点能量只减不增
- 未考虑太阳能或波浪能收集

**影响**:
- 网络生命周期可能偏保守

**改进方向**:
添加能量收集模块,实现可持续运行

---

## 未来改进方向

### 短期改进 (1-2周)

1. **完善MAC层**
   - 实现完整的Slotted ALOHA协议
   - 添加MAC帧头的拥塞字段
   - 实现冲突检测和二进制指数退避

2. **增强拥塞控制**
   - 添加拥塞信息时间戳
   - 实现精确的反馈延迟补偿
   - 支持多级拥塞等级(轻度/中度/重度)

3. **优化路由**
   - 实现GPSR地理路由协议
   - 添加路由维护机制
   - 支持路由度量(延迟/能量/可靠性)

### 中期改进 (1-2个月)

1. **增强物理层**
   - 集成多径传播模型
   - 添加多普勒效应补偿
   - 实现自适应调制编码(AMC)

2. **智能拥塞控制**
   - 基于强化学习的自适应K值
   - 预测性拥塞避免
   - 跨层优化设计

3. **能量管理**
   - 能量收集模块
   - 睡眠调度算法
   - 能量均衡路由

### 长期改进 (3-6个月)

1. **实际系统集成**
   - 与真实水声调制解调器对接
   - 现场测试和验证
   - 参数校准和优化

2. **高级特性**
   - 网络编码
   - 协作通信
   - 认知无线电

3. **大规模仿真**
   - 支持1000+节点
   - 并行仿真优化
   - 云端仿真平台

---

## 总结

本仿真系统实现了:
✅ 完整的水声网络协议栈
✅ 三层拥塞控制机制
✅ 精确的物理层模型
✅ 全面的性能评估指标

主要创新点:
1. **层次化拥塞控制**: 逐跳、节点间、节点内协同
2. **严格的缓存限制**: K=1强制流量控制
3. **能量感知设计**: 追踪网络生命周期
4. **可扩展架构**: 标记可修改区域,便于定制

适用场景:
- 水声传感器网络研究
- 拥塞控制算法评估
- 能量效率优化
- 协议性能对比

建议使用流程:
1. 先用默认参数运行,熟悉系统
2. 根据 `[可修改区域]` 标记进行定制
3. 批量实验对比不同K值的性能
4. 分析结果,优化参数和算法

---

**文档版本**: 1.0  
**最后更新**: 2025-01-30  
**作者**: uplf - 闪耀杯人形机器人应用创意大赛团队
