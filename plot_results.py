#!/usr/bin/env python3
"""
水声网络拥塞控制仿真结果可视化
作者: uplf
日期: 2025-01-30

功能:
1. 绘制能量消耗曲线
2. 绘制端到端时延分布
3. 绘制数据包投递率
4. 生成综合分析报告
"""

import matplotlib.pyplot as plt
import numpy as np
import os
import sys

# 设置中文字体
plt.rcParams['font.sans-serif'] = ['SimHei', 'Arial Unicode MS', 'DejaVu Sans']
plt.rcParams['axes.unicode_minus'] = False

class ResultAnalyzer:
    def __init__(self, result_dir='./uan-results'):
        self.result_dir = result_dir
        self.stats = {}
        self.energy_data = []
        self.delay_data = []
        
    def load_data(self):
        """加载仿真结果数据"""
        # 读取统计数据
        stats_file = os.path.join(self.result_dir, 'stats.txt')
        if os.path.exists(stats_file):
            with open(stats_file, 'r') as f:
                for line in f:
                    if ':' in line:
                        key, value = line.strip().split(':', 1)
                        self.stats[key.strip()] = value.strip()
        
        # 读取能量数据
        energy_file = os.path.join(self.result_dir, 'energy.txt')
        if os.path.exists(energy_file):
            self.energy_data = np.loadtxt(energy_file)
        
        # 读取时延数据
        delay_file = os.path.join(self.result_dir, 'delay.txt')
        if os.path.exists(delay_file):
            self.delay_data = np.loadtxt(delay_file)
    
    def plot_energy_consumption(self):
        """绘制能量消耗曲线"""
        if len(self.energy_data) == 0:
            print("警告: 没有能量数据")
            return
        
        fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(14, 5))
        
        time = self.energy_data[:, 0]
        total_energy = self.energy_data[:, 1]
        alive_nodes = self.energy_data[:, 2]
        
        # 总剩余能量
        ax1.plot(time, total_energy, 'b-', linewidth=2, label='总剩余能量')
        ax1.set_xlabel('仿真时间 (秒)', fontsize=12)
        ax1.set_ylabel('剩余能量 (焦耳)', fontsize=12)
        ax1.set_title('网络总剩余能量变化', fontsize=14, fontweight='bold')
        ax1.grid(True, alpha=0.3)
        ax1.legend(fontsize=10)
        
        # 存活节点数
        ax2.plot(time, alive_nodes, 'r-', linewidth=2, label='存活节点数')
        ax2.set_xlabel('仿真时间 (秒)', fontsize=12)
        ax2.set_ylabel('节点数量', fontsize=12)
        ax2.set_title('网络存活节点数变化', fontsize=14, fontweight='bold')
        ax2.grid(True, alpha=0.3)
        ax2.legend(fontsize=10)
        
        plt.tight_layout()
        plt.savefig(os.path.join(self.result_dir, 'energy_analysis.png'), dpi=300)
        print(f"能量分析图已保存: {self.result_dir}/energy_analysis.png")
        plt.close()
    
    def plot_delay_distribution(self):
        """绘制端到端时延分布"""
        if len(self.delay_data) == 0:
            print("警告: 没有时延数据")
            return
        
        fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(14, 5))
        
        time = self.delay_data[:, 0]
        delay = self.delay_data[:, 1]
        
        # 时延随时间变化
        ax1.scatter(time, delay, alpha=0.5, s=10)
        ax1.plot(time, delay, 'b-', alpha=0.3, linewidth=0.5)
        ax1.set_xlabel('仿真时间 (秒)', fontsize=12)
        ax1.set_ylabel('端到端时延 (秒)', fontsize=12)
        ax1.set_title('端到端时延随时间变化', fontsize=14, fontweight='bold')
        ax1.grid(True, alpha=0.3)
        
        # 时延分布直方图
        ax2.hist(delay, bins=50, color='green', alpha=0.7, edgecolor='black')
        ax2.set_xlabel('端到端时延 (秒)', fontsize=12)
        ax2.set_ylabel('数据包数量', fontsize=12)
        ax2.set_title('端到端时延分布', fontsize=14, fontweight='bold')
        ax2.axvline(np.mean(delay), color='r', linestyle='--', linewidth=2, 
                   label=f'平均值: {np.mean(delay):.3f}s')
        ax2.legend(fontsize=10)
        ax2.grid(True, alpha=0.3)
        
        plt.tight_layout()
        plt.savefig(os.path.join(self.result_dir, 'delay_analysis.png'), dpi=300)
        print(f"时延分析图已保存: {self.result_dir}/delay_analysis.png")
        plt.close()
    
    def plot_performance_metrics(self):
        """绘制性能指标汇总"""
        if not self.stats:
            print("警告: 没有统计数据")
            return
        
        fig, axes = plt.subplots(2, 2, figsize=(14, 10))
        
        # 提取数据
        try:
            pdr = float(self.stats.get('PDR', '0').replace('%', ''))
            total_sent = int(self.stats.get('TotalSent', '0'))
            total_received = int(self.stats.get('TotalReceived', '0'))
            total_dropped = int(self.stats.get('TotalDropped', '0'))
            avg_delay = float(self.stats.get('AvgDelay', '0').replace('s', ''))
            total_energy = float(self.stats.get('TotalEnergy', '0').replace('J', ''))
            network_lifetime = float(self.stats.get('NetworkLifetime', '0').replace('s', ''))
        except:
            print("错误: 统计数据格式不正确")
            return
        
        # 1. 数据包投递率
        ax1 = axes[0, 0]
        categories = ['成功', '丢失']
        values = [total_received, total_dropped]
        colors = ['#2ecc71', '#e74c3c']
        ax1.pie(values, labels=categories, colors=colors, autopct='%1.1f%%',
               startangle=90, textprops={'fontsize': 12})
        ax1.set_title(f'数据包投递情况 (PDR: {pdr:.2f}%)', 
                     fontsize=14, fontweight='bold')
        
        # 2. 网络性能指标
        ax2 = axes[0, 1]
        metrics = ['PDR (%)', '平均时延 (s)', '网络寿命 (s)']
        metric_values = [pdr, avg_delay, network_lifetime/60]  # 转换为分钟
        bars = ax2.barh(metrics, metric_values, color=['#3498db', '#9b59b6', '#f39c12'])
        ax2.set_xlabel('数值', fontsize=12)
        ax2.set_title('关键性能指标', fontsize=14, fontweight='bold')
        ax2.grid(True, alpha=0.3, axis='x')
        
        # 添加数值标签
        for i, (bar, value) in enumerate(zip(bars, metric_values)):
            if i == 0:  # PDR
                label = f'{value:.2f}%'
            elif i == 1:  # 平均时延
                label = f'{value:.3f}s'
            else:  # 网络寿命
                label = f'{value:.1f}min'
            ax2.text(value, bar.get_y() + bar.get_height()/2, 
                    label, va='center', ha='left', fontsize=10)
        
        # 3. 能量消耗
        ax3 = axes[1, 0]
        energy_categories = ['已消耗', '剩余']
        initial_total = 3001 * 50 + 1000 * 3  # 根据节点配置计算
        remaining = initial_total - total_energy
        energy_values = [total_energy, remaining]
        ax3.bar(energy_categories, energy_values, color=['#e74c3c', '#2ecc71'], 
               edgecolor='black', linewidth=1.5)
        ax3.set_ylabel('能量 (焦耳)', fontsize=12)
        ax3.set_title('网络能量消耗', fontsize=14, fontweight='bold')
        ax3.grid(True, alpha=0.3, axis='y')
        
        # 添加数值标签
        for i, (cat, val) in enumerate(zip(energy_categories, energy_values)):
            ax3.text(i, val + initial_total*0.02, f'{val:.0f}J', 
                    ha='center', va='bottom', fontsize=10, fontweight='bold')
        
        # 4. 综合评分雷达图
        ax4 = axes[1, 1]
        categories = ['PDR', '能效', '时延', '寿命']
        
        # 归一化评分 (0-100)
        pdr_score = pdr
        energy_score = (remaining / initial_total) * 100
        delay_score = max(0, 100 - avg_delay * 10)  # 时延越小越好
        lifetime_score = min(100, (network_lifetime / 3600) * 100)  # 按小时计
        
        values = [pdr_score, energy_score, delay_score, lifetime_score]
        values += values[:1]  # 闭合雷达图
        
        angles = np.linspace(0, 2 * np.pi, len(categories), endpoint=False).tolist()
        angles += angles[:1]
        
        ax4 = plt.subplot(2, 2, 4, projection='polar')
        ax4.plot(angles, values, 'o-', linewidth=2, color='#3498db')
        ax4.fill(angles, values, alpha=0.25, color='#3498db')
        ax4.set_xticks(angles[:-1])
        ax4.set_xticklabels(categories, fontsize=11)
        ax4.set_ylim(0, 100)
        ax4.set_title('综合性能评分', fontsize=14, fontweight='bold', pad=20)
        ax4.grid(True)
        
        plt.tight_layout()
        plt.savefig(os.path.join(self.result_dir, 'performance_summary.png'), dpi=300)
        print(f"性能汇总图已保存: {self.result_dir}/performance_summary.png")
        plt.close()
    
    def generate_report(self):
        """生成文本报告"""
        report_file = os.path.join(self.result_dir, 'analysis_report.txt')
        
        with open(report_file, 'w', encoding='utf-8') as f:
            f.write("=" * 60 + "\n")
            f.write("水声网络拥塞控制仿真 - 分析报告\n")
            f.write("=" * 60 + "\n\n")
            
            f.write("一、关键性能指标\n")
            f.write("-" * 60 + "\n")
            for key, value in self.stats.items():
                f.write(f"{key}: {value}\n")
            f.write("\n")
            
            if len(self.delay_data) > 0:
                delay = self.delay_data[:, 1]
                f.write("二、时延统计\n")
                f.write("-" * 60 + "\n")
                f.write(f"最小时延: {np.min(delay):.4f} s\n")
                f.write(f"最大时延: {np.max(delay):.4f} s\n")
                f.write(f"平均时延: {np.mean(delay):.4f} s\n")
                f.write(f"时延标准差: {np.std(delay):.4f} s\n")
                f.write(f"时延中位数: {np.median(delay):.4f} s\n")
                f.write("\n")
            
            if len(self.energy_data) > 0:
                f.write("三、能量分析\n")
                f.write("-" * 60 + "\n")
                initial_energy = self.energy_data[0, 1]
                final_energy = self.energy_data[-1, 1]
                consumed = initial_energy - final_energy
                f.write(f"初始总能量: {initial_energy:.2f} J\n")
                f.write(f"最终剩余能量: {final_energy:.2f} J\n")
                f.write(f"消耗能量: {consumed:.2f} J\n")
                f.write(f"能量利用率: {(consumed/initial_energy)*100:.2f}%\n")
                f.write("\n")
            
            f.write("四、优化建议\n")
            f.write("-" * 60 + "\n")
            
            # 根据结果给出建议
            try:
                pdr = float(self.stats.get('PDR', '0').replace('%', ''))
                if pdr < 80:
                    f.write("• PDR较低，建议:\n")
                    f.write("  - 增加节点密度\n")
                    f.write("  - 调整MAC层重传次数\n")
                    f.write("  - 优化拥塞控制门限K\n\n")
                
                if len(self.delay_data) > 0:
                    avg_delay = np.mean(self.delay_data[:, 1])
                    if avg_delay > 5.0:
                        f.write("• 时延较大，建议:\n")
                        f.write("  - 优化路由算法\n")
                        f.write("  - 减少队列长度\n")
                        f.write("  - 提高数据传输速率\n\n")
            except:
                pass
            
            f.write("=" * 60 + "\n")
        
        print(f"分析报告已生成: {report_file}")
    
    def run_analysis(self):
        """运行完整分析"""
        print("\n" + "=" * 60)
        print("开始分析仿真结果...")
        print("=" * 60 + "\n")
        
        # 检查结果目录
        if not os.path.exists(self.result_dir):
            print(f"错误: 结果目录不存在: {self.result_dir}")
            return
        
        # 加载数据
        print("1. 加载数据...")
        self.load_data()
        
        # 生成图表
        print("2. 生成能量分析图...")
        self.plot_energy_consumption()
        
        print("3. 生成时延分析图...")
        self.plot_delay_distribution()
        
        print("4. 生成性能汇总图...")
        self.plot_performance_metrics()
        
        # 生成报告
        print("5. 生成分析报告...")
        self.generate_report()
        
        print("\n" + "=" * 60)
        print("分析完成!")
        print("=" * 60)
        print(f"\n结果文件位于: {self.result_dir}/")
        print("- energy_analysis.png    : 能量消耗分析")
        print("- delay_analysis.png     : 时延分布分析")
        print("- performance_summary.png: 性能汇总")
        print("- analysis_report.txt    : 文本分析报告")
        print("\n")

def main():
    """主函数"""
    result_dir = './uan-results'
    
    if len(sys.argv) > 1:
        result_dir = sys.argv[1]
    
    analyzer = ResultAnalyzer(result_dir)
    analyzer.run_analysis()

if __name__ == '__main__':
    main()
