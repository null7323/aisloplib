# -*- coding: utf-8 -*-
"""
XML 文档规则化改写工具（XmlDoc.py 批量生成的占位注释的兜底处理）。

定位
----------------------------------------------------------------------------
  XmlDoc.py 的 stub/enrich 生成的是「成员 <c>X</c>。」「参数 <c>x</c>。」
  「函数结果。」这类零信息注释。人工精修覆盖重点 API 之后，本工具用
  标识符语义规则把剩余占位改写成「带行为、边界、返回值口径」的描述。

  它**不替代人工精修**：规则只能依据方法名/参数名推断通用语义。重点公共
  API 仍应由人（或 agent）读代码后重写。本工具的价值是把全库剩余占位从
  「完全没有信息」提升到「能定位、能判断方向」。

改写规则
----------------------------------------------------------------------------
  <summary>  按方法名前缀（Get/Set/Is/Has/Try/Add/Remove/Clear/Count/...）
             套用对应句式；字段改为状态说明。
  <param>    按参数名查语义表（key/index/count/text/...）；未命中时给出
             「类型与用途见签名」的兜底。
  <returns>  按方法名推断口径（Try/Is/Get/To/Count...）。

用法（项目根目录）::

    python tools/XmlDocRewrite.py dry-run     # 只统计，不写文件
    python tools/XmlDocRewrite.py apply       # 实际改写

设计取舍
----------------------------------------------------------------------------
  * 只匹配 XmlDoc.py 的精确输出格式，不会碰已有实质注释。
  * 只改注释行，绝不改代码行。
  * 幂等：对已改写过的文件再跑一次不会产生变化。
  * 输出保持原缩进，改写后的文本不含裸 < > &（标识符本身安全）。
"""

from __future__ import annotations

import argparse
import os
import re
import sys

SKIP_DIRS = {'.git', 'build', 'bin', 'obj', '.vs', 'Legacy'}

SUMMARY = re.compile(r'^(?P<indent>\s*)/// <summary>(?P<kind>成员|字段|函数) <c>(?P<name>[^<>]+)</c>。</summary>$')
PARAM = re.compile(r'^(?P<indent>\s*)/// <param name="(?P<name>[^"]+)">参数 <c>[^<>]*</c>。</param>$')
RETURNS = re.compile(r'^(?P<indent>\s*)/// <returns>函数结果。</returns>$')

# (正则, 摘要模板)。按顺序匹配，第一个命中生效。
SUMMARY_RULES = [
    (r'^Get(?=[A-Z_]|$)', '获取 <c>{name}</c> 对应的值；只读，不改变对象状态。'),
    (r'^Set(?=[A-Z_]|$)', '设置 <c>{name}</c> 对应的值；校验与副作用见实现。'),
    (r'^Is(?=[A-Z_]|$)', '判断 <c>{name}</c> 描述的条件是否成立。'),
    (r'^Has(?=[A-Z_]|$)', '判断当前对象是否具有 <c>{name}</c> 描述的特征或成员。'),
    (r'^Can(?=[A-Z_]|$)', '判断当前对象能否执行 <c>{name}</c> 描述的操作。'),
    (r'^Try(?=[A-Z_]|$)', '尝试完成 <c>{name}</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。'),
    (r'^(Add|Append|Push|Insert|Enqueue)(?=[A-Z_]|$)', '向当前对象追加内容；容量不足时的扩容策略由实现决定。'),
    (r'^(Remove|Erase|Delete|Pop|Dequeue|Discard)(?=[A-Z_]|$)', '移除 <c>{name}</c> 对应的元素；元素不存在时的行为见实现说明。'),
    (r'^(Clear|Reset)(?=[A-Z_]|$)', '清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。'),
    (r'^(Count|Length|Size|Capacity)(?=[A-Z_]|$)', '返回 <c>{name}</c> 表示的计数或容量；空对象返回 0。'),
    (r'^Contains(?=[A-Z_]|$)', '判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。'),
    (r'^(ToString|ToText|ToHex|ToBase64)(?=[A-Z_]|$)', '返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。'),
    (r'^(Parse|From)(?=[A-Z_]|$)', '从输入构造或解析出 <c>{name}</c> 对应的值；非法输入的处理方式见返回值说明。'),
    (r'^(Compute|Calculate|Evaluate|Measure)(?=[A-Z_]|$)', '执行计算并返回结果；复杂度与边界条件见实现。'),
    (r'^(Create|Build|Make|Generate|New)(?=[A-Z_]|$)', '构造并返回 <c>{name}</c> 描述的新实例或结果。'),
    (r'^(Validate|Verify|Check)(?=[A-Z_]|$)', '校验输入是否满足 <c>{name}</c> 描述的约束。'),
    (r'^(Load|Save|Read|Write|Open|Close)(?=[A-Z_]|$)', '执行 <c>{name}</c> 描述的读写或生命周期操作；失败条件见返回值说明。'),
    (r'^(Dispose|Release|Destroy)(?=[A-Z_]|$)', '释放当前对象持有的资源；释放后对象不应再被使用。'),
    (r'^(Merge|Combine|Union)(?=[A-Z_]|$)', '把另一个对象的内容合并进当前对象；冲突处理见实现。'),
    (r'^(Sort|Reverse|Shuffle)(?=[A-Z_]|$)', '按实现定义的顺序重排当前对象的内容。'),
    (r'^(Trace|Log|Debug|Info|Warn|Error)(?=[A-Z_]|$)', '输出 <c>{name}</c> 对应的日志级别消息。'),
]

FIELD_SUMMARY = '保存 <c>{name}</c> 的状态；类型与取值范围见声明。'
FUNCTION_SUMMARY = '执行 <c>{name}</c> 定义的操作；具体语义见实现。'
MEMBER_SUMMARY = '提供 <c>{name}</c> 相关的功能；具体语义见实现。'

# 参数名 -> 语义说明。键为小写比较。
PARAM_HINTS = {
    'key': '用于定位条目的键；比较规则由容器实现决定',
    'keys': '一组键；顺序与重复元素的处理见实现',
    'value': '要写入、比较或匹配的值',
    'values': '一组待处理的值',
    'index': '从 0 开始的位置索引；越界行为见实现',
    'startindex': '起始位置（从 0 开始）',
    'endindex': '结束位置（不含）',
    'count': '元素个数',
    'length': '长度（元素个数或字节数）',
    'offset': '相对起始位置的偏移量',
    'size': '大小（元素个数或字节数）',
    'x': '横坐标（列）',
    'y': '纵坐标（行）',
    'width': '宽度（元素或像素列数）',
    'height': '高度（元素或像素行数）',
    'text': '输入文本（UTF-8 编码）',
    'input': '输入数据',
    'output': '输出缓冲；成功时被写入结果',
    'result': '接收结果的输出参数；失败时通常保持不变',
    'buffer': '目标缓冲区',
    'source': '源对象或源数据',
    'destination': '目标对象或目标缓冲区',
    'other': '参与比较或合并的另一个对象',
    'comparison': '比较规则（序数、文化或大小写敏感性）',
    'comparer': '自定义比较器',
    'options': '可选项；默认值表示采用实现推荐的默认行为',
    'format': '目标格式',
    'path': '文件或路径字符串',
    'name': '名称标识',
    'type': '类型标识',
    'token': '取消令牌；触发后操作应尽快结束',
    'cancellationtoken': '取消令牌；触发后操作应尽快结束',
    'timeout': '超时时长（毫秒）；超时后的返回口径见方法说明',
    'capacity': '容量上限',
    'item': '单个元素',
    'items': '元素序列',
    'predicate': '判定条件；返回 true 的元素被选中',
    'action': '对每个元素执行的回调',
    'callback': '回调函数',
    'now': '当前时间（毫秒）',
    'seed': '随机种子；相同种子产生可复现的序列',
    'lifetime': '生命周期或存活时长',
    'priority': '优先级；数值方向（越大越优先或反之）见类型说明',
    'id': '外部标识符，用于在堆或表中稳定定位元素',
    'mask': '位掩码',
    'bit': '位索引或位掩码',
    'delta': '增量；正负号表示方向',
    'radix': '进制（2 到 36）',
    'separator': '分隔符',
}

TRY_RETURN = '成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。'
COND_RETURN = '条件成立时返回 <c>true</c>，否则返回 <c>false</c>。'
QUERY_RETURN = '返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。'
TEXT_RETURN = '返回格式化后的文本；失败或对象为空时返回空串。'
COUNT_RETURN = '返回计数、长度或容量；空对象返回 0。'
GENERIC_RETURN = '返回操作结果或计算值；失败条件见方法说明。'


def headers(root: str):
    for base in (root, os.path.join(os.path.dirname(root), 'Extension')):
        if not os.path.isdir(base):
            continue
        for directory, subdirs, files in os.walk(base):
            subdirs[:] = [d for d in subdirs if d not in SKIP_DIRS]
            for name in sorted(files):
                if name.endswith('.h'):
                    yield os.path.join(directory, name)


def summary_for(kind: str, name: str) -> str:
    if kind == '字段':
        return FIELD_SUMMARY.format(name=name)
    for pattern, template in SUMMARY_RULES:
        if re.search(pattern, name):
            return template.format(name=name)
    return (FUNCTION_SUMMARY if kind == '函数' else MEMBER_SUMMARY).format(name=name)


def param_for(name: str) -> str:
    hint = PARAM_HINTS.get(name.lower())
    if hint:
        return hint
    return '其类型与用途由方法签名决定'


def returns_for(context: str) -> str:
    """context 是最近的 summary 里记录的方法名。"""
    if re.search(r'^Try', context):
        return TRY_RETURN
    if re.search(r'^(Is|Has|Can|Contains|Equals)', context):
        return COND_RETURN
    if re.search(r'^(Get|Find|Lookup|Peek|Front|Back|Top)', context):
        return QUERY_RETURN
    if re.search(r'^(To|Format)', context):
        return TEXT_RETURN
    if re.search(r'^(Count|Length|Size|Capacity)', context):
        return COUNT_RETURN
    return GENERIC_RETURN


def rewrite_file(path: str, apply: bool):
    with open(path, encoding='utf-8', errors='replace') as stream:
        lines = stream.read().split('\n')
    changed = [0, 0, 0]
    last_name = ''
    output = []
    for line in lines:
        match = SUMMARY.match(line)
        if match:
            name = match.group('name')
            last_name = name
            output.append('%s/// <summary>%s</summary>'
                          % (match.group('indent'), summary_for(match.group('kind'), name)))
            changed[0] += 1
            continue
        match = PARAM.match(line)
        if match:
            output.append('%s/// <param name="%s">%s。</param>'
                          % (match.group('indent'), match.group('name'),
                             param_for(match.group('name'))))
            changed[1] += 1
            continue
        match = RETURNS.match(line)
        if match:
            output.append('%s/// <returns>%s</returns>'
                          % (match.group('indent'), returns_for(last_name)))
            changed[2] += 1
            continue
        output.append(line)
    updated = '\n'.join(output)
    original = '\n'.join(lines)
    if apply and updated != original:
        with open(path, 'w', encoding='utf-8', newline='\n') as stream:
            stream.write(updated)
    return changed


def main(argv) -> int:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('command', choices=('dry-run', 'apply'))
    args = parser.parse_args(argv[1:])

    here = os.path.dirname(os.path.abspath(__file__))
    root = os.path.join(os.path.dirname(here), 'ASL')
    apply = args.command == 'apply'

    files = 0
    totals = [0, 0, 0]
    for path in headers(root):
        changed = rewrite_file(path, apply)
        if any(changed):
            files += 1
            for index in range(3):
                totals[index] += changed[index]
    print('%s: files=%d summary=%d param=%d returns=%d'
          % ('apply' if apply else 'dry-run', files, totals[0], totals[1], totals[2]))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
