#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""第 187 批独立 oracle：骑士巡游 / 生命游戏 / 井字棋求解。

策略
----
1. 骑士巡游：Python 独立 Warnsdorff + 回溯求存在性，再逐步校验路径合法；
2. 生命游戏：Python 直接按 B3/S23 规则演化，导出每一步后的存活集合；
3. 井字棋：Python 无剪枝的完全极小极大，导出分值与该分值下**全部**最优着法，
   C++ 只要求选中其中一个；另用终局判据独立复核每个用例。

生成 tests/Round187Vectors.h，运行方式：
    python tools/round187_oracle.py
"""

from __future__ import annotations

import random

MAX_LIFE_CELLS = 128
KNIGHT_OFFSETS = [(1, 2), (2, 1), (2, -1), (1, -2), (-1, -2), (-2, -1), (-2, 1), (-1, 2)]


# ---------------------------------------------------------------------------
# 骑士巡游
# ---------------------------------------------------------------------------

def knight_tour(width, height, start_x, start_y):
    if width == 0 or height == 0 or not (0 <= start_x < width and 0 <= start_y < height):
        return None
    cells = width * height
    if cells > 64:
        return None
    visited = [[False] * width for _ in range(height)]
    path = []

    def degree(x, y):
        total = 0
        for dx, dy in KNIGHT_OFFSETS:
            nx, ny = x + dx, y + dy
            if 0 <= nx < width and 0 <= ny < height and not visited[ny][nx]:
                total += 1
        return total

    def dfs(x, y):
        visited[y][x] = True
        path.append((x, y))
        if len(path) == cells:
            return True
        candidates = []
        for order, (dx, dy) in enumerate(KNIGHT_OFFSETS):
            nx, ny = x + dx, y + dy
            if 0 <= nx < width and 0 <= ny < height and not visited[ny][nx]:
                candidates.append((degree(nx, ny), order, nx, ny))
        candidates.sort()
        for _, _, nx, ny in candidates:
            if dfs(nx, ny):
                return True
        path.pop()
        visited[y][x] = False
        return False

    return path if dfs(start_x, start_y) else None


def verify_knight_path(width, height, path):
    cells = width * height
    assert len(path) == cells
    assert len(set(path)) == cells
    for (x1, y1), (x2, y2) in zip(path, path[1:]):
        assert (abs(x1 - x2), abs(y1 - y2)) in ((1, 2), (2, 1))


# ---------------------------------------------------------------------------
# 生命游戏
# ---------------------------------------------------------------------------

def life_step(width, height, toroidal, alive, steps):
    grid = [[0] * width for _ in range(height)]
    for x, y in alive:
        grid[y][x] = 1
    for _ in range(steps):
        next_grid = [[0] * width for _ in range(height)]
        for y in range(height):
            for x in range(width):
                neighbours = 0
                for dy in (-1, 0, 1):
                    for dx in (-1, 0, 1):
                        if dx == 0 and dy == 0:
                            continue
                        nx, ny = x + dx, y + dy
                        if toroidal:
                            nx %= width
                            ny %= height
                        elif not (0 <= nx < width and 0 <= ny < height):
                            continue
                        neighbours += grid[ny][nx]
                if grid[y][x]:
                    next_grid[y][x] = 1 if neighbours in (2, 3) else 0
                else:
                    next_grid[y][x] = 1 if neighbours == 3 else 0
        grid = next_grid
    result = []
    for y in range(height):
        for x in range(width):
            if grid[y][x]:
                result.append((x, y))
    return result


def make_life_case(name, width, height, toroidal, initial, steps):
    expected = life_step(width, height, toroidal, initial, steps)
    assert len(initial) <= MAX_LIFE_CELLS and len(expected) <= MAX_LIFE_CELLS
    return {
        'name': name,
        'width': width,
        'height': height,
        'toroidal': 1 if toroidal else 0,
        'steps': steps,
        'initial': list(initial),
        'expected': expected,
    }


# ---------------------------------------------------------------------------
# 井字棋
# ---------------------------------------------------------------------------

LINES = [
    (0, 1, 2), (3, 4, 5), (6, 7, 8),
    (0, 3, 6), (1, 4, 7), (2, 5, 8),
    (0, 4, 8), (2, 4, 6),
]


def has_line(board, player):
    return any(all(board[i] == player for i in line) for line in LINES)


def is_full(board):
    return all(cell != '.' for cell in board)


def valid_board(board):
    if len(board) != 9:
        return False
    if any(cell not in 'XO.' for cell in board):
        return False
    count_x = board.count('X')
    count_o = board.count('O')
    if count_x not in (count_o, count_o + 1):
        return False
    x_wins = has_line(board, 'X')
    o_wins = has_line(board, 'O')
    if x_wins and o_wins:
        return False
    if x_wins and count_x != count_o + 1:
        return False
    if o_wins and count_x != count_o:
        return False
    return True


def minimax(board, side):
    if has_line(board, 'X'):
        return 1
    if has_line(board, 'O'):
        return -1
    if is_full(board):
        return 0
    if side == 'X':
        best = -1
        for i in range(9):
            if board[i] == '.':
                board[i] = 'X'
                best = max(best, minimax(board, 'O'))
                board[i] = '.'
        return best
    best = 1
    for i in range(9):
        if board[i] == '.':
            board[i] = 'O'
            best = min(best, minimax(board, 'X'))
            board[i] = '.'
    return best


def tic_score(board, player):
    if not valid_board(board) or player not in 'XO':
        return -2
    value = minimax(list(board), player)
    return value if player == 'X' else -value


def tic_best_moves(board, player):
    if not valid_board(board) or player not in 'XO':
        return [], -2
    if has_line(board, 'X') or has_line(board, 'O') or is_full(board):
        return [], tic_score(board, player)
    opponent = 'O' if player == 'X' else 'X'
    values = {}
    for i in range(9):
        if board[i] == '.':
            working = list(board)
            working[i] = player
            values[i] = minimax(working, opponent)
    extreme = max(values.values()) if player == 'X' else min(values.values())
    moves = [i for i, value in values.items() if value == extreme]
    score = extreme if player == 'X' else -extreme
    return moves, score


def make_tic_case(name, board, player):
    assert valid_board(board) == (tic_score(board, player) != -2)
    if valid_board(board) and not (has_line(board, 'X') or has_line(board, 'O') or is_full(board)):
        # 非终局必须轮到合法的一方：X 与 O 数量相等时 X 走，否则 O 走。
        count_x = board.count('X')
        count_o = board.count('O')
        expected_player = 'X' if count_x == count_o else 'O'
        assert player == expected_player, ('轮次错误', name, board, player)
    moves, expected_score = tic_best_moves(board, player)
    mask = 0
    for move in moves:
        mask |= 1 << move
    return {
        'name': name,
        'board': board,
        'player': player,
        'score': expected_score,
        'mask': mask,
        'moves': moves,
    }


# ---------------------------------------------------------------------------
# 用例集合
# ---------------------------------------------------------------------------

def build_knight_cases():
    cases = []
    for name, width, height, start in [
        ('tiny-1x1', 1, 1, (0, 0)),
        ('grid-3x3', 3, 3, (0, 0)),
        ('grid-3x4', 3, 4, (0, 0)),
        ('grid-4x4', 4, 4, (0, 0)),
        ('grid-5x5', 5, 5, (0, 0)),
        ('grid-5x6', 5, 6, (0, 0)),
        ('grid-6x6', 6, 6, (0, 0)),
        ('grid-8x8', 8, 8, (0, 0)),
        ('grid-8x8-corner', 8, 8, (7, 7)),
    ]:
        path = knight_tour(width, height, start[0], start[1])
        if path is not None:
            verify_knight_path(width, height, path)
        cases.append({
            'name': name,
            'width': width,
            'height': height,
            'start': start,
            'found': 1 if path is not None else 0,
        })
    return cases


def build_life_cases():
    cases = []
    cases.append(make_life_case('blinker-1', 5, 5, False,
                                [(1, 2), (2, 2), (3, 2)], 1))
    cases.append(make_life_case('blinker-2', 5, 5, False,
                                [(1, 2), (2, 2), (3, 2)], 2))
    cases.append(make_life_case('block-stable', 4, 4, False,
                                [(1, 1), (2, 1), (1, 2), (2, 2)], 5))
    cases.append(make_life_case('glider-4', 8, 8, False,
                                [(2, 1), (3, 2), (1, 3), (2, 3), (3, 3)], 4))
    cases.append(make_life_case('beacon-1', 6, 6, False,
                                [(1, 1), (2, 1), (1, 2), (2, 2),
                                 (3, 3), (4, 3), (3, 4), (4, 4)], 1))
    cases.append(make_life_case('beacon-2', 6, 6, False,
                                [(1, 1), (2, 1), (1, 2), (2, 2),
                                 (3, 3), (4, 3), (3, 4), (4, 4)], 2))
    cases.append(make_life_case('glider-toroidal', 5, 5, True,
                                [(1, 0), (2, 1), (0, 2), (1, 2), (2, 2)], 4))

    rng = random.Random(5187)
    for index in range(20):
        width = rng.randint(3, 8)
        height = rng.randint(3, 8)
        initial = []
        for y in range(height):
            for x in range(width):
                if rng.random() < 0.35:
                    initial.append((x, y))
        toroidal = rng.random() < 0.5
        steps = rng.randint(1, 5)
        cases.append(make_life_case('random-%02d' % index, width, height, toroidal,
                                    initial, steps))
    return cases


def build_tic_cases():
    raw = [
        ('empty-x', '.........', 'X'),
        ('only-center-o', 'X........', 'O'),
        ('must-block', 'XX.......', 'O'),
        ('must-block-other', 'XO.......', 'X'),
        ('x-fork', 'X...O....', 'X'),
        ('x-turn-mid', 'XXOO.....', 'X'),
        ('near-draw', 'XOXXOOOXX', 'X'),
        ('x-won', 'XXXOO....', 'X'),
        ('x-won-o-view', 'XXXOO....', 'O'),
        ('o-won', 'OOOXX....', 'X'),
        ('draw-full', 'XOXXOOOXX', 'O'),
        ('win-in-one', 'XX.OO....', 'X'),
        ('invalid-both', 'XXXOOO...', 'X'),
        ('invalid-count', 'XXXX.....', 'O'),
        ('invalid-char', 'XX?......', 'X'),
        ('mid-x-turn', 'XOOOXX...', 'X'),
    ]
    cases = []
    for name, board, player in raw:
        cases.append(make_tic_case(name, board, player))
    return cases


# ---------------------------------------------------------------------------
# 向量输出
# ---------------------------------------------------------------------------

def emit_vectors(path):
    knight_cases = build_knight_cases()
    life_cases = build_life_cases()
    tic_cases = build_tic_cases()

    lines = []
    lines.append('// 由 tools/round187_oracle.py 生成，请勿手改。')
    lines.append('// 真值：骑士巡游用独立 Warnsdorff+回溯求存在性；生命游戏按 B3/S23')
    lines.append('//       逐步演化；井字棋用无剪枝完全极小极大导出分值与全部最优着法。')
    lines.append('// 重新生成：python tools/round187_oracle.py')
    lines.append('#pragma once')
    lines.append('')
    lines.append('namespace ASL::Test')
    lines.append('{')
    lines.append('    struct Round187KnightCase final')
    lines.append('    {')
    lines.append('        const char* Name;')
    lines.append('        unsigned int Width;')
    lines.append('        unsigned int Height;')
    lines.append('        unsigned int StartX;')
    lines.append('        unsigned int StartY;')
    lines.append('        int Found;')
    lines.append('    };')
    lines.append('')
    lines.append('    struct Round187LifeCase final')
    lines.append('    {')
    lines.append('        const char* Name;')
    lines.append('        unsigned int Width;')
    lines.append('        unsigned int Height;')
    lines.append('        int Toroidal;')
    lines.append('        unsigned int Steps;')
    lines.append('        unsigned int InitialCount;')
    lines.append('        unsigned int Initial[%d][2];' % MAX_LIFE_CELLS)
    lines.append('        unsigned int ExpectedCount;')
    lines.append('        unsigned int Expected[%d][2];' % MAX_LIFE_CELLS)
    lines.append('    };')
    lines.append('')
    lines.append('    struct Round187TicCase final')
    lines.append('    {')
    lines.append('        const char* Name;')
    lines.append('        char Board[10];')
    lines.append('        char Player;')
    lines.append('        int ExpectedScore;')
    lines.append('        unsigned int OptimalMask;')
    lines.append('    };')
    lines.append('')
    lines.append('    inline constexpr Round187KnightCase Round187KnightCases[] = {')
    for case in knight_cases:
        lines.append('        // %s' % case['name'])
        lines.append('        { "%s", %du, %du, %du, %du, %d },' % (
            case['name'], case['width'], case['height'],
            case['start'][0], case['start'][1], case['found']))
    lines.append('    };')
    lines.append('')

    lines.append('    inline constexpr Round187LifeCase Round187LifeCases[] = {')
    for case in life_cases:
        initial = list(case['initial']) + [(0, 0)] * (MAX_LIFE_CELLS - len(case['initial']))
        expected = list(case['expected']) + [(0, 0)] * (MAX_LIFE_CELLS - len(case['expected']))
        initial_text = ', '.join('{ %du, %du }' % pair for pair in initial)
        expected_text = ', '.join('{ %du, %du }' % pair for pair in expected)
        lines.append('        // %s' % case['name'])
        lines.append('        {')
        lines.append('            "%s", %du, %du, %d, %du, %du,' % (
            case['name'], case['width'], case['height'], case['toroidal'],
            case['steps'], len(case['initial'])))
        lines.append('            { %s },' % initial_text)
        lines.append('            %du,' % len(case['expected']))
        lines.append('            { %s }' % expected_text)
        lines.append('        },')
    lines.append('    };')
    lines.append('')

    lines.append('    inline constexpr Round187TicCase Round187TicCases[] = {')
    for case in tic_cases:
        lines.append('        // %s' % case['name'])
        lines.append('        { "%s", "%s", \'%s\', %d, 0x%03Xu },' % (
            case['name'], case['board'], case['player'], case['score'], case['mask']))
    lines.append('    };')
    lines.append('}  // namespace ASL::Test')
    lines.append('')

    with open(path, 'w', encoding='utf-8', newline='\n') as handle:
        handle.write('\n'.join(lines))
    print('[round187] 写入 %s：%d 骑士 + %d 生命 + %d 井字棋'
          % (path, len(knight_cases), len(life_cases), len(tic_cases)))


# ---------------------------------------------------------------------------
# 隐藏模糊
# ---------------------------------------------------------------------------

def fuzz():
    rng = random.Random(7187)
    for _ in range(200):
        width = rng.randint(3, 8)
        height = rng.randint(3, 8)
        initial = []
        for y in range(height):
            for x in range(width):
                if rng.random() < 0.4:
                    initial.append((x, y))
        toroidal = rng.random() < 0.5
        expected = life_step(width, height, toroidal, initial, 3)
        assert len(expected) <= width * height

    # 井字棋：随机合法局面，验证 minimax 与终局判据一致。
    for _ in range(300):
        board = ['.'] * 9
        turn = 'X'
        for _ in range(rng.randint(0, 9)):
            empties = [i for i, cell in enumerate(board) if cell == '.']
            if not empties:
                break
            cell = rng.choice(empties)
            board[cell] = turn
            turn = 'O' if turn == 'X' else 'X'
        text = ''.join(board)
        if valid_board(text):
            moves, score = tic_best_moves(text, turn)
            assert -1 <= score <= 1
            for move in moves:
                assert text[move] == '.'
            if not moves and not (has_line(text, 'X') or has_line(text, 'O') or is_full(text)):
                raise AssertionError(('非终局却没有最优着法', text, turn))
    print('[round187] 隐藏模糊：200 生命 + 300 井字棋通过')


def main():
    fuzz()
    emit_vectors('tests/Round187Vectors.h')


if __name__ == '__main__':
    main()
