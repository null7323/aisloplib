#!/usr/bin/env python3
"""为缺少 XML 注释的公共符号补写文档块（逐文件即时解析，保证行号一致）。

用法：
    python tools/ApiDocStub.py --dry-run   # 只统计
    python tools/ApiDocStub.py             # 写入源文件

安全策略：
    * 先解析单个文件再立刻插入，行号不会因其它文件的修改而漂移；
    * 只对“看起来确实是该种类声明”的行插入（类型/别名/字段/方法分别校验）；
    * 目标行是注释、预处理行或已有文档时跳过；
    * 只插入注释行，不改变任何代码；保留 CRLF/LF。
"""
import os
import re
import sys

import ApiDocGen


def escape_xml(text):
    """XML 注释正文转义。"""
    return (text.replace('&', '&amp;').replace('<', '&lt;')
            .replace('>', '&gt;'))


def describe(record):
    """按符号种类生成注释行（不含缩进）。"""
    kind = record['kind']
    name = escape_xml(record['name'])
    signature = record['signature']
    lines = []
    if kind == 'type':
        lines.append('<summary>类型 <c>%s</c>：职责与用法见下列公开成员。</summary>'
                     % name)
    elif kind == 'enumvalue':
        lines.append('<summary>枚举值 <c>%s</c>。</summary>' % name)
    elif kind == 'alias':
        lines.append('<summary>别名 <c>%s</c>：等价于声明中的目标类型。</summary>'
                     % name)
    elif kind == 'field':
        lines.append('<summary>字段 <c>%s</c>：保存所属类型的状态。</summary>'
                     % name)
    else:
        params, prefix = ApiDocGen.split_parameters(signature)
        constructor = record['scope'] == name
        if constructor:
            lines.append('<summary>构造 <c>%s</c>：按参数初始化实例。</summary>'
                         % name)
        else:
            lines.append('<summary>函数 <c>%s</c>：按参数完成对应操作。</summary>'
                         % name)
        for index, raw in enumerate(params):
            # 匿名参数（类型串）退化为 argN，避免把类型塞进 name 属性
            clean = raw.replace('/*', ' ').replace('*/', ' ').strip()
            param = clean if re.match(r'^[A-Za-z_]\w*$', clean) else ('arg%d' % (index + 1))
            lines.append('<param name="%s">输入参数 <c>%s</c>。</param>'
                         % (param, escape_xml(param if param == clean else clean)))
        if not constructor and prefix and not prefix.endswith('void'):
            lines.append('<returns>操作结果。</returns>')
    return lines


def line_matches(record, stripped):
    """目标行是否确实像该种类的声明（避免插进语句或文档中间）。"""
    if not stripped or stripped.startswith('#'):
        return False
    if (stripped.startswith('///') or stripped.startswith('//') or
            stripped.startswith('/*') or stripped.startswith('*')):
        return False
    kind = record['kind']
    if kind == 'type':
        return re.match(r'^(template\b|class\b|struct\b|enum\b|union\b)',
                        stripped) is not None
    if kind == 'alias':
        return stripped.startswith('using ') or stripped.startswith('typedef ')
    if kind == 'enumvalue':
        return re.match(r'^[A-Za-z_]\w*', stripped) is not None
    if kind == 'method':
        if '(' in stripped:
            return True
        # 多行签名 / 友元运算符 / 静态常量定义：首行可能不含 '('
        return ('operator' in stripped or stripped.endswith('=') or
                stripped.endswith('('))
    if kind == 'field':
        if ';' in stripped:
            return True
        return re.match(r'^(inline|static|constexpr|const|typename|using|'
                        r'friend|[A-Za-z_][\w:<>,\s\*&]*)$', stripped) is not None
    return False


def patch_file(path, targets, dry_run):
    with open(path, 'r', encoding='utf-8', newline='') as handle:
        raw = handle.read()
    newline = '\r\n' if '\r\n' in raw else '\n'
    lines = raw.split(newline)
    if lines and lines[-1] == '':
        lines.pop()
    # 多行宏续行不能插入注释（会截断 '\' 续行）
    continuation = set()
    for index, line in enumerate(lines):
        if line.rstrip().endswith('\\') and index + 1 < len(lines):
            continuation.add(index + 2)
    output = []
    inserted = 0
    for number, line in enumerate(lines, start=1):
        record = targets.get(number)
        if record is not None and number not in continuation:
            stripped = line.strip()
            previous = lines[number - 2].strip() if number >= 2 else ''
            if line_matches(record, stripped) and not previous.startswith('///'):
                indent = line[:len(line) - len(line.lstrip())]
                block = describe(record)
                output.append(indent + '/// ' + block[0])
                for extra in block[1:]:
                    output.append(indent + '/// ' + extra)
                inserted += 1
        output.append(line)
    if inserted and not dry_run:
        with open(path, 'w', encoding='utf-8', newline='') as handle:
            handle.write(newline.join(output) + newline)
    return inserted


def main():
    dry_run = '--dry-run' in sys.argv
    files = 0
    symbols = 0
    remaining = 0
    for dirpath, _, filenames in os.walk(ApiDocGen.SRC):
        for filename in sorted(filenames):
            if not filename.endswith('.h'):
                continue
            full = os.path.join(dirpath, filename)
            module = ApiDocGen.module_of(os.path.relpath(full, ApiDocGen.ROOT))
            records = ApiDocGen.parse_header(full, module)
            targets = {}
            for record in records:
                if record['documented'] or record['line'] <= 0:
                    continue
                if not record['signature'].strip():
                    continue
                targets.setdefault(record['line'], record)
            if not targets:
                continue
            remaining += len(targets)
            inserted = patch_file(full, targets, dry_run)
            if inserted:
                files += 1
                symbols += inserted
    print('%s %d 个文件、%d 个符号（候选 %d，跳过 %d）' % (
        '将插入' if dry_run else '已插入', files, symbols, remaining,
        remaining - symbols))
    return 0


if __name__ == '__main__':
    sys.exit(main())
