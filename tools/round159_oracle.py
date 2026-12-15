#!/usr/bin/env python3
"""第 159 轮独立 oracle：PolynomialInterpolation / ChebyshevPolynomial /
UriParser / WebSocketFrame。"""
import random
from fractions import Fraction

random.seed(1592026)
out = []
def emit(s=""):
    out.append(s)

emit("// 由 tools/round159_oracle.py 生成，请勿手改。")
emit("// 真值来源：Python Fraction 精确有理数 / urllib.parse / 手写帧解析。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# ---------------------------------------------------------------------------
# 1) PolynomialInterpolation：Lagrange 插值（整数点，有理数结果）
#    输入 3-5 个点 (x,y)，查询 xq，期望为有理数 p/q（用整数对表示）
# ---------------------------------------------------------------------------
emit("    // Lagrange 插值")
emit("    struct PiPoint { int x; int y; };")
emit("    struct PiCase { int count; PiPoint points[5]; int queryCount; int xs[6]; long long nums[6]; long long dens[6]; };")
emit("    inline constexpr PiCase PiCases[] = {")

def lagrange(points, xq):
    total = Fraction(0)
    for i, (xi, yi) in enumerate(points):
        term = Fraction(yi)
        for j, (xj, _) in enumerate(points):
            if i != j:
                term *= Fraction(xq - xj, xi - xj)
        total += term
    return total

for case_i in range(4):
    n = random.randint(3, 5)
    xs = random.sample(range(-5, 6), n)
    points = [(x, random.randint(-8, 8)) for x in xs]
    queries = [random.randint(-6, 6) for _ in range(5)]
    vals = [lagrange(points, q) for q in queries]
    emit("        {")
    emit(f"            {n}, {{ {', '.join('{ %d, %d }' % p for p in points)} }}, {len(queries)},")
    emit(f"            {{ {', '.join(str(q) for q in queries)} }}, {{ {', '.join(str(v.numerator) for v in vals)} }}, {{ {', '.join(str(v.denominator) for v in vals)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 2) ChebyshevPolynomial：第一类切比雪夫 T_n(x)，用有理系数表示多项式
#    真值：Python 递推 T_0=1, T_1=x, T_{n}=2x·T_{n-1}-T_{n-2}，系数用 Fraction
#    接口：Coefficient(n, k) 返回 T_n 的 x^k 系数（有理数）
# ---------------------------------------------------------------------------
emit("    // 切比雪夫多项式 T_n 的系数")
emit("    struct ChebCase { int degree; int termCount; int degrees[12]; long long nums[12]; long long dens[12]; };")
emit("    inline constexpr ChebCase ChebCases[] = {")

def cheb_coeffs(n):
    # 系数列表（0 次到 n 次）
    prev = [Fraction(1)]
    if n == 0:
        return prev
    cur = [Fraction(0), Fraction(1)]
    if n == 1:
        return cur
    for _ in range(2, n + 1):
        # 2x * cur - prev
        nxt = [Fraction(0)] * (len(cur) + 1)
        for i, c in enumerate(cur):
            nxt[i + 1] += 2 * c
        for i, c in enumerate(prev):
            nxt[i] -= c
        prev, cur = cur, nxt
    return cur + [Fraction(0)] * (12 - len(cur))

for n in [0, 1, 2, 3]:
    coeffs = cheb_coeffs(n)
    terms = list(range(n + 1))
    emit("        {")
    emit(f"            {n}, {len(terms)}, {{ {', '.join(str(t) for t in terms)} }},")
    emit(f"            {{ {', '.join(str(coeffs[t].numerator) for t in terms)} }}, {{ {', '.join(str(coeffs[t].denominator) for t in terms)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 3) UriParser：RFC 3986 URI 解析（scheme/authority/path/query/fragment）
#    真值：Python urllib.parse.urlsplit
# ---------------------------------------------------------------------------
emit("    // URI 解析")
emit("    struct UriCase { const char* text; int valid; const char* scheme; const char* host; int port; const char* path; const char* query; const char* fragment; };")
emit("    inline constexpr UriCase UriCases[] = {")
from urllib.parse import urlsplit
URIS = [
    "https://example.com:8080/a/b?q=1#frag",
    "http://user:pass@host.test/path",
    "mailto:someone@example.com",
    "/relative/path?x=2",
    "ftp://files.example.org/dir/file.txt",
    "https://[::1]:443/index.html",
]
for u in URIS:
    p = urlsplit(u)
    scheme = p.scheme
    host = p.hostname or ""
    port = p.port or 0
    path = p.path
    query = p.query
    frag = p.fragment
    emit("        {")
    emit(f'            "{u}", 1, "{scheme}", "{host}", {port}, "{path}", "{query}", "{frag}"')
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 4) WebSocketFrame：客户端->服务端帧掩码编解码
#    kind: 0=encode(fin,opcode,payload)->masked bytes 1=decode(masked)->payload
#    真值：Python 手写 RFC 6455 帧构造/解析
# ---------------------------------------------------------------------------
emit("    // WebSocket 帧掩码编解码")
emit("    struct WsCase { int fin; int opcode; int length; unsigned char payload[16]; unsigned char masked[22]; };")
emit("    inline constexpr WsCase WsCases[] = {")

def ws_mask(payload, fin, opcode, mask=b'\x12\x34\x56\x78'):
    b0 = (0x80 if fin else 0) | opcode
    n = len(payload)
    header = bytearray([b0])
    if n <= 125:
        header.append(0x80 | n)
    elif n <= 65535:
        header.append(0x80 | 126)
        header += n.to_bytes(2, 'big')
    else:
        header.append(0x80 | 127)
        header += n.to_bytes(8, 'big')
    header += mask
    masked = bytearray(p ^ mask[i % 4] for i, p in enumerate(payload))
    return bytes(header + masked)

for case_i in range(4):
    n = random.choice([0, 5, 10])
    payload = bytes(random.randrange(0, 256) for _ in range(n))
    fin = random.choice([0, 1])
    opcode = random.choice([1, 2, 8])
    masked = ws_mask(payload, fin, opcode)
    padded_payload = list(payload) + [0] * (16 - n)
    padded_masked = list(masked) + [0] * (22 - len(masked))
    emit("        {")
    emit(f"            {fin}, {opcode}, {n}, {{ {', '.join(str(b) for b in padded_payload)} }}, {{ {', '.join(str(b) for b in padded_masked)} }}")
    emit("        },")
emit("    };")
emit("")

emit("}  // namespace ASL::Test")
with open("tests/Round159Vectors.h", "w", encoding="utf-8") as f:
    f.write("\n".join(out) + "\n")
print("Generated tests/Round159Vectors.h")
