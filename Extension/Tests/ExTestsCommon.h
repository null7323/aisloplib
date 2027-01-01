#pragma once

// Extension 独立测试的共享声明（供主入口与各批次 TU 使用）。
#include "../../ASL/Core/Types.h"

#include <cmath>
#include <cstdio>
#include <vector>

namespace ExTests
{
    /// <summary>累计检查次数。</summary>
    extern int Checks;
    /// <summary>累计失败次数。</summary>
    extern int Failures;
    /// <summary>单个独立测试函数签名。</summary>
    using TestFn = void (*)();
    /// <summary>取得全部已注册测试函数。</summary>
    /// <returns>测试函数向量引用。</returns>
    std::vector<TestFn>& Registry();
    /// <summary>注册一个测试函数。</summary>
    /// <param name="fn">测试函数指针。</param>
    void Register(TestFn fn);
    /// <summary>记录一次断言结果。</summary>
    /// <param name="condition">断言条件。</param>
    /// <param name="expression">断言表达式文本。</param>
    /// <param name="file">源文件路径。</param>
    /// <param name="line">行号。</param>
    void Check(bool condition, const char* expression, const char* file, int line);
}

#define CHECK(expr, ...) ::ExTests::Check((expr), #expr, __FILE__, __LINE__)
#define EX_REGISTER(fn) \
    namespace { struct Reg_##fn { Reg_##fn() { ::ExTests::Register(&fn); } } reg_##fn; }
