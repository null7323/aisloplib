// ============================================================================
//  ASL/Dynamic/VariantCompareFast.h
//  动态标量三路比较：整型跨符号安全比较、浮点与字节串字典序
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  Variant 排序与等值判定需要处理有符号/无符号混合比较：直接把 Int64
//  与 UInt64 转成同一宽度会让负数变成巨大正数。本文件对混合整型先判
//  符号，对浮点按有序比较（NaN 视为相等以适配哈希键排序），对字符串
//  按无符号字节字典序，统一返回 -1/0/1 供条件分支直接消费。
// ============================================================================
#ifndef ASL_DYNAMIC_VARIANTCOMPAREFAST_H
#define ASL_DYNAMIC_VARIANTCOMPAREFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Dynamic
{
    /// <summary>动态标量三路比较工具。</summary>
    class VariantCompareFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VariantCompareFast() = delete;

        /// <summary>比较两个有符号 64 位整数。</summary>
        /// <param name="left">左值。</param>
        /// <param name="right">右值。</param>
        /// <returns>-1、0 或 1。</returns>
        [[nodiscard]] static Int32 CompareInt64(Int64 left,
                                                  Int64 right) noexcept
        {
            return left < right ? -1 : (left > right ? 1 : 0);
        }

        /// <summary>比较两个无符号 64 位整数。</summary>
        /// <param name="left">左值。</param>
        /// <param name="right">右值。</param>
        /// <returns>-1、0 或 1。</returns>
        [[nodiscard]] static Int32 CompareUInt64(UInt64 left,
                                                   UInt64 right) noexcept
        {
            return left < right ? -1 : (left > right ? 1 : 0);
        }

        /// <summary>安全比较有符号与无符号 64 位整数（负数恒小于非负数）。</summary>
        /// <param name="left">有符号左值。</param>
        /// <param name="right">无符号右值。</param>
        /// <returns>-1、0 或 1。</returns>
        [[nodiscard]] static Int32 CompareInt64UInt64(Int64 left,
                                                        UInt64 right) noexcept
        {
            if (left < 0) { return -1; }
            return CompareUInt64(static_cast<UInt64>(left), right);
        }

        /// <summary>比较两个 double（NaN 与任何数视为相等）。</summary>
        /// <param name="left">左值。</param>
        /// <param name="right">右值。</param>
        /// <returns>-1、0 或 1。</returns>
        [[nodiscard]] static Int32 CompareDouble(double left,
                                                   double right) noexcept
        {
            return left < right ? -1 : (right < left ? 1 : 0);
        }

        /// <summary>按无符号字节字典序比较两个视图。</summary>
        /// <param name="left">左视图。</param>
        /// <param name="right">右视图。</param>
        /// <returns>-1、0 或 1。</returns>
        [[nodiscard]] static Int32 CompareString(StringView left,
                                                   StringView right) noexcept
        {
            const SizeType limit = left.Length() < right.Length()
                                 ? left.Length() : right.Length();
            for (SizeType i = 0; i < limit; ++i)
            {
                const unsigned char a = static_cast<unsigned char>(left[i]);
                const unsigned char b = static_cast<unsigned char>(right[i]);
                if (a != b) { return a < b ? -1 : 1; }
            }
            if (left.Length() == right.Length()) { return 0; }
            return left.Length() < right.Length() ? -1 : 1;
        }

        /// <summary>比较两个布尔值（false 小于 true）。</summary>
        /// <param name="left">左值。</param>
        /// <param name="right">右值。</param>
        /// <returns>-1、0 或 1。</returns>
        [[nodiscard]] static Int32 CompareBool(bool left,
                                                 bool right) noexcept
        {
            if (left == right) { return 0; }
            return left ? 1 : -1;
        }
    };
}  // namespace ASL::Dynamic

#endif  // ASL_DYNAMIC_VARIANTCOMPAREFAST_H
