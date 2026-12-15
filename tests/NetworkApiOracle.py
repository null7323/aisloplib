# -*- coding: utf-8 -*-
"""
ASL 网络 / KDF API 类型的外部差分预言机。

用法（在项目根目录执行）::

    python tests/NetworkApiOracle.py                 # 生成 build/NetworkApiOracleTests.cpp
    clang++ -std=c++20 -O2 -I. build/NetworkApiOracleTests.cpp -o build/NetworkApiOracle.exe
    ./build/NetworkApiOracle.exe

Windows 上 Visual Studio 的 clang 需要额外的 -I（MSVC STL 头文件）与
--rtlib=compiler-rt，见 build.sh；脚本末尾会打印建议命令。

三组向量全部来自独立实现，不是"自己和自己比"：

  * PBKDF2 / Rfc2898DeriveBytes —— Python 标准库 hashlib.pbkdf2_hmac，
    7 种算法（MD5 / SHA-1 / SHA-256 / SHA-512 / SHA3-256/384/512），
    覆盖 RFC 6070 官方向量、盐长 0..517、口令长 0..300（含超过 HMAC
    块大小的情形）、迭代数、多块输出。另有流式 GetBytes / Reset /
    长盐回归检查（旧实现会把 >252 字节的盐静默截断）。
  * UriBuilder —— Python 标准库 urllib.parse.urlsplit 独立拆分随机 URI，
    逐字段比对 scheme/host/port/path/query/fragment/user/password，
    并验证 ToString 往返自洽。
  * HTTP 强类型头部值 —— 真实 .NET 10.0.401 的
    System.Net.Http.Headers 生成的 1950 条固化快照
    （tests/HttpHeadersVectors.h，含 458 条非法输入），覆盖 10 种类型。
    快照可用 `dotnet run --project tests/HttpHeadersOracle` 重新生成并
    反向校验，无需 .NET SDK 也能跑本脚本。
"""

from __future__ import annotations

import hashlib
import os
import random
import sys
from urllib.parse import urlsplit

# ---------------------------------------------------------------------------
# PBKDF2 向量（Python hashlib）
# ---------------------------------------------------------------------------
ALGOS = ['md5', 'sha1', 'sha256', 'sha512', 'sha3_256', 'sha3_384', 'sha3_512']
DIGEST = [16, 20, 32, 64, 32, 48, 64]
BLOCK = [64, 64, 64, 128, 136, 104, 72]


def pbkdf2_vectors():
    rng = random.Random(0x5A17)
    cases = []
    # RFC 6070 官方向量（SHA-1，索引 1）
    for p, s, it, n in [
        (b'password', b'salt', 1, 20),
        (b'password', b'salt', 2, 20),
        (b'password', b'salt', 4096, 20),
        (b'passwordPASSWORDpassword', b'saltSALTsaltSALTsaltSALTsaltSALTsalt', 4096, 25),
        (b'pass\x00word', b'sa\x00lt', 4096, 16),
    ]:
        cases.append((1, p, s, it, n))
    # 盐长 / 口令长 / 输出长的系统边界
    for ai in range(len(ALGOS)):
        for plen in [0, 1, 20, 63, 64, 65, 127, 128, 129, BLOCK[ai], BLOCK[ai] + 1, 300]:
            for slen in [0, 1, 8, 63, 64, 127, 128, 200, 252, 253, 300, 517]:
                it = rng.choice([1, 2, 3, 17])
                n = rng.choice([1, DIGEST[ai] - 1, DIGEST[ai], DIGEST[ai] + 1,
                                2 * DIGEST[ai] + 3, 100])
                cases.append((ai, bytes(rng.randrange(256) for _ in range(plen)),
                              bytes(rng.randrange(256) for _ in range(slen)), it, n))
    for _ in range(300):
        ai = rng.randrange(len(ALGOS))
        cases.append((ai,
                      bytes(rng.randrange(256) for _ in range(rng.randint(0, 260))),
                      bytes(rng.randrange(256) for _ in range(rng.randint(0, 400))),
                      rng.randint(1, 12), rng.randint(1, 180)))
    out = []
    for ai, p, s, it, n in cases:
        out.append((ai, p, s, it, n, hashlib.pbkdf2_hmac(ALGOS[ai], p, s, it, n).hex()))
    return out


# ---------------------------------------------------------------------------
# UriBuilder 向量（Python urllib.parse）
# ---------------------------------------------------------------------------
DEFAULT_PORTS = {'http': 80, 'https': 443, 'ftp': 21,
                 'ws': 80, 'wss': 443, 'smtp': 25, 'ssh': 22}


def uri_vectors():
    rng = random.Random(0xBEEF)
    texts = [
        'http://example.com/', 'https://example.com:8443/a/b?x=1#f',
        'http://user:pass@example.com/path', 'ftp://files.example.com/pub/data.bin',
        'https://[2001:db8::1]:9443/api', 'http://example.com',
        'http://example.com/path?q=a&b=c', 'wss://host.example/ws#top',
        'https://user@example.com:443/secure', 'http://example.com/?',
        'http://example.com/#', 'ssh://host.example:2222/x',
    ]
    for _ in range(400):
        scheme = rng.choice(list(DEFAULT_PORTS))
        host = rng.choice(['example.com', 'a.b.c', 'host.example', 'localhost', '127.0.0.1'])
        port = rng.choice([None, 80, 443, 8080, 8443, 12345, 65535])
        user = rng.choice([None, 'alice', 'user.name'])
        pw = rng.choice([None, '', 's3cret', 'p:w']) if user else None
        path = rng.choice(['/', '/a', '/a/b/c', '/index.html', '/x/y/', '/deep/path/file.json'])
        query = rng.choice(['', 'a=1', 'x=1&y=2', 'q=hello%20world', 'k='])
        frag = rng.choice(['', 'top', 'section-2', 'a/b'])
        netloc = host + ((':' + str(port)) if port is not None else '')
        if user is not None:
            netloc = user + ((':' + pw) if pw else '') + '@' + netloc
        text = scheme + '://' + netloc + path
        if query:
            text += '?' + query
        if frag:
            text += '#' + frag
        texts.append(text)

    out = []
    for text in texts:
        p = urlsplit(text)
        out.append((text, p.scheme, p.hostname or '',
                    p.port if p.port is not None else DEFAULT_PORTS.get(p.scheme, -1),
                    p.path or '/',
                    ('?' + p.query) if p.query else '',
                    ('#' + p.fragment) if p.fragment else '',
                    p.username or '', p.password or ''))
    return out


# ---------------------------------------------------------------------------
# C++ 字面量辅助
# ---------------------------------------------------------------------------
def cpp_bytes_literal(name, data):
    if not data:
        return 'static const unsigned char %s[1] = {0};' % name
    return 'static const unsigned char %s[] = {%s};' % (
        name, ','.join(str(b) for b in data))


def cpp_string(text):
    """UTF-8 字节 -> C++ 字符串字面量内容（非 ASCII 用固定 3 位八进制）"""
    out = []
    for b in text.encode('utf-8'):
        ch = chr(b)
        if ch == '\\':
            out.append('\\\\')
        elif ch == '"':
            out.append('\\"')
        elif ch == '\r':
            out.append('\\r')
        elif ch == '\n':
            out.append('\\n')
        elif ch == '\t':
            out.append('\\t')
        elif b < 32 or b > 126:
            out.append('\\%03o' % b)
        else:
            out.append(ch)
    return ''.join(out)


CPP_HEADER = r'''// 由 tests/NetworkApiOracle.py 生成，请勿手工编辑
#include "../tests/HttpHeadersVectors.h"
#include "../ASL/Cryptography/Pbkdf2.h"
#include "../ASL/Cryptography/Hash.h"
#include "../ASL/Net/UriBuilder.h"
#include <cstdio>

using namespace ASL;
using namespace ASL::Cryptography;
using namespace ASL::Net;
using namespace ASL::Net::Http::Headers;

struct Pbkdf2Vector {
    int algo; const unsigned char* password; unsigned long long passwordLength;
    const unsigned char* salt; unsigned long long saltLength;
    unsigned int iterations; unsigned long long outputLength; const char* expected;
};
struct UriVector {
    const char* uri; const char* scheme; const char* host; int port;
    const char* path; const char* query; const char* fragment;
    const char* user; const char* password;
};

__BLOBS__

static const HashAlgorithmName kAlgorithms[] = {
    HashAlgorithmName::Md5, HashAlgorithmName::Sha1, HashAlgorithmName::Sha256,
    HashAlgorithmName::Sha512, HashAlgorithmName::Sha3_256,
    HashAlgorithmName::Sha3_384, HashAlgorithmName::Sha3_512
};

static int HexValue(char c) { return c >= '0' && c <= '9' ? c - '0' : c - 'a' + 10; }

static String B(bool v) { return v ? String("1") : String("0"); }
static String Num(bool has, UInt64 v) { return has ? HeadersDetail::FromUInt64(v) : String(); }
static String NumI(Int64 v) { return v < 0 ? String() : HeadersDetail::FromUInt64(static_cast<UInt64>(v)); }

static String ParamsText(const HeadersDetail::ParameterList& ps)
{
    StringBuilder b;
    for (Size i = 0; i < ps.Count(); ++i)
    {
        if (i != 0) { b.Append('~'); }
        b.Append(ps[i].Name()); b.Append('='); b.Append(ps[i].Value());
    }
    return b.ToString();
}
static String JoinTilde(const Collections::List<String>& xs)
{
    StringBuilder b;
    for (Size i = 0; i < xs.Count(); ++i)
    {
        if (i != 0) { b.Append('~'); }
        b.Append(xs[i]);
    }
    return b.ToString();
}
static String JoinTilde(const Collections::List<RangeItemHeaderValue>& xs)
{
    StringBuilder b;
    for (Size i = 0; i < xs.Count(); ++i)
    {
        if (i != 0) { b.Append('~'); }
        b.Append(xs[i].ToString());
    }
    return b.ToString();
}
template <class T> static String Describe(const T& v);
template <> String Describe<NameValueHeaderValue>(const NameValueHeaderValue& v)
{ return v.Name() + String("|") + v.Value() + String("|") + v.ToString(); }
template <> String Describe<MediaTypeHeaderValue>(const MediaTypeHeaderValue& v)
{ return v.MediaType() + String("|") + v.CharSet() + String("|") + ParamsText(v.Parameters())
         + String("|") + v.ToString(); }
template <> String Describe<MediaTypeWithQualityHeaderValue>(const MediaTypeWithQualityHeaderValue& v)
{ return v.MediaType() + String("|") + (v.HasQuality() ? v.Quality() : String())
         + String("|") + v.ToString(); }
template <> String Describe<ContentRangeHeaderValue>(const ContentRangeHeaderValue& v)
{ return v.Unit() + String("|") + Num(v.HasRange(), v.From()) + String("|")
       + Num(v.HasRange(), v.To()) + String("|") + Num(v.HasLength(), v.Length())
       + String("|") + B(v.HasRange()) + String("|") + B(v.HasLength())
       + String("|") + v.ToString(); }
template <> String Describe<RangeHeaderValue>(const RangeHeaderValue& v)
{ return v.Unit() + String("|") + JoinTilde(v.Ranges()) + String("|") + v.ToString(); }
template <> String Describe<AuthenticationHeaderValue>(const AuthenticationHeaderValue& v)
{ return v.Scheme() + String("|") + v.Parameter() + String("|") + v.ToString(); }
template <> String Describe<ContentDispositionHeaderValue>(const ContentDispositionHeaderValue& v)
{ return v.DispositionType() + String("|") + v.Name() + String("|") + v.FileName()
       + String("|") + v.FileNameStar() + String("|") + Num(v.HasSize(), v.SizeValue())
       + String("|") + ParamsText(v.Parameters()) + String("|") + v.ToString(); }
template <> String Describe<EntityTagHeaderValue>(const EntityTagHeaderValue& v)
{ return v.Tag() + String("|") + B(v.IsWeak()) + String("|") + v.ToString(); }
template <> String Describe<CacheControlHeaderValue>(const CacheControlHeaderValue& v)
{ return B(v.NoStore()) + String("|") + B(v.NoTransform()) + String("|") + B(v.OnlyIfCached())
      + String("|") + B(v.Public()) + String("|") + B(v.MustRevalidate()) + String("|")
      + B(v.ProxyRevalidate()) + String("|") + B(v.NoCache()) + String("|") + B(v.MaxStale())
      + String("|") + B(v.Private()) + String("|") + NumI(v.MaxAgeSeconds()) + String("|")
      + NumI(v.SharedMaxAgeSeconds()) + String("|") + NumI(v.MaxStaleLimitSeconds()) + String("|")
      + NumI(v.MinFreshSeconds()) + String("|") + JoinTilde(v.NoCacheHeaders()) + String("|")
      + JoinTilde(v.PrivateHeaders()) + String("|") + ParamsText(v.Extensions())
      + String("|") + v.ToString(); }

static bool CheckHeader(const Vector& v)
{
    bool valid = false;
    String summary;
    switch (v.kind)
    {
        case 0: { NameValueHeaderValue x; valid = NameValueHeaderValue::TryParse(v.input, x);
                  if (valid) summary = Describe(x); break; }
        case 1: { MediaTypeHeaderValue x; valid = MediaTypeHeaderValue::TryParse(v.input, x);
                  if (valid) summary = Describe(x); break; }
        case 2: { MediaTypeWithQualityHeaderValue x; valid = MediaTypeWithQualityHeaderValue::TryParse(v.input, x);
                  if (valid) summary = Describe(x); break; }
        case 3: { ContentRangeHeaderValue x; valid = ContentRangeHeaderValue::TryParse(v.input, x);
                  if (valid) summary = Describe(x); break; }
        case 4: { RangeHeaderValue x; valid = RangeHeaderValue::TryParse(v.input, x);
                  if (valid) summary = Describe(x); break; }
        case 5: { AuthenticationHeaderValue x; valid = AuthenticationHeaderValue::TryParse(v.input, x);
                  if (valid) summary = Describe(x); break; }
        case 6: { ContentDispositionHeaderValue x; valid = ContentDispositionHeaderValue::TryParse(v.input, x);
                  if (valid) summary = Describe(x); break; }
        case 7: { EntityTagHeaderValue x; valid = EntityTagHeaderValue::TryParse(v.input, x);
                  if (valid) summary = Describe(x); break; }
        default: { CacheControlHeaderValue x; valid = CacheControlHeaderValue::TryParse(v.input, x);
                   if (valid) summary = Describe(x); break; }
    }
    if (valid != (v.valid != 0)) { return false; }
    return !valid || summary == v.summary;
}

int main()
{
    int failures = 0;

    __PBKDF2_CHECKS__

    __URI_CHECKS__

    __HEADER_CHECKS__

    __STREAM_CHECKS__

    std::printf("NetworkApiOracle: pbkdf2=%d uri=%d headers=%d failures=%d\n",
                __PBKDF2_COUNT__, __URI_COUNT__, __HEADER_COUNT__, failures);
    return failures ? 1 : 0;
}
'''


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    root = os.path.dirname(here)
    output = os.path.join(root, 'build', 'NetworkApiOracleTests.cpp')
    snapshot = os.path.join(here, 'HttpHeadersVectors.h')
    if not os.path.isfile(snapshot):
        print('missing tests/HttpHeadersVectors.h', file=sys.stderr)
        return 2

    # 快照行数（用于报告）
    header_count = sum(1 for line in open(snapshot, encoding='utf-8')
                       if line.startswith('    { ') and '", ' in line)

    pb = pbkdf2_vectors()
    uri = uri_vectors()

    blobs = []
    pb_rows = []
    for i, (ai, p, s, it, n, expected) in enumerate(pb):
        blobs.append(cpp_bytes_literal('kP%d' % i, p))
        blobs.append(cpp_bytes_literal('kS%d' % i, s))
        pb_rows.append('    { %d, kP%d, %dULL, kS%d, %dULL, %uU, %dULL, "%s" },'
                       % (ai, i, len(p), i, len(s), it, n, expected))
    uri_rows = []
    for text, scheme, host, port, path, query, frag, user, pw in uri:
        uri_rows.append('    { "%s", "%s", "%s", %d, "%s", "%s", "%s", "%s", "%s" },'
                        % tuple(cpp_string(x) if isinstance(x, str) else x
                                for x in (text, scheme, host, port, path, query, frag, user, pw)))
    blobs.append('static const Pbkdf2Vector kPbkdf2Vectors[] = {\n'
                 + '\n'.join(pb_rows) + '\n};')
    blobs.append('static const UriVector kUriVectors[] = {\n'
                 + '\n'.join(uri_rows) + '\n};')

    pb_checks = r'''
    for (const Pbkdf2Vector& v : kPbkdf2Vectors)
    {
        const auto got = Rfc2898DeriveBytes::Pbkdf2(
            v.password, static_cast<Size>(v.passwordLength),
            v.salt, static_cast<Size>(v.saltLength),
            v.iterations, kAlgorithms[v.algo], static_cast<Size>(v.outputLength));
        bool ok = got.Count() == static_cast<Size>(v.outputLength);
        for (unsigned long long i = 0; ok && i < v.outputLength; ++i)
        {
            const int expected = HexValue(v.expected[i * 2]) * 16 + HexValue(v.expected[i * 2 + 1]);
            if (got[static_cast<Size>(i)] != expected) { ok = false; }
        }
        if (!ok) { ++failures; }
    }'''

    uri_checks = r'''
    for (const UriVector& v : kUriVectors)
    {
        UriBuilder b(v.uri);
        const bool ok = b.Scheme() == v.scheme && b.Host() == v.host && b.Port() == v.port
                     && b.Path() == v.path && b.Query() == v.query && b.Fragment() == v.fragment
                     && b.UserName() == v.user && b.Password() == v.password;
        if (!ok) { ++failures; }
        UriBuilder again(b.ToString().CStr());
        if (again.Scheme() != b.Scheme() || again.Host() != b.Host() || again.Port() != b.Port()
            || again.Path() != b.Path() || again.Query() != b.Query()
            || again.Fragment() != b.Fragment() || again.UserName() != b.UserName()
            || again.Password() != b.Password()) { ++failures; }
    }'''

    header_checks = r'''
    for (const Vector& v : kVectors) { if (!CheckHeader(v)) { ++failures; } }'''

    # 流式 / 长盐回归：分块 GetBytes 拼接 == 一次性派生；旧门面不再截断长盐
    stream_checks = r'''
    {
        Byte salt[300];
        for (Size i = 0; i < sizeof(salt); ++i) { salt[i] = static_cast<Byte>(i * 7 + 3); }
        const char* password = "correct horse battery staple";
        for (int a = 0; a < 7; ++a)
        {
            const HashAlgorithmName alg = kAlgorithms[a];
            const auto expected = Rfc2898DeriveBytes::Pbkdf2(
                password, 28, salt, sizeof(salt), 7, alg, 137);
            Rfc2898DeriveBytes kdf(password, salt, sizeof(salt), 7, alg);
            Collections::List<Byte> joined;
            const Size chunks[] = {1, 13, 2, 31, 7, 64, 19};
            for (Size c : chunks)
            {
                const auto part = kdf.GetBytes(c);
                for (Size i = 0; i < part.Count(); ++i) { joined.PushBack(part[i]); }
            }
            if (joined.Count() != expected.Count()) { ++failures; }
            else for (Size i = 0; i < expected.Count(); ++i)
            { if (joined[i] != expected[i]) { ++failures; break; } }
            kdf.Reset();
            const auto prefix = kdf.GetBytes(20);
            for (Size i = 0; i < prefix.Count(); ++i)
            { if (prefix[i] != expected[i]) { ++failures; break; } }
        }
        Byte legacy[32], generic[32];
        Pbkdf2::Derive(password, 28, salt, sizeof(salt), 3, legacy, sizeof(legacy));
        Pbkdf2Core<Sha256>::Derive(password, 28, salt, sizeof(salt), 3, generic, sizeof(generic));
        for (Size i = 0; i < 32; ++i)
        { if (legacy[i] != generic[i]) { ++failures; break; } }
    }'''

    source = (CPP_HEADER
              .replace('__BLOBS__', '\n'.join(blobs))
              .replace('__PBKDF2_CHECKS__', pb_checks)
              .replace('__URI_CHECKS__', uri_checks)
              .replace('__HEADER_CHECKS__', header_checks)
              .replace('__STREAM_CHECKS__', stream_checks)
              .replace('__PBKDF2_COUNT__', str(len(pb)))
              .replace('__URI_COUNT__', str(len(uri)))
              .replace('__HEADER_COUNT__', str(header_count)))
    with open(output, 'w', encoding='utf-8') as stream:
        stream.write(source)

    print('generated pbkdf2=%d uri=%d headers=%d vectors -> %s'
          % (len(pb), len(uri), header_count, output))
    print('compile: clang++ -std=c++20 -O2 -I. build/NetworkApiOracleTests.cpp '
          '-o build/NetworkApiOracle.exe')
    print('run:     ./build/NetworkApiOracle.exe')
    return 0


if __name__ == '__main__':
    sys.exit(main())
