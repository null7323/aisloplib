#!/usr/bin/env python3
"""把碎片类追加进已有的同族大文件（同 namespace），原文件改转发头。

用于 Mathematics：NumberTheory / Combinatorics 已存在且 namespace 相同，
把同族小类直接并入，避免再开新文件。
"""
import os
import re

# (目标已有文件, namespace, 成员, 说明)
APPENDS = [
    ('ASL/Mathematics/NumberTheory.h', 'ASL::Mathematics',
     ['NumberTheoryFunctions'],
     '数论函数（φ/μ 筛、约数统计）'),
    ('ASL/Mathematics/Combinatorics.h', 'ASL::Mathematics',
     ['PermutationRank', 'Josephus', 'PartitionNumbers', 'ImpartialGames'],
     '组合计数（排列秩、约瑟夫、分拆数、无偏博弈）'),
]

# (新目标文件, namespace, 成员, 标题, 说明)
CREATES = [
    ('ASL/Mathematics/NumericTypes.h', 'ASL::Mathematics',
     ['Integer', 'Float', 'FixedPointDecimal'],
     '数值类型特征',
     '三个类型描述「整数/浮点/定点数」的编译期属性与转换规则：位宽、最值、'
     '饱和与舍入。共享「无运行时状态 + constexpr」的前提。'),
    ('ASL/Mathematics/SamplingAndSketches.h', 'ASL::Mathematics',
     ['CountSketch', 'ReservoirSampler', 'MonteCarlo', 'MatrixProfile'],
     '采样与草图',
     '四种结构都以「用有界内存近似统计」为目标：Count-Sketch 估频率矩、'
     '蓄水池均匀采样、蒙特卡洛积分、矩阵轮廓。共享确定性随机源与容量策略。'),
]


def extract(path, ns):
    txt = open(path, encoding='utf-8', errors='ignore').read()
    blocks = re.findall(r'// =+\n(.*?)\n// =+', txt, re.S)
    header = blocks[0] if blocks else ''
    m = re.search(r'namespace ' + re.escape(ns) + r'\s*\{', txt)
    prefix = txt[:m.start()] if m else txt
    macros = re.findall(r'^#if.*?^#endif', prefix, re.S | re.M)
    includes = re.findall(r'^#include .*$', txt, re.M)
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
        raise RuntimeError(f'{path}: 未找到 namespace 内容')
    return dict(header=header, includes=includes, macros=macros, inner=inner,
                path=path)


def section(part, ns):
    out = ['    // ' + '=' * 72]
    if part['header']:
        for line in part['header'].splitlines():
            out.append('    //  ' + line.strip())
    else:
        out.append('    //  ' + os.path.basename(part['path']).replace('.h', ''))
    out.append('    // ' + '=' * 72)
    out.append('')
    out.append(part['inner'])
    out.append('')
    return out


def write_forward(base, name, target_name, batch):
    fwd = f'''#pragma once

// {'=' * 76}
//  {base}/{name}.h（转发头）
//  实现已合并到 {target_name}（第 {batch} 批）。
//  本文件仅为兼容既有 include 保留，新代码请直接包含 {target_name}。
// {'=' * 76}

#include "{target_name}"
'''
    with open(f'{base}/{name}.h', 'w', encoding='utf-8', newline='\r\n') as f:
        f.write(fwd)


# ---- 追加到已有文件 ----
for target, ns, members, note in APPENDS:
    base = target.rsplit('/', 1)[0]
    target_name = os.path.basename(target)
    parts = [extract(f'{base}/{name}.h', ns) for name in members]

    txt = open(target, encoding='utf-8', newline='').read()
    nl = '\r\n' if '\r\n' in txt else '\n'
    # 在最后一个 namespace 闭合括号前插入
    close = txt.rstrip()
    assert close.endswith('}'), f'{target}: 结尾不是 }}'
    idx = txt.rstrip().rfind('}')
    insert = []
    insert.append('    // ---- 第 373 批追加：' + note + ' ----')
    insert.append('')
    for p in parts:
        insert += section(p, ns)
    block = nl.join(insert)
    new_txt = txt[:idx] + block + txt[idx:]
    with open(target, 'w', encoding='utf-8', newline='') as f:
        f.write(new_txt)
    print(f'{target}: 追加 {len(members)} 个（{note}）')
    for name in members:
        write_forward(base, name, target_name, 373)


# ---- 新建文件 ----
for target, ns, members, title, why in CREATES:
    if os.path.exists(target):
        raise RuntimeError(f'目标已存在: {target}')
    base = target.rsplit('/', 1)[0]
    target_name = os.path.basename(target)
    parts = [extract(f'{base}/{name}.h', ns) for name in members]

    incs = []
    for p in parts:
        for i in p['includes']:
            if i not in incs:
                incs.append(i)
    project = [i for i in incs if '"' in i]
    standard = [i for i in incs if '"' not in i]

    out = ['#pragma once', '']
    out.append('// ' + '=' * 76)
    out.append(f'//  {target}')
    out.append(f'//  {title}：' + ' / '.join(members))
    out.append('//')
    out.append('//  为什么合并成一个文件')
    out.append('//  ' + '-' * 74)
    for line in re.findall(r'.{1,70}(?:。|$)', why):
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
    out.append(f'namespace {ns}')
    out.append('{')
    for p in parts:
        out += section(p, ns)
    out.append(f'}}  // namespace {ns}')

    body = '\n'.join(out) + '\n'
    with open(target, 'w', encoding='utf-8', newline='\r\n') as f:
        f.write(body)
    print(f'{target}: {len(body.splitlines())} 行，吸收 {len(members)} 个')
    for name in members:
        write_forward(base, name, target_name, 373)
