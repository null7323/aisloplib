# -*- coding: utf-8 -*-
"""
同步 Visual Studio 工程文件中的头文件条目。

问题
----------------------------------------------------------------------------
  `ASL.vcxproj` 与 `ASL.vcxproj.filters` 里逐个列出了 700+ 个头文件。
  header-only 库持续新增头文件时，这两份清单很容易漏更新，表现为
  VS 解决方案资源管理器里看不到新文件（虽然不影响编译）。

行为
----------------------------------------------------------------------------
  * 扫描 `ASL/` 与 `Extension/` 下全部 `.h`；
  * 把 `ASL.vcxproj` 缺失的 `<ClInclude>` 补进已有的 ItemGroup；
  * 把 `ASL.vcxproj.filters` 缺失的条目补上，并按目录分配到对应 filter
    （filter 不存在时同时补 `<Filter>` 定义，GUID 由路径哈希稳定生成）；
  * 只增不删：已存在的条目原样保留，避免打乱手工维护的顺序。

用法（项目根目录）::

    python tools/SyncVSProject.py          # 检查并补齐
    python tools/SyncVSProject.py --check  # 只报告缺失数量，不写文件

设计取舍
----------------------------------------------------------------------------
  * 用稳定哈希生成 Filter GUID，重复运行不会产生新 GUID。
  * 不尝试排序或重排已有条目，diff 保持最小。
"""

from __future__ import annotations

import argparse
import hashlib
import os
import re
import sys

SKIP_DIRS = {'.git', 'build', 'bin', 'obj', '.vs', 'Legacy'}
PROJECT = 'ASL.vcxproj'
FILTERS = 'ASL.vcxproj.filters'

INCLUDE_RE = re.compile(r'<ClInclude Include="([^"]+)"')
FILTER_INCLUDE_RE = re.compile(
    r'<ClInclude Include="([^"]+)">\s*<Filter>([^<]*)</Filter>\s*</ClInclude>')
FILTER_DEF_RE = re.compile(r'<Filter Include="([^"]+)">\s*<UniqueIdentifier>([^<]*)</UniqueIdentifier>')


def headers(root: str):
    for base in ('ASL', 'Extension'):
        directory_root = os.path.join(root, base)
        if not os.path.isdir(directory_root):
            continue
        for directory, subdirs, files in os.walk(directory_root):
            subdirs[:] = [d for d in subdirs if d not in SKIP_DIRS]
            for name in sorted(files):
                if name.endswith('.h'):
                    full = os.path.join(directory, name)
                    yield os.path.relpath(full, root).replace('/', '\\')


def filter_guid(name: str) -> str:
    digest = hashlib.md5(('xcl-filter:' + name).encode('utf-8')).hexdigest().upper()
    return '{' + digest[0:8] + '-' + digest[8:12] + '-' + digest[12:16] + '-' + \
           digest[16:20] + '-' + digest[20:32] + '}'


def parent_filter(path: str) -> str:
    parts = path.split('\\')[:-1]
    return '\\'.join(parts) if parts else ''


def insert_before(text: str, marker: str, payload: str, indent: str = '    ') -> str:
    index = text.find(marker)
    if index < 0:
        raise SystemExit('找不到插入点：' + marker)
    return text[:index] + payload + text[index:]


def sync_project(root: str, apply: bool) -> int:
    files = list(headers(root))
    project_path = os.path.join(root, PROJECT)
    with open(project_path, encoding='utf-8') as stream:
        project = stream.read()
    existing = set(item.replace('/', '\\') for item in INCLUDE_RE.findall(project))
    missing = [path for path in files if path not in existing]

    if missing:
        payload = ''.join('    <ClInclude Include="%s" />\n' % path for path in missing)
        project = insert_before(project, '  </ItemGroup>\n', payload)
        if apply:
            with open(project_path, 'w', encoding='utf-8', newline='\r\n') as stream:
                stream.write(project)

    filters_path = os.path.join(root, FILTERS)
    filters = ''
    if os.path.exists(filters_path):
        with open(filters_path, encoding='utf-8') as stream:
            filters = stream.read()
        present = set(item.replace('/', '\\') for item, _group in FILTER_INCLUDE_RE.findall(filters))
        defined = dict(FILTER_DEF_RE.findall(filters))

        needed_filters = []
        for path in files:
            if path in present:
                continue
            group = parent_filter(path)
            if group and group not in defined and group not in needed_filters:
                needed_filters.append(group)

        entries = []
        for path in files:
            if path in present:
                continue
            group = parent_filter(path)
            if group:
                entries.append('    <ClInclude Include="%s">\n      <Filter>%s</Filter>\n'
                               '    </ClInclude>\n' % (path, group))
            else:
                entries.append('    <ClInclude Include="%s" />\n' % path)

        if entries:
            filters = insert_before(filters, '  </ItemGroup>\n', ''.join(entries))
        if needed_filters:
            definitions = ''.join(
                '    <Filter Include="%s">\n      <UniqueIdentifier>%s</UniqueIdentifier>\n'
                '    </Filter>\n' % (name, filter_guid(name)) for name in needed_filters)
            filters = insert_before(filters, '  </ItemGroup>\n', definitions)
        if apply and (entries or needed_filters):
            with open(filters_path, 'w', encoding='utf-8', newline='\r\n') as stream:
                stream.write(filters)

    print('vs project sync: headers=%d missing_in_vcxproj=%d'
          % (len(files), len(missing)))
    return 0


def main(argv) -> int:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--check', action='store_true', help='只报告，不写文件')
    args = parser.parse_args(argv[1:])
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    return sync_project(root, not args.check)


if __name__ == '__main__':
    sys.exit(main(sys.argv))
