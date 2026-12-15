#!/usr/bin/env python3
"""通用按族合并脚本：参数化目标路径与命名空间。

机械重组：提取文件头注释、#include、条件宏块与 namespace 内定义，原样拼接；
源文件改为转发头。带目标名撞车检查（避免第 367 批的事故）。
"""
import os
import re
import sys

GROUPS = [
    dict(
        target='ASL/Collections/PersistentStructures.h', ns='ASL::Collections',
        title='持久化与可回滚结构',
        members=['PersistentStack', 'PersistentTrie', 'PersistentUnionFind',
                 'RollbackUnionFind'],
        why=('四种结构都保留历史版本：持久化栈/字典树用结构共享，并查集支持回滚。'
             '共同前提是「不修改旧版本、路径复制 O(log n)」，合并后节点分配与'
             '版本快照的写法只有一份。'),
    ),
    dict(
        target='ASL/Collections/HeapsAndQueues.h', ns='ASL::Collections',
        title='堆与优先队列',
        members=['MinMaxHeap', 'BoundedQueue', 'BucketQueue', 'MinMaxStack',
                 'MinMaxQueue', 'BinomialHeap'],
        why=('六种结构都是「按优先级或双端取出元素」的容器：最小最大堆、二项堆、'
             '桶队列、有界队列、双端最值栈/队列。共享「比较器 + 显式容量 + 无隐藏'
             '分配」的前提。'),
    ),
    dict(
        target='ASL/Collections/CompactBitStructures.h', ns='ASL::Collections',
        title='紧凑位结构',
        members=['RankSelectBitvector', 'BitSet2D', 'RoaringBitmap', 'BitpackedVector'],
        why=('四种结构都用位打包节省空间：秩/选择位向量、二维位图、Roaring 位图、'
             '位压缩向量。共享「64 位字 + popcount + 边界字处理」的骨架。'),
    ),
    dict(
        target='ASL/Threading/ThreadPrimitives.h', ns='ASL::Threading',
        title='线程同步原语',
        members=['FuturePromiseLite', 'CyclicBarrier', 'CountDownLatch', 'SequenceLock',
                 'HazardPointer', 'TokenBucketLimiter', 'CountingSemaphore', 'Lock'],
        why=('八种原语都是「协调多线程访问」： futuro/promise、栅栏、闭锁、顺序锁、'
             '危险指针、令牌桶、信号量、锁与守卫。共享「原子状态 + 无虚假唤醒 + '
             '显式超时」的实现约定。'),
    ),
    dict(
        target='ASL/Mathematics/OptimizationMethods.h', ns='ASL::Mathematics',
        title='数值优化方法',
        members=['SecantMethod', 'GaussNewtonFit', 'GoldenSectionSearch', 'MullerMethod',
                 'ConjugateGradient', 'BrentMinimizer', 'NelderMead'],
        why=('七种方法都做「迭代逼近极值或根」：割线、高斯牛顿、黄金分割、Muller、'
             '共轭梯度、Brent、Nelder-Mead。共享「容差判定 + 最大迭代数 + 收敛'
             '历史记录」的框架。'),
    ),
]


def extract(path, ns):
    txt = open(path, encoding='utf-8', errors='ignore').read()
    blocks = re.findall(r'// =+\n(.*?)\n// =+', txt, re.S)
    header = blocks[0] if blocks else ''
    includes = re.findall(r'^#include .*$', txt, re.M)
    macros = re.findall(r'^#if.*?^#endif', txt, re.S | re.M)
    m = re.search(r'namespace ' + re.escape(ns) + r'\s*\{', txt)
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
//  实现已合并到 {target_name}（第 371 批）。
//  本文件仅为兼容既有 include 保留，新代码请直接包含 {target_name}。
// {'=' * 76}

#include "{target_name}"
'''
        with open(f'{base}/{name}.h', 'w', encoding='utf-8', newline='\r\n') as f:
            f.write(fwd)
