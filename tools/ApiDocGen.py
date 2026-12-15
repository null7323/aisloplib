#!/usr/bin/env python3
"""ASL API 文档生成器。

扫描 ASL/**/*.h，把紧邻声明的 XML 注释（/// <summary> / <param> / <returns>）
提取为 Markdown，输出：

    Docs/ApiReference.md      总索引（模块、头文件、符号统计、覆盖率）
    Docs/api/<Module>.md      每个顶层模块一页（类型 / 方法 / 函数 / 字段）
    Docs/api/index.json       机器可读统计（供站点/工具使用）

用法：
    python tools/ApiDocGen.py            # 生成文档
    python tools/ApiDocGen.py --check    # 只检查覆盖率，有未文档化公共符号则退出码 1

解析约定（与仓库现有注释风格一致）：
    * 只统计 public 区域：class 默认 private，struct 默认 public；namespace 视为 public；
    * 声明以 `;` 或 `{` 结束；带 `{` 的函数视为内联定义，其函数体不参与解析；
    * 字段（无括号）也纳入文档；`using/typedef` 记为别名；
    * 文档块 = 紧邻声明、无空行分隔的连续 `///` 行。
"""
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'ASL')
# Extension/ 下的经典算法与工具同样属于 ASL 公共 API（由 ASL.h 聚合），
# 文档生成必须一并扫描，否则覆盖率闸口会漏掉这部分符号。
SRC_ROOTS = (SRC, os.path.join(ROOT, 'Extension'))
OUT = os.path.join(ROOT, 'Docs', 'api')
INDEX = os.path.join(ROOT, 'Docs', 'ApiReference.md')
TRACE_FILE = ''     # --trace=子串：打印该文件的解析轨迹

TYPE_RE = re.compile(
    r'^(?:template\s*<.*>\s*)?(class|struct|enum\s+class|enum|union)\s+'
    r'([A-Za-z_]\w*)')
NAMESPACE_RE = re.compile(r'^(?:inline\s+)?namespace\s+([A-Za-z_][\w:]*)')
ALIAS_RE = re.compile(r'^(using|typedef)\s')
ACCESS_RE = re.compile(r'^(public|private|protected)\s*:\s*$')
CONTROL_PREFIXES = (
    'if ', 'if(', 'for ', 'for(', 'while ', 'while(', 'switch ', 'switch(',
    'return ', 'return;', 'else', 'do ', 'do{', 'case ', 'default:', 'break',
    'continue', 'goto ', 'catch', 'throw ', 'delete ', 'new ', 'static_assert',
    'sizeof', 'co_return', 'co_await', 'co_yield',
)
DOC_TAG_RE = re.compile(r'<(summary|remarks|param|returns|typeparam|exception)\b',
                        re.IGNORECASE)


def load_lines(path):
    with open(path, encoding='utf-8', errors='replace') as handle:
        return handle.read().splitlines()


def strip_inline_comment(text):
    """去掉行内 // 注释（不在字符串内的第一个 //）。"""
    in_string = False
    quote = ''
    i = 0
    while i < len(text) - 1:
        ch = text[i]
        if in_string:
            if ch == '\\':
                i += 2
                continue
            if ch == quote:
                in_string = False
        elif ch in '"\'':
            in_string = True
            quote = ch
        elif ch == '/' and text[i + 1] == '/':
            return text[:i].rstrip()
        i += 1
    return text.rstrip()


def brace_delta(text):
    """统计括号增量，忽略字符串与字符字面量。"""
    delta = 0
    in_string = False
    quote = ''
    i = 0
    while i < len(text):
        ch = text[i]
        if in_string:
            if ch == '\\':
                i += 2
                continue
            if ch == quote:
                in_string = False
        elif ch in '"\'':
            in_string = True
            quote = ch
        elif ch == '{':
            delta += 1
        elif ch == '}':
            delta -= 1
        i += 1
    return delta


def paren_delta(text):
    """统计圆括号增量，忽略字符串与字符字面量。"""
    delta = 0
    in_string = False
    quote = ''
    i = 0
    while i < len(text):
        ch = text[i]
        if in_string:
            if ch == '\\':
                i += 2
                continue
            if ch == quote:
                in_string = False
        elif ch in '"\'':
            in_string = True
            quote = ch
        elif ch == '(':
            delta += 1
        elif ch == ')':
            delta -= 1
        i += 1
    return delta


def angle_delta(text):
    """统计模板尖括号增量，忽略字符串与字符字面量。"""
    delta = 0
    in_string = False
    quote = ''
    i = 0
    while i < len(text):
        ch = text[i]
        if in_string:
            if ch == '\\':
                i += 2
                continue
            if ch == quote:
                in_string = False
        elif ch in '"\'':
            in_string = True
            quote = ch
        elif ch == '<':
            delta += 1
        elif ch == '>':
            delta -= 1
        i += 1
    return delta


def clean_text(text):
    """XML 注释片段 → 单行 Markdown。"""
    text = re.sub(r'<c>(.*?)</c>', lambda m: '`%s`' % m.group(1).strip(),
                  text, flags=re.S)
    text = re.sub(r'<see\s+cref="([^"]+)"\s*/>', lambda m: '`%s`' % m.group(1),
                  text)
    text = re.sub(r'<seealso[^>]*>.*?</seealso>', '', text, flags=re.S)
    text = re.sub(r'<(b|strong)>(.*?)</\1>', r'**\2**', text, flags=re.S)
    text = re.sub(r'<[^>]+>', ' ', text)
    text = text.replace('&lt;', '<').replace('&gt;', '>').replace('&amp;', '&')
    return re.sub(r'\s+', ' ', text).strip()


def parse_doc(doc_lines):
    """解析 /// 注释块，返回 {summary, remarks, params, returns, typeparams}。"""
    raw = '\n'.join(doc_lines)
    result = {'summary': '', 'remarks': '', 'params': {}, 'returns': '',
              'typeparams': {}, 'exceptions': []}

    def grab(tag, text):
        match = re.search(r'<%s>(.*?)</%s>' % (tag, tag), text, flags=re.S)
        return clean_text(match.group(1)) if match else ''

    result['summary'] = grab('summary', raw)
    result['remarks'] = grab('remarks', raw)
    result['returns'] = grab('returns', raw)
    for match in re.finditer(r'<param\s+name="([^"]+)"\s*>(.*?)</param>',
                             raw, flags=re.S):
        result['params'][match.group(1)] = clean_text(match.group(2))
    for match in re.finditer(r'<typeparam\s+name="([^"]+)"\s*>(.*?)</typeparam>',
                             raw, flags=re.S):
        result['typeparams'][match.group(1)] = clean_text(match.group(2))
    for match in re.finditer(r'<exception\s+cref="([^"]+)"\s*>(.*?)</exception>',
                             raw, flags=re.S):
        result['exceptions'].append((match.group(1), clean_text(match.group(2))))
    return result


def has_doc(doc):
    return bool(doc['summary'] or doc['remarks'] or doc['params'] or doc['returns'])


def function_name(text):
    """取第一个 '(' 前的标识符（支持析构与 operator）。"""
    idx = text.find('(')
    if idx < 0:
        return ''
    end = idx
    while end > 0 and text[end - 1] in ' \t':
        end -= 1
    start = end
    while start > 0 and (text[start - 1].isalnum() or text[start - 1] == '_'):
        start -= 1
    name = text[start:end]
    if start > 0 and text[start - 1] == '~':
        name = '~' + name
    if not name and 'operator' in text[:idx]:
        return 'operator'
    return name


def field_name(text):
    """取字段名：去掉默认值、分号与数组维度后最后一个标识符。"""
    header = text.split('=')[0].rstrip(';').strip()
    match = re.search(r'([A-Za-z_]\w*)\s*(?:\[[^\]]*\])?\s*$', header)
    return match.group(1) if match else ''


def function_body_brace(text):
    """找函数体起始 '{'：括号深度为 0，且跳过 requires 表达式块。"""
    depth = 0
    i = 0
    length = len(text)
    while i < length:
        ch = text[i]
        if ch == '(':
            depth += 1
        elif ch == ')':
            if depth > 0:
                depth -= 1
        elif ch == '{' and depth == 0:
            prefix = text[:i].rstrip()
            if prefix.endswith('requires') or re.search(
                    r'requires\s*\([^()]*\)\s*$', prefix):
                # requires 表达式：跳到匹配的 '}'
                block = 1
                i += 1
                while i < length and block > 0:
                    if text[i] == '{':
                        block += 1
                    elif text[i] == '}':
                        block -= 1
                    i += 1
                continue
            if brace_delta(text[i:]) == 0:
                # 表达式内的平衡花括号（lambda 体、花括号初始化等），
                # 只有当它后面紧跟 ')'/','/']' 时才说明属于初始值而非函数体。
                block = 1
                j = i + 1
                while j < length and block > 0:
                    if text[j] == '{':
                        block += 1
                    elif text[j] == '}':
                        block -= 1
                    j += 1
                tail = text[j:].lstrip()
                if tail.startswith((')', ',', ']')):
                    i = j
                    continue
            return i
        i += 1
    return -1


def has_top_level_semicolon(text):
    """判断声明是否在顶层以 ';' 结束（忽略 lambda/初始化列表内部的 ';'）。"""
    depth = 0
    in_string = False
    quote = ''
    i = 0
    while i < len(text):
        ch = text[i]
        if in_string:
            if ch == '\\':
                i += 2
                continue
            if ch == quote:
                in_string = False
        elif ch in '"\'':
            in_string = True
            quote = ch
        elif ch in '([{':
            depth += 1
        elif ch in ')]}':
            if depth > 0:
                depth -= 1
        elif ch == ';' and depth == 0:
            return True
        i += 1
    return False


def normalize_signature(text, limit=300):
    """声明文本 → 单行签名（去掉函数体与结尾分号）。"""
    text = re.sub(r'\s+', ' ', text).strip()
    body = function_body_brace(text)
    if body >= 0 and '(' in text[:body]:
        text = text[:body]
    text = text.rstrip()
    while text.endswith(';'):
        text = text[:-1].rstrip()
    text = re.sub(r'\s*=\s*(0|default|delete)$', '', text)
    if len(text) > limit:
        text = text[:limit - 3] + '...'
    return text


def parse_header(path, module):
    """解析单个头文件，返回公开符号记录列表。"""
    lines = load_lines(path)
    records = []
    scopes = []          # {'kind','name','access'}
    doc = []             # 当前挂起的 /// 文本
    pending = ''
    pending_doc = []
    pending_kind = ''    # 'type' | 'namespace' | 'member' | 'alias'
    pending_template = False
    template_angle = 0    # 多行 template<...> 的尖括号余额
    pending_start_line = 0
    pending_type = ''    # class/struct/enum/union
    pending_name = ''
    i = 0
    in_block_comment = False
    in_macro = False
    last_line = 0
    requires_depth = 0        # 正在跳过 requires 表达式块的花括号余额
    requires_paren = 0        # requires 约束的多行圆括号余额
    requires_pending = False  # 上一行是 requires 约束，等下一行判断是否进入表达式块

    def current_scope_name():
        parts = [s['name'] for s in scopes if s['kind'] == 'class']
        return '::'.join(parts)

    def trace(line_no, message):
        if TRACE_FILE and TRACE_FILE in path:
            print('%s:%d %s | %s' % (os.path.basename(path), line_no, message,
                                     '>'.join(s['kind'][0] + ':' + s['name']
                                              for s in scopes)))

    def public_now():
        if not scopes:
            return True
        # 任一外层 class 处于 private/protected，内层 struct 也不属于公开 API。
        for scope in reversed(scopes):
            if scope['kind'] == 'class' and scope['access'] != 'public':
                return False
        return True

    def finish_member():
        """结算当前成员声明：函数 / 字段。"""
        nonlocal pending, pending_doc
        # 显式链接的系统入口（OpenGL 1.1 / WGL）是第三方 API 转发声明，
        # 不属于本库自有文档范围，避免生成几十条无意义的重复条目。
        if 'ASL_GL46_CALL' in pending:
            pending = ''
            pending_doc = []
            return
        is_function = '(' in pending
        signature = normalize_signature(pending)
        name = function_name(pending) if is_function else field_name(pending)
        if public_now() and name:
            emit('method' if is_function else 'field', name, signature,
                 parse_doc(pending_doc))
        pending = ''
        pending_doc = []

    def apply_braces(text):
        """按花括号维护作用域栈（无待结算声明时使用）。"""
        delta = brace_delta(text)
        if delta < 0:
            for _ in range(-delta):
                if scopes:
                    trace(last_line, 'pop ' + scopes[-1]['kind'] + ':' +
                          scopes[-1]['name'] + '  <<' + text[:30])
                    scopes.pop()
        elif delta > 0:
            for _ in range(delta):
                scopes.append({'kind': 'other', 'name': '', 'access': 'public'})

    def emit(kind, name, signature, doc_text, extra_scope=''):
        # 只统计公开 API：private/protected 的内部节点与别名不应进入文档闸口。
        if not public_now():
            return
        scope = current_scope_name()
        if extra_scope:
            scope = (scope + '::' + extra_scope).strip(':')
        trace(last_line, 'emit %s %s' % (kind, name))
        records.append({
            'header': os.path.relpath(path, ROOT).replace('\\', '/'),
            'module': module,
            'kind': kind,
            'scope': scope,
            'name': name,
            'signature': signature,
            'doc': doc_text,
            'documented': has_doc(doc_text),
            'line': pending_start_line if pending_start_line else last_line,
        })

    while i < len(lines):
        line = lines[i]
        stripped = line.strip()
        i += 1
        last_line = i

        if in_block_comment:
            if '*/' in stripped:
                in_block_comment = False
            continue
        if in_macro:
            # 多行宏的续行不是声明，直接跳过
            if not line.rstrip().endswith('\\'):
                in_macro = False
            continue

        if requires_depth > 0:
            # requires 表达式块内部（candidate.Read(...) 等）不是声明
            requires_depth += brace_delta(stripped)
            continue
        if requires_paren > 0:
            # 多行约束的参数列表尚未闭合
            requires_paren += paren_delta(stripped)
            if requires_paren <= 0:
                requires_paren = 0
                requires_pending = True
            continue
        if requires_pending:
            requires_pending = False
            if stripped.startswith('{'):
                requires_depth = brace_delta(stripped)
                continue
        if not pending and stripped.startswith('requires'):
            # 约束可能与 template 分处多行；带函数体的 requires 表达式整体跳过
            requires_paren = paren_delta(stripped)
            delta = brace_delta(stripped)
            if requires_paren > 0:
                continue
            if delta > 0 or '{' in stripped:
                requires_depth = delta if delta > 0 else 1
            else:
                requires_pending = True
            continue

        if stripped.startswith('///'):
            if not pending:
                doc.append(stripped[3:].strip())
            elif not pending_doc:
                # 文档块位于声明中段（如返回值类型/属性之后），仍归属该声明
                pending_doc.append(stripped[3:].strip())
            continue
        if stripped.startswith('/*'):
            if '*/' not in stripped:
                in_block_comment = True
            continue
        if template_angle > 0:
            # 多行模板参数：整体跳过，避免把 typename / 默认实参当成声明
            template_angle += angle_delta(stripped)
            continue
        if stripped.startswith('//'):
            continue
        if stripped == '':
            if not pending:
                doc = []
            continue
        if stripped.startswith('#'):
            if not pending:
                doc = []
            in_macro = line.rstrip().endswith('\\')
            continue

        # 函数体内部：只维护花括号平衡，不解析声明
        if any(scope['kind'] == 'function' for scope in scopes):
            delta = brace_delta(stripped)
            if delta > 0:
                for _ in range(delta):
                    scopes.append({'kind': 'other', 'name': '',
                                   'access': 'public'})
            elif delta < 0:
                for _ in range(-delta):
                    if scopes:
                        trace(last_line, 'pop ' + scopes[-1]['kind'] + ':' +
                              scopes[-1]['name'])
                        scopes.pop()
            doc = []
            continue

        # 枚举体：枚举值也作为文档条目
        if scopes and scopes[-1]['kind'] == 'enum':
            if stripped.startswith('}'):
                scopes.pop()
                doc = []
                continue
            value_match = re.match(r'^([A-Za-z_]\w*)', stripped)
            if value_match:
                pending_start_line = last_line
                emit('enumvalue', value_match.group(1), stripped.rstrip(','),
                     parse_doc(doc))
                if '}' in stripped:
                    scopes.pop()
                doc = []
                continue
            doc = []
            continue

        # 行首属性（[[nodiscard]] 等）：剥掉后继续解析同一行的声明
        if stripped.startswith('[['):
            while stripped.startswith('[['):
                close = stripped.find(']]')
                if close < 0:
                    stripped = ''
                    break
                stripped = stripped[close + 2:].strip()
            if not stripped:
                continue

        # 导入/导出修饰（__declspec(dllimport) 等）：不是函数名
        while stripped.startswith('__declspec('):
            close = stripped.find(')')
            if close < 0:
                stripped = ''
                break
            stripped = stripped[close + 1:].strip()
        if not stripped:
            continue

        if stripped.startswith('using namespace'):
            doc = []
            continue

        # public/private/protected 标签
        access_match = ACCESS_RE.match(stripped)
        if access_match and not pending:
            if scopes and scopes[-1]['kind'] == 'class':
                scopes[-1]['access'] = access_match.group(1)
            doc = []
            continue

        if not pending:
            if pending_template and stripped.startswith('requires'):
                # 模板约束（可能与 template 分处多行）不是声明本身，直接跳过
                continue

            if stripped.startswith('extern "C"'):
                # C 链接块只是作用域包装，不是声明
                apply_braces(stripped)
                doc = []
                continue

            ns_match = NAMESPACE_RE.match(stripped)
            if ns_match:
                pending = stripped
                pending_doc = doc
                pending_kind = 'namespace'
                pending_start_line = last_line
                pending_name = ns_match.group(1)
                doc = []
                if '{' in stripped:
                    scopes.append({'kind': 'namespace', 'name': pending_name,
                                   'access': 'public'})
                    pending = ''
                continue

            if stripped.startswith('template'):
                # 模板前缀可能与其后的文档注释、声明分处多行
                pending_template = True
                template_angle = angle_delta(stripped)
                if template_angle < 0:
                    template_angle = 0
                continue

            type_match = TYPE_RE.match(stripped)
            if type_match:
                pending = stripped
                pending_doc = doc
                pending_kind = 'type'
                pending_start_line = last_line
                pending_type = type_match.group(1)
                pending_name = type_match.group(2)
                doc = []
                if '{' in stripped:
                    kind = 'enum' if 'enum' in pending_type else 'class'
                    emit('type', pending_name,
                         normalize_signature(stripped), parse_doc(pending_doc))
                    trace(last_line, 'push ' + kind + ' ' + pending_name)
                    scopes.append({'kind': kind, 'name': pending_name,
                                   'access': 'public' if 'struct' in pending_type or kind == 'enum' else 'private'})
                    pending = ''
                    pending_doc = []
                continue

            if ALIAS_RE.match(stripped):
                pending = stripped
                pending_doc = doc
                pending_kind = 'alias'
                pending_start_line = last_line
                doc = []
                if stripped.endswith(';'):
                    emit('alias', stripped.split()[1].rstrip('=;'),
                         normalize_signature(stripped), parse_doc(pending_doc))
                    pending = ''
                    pending_doc = []
                continue

            lowered = stripped.lower()
            if lowered.startswith(CONTROL_PREFIXES):
                doc = []
                continue
            # 可能是成员 / 自由函数 / 字段 / 变量声明
            if re.match(r'^[A-Za-z_~]', stripped) or stripped.startswith('::'):
                pending = stripped
                pending_doc = doc
                pending_kind = 'member'
                pending_start_line = last_line
                doc = []
                # 单行声明（以 ';' 收尾或单行内联函数体）当行结算，
                # 避免吞掉下一行的 '};' 或相邻成员的文档
                single_body = function_body_brace(stripped)
                if has_top_level_semicolon(stripped) or (single_body >= 0 and
                                                        brace_delta(stripped[single_body:]) == 0):
                    finish_member()
                continue
            doc = []
            apply_braces(stripped)
            continue

        # 累积声明
        pending += ' ' + stripped
        pending = pending.strip()
        if pending_kind == 'namespace':
            if '{' in pending:
                scopes.append({'kind': 'namespace', 'name': pending_name,
                               'access': 'public'})
                pending = ''
                pending_doc = []
            elif ';' in pending:
                pending = ''
                pending_doc = []
            continue
        if pending_kind == 'type':
            if '{' in pending:
                kind = 'enum' if 'enum' in pending_type else 'class'
                emit('type', pending_name, normalize_signature(pending),
                     parse_doc(pending_doc))
                trace(last_line, 'push ' + kind + ' ' + pending_name)
                scopes.append({'kind': kind, 'name': pending_name,
                               'access': 'public' if 'struct' in pending_type or kind == 'enum' else 'private'})
                pending = ''
                pending_doc = []
            elif ';' in pending:
                pending = ''
                pending_doc = []
            continue
        if pending_kind == 'alias':
            if ';' in pending:
                name = re.split(r'\s+', pending)[1].split('=')[0].rstrip(';')
                emit('alias', name, normalize_signature(pending),
                     parse_doc(pending_doc))
                pending = ''
                pending_doc = []
            continue

        # member：先判断函数体（括号深度 0 的 '{'，跳过 requires 表达式）
        body_index = function_body_brace(pending)
        if body_index >= 0 and '(' in pending:
            signature = normalize_signature(pending)
            name = function_name(pending)
            if public_now() and name:
                emit('method', name, signature, parse_doc(pending_doc))
            delta = brace_delta(pending[body_index:])
            if delta > 0:
                trace(last_line, 'push function ' + name)
                scopes.append({'kind': 'function', 'name': name,
                               'access': 'public'})
                for _ in range(delta - 1):
                    scopes.append({'kind': 'other', 'name': '', 'access': 'public'})
            pending = ''
            pending_doc = []
            continue

        # 单行声明/'{...}' 内联函数体的成员：当行结算，避免吞掉后续文档与声明
        body_index = function_body_brace(pending)
        if has_top_level_semicolon(pending) or (body_index >= 0 and
                                                brace_delta(pending[body_index:]) == 0):
            finish_member()
            continue

        # 非 pending 的普通代码行：维护命名空间/类型作用域的花括号
        apply_braces(stripped)

    return records


def module_of(rel_path):
    parts = rel_path.split(os.sep)
    return parts[1] if len(parts) > 1 else 'Root'


def collect():
    by_module = {}
    header_count = 0
    for root in SRC_ROOTS:
        for dirpath, _, filenames in os.walk(root):
            for filename in sorted(filenames):
                if not filename.endswith('.h'):
                    continue
                full = os.path.join(dirpath, filename)
                rel = os.path.relpath(full, ROOT)
                module = module_of(rel)
                try:
                    records = parse_header(full, module)
                except Exception as error:      # 单个文件解析失败不阻断整体
                    print('解析失败：%s (%s)' % (rel, error), file=sys.stderr)
                    continue
                header_count += 1
                by_module.setdefault(module, {'headers': [], 'records': []})
                by_module[module]['headers'].append(rel.replace('\\', '/'))
                by_module[module]['records'].extend(records)
    return by_module, header_count


def split_parameters(signature):
    """从签名里提取参数列表（顶层逗号切分）。"""
    start = signature.find('(')
    if start < 0:
        return [], ''
    depth = 0
    end = -1
    for index in range(start, len(signature)):
        ch = signature[index]
        if ch == '(':
            depth += 1
        elif ch == ')':
            depth -= 1
            if depth == 0:
                end = index
                break
    if end < 0:
        return [], ''
    inner = signature[start + 1:end].strip()
    params = []
    depth = 0
    current = ''
    for ch in inner:
        if ch in '(<[':
            depth += 1
        elif ch in ')>]':
            depth -= 1
        if ch == ',' and depth == 0:
            params.append(current.strip())
            current = ''
        else:
            current += ch
    if current.strip():
        params.append(current.strip())
    names = []
    for param in params:
        defaultless = param.split('=')[0].strip()
        match = re.search(r'([A-Za-z_]\w*)\s*(?:\[[^\]]*\])?$', defaultless)
        names.append(match.group(1) if match else defaultless)
    before = signature[:start].strip()
    return names, before


def synthesize(record):
    """为缺少 XML 注释的符号生成结构化说明。"""
    kind = record['kind']
    name = record['name']
    signature = record['signature']
    lines = ['（源码尚未提供 XML 注释，以下由签名推导）', '']
    if kind == 'method':
        names, prefix = split_parameters(signature)
        returns = prefix
        if returns and returns.split()[0] in ('explicit', 'inline', 'static',
                                              'virtual', 'constexpr'):
            parts = returns.split()
            returns = ' '.join(part for part in parts
                               if part not in ('explicit', 'inline', 'static',
                                               'virtual', 'constexpr',
                                               '[[nodiscard]]'))
        lines.append('- 返回类型：`%s`' % (returns or 'void / 构造函数'))
        if names:
            lines.append('- 参数：%s' % '、'.join('`%s`' % item for item in names))
        else:
            lines.append('- 参数：无')
        if record['scope'] == name:
            lines.append('- 语义：构造函数（初始化 `%s`）。' % record['scope'])
    elif kind == 'field':
        lines.append('- 字段类型：`%s`' % signature.rsplit(' ', 1)[0])
    elif kind == 'type':
        kind_text = '枚举' if 'enum' in signature else (
            '结构体' if 'struct' in signature else '类')
        lines.append('- 类型种类：%s' % kind_text)
    elif kind == 'alias':
        lines.append('- 别名定义：`%s`' % signature)
    elif kind == 'enumvalue':
        lines.append('- 枚举值定义：`%s`' % signature)
    return lines


def render_record(record):
    doc = record['doc']
    lines = []
    label = {'type': '类型', 'method': '方法', 'field': '字段',
             'alias': '别名', 'enumvalue': '枚举值'}.get(record['kind'],
                                                        record['kind'])
    name = record['name']
    scope = record['scope']
    title = ('%s::%s' % (scope, name)) if scope else name
    lines.append('#### `%s`（%s）' % (title, label))
    lines.append('')
    lines.append('```cpp')
    lines.append(record['signature'])
    lines.append('```')
    lines.append('')
    if doc['summary']:
        lines.append(doc['summary'])
        lines.append('')
    for pname, text in doc['params'].items():
        lines.append('- 参数 `%s`：%s' % (pname, text))
    for tname, text in doc['typeparams'].items():
        lines.append('- 类型参数 `%s`：%s' % (tname, text))
    if doc['returns']:
        lines.append('- 返回：%s' % doc['returns'])
    if doc['remarks']:
        lines.append('- 说明：%s' % doc['remarks'])
    for cref, text in doc['exceptions']:
        lines.append('- 异常 `%s`：%s' % (cref, text))
    if not doc['summary'] and (doc['params'] or doc['returns']):
        lines.append('')
    if not record['documented']:
        lines.extend(synthesize(record))
        lines.append('')
    return '\n'.join(lines)


def write_module(module, data, write=True):
    os.makedirs(OUT, exist_ok=True)
    path = os.path.join(OUT, '%s.md' % module)
    records = data['records']
    documented = sum(1 for r in records if r['documented'])
    types = sum(1 for r in records if r['kind'] in ('type', 'alias'))
    methods = sum(1 for r in records if r['kind'] == 'method')
    fields = sum(1 for r in records if r['kind'] == 'field')
    enumerators = sum(1 for r in records if r['kind'] == 'enumvalue')
    lines = [
        '# ASL API 参考 · %s' % module,
        '',
        '> 本页由 `tools/ApiDocGen.py` 从源码 XML 注释自动生成，请勿手工编辑。',
        '',
        '| 指标 | 数量 |',
        '|---|---:|',
        '| 头文件 | %d |' % len(data['headers']),
        '| 类型 / 别名 | %d |' % types,
        '| 方法 / 函数 | %d |' % methods,
        '| 字段 | %d |' % fields,
        '| 枚举值 | %d |' % enumerators,
        '| 符号总数 | %d |' % len(records),
        '| 已文档化 | %d |' % documented,
        '',
        '## 头文件',
        '',
    ]
    for header in data['headers']:
        lines.append('- `%s`' % header)
    lines.append('')
    current_header = None
    for record in records:
        if record['header'] != current_header:
            current_header = record['header']
            lines.append('## %s' % current_header)
            lines.append('')
        lines.append(render_record(record))
    if write:
        with open(path, 'w', encoding='utf-8', newline='\n') as handle:
            handle.write('\n'.join(lines))
    return {
        'module': module,
        'headers': len(data['headers']),
        'types': types,
        'methods': methods,
        'fields': fields,
        'symbols': len(records),
        'documented': documented,
        'undocumented': len(records) - documented,
    }


def write_index(stats, header_count):
    total_symbols = sum(s['symbols'] for s in stats)
    total_documented = sum(s['documented'] for s in stats)
    total_headers = sum(s['headers'] for s in stats)
    lines = [
        '# ASL API 参考',
        '',
        '> 自动生成：`python tools/ApiDocGen.py`。每个类型、方法、函数与公开字段',
        '> 均从源码 XML 注释提取摘要、参数、返回值与说明。',
        '',
        '| 指标 | 数量 |',
        '|---|---:|',
        '| 模块 | %d |' % len(stats),
        '| 头文件 | %d |' % total_headers,
        '| 符号总数 | %d |' % total_symbols,
        '| 已文档化 | %d |' % total_documented,
        '| 覆盖率 | %.2f%% |' % (100.0 * total_documented / total_symbols
                                if total_symbols else 100.0),
        '',
        '## 模块索引',
        '',
        '| 模块 | 头文件 | 类型 | 方法 | 字段 | 符号 | 覆盖率 |',
        '|---|---:|---:|---:|---:|---:|---:|',
    ]
    for item in stats:
        coverage = (100.0 * item['documented'] / item['symbols']
                    if item['symbols'] else 100.0)
        lines.append('| [%s](api-%s.md) | %d | %d | %d | %d | %d | %.2f%% |' % (
            item['module'], item['module'], item['headers'], item['types'],
            item['methods'], item['fields'], item['symbols'], coverage))
    lines.append('')
    lines.append('## 重新生成')
    lines.append('')
    lines.append('```bash')
    lines.append('python tools/ApiDocGen.py')
    lines.append('python Docs/build_site.py')
    lines.append('```')
    lines.append('')
    with open(INDEX, 'w', encoding='utf-8', newline='\n') as handle:
        handle.write('\n'.join(lines))
    with open(os.path.join(OUT, 'index.json'), 'w', encoding='utf-8') as handle:
        json.dump({'headers': header_count, 'modules': stats}, handle,
                  ensure_ascii=False, indent=2)


def write_undocumented(records):
    """输出未文档化符号清单（供后续分批补注释）。"""
    path = os.path.join(OUT, 'undocumented.md')
    lines = [
        '# 未文档化符号清单',
        '',
        '> 由 `tools/ApiDocGen.py` 生成：以下公共符号尚缺 XML 注释。',
        '> 补充 `/// <summary>` / `<param>` / `<returns>` 后重新生成即可从清单移除。',
        '',
        '| 头文件 | 作用域 | 名称 | 种类 |',
        '|---|---|---|---|',
    ]
    for record in records:
        lines.append('| `%s` | `%s` | `%s` | %s |' % (
            record['header'], record['scope'], record['name'], record['kind']))
    lines.append('')
    with open(path, 'w', encoding='utf-8', newline='\n') as handle:
        handle.write('\n'.join(lines))


def main():
    global TRACE_FILE
    limit = 0
    for argument in sys.argv[1:]:
        if argument.startswith('--trace='):
            TRACE_FILE = argument.split('=', 1)[1]
        elif argument.startswith('--max-undocumented='):
            limit = int(argument.split('=', 1)[1])
    check = '--check' in sys.argv
    by_module, header_count = collect()
    stats = []
    undocumented = []
    for module in sorted(by_module):
        data = by_module[module]
        stats.append(write_module(module, data, not check))
        for record in data['records']:
            if not record['documented']:
                undocumented.append(record)
    if not check:
        write_index(stats, header_count)
        write_undocumented(undocumented)

    total = sum(s['symbols'] for s in stats)
    documented = sum(s['documented'] for s in stats)
    print('头文件 %d，符号 %d，已文档化 %d（%.2f%%）' % (
        sum(s['headers'] for s in stats), total, documented,
        100.0 * documented / total if total else 100.0))
    if undocumented:
        by_kind = {}
        for record in undocumented:
            by_kind[record['kind']] = by_kind.get(record['kind'], 0) + 1
        print('未文档化 %d 条（%s）' % (
            len(undocumented),
            '，'.join('%s=%d' % item for item in sorted(by_kind.items()))))
        if not check:
            print('清单：Docs/api/undocumented.md')
    if check and len(undocumented) > limit:
        print('文档闸口失败：未文档化 %d 条，上限 %d 条' % (
            len(undocumented), limit))
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
