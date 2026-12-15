// 由 tools/round151_oracle.py 生成，请勿手改。
// 真值来源：独立 Python 解析器/求值器/代码生成器 + 第 147 轮参考解释器。
// 重新生成：python tools/round151_oracle.py
#pragma once

namespace ASL::Test
{
    struct Rv32ExprCase final
    {
        const char* Name;
        const char* Source;
        int VariableCount;
        const char* Variables[9];
        unsigned int Values[8];
        int InstructionCount;
        unsigned int Instructions[64];
        unsigned int ExpectedResult;
    };

    struct Rv32ExprErrorCase final
    {
        const char* Name;
        const char* Source;
        int VariableCount;
        const char* Variables[9];
        int ExpectedError;
        unsigned int ExpectedColumn;
        int Capacity;
    };

    inline constexpr Rv32ExprCase Rv32ExprCases[] = {
        // precedence-add-mul
        {
            "precedence-add-mul", "1 + 2 * 3", 0, {  }, { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            6, { 0x00100293u, 0x00200313u, 0x00300393u, 0x02730333u, 0x006282B3u, 0x00028513u }, 0x00000007u
        },
        // precedence-paren
        {
            "precedence-paren", "(1 + 2) * 3", 0, {  }, { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            6, { 0x00100293u, 0x00200313u, 0x006282B3u, 0x00300313u, 0x026282B3u, 0x00028513u }, 0x00000009u
        },
        // bit-precedence
        {
            "bit-precedence", "1 | 2 ^ 3 & 4", 0, {  }, { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            8, { 0x00100293u, 0x00200313u, 0x00300393u, 0x00400413u, 0x0083F3B3u, 0x00734333u, 0x0062E2B3u, 0x00028513u }, 0x00000003u
        },
        // const-12bit-max
        {
            "const-12bit-max", "0x7FF", 0, {  }, { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            2, { 0x7FF00293u, 0x00028513u }, 0x000007FFu
        },
        // const-12bit-over
        {
            "const-12bit-over", "0x800", 0, {  }, { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            3, { 0x000012B7u, 0x80028293u, 0x00028513u }, 0x00000800u
        },
        // const-signed-12-min
        {
            "const-signed-12-min", "0xFFFFF800", 0, {  }, { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            2, { 0x80000293u, 0x00028513u }, 0xFFFFF800u
        },
        // const-signed-12-under
        {
            "const-signed-12-under", "0xFFFFF7FF", 0, {  }, { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            3, { 0xFFFFF2B7u, 0x7FF28293u, 0x00028513u }, 0xFFFFF7FFu
        },
        // const-int31
        {
            "const-int31", "0x7FFFFFFF", 0, {  }, { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            3, { 0x800002B7u, 0xFFF28293u, 0x00028513u }, 0x7FFFFFFFu
        },
        // const-int-min
        {
            "const-int-min", "0x80000000", 0, {  }, { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            3, { 0x800002B7u, 0x00028293u, 0x00028513u }, 0x80000000u
        },
        // const-wrap-decimal
        {
            "const-wrap-decimal", "4294967296", 0, {  }, { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            2, { 0x00000293u, 0x00028513u }, 0x00000000u
        },
        // const-wrap-hex
        {
            "const-wrap-hex", "0x100000001", 0, {  }, { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            2, { 0x00100293u, 0x00028513u }, 0x00000001u
        },
        // neg-one
        {
            "neg-one", "-1", 0, {  }, { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            3, { 0x00100293u, 0x405002B3u, 0x00028513u }, 0xFFFFFFFFu
        },
        // shift-left-31
        {
            "shift-left-31", "1 << 31", 0, {  }, { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            4, { 0x00100293u, 0x01F00313u, 0x006292B3u, 0x00028513u }, 0x80000000u
        },
        // shift-logical-right
        {
            "shift-logical-right", "0x80000000 >> 31", 0, {  }, { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            5, { 0x800002B7u, 0x00028293u, 0x01F00313u, 0x0062D2B3u, 0x00028513u }, 0x00000001u
        },
        // shift-amount-mask
        {
            "shift-amount-mask", "1 << 32", 0, {  }, { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            4, { 0x00100293u, 0x02000313u, 0x006292B3u, 0x00028513u }, 0x00000001u
        },
        // divide-truncate
        {
            "divide-truncate", "7 / -2", 0, {  }, { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            5, { 0x00700293u, 0x00200313u, 0x40600333u, 0x0262C2B3u, 0x00028513u }, 0xFFFFFFFDu
        },
        // remainder-sign
        {
            "remainder-sign", "-7 % 3", 0, {  }, { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            5, { 0x00700293u, 0x405002B3u, 0x00300313u, 0x0262E2B3u, 0x00028513u }, 0xFFFFFFFFu
        },
        // divide-int-min
        {
            "divide-int-min", "-2147483648 / -1", 0, {  }, { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            7, { 0x800002B7u, 0x00028293u, 0x405002B3u, 0x00100313u, 0x40600333u, 0x0262C2B3u, 0x00028513u }, 0x80000000u
        },
        // remainder-int-min
        {
            "remainder-int-min", "-2147483648 % -1", 0, {  }, { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            7, { 0x800002B7u, 0x00028293u, 0x405002B3u, 0x00100313u, 0x40600333u, 0x0262E2B3u, 0x00028513u }, 0x00000000u
        },
        // divide-by-zero
        {
            "divide-by-zero", "5 / 0", 0, {  }, { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            4, { 0x00500293u, 0x00000313u, 0x0262C2B3u, 0x00028513u }, 0xFFFFFFFFu
        },
        // remainder-by-zero
        {
            "remainder-by-zero", "5 % 0", 0, {  }, { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            4, { 0x00500293u, 0x00000313u, 0x0262E2B3u, 0x00028513u }, 0x00000005u
        },
        // variables-basic
        {
            "variables-basic", "(a * b + c) % 1009", 3, { "a", "b", "c" }, { 0x00003039u, 0x00001A85u, 0x0000002Au, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            8, { 0x00090293u, 0x00098313u, 0x026282B3u, 0x000A0313u, 0x006282B3u, 0x3F100313u, 0x0262E2B3u, 0x00028513u }, 0x000002B1u
        },
        // variables-repeat
        {
            "variables-repeat", "(x + 1) * x", 1, { "x" }, { 0x00000007u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            6, { 0x00090293u, 0x00100313u, 0x006282B3u, 0x00090313u, 0x026282B3u, 0x00028513u }, 0x00000038u
        },
        // mixed-shift-or
        {
            "mixed-shift-or", "(u << 4) | (u >> 28)", 1, { "u" }, { 0xF0000001u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            8, { 0x00090293u, 0x00400313u, 0x006292B3u, 0x00090313u, 0x01C00393u, 0x00735333u, 0x0062E2B3u, 0x00028513u }, 0x0000001Fu
        },
        // mixed-xor-and
        {
            "mixed-xor-and", "(p ^ q) & 0xFFFF", 2, { "p", "q" }, { 0x12345678u, 0x0F0F0F0Fu, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            7, { 0x00090293u, 0x00098313u, 0x0062C2B3u, 0x00010337u, 0xFFF30313u, 0x0062F2B3u, 0x00028513u }, 0x00005977u
        },
        // random-00
        {
            "random-00", "(y % 763611500)", 5, { "foo", "x", "bar", "y", "a" }, { 0x6B8010A1u, 0x80000000u, 0x00000003u, 0x12784560u, 0x80000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            5, { 0x000A8293u, 0x2D83D337u, 0x96C30313u, 0x0262E2B3u, 0x00028513u }, 0x12784560u
        },
        // random-01
        {
            "random-01", "(0xB5FC5D36 & n7)", 3, { "y", "bar", "n7" }, { 0xA5D2F552u, 0xA9E20161u, 0x00010000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            5, { 0xB5FC62B7u, 0xD3628293u, 0x000A0313u, 0x0062F2B3u, 0x00028513u }, 0x00000000u
        },
        // random-02
        {
            "random-02", "2047", 0, {  }, { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            2, { 0x7FF00293u, 0x00028513u }, 0x000007FFu
        },
        // random-03
        {
            "random-03", "(0xFFF - c)", 1, { "c" }, { 0x0000001Fu, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            5, { 0x000012B7u, 0xFFF28293u, 0x00090313u, 0x406282B3u, 0x00028513u }, 0x00000FE0u
        },
        // random-04
        {
            "random-04", "(bar & ((n7 ^ n7) | 0x59EBB3DE))", 3, { "n7", "value", "bar" }, { 0x00000001u, 0xBABD3EE1u, 0x945CB59Fu, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            9, { 0x000A0293u, 0x00090313u, 0x00090393u, 0x00734333u, 0x59EBB3B7u, 0x3DE38393u, 0x00736333u, 0x0062F2B3u, 0x00028513u }, 0x1048B19Eu
        },
        // random-05
        {
            "random-05", "(0xAAAAAAAA / 0xC9D93E66)", 4, { "foo", "value", "bar", "long_name" }, { 0xE92864CBu, 0x0D42AA90u, 0xAAAAAAAAu, 0x00000002u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            6, { 0xAAAAB2B7u, 0xAAA28293u, 0xC9D94337u, 0xE6630313u, 0x0262C2B3u, 0x00028513u }, 0x00000001u
        },
        // random-06
        {
            "random-06", "(((305419896 / (0x8D9E0051 / 2047)) << ((y | 0x1F) >> (0xFFFFFFFE - -2048))) % 1926030686)", 3, { "y", "x", "z9" }, { 0xFFFFFFFFu, 0xE7C129F7u, 0x00000002u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            21, { 0x123452B7u, 0x67828293u, 0x8D9E0337u, 0x05130313u, 0x7FF00393u, 0x02734333u, 0x0262C2B3u, 0x00090313u, 0x01F00393u, 0x00736333u, 0xFFE00393u, 0x00001437u, 0x80040413u, 0x40800433u, 0x408383B3u, 0x00735333u, 0x006292B3u, 0x72CCE337u, 0x55E30313u, 0x0262E2B3u, 0x00028513u }, 0xFFFFF5D8u
        },
        // random-07
        {
            "random-07", "0x7FFFF7FF", 0, {  }, { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            3, { 0x7FFFF2B7u, 0x7FF28293u, 0x00028513u }, 0x7FFFF7FFu
        },
        // random-08
        {
            "random-08", "_t0", 1, { "_t0" }, { 0x80000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            2, { 0x00090293u, 0x00028513u }, 0x80000000u
        },
        // random-09
        {
            "random-09", "(y - ((y << 0x1053AAC1) + (0x55555555 ^ 2147481600)))", 8, { "value", "_t0", "b", "a", "n7", "y", "bar", "c" }, { 0xFFFF0000u, 0x00000020u, 0xAB97B833u, 0xFFFFFFFFu, 0xAAAAAAAAu, 0x73F4C396u, 0xFFFFFFFEu, 0xEF2688B5u },
            13, { 0x000B8293u, 0x000B8313u, 0x1053B3B7u, 0xAC138393u, 0x00731333u, 0x555553B7u, 0x55538393u, 0x80000437u, 0x80040413u, 0x0083C3B3u, 0x00730333u, 0x406282B3u, 0x00028513u }, 0x61608F15u
        },
        // random-10
        {
            "random-10", "((((0x7FFFFFFF % _t0) | (y & value)) | (435263849 / 0x0)) - 0x7FFFF7FF)", 8, { "a", "bar", "z9", "n7", "b", "value", "_t0", "y" }, { 0x00000002u, 0xFFFFFFFFu, 0x00000007u, 0x00010000u, 0x96C40AC3u, 0xFFFF0000u, 0x095CF5EDu, 0x28A7456Eu },
            17, { 0x800002B7u, 0xFFF28293u, 0x000C0313u, 0x0262E2B3u, 0x000C8313u, 0x000B8393u, 0x00737333u, 0x0062E2B3u, 0x19F1A337u, 0x96930313u, 0x00000393u, 0x02734333u, 0x0062E2B3u, 0x7FFFF337u, 0x7FF30313u, 0x406282B3u, 0x00028513u }, 0x80000800u
        },
        // random-11
        {
            "random-11", "(0x3D9076CA / 4294901760)", 1, { "c" }, { 0xBE46568Bu, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            6, { 0x3D9072B7u, 0x6CA28293u, 0xFFFF0337u, 0x00030313u, 0x0262C2B3u, 0x00028513u }, 0xFFFFC270u
        },
        // random-12
        {
            "random-12", "((4097738890 * foo) << (x % foo))", 4, { "b", "x", "foo", "long_name" }, { 0x00000000u, 0xAAAAAAAAu, 0x757A93CAu, 0xA71826F2u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            9, { 0xF43E92B7u, 0x88A28293u, 0x000A0313u, 0x026282B3u, 0x00098313u, 0x000A0393u, 0x02736333u, 0x006292B3u, 0x00028513u }, 0x0BEB9000u
        },
        // random-13
        {
            "random-13", "(n7 ^ x)", 7, { "y", "_t0", "n7", "a", "c", "x", "b" }, { 0x00000000u, 0xFFFFFFFEu, 0x3EAE162Fu, 0xDAF3F134u, 0x00000001u, 0x84DBE159u, 0x949AD20Au, 0x00000000u },
            4, { 0x000A0293u, 0x000B8313u, 0x0062C2B3u, 0x00028513u }, 0xBA75F776u
        },
        // random-14
        {
            "random-14", "((((-2147483647 / -0xCAA767A3) + (2676218478 & 0xFA794AE)) + ((4294965248 << 2147483647) >> (0x800 & -4294965247))) ^ (((-3368207304 * 0x7008E10D) >> (4294965247 + 0x800)) / ((-0xFFFFFFFF >> 0x1F) / (0xD2B0022A - 0xFA16ACFB))))", 0, {  }, { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            50, { 0x800002B7u, 0xFFF28293u, 0x405002B3u, 0xCAA76337u, 0x7A330313u, 0x40600333u, 0x0262C2B3u, 0x9F83E337u, 0xA6E30313u, 0x0FA793B7u, 0x4AE38393u, 0x00737333u, 0x006282B3u, 0x80000313u, 0x800003B7u, 0xFFF38393u, 0x00731333u, 0x000013B7u, 0x80038393u, 0xFFFFF437u, 0x7FF40413u, 0x40800433u, 0x0083F3B3u, 0x00735333u, 0x006282B3u, 0xC8C2C337u, 0x3C830313u, 0x40600333u, 0x7008E3B7u, 0x10D38393u, 0x02730333u, 0xFFFFF3B7u, 0x7FF38393u, 0x00001437u, 0x80040413u, 0x008383B3u, 0x00735333u, 0xFFF00393u, 0x407003B3u, 0x01F00413u, 0x0083D3B3u, 0xD2B00437u, 0x22A40413u, 0xFA16B4B7u, 0xCFB48493u, 0x40940433u, 0x0283C3B3u, 0x02734333u, 0x0062C2B3u, 0x00028513u }, 0xF07C6FD3u
        },
        // random-15
        {
            "random-15", "(((0xAAAAAAAA * long_name) + (0x9FD231A0 - 0x7FFFF800)) >> (3 - -((-2499355905 % 0x27975511))))", 2, { "long_name", "y" }, { 0xE811EED3u, 0x00000001u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            21, { 0xAAAAB2B7u, 0xAAA28293u, 0x00090313u, 0x026282B3u, 0x9FD23337u, 0x1A030313u, 0x800003B7u, 0x80038393u, 0x40730333u, 0x006282B3u, 0x00300313u, 0x94F923B7u, 0x50138393u, 0x407003B3u, 0x27975437u, 0x51140413u, 0x0283E3B3u, 0x407003B3u, 0x40730333u, 0x0062D2B3u, 0x00028513u }, 0xDA70EFBEu
        },
        // random-16
        {
            "random-16", "((502399091 & (0x332E6A84 * bar)) - ((bar + 0x9BF12807) - (2147483648 / -3484976474)))", 4, { "bar", "c", "long_name", "b" }, { 0x00A038B0u, 0x00000002u, 0x00010000u, 0x00000007u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            20, { 0x1DF202B7u, 0x07328293u, 0x332E7337u, 0xA8430313u, 0x00090393u, 0x02730333u, 0x0062F2B3u, 0x00090313u, 0x9BF133B7u, 0x80738393u, 0x00730333u, 0x800003B7u, 0x00038393u, 0xCFB88437u, 0x55A40413u, 0x40800433u, 0x0283C3B3u, 0x40730333u, 0x406282B3u, 0x00028513u }, 0x6D209F87u
        },
        // random-17
        {
            "random-17", "((1830957715 / -4294967294) / b)", 6, { "n7", "_t0", "b", "a", "bar", "x" }, { 0x7A1E239Du, 0x00000000u, 0x00000020u, 0x00000000u, 0x00000007u, 0xFFFF0000u, 0x00000000u, 0x00000000u },
            8, { 0x6D2232B7u, 0x29328293u, 0xFFE00313u, 0x40600333u, 0x0262C2B3u, 0x000A0313u, 0x0262C2B3u, 0x00028513u }, 0x01B488CAu
        },
        // random-18
        {
            "random-18", "((((0xA4882799 & 4095) ^ (-0x7EA5C4CA * value)) * ((4084667373 & a) / (z9 << n7))) + 0x4909D17D)", 8, { "value", "_t0", "b", "z9", "x", "a", "n7", "bar" }, { 0xFFFFFFFEu, 0x00000001u, 0xAAAAAAAAu, 0x9BCE1959u, 0xF6224142u, 0x983F9A9Au, 0x7143EBCAu, 0xAAAAAAAAu },
            24, { 0xA48822B7u, 0x79928293u, 0x00001337u, 0xFFF30313u, 0x0062F2B3u, 0x7EA5C337u, 0x4CA30313u, 0x40600333u, 0x00090393u, 0x02730333u, 0x0062C2B3u, 0xF3771337u, 0x3ED30313u, 0x000B8393u, 0x00737333u, 0x000A8393u, 0x000C0413u, 0x008393B3u, 0x02734333u, 0x026282B3u, 0x4909D337u, 0x17D30313u, 0x006282B3u, 0x00028513u }, 0x4BBE4370u
        },
        // random-19
        {
            "random-19", "(0x0 | 1232897073)", 0, {  }, { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            5, { 0x00000293u, 0x497C8337u, 0x43130313u, 0x0062E2B3u, 0x00028513u }, 0x497C8431u
        },
        // random-20
        {
            "random-20", "((x - x) - (-1431655765 << 0x3))", 2, { "n7", "x" }, { 0x2B59C9C5u, 0x7FFFFFFFu, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            10, { 0x00098293u, 0x00098313u, 0x406282B3u, 0x55555337u, 0x55530313u, 0x40600333u, 0x00300393u, 0x00731333u, 0x406282B3u, 0x00028513u }, 0xAAAAAAA8u
        },
        // random-21
        {
            "random-21", "long_name", 8, { "x", "value", "bar", "long_name", "_t0", "z9", "a", "c" }, { 0xE9224E0Au, 0x55555555u, 0xF1B46B3Fu, 0x00000007u, 0x00000007u, 0xFFFFFFFEu, 0xFE275594u, 0xA1E89E2Bu },
            2, { 0x000A8293u, 0x00028513u }, 0x00000007u
        },
        // random-22
        {
            "random-22", "0x12345678", 7, { "b", "y", "value", "c", "bar", "z9", "x" }, { 0x0AFF1867u, 0x09B6A545u, 0x9565D6A9u, 0x00010000u, 0x2A5CCF77u, 0xB8A6CBEDu, 0x80000000u, 0x00000000u },
            3, { 0x123452B7u, 0x67828293u, 0x00028513u }, 0x12345678u
        },
        // random-23
        {
            "random-23", "(z9 ^ -((((3 % 3713678570) * (0xA876BD76 ^ value)) / 4095)))", 8, { "z9", "x", "y", "value", "long_name", "b", "a", "n7" }, { 0x00010000u, 0x52353943u, 0x16F0E5DCu, 0x00000000u, 0x00000020u, 0xEF60D493u, 0x00000000u, 0x00000003u },
            16, { 0x00090293u, 0x00300313u, 0xDD5A43B7u, 0xCEA38393u, 0x02736333u, 0xA876C3B7u, 0xD7638393u, 0x000A8413u, 0x0083C3B3u, 0x02730333u, 0x000013B7u, 0xFFF38393u, 0x02734333u, 0x40600333u, 0x0062C2B3u, 0x00028513u }, 0x000169C3u
        },
        // random-24
        {
            "random-24", "-(((((2147481599 >> _t0) * (0x12E42731 * 0x7C43B1C2)) % (c % (2 * _t0))) | (((b >> n7) << (c << n7)) * 0x3)))", 5, { "n7", "b", "value", "c", "_t0" }, { 0x00000020u, 0x0BE44AEFu, 0xA5F4EE99u, 0x6C021658u, 0x56072142u, 0x00000000u, 0x00000000u, 0x00000000u },
            28, { 0x7FFFF2B7u, 0x7FF28293u, 0x000B0313u, 0x0062D2B3u, 0x12E42337u, 0x73130313u, 0x7C43B3B7u, 0x1C238393u, 0x02730333u, 0x026282B3u, 0x000A8313u, 0x00200393u, 0x000B0413u, 0x028383B3u, 0x02736333u, 0x0262E2B3u, 0x00098313u, 0x00090393u, 0x00735333u, 0x000A8393u, 0x00090413u, 0x008393B3u, 0x00731333u, 0x00300393u, 0x02730333u, 0x0062E2B3u, 0x405002B3u, 0x00028513u }, 0x10B874B2u
        },
        // random-25
        {
            "random-25", "-(((_t0 + (_t0 | x)) * ((x | 32) & (-0xDE8504DC + 1999934676))))", 7, { "z9", "x", "value", "y", "bar", "n7", "_t0" }, { 0xDB2564A5u, 0x00000007u, 0xA035FC2Cu, 0xFFFF0000u, 0x7FFFFFFFu, 0x065E130Au, 0x00000002u, 0x00000000u },
            18, { 0x000C0293u, 0x000C0313u, 0x00098393u, 0x00736333u, 0x006282B3u, 0x00098313u, 0x02000393u, 0x00736333u, 0xDE8503B7u, 0x4DC38393u, 0x407003B3u, 0x77349437u, 0x4D440413u, 0x008383B3u, 0x00737333u, 0x026282B3u, 0x405002B3u, 0x00028513u }, 0xFFFFFEE0u
        },
        // random-26
        {
            "random-26", "-((z9 / -0xCDB808))", 3, { "z9", "bar", "n7" }, { 0x80000000u, 0x6215F03Au, 0xDB042281u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            7, { 0x00090293u, 0x00CDC337u, 0x80830313u, 0x40600333u, 0x0262C2B3u, 0x405002B3u, 0x00028513u }, 0xFFFFFF61u
        },
        // random-27
        {
            "random-27", "1431655765", 0, {  }, { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            3, { 0x555552B7u, 0x55528293u, 0x00028513u }, 0x55555555u
        },
        // random-28
        {
            "random-28", "((99447649 | 31) % (0x9354125B * 4294901760))", 3, { "y", "foo", "long_name" }, { 0x7FFFFFFFu, 0x60C922ABu, 0x29688113u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            11, { 0x05ED72B7u, 0x36128293u, 0x01F00313u, 0x0062E2B3u, 0x93541337u, 0x25B30313u, 0xFFFF03B7u, 0x00038393u, 0x02730333u, 0x0262E2B3u, 0x00028513u }, 0x05ED737Fu
        },
        // random-29
        {
            "random-29", "(value | 1631274703)", 4, { "x", "c", "b", "value" }, { 0x00000000u, 0x7FFFFFFFu, 0x0000001Fu, 0x00459544u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            5, { 0x000A8293u, 0x613B4337u, 0x6CF30313u, 0x0062E2B3u, 0x00028513u }, 0x617FD7CFu
        },
        // random-30
        {
            "random-30", "0xAAAAAAAA", 0, {  }, { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            3, { 0xAAAAB2B7u, 0xAAA28293u, 0x00028513u }, 0xAAAAAAAAu
        },
        // random-31
        {
            "random-31", "(-((-4294965247 ^ a)) - 0x10000)", 2, { "a", "value" }, { 0x55555555u, 0xF6004338u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            10, { 0xFFFFF2B7u, 0x7FF28293u, 0x405002B3u, 0x00090313u, 0x0062C2B3u, 0x405002B3u, 0x00010337u, 0x00030313u, 0x406282B3u, 0x00028513u }, 0xAAA9A2ACu
        },
        // random-32
        {
            "random-32", "b", 2, { "b", "y" }, { 0x00000020u, 0xAAAAAAAAu, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            2, { 0x00090293u, 0x00028513u }, 0x00000020u
        },
        // random-33
        {
            "random-33", "n7", 2, { "c", "n7" }, { 0x0000001Fu, 0x70E40A11u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            2, { 0x00098293u, 0x00028513u }, 0x70E40A11u
        },
        // random-34
        {
            "random-34", "(0xFFFFF7FF ^ 0xFC2CA3C6)", 0, {  }, { 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            6, { 0xFFFFF2B7u, 0x7FF28293u, 0xFC2CA337u, 0x3C630313u, 0x0062C2B3u, 0x00028513u }, 0x03D35439u
        },
        // random-35
        {
            "random-35", "0xFFFFFFFE", 5, { "b", "c", "_t0", "x", "z9" }, { 0x80000000u, 0x950C5C61u, 0x00010000u, 0x3ED3592Bu, 0xB992839Au, 0x00000000u, 0x00000000u, 0x00000000u },
            2, { 0xFFE00293u, 0x00028513u }, 0xFFFFFFFEu
        },
        // random-36
        {
            "random-36", "a", 5, { "x", "c", "value", "a", "y" }, { 0xCC85955Du, 0x80000000u, 0xFFFF0000u, 0x55555555u, 0xC21095E5u, 0x00000000u, 0x00000000u, 0x00000000u },
            2, { 0x000A8293u, 0x00028513u }, 0x55555555u
        },
        // random-37
        {
            "random-37", "1005509301", 5, { "long_name", "x", "a", "bar", "_t0" }, { 0x00000007u, 0x00000020u, 0xC9FF4A02u, 0xB9D717E6u, 0x1752D0ACu, 0x00000000u, 0x00000000u, 0x00000000u },
            3, { 0x3BEEE2B7u, 0xAB528293u, 0x00028513u }, 0x3BEEDAB5u
        },
        // random-38
        {
            "random-38", "((_t0 << 0x4AA76327) | ((-1431655765 & z9) * foo))", 7, { "c", "long_name", "bar", "_t0", "foo", "z9", "a" }, { 0x00010000u, 0x091F6B20u, 0x00000000u, 0x1D71B241u, 0x3019395Eu, 0xC2EB1DE8u, 0x74C9F4ABu, 0x00000000u },
            13, { 0x000A8293u, 0x4AA76337u, 0x32730313u, 0x006292B3u, 0x55555337u, 0x55530313u, 0x40600333u, 0x000B8393u, 0x00737333u, 0x000B0393u, 0x02730333u, 0x0062E2B3u, 0x00028513u }, 0xBEDDB5B0u
        },
        // random-39
        {
            "random-39", "b", 1, { "b" }, { 0x55555555u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u },
            2, { 0x00090293u, 0x00028513u }, 0x55555555u
        },
    };

    inline constexpr Rv32ExprErrorCase Rv32ExprErrorCases[] = {
        // empty
        { "empty", "", 0, {  }, 1, 0u, 64 },
        // blank
        { "blank", "  \t\n", 0, {  }, 1, 0u, 64 },
        // bad-character-at
        { "bad-character-at", "1 @ 2", 0, {  }, 2, 3u, 64 },
        // bad-character-dollar
        { "bad-character-dollar", "7 $ 9", 0, {  }, 2, 3u, 64 },
        // unexpected-juxtapose
        { "unexpected-juxtapose", "1 2", 0, {  }, 3, 3u, 64 },
        // unexpected-leading-op
        { "unexpected-leading-op", "* 3", 0, {  }, 3, 1u, 64 },
        // unexpected-trailing-plus
        { "unexpected-trailing-plus", "1 +", 0, {  }, 3, 4u, 64 },
        // unexpected-empty-parens
        { "unexpected-empty-parens", "()", 0, {  }, 3, 2u, 64 },
        // unbalanced-missing-close
        { "unbalanced-missing-close", "(1 + 2", 0, {  }, 4, 7u, 64 },
        // unbalanced-extra-close
        { "unbalanced-extra-close", "1 + 2)", 0, {  }, 4, 6u, 64 },
        // unbalanced-double-close
        { "unbalanced-double-close", "(1))", 0, {  }, 4, 4u, 64 },
        // unbalanced-nested
        { "unbalanced-nested", "((1)", 0, {  }, 4, 5u, 64 },
        // unknown-variable-head
        { "unknown-variable-head", "foo + 1", 1, { "x" }, 5, 1u, 64 },
        // unknown-variable-tail
        { "unknown-variable-tail", "x + bar", 1, { "x" }, 5, 5u, 64 },
        // too-many-variables
        { "too-many-variables", "1", 9, { "v0", "v1", "v2", "v3", "v4", "v5", "v6", "v7", "v8" }, 6, 0u, 64 },
        // too-deep-parens
        { "too-deep-parens", "((((((((((((((((((((((((((((((((((((((((1))))))))))))))))))))))))))))))))))))))))", 0, {  }, 7, 33u, 64 },
        // too-deep-unary
        { "too-deep-unary", "----------------------------------------1", 0, {  }, 7, 33u, 64 },
        // too-complex-pool
        { "too-complex-pool", "1+(2+(3+(4+(5+6))))", 0, {  }, 7, 15u, 64 },
        // output-empty
        { "output-empty", "1 + 2", 0, {  }, 8, 0u, 0 },
        // output-one-word
        { "output-one-word", "1 + 2", 0, {  }, 8, 0u, 1 },
        // bad-hex-digits
        { "bad-hex-digits", "0x + 1", 0, {  }, 3, 3u, 64 },
        // single-less
        { "single-less", "1 < 2", 0, {  }, 3, 3u, 64 },
        // trailing-open-paren
        { "trailing-open-paren", "1 (2)", 0, {  }, 3, 3u, 64 },
        // bad-character-in-parens
        { "bad-character-in-parens", "(1 @ 2)", 0, {  }, 2, 4u, 64 },
        // unexpected-unary-plus
        { "unexpected-unary-plus", "+1", 0, {  }, 3, 1u, 64 },
        // bad-character-dot
        { "bad-character-dot", "1.5", 0, {  }, 2, 2u, 64 },
    };
}  // namespace ASL::Test
