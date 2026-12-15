#!/usr/bin/env python3
"""通用按族合并脚本：参数化目标路径与命名空间。

机械重组：提取文件头注释、#include、条件宏块与 namespace 内定义，原样拼接；
源文件改为转发头。带目标名撞车检查（避免第 367 批的事故）。
"""
import os
import re
import sys

GROUPS = [
    dict(target='ASL/Text/TextFormatting.h', ns='ASL::Text',
         title='文本格式化与模板',
         members=['SprintfFormat','MustacheTemplate','TemplateRenderer','PluralRules','Sparkline'],
         why=('五种都以 String 为输入输出做格式化：printf 风格、Mustache 模板、'
              '通用模板渲染、复数形式、终端迷你图。共享 String/StringView 接口与'
              '「不分配中间结果」的约定。'),
    ),
    dict(target='ASL/Text/TextStructures.h', ns='ASL::Text',
         title='文本数据结构与解析',
         members=['RopeText','PieceTable','Eertree','RollingHash','PrattParser','UriParser','TomlLite'],
         why=('七种都以「文本序列」为操作对象：绳索、片段表、回文树、滚动哈希、'
              'Pratt 表达式解析、URI 解析、TOML 子集。共享字符游标与边界判定。'),
    ),
    dict(target='ASL/Net/NetworkProtocols.h', ns='ASL::Net',
         title='网络协议与流量控制',
         members=['RttEstimator','CongestionControlAimd','RateLimiting','WebSocketFrame','IcmpPacket','Pop3Parser'],
         why=('六种都实现「报文/速率的状态机」：RTT 估计、AIMD 拥塞控制、令牌桶限速、'
              'WebSocket 帧、ICMP 报文、POP3 响应。共享字节序读写与状态转移。'),
    ),
    dict(target='ASL/Net/NetworkAddressing.h', ns='ASL::Net',
         title='网络地址与掩码',
         members=['MacAddressBits','CidrBlock'],
         why=('MAC 位操作与 CIDR 前缀运算都处理「定长位串的前缀/掩码」，共享位宽'
              '校验与文本解析。'),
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
        n = len(txt)
        while i < n:
            ch = txt[i]
            # 跳过行注释 / 块注释 / 字符串与字符字面量：它们里面的花括号
            # 不参与配平（否则注释里的 "}" 会提前结束 namespace）。
            if ch == '/' and i + 1 < n and txt[i + 1] == '/':
                while i < n and txt[i] != '\n':
                    i += 1
                continue
            if ch == '/' and i + 1 < n and txt[i + 1] == '*':
                i += 2
                while i + 1 < n and not (txt[i] == '*' and txt[i + 1] == '/'):
                    i += 1
                i += 2
                continue
            if ch in ('"', "'"):
                quote = ch
                i += 1
                while i < n:
                    if txt[i] == '\\':
                        i += 2
                        continue
                    if txt[i] == quote:
                        i += 1
                        break
                    i += 1
                continue
            if ch == '{':
                depth += 1
            elif ch == '}':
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
//  实现已合并到 {target_name}（第 373 批）。
//  本文件仅为兼容既有 include 保留，新代码请直接包含 {target_name}。
// {'=' * 76}

#include "{target_name}"
'''
        with open(f'{base}/{name}.h', 'w', encoding='utf-8', newline='\r\n') as f:
            f.write(fwd)
