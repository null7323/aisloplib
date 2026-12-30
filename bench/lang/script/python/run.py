#!/usr/bin/env python3
"""ASL Scripting 跨语言对照基准：Python 3.13 同写法用例。
用法：python run.py
"""
import time


def for_sum():
    s = 0
    for i in range(100000):
        s += i
    return s


def while_sum():
    s = 0
    i = 0
    while i < 100000:
        s += i
        i = i + 1
    return s


def fib_rec():
    def fib(n):
        return n if n < 2 else fib(n - 1) + fib(n - 2)
    return fib(20)


def nested_loop():
    s = 0
    for i in range(300):
        for j in range(300):
            s = s + i * j
    return s


def closure_counter():
    def make():
        n = 0

        def step():
            nonlocal n
            n = n + 1
            return n
        return step
    c = make()
    t = 0
    for _ in range(100000):
        t = c()
    return t


def switch_dispatch():
    s = 0
    for i in range(100000):
        k = i % 4
        if k == 0:
            s += 1
        elif k == 1:
            s += 2
        elif k == 2:
            s += 3
        else:
            s += 4
    return s


def array_update():
    a = [0, 0, 0, 0]
    for i in range(100000):
        a[i % 4] = a[i % 4] + 1
    return a[0]


def object_update():
    o = {"x": 0}
    for _ in range(100000):
        o["x"] = o["x"] + 1
    return o["x"]


def string_concat():
    s = ""
    for _ in range(10000):
        s = s + "x"
    return len(s)


def main():
    cases = {
        "for_sum": (for_sum, 30, 4999950000),
        "while_sum": (while_sum, 30, 4999950000),
        "fib_rec": (fib_rec, 30, 6765),
        "nested_loop": (nested_loop, 30, 2011522500),
        "closure_counter": (closure_counter, 15, 100000),
        "switch_dispatch": (switch_dispatch, 30, 250000),
        "array_update": (array_update, 30, 25000),
        "object_update": (object_update, 30, 100000),
        "string_concat": (string_concat, 60, 10000),
    }
    rounds = 7
    for name, (fn, rep, expected) in cases.items():
        first = fn()
        if first != expected:
            print(f"ERROR\tPython\tnative\t{name}\tresult={first} expected={expected}")
            continue
        best = float("inf")
        sink = 0
        for _ in range(rounds):
            start = time.perf_counter()
            for _ in range(rep):
                sink += fn()
            end = time.perf_counter()
            ms = (end - start) * 1000.0 / rep
            if ms < best:
                best = ms
        if sink == -1:
            print("unreachable")
        print(f"RESULT\tPython\tnative\t{name}\t{best:.4f}\t{first}")


if __name__ == "__main__":
    main()
