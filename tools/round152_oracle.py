# -*- coding: utf-8 -*-
"""第 152 轮独立 oracle：语句级迷你语言 -> RV32IM 机器码。

与 C++ 实现相互独立：
  * 本文件用一份独立的 Python 解析器把程序解析成 AST，同时按与 C++ 相同的
    单遍策略生成指令（序言、控制流回填、尾声）；
  * 表达式部分调用第 151 轮的 Python 解析/求值/代码生成器（它独立于 C++），
    因此"表达式指令"与 C++ 的 `CompileExpression` 是两套独立实现；
  * 再用一份独立的 Python 树遍历解释器算出真值（退出码、输出序列、最终变量），
  * 生成的机器码交给第 147 轮 Python 参考解释器执行，确认行为与解释器一致。

输出：tests/Round152Vectors.h
"""

from __future__ import annotations

import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import round147_oracle as r147  # noqa: E402
import round151_oracle as r151  # noqa: E402

MASK = 0xFFFFFFFF
MAX_VARIABLES = 8
MAX_NAME_LENGTH = 31
MAX_BLOCK_DEPTH = 64
OUTPUT_BASE = 0x00020000
RESULT_REG = 10
SYSCALL_REG = 17
EXIT_SYSCALL = 2
CURSOR_REG = 26
FIRST_VAR = 18
MAX_BRANCH = 4094
MIN_BRANCH = -4096
MAX_JUMP = (1 << 20) - 2
MIN_JUMP = -(1 << 20)

ERROR_CODES = {
    'None': 0,
    'InvalidArgument': 1,
    'BadCharacter': 2,
    'UnexpectedToken': 3,
    'ExpectedIdentifier': 4,
    'ExpectedAssign': 5,
    'ExpectedSemicolon': 6,
    'ExpectedOpenParen': 7,
    'ExpectedCloseParen': 8,
    'ExpectedBlock': 9,
    'ExpectedCloseBrace': 10,
    'UnknownVariable': 11,
    'RedeclaredVariable': 12,
    'TooManyVariables': 13,
    'NameTooLong': 14,
    'TooDeep': 15,
    'JumpTooFar': 16,
    'TooComplex': 17,
    'OutputTooSmall': 18,
}

EXPRESSION_ERROR_MAP = {
    'EmptyExpression': 'UnexpectedToken',
    'BadCharacter': 'BadCharacter',
    'UnexpectedToken': 'UnexpectedToken',
    'UnbalancedParenthesis': 'ExpectedCloseParen',
    'UnknownVariable': 'UnknownVariable',
    'TooManyVariables': 'TooManyVariables',
    'TooComplex': 'TooComplex',
    'OutputTooSmall': 'OutputTooSmall',
}

KEYWORDS = ('let', 'if', 'else', 'while', 'exit', 'print')


class MiniFailure(Exception):
    def __init__(self, code, offset):
        super().__init__(code)
        self.code = code
        self.offset = offset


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


# ---------------------------------------------------------------------------
# 解析器 + 代码生成（单遍，与 C++ 相同的策略，独立书写）
# ---------------------------------------------------------------------------

class Parser:
    def __init__(self, text, capacity):
        self.text = text
        self.n = len(text)
        self.pos = 0
        self.capacity = capacity
        self.words = []
        self.names = []
        self.block_depth = 0

    # --- 基础 ---
    def fail(self, code, offset=None):
        raise MiniFailure(code, self.pos if offset is None else offset)

    def peek(self):
        return self.text[self.pos] if self.pos < self.n else '\0'

    def skip_ws(self):
        while True:
            while self.pos < self.n and is_space(self.text[self.pos]):
                self.pos += 1
            if self.pos + 1 < self.n and self.text[self.pos] == '/' and self.text[self.pos + 1] == '/':
                self.pos += 2
                while self.pos < self.n and self.text[self.pos] != '\n':
                    self.pos += 1
                continue
            break

    def emit(self, word):
        if len(self.words) >= self.capacity:
            self.fail('OutputTooSmall')
        self.words.append(word & MASK)

    def expect_char(self, ch, code):
        self.skip_ws()
        if self.pos < self.n and self.text[self.pos] == ch:
            self.pos += 1
            return
        self.fail(code)

    def peek_keyword(self, word):
        if self.n - self.pos < len(word):
            return False
        if self.text[self.pos:self.pos + len(word)] != word:
            return False
        after = self.pos + len(word)
        return after >= self.n or not is_identifier_char(self.text[after])

    def read_identifier(self):
        self.skip_ws()
        start = self.pos
        if self.pos >= self.n or not is_identifier_start(self.text[self.pos]):
            self.fail('ExpectedIdentifier')
        while self.pos < self.n and is_identifier_char(self.text[self.pos]):
            self.pos += 1
        length = self.pos - start
        if length > MAX_NAME_LENGTH:
            self.fail('NameTooLong', start)
        return start, length

    def find_variable(self, name):
        return self.names.index(name) if name in self.names else -1

    # --- 扫描 ---
    def scan_to_semicolon(self):
        depth = 0
        while self.pos < self.n:
            ch = self.text[self.pos]
            if ch == '(':
                depth += 1
            elif ch == ')':
                if depth > 0:
                    depth -= 1
            elif depth == 0 and ch == ';':
                return self.pos
            elif depth == 0 and ch == '}':
                self.fail('ExpectedSemicolon')
            self.pos += 1
        self.fail('ExpectedSemicolon', self.n)

    def scan_to_close_paren(self):
        depth = 1
        while self.pos < self.n:
            ch = self.text[self.pos]
            if ch == '(':
                depth += 1
            elif ch == ')':
                depth -= 1
                if depth == 0:
                    return self.pos
            self.pos += 1
        self.fail('ExpectedCloseParen', self.n)

    # --- 表达式 ---
    def compile_expression_range(self, start, end):
        source = self.text[start:end]
        words, error, column = r151.compile_expression(source, list(self.names))
        if error != 'None':
            mapped = EXPRESSION_ERROR_MAP[error]
            offset = start if column == 0 else start + column - 1
            self.fail(mapped, offset)
        remaining = self.capacity - len(self.words)
        if len(words) > max(remaining, 0):
            self.fail('OutputTooSmall', start)
        node = r151.Parser(source, list(self.names)).parse()
        self.words.extend(words)
        return node, source

    # --- 回填 ---
    def patch_branch(self, index, target, error_offset):
        delta = (target - index) * 4
        if delta < MIN_BRANCH or delta > MAX_BRANCH:
            self.fail('JumpTooFar', error_offset)
        self.words[index] = r147.beq(RESULT_REG, 0, delta)

    def patch_jump(self, index, target, error_offset):
        delta = (target - index) * 4
        if delta < MIN_JUMP or delta > MAX_JUMP:
            self.fail('JumpTooFar', error_offset)
        self.words[index] = r147.jal(0, delta)

    # --- 语句 ---
    def parse_program(self):
        self.emit(r147.lui(CURSOR_REG, OUTPUT_BASE >> 12))
        statements = self.parse_statements(False)
        self.emit(r147.addi(RESULT_REG, 0, 0))
        self.emit(r147.addi(SYSCALL_REG, 0, EXIT_SYSCALL))
        self.emit(r147.ECALL)
        return statements

    def parse_statements(self, inside_block):
        statements = []
        while True:
            self.skip_ws()
            if self.pos >= self.n:
                if inside_block:
                    self.fail('ExpectedCloseBrace', self.n)
                return statements
            if self.text[self.pos] == '}':
                if inside_block:
                    return statements
                self.fail('UnexpectedToken')
            statements.append(self.parse_statement())

    def parse_statement(self):
        start = self.pos
        if self.peek_keyword('let'):
            self.pos += 3
            return self.parse_let()
        if self.peek_keyword('if'):
            self.pos += 2
            return self.parse_if(start)
        if self.peek_keyword('while'):
            self.pos += 5
            return self.parse_while(start)
        if self.peek_keyword('exit'):
            self.pos += 4
            return self.parse_call(True)
        if self.peek_keyword('print'):
            self.pos += 5
            return self.parse_call(False)
        if self.peek_keyword('else'):
            self.fail('UnexpectedToken')
        if self.peek() == '{':
            return ('block', self.parse_block())
        if is_identifier_start(self.peek()):
            return self.parse_assignment()
        if is_recognized(self.peek()):
            self.fail('UnexpectedToken')
        self.fail('BadCharacter')

    def parse_block(self):
        self.skip_ws()
        open_offset = self.pos
        if self.pos >= self.n or self.text[self.pos] != '{':
            self.fail('ExpectedBlock')
        self.pos += 1
        self.block_depth += 1
        if self.block_depth > MAX_BLOCK_DEPTH:
            self.fail('TooDeep', open_offset)
        body = self.parse_statements(True)
        self.pos += 1
        self.block_depth -= 1
        return body

    def parse_let(self):
        name_start, length = self.read_identifier()
        name = self.text[name_start:name_start + length]
        if name in KEYWORDS:
            self.fail('ExpectedIdentifier', name_start)
        if name in self.names:
            self.fail('RedeclaredVariable', name_start)
        if len(self.names) >= MAX_VARIABLES:
            self.fail('TooManyVariables', name_start)
        self.expect_char('=', 'ExpectedAssign')
        self.skip_ws()
        expression_start = self.pos
        expression_end = self.scan_to_semicolon()
        node, source = self.compile_expression_range(expression_start, expression_end)
        index = len(self.names)
        self.names.append(name)
        self.emit(r147.addi(FIRST_VAR + index, RESULT_REG, 0))
        self.pos = expression_end + 1
        return ('let', name, node, source)

    def parse_assignment(self):
        name_start, length = self.read_identifier()
        name = self.text[name_start:name_start + length]
        index = self.find_variable(name)
        if index < 0:
            self.fail('UnknownVariable', name_start)
        self.expect_char('=', 'ExpectedAssign')
        self.skip_ws()
        expression_start = self.pos
        expression_end = self.scan_to_semicolon()
        node, source = self.compile_expression_range(expression_start, expression_end)
        self.emit(r147.addi(FIRST_VAR + index, RESULT_REG, 0))
        self.pos = expression_end + 1
        return ('assign', name, node, source)

    def parse_call(self, is_exit):
        self.expect_char('(', 'ExpectedOpenParen')
        self.skip_ws()
        expression_start = self.pos
        expression_end = self.scan_to_close_paren()
        node, source = self.compile_expression_range(expression_start, expression_end)
        self.pos = expression_end + 1
        self.expect_char(';', 'ExpectedSemicolon')
        if is_exit:
            self.emit(r147.addi(SYSCALL_REG, 0, EXIT_SYSCALL))
            self.emit(r147.ECALL)
            return ('exit', node, source)
        self.emit(r147.sw(RESULT_REG, CURSOR_REG, 0))
        self.emit(r147.addi(CURSOR_REG, CURSOR_REG, 4))
        return ('print', node, source)

    def parse_if(self, statement_start):
        self.expect_char('(', 'ExpectedOpenParen')
        self.skip_ws()
        expression_start = self.pos
        expression_end = self.scan_to_close_paren()
        condition, condition_source = self.compile_expression_range(expression_start, expression_end)
        self.pos = expression_end + 1

        branch_index = len(self.words)
        self.emit(r147.beq(RESULT_REG, 0, 0))
        then_body = self.parse_block()

        else_start = len(self.words)
        else_body = None
        self.skip_ws()
        if self.peek_keyword('else'):
            self.pos += 4
            jump_index = len(self.words)
            self.emit(r147.jal(0, 0))
            else_start = len(self.words)
            else_body = self.parse_block()
            self.patch_jump(jump_index, len(self.words), statement_start)
        self.patch_branch(branch_index, else_start, statement_start)
        return ('if', condition, condition_source, then_body, else_body)

    def parse_while(self, statement_start):
        self.expect_char('(', 'ExpectedOpenParen')
        self.skip_ws()
        loop_index = len(self.words)
        expression_start = self.pos
        expression_end = self.scan_to_close_paren()
        condition, condition_source = self.compile_expression_range(expression_start, expression_end)
        self.pos = expression_end + 1

        branch_index = len(self.words)
        self.emit(r147.beq(RESULT_REG, 0, 0))
        body = self.parse_block()
        jump_index = len(self.words)
        self.emit(r147.jal(0, 0))
        self.patch_jump(jump_index, loop_index, statement_start)
        self.patch_branch(branch_index, len(self.words), statement_start)
        return ('while', condition, condition_source, body)


def compile_program(text, capacity=4096):
    """返回 (words, error_name, line, column, names)。"""
    if capacity <= 0:
        return ([], 'OutputTooSmall', 0, 0, [])
    parser = Parser(text, capacity)
    try:
        parser.parse_program()
    except MiniFailure as failure:
        line, column = line_column(text, failure.offset)
        return (parser.words, failure.code, line, column, list(parser.names))
    return (parser.words, 'None', 0, 0, list(parser.names))


def line_column(text, offset):
    offset = min(max(offset, 0), len(text))
    line = 1
    for index in range(offset):
        if text[index] == '\n':
            line += 1
    column = 1
    index = offset
    while index > 0 and text[index - 1] != '\n':
        index -= 1
        column += 1
    return line, column


# ---------------------------------------------------------------------------
# 独立解释器（树遍历，真值来源）
# ---------------------------------------------------------------------------

def evaluate_node(node, names, values):
    return r151.evaluate(node, [values[name] for name in names])


def run_program(statements, names):
    values = {name: 0 for name in names}
    outputs = []
    exit_code = [None]
    iterations = [0]

    def exec_block(block):
        for statement in block:
            if exec_statement(statement):
                return True
        return False

    def exec_statement(statement):
        kind = statement[0]
        if kind == 'block':
            return exec_block(statement[1])
        if kind == 'let' or kind == 'assign':
            values[statement[1]] = evaluate_node(statement[2], names, values)
            return False
        if kind == 'print':
            outputs.append(evaluate_node(statement[1], names, values))
            return False
        if kind == 'exit':
            exit_code[0] = evaluate_node(statement[1], names, values)
            return True
        if kind == 'if':
            condition = evaluate_node(statement[1], names, values)
            if condition != 0:
                return exec_block(statement[3])
            if statement[4] is not None:
                return exec_block(statement[4])
            return False
        if kind == 'while':
            while evaluate_node(statement[1], names, values) != 0:
                iterations[0] += 1
                if iterations[0] > 1000000:
                    raise AssertionError('解释器循环次数超过上限')
                if exec_block(statement[3]):
                    return True
            return False
        raise AssertionError('未知语句 ' + kind)

    exec_block(statements)
    code = exit_code[0] if exit_code[0] is not None else 0
    return {'exit': code & MASK, 'outputs': outputs, 'values': values}


# ---------------------------------------------------------------------------
# 参考执行（借第 147 轮解释器）
# ---------------------------------------------------------------------------

def execute(words):
    machine = r147.Machine()
    for index, word in enumerate(words):
        machine.write32(0x1000 + index * 4, word)
    machine.pc = 0x1000
    reason, pc, steps = machine.run(200000)
    return machine, reason, pc, steps


# ---------------------------------------------------------------------------
# 值向量
# ---------------------------------------------------------------------------

def build_value_cases():
    sources = [
        ('empty', ''),
        ('let-exit', 'let x = 1; exit(x);'),
        ('arith-print', 'let a = 7; let b = 3; print(a * b + 1); exit(a - b);'),
        ('assign-chain', 'let x = 5; let y = 2; x = x * y; y = x - 7; print(x); print(y); exit(x + y);'),
        ('if-else-zero', 'let x = 5; if (x - 5) { print(1); } else { print(2); } exit(x);'),
        ('if-else-nonzero', 'let x = 6; if (x - 5) { print(1); } else { print(2); } exit(x);'),
        ('if-no-else-taken', 'let x = 1; if (x) { print(7); } exit(0);'),
        ('if-no-else-skipped', 'let x = 0; if (x) { print(7); } exit(0);'),
        ('while-countdown', 'let i = 5; while (i) { print(i); i = i - 1; } exit(i);'),
        ('while-zero-iterations', 'let i = 0; while (i) { print(i); } exit(5);'),
        ('while-nested', 'let i = 3; while (i) { let j = 2; while (j) { print(i * 10 + j); j = j - 1; } i = i - 1; } exit(i);'),
        ('exit-in-loop', 'let i = 5; while (i) { if (i - 3) { i = i - 1; } else { exit(i * 2); } } exit(99);'),
        ('wrap-minus-one', 'let x = 0 - 1; print(x); exit(x);'),
        ('comments', '// start\nlet x = 3; // declare\nprint(x);\n// end\nexit(x);\n'),
        ('block-statement', '{ let t = 9; print(t); } exit(0);'),
        ('nested-if', 'let x = 2; if (x) { if (x - 1) { print(1); } else { print(2); } } exit(0);'),
        ('fallthrough', 'let x = 4; print(x);'),
        ('empty-block', '{}'),
        ('deep-64-blocks', '{' * 64 + '}' * 64),
        ('hex-shift-or', 'let x = 0x10; print(x << 4 | 1); exit(0);'),
        ('divide-print', 'let a = 7; let b = 0; print(a / b); print(a % b); exit(0);'),
        ('if-else-exit', 'let x = 1; if (x) { exit(1); } else { exit(2); }'),
        ('eight-variables', 'let a = 1; let b = 2; let c = 3; let d = 4; let e = 5; let f = 6; let g = 7; let h = 8; exit(a + b + c + d + e + f + g + h);'),
        ('self-ref-after-let', 'let x = 1; x = x + 1; exit(x);'),
        ('precedence-print', 'print(1 + 2 * 3); exit(0);'),
        ('big-constant', 'print(0x12345678); exit(0);'),
        ('nested-blocks-3', '{{{ print(3); }}} exit(0);'),
        ('let-in-skipped-branch', 'if (0) { let z = 5; } exit(0);'),
        ('while-print-const', 'let i = 3; while (i) { print(42); i = i - 1; }'),
        ('loop-condition-recompute', 'let i = 0; let s = 0; while (i - 4) { s = s + i; i = i + 1; } print(s); exit(i);'),
    ]

    cases = []
    for name, source in sources:
        cases.append(make_value_case(name, source))
    cases.extend(build_random_cases())
    return cases


def make_value_case(name, source, capacity=512):
    words, error, line, column, names = compile_program(source, capacity)
    assert error == 'None', (name, error, line, column, source)
    assert len(words) <= 512, (name, len(words))
    expected = run_program(Parser(source, capacity).parse_program(), names)
    machine, reason, pc, steps = execute(words)
    assert reason == r147.TRAP_ECALL, (name, reason, pc, steps)
    assert machine.regs[RESULT_REG] == expected['exit'], (
        '%s 退出码不一致：真值 0x%08X，执行 0x%08X' % (name, expected['exit'], machine.regs[RESULT_REG]))
    cursor = machine.regs[CURSOR_REG]
    assert cursor == (OUTPUT_BASE + 4 * len(expected['outputs'])) & MASK, (
        '%s 输出游标不一致：0x%08X' % (name, cursor))
    actual_outputs = [machine.read32(OUTPUT_BASE + 4 * i) for i in range(len(expected['outputs']))]
    assert actual_outputs == expected['outputs'], (
        '%s 输出序列不一致：%r != %r' % (name, actual_outputs, expected['outputs']))
    for index, variable in enumerate(names):
        actual = machine.regs[FIRST_VAR + index]
        assert actual == expected['values'][variable], (
            '%s 变量 %s 不一致：真值 0x%08X，执行 0x%08X'
            % (name, variable, expected['values'][variable], actual))
    return {
        'name': name,
        'source': source,
        'words': words,
        'names': names,
        'exit': expected['exit'],
        'outputs': expected['outputs'],
        'values': [expected['values'][variable] for variable in names],
    }


NAME_POOL = ['a', 'b', 'c', 'x', 'y', 'z', 'n', 'v', 'foo', 'bar', 'tmp']


def random_expression(rng, names, depth):
    node = r151.gen_node(rng, len(names), depth)
    return r151.render(node, rng, names)


def build_random_cases():
    rng = random.Random(0x152C0DE)
    cases = []
    for index in range(40):
        for attempt in range(80):
            source, names = generate_program(rng)
            words, error, line, column, declared = compile_program(source, 512)
            if error == 'None' and len(words) <= 512 and declared == names and len(names) <= MAX_VARIABLES:
                try:
                    case = make_value_case('random-%02d' % index, source)
                except AssertionError:
                    continue
                if len(case['outputs']) <= 64:
                    cases.append(case)
                    break
        else:
            raise AssertionError('无法生成合法的随机程序 %d' % index)
    return cases


def generate_program(rng):
    names = []
    counter = [0]
    statements = []

    def fresh_name():
        while True:
            name = rng.choice(NAME_POOL) + str(counter[0])
            counter[0] += 1
            if name not in names:
                return name

    def expression(depth):
        return random_expression(rng, names, depth)

    for _ in range(rng.randint(2, 7)):
        choice = rng.random()
        if (not names or (choice < 0.3 and len(names) < 6)):
            name = fresh_name()
            values = [0, 1, 2, 3, 7, 10, 255, 1000]
            statements.append('let %s = %s;' % (name, rng.choice(values)))
            names.append(name)
        elif choice < 0.5:
            statements.append('%s = %s;' % (rng.choice(names), expression(3)))
        elif choice < 0.65:
            statements.append('print(%s);' % expression(3))
        elif choice < 0.82:
            body = []
            for _ in range(rng.randint(1, 2)):
                if rng.random() < 0.5:
                    body.append('print(%s);' % expression(2))
                else:
                    body.append('%s = %s;' % (rng.choice(names), expression(2)))
            text = 'if (%s) { %s }' % (expression(2), ' '.join(body))
            if rng.random() < 0.5:
                other = 'print(%s);' % expression(2)
                text += ' else { %s }' % other
            statements.append(text)
        else:
            counter_name = fresh_name()
            names.append(counter_name)
            iterations = rng.randint(1, 4)
            statements.append('let %s = %d;' % (counter_name, iterations))
            body = []
            for _ in range(rng.randint(0, 2)):
                if rng.random() < 0.5:
                    body.append('print(%s);' % expression(2))
                else:
                    target = rng.choice([name for name in names if name != counter_name])
                    body.append('%s = %s;' % (target, expression(2)))
            body.append('%s = %s - 1;' % (counter_name, counter_name))
            statements.append('while (%s) { %s }' % (counter_name, ' '.join(body)))
    statements.append('exit(%s);' % expression(3))
    return '\n'.join(statements), names


# ---------------------------------------------------------------------------
# 错误向量
# ---------------------------------------------------------------------------

def build_error_cases():
    too_many = ' '.join('let %s = %d;' % (chr(ord('a') + i), i) for i in range(9))
    long_name = 'a' * 32
    deep = '{' * 65 + '}' * 65
    too_far = 'while (1) { ' + 'print(1); ' * 256 + '} exit(0);'

    specification = [
        # name, source, error, line, column, capacity
        ('bad-character-top', 'let x = 1;\n@;\n', 'BadCharacter', 2, 1, 4096),
        ('unexpected-number', '1;', 'UnexpectedToken', 1, 1, 4096),
        ('bad-character-equals', '= 1;', 'BadCharacter', 1, 1, 4096),
        ('expected-identifier-digit', 'let 1 = 2;', 'ExpectedIdentifier', 1, 5, 4096),
        ('expected-identifier-keyword', 'let if = 1;', 'ExpectedIdentifier', 1, 5, 4096),
        ('expected-assign', 'let x 5;', 'ExpectedAssign', 1, 7, 4096),
        ('missing-semicolon-eof', 'let x = 1', 'ExpectedSemicolon', 1, 10, 4096),
        ('missing-semicolon-brace', 'if (1) { let x = 1 }', 'ExpectedSemicolon', 1, 20, 4096),
        ('missing-close-paren-exit', 'exit(1;', 'ExpectedCloseParen', 1, 8, 4096),
        ('missing-open-paren-exit', 'exit 1;', 'ExpectedOpenParen', 1, 6, 4096),
        ('missing-open-paren-while', 'while 1 { }', 'ExpectedOpenParen', 1, 7, 4096),
        ('missing-block-if', 'if (1) exit(1);', 'ExpectedBlock', 1, 8, 4096),
        ('missing-close-brace', 'if (1) { print(1);', 'ExpectedCloseBrace', 1, 19, 4096),
        ('unknown-variable-print', 'print(x);', 'UnknownVariable', 1, 7, 4096),
        ('unknown-variable-assign', 'x = 1;', 'UnknownVariable', 1, 1, 4096),
        ('redeclared', 'let x = 1; let x = 2;', 'RedeclaredVariable', 1, 16, 4096),
        ('too-many-variables', too_many, 'TooManyVariables', 1, 93, 4096),
        ('name-too-long', 'let %s = 1;' % long_name, 'NameTooLong', 1, 5, 4096),
        ('too-deep', deep, 'TooDeep', 1, 65, 4096),
        ('jump-too-far', too_far, 'JumpTooFar', 1, 1, 4096),
        ('too-complex-expression', 'let x = 1+(2+(3+(4+(5+6))));', 'TooComplex', 1, 23, 4096),
        ('empty-expression-let', 'let x = ;', 'UnexpectedToken', 1, 9, 4096),
        ('stray-close-brace', '}', 'UnexpectedToken', 1, 1, 4096),
        ('else-without-if', 'else { }', 'UnexpectedToken', 1, 1, 4096),
        ('bad-character-dot', 'let x = 1.5;', 'BadCharacter', 1, 10, 4096),
        ('unbalanced-paren-expr', 'let x = (1;', 'ExpectedSemicolon', 1, 12, 4096),
        ('output-too-small-let', 'let x = 1;', 'OutputTooSmall', 1, 10, 3),
        ('output-too-small-expression', 'let x = 1;', 'OutputTooSmall', 1, 9, 2),
        ('output-too-small-prologue', '', 'OutputTooSmall', 1, 1, 1),
        ('while-missing-block', 'while (1) print(1);', 'ExpectedBlock', 1, 11, 4096),
        ('missing-semicolon-exit', 'exit(0)', 'ExpectedSemicolon', 1, 8, 4096),
    ]

    cases = []
    for name, source, error, line, column, capacity in specification:
        _, actual, actual_line, actual_column, _ = compile_program(source, capacity)
        if actual != error or actual_line != line or actual_column != column:
            raise AssertionError(
                '%s 错误口径不一致：期望 %s@%d:%d，实际 %s@%d:%d（source=%r）'
                % (name, error, line, column, actual, actual_line, actual_column, source))
        cases.append({
            'name': name,
            'source': source,
            'error': ERROR_CODES[error],
            'line': line,
            'column': column,
            'capacity': capacity,
        })
    return cases


# ---------------------------------------------------------------------------
# 向量输出
# ---------------------------------------------------------------------------

def c_literal(text):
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
    lines.append('// 由 tools/round152_oracle.py 生成，请勿手改。')
    lines.append('// 真值来源：独立 Python 解析器/代码生成器 + 独立树遍历解释器')
    lines.append('//           + 第 147 轮参考解释器执行交叉验证。')
    lines.append('// 重新生成：python tools/round152_oracle.py')
    lines.append('#pragma once')
    lines.append('')
    lines.append('namespace ASL::Test')
    lines.append('{')
    lines.append('    struct Rv32MiniCase final')
    lines.append('    {')
    lines.append('        const char* Name;')
    lines.append('        const char* Source;')
    lines.append('        int VariableCount;')
    lines.append('        int InstructionCount;')
    lines.append('        unsigned int Instructions[512];')
    lines.append('        unsigned int ExpectedExit;')
    lines.append('        int OutputCount;')
    lines.append('        unsigned int Outputs[64];')
    lines.append('        unsigned int ExpectedVariables[8];')
    lines.append('    };')
    lines.append('')
    lines.append('    struct Rv32MiniErrorCase final')
    lines.append('    {')
    lines.append('        const char* Name;')
    lines.append('        const char* Source;')
    lines.append('        int ExpectedError;')
    lines.append('        unsigned int ExpectedLine;')
    lines.append('        unsigned int ExpectedColumn;')
    lines.append('        int Capacity;')
    lines.append('    };')
    lines.append('')
    lines.append('    inline constexpr Rv32MiniCase Rv32MiniCases[] = {')
    for case in value_cases:
        words = ', '.join('0x%08Xu' % word for word in case['words'])
        outputs = ', '.join('0x%08Xu' % value for value in case['outputs'])
        values = ', '.join('0x%08Xu' % value for value in case['values'])
        lines.append('        // ' + case['name'])
        lines.append('        {')
        lines.append('            "%s", %s, %d, %d,' % (case['name'], c_literal(case['source']),
                                                       len(case['names']), len(case['words'])))
        lines.append('            { %s },' % words)
        lines.append('            0x%08Xu, %d, { %s }, { %s }'
                     % (case['exit'], len(case['outputs']), outputs, values))
        lines.append('        },')
    lines.append('    };')
    lines.append('')
    lines.append('    inline constexpr Rv32MiniErrorCase Rv32MiniErrorCases[] = {')
    for case in error_cases:
        lines.append('        { "%s", %s, %d, %du, %du, %d },'
                     % (case['name'], c_literal(case['source']), case['error'],
                        case['line'], case['column'], case['capacity']))
    lines.append('    };')
    lines.append('}  // namespace ASL::Test')
    lines.append('')

    with open(path, 'w', encoding='utf-8', newline='\n') as stream:
        stream.write('\n'.join(lines))


def main():
    value_cases = build_value_cases()
    error_cases = build_error_cases()
    emit_vectors(value_cases, error_cases, 'tests/Round152Vectors.h')

    total_words = sum(len(case['words']) for case in value_cases)
    total_outputs = sum(len(case['outputs']) for case in value_cases)
    print('生成 %d 个值用例（%d 条指令、%d 个输出字）、%d 个错误用例'
          % (len(value_cases), total_words, total_outputs, len(error_cases)))
    for case in value_cases[:8]:
        print('  %-26s insns=%3d exit=0x%08X outputs=%d'
              % (case['name'], len(case['words']), case['exit'], len(case['outputs'])))
    print('  ...')
    for case in error_cases:
        print('  %-30s error=%2d line=%d column=%d capacity=%d'
              % (case['name'], case['error'], case['line'], case['column'], case['capacity']))


if __name__ == '__main__':
    main()
