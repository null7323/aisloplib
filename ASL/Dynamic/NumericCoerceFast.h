// ============================================================================
//  ASL/Dynamic/NumericCoerceFast.h
//  动态数值强制转换：饱和截断、区间钳制与浮点转整数溢出检查
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  Variant 数值互转若直接 static_cast，会出现有符号/无符号越界环绕与
//  浮点到整数未定义行为。本文件把常见转换规则集中为纯算术函数：
//  UInt64→Int64 与 Int64→UInt64 饱和、Int64 加法溢出检测、Double→Int64
//  排除 NaN/Inf 与越界，保证动态类型强制转换路径可在无异常模式下安全使用。
// ============================================================================
#ifndef ASL_DYNAMIC_NUMERICCOERCEFAST_H
#define ASL_DYNAMIC_NUMERICCOERCEFAST_H

#include "../Core/Types.h"

namespace ASL::Dynamic
{
    /// <summary>动态数值饱和转换与溢出检测工具。</summary>
    class NumericCoerceFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NumericCoerceFast() = delete;

        /// <summary>把无符号 64 位值饱和转换为有符号 64 位。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>不超过 Int64 最大值时保持原值，否则返回 Int64 最大值。</returns>
        [[nodiscard]] static Int64 ToInt64Saturated(UInt64 value) noexcept
        {
            const UInt64 limit = 9223372036854775807ull;
            return value > limit ? static_cast<Int64>(limit)
                                 : static_cast<Int64>(value);
        }

        /// <summary>把有符号 64 位值饱和转换为无符号 64 位。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>负数返回 0，其余保持原值。</returns>
        [[nodiscard]] static UInt64 ToUInt64Saturated(Int64 value) noexcept
        {
            return value < 0 ? 0ull : static_cast<UInt64>(value);
        }

        /// <summary>把整数钳制到闭区间 [low, high]（上下界颠倒时先交换）。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="low">下界。</param>
        /// <param name="high">上界。</param>
        /// <returns>钳制后的值。</returns>
        [[nodiscard]] static Int64 ClampInt64(Int64 value, Int64 low,
                                                Int64 high) noexcept
        {
            if (high < low)
            {
                const Int64 temp = low;
                low = high;
                high = temp;
            }
            if (value < low) { return low; }
            if (value > high) { return high; }
            return value;
        }

        /// <summary>把 double 安全转换为 Int64（向零截断）。</summary>
        /// <param name="value">输入浮点数。</param>
        /// <param name="output">成功时写入整数结果。</param>
        /// <returns>NaN、无穷或超出 Int64 范围返回 false，输出不变。</returns>
        [[nodiscard]] static bool DoubleToInt64(double value,
                                                  Int64& output) noexcept
        {
            const double upper = 9223372036854775808.0;
            const double lower = -9223372036854775808.0;
            if (!(value >= lower && value < upper)) { return false; }
            output = static_cast<Int64>(value);
            return true;
        }

        /// <summary>检测两个 Int64 相加是否溢出。</summary>
        /// <param name="left">第一个加数。</param>
        /// <param name="right">第二个加数。</param>
        /// <param name="output">成功时写入和。</param>
        /// <returns>不溢出返回 true；溢出返回 false 且输出不变。</returns>
        [[nodiscard]] static bool TryAddInt64(Int64 left, Int64 right,
                                                Int64& output) noexcept
        {
            if (right > 0 && left > 9223372036854775807ll - right) { return false; }
            if (right < 0 && left < static_cast<Int64>(0x8000000000000000ull) - right)
            {
                return false;
            }
            output = left + right;
            return true;
        }
    };
}  // namespace ASL::Dynamic

#endif  // ASL_DYNAMIC_NUMERICCOERCEFAST_H
