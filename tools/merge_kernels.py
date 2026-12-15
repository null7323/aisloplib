#!/usr/bin/env python3
"""第 365 批：把 Numerics 的 *Kernels.h 按族合并。

机械重组，不重写实现：提取每个源文件的
  * 文件头注释块（保留为小节说明）
  * #include（去重汇总）
  * SSE2 宏块（合并成一个探测块，保留各自宏名）
  * namespace ASL::Numerics 内的类/枚举定义（原样保留）
再拼接到目标文件，源文件改为转发头。
"""
import re

GROUPS = [
    # MfccKernels 依赖 RealFft，而 RealFft 依赖 FftKernels；把它一起合并会
    # 形成 SignalKernels -> RealFft -> SignalKernels 的循环，故单独保留。
    ('SignalKernels.h', '信号处理内核', [
        'DctKernels', 'FftKernels', 'SpectrumKernels', 'WindowKernels',
        'ResampleKernels', 'PitchKernels', 'SignalStatsKernels']),
]

PURPOSE = {
    'SignalKernels.h': ('一维定长信号缓冲、指针 + 长度接口、无分配、SSE2 可选加速',
                        '频域变换、重采样、特征提取与统计量都在同一批缓冲上反复运算，'
                        '合并后三角函数表、窗口系数与位反转索引只有一份实现'),
    'LinearAlgebraKernels.h': ('行优先稠密/稀疏矩阵、指针 + 步长接口、无分配、SSE2 可选加速',
                               '矩阵乘、转置、距离、量化与位打包共享同一套分块与尾块处理，'
                               '合并后 SSE2 探测与块尺寸规则只写一次'),
}


def extract(name):
    path = f'ASL/Numerics/{name}.h'
    txt = open(path, encoding='utf-8', errors='ignore').read()
    blocks = re.findall(r'// =+\n(.*?)\n// =+', txt, re.S)
    header = blocks[0] if blocks else ''
    includes = re.findall(r'^#include .*$', txt, re.M)
    macro = re.search(r'#if defined\(__SSE2__\).*?#endif', txt, re.S)
    macros = macro.group(0) if macro else ''
    m = re.search(r'namespace ASL::Numerics\s*\{(.*)\}\s*//\s*namespace ASL::Numerics',
                  txt, re.S)
    inner = m.group(1).rstrip() if m else ''
    if not inner:
        raise RuntimeError(f'{name}: 未找到 namespace 内容（可能已是转发头）')
    return dict(header=header, includes=includes, macros=macros, inner=inner)


for target, title, members in GROUPS:
    parts = [extract(n) for n in members]
    incs = []
    for p in parts:
        for i in p['includes']:
            if i not in incs:
                incs.append(i)
    project = [i for i in incs if '"' in i]
    standard = [i for i in incs if '"' not in i and 'emmintrin' not in i]
    macro_names = []
    for p in parts:
        macro_names += re.findall(r'#define (ASL_\w+_SSE2) 1', p['macros'])

    out = ['#pragma once', '']
    out.append('// ' + '=' * 76)
    out.append(f'//  ASL/Numerics/{target}')
    out.append(f'//  {title}：' + ' / '.join(n.replace('Kernels', '') for n in members))
    out.append('//')
    out.append('//  为什么合并成一个文件')
    out.append('//  ' + '-' * 74)
    common, detail = PURPOSE[target]
    out.append(f'//  这些内核原先各占一个头文件，但共享同一组前提：{common}。')
    out.append(f'//  {detail}。')
    out.append('//  原文件名保留为转发头，既有 include 与测试无需改动。')
    out.append('//')
    out.append('//  各内核的用途与约定见下方分节注释（保留自原文件）。')
    out.append('// ' + '=' * 76)
    out.append('')
    out += project
    if project and standard:
        out.append('')
    out += standard
    out.append('')
    if macro_names:
        out.append('#if defined(__SSE2__) || defined(_M_X64) '
                   '|| (defined(_M_IX86_FP) && _M_IX86_FP >= 2)')
        for mn in macro_names:
            out.append(f'#define {mn} 1')
        out.append('#include <emmintrin.h>')
        out.append('#else')
        for mn in macro_names:
            out.append(f'#define {mn} 0')
        out.append('#endif')
        out.append('')
    out.append('namespace ASL::Numerics')
    out.append('{')
    for p in parts:
        out.append('    // ' + '=' * 72)
        for line in p['header'].splitlines():
            out.append('    //  ' + line.strip())
        out.append('    // ' + '=' * 72)
        out.append('')
        out.append(p['inner'])
        out.append('')
    out.append('}  // namespace ASL::Numerics')

    body = '\n'.join(out) + '\n'
    with open(f'ASL/Numerics/{target}', 'w', encoding='utf-8', newline='\r\n') as f:
        f.write(body)
    print(f'{target}: {len(body.splitlines())} 行，吸收 {len(members)} 个')

    for n in members:
        fwd = f'''#pragma once

// {'=' * 76}
//  ASL/Numerics/{n}.h（转发头）
//  实现已合并到 {target}（第 365 批）。
//  本文件仅为兼容既有 include 保留，新代码请直接包含 {target}。
// {'=' * 76}

#include "{target}"
'''
        with open(f'ASL/Numerics/{n}.h', 'w', encoding='utf-8', newline='\r\n') as f:
            f.write(fwd)
