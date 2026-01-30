/* -*- Mode:C++; c-file-style:"gnu"; indent-tabs-mode:nil; -*- */
/*
 * 水声网络拥塞控制仿真
 * 
 * 功能：实现水下传感器网络的逐跳和端到端拥塞控制
 * 作者：uplf
 * 日期：2025-01-30
 */

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/mobility-module.h"
#include "ns3/energy-module.h"
#include "ns3/uan-module.h"
#include "ns3/applications-module.h"
#include "ns3/internet-module.h"
#include "ns3/stats-module.h"
#include "simple-geographic-routing.h"

#include <fstream>
#include <vector>
#include <map>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("UanCongestionControl");

// ==================== 全局参数配置 ====================

// 网络拓扑参数
const uint32_t NUM_SINK_NODES = 3;        // 汇聚节点数量
const uint32_t NUM_UNDERWATER_NODES = 50; // 水下节点数量
const double AREA_SIZE = 50000.0;         // 网络区域 50km x 50km (单位:米)

// 通信参数 (来自表格)
const double TX_POWER = 2.0;              // 发送功率 2W
const double RX_POWER = 0.1;              // 接收功率 0.1W
const double IDLE_POWER = 10e-3;          // 空闲功率 10mW
const double INITIAL_ENERGY_J = 3001.0;   // 水下节点初始能量 3001J
const double SINK_ENERGY_J = 1000.0;      // 汇聚节点初始能量 1000J

// MAC层参数
const double PACKET_SIZE = 1000.0;        // 数据包大小 1000 bytes
const double DATA_RATE = 3000.0;          // 传输速率 3kbps
const double PROPAGATION_SPEED = 1500.0;  // 声速 1500 m/s
const double SLOT_TIME = 0.1;             // 时隙时间 0.1s
const uint32_t MAX_RETRIES = 3;           // 最大重传次数

// 拥塞控制参数
const uint32_t CONGESTION_THRESHOLD_K = 1; // 拥塞门限 K=1 (每个节点最多缓存1个数据包)
const double CONGESTION_INFO_INTERVAL = 1.0; // 拥塞信息交换间隔 1s

// 路由参数
const double COMMUNICATION_RANGE = 20000.0; // 通信半径 20km

// 应用层参数
const double PACKET_INTERVAL = 10.0;      // 平均数据包发送间隔 10s
const double SIMULATION_TIME = 3600.0;    // 仿真时间 1小时 (可调整)

// Thorp噪声模型参数
const double FREQUENCY_KHZ = 10.0;        // 中心频率 10kHz (5-15kHz范围内)
const double GEOMETRIC_SPREADING_K = 1.5; // 几何扩散因子

// 移动模型参数
const double MIN_SPEED = 0.0;             // 最小移动速度 0 m/s
const double MAX_SPEED = 6.0;             // 最大移动速度 6 m/s

// ==================== 自定义数据结构 ====================

// 时间戳标签 (用于计算端到端时延)
class TimestampTag : public Tag {
public:
    static TypeId GetTypeId (void);
    virtual TypeId GetInstanceTypeId (void) const;
    virtual uint32_t GetSerializedSize (void) const;
    virtual void Serialize (TagBuffer i) const;
    virtual void Deserialize (TagBuffer i);
    virtual void Print (std::ostream &os) const;
    
    void SetTimestamp (Time time);
    Time GetTimestamp (void) const;

private:
    uint64_t m_timestamp;
};

TypeId
TimestampTag::GetTypeId (void)
{
    static TypeId tid = TypeId ("TimestampTag")
        .SetParent<Tag> ()
        .AddConstructor<TimestampTag> ();
    return tid;
}

TypeId
TimestampTag::GetInstanceTypeId (void) const
{
    return GetTypeId ();
}

uint32_t
TimestampTag::GetSerializedSize (void) const
{
    return 8;
}

void
TimestampTag::Serialize (TagBuffer i) const
{
    i.WriteU64 (m_timestamp);
}

void
TimestampTag::Deserialize (TagBuffer i)
{
    m_timestamp = i.ReadU64 ();
}

void
TimestampTag::Print (std::ostream &os) const
{
    os << "Timestamp=" << m_timestamp;
}

void
TimestampTag::SetTimestamp (Time time)
{
    m_timestamp = time.GetNanoSeconds ();
}

Time
TimestampTag::GetTimestamp (void) const
{
    return NanoSeconds (m_timestamp);
}

// 节点状态信息
struct NodeStatus {
    uint32_t nodeId;
    uint32_t queueLength;          // 当前队列长度
    double remainingEnergy;        // 剩余能量
    Vector position;               // 节点位置
    bool isCongested;              // 是否拥塞
    uint64_t txPackets;            // 发送数据包数
    uint64_t rxPackets;            // 接收数据包数
    uint64_t droppedPackets;       // 丢弃数据包数
    double totalDelay;             // 累计时延
    double totalEnergyConsumed;    // 累计能量消耗
};

// 全局统计信息
struct GlobalStats {
    uint64_t totalSentPackets;
    uint64_t totalReceivedPackets;
    uint64_t totalDroppedPackets;
    double totalEnergyConsumed;
    double averageDelay;
    double networkLifetime;
    Time simulationStartTime;
    bool firstNodeDead;
};

// 全局变量
std::map<uint32_t, NodeStatus> g_nodeStatusMap;
GlobalStats g_stats;
std::ofstream g_statsFile;
std::ofstream g_energyFile;
std::ofstream g_delayFile;

// ==================== 拥塞控制相关类 ====================

/**
 * 拥塞信息数据包头
 * 
 * [MODIFICATION_POINT_1: 拥塞信息传输方式]
 * 当前设计：在MAC层数据帧头部携带拥塞信息
 * 包含字段：
 *   - 源节点ID
 *   - 队列长度
 *   - 是否拥塞标志
 *   - 剩余能量
 * 
 * 修改建议：可以改为独立的控制包或者使用RTS/CTS帧携带
 */
class CongestionHeader : public Header {
public:
    CongestionHeader ();
    virtual ~CongestionHeader ();
    
    static TypeId GetTypeId (void);
    virtual TypeId GetInstanceTypeId (void) const;
    virtual void Print (std::ostream &os) const;
    virtual uint32_t GetSerializedSize (void) const;
    virtual void Serialize (Buffer::Iterator start) const;
    virtual uint32_t Deserialize (Buffer::Iterator start);
    
    void SetSourceId (uint32_t id) { m_sourceId = id; }
    uint32_t GetSourceId () const { return m_sourceId; }
    
    void SetQueueLength (uint32_t length) { m_queueLength = length; }
    uint32_t GetQueueLength () const { return m_queueLength; }
    
    void SetCongested (bool congested) { m_congested = congested; }
    bool IsCongested () const { return m_congested; }
    
    void SetRemainingEnergy (double energy) { m_remainingEnergy = energy; }
    double GetRemainingEnergy () const { return m_remainingEnergy; }

private:
    uint32_t m_sourceId;
    uint32_t m_queueLength;
    bool m_congested;
    double m_remainingEnergy;
};

CongestionHeader::CongestionHeader ()
    : m_sourceId (0),
      m_queueLength (0),
      m_congested (false),
      m_remainingEnergy (0.0)
{
}

CongestionHeader::~CongestionHeader ()
{
}

TypeId
CongestionHeader::GetTypeId (void)
{
    static TypeId tid = TypeId ("ns3::CongestionHeader")
        .SetParent<Header> ()
        .SetGroupName ("Uan")
        .AddConstructor<CongestionHeader> ();
    return tid;
}

TypeId
CongestionHeader::GetInstanceTypeId (void) const
{
    return GetTypeId ();
}

void
CongestionHeader::Print (std::ostream &os) const
{
    os << "CongestionHeader: SourceId=" << m_sourceId
       << ", QueueLength=" << m_queueLength
       << ", Congested=" << m_congested
       << ", RemainingEnergy=" << m_remainingEnergy;
}

uint32_t
CongestionHeader::GetSerializedSize (void) const
{
    return sizeof(uint32_t) * 2 + sizeof(bool) + sizeof(double);
}

void
CongestionHeader::Serialize (Buffer::Iterator start) const
{
    start.WriteHtonU32 (m_sourceId);
    start.WriteHtonU32 (m_queueLength);
    start.WriteU8 (m_congested ? 1 : 0);
    
    // 安全的double序列化方式
    union {
        double d;
        uint64_t u;
    } converter;
    converter.d = m_remainingEnergy;
    start.WriteHtonU64 (converter.u);
}

uint32_t
CongestionHeader::Deserialize (Buffer::Iterator start)
{
    m_sourceId = start.ReadNtohU32 ();
    m_queueLength = start.ReadNtohU32 ();
    m_congested = (start.ReadU8 () == 1);
    
    // 安全的double反序列化方式
    union {
        double d;
        uint64_t u;
    } converter;
    converter.u = start.ReadNtohU64 ();
    m_remainingEnergy = converter.d;
    return GetSerializedSize ();
}

/**
 * 增强的队列类 - 支持拥塞控制
 * 
 * [MODIFICATION_POINT_2: 队列/缓存模型]
 * 当前设计：FIFO + DropTail
 * 特性：
 *   - 控制信息优先级高于数据包
 *   - 达到拥塞门限K时丢弃新到达的数据包
 *   - 支持拥塞反馈延迟模拟
 * 
 * 修改建议：
 *   - 可以改为优先级队列(PriorityQueue)
 *   - 可以实现RED(Random Early Detection)
 *   - 调整拥塞反馈延迟参数
 */
class CongestionAwareQueue : public Queue<Packet> {
public:
    static TypeId GetTypeId (void);
    CongestionAwareQueue ();
    virtual ~CongestionAwareQueue ();
    
    bool Enqueue (Ptr<Packet> packet);
    Ptr<Packet> Dequeue (void);
    Ptr<Packet> Remove (void);
    Ptr<const Packet> Peek (void) const;
    
    void SetCongestionThreshold (uint32_t threshold);
    uint32_t GetCongestionThreshold () const;
    bool IsCongested () const;
    
    // [PARAMETER: 拥塞反馈延迟] 
    // 当前值: 0.5秒 - 考虑水声信道传播延迟
    // 可修改此值来调整反馈灵敏度
    static constexpr double FEEDBACK_DELAY = 0.5;

private:
    uint32_t m_maxPackets;
    uint32_t m_congestionThreshold;
    std::deque<Ptr<Packet>> m_packets;
    
    bool IsControlPacket (Ptr<Packet> packet) const;
};

TypeId
CongestionAwareQueue::GetTypeId (void)
{
    static TypeId tid = TypeId ("ns3::CongestionAwareQueue")
        .SetParent<Queue<Packet>> ()
        .SetGroupName ("Uan")
        .AddConstructor<CongestionAwareQueue> ()
        .AddAttribute ("MaxPackets",
                      "The maximum number of packets accepted by this queue.",
                      UintegerValue (100),
                      MakeUintegerAccessor (&CongestionAwareQueue::m_maxPackets),
                      MakeUintegerChecker<uint32_t> ());
    return tid;
}

CongestionAwareQueue::CongestionAwareQueue ()
    : m_maxPackets (100),
      m_congestionThreshold (CONGESTION_THRESHOLD_K)
{
    // NS-3.29: Queue子类不能直接使用NS_LOG_FUNCTION
}

CongestionAwareQueue::~CongestionAwareQueue ()
{
    // NS-3.29: Queue子类不能直接使用NS_LOG_FUNCTION
}

bool
CongestionAwareQueue::Enqueue (Ptr<Packet> packet)
{
    // NS-3.29: 不使用NS_LOG_FUNCTION
    
    // 控制包优先入队
    if (IsControlPacket (packet)) {
        if (m_packets.size () < m_maxPackets) {
            m_packets.push_front (packet); // 控制包插入队首
            return true;
        }
        return false;
    }
    
    // 数据包检查拥塞状态
    if (m_packets.size () >= m_congestionThreshold) {
        // 触发拥塞丢包统计
        return false;
    }
    
    if (m_packets.size () < m_maxPackets) {
        m_packets.push_back (packet);
        return true;
    }
    
    return false; // DropTail行为
}

Ptr<Packet>
CongestionAwareQueue::Dequeue (void)
{
    // NS-3.29: 不使用NS_LOG_FUNCTION
    
    if (m_packets.empty ()) {
        return 0;
    }
    
    Ptr<Packet> packet = m_packets.front ();
    m_packets.pop_front ();
    return packet;
}

Ptr<Packet>
CongestionAwareQueue::Remove (void)
{
    return Dequeue ();
}

Ptr<const Packet>
CongestionAwareQueue::Peek (void) const
{
    // NS-3.29: 不使用NS_LOG_FUNCTION
    
    if (m_packets.empty ()) {
        return 0;
    }
    
    return m_packets.front ();
}

void
CongestionAwareQueue::SetCongestionThreshold (uint32_t threshold)
{
    m_congestionThreshold = threshold;
}

uint32_t
CongestionAwareQueue::GetCongestionThreshold () const
{
    return m_congestionThreshold;
}

bool
CongestionAwareQueue::IsCongested () const
{
    return m_packets.size () >= m_congestionThreshold;
}

bool
CongestionAwareQueue::IsControlPacket (Ptr<Packet> packet) const
{
    // 简化判断：检查包大小，控制包通常很小
    // 实际实现中应该检查包头类型
    return packet->GetSize () < 100;
}

// ==================== 应用层 ====================

/**
 * 水声传感器应用
 * 用于源节点生成数据包
 */
class UanSensorApplication : public Application {
public:
    static TypeId GetTypeId (void);
    UanSensorApplication ();
    virtual ~UanSensorApplication ();
    
    void Setup (Ptr<Socket> socket, Address sinkAddress, 
                uint32_t packetSize, uint32_t nPackets, 
                Time interval);

private:
    virtual void StartApplication (void);
    virtual void StopApplication (void);
    
    void ScheduleTransmit (Time dt);
    void SendPacket (void);
    
    Ptr<Socket> m_socket;
    Address m_sinkAddress;
    uint32_t m_packetSize;
    uint32_t m_nPackets;
    Time m_interval;
    EventId m_sendEvent;
    uint32_t m_packetsSent;
};

TypeId
UanSensorApplication::GetTypeId (void)
{
    static TypeId tid = TypeId ("ns3::UanSensorApplication")
        .SetParent<Application> ()
        .SetGroupName ("Uan")
        .AddConstructor<UanSensorApplication> ();
    return tid;
}

UanSensorApplication::UanSensorApplication ()
    : m_socket (0),
      m_sinkAddress (),
      m_packetSize (0),
      m_nPackets (0),
      m_interval (Seconds (0)),
      m_sendEvent (),
      m_packetsSent (0)
{
}

UanSensorApplication::~UanSensorApplication ()
{
    m_socket = 0;
}

void
UanSensorApplication::Setup (Ptr<Socket> socket, Address sinkAddress,
                              uint32_t packetSize, uint32_t nPackets,
                              Time interval)
{
    m_socket = socket;
    m_sinkAddress = sinkAddress;
    m_packetSize = packetSize;
    m_nPackets = nPackets;
    m_interval = interval;
}

void
UanSensorApplication::StartApplication (void)
{
    m_socket->Bind ();
    m_socket->Connect (m_sinkAddress);
    SendPacket ();
}

void
UanSensorApplication::StopApplication (void)
{
    if (m_sendEvent.IsRunning ()) {
        Simulator::Cancel (m_sendEvent);
    }
    if (m_socket) {
        m_socket->Close ();
    }
}

void
UanSensorApplication::ScheduleTransmit (Time dt)
{
    m_sendEvent = Simulator::Schedule (dt, &UanSensorApplication::SendPacket, this);
}

void
UanSensorApplication::SendPacket (void)
{
    Ptr<Packet> packet = Create<Packet> (m_packetSize);
    
    // 添加时间戳用于计算端到端时延
    TimestampTag timestamp;
    timestamp.SetTimestamp (Simulator::Now ());
    packet->AddByteTag (timestamp); // NS-3.29使用ByteTag
    
    m_socket->Send (packet);
    m_packetsSent++;
    
    g_stats.totalSentPackets++;
    
    if (m_packetsSent < m_nPackets) {
        ScheduleTransmit (m_interval);
    }
}

/**
 * 水声汇聚节点应用
 * 用于接收数据包并统计
 */
class UanSinkApplication : public Application {
public:
    static TypeId GetTypeId (void);
    UanSinkApplication ();
    virtual ~UanSinkApplication ();
    
    void Setup (Ptr<Socket> socket);

private:
    virtual void StartApplication (void);
    virtual void StopApplication (void);
    
    void HandleRead (Ptr<Socket> socket);
    
    Ptr<Socket> m_socket;
    uint32_t m_packetsReceived;
};

TypeId
UanSinkApplication::GetTypeId (void)
{
    static TypeId tid = TypeId ("ns3::UanSinkApplication")
        .SetParent<Application> ()
        .SetGroupName ("Uan")
        .AddConstructor<UanSinkApplication> ();
    return tid;
}

UanSinkApplication::UanSinkApplication ()
    : m_socket (0),
      m_packetsReceived (0)
{
}

UanSinkApplication::~UanSinkApplication ()
{
    m_socket = 0;
}

void
UanSinkApplication::Setup (Ptr<Socket> socket)
{
    m_socket = socket;
}

void
UanSinkApplication::StartApplication (void)
{
    m_socket->Bind ();
    m_socket->SetRecvCallback (MakeCallback (&UanSinkApplication::HandleRead, this));
}

void
UanSinkApplication::StopApplication (void)
{
    if (m_socket) {
        m_socket->Close ();
        m_socket->SetRecvCallback (MakeNullCallback<void, Ptr<Socket>> ());
    }
}

void
UanSinkApplication::HandleRead (Ptr<Socket> socket)
{
    Ptr<Packet> packet;
    Address from;
    
    while ((packet = socket->RecvFrom (from))) {
        m_packetsReceived++;
        g_stats.totalReceivedPackets++;
        
        // 计算端到端时延
        TimestampTag timestamp;
        if (packet->FindFirstMatchingByteTag (timestamp)) {
            Time delay = Simulator::Now () - timestamp.GetTimestamp ();
            g_stats.averageDelay += delay.GetSeconds ();
            
            // 记录时延数据
            g_delayFile << Simulator::Now ().GetSeconds () << " "
                       << delay.GetSeconds () << std::endl;
        }
    }
}

// ==================== 辅助函数 ====================

/**
 * 能量耗尽回调函数
 */
void
EnergyDepletionCallback (uint32_t nodeId)
{
    NS_LOG_INFO ("Node " << nodeId << " energy depleted at " 
                 << Simulator::Now ().GetSeconds () << "s");
    
    if (!g_stats.firstNodeDead) {
        g_stats.networkLifetime = Simulator::Now ().GetSeconds ();
        g_stats.firstNodeDead = true;
        
        NS_LOG_UNCOND ("Network lifetime: " << g_stats.networkLifetime << "s");
    }
    
    // 停止该节点的所有活动
    // 这里可以添加更多处理逻辑
}

/**
 * 能量剩余回调函数
 */
void
EnergyRemainingCallback (uint32_t nodeId, double remainingEnergy)
{
    if (g_nodeStatusMap.find (nodeId) != g_nodeStatusMap.end ()) {
        g_nodeStatusMap[nodeId].remainingEnergy = remainingEnergy;
    }
}

/**
 * 周期性统计函数
 */
void
PeriodicStatsUpdate ()
{
    // 更新统计文件
    double totalEnergy = 0.0;
    uint32_t aliveNodes = 0;
    
    for (auto& kv : g_nodeStatusMap) {
        totalEnergy += (kv.second.remainingEnergy);
        if (kv.second.remainingEnergy > 0) {
            aliveNodes++;
        }
    }
    
    g_energyFile << Simulator::Now ().GetSeconds () << " "
                << totalEnergy << " "
                << aliveNodes << std::endl;
    
    // 每10秒更新一次
    Simulator::Schedule (Seconds (10.0), &PeriodicStatsUpdate);
}

/**
 * 周期性能量监测函数 (NS-3.29使用)
 * 用于监测节点能量并检测能量耗尽
 */
void
PeriodicEnergyMonitoring (EnergySourceContainer sources)
{
    for (uint32_t i = 0; i < sources.GetN (); ++i) {
        Ptr<BasicEnergySource> source = DynamicCast<BasicEnergySource> (sources.Get (i));
        if (source) {
            double remaining = source->GetRemainingEnergy ();
            
            // 更新节点状态
            if (g_nodeStatusMap.find (i) != g_nodeStatusMap.end ()) {
                g_nodeStatusMap[i].remainingEnergy = remaining;
            }
            
            // 检测能量耗尽
            if (remaining <= 0.0 && !g_stats.firstNodeDead) {
                EnergyDepletionCallback (i);
            }
        }
    }
    
    // 每5秒检查一次
    Simulator::Schedule (Seconds (5.0), &PeriodicEnergyMonitoring, sources);
}

/**
 * 初始化节点位置
 * 汇聚节点位于海面，水下节点随机分布
 */
void
SetupNodePositions (NodeContainer& sinkNodes, NodeContainer& underwaterNodes)
{
    // 汇聚节点位于海面 (z=0)
    Ptr<ListPositionAllocator> sinkPositionAlloc = CreateObject<ListPositionAllocator> ();
    for (uint32_t i = 0; i < NUM_SINK_NODES; ++i) {
        double x = (i + 1) * AREA_SIZE / (NUM_SINK_NODES + 1);
        double y = AREA_SIZE / 2.0;
        sinkPositionAlloc->Add (Vector (x, y, 0.0));
        
        NS_LOG_INFO ("Sink node " << i << " at (" << x << ", " << y << ", 0)");
    }
    
    MobilityHelper sinkMobility;
    sinkMobility.SetPositionAllocator (sinkPositionAlloc);
    sinkMobility.SetMobilityModel ("ns3::ConstantPositionMobilityModel");
    sinkMobility.Install (sinkNodes);
    
    // 水下节点随机分布
    // NS-3.29简化版: 先使用固定位置，验证基本功能后再启用移动
    Ptr<RandomBoxPositionAllocator> underwaterPosAlloc = CreateObject<RandomBoxPositionAllocator> ();
    Ptr<UniformRandomVariable> xVar = CreateObject<UniformRandomVariable> ();
    xVar->SetAttribute ("Min", DoubleValue (0.0));
    xVar->SetAttribute ("Max", DoubleValue (AREA_SIZE));
    Ptr<UniformRandomVariable> yVar = CreateObject<UniformRandomVariable> ();
    yVar->SetAttribute ("Min", DoubleValue (0.0));
    yVar->SetAttribute ("Max", DoubleValue (AREA_SIZE));
    Ptr<UniformRandomVariable> zVar = CreateObject<UniformRandomVariable> ();
    zVar->SetAttribute ("Min", DoubleValue (-100.0));
    zVar->SetAttribute ("Max", DoubleValue (-10.0));
    underwaterPosAlloc->SetAttribute ("X", PointerValue (xVar));
    underwaterPosAlloc->SetAttribute ("Y", PointerValue (yVar));
    underwaterPosAlloc->SetAttribute ("Z", PointerValue (zVar));
    
    // [PARAMETER: 移动模型]
    // 当前: ConstantPositionMobilityModel (固定位置，便于调试)
    // 验证基本功能后可改为: RandomWaypointMobilityModel, RandomWalk2dMobilityModel
    MobilityHelper underwaterMobility;
    underwaterMobility.SetPositionAllocator (underwaterPosAlloc);
    underwaterMobility.SetMobilityModel ("ns3::ConstantPositionMobilityModel");
    underwaterMobility.Install (underwaterNodes);
    
    NS_LOG_INFO ("Underwater nodes positioned randomly (static)");
    
    /* 如果要启用移动模型，取消注释以下代码并注释掉上面的ConstantPositionMobilityModel:
    underwaterMobility.SetMobilityModel ("ns3::RandomWaypointMobilityModel",
                                        "Speed", StringValue ("ns3::UniformRandomVariable[Min=" + 
                                                            std::to_string(MIN_SPEED) + "|Max=" + 
                                                            std::to_string(MAX_SPEED) + "]"),
                                        "Pause", StringValue ("ns3::ConstantRandomVariable[Constant=2.0]"),
                                        "PositionAllocator", PointerValue (underwaterPosAlloc));
    underwaterMobility.Install (underwaterNodes);
    */
}

/**
 * 配置UAN物理层和信道
 */
Ptr<UanChannel>
SetupUanChannel ()
{
    // 创建信道
    Ptr<UanChannel> channel = CreateObject<UanChannel> ();
    
    // [PARAMETER: Thorp噪声模型]
    // 几何扩散因子 k=1.5，频率 5-15 kHz
    Ptr<UanNoiseModelDefault> noiseModel = CreateObject<UanNoiseModelDefault> ();
    channel->SetNoiseModel (noiseModel);
    
    // [PARAMETER: 传播模型]
    // Thorp衰减模型，几何扩散
    Ptr<UanPropModelThorp> propModel = CreateObject<UanPropModelThorp> ();
    channel->SetPropagationModel (propModel);
    
    return channel;
}

// ==================== 主函数 ====================

int
main (int argc, char *argv[])
{
    // 命令行参数
    std::string outputDir = "./uan-results/";
    
    CommandLine cmd;
    cmd.AddValue ("outputDir", "Output directory for results", outputDir);
    cmd.Parse (argc, argv);
    
    // 创建输出目录
    system (("mkdir -p " + outputDir).c_str ());
    
    // 打开统计文件
    g_statsFile.open (outputDir + "stats.txt");
    g_energyFile.open (outputDir + "energy.txt");
    g_delayFile.open (outputDir + "delay.txt");
    
    // 初始化全局统计
    g_stats.totalSentPackets = 0;
    g_stats.totalReceivedPackets = 0;
    g_stats.totalDroppedPackets = 0;
    g_stats.totalEnergyConsumed = 0.0;
    g_stats.averageDelay = 0.0;
    g_stats.networkLifetime = 0.0;
    g_stats.simulationStartTime = Simulator::Now ();
    g_stats.firstNodeDead = false;
    
    NS_LOG_UNCOND ("========================================");
    NS_LOG_UNCOND ("水声网络拥塞控制仿真");
    NS_LOG_UNCOND ("========================================");
    NS_LOG_UNCOND ("汇聚节点数: " << NUM_SINK_NODES);
    NS_LOG_UNCOND ("水下节点数: " << NUM_UNDERWATER_NODES);
    NS_LOG_UNCOND ("拥塞门限 K: " << CONGESTION_THRESHOLD_K);
    NS_LOG_UNCOND ("仿真时间: " << SIMULATION_TIME << "s");
    NS_LOG_UNCOND ("========================================");
    
    // 创建节点
    NodeContainer sinkNodes;
    sinkNodes.Create (NUM_SINK_NODES);
    
    NodeContainer underwaterNodes;
    underwaterNodes.Create (NUM_UNDERWATER_NODES);
    
    NodeContainer allNodes = NodeContainer (sinkNodes, underwaterNodes);
    
    // 设置节点位置和移动模型
    SetupNodePositions (sinkNodes, underwaterNodes);
    
    // 创建UAN信道
    Ptr<UanChannel> channel = SetupUanChannel ();
    
    // 配置UAN协议栈
    UanHelper uan;
    
    // [PARAMETER: MAC协议]
    // 当前使用 Slotted ALOHA
    // NS-3.29: 无法直接设置MaxTx,需要通过属性系统或修改源码
    // 可修改为 UanMacRc (带RTS/CTS) 或 UanMacCw (载波侦听)
    uan.SetMac ("ns3::UanMacAloha");
    
    NetDeviceContainer devices = uan.Install (allNodes, channel);
    
    // 配置能量模型
    BasicEnergySourceHelper energySourceHelper;
    EnergySourceContainer energySources;
    
    // 汇聚节点能量
    energySourceHelper.Set ("BasicEnergySourceInitialEnergyJ", DoubleValue (SINK_ENERGY_J));
    energySources.Add (energySourceHelper.Install (sinkNodes));
    
    // 水下节点能量
    energySourceHelper.Set ("BasicEnergySourceInitialEnergyJ", DoubleValue (INITIAL_ENERGY_J));
    energySources.Add (energySourceHelper.Install (underwaterNodes));
    
    // NS-3.29: 简化能量模型配置
    // 不使用UanPhyEnergyModelHelper(此版本可能不可用)
    // 能量消耗将通过BasicEnergySource自动跟踪
    
    // 周期性监测能量状态(代替回调)
    for (uint32_t i = 0; i < energySources.GetN (); ++i) {
        Ptr<BasicEnergySource> source = DynamicCast<BasicEnergySource> (energySources.Get (i));
        if (source) {
            // 初始化节点能量状态
            double initialEnergy = source->GetInitialEnergy ();
            if (g_nodeStatusMap.find (i) != g_nodeStatusMap.end ()) {
                g_nodeStatusMap[i].remainingEnergy = initialEnergy;
            }
        }
    }
    
    // 初始化节点状态
    for (uint32_t i = 0; i < allNodes.GetN (); ++i) {
        NodeStatus status;
        status.nodeId = i;
        status.queueLength = 0;
        status.remainingEnergy = (i < NUM_SINK_NODES) ? SINK_ENERGY_J : INITIAL_ENERGY_J;
        Ptr<MobilityModel> mobility = allNodes.Get (i)->GetObject<MobilityModel> ();
        status.position = mobility->GetPosition ();
        status.isCongested = false;
        status.txPackets = 0;
        status.rxPackets = 0;
        status.droppedPackets = 0;
        status.totalDelay = 0.0;
        status.totalEnergyConsumed = 0.0;
        
        g_nodeStatusMap[i] = status;
    }
    
    // TODO: 配置路由协议 (地理贪婪转发)
    // 注意：NS-3的UAN模块没有内置地理路由，需要自行实现或使用其他路由协议
    // 这里简化处理，使用点对点通信
    NS_LOG_UNCOND ("配置路由协议...");

    // 创建简化的地理路由
    Ptr<SimpleGeographicRouting> routing = CreateObject<SimpleGeographicRouting> ();
    routing->SetNodes (allNodes);
    routing->SetEnergySources (energySources);
    routing->SetCommunicationRange (COMMUNICATION_RANGE);

    NS_LOG_UNCOND ("路由协议配置完成");
    
    // 安装Internet协议栈 (用于Socket通信)
    InternetStackHelper internet;
    internet.Install (allNodes);
    
    // TODO: 配置应用层
    // 创建源节点应用和汇聚节点应用
    // 这里需要根据路由协议进行配置


    //////end for application

    NS_LOG_UNCOND ("配置完成，开始仿真...");
    
    // 启动周期性统计
    Simulator::Schedule (Seconds (10.0), &PeriodicStatsUpdate);
    
    // 启动周期性能量监测 (NS-3.29)
    Simulator::Schedule (Seconds (5.0), &PeriodicEnergyMonitoring, energySources);
    
    // 运行仿真
    Simulator::Stop (Seconds (SIMULATION_TIME));
    Simulator::Run ();
    
    // 计算最终统计
    double pdr = (g_stats.totalSentPackets > 0) ? 
                 (double)g_stats.totalReceivedPackets / g_stats.totalSentPackets * 100.0 : 0.0;
    
    double avgDelay = (g_stats.totalReceivedPackets > 0) ?
                     g_stats.averageDelay / g_stats.totalReceivedPackets : 0.0;
    
    double totalEnergyConsumed = 0.0;
    for (auto& kv : g_nodeStatusMap) {
        double initialEnergy = (kv.first < NUM_SINK_NODES) ? SINK_ENERGY_J : INITIAL_ENERGY_J;
        totalEnergyConsumed += (initialEnergy - kv.second.remainingEnergy);
    }
    
    // 输出结果
    NS_LOG_UNCOND ("========================================");
    NS_LOG_UNCOND ("仿真结果:");
    NS_LOG_UNCOND ("========================================");
    NS_LOG_UNCOND ("数据包投递率 (PDR): " << pdr << "%");
    NS_LOG_UNCOND ("发送数据包数: " << g_stats.totalSentPackets);
    NS_LOG_UNCOND ("接收数据包数: " << g_stats.totalReceivedPackets);
    NS_LOG_UNCOND ("丢弃数据包数: " << g_stats.totalDroppedPackets);
    NS_LOG_UNCOND ("平均端到端时延: " << avgDelay << "s");
    NS_LOG_UNCOND ("网络总能耗 (EC): " << totalEnergyConsumed << "J");
    NS_LOG_UNCOND ("网络生命周期: " << g_stats.networkLifetime << "s");
    NS_LOG_UNCOND ("========================================");
    
    // 写入统计文件
    g_statsFile << "PDR: " << pdr << "%" << std::endl;
    g_statsFile << "TotalSent: " << g_stats.totalSentPackets << std::endl;
    g_statsFile << "TotalReceived: " << g_stats.totalReceivedPackets << std::endl;
    g_statsFile << "TotalDropped: " << g_stats.totalDroppedPackets << std::endl;
    g_statsFile << "AvgDelay: " << avgDelay << "s" << std::endl;
    g_statsFile << "TotalEnergy: " << totalEnergyConsumed << "J" << std::endl;
    g_statsFile << "NetworkLifetime: " << g_stats.networkLifetime << "s" << std::endl;
    
    // 关闭文件
    g_statsFile.close ();
    g_energyFile.close ();
    g_delayFile.close ();
    
    Simulator::Destroy ();
    
    return 0;
}
