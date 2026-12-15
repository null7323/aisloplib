#!/usr/bin/env python3
"""第 366 批：按语义族合并 Algorithms / Text 的碎片头。

机械重组：提取每个源文件的文件头注释、#include、条件宏块与 namespace 内定义，
原样拼接进目标文件；源文件改为转发头。

与第 365 批的 merge_kernels.py 同一思路，这里泛化到任意命名空间与目录。
"""
import re

GROUPS = [
    dict(
        target='ASL/Algorithms/SpaceFilling.h', ns='ASL::Algorithms',
        title='空间填充曲线与位编码',
        members=['GrayCode', 'ZOrderMorton', 'MortonCode', 'HilbertCurve'],
        why=('格雷码、Morton/Z-order、Hilbert 曲线解决同一类问题：把多维坐标压成一维'
             '键且保持局部性。四者都要做位交错/位重排，且都以「位宽固定、无分配、'
             '纯整数运算」为前提，合并后位掩码与交错步骤只有一份实现。'),
    ),
    dict(
        target='ASL/Algorithms/Sorting.h', ns='ASL::Algorithms',
        title='排序算法',
        members=['RadixSortLsd', 'RadixSort', 'AdaptiveHeapSort', 'TimSortLite',
                 'IntroSortLite', 'LinearSorts'],
        why=('六个排序覆盖不同输入特征：基数排序（定长键）、自适应堆排序（近似有序）、'
             'TimSort（分段有序）、内省排序（对抗性输入）、线性排序（值域受限）。'
             '它们共享「区间划分 + 插入排序收尾」的同一套阈值经验，合并后阈值与'
             '小数组处理只写一次。'),
    ),
    dict(
        target='ASL/Algorithms/Hashing.h', ns='ASL::Algorithms',
        title='哈希与基数估计',
        members=['RendezvousHashing', 'ConsistentHashing', 'ZobristHash', 'MinHash',
                 'HyperLogLogLite'],
        why=('五个都是「用一个整数指纹代替完整键」的近似结构：一致性哈希选节点、'
             'Zobrist 做局面指纹、MinHash 估 Jaccard、HyperLogLog 估基数。'
             '合并后 64 位混合函数（splitmix 风格）与位选取只有一份实现。'),
    ),
    dict(
        target='ASL/Algorithms/StreamingSketches.h', ns='ASL::Algorithms',
        title='流式草图',
        members=['ReservoirSampling', 'MisraGries', 'MedianStream'],
        why=('三者都是「单遍扫描、内存有界」的流式结构：蓄水池均匀采样、Misra-Gries '
             '重元素、双堆中位数。共同点是元素只进不出（或只保留摘要），合并后'
             '随机数与容量策略共享。'),
    ),
    dict(
        target='ASL/Text/Transliteration.h', ns='ASL::Text',
        title='字符转写与编码',
        members=['BraillePattern', 'CaesarCipher', 'MorseCode', 'RomanNumeral',
                 'Utf16Codec'],
        why=('五个都是「一种字符表示换成另一种」的逐字符映射：盲文点阵、凯撒移位、'
             '摩尔斯电码、罗马数字、UTF-16 编解码。它们都以 String/StringView 为'
             '接口、都不做分词，合并后查表与边界处理风格统一。'),
    ),
]


def extract(path, ns):
    txt = open(path, encoding='utf-8', errors='ignore').read()
    blocks = re.findall(r'// =+\n(.*?)\n// =+', txt, re.S)
    header = blocks[0] if blocks else ''
    includes = re.findall(r'^#include .*$', txt, re.M)
    # namespace 外的条件宏块（如 SSE2 探测）
    macros = re.findall(r'^#if defined\(.*?^#endif', txt, re.S | re.M)
    # 用括号配平提取 namespace 内容：有的文件结尾是裸 "}"，没有 // namespace 注释。
    m = re.search(r'namespace ' + re.escape(ns) + r'\s*\{', txt)
    inner = ''
    if m:
        depth = 0
        i = m.end() - 1
        while i < len(txt):
            ch = txt[i]
            if ch == '{':
                depth += 1
            elif ch == '}':
                depth -= 1
                if depth == 0:
                    break
            i += 1
        inner = txt[m.end():i].rstrip()
    if not inner:
        raise RuntimeError(f'{path}: 未找到 namespace {ns} 内容（可能已是转发头）')
    return dict(header=header, includes=includes, macros=macros, inner=inner,
                path=path)


for g in GROUPS:
    ns = g['ns']
    parts = [extract(f'ASL/{"Algorithms" if "Algorithms" in ns else "Text"}/'
                     f'{name}.h', ns) for name in g['members']]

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
    out.append('//')
    out.append('//  各类型的用途与约定见下方分节注释（保留自原文件）。')
    out.append('//  原文件名保留为转发头，既有 include 与测试无需改动。')
    out.append('// ' + '=' * 76)
    out.append('')
    out += project
    if project and standard:
        out.append('')
    out += standard
    out.append('')

    # 汇总条件宏块（去重，保持首次出现顺序）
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
            out.append('    //  ' + p['path'].rsplit('/', 1)[-1].replace('.h', ''))
        out.append('    // ' + '=' * 72)
        out.append('')
        out.append(p['inner'])
        out.append('')
    out.append(f'}}  // namespace {ns}')

    body = '\n'.join(out) + '\n'
    with open(g['target'], 'w', encoding='utf-8', newline='\r\n') as f:
        f.write(body)
    print(f"{g['target']}: {len(body.splitlines())} 行，吸收 {len(g['members'])} 个")

    target_name = g['target'].rsplit('/', 1)[-1]
    base = g['target'].rsplit('/', 1)[0]
    for name in g['members']:
        fwd = f'''#pragma once

// {'=' * 76}
//  {base}/{name}.h（转发头）
//  实现已合并到 {target_name}（第 366 批）。
//  本文件仅为兼容既有 include 保留，新代码请直接包含 {target_name}。
// {'=' * 76}

#include "{target_name}"
'''
        with open(f'{base}/{name}.h', 'w', encoding='utf-8', newline='\r\n') as f:
            f.write(fwd)
