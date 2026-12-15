#!/usr/bin/env python3
"""第 367 批：按语义族合并 Algorithms / Text 的碎片头。

机械重组：提取每个源文件的文件头注释、#include、条件宏块与 namespace 内定义，
原样拼接进目标文件；源文件改为转发头。

与第 367 批的 merge_kernels.py 同一思路，这里泛化到任意命名空间与目录。
"""
import re

GROUPS = [
    dict(
        target='ASL/Algorithms/SearchTrees.h', ns='ASL::Algorithms',
        title='搜索树与有序映射',
        members=['BinaryTrie', 'CartesianTree', 'TreapMap', 'OrderStatisticTree',
                 'BTreeMap', 'TernarySearchTree', 'RadixTree', 'AvlTreeOrderedSet',
                 'FractalTreeIndex'],
        why=('九种树结构解决同一类问题：按键组织数据并支持高效查找/插入/删除。'
             '二叉字典树、笛卡尔树、Treap、AVL、B 树、基数树、三叉树、顺序统计树、'
             '分形树索引——它们共享「节点 + 比较/前缀判定 + 旋转或分裂」的骨架，'
             '且都以为调用方提供显式容量/无隐藏分配为前提。'),
    ),
    dict(
        target='ASL/Algorithms/RangeStructures.h', ns='ASL::Algorithms',
        title='区间查询与静态范围结构',
        members=['IntervalUnion', 'DisjointSparseTable', 'SparseTable',
                 'MergeSortTree', 'SegmentTree2D', 'MoAlgorithm', 'BinaryLifting'],
        why=('七种结构都回答「某个区间/范围上的聚合查询」：区间并、稀疏表 RMQ、'
             '归并排序树、二维线段树、莫队离线查询、倍增跳跃。共同前提是静态或'
             '增量式预处理 + O(1)~O(log n) 查询，合并后区间规范化与哨兵处理只有一份。'),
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
//  实现已合并到 {target_name}（第 367 批）。
//  本文件仅为兼容既有 include 保留，新代码请直接包含 {target_name}。
// {'=' * 76}

#include "{target_name}"
'''
        with open(f'{base}/{name}.h', 'w', encoding='utf-8', newline='\r\n') as f:
            f.write(fwd)
