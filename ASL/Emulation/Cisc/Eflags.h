#pragma once

// ============================================================================
//  ASL/Emulation/Cisc/Eflags.h
//  x86 EFLAGS 标志计算：ZF/SF/CF/OF/AF/PF（32 位整数加减）
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  条件跳转、ADC/SBB、无符号/有符号比较都依赖标志位。标志计算中有多个经典
//  陷阱（OF 只看同号相加、AF 是半进位、PF 只看低字节且为偶校验），手写极易
//  出错。本文件提供纯函数式计算，可用 Python 位运算独立对拍。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * ZF：结果为 0；SF：结果最高位；
//  * CF：无符号溢出（加：结果 > 0xFFFFFFFF；减：被减数 < 减数）；
//  * OF：有符号溢出（加：同号相加得异号；减：异号相减得号变）；
//  * AF：低 4 位进位/借位；PF：低 8 位中 1 的个数为偶。
//
//  边界
//  --------------------------------------------------------------------------
//  所有输入按 32 位无符号处理；结果为 UInt32。
// ============================================================================

#include "../../Core/Types.h"

namespace ASL::Emulation::Cisc
{
    /// <summary>EFLAGS 六个算术标志。</summary>
    struct Eflags
    {
        /// <summary>零标志。</summary>
        bool ZF = false;
        /// <summary>符号标志。</summary>
        bool SF = false;
        /// <summary>进位/借位标志。</summary>
        bool CF = false;
        /// <summary>有符号溢出标志。</summary>
        bool OF = false;
        /// <summary>辅助进位标志。</summary>
        bool AF = false;
        /// <summary>奇偶标志（低字节偶校验）。</summary>
        bool PF = false;
    };

    /// <summary>EFLAGS 计算器。</summary>
    class EflagsCalculator final
    {
    private:
        /// <summary>计算 ZF/SF/PF（加减通用）。</summary>
        /// <param name="result">结果。</param>
        /// <returns>三个标志。</returns>
        [[nodiscard]] static Eflags CommonFlags(UInt32 result) noexcept
        {
            Eflags flags;
            flags.ZF = (result == 0);
            flags.SF = ((result >> 31) != 0);
            UInt32 lowByte = result & 0xffu;
            UInt32 parity = 0;
            while (lowByte != 0)
            {
                parity ^= 1u;
                lowByte &= lowByte - 1;
            }
            flags.PF = (parity == 0);   // 偶校验
            return flags;
        }

    public:
        /// <summary>构造 <c>EflagsCalculator</c>：按参数初始化实例。</summary>
        EflagsCalculator() = delete;

        /// <summary>加法标志。</summary>
        /// <param name="a">操作数 a。</param>
        /// <param name="b">操作数 b。</param>
        /// <param name="result">输出结果。</param>
        /// <returns>标志位。</returns>
        [[nodiscard]] static Eflags Add(UInt32 a, UInt32 b, UInt32& result) noexcept
        {
            result = a + b;
            Eflags flags = CommonFlags(result);
            flags.CF = (static_cast<UInt64>(a) + static_cast<UInt64>(b)) > 0xFFFFFFFFull;
            const bool signA = ((a >> 31) != 0);
            const bool signB = ((b >> 31) != 0);
            const bool signR = ((result >> 31) != 0);
            flags.OF = (signA == signB) && (signR != signA);
            flags.AF = ((a & 0xfu) + (b & 0xfu)) > 0xfu;
            return flags;
        }

        /// <summary>减法标志。</summary>
        /// <param name="a">被减数。</param>
        /// <param name="b">减数。</param>
        /// <param name="result">输出结果。</param>
        /// <returns>标志位。</returns>
        [[nodiscard]] static Eflags Sub(UInt32 a, UInt32 b, UInt32& result) noexcept
        {
            result = a - b;
            Eflags flags = CommonFlags(result);
            flags.CF = (a < b);
            const bool signA = ((a >> 31) != 0);
            const bool signB = ((b >> 31) != 0);
            const bool signR = ((result >> 31) != 0);
            flags.OF = (signA != signB) && (signR != signA);
            flags.AF = (a & 0xfu) < (b & 0xfu);
            return flags;
        }
    };
}  // namespace ASL::Emulation::Cisc
