#!/usr/bin/env python3
# -*- coding: utf-8 -*-

"""
Waf构建脚本 - 用于NS-3仿真程序
使用方法:
1. 将本项目放入 ns-3-dev/scratch/uan-congestion-sim/
2. 在 ns-3-dev 目录下运行:
   ./waf configure --enable-examples
   ./waf build
3. 运行仿真:
   ./waf --run uan-congestion-control
"""

def configure(conf):
    """配置阶段"""
    pass

def build(bld):
    """构建阶段"""
    
    # 定义仿真程序
    obj = bld.create_ns3_program('uan-congestion-control',
                                 ['core', 'network', 'mobility', 'energy', 
                                  'uan', 'applications', 'internet', 'propagation'])
    obj.source = 'src/uan-congestion-control.cc'
    
    # 如果有额外的源文件,可以添加:
    # obj.source = ['src/uan-congestion-control.cc', 
    #               'src/custom-uan-mac.cc',
    #               'src/custom-routing.cc']

# 注意: 如果直接放在 ns-3-dev/scratch/ 目录下,
# 则无需此wscript文件,NS-3会自动编译.cc文件
