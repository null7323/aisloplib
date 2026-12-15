#!/usr/bin/env python3
"""第 273 轮向量生成器：四道字符串贪心题。

真值尽量用暴力/DP 独立实现，避免与 C++ 使用同一套双指针逻辑：

* PartitionLabels：直接从每个字母的最后出现位置求段边界；
* MinimumWindowSubsequence：枚举所有子串并判子序列；
* LongestRepeatingCharacterReplacement：枚举所有窗口统计众数；
* ValidParenthesisString：递归 DP（下标, 未匹配左括号数）。

生成 tests/Round273Vectors.h。
"""

import json
import os
import random


def c_string(text):
    return json.dumps(text, ensure_ascii=False)


def partition_labels(text):
    if not text:
        return 0
    last = {c: i for i, c in enumerate(text)}
    partitions = 0
    end = 0
    for i, c in enumerate(text):
        end = max(end, last[c])
        if i == end:
            partitions += 1
    return partitions


def is_subsequence(window, pattern):
    index = 0
    for c in window:
        if index < len(pattern) and c == pattern[index]:
            index += 1
    return index == len(pattern)


def minimum_window_subsequence(source, pattern):
    if not pattern or not source or len(pattern) > len(source):
        return 0
    best = None
    for i in range(len(source)):
        for j in range(i + len(pattern), len(source) + 1):
            if is_subsequence(source[i:j], pattern):
                length = j - i
                if best is None or length < best:
                    best = length
                break
    return best if best is not None else 0


def longest_replacement(text, k):
    best = 0
    for left in range(len(text)):
        counts = {}
        for right in range(left, len(text)):
            counts[text[right]] = counts.get(text[right], 0) + 1
            majority = max(counts.values())
            if (right - left + 1) - majority <= k:
                best = max(best, right - left + 1)
    return best


def valid_parenthesis(text):
    from functools import lru_cache

    @lru_cache(maxsize=None)
    def possible(index, opened):
        if opened < 0:
            return False
        if index == len(text):
            return opened == 0
        c = text[index]
        if c == '(':
            return possible(index + 1, opened + 1)
        if c == ')':
            return possible(index + 1, opened - 1)
        return (possible(index + 1, opened + 1)
                or possible(index + 1, opened - 1)
                or possible(index + 1, opened))

    return 1 if possible(0, 0) else 0


def write_vectors(path):
    rng = random.Random(20261206)

    partition_cases = [
        ("classic", "ababcbacadefegdehijhklij"),
        ("single", "a"),
        ("all-same", "aaaa"),
        ("distinct", "abcd"),
        ("interleaved", "abcabc"),
        ("empty", ""),
    ]
    random_text = "".join(rng.choice("abcd") for _ in range(14))
    partition_cases.append(("random", random_text))

    replacement_cases = [
        ("classic", "ABAB", 2),
        ("all-same", "AABABBA", 1),
        ("no-replace", "ABCDE", 0),
        ("full", "AAAA", 0),
        ("k-large", "ABCD", 4),
        ("empty", "", 3),
    ]
    random_upper = "".join(rng.choice("ABCD") for _ in range(12))
    replacement_cases.append(("random", random_upper, rng.randint(0, 3)))

    window_cases = [
        ("classic", "abcdebdde", "bde"),
        ("single", "abc", "b"),
        ("missing", "abc", "d"),
        ("repeat", "aaaaab", "aab"),
        ("pattern-empty", "abc", ""),
        ("source-short", "ab", "abc"),
        ("exact", "abc", "abc"),
    ]
    random_source = "".join(rng.choice("abc") for _ in range(12))
    random_pattern = "".join(rng.choice("abc") for _ in range(3))
    window_cases.append(("random", random_source, random_pattern))

    paren_cases = [
        ("classic", "(*))"),
        ("simple-valid", "(())"),
        ("simple-invalid", "(()"),
        ("wildcard", "*)"),
        ("empty", ""),
        ("only-star", "***"),
        ("invalid-close", ")("),
        ("mixed", "(*)))"),
    ]
    random_paren = "".join(rng.choice("()*") for _ in range(9))
    paren_cases.append(("random", random_paren))

    lines = []
    lines.append("// 由 tools/round273_oracle.py 生成，请勿手改。\n")
    lines.append("// 真值：暴力枚举 / 递归 DP（Python 独立实现）。\n")
    lines.append("// 重新生成：python tools/round273_oracle.py\n")
    lines.append("#pragma once\n\n")
    lines.append("namespace ASL::Test\n{\n")
    lines.append("    struct Round273PartitionCase final\n    {\n")
    lines.append("        const char* Name;\n        const char* Text;\n        long long Expected;\n    };\n\n")
    lines.append("    struct Round273ReplacementCase final\n    {\n")
    lines.append("        const char* Name;\n        const char* Text;\n")
    lines.append("        unsigned int K;\n        long long Expected;\n    };\n\n")
    lines.append("    struct Round273WindowCase final\n    {\n")
    lines.append("        const char* Name;\n        const char* Source;\n        const char* Pattern;\n")
    lines.append("        long long Expected;\n    };\n\n")
    lines.append("    struct Round273ParenCase final\n    {\n")
    lines.append("        const char* Name;\n        const char* Text;\n        long long Expected;\n    };\n\n")

    lines.append("    inline constexpr Round273PartitionCase Round273PartitionCases[] = {\n")
    for name, text in partition_cases:
        lines.append(f'        {{ "{name}", {c_string(text)}, {partition_labels(text)} }},\n')
    lines.append("    };\n\n")

    lines.append("    inline constexpr Round273ReplacementCase Round273ReplacementCases[] = {\n")
    for name, text, k in replacement_cases:
        lines.append(f'        {{ "{name}", {c_string(text)}, {k}u, '
                     f'{longest_replacement(text, k)} }},\n')
    lines.append("    };\n\n")

    lines.append("    inline constexpr Round273WindowCase Round273WindowCases[] = {\n")
    for name, source, pattern in window_cases:
        lines.append(f'        {{ "{name}", {c_string(source)}, {c_string(pattern)}, '
                     f'{minimum_window_subsequence(source, pattern)} }},\n')
    lines.append("    };\n\n")

    lines.append("    inline constexpr Round273ParenCase Round273ParenCases[] = {\n")
    for name, text in paren_cases:
        lines.append(f'        {{ "{name}", {c_string(text)}, {valid_parenthesis(text)} }},\n')
    lines.append("    };\n")
    lines.append("}  // namespace ASL::Test\n")

    with open(path, "w", encoding="utf-8", newline="\n") as handle:
        handle.write("".join(lines))


if __name__ == "__main__":
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    target = os.path.join(root, "tests", "Round273Vectors.h")
    write_vectors(target)
    print("generated", target)
