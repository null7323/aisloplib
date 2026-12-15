// 由 tools/round265_oracle.py 生成，请勿手改。
// 真值：逐用例手工推导预处理器输出（宏/条件/注释/续行/包含）。
// 重新生成：python tools/round265_oracle.py
#pragma once

namespace ASL::Test
{
    struct Round265Case final
    {
        const char* Name;
        const char* Source;
        const char* Expected;
        int ExpectOk;
    };

    inline constexpr Round265Case Round265Cases[] = {
        { "object", "#define N 42\nvalue = N;", "value = 42;\n", 1 },
        { "nested-object", "#define A B\n#define B 7\nx A", "x 7\n", 1 },
        { "function", "#define ADD(a,b) a+b\nsum = ADD(1,2);", "sum = 1+2;\n", 1 },
        { "nested-call", "#define INC(x) (x+1)\n#define TWICE(x) INC(INC(x))\nTWICE(3)", "((3+1)+1)\n", 1 },
        { "paren-args", "#define P(x,y) x-y\nP((1,2),3)", "(1,2)-3\n", 1 },
        { "no-expand-literals", "#define X 9\ns = \"X\"; // X\n/* X */ X\nc = 'X';", "s = \"X\"; // X\n/* X */ 9\nc = 'X';\n", 1 },
        { "ifdef", "#define F 1\n#ifdef F\nyes\n#else\nno\n#endif", "yes\n", 1 },
        { "ifndef", "#ifndef F\nfirst\n#endif\n#define F 1\n#ifndef F\nsecond\n#endif", "first\n", 1 },
        { "elif", "#define F 1\n#ifdef NOPE\na\n#elif defined(F)\nb\n#else\nc\n#endif", "b\n", 1 },
        { "expr", "#define A 1\n#if defined(A) && !defined(B) && (1 || 0)\nok\n#endif", "ok\n", 1 },
        { "defined-space", "#define A\n#if defined A\nok\n#endif", "ok\n", 1 },
        { "undef", "#define X 1\nX\n#undef X\nX", "1\nX\n", 1 },
        { "line-continuation", "#define LONG(a) a + \\\na\nLONG(2)", "2 + 2\n", 1 },
        { "empty-body", "#define E\nx E y", "x  y\n", 1 },
        { "include-define", "#include \"inc.h\"\nX", "5\n", 1 },
        { "include-body", "#include \"body.h\"\nY", "from include\n3\n", 1 },
        { "dead-branch-define", "#if 0\n#define HIDDEN 1\n#endif\nHIDDEN", "HIDDEN\n", 1 },
        { "nested-condition", "#if 1\n#ifdef NOPE\na\n#else\nb\n#endif\n#endif", "b\n", 1 },
        { "empty-source", "", "", 1 },
        { "unknown-directive", "#foo bar\nx", "", 0 },
        { "unterminated-if", "#if 1\nx", "", 0 },
        { "arg-count", "#define ADD(a,b) a+b\nADD(1)", "", 0 },
        { "recursive", "#define A A\nA", "", 0 },
        { "missing-include", "#include \"nope.h\"\nx", "", 0 },
        { "undef-missing-name", "#undef", "", 0 },
    };
}
