#!/bin/bash

# 水声网络拥塞控制仿真 - 编译和运行脚本
# 作者: uplf
# 日期: 2025-01-30

echo "========================================"
echo "水声网络拥塞控制仿真 - 构建脚本"
echo "========================================"

# 检查NS-3是否安装
if ! command -v ns3 &> /dev/null
then
    echo "错误: NS-3未安装或未在PATH中"
    echo "请先安装NS-3: https://www.nsnam.org/releases/"
    exit 1
fi

# 设置NS-3路径 (根据你的安装路径修改)
NS3_DIR="${NS3_DIR:-$HOME/ns-3-dev}"

if [ ! -d "$NS3_DIR" ]; then
    echo "错误: NS-3目录不存在: $NS3_DIR"
    echo "请设置环境变量 NS3_DIR 指向你的NS-3安装路径"
    echo "例如: export NS3_DIR=/path/to/ns-3-dev"
    exit 1
fi

echo "NS-3路径: $NS3_DIR"

# 方法1: 复制到NS-3 scratch目录 (推荐用于快速测试)
echo ""
echo "方法1: 复制到NS-3 scratch目录"
echo "------------------------------------"

SCRATCH_DIR="$NS3_DIR/scratch/uan-congestion"
mkdir -p "$SCRATCH_DIR"

cp uan-congestion-control.cc "$SCRATCH_DIR/"

echo "文件已复制到: $SCRATCH_DIR"
echo ""
echo "编译命令:"
echo "  cd $NS3_DIR"
echo "  ./ns3 configure --enable-examples --enable-tests"
echo "  ./ns3 build"
echo ""
echo "运行命令:"
echo "  ./ns3 run uan-congestion-control"
echo ""

# 方法2: 独立CMake项目 (如果你想独立构建)
echo "方法2: 独立CMake构建"
echo "------------------------------------"
echo "注意: 此方法需要正确配置NS-3的CMake包"
echo ""
echo "构建命令:"
echo "  mkdir -p build && cd build"
echo "  cmake .."
echo "  make"
echo ""
echo "运行命令:"
echo "  ./uan-congestion-control"
echo ""

# 提供自动化选项
echo "========================================"
read -p "是否自动编译并运行? (y/n): " -n 1 -r
echo ""

if [[ $REPLY =~ ^[Yy]$ ]]
then
    echo "开始编译..."
    cd "$NS3_DIR"
    
    # 配置NS-3
    ./ns3 configure --enable-examples --enable-tests
    
    # 编译
    ./ns3 build
    
    if [ $? -eq 0 ]; then
        echo ""
        echo "编译成功!"
        echo "开始运行仿真..."
        echo ""
        
        # 运行仿真
        ./ns3 run uan-congestion-control
        
        echo ""
        echo "仿真完成!"
        echo "结果保存在: ./uan-results/"
    else
        echo "编译失败! 请检查错误信息"
        exit 1
    fi
fi

echo ""
echo "========================================"
echo "提示:"
echo "1. 查看结果: cat ./uan-results/stats.txt"
echo "2. 绘制图表: python3 plot_results.py"
echo "3. 修改参数: 编辑 uan-congestion-control.cc"
echo "========================================"
