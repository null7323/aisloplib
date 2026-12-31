# -*- coding: utf-8 -*-
"""
XML 文档质量度量工具（与 XmlDoc.py 配套）。

XmlDoc.py 的 stub/enrich 会批量生成最小文档，例如：
    /// <summary>成员 <c>Count</c>。</summary>
    /// <param name="key">参数 <c>key</c>。</param>
    /// <returns>函数结果。</returns>
这些标签语法合法、覆盖率达标，但不含任何语义。本工具专门统计这类
「占位注释」，用于驱动逐文件的精修工作，并在精修后防止回退。

子命令
----------------------------------------------------------------------------
  stats    统计占位注释数量，按目录和文件排序
  check    若占位注释超过阈值则返回非零（供 CI 或构建脚本使用）

用法（项目根目录）::

    python tools/XmlDocQuality.py stats
    python tools/XmlDocQuality.py stats --top 40
    python tools/XmlDocQuality.py check --max 1000

设计取舍
----------------------------------------------------------------------------
  * 只读，不修改任何源码。
  * 只匹配 XmlDoc.py 生成器的精确输出格式，避免把正常短语误判为占位。
  * 同时覆盖 ASL/ 与 Extension/（XmlDoc.py 的 wrap/stub 只处理 ASL/）。
"""

from __future__ import annotations

import argparse
import os
import re
import sys
from collections import defaultdict

SKIP_DIRS = {'.git', 'build', 'bin', 'obj', '.vs', 'Legacy'}

# 与 XmlDoc.py cmd_stub / cmd_enrich 的输出格式逐字对应。
PLACEHOLDER_SUMMARY = re.compile(r'///\s*<summary>(成员|字段|函数)\s*<c>[^<>]*</c>。</summary>')
PLACEHOLDER_PARAM = re.compile(r'///\s*<param\s+name="[^"]+">参数\s*<c>[^<>]*</c>。</param>')
PLACEHOLDER_RETURNS = re.compile(r'///\s*<returns>函数结果。</returns>')


def headers(root: str):
    """遍历库本体与扩展模块的全部头文件。"""
    for base in (root, os.path.join(os.path.dirname(root), 'Extension'),
                 os.path.join(os.path.dirname(root), 'Bridge')):
        if not os.path.isdir(base):
            continue
        for directory, subdirs, files in os.walk(base):
            subdirs[:] = [d for d in subdirs if d not in SKIP_DIRS]
            for name in sorted(files):
                if name.endswith('.h'):
                    yield os.path.join(directory, name)


def count_placeholders(path: str):
    """返回 (summary, param, returns, 总行数)。"""
    with open(path, encoding='utf-8', errors='replace') as stream:
        text = stream.read()
    return (len(PLACEHOLDER_SUMMARY.findall(text)),
            len(PLACEHOLDER_PARAM.findall(text)),
            len(PLACEHOLDER_RETURNS.findall(text)),
            text.count('///'))


def collect(root: str):
    """返回按目录聚合的统计与文件明细。"""
    by_dir = defaultdict(lambda: [0, 0, 0, 0, 0])   # summary,param,returns,docs,files
    by_file = []
    for path in headers(root):
        summary, param, returns, docs = count_placeholders(path)
        rel = os.path.relpath(path, os.path.dirname(root))
        parts = rel.replace('\\', '/').split('/')
        group = parts[0] if len(parts) > 1 else '(root)'
        total = summary + param + returns
        entry = by_dir[group]
        entry[0] += summary
        entry[1] += param
        entry[2] += returns
        entry[3] += docs
        entry[4] += 1
        by_file.append((total, summary, param, returns, docs, rel))
    by_file.sort(key=lambda row: (-row[0], row[5]))
    return by_dir, by_file


def cmd_stats(root: str, top: int) -> int:
    by_dir, by_file = collect(root)
    print('%-20s %9s %9s %9s %9s %7s %7s'
          % ('目录', '占位摘要', '占位参数', '占位返回', '占位合计', '注释行', '文件'))
    print('-' * 78)
    for name in sorted(by_dir, key=lambda key: -(sum(by_dir[key][:3]))):
        summary, param, returns, docs, files = by_dir[name]
        print('%-20s %9d %9d %9d %9d %7d %7d'
              % (name, summary, param, returns, summary + param + returns, docs, files))
    print('-' * 78)
    totals = [sum(values[index] for values in by_dir.values()) for index in range(5)]
    print('合计：占位摘要=%d 占位参数=%d 占位返回=%d 占位合计=%d 注释行=%d 文件=%d'
          % (totals[0], totals[1], totals[2], sum(totals[:3]), totals[3], totals[4]))

    if top:
        print('\n占位最多的 %d 个文件：' % top)
        for total, summary, param, returns, docs, rel in by_file[:top]:
            print('%6d  (%4d/%4d/%4d)  %s' % (total, summary, param, returns, rel))
    return 0


def cmd_check(root: str, maximum: int) -> int:
    by_dir, _ = collect(root)
    total = sum(sum(values[:3]) for values in by_dir.values())
    print('xml quality: 占位注释=%d 上限=%d' % (total, maximum))
    if total > maximum:
        print('  超过上限：仍有 %d 条模板注释待精修' % (total - maximum))
        return 1
    return 0


def main(argv) -> int:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('command', choices=('stats', 'check'))
    parser.add_argument('--top', type=int, default=0, help='stats 输出的文件明细条数')
    parser.add_argument('--max', type=int, default=0, help='check 的占位注释上限')
    args = parser.parse_args(argv[1:])

    here = os.path.dirname(os.path.abspath(__file__))
    root = os.path.join(os.path.dirname(here), 'ASL')
    if args.command == 'stats':
        return cmd_stats(root, args.top)
    return cmd_check(root, args.max)


if __name__ == '__main__':
    sys.exit(main(sys.argv))
