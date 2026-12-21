// ============================================================================
//  ASL/Dynamic/VariantMergeFast.h
//  有序键值表集合运算：交集/并集/差集单次归并写出
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  动态对象差异比较与补丁合并需要按字符串键对两张有序表求交、并、差。
//  用小表逐项在大表中二分仍为 O(n log m)；两表已按升序排列时，双指针
//  归并只需 O(n + m)。本文件直接输出键与两侧值槽，容量不足时安全截断，
//  全部零分配。
// ============================================================================
#ifndef ASL_DYNAMIC_VARIANTMERGEFAST_H
#define ASL_DYNAMIC_VARIANTMERGEFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Dynamic
{
    /// <summary>两张升序键值表的交、并、差归并工具。</summary>
    class VariantMergeFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VariantMergeFast() = delete;

        /// <summary>比较两个键的字典序。</summary>
        /// <param name="left">左键。</param>
        /// <param name="right">右键。</param>
        /// <returns>left 小于 right 返回 -1，大于返回 1，相等返回 0。</returns>
        [[nodiscard]] static Int32 CompareKeys(StringView left,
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

        /// <summary>求两张升序表键的交集并输出两侧对应值。</summary>
        /// <param name="keysA">左键数组。</param>
        /// <param name="valuesA">左值数组。</param>
        /// <param name="countA">左表长度。</param>
        /// <param name="keysB">右键数组。</param>
        /// <param name="valuesB">右值数组。</param>
        /// <param name="countB">右表长度。</param>
        /// <param name="outKeys">输出键数组。</param>
        /// <param name="outA">输出左值数组。</param>
        /// <param name="outB">输出右值数组。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>实际写出的公共项数。</returns>
        [[nodiscard]] static SizeType Intersect(
            const StringView* keysA, const UInt64* valuesA, SizeType countA,
            const StringView* keysB, const UInt64* valuesB, SizeType countB,
            StringView* outKeys, UInt64* outA, UInt64* outB,
            SizeType capacity) noexcept
        {
            if (keysA == nullptr || valuesA == nullptr ||
                keysB == nullptr || valuesB == nullptr ||
                outKeys == nullptr || outA == nullptr || outB == nullptr)
            {
                return 0;
            }
            SizeType i = 0;
            SizeType j = 0;
            SizeType written = 0;
            while (i < countA && j < countB && written < capacity)
            {
                const Int32 cmp = CompareKeys(keysA[i], keysB[j]);
                if (cmp < 0) { ++i; }
                else if (cmp > 0) { ++j; }
                else
                {
                    outKeys[written] = keysA[i];
                    outA[written] = valuesA[i];
                    outB[written] = valuesB[j];
                    ++written;
                    ++i;
                    ++j;
                }
            }
            return written;
        }

        /// <summary>求两张升序表键的并集（同键取左值）。</summary>
        /// <param name="keysA">左键数组。</param>
        /// <param name="valuesA">左值数组。</param>
        /// <param name="countA">左表长度。</param>
        /// <param name="keysB">右键数组。</param>
        /// <param name="valuesB">右值数组。</param>
        /// <param name="countB">右表长度。</param>
        /// <param name="outKeys">输出键数组。</param>
        /// <param name="outValues">输出值数组。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>实际写出的项数。</returns>
        [[nodiscard]] static SizeType Union(
            const StringView* keysA, const UInt64* valuesA, SizeType countA,
            const StringView* keysB, const UInt64* valuesB, SizeType countB,
            StringView* outKeys, UInt64* outValues, SizeType capacity) noexcept
        {
            if (keysA == nullptr || valuesA == nullptr ||
                keysB == nullptr || valuesB == nullptr ||
                outKeys == nullptr || outValues == nullptr)
            {
                return 0;
            }
            SizeType i = 0;
            SizeType j = 0;
            SizeType written = 0;
            while ((i < countA || j < countB) && written < capacity)
            {
                Int32 cmp = 1;
                if (i < countA && j < countB)
                {
                    cmp = CompareKeys(keysA[i], keysB[j]);
                }
                else if (i >= countA)
                {
                    cmp = 1;
                }
                else
                {
                    cmp = -1;
                }
                if (cmp < 0)
                {
                    outKeys[written] = keysA[i];
                    outValues[written] = valuesA[i];
                    ++i;
                }
                else if (cmp > 0)
                {
                    outKeys[written] = keysB[j];
                    outValues[written] = valuesB[j];
                    ++j;
                }
                else
                {
                    outKeys[written] = keysA[i];
                    outValues[written] = valuesA[i];
                    ++i;
                    ++j;
                }
                ++written;
            }
            return written;
        }

        /// <summary>求左表相对于右表的差集（仅保留左表独有键）。</summary>
        /// <param name="keysA">左键数组。</param>
        /// <param name="valuesA">左值数组。</param>
        /// <param name="countA">左表长度。</param>
        /// <param name="keysB">右键数组。</param>
        /// <param name="countB">右表长度。</param>
        /// <param name="outKeys">输出键数组。</param>
        /// <param name="outValues">输出左值数组。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>实际写出的项数。</returns>
        [[nodiscard]] static SizeType Difference(
            const StringView* keysA, const UInt64* valuesA, SizeType countA,
            const StringView* keysB, SizeType countB,
            StringView* outKeys, UInt64* outValues, SizeType capacity) noexcept
        {
            if (keysA == nullptr || valuesA == nullptr ||
                keysB == nullptr || outKeys == nullptr || outValues == nullptr)
            {
                return 0;
            }
            SizeType i = 0;
            SizeType j = 0;
            SizeType written = 0;
            while (i < countA && written < capacity)
            {
                if (j >= countB)
                {
                    outKeys[written] = keysA[i];
                    outValues[written] = valuesA[i];
                    ++written;
                    ++i;
                    continue;
                }
                const Int32 cmp = CompareKeys(keysA[i], keysB[j]);
                if (cmp < 0)
                {
                    outKeys[written] = keysA[i];
                    outValues[written] = valuesA[i];
                    ++written;
                    ++i;
                }
                else if (cmp > 0)
                {
                    ++j;
                }
                else
                {
                    ++i;
                    ++j;
                }
            }
            return written;
        }
    };
}  // namespace ASL::Dynamic

#endif  // ASL_DYNAMIC_VARIANTMERGEFAST_H
