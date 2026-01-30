#!/usr/bin/env python3
# -*- coding: utf-8 -*-

"""
水声网络拥塞控制仿真 - 数据分析与可视化
功能:
1. 读取仿真结果
2. 生成性能指标图表
3. 对比不同参数下的性能
"""

import os
import sys
import numpy as np
import matplotlib.pyplot as plt
from matplotlib import rcParams

# 设置中文字体
rcParams['font.sans-serif'] = ['SimHei', 'DejaVu Sans']
rcParams['axes.unicode_minus'] = False

class SimulationAnalyzer:
    """仿真结果分析器"""
    
    def __init__(self, data_dir='../data'):
        self.data_dir = data_dir
        self.results = {}
        
    def load_results(self, filename='results.txt'):
        """加载仿真结果"""
        filepath = os.path.join(self.data_dir, filename)
        
        if not os.path.exists(filepath):
            print(f"错误: 结果文件不存在 {filepath}")
            return False
        
        with open(filepath, 'r') as f:
            for line in f:
                if ',' in line:
                    key, value = line.strip().split(',')
                    try:
                        self.results[key] = float(value)
                    except ValueError:
                        self.results[key] = value
        
        print("成功加载仿真结果:")
        for key, value in self.results.items():
            print(f"  {key}: {value}")
        
        return True
    
    def generate_report(self, output_file='analysis_report.txt'):
        """生成分析报告"""
        if not self.results:
            print("错误: 没有可用的结果数据")
            return
        
        report_path = os.path.join(self.data_dir, output_file)
        
        with open(report_path, 'w', encoding='utf-8') as f:
            f.write("=" * 60 + "\n")
            f.write("水声网络拥塞控制仿真 - 性能分析报告\n")
            f.write("=" * 60 + "\n\n")
            
            # 1. 数据包投递率分析
            f.write("1. 数据包投递率 (PDR) 分析\n")
            f.write("-" * 60 + "\n")
            pdr = self.results.get('PDR', 0) * 100
            f.write(f"   PDR: {pdr:.2f}%\n")
            
            if pdr >= 90:
                f.write("   评估: 优秀 - 网络传输效率很高\n")
            elif pdr >= 70:
                f.write("   评估: 良好 - 网络传输效率较好\n")
            elif pdr >= 50:
                f.write("   评估: 一般 - 存在一定丢包\n")
            else:
                f.write("   评估: 较差 - 丢包严重,需要优化\n")
            
            packets_sent = self.results.get('PacketsSent', 0)
            packets_received = self.results.get('PacketsReceived', 0)
            packets_lost = packets_sent - packets_received
            
            f.write(f"   发送包数: {int(packets_sent)}\n")
            f.write(f"   接收包数: {int(packets_received)}\n")
            f.write(f"   丢失包数: {int(packets_lost)}\n\n")
            
            # 2. 网络能耗分析
            f.write("2. 网络能耗 (EC) 分析\n")
            f.write("-" * 60 + "\n")
            total_energy = self.results.get('TotalEnergy', 0)
            f.write(f"   总能耗: {total_energy:.2f} J\n")
            
            # 假设节点数量(可以从配置中读取)
            num_nodes = 53  # 3汇聚 + 50水下
            avg_energy = total_energy / num_nodes if num_nodes > 0 else 0
            f.write(f"   平均能耗: {avg_energy:.2f} J/节点\n")
            
            initial_energy = 300.0  # J
            energy_efficiency = (1 - total_energy / (num_nodes * initial_energy)) * 100
            f.write(f"   能量效率: {energy_efficiency:.2f}%\n\n")
            
            # 3. 端到端时延分析
            f.write("3. 端到端时延分析\n")
            f.write("-" * 60 + "\n")
            avg_delay = self.results.get('AvgDelay', 0)
            f.write(f"   平均时延: {avg_delay:.3f} s\n")
            
            if avg_delay < 1.0:
                f.write("   评估: 优秀 - 时延很低\n")
            elif avg_delay < 5.0:
                f.write("   评估: 良好 - 时延可接受\n")
            elif avg_delay < 10.0:
                f.write("   评估: 一般 - 时延较高\n")
            else:
                f.write("   评估: 较差 - 时延过高\n")
            f.write("\n")
            
            # 4. 网络生命周期分析
            f.write("4. 网络生命周期分析\n")
            f.write("-" * 60 + "\n")
            lifetime = self.results.get('NetworkLifetime', 0)
            f.write(f"   生命周期: {lifetime:.2f} s ({lifetime/3600:.2f} 小时)\n")
            
            if lifetime >= 3600:
                f.write("   评估: 优秀 - 节点能量充足\n")
            elif lifetime >= 1800:
                f.write("   评估: 良好 - 能量使用合理\n")
            else:
                f.write("   评估: 较差 - 能量消耗过快\n")
            f.write("\n")
            
            # 5. 综合评估
            f.write("5. 综合评估\n")
            f.write("-" * 60 + "\n")
            
            # 计算综合得分 (简化模型)
            score = 0
            score += min(pdr, 100) * 0.3  # PDR权重30%
            score += min(100 - avg_delay * 5, 100) * 0.2  # 时延权重20%
            score += min(energy_efficiency, 100) * 0.3  # 能量效率权重30%
            score += min(lifetime / 36, 100) * 0.2  # 生命周期权重20%
            
            f.write(f"   综合得分: {score:.1f}/100\n")
            
            if score >= 80:
                f.write("   总体评价: 优秀\n")
            elif score >= 60:
                f.write("   总体评价: 良好\n")
            elif score >= 40:
                f.write("   总体评价: 一般\n")
            else:
                f.write("   总体评价: 需要改进\n")
            
            f.write("\n" + "=" * 60 + "\n")
        
        print(f"\n分析报告已生成: {report_path}")
    
    def plot_results(self):
        """绘制结果图表"""
        if not self.results:
            print("错误: 没有可用的结果数据")
            return
        
        # 创建图表
        fig, axes = plt.subplots(2, 2, figsize=(12, 10))
        fig.suptitle('水声网络拥塞控制仿真结果', fontsize=16, fontweight='bold')
        
        # 1. PDR柱状图
        ax1 = axes[0, 0]
        pdr = self.results.get('PDR', 0) * 100
        bars = ax1.bar(['PDR'], [pdr], color='#2E86AB', width=0.5)
        ax1.set_ylabel('百分比 (%)', fontsize=12)
        ax1.set_title('数据包投递率 (PDR)', fontsize=14, fontweight='bold')
        ax1.set_ylim([0, 100])
        ax1.axhline(y=90, color='g', linestyle='--', alpha=0.5, label='优秀线')
        ax1.axhline(y=70, color='orange', linestyle='--', alpha=0.5, label='良好线')
        ax1.legend()
        ax1.grid(axis='y', alpha=0.3)
        
        # 在柱子上显示数值
        for bar in bars:
            height = bar.get_height()
            ax1.text(bar.get_x() + bar.get_width()/2., height,
                    f'{height:.1f}%', ha='center', va='bottom', fontsize=12, fontweight='bold')
        
        # 2. 能耗分布
        ax2 = axes[0, 1]
        total_energy = self.results.get('TotalEnergy', 0)
        num_nodes = 53
        avg_energy = total_energy / num_nodes
        initial = 300.0
        
        categories = ['平均消耗', '剩余']
        values = [avg_energy, initial - avg_energy]
        colors = ['#A23B72', '#18A558']
        
        wedges, texts, autotexts = ax2.pie(values, labels=categories, autopct='%1.1f%%',
                                            colors=colors, startangle=90)
        ax2.set_title('节点能量分布 (平均)', fontsize=14, fontweight='bold')
        
        for autotext in autotexts:
            autotext.set_color('white')
            autotext.set_fontsize(11)
            autotext.set_fontweight('bold')
        
        # 3. 端到端时延
        ax3 = axes[1, 0]
        avg_delay = self.results.get('AvgDelay', 0)
        bars = ax3.bar(['平均时延'], [avg_delay], color='#F77F00', width=0.5)
        ax3.set_ylabel('时间 (秒)', fontsize=12)
        ax3.set_title('端到端时延', fontsize=14, fontweight='bold')
        ax3.grid(axis='y', alpha=0.3)
        
        for bar in bars:
            height = bar.get_height()
            ax3.text(bar.get_x() + bar.get_width()/2., height,
                    f'{height:.3f}s', ha='center', va='bottom', fontsize=12, fontweight='bold')
        
        # 4. 网络生命周期
        ax4 = axes[1, 1]
        lifetime = self.results.get('NetworkLifetime', 0)
        lifetime_hours = lifetime / 3600
        
        bars = ax4.bar(['生命周期'], [lifetime_hours], color='#06A77D', width=0.5)
        ax4.set_ylabel('时间 (小时)', fontsize=12)
        ax4.set_title('网络生命周期', fontsize=14, fontweight='bold')
        ax4.grid(axis='y', alpha=0.3)
        
        for bar in bars:
            height = bar.get_height()
            ax4.text(bar.get_x() + bar.get_width()/2., height,
                    f'{height:.2f}h\n({lifetime:.0f}s)', 
                    ha='center', va='bottom', fontsize=11, fontweight='bold')
        
        plt.tight_layout()
        
        # 保存图表
        output_path = os.path.join(self.data_dir, 'results_plot.png')
        plt.savefig(output_path, dpi=300, bbox_inches='tight')
        print(f"图表已保存: {output_path}")
        
        # 显示图表
        # plt.show()  # 如果在图形环境中可以取消注释
    
    def compare_scenarios(self, results_dict):
        """对比不同场景的结果"""
        if not results_dict:
            print("错误: 没有场景数据可对比")
            return
        
        fig, axes = plt.subplots(2, 2, figsize=(14, 10))
        fig.suptitle('不同拥塞门限K值的性能对比', fontsize=16, fontweight='bold')
        
        scenarios = list(results_dict.keys())
        
        # 提取数据
        pdrs = [results_dict[s].get('PDR', 0) * 100 for s in scenarios]
        energies = [results_dict[s].get('TotalEnergy', 0) for s in scenarios]
        delays = [results_dict[s].get('AvgDelay', 0) for s in scenarios]
        lifetimes = [results_dict[s].get('NetworkLifetime', 0) / 3600 for s in scenarios]
        
        # 1. PDR对比
        ax1 = axes[0, 0]
        ax1.plot(scenarios, pdrs, marker='o', linewidth=2, markersize=8, color='#2E86AB')
        ax1.set_xlabel('拥塞门限 K', fontsize=12)
        ax1.set_ylabel('PDR (%)', fontsize=12)
        ax1.set_title('数据包投递率对比', fontsize=14, fontweight='bold')
        ax1.grid(True, alpha=0.3)
        ax1.set_ylim([0, 100])
        
        # 2. 能耗对比
        ax2 = axes[0, 1]
        ax2.plot(scenarios, energies, marker='s', linewidth=2, markersize=8, color='#A23B72')
        ax2.set_xlabel('拥塞门限 K', fontsize=12)
        ax2.set_ylabel('总能耗 (J)', fontsize=12)
        ax2.set_title('网络能耗对比', fontsize=14, fontweight='bold')
        ax2.grid(True, alpha=0.3)
        
        # 3. 时延对比
        ax3 = axes[1, 0]
        ax3.plot(scenarios, delays, marker='^', linewidth=2, markersize=8, color='#F77F00')
        ax3.set_xlabel('拥塞门限 K', fontsize=12)
        ax3.set_ylabel('平均时延 (s)', fontsize=12)
        ax3.set_title('端到端时延对比', fontsize=14, fontweight='bold')
        ax3.grid(True, alpha=0.3)
        
        # 4. 生命周期对比
        ax4 = axes[1, 1]
        ax4.plot(scenarios, lifetimes, marker='D', linewidth=2, markersize=8, color='#06A77D')
        ax4.set_xlabel('拥塞门限 K', fontsize=12)
        ax4.set_ylabel('生命周期 (小时)', fontsize=12)
        ax4.set_title('网络生命周期对比', fontsize=14, fontweight='bold')
        ax4.grid(True, alpha=0.3)
        
        plt.tight_layout()
        
        output_path = os.path.join(self.data_dir, 'comparison_plot.png')
        plt.savefig(output_path, dpi=300, bbox_inches='tight')
        print(f"对比图表已保存: {output_path}")

def main():
    """主函数"""
    print("=" * 60)
    print("水声网络拥塞控制仿真 - 数据分析工具")
    print("=" * 60)
    print()
    
    # 创建分析器
    analyzer = SimulationAnalyzer()
    
    # 加载结果
    if not analyzer.load_results():
        print("无法加载结果文件,退出")
        return 1
    
    print()
    
    # 生成分析报告
    print("正在生成分析报告...")
    analyzer.generate_report()
    
    # 绘制图表
    print("\n正在生成结果图表...")
    try:
        analyzer.plot_results()
        print("完成!")
    except Exception as e:
        print(f"绘图时出错: {e}")
        print("提示: 如果在无图形环境中运行,请忽略此错误")
    
    print()
    print("=" * 60)
    print("分析完成!")
    print("=" * 60)
    
    return 0

if __name__ == '__main__':
    sys.exit(main())
