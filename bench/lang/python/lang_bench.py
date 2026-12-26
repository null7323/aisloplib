#!/usr/bin/env python3
"""ASL 跨语言对照基准（CPython 3.13）：镜像 ASL HotSweep/StringBench 的同类场景。"""
import gc
import random
import sys
import time

SINK = 0


def best_ms(rounds, fn):
    fn()
    best = float("inf")
    for _ in range(rounds):
        gc.collect()
        t0 = time.perf_counter_ns()
        fn()
        t1 = time.perf_counter_ns()
        ms = (t1 - t0) / 1e6
        if ms < best:
            best = ms
    return best


def row(name, ms, ops):
    ns = ms * 1e6 / ops if ops else 0.0
    print(f"{name:<42} {ms:9.3f} ms {ns:10.1f} ns/op")


def make_keys(count):
    rng = random.Random(20261207)
    return ["k%016x" % rng.getrandbits(64) for _ in range(count)]


def main():
    global SINK
    count = 200000
    keys = make_keys(count)
    ints = [i * 104729 - 9000000000 for i in range(count)]
    doubles = [(i % 10000) * 0.375 + 0.125 for i in range(count)]

    # 1) list append 1000 x 200 + join（StringBuilder 等价）
    def sb_append():
        global SINK
        total = 0
        for _ in range(200):
            parts = []
            for _ in range(1000):
                parts.append("chunk_of_text_")
            total += len("".join(parts))
        SINK += total
    row("StringBuilder 1000 appends x200", best_ms(5, sb_append), 200)

    # 2) 12 fields x 100k
    def sb_fields():
        global SINK
        total = 0
        for _ in range(100000):
            parts = []
            for i in range(12):
                parts.append("item")
                parts.append(str(i))
                parts.append(",")
            total += len("".join(parts))
        SINK += total
    row("StringBuilder 12 fields x100k", best_ms(5, sb_fields), 100000)

    # 3) long str 200k
    def to_str():
        global SINK
        SINK += sum(len(str(v)) for v in ints)
    row("Int64.ToString 200k", best_ms(5, to_str), count)

    # 4) float repr 200k
    def f_str():
        global SINK
        SINK += sum(len(repr(v)) for v in doubles)
    row("Double.ToString repr 200k", best_ms(5, f_str), count)

    # 5) split 64 fields x 50k
    line = ",".join(["field_value_0123456789"] * 64)
    def split():
        global SINK
        total = 0
        for _ in range(50000):
            total += len(line.split(","))
        SINK += total
    row("Split(',') 64 fields x50k", best_ms(5, split), 50000)

    # 6) dict str insert 200k
    def d_insert():
        global SINK
        d = {k: i for i, k in enumerate(keys)}
        SINK += len(d)
    row("Dictionary<string,int> insert 200k", best_ms(5, d_insert), count)

    # 7) dict str lookup 200k
    dstr = {k: i for i, k in enumerate(keys)}
    def d_lookup():
        global SINK
        total = 0
        for k in keys:
            total += dstr[k]
        SINK += total
    row("Dictionary<string,int> lookup 200k", best_ms(5, d_lookup), count)

    # 8) dict int insert/lookup
    def di_insert():
        global SINK
        d = {i: i for i in range(count)}
        SINK += len(d)
    row("Dictionary<int,int> insert 200k", best_ms(5, di_insert), count)
    dint = {i: i for i in range(count)}
    def di_lookup():
        global SINK
        total = 0
        for i in range(count):
            total += dint[i]
        SINK += total
    row("Dictionary<int,int> lookup 200k", best_ms(5, di_lookup), count)

    # 9) concat 200k
    prefix = keys[0]
    def concat():
        global SINK
        total = 0
        for _ in range(count):
            total += len(prefix + "_suffix_value")
        SINK += total
    row("String concat 200k", best_ms(5, concat), count)

    # 10) substring 200k
    def substr():
        global SINK
        total = 0
        for k in keys:
            total += len(k[4:12])
        SINK += total
    row("Substring(4,8) 200k", best_ms(5, substr), count)

    # 11) upper 1MB
    text = "The Quick Brown Fox Jumps Over 1234567890. " * 25000
    def upper():
        global SINK
        SINK += len(text.upper())
    row("ToUpper 1MB", best_ms(5, upper), 1)

    # 12) index 320k
    small = keys[:64]
    def index_of():
        global SINK
        total = 0
        for _ in range(5000):
            for s in small:
                total += s.find("7")
        SINK += total
    row("IndexOf(char) 320k", best_ms(5, index_of), 320000)

    # 13) join 64 parts x1000
    parts = ["part"] * 64
    def join64():
        global SINK
        total = 0
        for _ in range(1000):
            total += len(",".join(parts))
        SINK += total
    row("String.Join 64 parts x1000", best_ms(5, join64), 1000)

    # 14) parse
    texts = [str(v) for v in ints]
    dtexts = [repr(v) for v in doubles]
    def parse_int():
        global SINK
        SINK += sum(int(t) for t in texts)
    row("Int64.Parse 200k", best_ms(5, parse_int), count)
    def parse_double():
        global SINK
        SINK += int(sum(float(t) for t in dtexts))
    row("Double.Parse 200k", best_ms(5, parse_double), count)

    # 15) 纯循环性能（CPython 对照脚本 VM）
    def loop_sum():
        global SINK
        s = 0
        for i in range(100000):
            s += i
        SINK += s
    row("loop accumulate 100k", best_ms(5, loop_sum), 1)

    def fib20():
        global SINK
        def fib(n):
            return n if n < 2 else fib(n - 1) + fib(n - 2)
        SINK += fib(20)
    row("fib(20) recursion", best_ms(5, fib20), 1)

    print(f"sink={SINK}")


if __name__ == "__main__":
    main()
