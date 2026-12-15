#!/usr/bin/env python3
"""第 334 批 Reed-Solomon 独立 oracle：GF(256) + 系统化编码。

与 C++ 实现无关，仅用于生成逐字节测试向量与自检 syndrome。
"""

EXP = [0] * 512
LOG = [0] * 256


def build_tables():
    value = 1
    for index in range(255):
        EXP[index] = value
        LOG[value] = index
        value <<= 1
        if value & 0x100:
            value ^= 0x11D
    for index in range(255, 512):
        EXP[index] = EXP[index - 255]
    LOG[0] = 0


def mul(a, b):
    if a == 0 or b == 0:
        return 0
    return EXP[LOG[a] + LOG[b]]


def power(a, exponent):
    if exponent == 0:
        return 1
    if a == 0:
        return 0
    return EXP[(LOG[a] * exponent) % 255]


def generator(parity):
    poly = [1]
    for root in range(parity):
        alpha = power(2, root)
        nxt = [0] * (len(poly) + 1)
        for index, coefficient in enumerate(poly):
            nxt[index] ^= coefficient
            nxt[index + 1] ^= mul(coefficient, alpha)
        poly = nxt
    return poly


def encode(data, parity):
    gen = generator(parity)
    work = list(data) + [0] * parity
    for index in range(len(data)):
        coefficient = work[index]
        if coefficient == 0:
            continue
        for position in range(parity + 1):
            work[index + position] ^= mul(gen[position], coefficient)
    return bytes(data) + bytes(work[len(data):])


def syndromes(codeword, parity):
    result = []
    for index in range(parity):
        point = power(2, index)
        value = 0
        for byte in codeword:
            value = mul(value, point) ^ byte
        result.append(value)
    return result


def main():
    build_tables()
    vectors = [
        (b"HELLO RS", 4),
        (b"Reed-Solomon", 8),
        (bytes(range(1, 13)), 4),
        (b"ASL", 2),
        (bytes([0x00, 0xFF, 0x55, 0xAA] * 5), 8),
    ]
    for data, parity in vectors:
        codeword = encode(data, parity)
        assert syndromes(codeword, parity) == [0] * parity
        print("data   =", data.hex())
        print("parity =", parity)
        print("code   =", codeword.hex())
        print()

    # 单错幅度自检：把第 3 个字节异或 0x5A 后 syndrome 应非零。
    data = b"HELLO RS"
    codeword = bytearray(encode(data, 4))
    codeword[3] ^= 0x5A
    print("corrupt3 =", bytes(codeword).hex())
    print("syndromes=", [hex(v) for v in syndromes(codeword, 4)])
    print("generator(4) =", generator(4))
    print("generator(8) =", generator(8))


if __name__ == "__main__":
    main()
