#!/bin/bash
# 运行NS-3水声网络拥塞控制仿真
# 
# 使用方法:
#   ./run_simulation.sh [选项]
# 
# 选项:
#   --nodes=N       设置水下节点数量 (默认50)
#   --sinks=M       设置汇聚节点数量 (默认3)
#   --time=T        设置仿真时间(秒) (默认3600)
#   --threshold=K   设置拥塞门限K (默认1)
#   --help          显示帮助信息

set -e

# 颜色输出
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# 默认参数
NODES=50
SINKS=3
TIME=3600
THRESHOLD=1
NS3_DIR=""

# 解析命令行参数
for arg in "$@"; do
    case $arg in
        --nodes=*)
            NODES="${arg#*=}"
            shift
            ;;
        --sinks=*)
            SINKS="${arg#*=}"
            shift
            ;;
        --time=*)
            TIME="${arg#*=}"
            shift
            ;;
        --threshold=*)
            THRESHOLD="${arg#*=}"
            shift
            ;;
        --ns3-dir=*)
            NS3_DIR="${arg#*=}"
            shift
            ;;
        --help)
            echo "水声网络拥塞控制仿真"
            echo ""
            echo "使用方法:"
            echo "  ./run_simulation.sh [选项]"
            echo ""
            echo "选项:"
            echo "  --nodes=N           设置水下节点数量 (默认50)"
            echo "  --sinks=M           设置汇聚节点数量 (默认3)"
            echo "  --time=T            设置仿真时间(秒) (默认3600)"
            echo "  --threshold=K       设置拥塞门限K (默认1)"
            echo "  --ns3-dir=PATH      指定NS-3安装目录"
            echo "  --help              显示此帮助信息"
            exit 0
            ;;
        *)
            echo -e "${RED}错误: 未知参数 $arg${NC}"
            echo "使用 --help 查看帮助"
            exit 1
            ;;
    esac
done

echo -e "${GREEN}========================================${NC}"
echo -e "${GREEN}   水声网络拥塞控制仿真启动${NC}"
echo -e "${GREEN}========================================${NC}"
echo ""
echo "仿真参数:"
echo "  水下节点数: $NODES"
echo "  汇聚节点数: $SINKS"
echo "  仿真时间: ${TIME}s"
echo "  拥塞门限K: $THRESHOLD"
echo ""

# 检查NS-3安装
if [ -z "$NS3_DIR" ]; then
    # 尝试查找NS-3
    if [ -d "/usr/local/lib/ns3" ]; then
        NS3_DIR="/usr/local"
    elif [ -d "$HOME/ns-3-dev" ]; then
        NS3_DIR="$HOME/ns-3-dev"
    elif [ -d "../ns-3-dev" ]; then
        NS3_DIR="../ns-3-dev"
    else
        echo -e "${YELLOW}警告: 未找到NS-3安装目录${NC}"
        echo "请使用 --ns3-dir 参数指定NS-3位置"
        echo ""
        echo "或者将此项目复制到 ns-3-dev/scratch/ 目录下,"
        echo "然后使用: ./waf --run uan-congestion-control"
        exit 1
    fi
fi

echo -e "${GREEN}NS-3目录: $NS3_DIR${NC}"
echo ""

# 创建数据输出目录
mkdir -p data
mkdir -p logs

# 编译(如果使用waf)
if [ -f "$NS3_DIR/waf" ]; then
    echo -e "${YELLOW}使用waf编译...${NC}"
    cd "$NS3_DIR"
    ./waf configure --enable-examples --enable-tests
    ./waf build
    
    # 运行仿真
    echo -e "${GREEN}运行仿真...${NC}"
    ./waf --run "uan-congestion-control \
        --nodes=$NODES \
        --sinks=$SINKS \
        --time=$TIME \
        --threshold=$THRESHOLD" 2>&1 | tee ../uan-congestion-sim/logs/simulation.log
    
elif [ -f "build/uan-congestion-control" ]; then
    # 直接运行已编译的程序
    echo -e "${GREEN}运行仿真...${NC}"
    ./build/uan-congestion-control \
        --nodes=$NODES \
        --sinks=$SINKS \
        --time=$TIME \
        --threshold=$THRESHOLD 2>&1 | tee logs/simulation.log
else
    echo -e "${RED}错误: 未找到可执行文件${NC}"
    echo "请先编译项目"
    exit 1
fi

echo ""
echo -e "${GREEN}========================================${NC}"
echo -e "${GREEN}   仿真完成!${NC}"
echo -e "${GREEN}========================================${NC}"
echo ""
echo "结果文件:"
echo "  - data/results.txt     (统计数据)"
echo "  - logs/simulation.log  (运行日志)"
echo ""

# 显示结果摘要
if [ -f "data/results.txt" ]; then
    echo "结果摘要:"
    cat data/results.txt
fi
