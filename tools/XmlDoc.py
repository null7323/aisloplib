# -*- coding: utf-8 -*-
"""
XML 文档（Visual Studio IntelliSense）工具。

子命令
----------------------------------------------------------------------------
  audit   统计每个头文件的声明数、<summary>/<param>/<returns> 覆盖率，
          并列出覆盖率最低的文件。
  wrap    把已有的 `/// 散文` 注释块机械转换成
          `/// <summary>...</summary>`（跳过已经包含 XML 标签的块）。
  enrich  为「已有 /// 文档块」的函数补 <param>/<returns>（保守解析：
          参数列表无法可靠解析时整条跳过，已有同名标签时不重复添加）。
  stub    为类 public 成员与命名空间级自由函数补最小文档（按花括号深度
          判定作用域，函数体内的语句不会被误判）。
  check   校验所有 /// 文档块的 XML 良构性（标签闭合、裸 < > &），
          发现非法块时返回非零并列出位置。

用法（项目根目录）::

    python tools/XmlDoc.py audit
    python tools/XmlDoc.py wrap            # 先跑 wrap
    python tools/XmlDoc.py enrich          # 再跑 enrich
    python tools/XmlDoc.py audit           # 复查覆盖率

设计取舍
----------------------------------------------------------------------------
  * 只插入/改写注释行，**从不修改任何代码行**，因此不会影响编译。
  * wrap 不发明内容：只把已有散文包进 <summary>。
  * enrich 的自动文本保持简短直白（"参数 <c>x</c>。" / "函数结果。"），
    作为简易文档够用；重要 API 的参数说明在源码里手工润色。
"""

from __future__ import annotations

import os
import re
import sys

SKIP_DIRS = {'.git', 'build', 'bin', 'obj', '.vs'}

# 函数声明启发式：以 ( 开头到 ) 结尾的行，且不是控制流语句
CONTROL = ('if', 'for', 'while', 'switch', 'catch', 'return', 'sizeof', 'static_assert',
           'decltype', 'alignof', 'noexcept', 'throw', 'else', 'do', 'case')

SIGNATURE = re.compile(r'^\s*(?:\[\[nodiscard\]\]\s*)?'
                       r'(?:template\s*<[^>]*>\s*)?'
                       r'(?:[A-Za-z_~][\w:<>,\s\*&]*?\s+)?'
                       r'(~?[A-Za-z_]\w*)\s*\(')


def headers(root: str):
    # 库本体在 ASL/，可选扩展模块在同级 Extension/。
    # 两者都是库代码，文档审计与单头检查都要覆盖到。
    bases = [root]
    for sibling_name in ('Extension', 'Bridge'):
        sibling = os.path.join(os.path.dirname(root), sibling_name)
        if os.path.isdir(sibling) and sibling not in bases:
            bases.append(sibling)
    for base in bases:
        for directory, subdirs, files in os.walk(base):
            subdirs[:] = [d for d in subdirs if d not in SKIP_DIRS]
            for name in sorted(files):
                if name.endswith('.h'):
                    yield os.path.join(directory, name)


def is_doc_line(line: str) -> bool:
    return line.lstrip().startswith('///')


KNOWN_TAGS = ('summary param returns typeparam remarks exception see seealso paramref '
              'typeparamref c code example list item para value inheritdoc br b i em strong').split()
TAG_RE = re.compile(r'</?(?:' + '|'.join(KNOWN_TAGS) + r')\b[^<>]*?/?>')


def escape_segment(text: str) -> str:
    text = re.sub(r'&(?!(?:amp|lt|gt|quot|apos|#\d+|#x[0-9A-Fa-f]+);)', '&amp;', text)
    return text.replace('<', '&lt;').replace('>', '&gt;')


def escape_prose(text: str) -> str:
    """保留已知 XML 标签，转义其余裸 < > &（例如 <T>、a <= b、A & B）。"""
    parts = []
    last = 0
    for match in TAG_RE.finditer(text):
        parts.append(escape_segment(text[last:match.start()]))
        parts.append(match.group(0))
        last = match.end()
    parts.append(escape_segment(text[last:]))
    return ''.join(parts)


def has_xml(block) -> bool:
    return any(TAG_RE.search(line) for line in block)


def doc_blocks(lines):
    """返回 [(start, end_exclusive, indent)]，仅连续的 /// 行。"""
    blocks = []
    index = 0
    while index < len(lines):
        if not is_doc_line(lines[index]):
            index += 1
            continue
        start = index
        while index < len(lines) and is_doc_line(lines[index]):
            index += 1
        indent = lines[start][:len(lines[start]) - len(lines[start].lstrip())]
        blocks.append((start, index, indent))
    return blocks


def macro_lines(plain):
    """返回属于宏定义（含反斜杠续行链）的行号集合。

    续行符会把下一行拼进宏体：若在链中插入 `///` 注释，注释会被拼进
    宏定义，导致后续所有代码错位。因此这些行必须完全跳过。
    """
    result = set()
    index = 0
    while index < len(plain):
        if plain[index].lstrip().startswith('#'):
            while index < len(plain) and plain[index].rstrip().endswith('\\'):
                result.add(index)
                index += 1
            if index < len(plain):
                result.add(index)
        index += 1
    return result


def split_params(text: str):
    """按顶层逗号切分参数列表。"""
    parts = []
    depth = 0
    angle = 0
    current = []
    for ch in text:
        if ch in '([':
            depth += 1
        elif ch in ')]':
            depth -= 1
        elif ch == '<':
            angle += 1
        elif ch == '>':
            angle = max(0, angle - 1)
        if ch == ',' and depth == 0 and angle == 0:
            parts.append(''.join(current))
            current = []
        else:
            current.append(ch)
    if current:
        parts.append(''.join(current))
    return parts


def param_name(part: str):
    """从参数声明里取名字；函数指针等无法解析时返回 None。"""
    text = part.strip()
    if not text or text == 'void':
        return None
    # 去掉默认值
    if '=' in text:
        text = text.split('=', 1)[0].rstrip()
    if '(' in text or ')' in text:      # 函数指针 / 数组退化，跳过
        return None
    match = re.search(r'([A-Za-z_]\w*)\s*(?:\[\s*\])?\s*$', text)
    if not match:
        return None
    name = match.group(1)
    if name in CONTROL:
        return None
    return name


def signature_info(line: str):
    """解析单行签名，返回 (name, params, returns_text) 或 None。"""
    stripped = line.strip()
    if not stripped or stripped.startswith('//') or stripped.startswith('#'):
        return None
    if '(' not in stripped:
        return None
    match = SIGNATURE.match(line)
    if not match:
        return None
    name = match.group(1)
    if name in CONTROL:
        return None
    open_index = line.find('(', match.end() - 1)
    if open_index < 0:
        return None
    depth = 0
    close_index = -1
    for i in range(open_index, len(line)):
        if line[i] == '(':
            depth += 1
        elif line[i] == ')':
            depth -= 1
            if depth == 0:
                close_index = i
                break
    if close_index < 0:
        return None
    before = line[:open_index]
    # 字段初始化（= ...）或 sizeof/alignof/decltype 等不是函数声明
    if '=' in before and 'operator' not in before:
        return None
    if re.search(r'\b(sizeof|alignof|decltype|static_assert|noexcept)\s*$', before):
        return None
    params_text = line[open_index + 1:close_index]
    names = []
    for part in split_params(params_text):
        if not part.strip():
            continue
        parsed = param_name(part)
        if parsed is None:
            return None
        names.append(parsed)
    head = line[:open_index].strip()
    returns = '' if head.endswith('void') or re.search(r'\bvoid$', head) else 'value'
    return name, names, returns


FIELD_PATTERN = re.compile(
    r'^\s*(?:(?:static|inline|constexpr|mutable|volatile)\s+)*'
    r'[A-Za-z_~][\w:<>,\s\*&]*?\s+([A-Za-z_]\w*)\s*(?:=[^;]*)?;\s*$')


def field_name(line: str):
    """识别字段声明；函数声明（第一个 '(' 出现在 '=' 之前）不算字段。"""
    left = line.split('=', 1)[0]
    if '(' in left and not line.strip().startswith('operator'):
        return None
    match = FIELD_PATTERN.match(line)
    return match.group(1) if match else None


def declaration_indices(plain):
    """按作用域判定，返回「类成员 / 命名空间级」声明所在行号集合。

    与 cmd_stub 使用同一套花括号深度 + namespace/class 栈逻辑，
    因此函数体内的调用语句不会被算成声明。
    """
    stack = []
    depth = 0
    pending_scope = None
    result = set()
    skip_prefix = ('//', '///', 'public:', 'private:', 'protected:', 'using ',
                   'typedef ', 'friend ', '};', '}', 'template', '#', 'return ',
                   'static_assert', 'enum ', 'struct ', 'class ')

    for index, raw in enumerate(plain):
        stripped = raw.strip()
        if re.match(r'^namespace\b[^{;]*$', stripped):
            pending_scope = 'namespace'
        elif re.match(r'^(template\s*<[^>]*>\s*)?(class|struct)\s+\w', stripped) \
                and not stripped.endswith(';'):
            pending_scope = 'class'

        cls = next((e for e in reversed(stack) if e['kind'] == 'class'), None)
        ns = next((e for e in reversed(stack) if e['kind'] == 'namespace'), None)
        at_declaration_scope = ((cls is not None and cls['depth'] == depth)
                                or (cls is None and ns is not None and ns['depth'] == depth))
        if at_declaration_scope and stripped and not stripped.startswith(skip_prefix):
            if signature_info(raw) is not None or field_name(raw) is not None:
                result.add(index)

        previous_depth = depth
        depth += raw.count('{') - raw.count('}')
        if pending_scope is not None and depth > previous_depth:
            stack.append({'kind': pending_scope, 'depth': previous_depth + 1,
                          'access': 'private'})
            pending_scope = None
        while stack and depth < stack[-1]['depth']:
            stack.pop()
    return result


def cmd_audit(root: str):
    total_decl = 0
    total_documented = 0
    total_summary = 0
    total_param = 0
    total_returns = 0
    rows = []
    for path in headers(root):
        text = open(path, encoding='utf-8', errors='replace').read()
        lines = text.splitlines()
        declarations = declaration_indices(lines)
        documented = 0
        for index in declarations:
            back = index - 1
            if back >= 0 and is_doc_line(lines[back]):
                documented += 1
        summary = text.count('<summary>')
        params = text.count('<param name=')
        returns = text.count('<returns>')
        total_decl += len(declarations)
        total_documented += documented
        total_summary += summary
        total_param += params
        total_returns += returns
        rows.append((len(declarations), documented, summary, params, returns,
                     os.path.relpath(path, root)))
    rows.sort(key=lambda r: (r[1] / r[0] if r[0] else 1.0, -r[0]))
    print('%6s %8s %8s %8s %8s  %s' % ('decl', 'doc', '<summary>', '<param>', '<returns>', 'file'))
    for decl, documented, summary, params, returns, name in rows[:20]:
        print('%6d %8d %8d %8d %8d  %s' % (decl, documented, summary, params, returns, name))
    print('-' * 92)
    print('files=%d declarations=%d documented=%d (%.1f%%) summary=%d param=%d returns=%d'
          % (len(rows), total_decl, total_documented,
             100.0 * total_documented / max(1, total_decl),
             total_summary, total_param, total_returns))
    return 0


def cmd_wrap(root: str):
    changed_files = 0
    wrapped_blocks = 0
    for path in headers(root):
        original = open(path, encoding='utf-8', errors='replace').read()
        lines = original.splitlines(keepends=True)
        plain = [line.rstrip('\n') for line in lines]
        rebuild = []
        cursor = 0
        macros = macro_lines(plain)
        for start, finish, indent in doc_blocks(plain):
            rebuild.extend(lines[cursor:start])
            if any(position in macros for position in range(start, finish)):
                rebuild.extend(lines[start:finish])
                cursor = finish
                continue
            texts = []
            for line in plain[start:finish]:
                content = line.lstrip()[3:]
                if content.startswith(' '):
                    content = content[1:]
                texts.append(content.rstrip())
            escaped = [escape_prose(t) for t in texts]
            if has_xml(texts) or all(not t.strip() for t in texts):
                for text in escaped:
                    rebuild.append(('%s/// %s\n' % (indent, text)) if text.strip()
                                   else ('%s///\n' % indent))
            else:
                if len(escaped) == 1:
                    rebuild.append('%s/// <summary>%s</summary>\n' % (indent, escaped[0].strip()))
                else:
                    rebuild.append('%s/// <summary>\n' % indent)
                    for text in escaped:
                        rebuild.append(('%s/// %s\n' % (indent, text)) if text.strip()
                                       else ('%s///\n' % indent))
                    rebuild.append('%s/// </summary>\n' % indent)
                wrapped_blocks += 1
            cursor = finish
        rebuild.extend(lines[cursor:])
        updated = ''.join(rebuild)
        if updated != original:
            open(path, 'w', encoding='utf-8', newline='\n').write(updated)
            changed_files += 1
    print('wrap: files=%d blocks=%d' % (changed_files, wrapped_blocks))
    return 0


def cmd_stub(root: str):
    """为类 public 成员与命名空间级自由函数/字段补最小 XML 文档。

    作用域用「花括号深度 + namespace/class 栈」判定；函数体内的语句深度更深，
    不会被误判。支持单行签名、返回类型在上一行的多行签名、以及字段声明。
    """
    changed_files = 0
    added = 0
    for path in headers(root):
        original = open(path, encoding='utf-8', errors='replace').read()
        lines = original.splitlines(keepends=True)
        plain = [line.rstrip('\n') for line in lines]
        stack = []
        depth = 0
        pending_scope = None
        pending_name = ''
        inserts = []
        macros = macro_lines(plain)

        def has_doc_before(position):
            back = position - 1
            found = False
            while back >= 0 and is_doc_line(plain[back]):
                found = True
                back -= 1
            return found

        for index, raw in enumerate(plain):
            stripped = raw.strip()
            if re.match(r'^namespace\b[^{;]*$', stripped):
                pending_scope = 'namespace'
                pending_name = ''
            elif re.match(r'^(template\s*<[^>]*>\s*)?(class|struct)\s+\w', stripped) \
                    and not stripped.endswith(';'):
                pending_scope = 'class'
                match = re.search(r'\b(?:class|struct)\s+(\w+)', stripped)
                pending_name = match.group(1) if match else ''
            elif stripped in ('public:', 'private:', 'protected:'):
                for entry in reversed(stack):
                    if entry['kind'] == 'class':
                        entry['access'] = stripped[:-1]
                        break

            cls = next((e for e in reversed(stack) if e['kind'] == 'class'), None)
            ns = next((e for e in reversed(stack) if e['kind'] == 'namespace'), None)
            eligible = False
            scope = ''
            if cls is not None and cls['depth'] == depth:
                eligible = True          # 私有/保护成员同样补文档（便于维护）
                scope = 'member'
            elif cls is None and ns is not None and ns['depth'] == depth:
                eligible = True
                scope = 'function'

            skip_prefix = ('//', '///', 'public:', 'private:', 'protected:', 'using ',
                           'typedef ', 'friend ', '};', '}', 'template', '#', 'return ',
                           'static_assert', 'enum ', 'struct ', 'class ')
            if eligible and stripped and not stripped.startswith(skip_prefix) \
                    and index not in macros and (index - 1) not in macros \
                    and not has_doc_before(index):
                indent = raw[:len(raw) - len(raw.lstrip())]
                target = index - 1
                block = None

                info = signature_info(raw)
                if info is None and ' ' not in stripped.split('(', 1)[0].strip():
                    # 多行签名：返回类型在上一行
                    previous = plain[index - 1].strip() if index >= 1 else ''
                    if previous and '(' not in previous and not previous.endswith((';', '{', '}', ':',
                                                                                 '//')):
                        info = signature_info(previous + ' ' + stripped)
                        target = index - 2
                        if has_doc_before(target + 1):
                            block = None
                if info is not None:
                    name, params, returns = info
                    block = ['%s/// <summary>%s <c>%s</c>。</summary>'
                             % (indent, '成员' if scope == 'member' else '函数', name)]
                    for param in params:
                        block.append('%s/// <param name="%s">参数 <c>%s</c>。</param>'
                                     % (indent, param, param))
                    if returns == 'value':
                        block.append('%s/// <returns>函数结果。</returns>' % indent)
                else:
                    name = field_name(raw)
                    if name is not None:
                        block = ['%s/// <summary>字段 <c>%s</c>。</summary>' % (indent, name)]

                if block:
                    inserts.append((target, block))
                    added += len(block)

            previous_depth = depth
            depth += raw.count('{') - raw.count('}')
            if pending_scope is not None and depth > previous_depth:
                stack.append({'kind': pending_scope, 'depth': previous_depth + 1,
                              'access': 'public' if pending_scope == 'namespace' else 'private',
                              'name': pending_name})
                pending_scope = None
                pending_name = ''
            while stack and depth < stack[-1]['depth']:
                stack.pop()

        if not inserts:
            continue
        for position, block in reversed(inserts):
            lines[position + 1:position + 1] = [line + '\n' for line in block]
        open(path, 'w', encoding='utf-8', newline='\n').write(''.join(lines))
        changed_files += 1
    print('stub: files=%d tags=%d' % (changed_files, added))
    return 0


def cmd_enrich(root: str):
    changed_files = 0
    added = 0
    for path in headers(root):
        original = open(path, encoding='utf-8', errors='replace').read()
        lines = original.splitlines(keepends=True)
        plain = [line.rstrip('\n') for line in lines]
        macros = macro_lines(plain)
        inserts = []      # (insert_after_line_index, [new lines])
        for index, line in enumerate(plain):
            if index in macros or (index - 1) in macros:
                continue
            info = signature_info(line)
            if info is None:
                continue
            name, params, returns = info
            # 找到紧邻的 /// 块
            back = index - 1
            while back >= 0 and is_doc_line(plain[back]):
                back -= 1
            start = back + 1
            if start >= index:
                continue                      # 没有文档块，跳过
            block = plain[start:index]
            block_text = '\n'.join(block)
            if '<summary>' not in block_text:
                continue
            indent = plain[start][:len(plain[start]) - len(plain[start].lstrip())]
            additions = []
            for param in params:
                if re.search(r'<param\s+name="%s"' % re.escape(param), block_text):
                    continue
                additions.append('%s/// <param name="%s">参数 <c>%s</c>。</param>'
                                  % (indent, param, param))
            if returns == 'value' and '<returns>' not in block_text:
                additions.append('%s/// <returns>函数结果。</returns>' % indent)
            if additions:
                inserts.append((index - 1, additions))
                added += len(additions)
        if not inserts:
            continue
        for position, additions in reversed(inserts):
            lines[position + 1:position + 1] = [line + '\n' for line in additions]
        open(path, 'w', encoding='utf-8', newline='\n').write(''.join(lines))
        changed_files += 1
    print('enrich: files=%d tags=%d' % (changed_files, added))
    return 0


def cmd_check(root: str):
    import xml.etree.ElementTree as ElementTree
    total = 0
    invalid = []
    for path in headers(root):
        lines = open(path, encoding='utf-8', errors='replace').read().splitlines()
        index = 0
        while index < len(lines):
            if not is_doc_line(lines[index]):
                index += 1
                continue
            start = index
            content = []
            while index < len(lines) and is_doc_line(lines[index]):
                text = lines[index].lstrip()[3:]
                if text.startswith(' '):
                    text = text[1:]
                content.append(text)
                index += 1
            total += 1
            joined = '\n'.join(content).strip()
            if not joined:
                continue
            try:
                ElementTree.fromstring('<root>' + joined + '</root>')
            except ElementTree.ParseError as error:
                invalid.append((path, start + 1, str(error)))
    print('xml check: blocks=%d invalid=%d' % (total, len(invalid)))
    for path, line, error in invalid[:20]:
        print('  %s:%d  %s' % (path, line, error))
    return 1 if invalid else 0


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    here = os.path.dirname(os.path.abspath(__file__))
    root = os.path.join(os.path.dirname(here), 'ASL')   # 只处理库本体
    command = argv[1]
    if command == 'audit':
        return cmd_audit(root)
    if command == 'wrap':
        return cmd_wrap(root)
    if command == 'enrich':
        return cmd_enrich(root)
    if command == 'stub':
        return cmd_stub(root)
    if command == 'check':
        return cmd_check(root)
    print('unknown command: %s' % command)
    return 2


if __name__ == '__main__':
    sys.exit(main(sys.argv))
