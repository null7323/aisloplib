#!/usr/bin/env python3
# ============================================================================
#  tools/CheckWindowsHeaders.py
#  Windows 宏卫生的静态守卫
#
#  ASL 是 header-only 库，任意一个公开头都可能被用户单独包含。
#  只要有一个头 #include <windows.h> 之后忘了立刻清理 ANSI/WIDE 映射宏，
#  ASL 的声明就会在那个 TU 里被改写成 ...A / ...W，与别的 TU 不一致
#  （ODR 违规），而且往往要等到用户混用单头包含时才暴露。
#
#  本脚本做纯文本检查，不依赖编译器，可以在任何平台/CI 上跑：
#      python tools/CheckWindowsHeaders.py
#
#  规则：
#    1. 每个 #include <windows.h> 之后必须紧跟 WindowsAnsiMapping.h；
#       OSLibrary/Windows/Internal/Api.h 是例外——它在所有 SDK 头之后
#       统一包含 StripWindowsMacros.h（后者会间接包含同一份清单）。
#    2. StripWindowsMacros.h 必须包含 WindowsAnsiMapping.h（清单只有一份）。
#    3. WindowsAnsiMapping.h / StripWindowsMacros.h 都不得有 #pragma once，
#       因为它们是可重复执行的清理动作，不是普通头。
#    4. 清理清单里的 #undef 数量不少于 200（防止清单被误删一大半）。
#
#  退出码：0 = 全部通过；1 = 发现问题（逐条打印）。
# ============================================================================

import io
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASL = os.path.join(ROOT, 'ASL')
ANSI_HEADER = 'WindowsAnsiMapping.h'
STRIP_HEADER = 'StripWindowsMacros.h'
UMBRELLA_CLEANER = os.path.join('ASL', 'OSLibrary', 'Windows', 'Internal', 'Api.h')


def read(path):
    with io.open(path, 'r', encoding='utf-8', errors='replace', newline='') as f:
        return f.read()


def headers():
    for base, dirs, names in os.walk(ASL):
        dirs[:] = [d for d in dirs if d not in ('.git', 'build')]
        for name in names:
            if name.endswith('.h'):
                yield os.path.join(base, name)


def main():
    problems = []
    checked = 0

    for path in headers():
        text = read(path)
        lines = text.splitlines()
        # 只认真正的预处理指令行：清理头自己的说明文档里也会提到
        # #include <windows.h>，不能把它当成引入点。
        candidates = [i for i, l in enumerate(lines)
                      if l.strip() == '#include <windows.h>']
        if not candidates:
            continue
        checked += 1
        rel = os.path.relpath(path, ROOT).replace('\\', '/')
        idx = candidates[0]

        # 允许中间夹着别的 SDK 头（Api.h 就是这种），但清理动作必须
        # 出现在同一个条件编译块内、且在 #else / #endif 之前。
        window = lines[idx + 1: idx + 24]
        tail = []
        for line in window:
            s = line.strip()
            if s.startswith('#else') or s.startswith('#endif'):
                break
            tail.append(s)

        joined = '\n'.join(tail)
        if rel == UMBRELLA_CLEANER.replace('\\', '/'):
            if STRIP_HEADER not in joined:
                problems.append('%s: Api.h 在 windows.h 之后没有包含 %s'
                                % (rel, STRIP_HEADER))
        elif ANSI_HEADER not in joined:
            problems.append('%s: #include <windows.h> 之后没有立刻包含 %s'
                            % (rel, ANSI_HEADER))

    strip_path = os.path.join(ASL, 'OSLibrary', 'Windows', 'Internal', STRIP_HEADER)
    ansi_path = os.path.join(ASL, 'Internal', ANSI_HEADER)
    for path in (strip_path, ansi_path):
        if not os.path.isfile(path):
            problems.append('缺少清理头: %s' % os.path.relpath(path, ROOT))
            continue
        text = read(path)
        directives = [l.strip() for l in text.splitlines()
                      if l.strip().startswith('#') and not l.strip().startswith('#!')]
        if '#pragma once' in directives:
            problems.append('%s 不应使用 #pragma once（要能重复执行）'
                            % os.path.relpath(path, ROOT).replace('\\', '/'))
        if path == strip_path and not any(ANSI_HEADER in d and d.startswith('#include')
                                          for d in directives):
            problems.append('%s 没有复用 %s（清单会走样）'
                            % (STRIP_HEADER, ANSI_HEADER))
        if path == ansi_path:
            count = sum(1 for l in text.splitlines() if l.strip().startswith('#undef'))
            if count < 200:
                problems.append('%s 只有 %d 条 #undef，清单可能被截断'
                                % (ANSI_HEADER, count))
            print('[hygiene] %s: %d 条映射宏 #undef' % (ANSI_HEADER, count))

    print('[hygiene] 检查了 %d 个引入 <windows.h> 的头文件' % checked)
    if problems:
        for p in problems:
            print('[hygiene][FAIL] ' + p, file=sys.stderr)
        return 1
    print('[hygiene] OK：所有引入点都紧跟清理动作')
    return 0


if __name__ == '__main__':
    sys.exit(main())
