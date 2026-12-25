// ASL/Runtime/BitfieldKernels.h
// 位域提取与插入内核
#ifndef ASL_RUNTIME_BITFIELDKERNELS_H
#define ASL_RUNTIME_BITFIELDKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Runtime
{
    /// <summary>位域提取与插入内核工具。</summary>
    class BitfieldKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitfieldKernels() = delete;
        /// <summary>生成低 width 位全为 1 的掩码。</summary>
        /// <param name="width">位数（0-64）。</param>
        /// <returns>掩码。</returns>
        [[nodiscard]] static UInt64 Mask(UInt8 width) noexcept
        {
            if (width == 0) { return 0; }
            if (width >= 64) { return ~0ull; }
            return (1ull << width) - 1ull;
        }
        /// <summary>从 64 位值中提取位域。</summary>
        /// <param name="value">源值。</param>
        /// <param name="offset">起始位偏移。</param>
        /// <param name="width">位宽。</param>
        /// <returns>提取结果（右对齐）。</returns>
        [[nodiscard]] static UInt64 Extract(UInt64 value, UInt8 offset, UInt8 width) noexcept
        {
            if (offset >= 64 || width == 0) { return 0; }
            const UInt8 actual = (width > 64u - offset) ? static_cast<UInt8>(64u - offset) : width;
            return (value >> offset) & Mask(actual);
        }
        /// <summary>把位域插入 64 位值（覆盖对应位）。</summary>
        /// <param name="base">基础值。</param>
        /// <param name="field">待插入值。</param>
        /// <param name="offset">起始位偏移。</param>
        /// <param name="width">位宽。</param>
        /// <returns>插入后的值。</returns>
        [[nodiscard]] static UInt64 Insert(UInt64 base, UInt64 field, UInt8 offset, UInt8 width) noexcept
        {
            if (offset >= 64) { return base; }
            const UInt8 actual = (width > 64u - offset) ? static_cast<UInt8>(64u - offset) : width;
            if (actual == 0) { return base; }
            const UInt64 mask = Mask(actual) << offset;
            return (base & ~mask) | ((field & Mask(actual)) << offset);
        }
        /// <summary>把位域按符号扩展为 64 位有符号整数。</summary>
        /// <param name="value">位域值。</param>
        /// <param name="bits">位宽。</param>
        /// <returns>符号扩展结果。</returns>
        [[nodiscard]] static Int64 SignExtend(UInt64 value, UInt8 bits) noexcept
        {
            if (bits == 0) { return 0; }
            if (bits >= 64) { return static_cast<Int64>(value); }
            const UInt64 mask = Mask(bits);
            UInt64 narrowed = value & mask;
            if ((narrowed & (1ull << (bits - 1))) != 0) { narrowed |= ~mask; }
            return static_cast<Int64>(narrowed);
        }
        /// <summary>按掩码合并两个值：掩码位取 b，其余取 a。</summary>
        /// <param name="a">基础值。</param>
        /// <param name="b">覆盖值。</param>
        /// <param name="mask">选择掩码。</param>
        /// <returns>合并结果。</returns>
        [[nodiscard]] static UInt64 Merge(UInt64 a, UInt64 b, UInt64 mask) noexcept
        {
            return (a & ~mask) | (b & mask);
        }

        public:
        /// <summary>前缀和扫描：output[i] 为 data[0..i] 之和。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>无返回值；length 为 0 时不动作。</returns>
        static void PrefixSum(const Int32* data, SizeType length, Int32* output) noexcept
        {
            if (data == nullptr || output == nullptr) { return; }
            Int32 running = 0;
            for (SizeType i = 0; i < length; ++i) { running += data[i]; output[i] = running; }
        }

        /// <summary>一阶差分：output[0] = data[0]，其余为 data[i] - data[i-1]。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>无返回值。</returns>
        static void DiffArray(const Int32* data, SizeType length, Int32* output) noexcept
        {
            if (data == nullptr || output == nullptr || length == 0) { return; }
            output[0] = data[0];
            for (SizeType i = 1; i < length; ++i) { output[i] = data[i] - data[i - 1]; }
        }

        /// <summary>前缀最大值扫描。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>无返回值。</returns>
        static void RunningMax(const Int32* data, SizeType length, Int32* output) noexcept
        {
            if (data == nullptr || output == nullptr || length == 0) { return; }
            Int32 running = data[0];
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] > running) { running = data[i]; }
                output[i] = running;
            }
        }

        /// <summary>前缀最小值扫描。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>无返回值。</returns>
        static void RunningMin(const Int32* data, SizeType length, Int32* output) noexcept
        {
            if (data == nullptr || output == nullptr || length == 0) { return; }
            Int32 running = data[0];
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] < running) { running = data[i]; }
                output[i] = running;
            }
        }

        /// <summary>由前缀和数组求闭区间 [from, to] 的元素和。</summary>
        /// <param name="prefix">前缀和数组。</param>
        /// <param name="length">数组长度。</param>
        /// <param name="from">起始下标。</param>
        /// <param name="to">结束下标（含）。</param>
        /// <returns>区间和；参数越界返回 0。</returns>
        [[nodiscard]] static Int32 RangeSumPrefix(const Int32* prefix, SizeType length, SizeType from, SizeType to) noexcept
        {
            if (prefix == nullptr || from > to || to >= length) { return 0; }
            return prefix[to] - (from == 0 ? 0 : prefix[from - 1]);
        }

    };
}
#endif  // ASL_RUNTIME_BITFIELDKERNELS_H
