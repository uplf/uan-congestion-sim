# 水声网络仿真 - 快速参考手册

## 一、快速命令

### 编译和运行
```bash
# 方法1: 自动化脚本
./build.sh

# 方法2: 手动操作
cp uan-congestion-control.cc ~/ns-3-dev/scratch/
cd ~/ns-3-dev
./ns3 build
./ns3 run uan-congestion-control

# 方法3: 带日志
NS_LOG=UanCongestionControl ./ns3 run uan-congestion-control
```

### 结果分析
```bash
# 查看统计结果
cat ./uan-results/stats.txt

# 生成图表
python3 plot_results.py

# 参数对比测试
python3 compare_parameters.py
```

## 二、关键参数速查

### 网络拓扑
```cpp
NUM_SINK_NODES = 3          // 汇聚节点数
NUM_UNDERWATER_NODES = 50   // 水下节点数
AREA_SIZE = 50000.0         // 区域大小(米)
```

### 能量配置
```cpp
TX_POWER = 2.0              // 发送功率(W)
RX_POWER = 0.1              // 接收功率(W)
IDLE_POWER = 10e-3          // 空闲功率(W)
INITIAL_ENERGY_J = 3001.0   // 初始能量(J)
```

### 拥塞控制
```cpp
CONGESTION_THRESHOLD_K = 1  // 拥塞门限
```

### MAC层
```cpp
PACKET_SIZE = 1000.0        // 包大小(bytes)
DATA_RATE = 3000.0          // 速率(bps)
MAX_RETRIES = 3             // 重传次数
```

## 三、可修改位置标记

### [MODIFICATION_POINT_1] 拥塞信息传输
**位置**: 第98-113行
**当前**: MAC层头部携带
**可改为**: 
- 独立控制包
- RTS/CTS携带
- 信标帧携带

### [MODIFICATION_POINT_2] 队列模型
**位置**: 第180-208行
**当前**: FIFO + DropTail
**可改为**:
- 优先级队列
- RED算法
- 动态阈值

### [PARAMETER] 反馈延迟
**位置**: 第210行
```cpp
static constexpr double FEEDBACK_DELAY = 0.5; // 可修改
```

### [PARAMETER] 移动模型
**位置**: 第734行
```cpp
// 当前: RandomWaypoint
underwaterMobility.SetMobilityModel("ns3::RandomWaypointMobilityModel", ...);
// 可改为: RandomWalk2d, GaussMarkov, ConstantVelocity
```

### [PARAMETER] MAC协议
**位置**: 第779行
```cpp
// 当前: Slotted ALOHA
uan.SetMac("ns3::UanMacAloha");
// 可改为: UanMacRc, UanMacCw
```

## 四、调试命令

### 启用日志
```bash
# 全局日志
NS_LOG="*" ./ns3 run uan-congestion-control

# 特定模块
NS_LOG=UanCongestionControl:UanMacAloha ./ns3 run uan-congestion-control

# 日志级别
NS_LOG=UanCongestionControl:level_all ./ns3 run uan-congestion-control
```

### GDB调试
```bash
gdb --args ./build/scratch/uan-congestion-control
(gdb) break main
(gdb) run
(gdb) next
(gdb) print variable_name
```

### 内存检查
```bash
valgrind --leak-check=full ./ns3 run uan-congestion-control
```

## 五、性能指标

### 需要观察的指标
1. **PDR** (数据包投递率)
   - 目标: >80%
   - 位置: stats.txt

2. **平均时延**
   - 目标: <10秒
   - 位置: stats.txt, delay.txt

3. **网络能耗**
   - 监控: energy.txt
   - 分析: 能量曲线

4. **网络寿命**
   - 定义: 首个节点能量耗尽时间
   - 位置: stats.txt

## 六、常见配置组合

### 配置1: 高可靠性
```cpp
CONGESTION_THRESHOLD_K = 5
MAX_RETRIES = 5
PACKET_INTERVAL = 20.0
```

### 配置2: 低时延
```cpp
CONGESTION_THRESHOLD_K = 1
MAX_RETRIES = 2
队列大小 = 20
```

### 配置3: 长寿命
```cpp
TX_POWER = 1.0
PACKET_INTERVAL = 30.0
INITIAL_ENERGY_J = 10000.0
```

### 配置4: 平衡(推荐)
```cpp
CONGESTION_THRESHOLD_K = 2
TX_POWER = 1.8
MAX_RETRIES = 3
PACKET_INTERVAL = 15.0
```

## 七、文件说明

### 源码文件
- `uan-congestion-control.cc` - 主仿真程序
- `CMakeLists.txt` - CMake构建配置

### 脚本文件
- `build.sh` - 编译和运行脚本
- `plot_results.py` - 结果可视化
- `compare_parameters.py` - 参数对比测试

### 输出文件
- `uan-results/stats.txt` - 统计数据
- `uan-results/energy.txt` - 能量数据
- `uan-results/delay.txt` - 时延数据

## 八、troubleshooting速查

| 问题 | 可能原因 | 解决方法 |
|------|---------|---------|
| 编译失败 | NS-3未安装 | 检查NS-3路径 |
| 段错误 | 空指针 | 使用GDB调试 |
| PDR=0 | 通信范围小 | 增加COMMUNICATION_RANGE |
| 能耗过快 | 功率过高 | 降低TX_POWER |
| 时延过大 | 队列过长 | 减小队列大小 |

## 九、下一步TODO

- [ ] 实现地理贪婪路由
- [ ] 添加更多MAC协议支持
- [ ] 实现动态功率控制
- [ ] 增强可视化功能
- [ ] 添加更多测试用例
