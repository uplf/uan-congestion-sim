/* -*- Mode:C++; c-file-style:"gnu"; indent-tabs-mode:nil; -*- */
/*
 * 简化的地理贪婪路由协议
 * 用于水声传感器网络
 * 
 * 特点:
 * 1. 基于位置的贪婪转发
 * 2. 考虑节点能量和拥塞状态
 * 3. 适用于NS-3.29
 */

#ifndef SIMPLE_GEOGRAPHIC_ROUTING_H
#define SIMPLE_GEOGRAPHIC_ROUTING_H

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/mobility-module.h"
#include "ns3/energy-module.h"

namespace ns3 {

/**
 * \brief 简化的地理贪婪路由协议
 * 
 * 选择距离目标最近的邻居作为下一跳
 * 考虑邻居的能量和拥塞状态
 */
class SimpleGeographicRouting : public Object
{
public:
    static TypeId GetTypeId (void);
    SimpleGeographicRouting ();
    virtual ~SimpleGeographicRouting ();
    
    /**
     * 设置节点容器(用于查找邻居)
     */
    void SetNodes (NodeContainer nodes);
    
    /**
     * 设置能量源容器(用于检查能量)
     */
    void SetEnergySources (EnergySourceContainer sources);
    
    /**
     * 选择下一跳节点
     * \param currentNode 当前节点
     * \param destPosition 目标位置
     * \return 下一跳节点,如果没有找到返回NULL
     */
    Ptr<Node> SelectNextHop (Ptr<Node> currentNode, Vector destPosition);
    
    /**
     * 获取节点的邻居列表
     * \param node 当前节点
     * \return 邻居节点列表
     */
    std::vector<Ptr<Node>> GetNeighbors (Ptr<Node> node);
    
    /**
     * 设置通信范围
     */
    void SetCommunicationRange (double range);
    
    /**
     * 检查节点是否可用(有足够能量且未拥塞)
     */
    bool IsNodeAvailable (Ptr<Node> node);

private:
    NodeContainer m_nodes;
    EnergySourceContainer m_energySources;
    double m_commRange;                    // 通信范围
    double m_minEnergyThreshold;           // 最小能量门限
    
    /**
     * 计算两点间的距离
     */
    double CalculateDistance (Vector pos1, Vector pos2);
    
    /**
     * 获取节点的剩余能量
     */
    double GetNodeRemainingEnergy (Ptr<Node> node);
};

// ==================== 实现部分 ====================

TypeId
SimpleGeographicRouting::GetTypeId (void)
{
    static TypeId tid = TypeId ("ns3::SimpleGeographicRouting")
        .SetParent<Object> ()
        .SetGroupName ("Uan")
        .AddConstructor<SimpleGeographicRouting> ()
        .AddAttribute ("CommunicationRange",
                      "Maximum communication range in meters",
                      DoubleValue (20000.0),
                      MakeDoubleAccessor (&SimpleGeographicRouting::m_commRange),
                      MakeDoubleChecker<double> ())
        .AddAttribute ("MinEnergyThreshold",
                      "Minimum energy threshold in Joules",
                      DoubleValue (100.0),
                      MakeDoubleAccessor (&SimpleGeographicRouting::m_minEnergyThreshold),
                      MakeDoubleChecker<double> ());
    return tid;
}

SimpleGeographicRouting::SimpleGeographicRouting ()
    : m_commRange (20000.0),
      m_minEnergyThreshold (100.0)
{
}

SimpleGeographicRouting::~SimpleGeographicRouting ()
{
}

void
SimpleGeographicRouting::SetNodes (NodeContainer nodes)
{
    m_nodes = nodes;
}

void
SimpleGeographicRouting::SetEnergySources (EnergySourceContainer sources)
{
    m_energySources = sources;
}

void
SimpleGeographicRouting::SetCommunicationRange (double range)
{
    m_commRange = range;
}

double
SimpleGeographicRouting::CalculateDistance (Vector pos1, Vector pos2)
{
    double dx = pos1.x - pos2.x;
    double dy = pos1.y - pos2.y;
    double dz = pos1.z - pos2.z;
    return std::sqrt (dx*dx + dy*dy + dz*dz);
}

double
SimpleGeographicRouting::GetNodeRemainingEnergy (Ptr<Node> node)
{
    uint32_t nodeId = node->GetId ();
    if (nodeId < m_energySources.GetN ()) {
        Ptr<BasicEnergySource> source = DynamicCast<BasicEnergySource> (
            m_energySources.Get (nodeId));
        if (source) {
            return source->GetRemainingEnergy ();
        }
    }
    return 0.0;
}

bool
SimpleGeographicRouting::IsNodeAvailable (Ptr<Node> node)
{
    // 检查能量
    double energy = GetNodeRemainingEnergy (node);
    if (energy < m_minEnergyThreshold) {
        return false;
    }
    
    // TODO: 这里可以添加拥塞检查
    // 通过查询节点的队列长度来判断
    
    return true;
}

std::vector<Ptr<Node>>
SimpleGeographicRouting::GetNeighbors (Ptr<Node> node)
{
    std::vector<Ptr<Node>> neighbors;
    
    Ptr<MobilityModel> mobility = node->GetObject<MobilityModel> ();
    if (!mobility) {
        return neighbors;
    }
    
    Vector currentPos = mobility->GetPosition ();
    
    // 遍历所有节点,找到通信范围内的邻居
    for (uint32_t i = 0; i < m_nodes.GetN (); ++i) {
        Ptr<Node> neighbor = m_nodes.Get (i);
        
        // 跳过自己
        if (neighbor == node) {
            continue;
        }
        
        Ptr<MobilityModel> neighborMobility = neighbor->GetObject<MobilityModel> ();
        if (!neighborMobility) {
            continue;
        }
        
        Vector neighborPos = neighborMobility->GetPosition ();
        double distance = CalculateDistance (currentPos, neighborPos);
        
        // 在通信范围内
        if (distance <= m_commRange) {
            neighbors.push_back (neighbor);
        }
    }
    
    return neighbors;
}

Ptr<Node>
SimpleGeographicRouting::SelectNextHop (Ptr<Node> currentNode, Vector destPosition)
{
    // 获取当前节点位置
    Ptr<MobilityModel> mobility = currentNode->GetObject<MobilityModel> ();
    if (!mobility) {
        return 0;
    }
    
    Vector currentPos = mobility->GetPosition ();
    double currentDist = CalculateDistance (currentPos, destPosition);
    
    // 获取邻居列表
    std::vector<Ptr<Node>> neighbors = GetNeighbors (currentNode);
    
    // 如果没有邻居,无法转发
    if (neighbors.empty ()) {
        return 0;
    }
    
    // 贪婪选择:选择距离目标最近的可用邻居
    Ptr<Node> bestNode = 0;
    double minDistance = currentDist; // 只选择比当前节点更近的邻居
    
    for (auto& neighbor : neighbors) {
        // 检查节点是否可用
        if (!IsNodeAvailable (neighbor)) {
            continue;
        }
        
        Ptr<MobilityModel> neighborMobility = neighbor->GetObject<MobilityModel> ();
        Vector neighborPos = neighborMobility->GetPosition ();
        
        double distToDestination = CalculateDistance (neighborPos, destPosition);
        
        // 选择距离目标最近的邻居
        if (distToDestination < minDistance) {
            minDistance = distToDestination;
            bestNode = neighbor;
        }
    }
    
    return bestNode;
}

} // namespace ns3

#endif /* SIMPLE_GEOGRAPHIC_ROUTING_H */
