# -*- coding: utf-8 -*-
"""第 151 轮独立 oracle：整数表达式 -> RV32IM 机器码。

与 C++ 实现相互独立：
  * 本文件用一份独立的 Python 递归下降解析器把表达式解析成 AST；
  * 用一份独立的 Python 求值器按 RISC-V 语义算出 32 位真值；
  * 用一份独立的 Python 代码生成器产出机器码，再交给第 147 轮的
    Python 参考解释器执行，确认"跑出来的 a0 == 求值器真值"；
  * C++ 侧只需与这里生成的向量逐条比对机器码并执行。

语法、寄存器约定、错误列号口径与 `ASL/Emulation/RiscV/Rv32ExprCompiler.h`
的文件头一致。

输出：tests/Round151Vectors.h
"""

from __future__ import annotations

import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import round147_oracle as r147  # noqa: E402

MASK = 0xFFFFFFFF
TEMP_REGS = [5, 6, 7, 8, 9]
VAR_REGS = [18 + i for i in range(8)]
RESULT_REG = 10
MAX_VARIABLES = 8
MAX_DEPTH = 32

ERROR_CODES = {
    'None': 0,
    'EmptyExpression': 1,
    'BadCharacter': 2,
    'UnexpectedToken': 3,
    'UnbalancedParenthesis': 4,
    'UnknownVariable': 5,
    'TooManyVariables': 6,
    'TooComplex': 7,
    'OutputTooSmall': 8,
}

BINARY_PRECEDENCE = {
    '|': 1, '^': 2, '&': 3, '<<': 4, '>>': 4,
    '+': 5, '-': 5, '*': 6, '/': 6, '%': 6,
}


# ---------------------------------------------------------------------------
# 独立解析器（递归下降 + 优先级爬升）
# ---------------------------------------------------------------------------

class ParseFailure(Exception):
    def __init__(self, code, column):
        super().__init__(code)
        self.code = code
        self.column = column


class CompileFailure(Exception):
    def __init__(self, code, column):
        super().__init__(code)
        self.code = code
        self.column = column


def is_space(ch):
    return ch in ' \t\r\n'


def is_digit(ch):
    return '0' <= ch <= '9'


def is_identifier_start(ch):
    return ('a' <= ch <= 'z') or ('A' <= ch <= 'Z') or ch == '_'


def is_identifier_char(ch):
    return is_identifier_start(ch) or is_digit(ch)


def is_operator(ch):
    return ch in '+-*/%&|^<>'


def is_recognized(ch):
    return is_space(ch) or is_identifier_char(ch) or is_operator(ch) or ch in '()'


class Parser:
    def __init__(self, text, names):
        self.text = text
        self.n = len(text)
        self.pos = 0
        self.names = list(names)
        self.depth = 0
        self.paren = 0

    def peek(self):
        return self.text[self.pos] if self.pos < self.n else '\0'

    def column(self):
        return self.pos + 1

    def skip_ws(self):
        while self.pos < self.n and is_space(self.text[self.pos]):
            self.pos += 1

    def fail(self, code, column):
        raise ParseFailure(code, column)

    def parse(self):
        self.skip_ws()
        if self.pos >= self.n:
            return None
        node = self.parse_binary(1)
        self.skip_ws()
        if self.pos < self.n:
            ch = self.text[self.pos]
            if ch == ')':
                self.fail('UnbalancedParenthesis', self.column())
            elif is_recognized(ch):
                self.fail('UnexpectedToken', self.column())
            else:
                self.fail('BadCharacter', self.column())
        return node

    def peek_binary(self):
        if self.pos >= self.n:
            return None
        first = self.text[self.pos]
        second = self.text[self.pos + 1] if self.pos + 1 < self.n else '\0'
        if first == '<' and second == '<':
            return ('<<', 4, 2)
        if first == '>' and second == '>':
            return ('>>', 4, 2)
        if first in BINARY_PRECEDENCE:
            return (first, BINARY_PRECEDENCE[first], 1)
        return None

    def parse_binary(self, minimum):
        left = self.parse_unary()
        while True:
            saved = self.pos
            self.skip_ws()
            info = self.peek_binary()
            if info is None or info[1] < minimum:
                self.pos = saved
                break
            op, precedence, length = info
            self.pos += length
            right = self.parse_binary(precedence + 1)
            left = ('bin', op, left, right)
        return left

    def parse_unary(self):
        self.depth += 1
        if self.depth > MAX_DEPTH:
            self.depth -= 1
            self.fail('TooComplex', self.column())
        self.skip_ws()
        if self.peek() == '-':
            self.pos += 1
            operand = self.parse_unary()
            self.depth -= 1
            return ('neg', operand)
        node = self.parse_primary()
        self.depth -= 1
        return node

    def parse_primary(self):
        self.skip_ws()
        if self.pos >= self.n:
            code = 'UnbalancedParenthesis' if self.paren > 0 else 'UnexpectedToken'
            self.fail(code, self.n + 1)
        ch = self.text[self.pos]
        if ch == '(':
            self.pos += 1
            self.paren += 1
            node = self.parse_binary(1)
            self.skip_ws()
            if self.pos >= self.n:
                self.fail('UnbalancedParenthesis', self.n + 1)
            if self.text[self.pos] != ')':
                unexpected = self.text[self.pos]
                self.fail('UnexpectedToken' if is_recognized(unexpected) else 'BadCharacter',
                          self.column())
            self.pos += 1
            self.paren -= 1
            return node
        if is_digit(ch):
            return self.parse_number()
        if is_identifier_start(ch):
            return self.parse_variable()
        if ch == ')' or is_operator(ch):
            self.fail('UnexpectedToken', self.column())
        self.fail('BadCharacter', self.column())

    def parse_number(self):
        column = self.column()
        value = 0
        if self.peek() == '0' and self.pos + 1 < self.n and self.text[self.pos + 1] in 'xX':
            self.pos += 2
            start = self.pos
            while self.pos < self.n and self.text[self.pos] in '0123456789abcdefABCDEF':
                value = ((value << 4) | int(self.text[self.pos], 16)) & MASK
                self.pos += 1
            if self.pos == start:
                self.fail('UnexpectedToken', self.column())
        else:
            while self.pos < self.n and is_digit(self.text[self.pos]):
                value = (value * 10 + int(self.text[self.pos])) & MASK
                self.pos += 1
        return ('num', value, column)

    def parse_variable(self):
        start = self.pos
        column = start + 1
        while self.pos < self.n and is_identifier_char(self.text[self.pos]):
            self.pos += 1
        name = self.text[start:self.pos]
        if name not in self.names:
            self.fail('UnknownVariable', column)
        return ('var', self.names.index(name), column)


# ---------------------------------------------------------------------------
# 独立求值器（RISC-V 32 位语义）
# ---------------------------------------------------------------------------

def s32(value):
    value &= MASK
    return value - (1 << 32) if value & 0x80000000 else value


def rv_divide(a, b):
    if b == 0:
        return MASK
    if a == 0x80000000 and b == MASK:
        return 0x80000000
    quotient = abs(s32(a)) // abs(s32(b))
    if (s32(a) < 0) != (s32(b) < 0):
        quotient = -quotient
    return quotient & MASK


def rv_remainder(a, b):
    if b == 0:
        return a
    if a == 0x80000000 and b == MASK:
        return 0
    quotient = abs(s32(a)) // abs(s32(b))
    if (s32(a) < 0) != (s32(b) < 0):
        quotient = -quotient
    return (s32(a) - quotient * s32(b)) & MASK


def evaluate(node, values):
    kind = node[0]
    if kind == 'num':
        return node[1] & MASK
    if kind == 'var':
        return values[node[1]] & MASK
    if kind == 'neg':
        return (-evaluate(node[1], values)) & MASK
    op = node[1]
    a = evaluate(node[2], values)
    b = evaluate(node[3], values)
    if op == '+':
        return (a + b) & MASK
    if op == '-':
        return (a - b) & MASK
    if op == '*':
        return (a * b) & MASK
    if op == '/':
        return rv_divide(a, b)
    if op == '%':
        return rv_remainder(a, b)
    if op == '&':
        return a & b
    if op == '|':
        return a | b
    if op == '^':
        return a ^ b
    if op == '<<':
        return (a << (b & 31)) & MASK
    if op == '>>':
        return a >> (b & 31)
    raise AssertionError('未知运算符 ' + op)


# ---------------------------------------------------------------------------
# 独立代码生成器（与 C++ 同约定，逐条机器码用于回归锁）
# ---------------------------------------------------------------------------

BINARY_ENCODERS = {
    '+': r147.add,
    '-': r147.sub,
    '*': r147.mul,
    '/': r147.div,
    '%': r147.rem,
    '&': r147.and_,
    '|': r147.or_,
    '^': r147.xor,
    '<<': r147.sll,
    '>>': r147.srl,
}


class CodeGen:
    def __init__(self):
        self.words = []
        self.used = [False] * len(TEMP_REGS)

    def acquire(self, column):
        for index in range(len(TEMP_REGS)):
            if not self.used[index]:
                self.used[index] = True
                return TEMP_REGS[index]
        raise CompileFailure('TooComplex', column)

    def release(self, reg):
        if reg in TEMP_REGS:
            self.used[TEMP_REGS.index(reg)] = False

    def emit(self, word):
        self.words.append(word & MASK)

    def load_constant(self, reg, value):
        if value <= 0x7FF or value >= 0xFFFFF800:
            self.emit(r147.addi(reg, 0, value))
            return
        high = ((value + 0x800) >> 12) & 0xFFFFF
        self.emit(r147.lui(reg, high))
        self.emit(r147.addi(reg, reg, value & 0xFFF))


def compile_node(node, gen):
    kind = node[0]
    if kind == 'num':
        reg = gen.acquire(node[2])
        gen.load_constant(reg, node[1])
        return reg
    if kind == 'var':
        reg = gen.acquire(node[2])
        gen.emit(r147.addi(reg, VAR_REGS[node[1]], 0))
        return reg
    if kind == 'neg':
        reg = compile_node(node[1], gen)
        gen.emit(r147.sub(reg, 0, reg))
        return reg
    op = node[1]
    left = compile_node(node[2], gen)
    right = compile_node(node[3], gen)
    gen.emit(BINARY_ENCODERS[op](left, left, right))
    gen.release(right)
    return left


def compile_expression(text, names, capacity=None):
    """返回 (words, error_code_name, column)。capacity 为 None 表示不限。"""
    if len(names) > MAX_VARIABLES:
        return ([], 'TooManyVariables', 0)

    parser = Parser(text, names)
    try:
        node = parser.parse()
    except ParseFailure as failure:
        return ([], failure.code, failure.column)
    if node is None:
        return ([], 'EmptyExpression', 0)

    gen = CodeGen()
    try:
        result = compile_node(node, gen)
        gen.emit(r147.addi(RESULT_REG, result, 0))
    except CompileFailure as failure:
        return ([], failure.code, failure.column)

    if capacity is not None and len(gen.words) > capacity:
        return (gen.words, 'OutputTooSmall', 0)
    return (gen.words, 'None', 0)


# ---------------------------------------------------------------------------
# 参考执行（借第 147 轮解释器，独立于 C++）
# ---------------------------------------------------------------------------

def execute(words, values):
    machine = r147.Machine()
    program = list(words) + [r147.ECALL]
    for index, word in enumerate(program):
        machine.write32(0x1000 + index * 4, word)
    machine.pc = 0x1000
    for index in range(MAX_VARIABLES):
        machine.set_reg(VAR_REGS[index], values[index] if index < len(values) else 0)
    reason, _, steps = machine.run(4096)
    if reason != r147.TRAP_ECALL:
        return None, reason, steps
    return machine.regs[RESULT_REG], reason, steps


# ---------------------------------------------------------------------------
# 表达式生成与渲染
# ---------------------------------------------------------------------------

NAME_POOL = ['a', 'b', 'c', 'x', 'y', 'foo', 'bar', '_t0', 'value', 'n7', 'long_name', 'z9']

EDGE_CONSTANTS = [
    0, 1, 2, 3, 7, 31, 32, 2047, 2048, 4095,
    0x7FFFFFFF, 0x80000000, 0xFFFFFFFF, 0xFFFFFFFE,
    0x00010000, 0xFFFF0000, 0x12345678, 0xFFFFF800, 0xFFFFF7FF,
    0x7FFFF800, 0x7FFFF7FF, 0xAAAAAAAA, 0x55555555,
]

EDGE_VALUES = [
    0, 1, 2, 3, 7, 31, 32, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF,
    0xFFFFFFFE, 0x55555555, 0xAAAAAAAA, 0x00010000, 0xFFFF0000,
]


def gen_node(rng, variable_count, depth):
    if depth <= 0 or rng.random() < 0.28:
        if variable_count > 0 and rng.random() < 0.45:
            return ('var', rng.randrange(variable_count), 0)
        if rng.random() < 0.6:
            value = rng.choice(EDGE_CONSTANTS)
        else:
            value = rng.getrandbits(32)
        node = ('num', value, 0)  # column 由渲染后重新解析时决定
        if rng.random() < 0.12:
            return ('neg', node)
        return node
    op = rng.choice(list(BINARY_PRECEDENCE.keys()))
    node = ('bin', op, gen_node(rng, variable_count, depth - 1), gen_node(rng, variable_count, depth - 1))
    if rng.random() < 0.08:
        return ('neg', node)
    return node


def render(node, rng, names):
    kind = node[0]
    if kind == 'num':
        if rng.random() < 0.5:
            return str(node[1])
        return '0x%X' % node[1]
    if kind == 'var':
        return names[node[1]]
    if kind == 'neg':
        child = node[1]
        if child[0] == 'bin':
            return '-(' + render(child, rng, names) + ')'
        return '-' + render(child, rng, names)
    op = node[1]
    return '(' + render(node[2], rng, names) + ' ' + op + ' ' + render(node[3], rng, names) + ')'


def make_values(rng, count):
    values = []
    for _ in range(count):
        if rng.random() < 0.5:
            values.append(rng.choice(EDGE_VALUES))
        else:
            values.append(rng.getrandbits(32))
    return values


# ---------------------------------------------------------------------------
# 向量生成
# ---------------------------------------------------------------------------

def build_value_cases():
    rng = random.Random(0x151C0DE)
    cases = []

    explicit = [
        ('precedence-add-mul', '1 + 2 * 3', [], [], 7),
        ('precedence-paren', '(1 + 2) * 3', [], [], 9),
        ('bit-precedence', '1 | 2 ^ 3 & 4', [], [], 1 | (2 ^ (3 & 4))),
        ('const-12bit-max', '0x7FF', [], [], 0x7FF),
        ('const-12bit-over', '0x800', [], [], 0x800),
        ('const-signed-12-min', '0xFFFFF800', [], [], 0xFFFFF800),
        ('const-signed-12-under', '0xFFFFF7FF', [], [], 0xFFFFF7FF),
        ('const-int31', '0x7FFFFFFF', [], [], 0x7FFFFFFF),
        ('const-int-min', '0x80000000', [], [], 0x80000000),
        ('const-wrap-decimal', '4294967296', [], [], 0),
        ('const-wrap-hex', '0x100000001', [], [], 1),
        ('neg-one', '-1', [], [], 0xFFFFFFFF),
        ('shift-left-31', '1 << 31', [], [], 0x80000000),
        ('shift-logical-right', '0x80000000 >> 31', [], [], 1),
        ('shift-amount-mask', '1 << 32', [], [], 1),
        ('divide-truncate', '7 / -2', [], [], 0xFFFFFFFD),
        ('remainder-sign', '-7 % 3', [], [], 0xFFFFFFFF),
        ('divide-int-min', '-2147483648 / -1', [], [], 0x80000000),
        ('remainder-int-min', '-2147483648 % -1', [], [], 0),
        ('divide-by-zero', '5 / 0', [], [], 0xFFFFFFFF),
        ('remainder-by-zero', '5 % 0', [], [], 5),
        ('variables-basic', '(a * b + c) % 1009', ['a', 'b', 'c'], [12345, 6789, 42], None),
        ('variables-repeat', '(x + 1) * x', ['x'], [7], None),
        ('mixed-shift-or', '(u << 4) | (u >> 28)', ['u'], [0xF0000001], None),
        ('mixed-xor-and', '(p ^ q) & 0xFFFF', ['p', 'q'], [0x12345678, 0x0F0F0F0F], None),
    ]
    for name, source, names, values, expected in explicit:
        if expected is None:
            _, error, column = compile_expression(source, names)
            assert error == 'None', (name, error, column)
            parser = Parser(source, names)
            node = parser.parse()
            expected = evaluate(node, values + [0] * (MAX_VARIABLES - len(values)))
        cases.append(make_case(name, source, names, values, expected))

    for index in range(40):
        variable_count = rng.randint(0, MAX_VARIABLES)
        names = rng.sample(NAME_POOL, variable_count)
        depth = rng.randint(1, 4)
        for _attempt in range(20):
            node = gen_node(rng, variable_count, depth)
            source = render(node, rng, names)
            words, error, column = compile_expression(source, names)
            if error == 'None' and len(words) <= 64:
                break
        else:
            raise AssertionError('无法生成合法表达式：' + source)
        assert error == 'None', (source, error, column)
        values = make_values(rng, variable_count)
        expected = evaluate(node, values + [0] * (MAX_VARIABLES - variable_count))
        cases.append(make_case('random-%02d' % index, source, names, values, expected))

    return cases


def make_case(name, source, names, values, expected):
    words, error, column = compile_expression(source, names)
    assert error == 'None', (name, source, error, column)
    assert len(words) <= 64, (name, len(words))
    padded = list(values) + [0] * (MAX_VARIABLES - len(values))
    result, reason, steps = execute(words, padded)
    assert result == expected, (
        '%s 参考执行与求值不一致：source=%r expected=0x%08X got=%r reason=%d steps=%d'
        % (name, source, expected, result, reason, steps))
    return {
        'name': name,
        'source': source,
        'names': list(names),
        'values': padded,
        'words': words,
        'expected': expected,
    }


def build_error_cases():
    too_deep = '(' * 40 + '1' + ')' * 40
    too_deep_unary = '-' * 40 + '1'

    # 手写的期望值：与 C++ 文件头定义逐一核对（不信任何一方，两边独立书写）。
    specification = [
        ('empty', '', [], 'EmptyExpression', 0, 64),
        ('blank', '  \t\n', [], 'EmptyExpression', 0, 64),
        ('bad-character-at', '1 @ 2', [], 'BadCharacter', 3, 64),
        ('bad-character-dollar', '7 $ 9', [], 'BadCharacter', 3, 64),
        ('unexpected-juxtapose', '1 2', [], 'UnexpectedToken', 3, 64),
        ('unexpected-leading-op', '* 3', [], 'UnexpectedToken', 1, 64),
        ('unexpected-trailing-plus', '1 +', [], 'UnexpectedToken', 4, 64),
        ('unexpected-empty-parens', '()', [], 'UnexpectedToken', 2, 64),
        ('unbalanced-missing-close', '(1 + 2', [], 'UnbalancedParenthesis', 7, 64),
        ('unbalanced-extra-close', '1 + 2)', [], 'UnbalancedParenthesis', 6, 64),
        ('unbalanced-double-close', '(1))', [], 'UnbalancedParenthesis', 4, 64),
        ('unbalanced-nested', '((1)', [], 'UnbalancedParenthesis', 5, 64),
        ('unknown-variable-head', 'foo + 1', ['x'], 'UnknownVariable', 1, 64),
        ('unknown-variable-tail', 'x + bar', ['x'], 'UnknownVariable', 5, 64),
        ('too-many-variables', '1', ['v%d' % i for i in range(9)], 'TooManyVariables', 0, 64),
        ('too-deep-parens', too_deep, [], 'TooComplex', 33, 64),
        ('too-deep-unary', too_deep_unary, [], 'TooComplex', 33, 64),
        ('too-complex-pool', '1+(2+(3+(4+(5+6))))', [], 'TooComplex', 15, 64),
        ('output-empty', '1 + 2', [], 'OutputTooSmall', 0, 0),
        ('output-one-word', '1 + 2', [], 'OutputTooSmall', 0, 1),
        ('bad-hex-digits', '0x + 1', [], 'UnexpectedToken', 3, 64),
        ('single-less', '1 < 2', [], 'UnexpectedToken', 3, 64),
        ('trailing-open-paren', '1 (2)', [], 'UnexpectedToken', 3, 64),
        ('bad-character-in-parens', '(1 @ 2)', [], 'BadCharacter', 4, 64),
        ('unexpected-unary-plus', '+1', [], 'UnexpectedToken', 1, 64),
        ('bad-character-dot', '1.5', [], 'BadCharacter', 2, 64),
    ]

    cases = []
    for name, source, names, expected_error, expected_column, capacity in specification:
        words, error, column = compile_expression(source, names, capacity if capacity != 64 else None)
        if error != expected_error or column != expected_column:
            raise AssertionError(
                '%s 错误口径不一致：期望 %s@%d，实际 %s@%d（source=%r）'
                % (name, expected_error, expected_column, error, column, source))
        cases.append({
            'name': name,
            'source': source,
            'names': list(names),
            'error': ERROR_CODES[expected_error],
            'column': expected_column,
            'capacity': capacity,
        })
    return cases


def c_literal(text):
    """把源文本转成合法的 C++ 字符串字面量（转义反斜杠、引号与控制字符）。"""
    parts = []
    for ch in text:
        if ch == '\\':
            parts.append('\\\\')
        elif ch == '"':
            parts.append('\\"')
        elif ch == '\n':
            parts.append('\\n')
        elif ch == '\t':
            parts.append('\\t')
        elif ch == '\r':
            parts.append('\\r')
        elif ch == '\0':
            parts.append('\\0')
        else:
            parts.append(ch)
    return '"' + ''.join(parts) + '"'


def emit_vectors(value_cases, error_cases, path):
    lines = []
    lines.append('// 由 tools/round151_oracle.py 生成，请勿手改。')
    lines.append('// 真值来源：独立 Python 解析器/求值器/代码生成器 + 第 147 轮参考解释器。')
    lines.append('// 重新生成：python tools/round151_oracle.py')
    lines.append('#pragma once')
    lines.append('')
    lines.append('namespace ASL::Test')
    lines.append('{')
    lines.append('    struct Rv32ExprCase final')
    lines.append('    {')
    lines.append('        const char* Name;')
    lines.append('        const char* Source;')
    lines.append('        int VariableCount;')
    lines.append('        const char* Variables[9];')
    lines.append('        unsigned int Values[8];')
    lines.append('        int InstructionCount;')
    lines.append('        unsigned int Instructions[64];')
    lines.append('        unsigned int ExpectedResult;')
    lines.append('    };')
    lines.append('')
    lines.append('    struct Rv32ExprErrorCase final')
    lines.append('    {')
    lines.append('        const char* Name;')
    lines.append('        const char* Source;')
    lines.append('        int VariableCount;')
    lines.append('        const char* Variables[9];')
    lines.append('        int ExpectedError;')
    lines.append('        unsigned int ExpectedColumn;')
    lines.append('        int Capacity;')
    lines.append('    };')
    lines.append('')
    lines.append('    inline constexpr Rv32ExprCase Rv32ExprCases[] = {')
    for case in value_cases:
        words = ', '.join('0x%08Xu' % word for word in case['words'])
        names = ', '.join('"%s"' % name for name in case['names'])
        values = ', '.join('0x%08Xu' % value for value in case['values'])
        lines.append('        // ' + case['name'])
        lines.append('        {')
        lines.append('            "%s", %s, %d, { %s }, { %s },'
                     % (case['name'], c_literal(case['source']),
                        len(case['names']), names, values))
        lines.append('            %d, { %s }, 0x%08Xu' % (len(case['words']), words, case['expected']))
        lines.append('        },')
    lines.append('    };')
    lines.append('')
    lines.append('    inline constexpr Rv32ExprErrorCase Rv32ExprErrorCases[] = {')
    for case in error_cases:
        names = ', '.join('"%s"' % name for name in case['names'])
        lines.append('        // ' + case['name'])
        lines.append('        { "%s", %s, %d, { %s }, %d, %du, %d },'
                     % (case['name'], c_literal(case['source']),
                        len(case['names']), names, case['error'], case['column'], case['capacity']))
    lines.append('    };')
    lines.append('}  // namespace ASL::Test')
    lines.append('')

    with open(path, 'w', encoding='utf-8', newline='\n') as stream:
        stream.write('\n'.join(lines))


def main():
    value_cases = build_value_cases()
    error_cases = build_error_cases()
    emit_vectors(value_cases, error_cases, 'tests/Round151Vectors.h')

    total_words = sum(len(case['words']) for case in value_cases)
    print('生成 %d 个值用例（%d 条指令）、%d 个错误用例'
          % (len(value_cases), total_words, len(error_cases)))
    for case in value_cases[:8]:
        print('  %-24s insns=%2d result=0x%08X  %s'
              % (case['name'], len(case['words']), case['expected'], case['source'][:56]))
    print('  ...')
    for case in error_cases:
        print('  %-28s error=%d column=%d capacity=%d'
              % (case['name'], case['error'], case['column'], case['capacity']))


if __name__ == '__main__':
    main()
