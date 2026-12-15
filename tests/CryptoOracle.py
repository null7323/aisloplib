# -*- coding: utf-8 -*-
"""
ASL 密码学类型的外部差分预言机。

用法（在项目根目录执行）::

    python tests/CryptoOracle.py                  # 生成 build/CryptoOracleTests.cpp
    clang++ -std=c++20 -O2 -I. build/CryptoOracleTests.cpp -o build/CryptoOracle.exe
    ./build/CryptoOracle.exe

两组向量都来自独立实现，不是"自己和自己比"：

  * SHA-3 / SHAKE：Python 标准库 hashlib（FIPS 202 的成熟实现），
    覆盖空消息、rate 边界（72/104/136/144/168 字节附近）、随机消息、
    分块 Update、SHAKE 跨多个 rate 块的多次 Squeeze。
  * ChaCha20-Poly1305：纯 Python 参考实现（RFC 8439 的 ChaCha20 块函数 +
    Poly1305 大整数模 2^130-5），随机 key/nonce，明文与 AAD 长度覆盖
    0/1/15/16/17/31/32/63/64/65/127/128/129/255/300 等边界。

另外 RFC 8439 §2.5.2 / §2.8.2 的官方向量已直接固化在 ASL_Tests.cpp 里。
"""

from __future__ import annotations

import hashlib
import os
import random
import struct

# ---------------------------------------------------------------------------
# SHA-3 / SHAKE 向量
# ---------------------------------------------------------------------------
SHA3_ALGOS = ['sha3_224', 'sha3_256', 'sha3_384', 'sha3_512', 'shake_128', 'shake_256']
SHA3_FUNCS = {
    'sha3_224': lambda m, n: hashlib.sha3_224(m).digest(),
    'sha3_256': lambda m, n: hashlib.sha3_256(m).digest(),
    'sha3_384': lambda m, n: hashlib.sha3_384(m).digest(),
    'sha3_512': lambda m, n: hashlib.sha3_512(m).digest(),
    'shake_128': lambda m, n: hashlib.shake_128(m).digest(n),
    'shake_256': lambda m, n: hashlib.shake_256(m).digest(n),
}
SHA3_FIXED = {'sha3_224': 28, 'sha3_256': 32, 'sha3_384': 48, 'sha3_512': 64}


def sha3_messages():
    random.seed(0xC0FFEE)
    messages = [b'', b'abc', b'a', b'The quick brown fox jumps over the lazy dog']
    for n in [1, 7, 31, 63, 71, 72, 103, 104, 135, 136, 137, 143, 144,
              167, 168, 169, 199, 200, 255, 256, 511, 1000]:
        messages.append(bytes((i * 37 + 11) & 0xFF for i in range(n)))
    for _ in range(12):
        messages.append(bytes(random.randrange(256) for _ in range(random.randint(0, 400))))
    return messages


def emit_sha3(lines, vectors):
    for idx, message in enumerate(sha3_messages()):
        name = 'kShaMsg%d' % idx
        lines.append('static const unsigned char %s[] = {%s};'
                     % (name, ','.join(str(b) for b in (message or b'\x00'))))
        for algo in SHA3_ALGOS:
            lengths = ([SHA3_FIXED[algo]] if algo in SHA3_FIXED
                       else [1, 16, 32, 64, 100, 167, 168, 169, 200, 300])
            for out_len in lengths:
                expected = SHA3_FUNCS[algo](message, out_len).hex()
                vectors.append((SHA3_ALGOS.index(algo), name,
                                0 if not message else len(message), out_len, expected))


# ---------------------------------------------------------------------------
# ChaCha20-Poly1305 参考实现（纯 Python，独立于 C++）
# ---------------------------------------------------------------------------
MASK = 0xFFFFFFFF


def rotate_left(value, bits):
    return ((value << bits) & MASK) | (value >> (32 - bits))


def quarter_round(state, a, b, c, d):
    state[a] = (state[a] + state[b]) & MASK
    state[d] ^= state[a]
    state[d] = rotate_left(state[d], 16)
    state[c] = (state[c] + state[d]) & MASK
    state[b] ^= state[c]
    state[b] = rotate_left(state[b], 12)
    state[a] = (state[a] + state[b]) & MASK
    state[d] ^= state[a]
    state[d] = rotate_left(state[d], 8)
    state[c] = (state[c] + state[d]) & MASK
    state[b] ^= state[c]
    state[b] = rotate_left(state[b], 7)


def chacha20_block(key, counter, nonce):
    state = [0x61707865, 0x3320646E, 0x79622D32, 0x6B206574]
    state += list(struct.unpack('<8I', key))
    state += [counter] + list(struct.unpack('<3I', nonce))
    working = state[:]
    for _ in range(10):
        quarter_round(working, 0, 4, 8, 12)
        quarter_round(working, 1, 5, 9, 13)
        quarter_round(working, 2, 6, 10, 14)
        quarter_round(working, 3, 7, 11, 15)
        quarter_round(working, 0, 5, 10, 15)
        quarter_round(working, 1, 6, 11, 12)
        quarter_round(working, 2, 7, 8, 13)
        quarter_round(working, 3, 4, 9, 14)
    return struct.pack('<16I', *[(working[i] + state[i]) & MASK for i in range(16)])


def chacha20_keystream(key, nonce, start, length):
    output = b''
    counter = start
    while len(output) < length:
        output += chacha20_block(key, counter, nonce)
        counter += 1
    return output[:length]


def poly1305(key, message):
    r = int.from_bytes(key[:16], 'little') & 0x0FFFFFFC0FFFFFFC0FFFFFFC0FFFFFFF
    s = int.from_bytes(key[16:], 'little')
    prime = (1 << 130) - 5
    accumulator = 0
    for offset in range(0, len(message), 16):
        chunk = message[offset:offset + 16] + b'\x01'
        accumulator = ((accumulator + int.from_bytes(chunk, 'little')) * r) % prime
    return ((accumulator + s) & ((1 << 128) - 1)).to_bytes(16, 'little')


def pad16(length):
    return b'\x00' * ((16 - (length % 16)) % 16)


def aead_encrypt(key, nonce, plaintext, aad):
    one_time_key = chacha20_keystream(key, nonce, 0, 32)
    stream = chacha20_keystream(key, nonce, 1, len(plaintext))
    ciphertext = bytes(a ^ b for a, b in zip(plaintext, stream))
    mac_input = (aad + pad16(len(aad)) + ciphertext + pad16(len(ciphertext))
                 + struct.pack('<QQ', len(aad), len(ciphertext)))
    return ciphertext, poly1305(one_time_key, mac_input)


def emit_aead(lines, cases):
    random.seed(0xA11CE)
    for index, (plaintext_len, aad_len) in enumerate(
            [(plen, alen)
             for plen in [0, 1, 15, 16, 17, 31, 32, 63, 64, 65, 127, 128, 129, 255, 300]
             for alen in [0, 1, 15, 16, 17, 33]]):
        key = bytes(random.randrange(256) for _ in range(32))
        nonce = bytes(random.randrange(256) for _ in range(12))
        plaintext = bytes(random.randrange(256) for _ in range(plaintext_len))
        aad = bytes(random.randrange(256) for _ in range(aad_len))
        ciphertext, tag = aead_encrypt(key, nonce, plaintext, aad)
        for name, blob in [('Key', key), ('Nonce', nonce), ('Pt', plaintext),
                           ('Aad', aad), ('Ct', ciphertext), ('Tag', tag)]:
            data = blob or b'\x00'
            lines.append('static const unsigned char kAead%d%s[] = {%s};'
                         % (index, name, ','.join(str(b) for b in data)))
        cases.append((index, plaintext_len, aad_len))


CPP = r'''// 由 tests/CryptoOracle.py 生成，请勿手工编辑。
#include "ASL/Cryptography/Sha3.h"
#include "ASL/Cryptography/ChaCha20Poly1305.h"
#include <cstdio>
using namespace ASL;

struct Sha3Vector
{
    int algo;
    const unsigned char* data;
    unsigned long long length;
    unsigned long long outLen;
    const char* expected;
};

struct AeadCase
{
    const unsigned char* key;
    const unsigned char* nonce;
    const unsigned char* pt;
    unsigned long long ptLen;
    const unsigned char* aad;
    unsigned long long aadLen;
    const unsigned char* ct;
    const unsigned char* tag;
};

__BLOBS__

__ARRAYS__

static int HexDigit(char c)
{ return c >= '0' && c <= '9' ? c - '0' : c - 'a' + 10; }

template <class Sponge>
static void RunSponge(const Sha3Vector& v, unsigned char* output)
{
    Sponge sponge;
    unsigned long long offset = 0;
    unsigned int step = 1;
    while (offset < v.length)
    {
        const unsigned int chunk = (step % 17) + 1;
        const unsigned long long take = (v.length - offset < chunk) ? v.length - offset : chunk;
        sponge.Update(v.data + offset, static_cast<Size>(take));
        offset += take;
        ++step;
    }
    unsigned long long done = 0;
    while (done < v.outLen)
    {
        const unsigned long long take = (v.outLen - done < 13) ? v.outLen - done : 13;
        sponge.Squeeze(output + done, static_cast<Size>(take));
        done += take;
    }
}

static bool BytesEqual(const unsigned char* a, const unsigned char* b, unsigned long long n)
{
    for (unsigned long long i = 0; i < n; ++i) if (a[i] != b[i]) return false;
    return true;
}

int main()
{
    int failures = 0;
    int sha3Count = 0;
    for (const Sha3Vector& v : kSha3Vectors)
    {
        Collections::List<unsigned char> output(static_cast<Size>(v.outLen));
        switch (v.algo)
        {
            case 0: RunSponge<Sha3_224>(v, output.Data()); break;
            case 1: RunSponge<Sha3_256>(v, output.Data()); break;
            case 2: RunSponge<Sha3_384>(v, output.Data()); break;
            case 3: RunSponge<Sha3_512>(v, output.Data()); break;
            case 4: RunSponge<Shake128>(v, output.Data()); break;
            default: RunSponge<Shake256>(v, output.Data()); break;
        }
        bool ok = true;
        for (unsigned long long i = 0; i < v.outLen; ++i)
        {
            const int expected = HexDigit(v.expected[i * 2]) * 16 + HexDigit(v.expected[i * 2 + 1]);
            if (output[static_cast<Size>(i)] != expected) { ok = false; break; }
        }
        if (!ok) ++failures;
        ++sha3Count;
    }

    int aeadCount = 0;
    for (const AeadCase& c : kAeadCases)
    {
        ChaCha20Poly1305 aead(c.key);
        Collections::List<Byte> ciphertext(static_cast<Size>(c.ptLen));
        Byte tag[16];
        aead.Encrypt(c.pt, static_cast<Size>(c.ptLen), c.nonce,
                     c.aad, static_cast<Size>(c.aadLen), ciphertext.Data(), tag);
        const bool cipherOk = c.ptLen == 0 || BytesEqual(ciphertext.Data(), c.ct, c.ptLen);
        const bool tagOk = BytesEqual(tag, c.tag, 16);
        Collections::List<Byte> plaintext(static_cast<Size>(c.ptLen));
        const bool decryptOk = aead.Decrypt(c.ct, static_cast<Size>(c.ptLen), c.nonce,
                                            c.aad, static_cast<Size>(c.aadLen), c.tag,
                                            plaintext.Data())
                               && (c.ptLen == 0 || BytesEqual(plaintext.Data(), c.pt, c.ptLen));
        if (!cipherOk || !tagOk || !decryptOk) ++failures;
        ++aeadCount;
    }

    std::printf("crypto oracle: sha3=%d aead=%d failures=%d\n", sha3Count, aeadCount, failures);
    return failures ? 1 : 0;
}
'''


def main():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    output = os.path.join(root, 'build', 'CryptoOracleTests.cpp')
    os.makedirs(os.path.dirname(output), exist_ok=True)

    blobs = []
    sha3_vectors = []
    aead_cases = []
    emit_sha3(blobs, sha3_vectors)
    emit_aead(blobs, aead_cases)

    arrays = ['static const Sha3Vector kSha3Vectors[] = {']
    for algo, name, length, out_len, expected in sha3_vectors:
        arrays.append('    { %d, %s, %dULL, %dULL, "%s" },'
                      % (algo, name, length, out_len, expected))
    arrays.append('};')
    arrays.append('static const AeadCase kAeadCases[] = {')
    for index, plaintext_len, aad_len in aead_cases:
        arrays.append('    { kAead%dKey, kAead%dNonce, kAead%dPt, %dULL, '
                      'kAead%dAad, %dULL, kAead%dCt, kAead%dTag },'
                      % (index, index, index, plaintext_len, index, aad_len, index, index))
    arrays.append('};')

    source = CPP.replace('__BLOBS__', '\n'.join(blobs)).replace('__ARRAYS__', '\n'.join(arrays))
    with open(output, 'w', encoding='utf-8') as stream:
        stream.write(source)

    print('generated sha3=%d aead=%d vectors -> %s'
          % (len(sha3_vectors), len(aead_cases), output))
    print('compile: clang++ -std=c++20 -O2 -I. build/CryptoOracleTests.cpp '
          '-o build/CryptoOracle.exe')
    print('run:     ./build/CryptoOracle.exe')


if __name__ == '__main__':
    main()
