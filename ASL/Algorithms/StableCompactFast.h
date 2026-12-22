// ASL/Algorithms/StableCompactFast.h
// 按布尔掩码稳定压缩数组
#ifndef ASL_ALGORITHMS_STABLECOMPACTFAST_H
#define ASL_ALGORITHMS_STABLECOMPACTFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>按掩码稳定地压缩数组，保留顺序。</summary>
    /// <remarks>
    /// 掩码非 0 表示保留，为 0 表示丢弃；被保留的元素按原顺序前移，
    /// 相对次序与压缩前一致（稳定）。目标与源可以是同一块内存，
    /// 因为写指针始终不超过读指针，就地压缩不会覆盖尚未读取的数据。
    /// </remarks>
    class StableCompactFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        StableCompactFast() = delete;
        /// <summary>按掩码把保留的元素前移压缩。</summary>
        /// <param name="destination">目标数组，长度不小于保留个数。</param>
        /// <param name="source">源数组，可与目标相同。</param>
        /// <param name="mask">掩码数组，非 0 保留。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>保留并写入的元素个数。</returns>
        static SizeType Compact(Int32* destination, const Int32* source, const Byte* mask,
                                SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr || mask == nullptr) { return 0; }
            SizeType write = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (mask[index] != 0)
                {
                    destination[write] = source[index];
                    ++write;
                }
            }
            return write;
        }
        /// <summary>统计掩码为真的个数。</summary>
        /// <param name="mask">掩码数组，非 0 保留。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>保留元素个数。</returns>
        [[nodiscard]] static SizeType CountKept(const Byte* mask, SizeType count) noexcept
        {
            if (mask == nullptr) { return 0; }
            SizeType kept = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (mask[index] != 0) { ++kept; }
            }
            return kept;
        }
        /// <summary>输出被保留元素的原下标。</summary>
        /// <param name="destination">下标输出数组，长度不小于保留个数。</param>
        /// <param name="mask">掩码数组，非 0 保留。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的下标个数。</returns>
        static SizeType CompactIndices(SizeType* destination, const Byte* mask,
                                       SizeType count) noexcept
        {
            if (destination == nullptr || mask == nullptr) { return 0; }
            SizeType write = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (mask[index] != 0)
                {
                    destination[write] = index;
                    ++write;
                }
            }
            return write;
        }
    };
}
#endif  // ASL_ALGORITHMS_STABLECOMPACTFAST_H
