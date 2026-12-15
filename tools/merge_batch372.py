#!/usr/bin/env python3
"""通用按族合并脚本：参数化目标路径与命名空间。

机械重组：提取文件头注释、#include、条件宏块与 namespace 内定义，原样拼接；
源文件改为转发头。带目标名撞车检查（避免第 367 批的事故）。
"""
import os
import re
import sys

GROUPS = [
    dict(target='ASL/Numerics/ImageProcessingFilter.h', ns='ASL::Numerics',
         title='图像处理滤波器',
         members=['IntegralImage','AdaptiveThreshold','BlockConvolution','ImageFilters',
                  'Stencil','ConnectedComponents'],
         why=('六种算法都在二维/三维数组上做局部邻域运算：自适应阈值、块卷积、'
              '常用滤波、积分图、三维模板、连通分量。共享「行优先 + 显式边界处理 + '
              '输出由调用方提供」的前提。'),
    ),
    dict(target='ASL/Numerics/SignalTransforms.h', ns='ASL::Numerics',
         title='信号变换与编码',
         members=['FftConvolution','RealFft','MelFilterBank','MfccKernels','SoaTransforms'],
         why=('五种变换都把信号从一种表示换到另一种：FFT 卷积、实数 FFT、Mel 滤波器组、'
              'MFCC 特征、AoS/SoA 布局转换。共享「定长缓冲 + 无隐藏分配 + 可选 SIMD」'
              '骨架。'),
    ),
    dict(target='ASL/Numerics/NumericalMethods.h', ns='ASL::Numerics',
         title='数值基础方法',
         members=['Polynomial','RootFinding','FeatureScaler'],
         why=('多项式求值、求根、特征缩放都处理「一段数值数组 → 另一段数值数组」，'
              '共享误差容差与边界钳制约定。'),
    ),
    dict(target='ASL/Hardware/VirtualDevices.h', ns='ASL::Hardware',
         title='虚拟外围设备',
         members=['VirtualUart','VirtualI2c','VirtualTimer','VirtualGpio'],
         why=('四种虚拟设备都模拟一个简单的硬件寄存器接口：串口、I2C 总线、定时器、'
              'GPIO。共享「状态机 + 显式时钟推进 + 无真实 IO」的模型。'),
    ),
    dict(target='ASL/Hardware/HardwareSimulators.h', ns='ASL::Hardware',
         title='硬件行为模拟器',
         members=['CacheSimulator','DramSimulator','PipelineSimulator','BranchPredictor',
                  'PageTableWalker','EccSimulator'],
         why=('六种模拟器都按「喂入访问序列 → 输出统计」的模型工作：缓存、DRAM、'
              '流水线、分支预测、页表遍历、ECC。共享计数器与配置校验。'),
    ),
    dict(target='ASL/Graphics/Compute/ComputeDispatchPlans.h', ns='ASL::Graphics::Compute',
         title='计算调度计划',
         members=['DispatchPolicy','WorkloadPlanner','QueueScheduler','ReductionPlan',
                  'KernelGraph','ComputeKernelCatalog'],
         why=('六种类型都描述「把工作拆成若干 dispatch 并排程」：策略决策、tile 规划、'
              '队列调度、归约方案、内核图、内核目录。共享「显式资源描述 + 无执行」'
              '的纯计划模型。'),
    ),
    dict(target='ASL/Graphics/Compute/ShaderResources.h', ns='ASL::Graphics::Compute',
         title='着色器资源绑定',
         members=['BufferView','DescriptorPool','ParameterLayout','ShaderPermutation',
                  'SubresourceRange','TextureLayout','ResourceAliasing','IndirectCommandLayout'],
         why=('八种类型都描述「GPU 资源如何被着色器访问」：缓冲视图、描述符池、'
              '参数布局、排列变体、子资源范围、纹理布局、别名分配、间接命令布局。'
              '共享「纯元数据 + 显式校验」模型。'),
    ),
    dict(target='ASL/Graphics/Compute/ComputeProfiling.h', ns='ASL::Graphics::Compute',
         title='计算性能模型与分析',
         members=['RooflineModel','MemoryCoalescingModel','FenceTracker',
                  'TimestampProfiler','UploadRing','BarrierPlanner','ComputeAbstractions'],
         why=('七种类型都回答「计算性能如何」：roofline 瓶颈、内存合并度、栅栏追踪、'
              '时间戳分析、上传环形缓冲、屏障规划、后端抽象。共享「配置 + 统计」模式。'),
    ),
]


def extract(path, ns):
    txt = open(path, encoding='utf-8', errors='ignore').read()
    blocks = re.findall(r'// =+\n(.*?)\n// =+', txt, re.S)
    header = blocks[0] if blocks else ''
    includes = re.findall(r'^#include .*$', txt, re.M)
    m = re.search(r'namespace ' + re.escape(ns) + r'\s*\{', txt)
    # 只提取 namespace 之前的条件宏块；namespace 内的 #if（如 HasSse2 的
    # return true/false）属于实现，必须留在 inner 里，否则会被抓到文件顶层
    # 造成语法错误。
    prefix = txt[:m.start()] if m else txt
    macros = re.findall(r'^#if.*?^#endif', prefix, re.S | re.M)
    inner = ''
    if m:
        depth = 0
        i = m.end() - 1
        while i < len(txt):
            if txt[i] == '{':
                depth += 1
            elif txt[i] == '}':
                depth -= 1
                if depth == 0:
                    break
            i += 1
        inner = txt[m.end():i].rstrip()
    if not inner:
        raise RuntimeError(f'{path}: 未找到 namespace {ns} 内容')
    return dict(header=header, includes=includes, macros=macros, inner=inner, path=path)


# 撞车检查：目标文件必须不存在（否则可能被覆盖）
for g in GROUPS:
    if os.path.exists(g['target']):
        raise RuntimeError(f"目标已存在，拒绝覆盖: {g['target']}")

for g in GROUPS:
    ns = g['ns']
    base = g['target'].rsplit('/', 1)[0]
    parts = [extract(f'{base}/{name}.h', ns) for name in g['members']]

    incs = []
    for p in parts:
        for i in p['includes']:
            if i not in incs:
                incs.append(i)
    project = [i for i in incs if '"' in i]
    standard = [i for i in incs if '"' not in i]

    out = ['#pragma once', '']
    out.append('// ' + '=' * 76)
    out.append(f"//  {g['target']}")
    out.append(f"//  {g['title']}：" + ' / '.join(g['members']))
    out.append('//')
    out.append('//  为什么合并成一个文件')
    out.append('//  ' + '-' * 74)
    for line in re.findall(r'.{1,70}(?:。|$)', g['why']):
        out.append('//  ' + line.strip())
    out.append('//  各类型的用途与约定见下方分节注释（保留自原文件）。')
    out.append('//  原文件名保留为转发头，既有 include 与测试无需改动。')
    out.append('// ' + '=' * 76)
    out.append('')
    out += project
    if project and standard:
        out.append('')
    out += standard
    out.append('')

    seen = set()
    for p in parts:
        for block in p['macros']:
            key = block.strip()
            if key in seen:
                continue
            seen.add(key)
            out.append(block.strip())
            out.append('')

    out.append(f'namespace {ns}')
    out.append('{')
    for p in parts:
        out.append('    // ' + '=' * 72)
        if p['header']:
            for line in p['header'].splitlines():
                out.append('    //  ' + line.strip())
        else:
            out.append('    //  ' + os.path.basename(p['path']).replace('.h', ''))
        out.append('    // ' + '=' * 72)
        out.append('')
        out.append(p['inner'])
        out.append('')
    out.append(f'}}  // namespace {ns}')

    body = '\n'.join(out) + '\n'
    with open(g['target'], 'w', encoding='utf-8', newline='\r\n') as f:
        f.write(body)
    print(f"{g['target']}: {len(body.splitlines())} 行，吸收 {len(g['members'])} 个")

    target_name = os.path.basename(g['target'])
    for name in g['members']:
        fwd = f'''#pragma once

// {'=' * 76}
//  {base}/{name}.h（转发头）
//  实现已合并到 {target_name}（第 372 批）。
//  本文件仅为兼容既有 include 保留，新代码请直接包含 {target_name}。
// {'=' * 76}

#include "{target_name}"
'''
        with open(f'{base}/{name}.h', 'w', encoding='utf-8', newline='\r\n') as f:
            f.write(fwd)
