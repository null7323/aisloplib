// ASL/Algorithms/AbsentValue.h
// 连续范围缺失值查找：0..count 中缺少的唯一值
#ifndef ASL_ALGORITHMS_ABSENTVALUE_H
#define ASL_ALGORITHMS_ABSENTVALUE_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>缺失整数查找工具。</summary>
    class AbsentValue final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AbsentValue() = delete;
        /// <summary>查找 0..count 排序/乱序集合中缺失的值。</summary>
        /// <param name="numbers">包含 count 个元素的值数组。</param>
        /// <param name="count">数组长度。</param>
        /// <param name="missing">输出缺失值。</param>
        /// <returns>参数合法返回 true；空集合缺失 0。</returns>
        [[nodiscard]] static bool Find(const UInt32* numbers, SizeType count, UInt32& missing) noexcept
        {
            missing = 0;
            if (count == 0) { return true; }
            if (numbers == nullptr) { return false; }
            UInt64 expected = static_cast<UInt64>(count) * (static_cast<UInt64>(count) + 1u) / 2u;
            UInt64 actual = 0;
            for (SizeType i = 0; i < count; ++i) { actual += numbers[i]; }
            if (actual > expected) { return false; }
            missing = static_cast<UInt32>(expected - actual);
            return true;
        }
    };
}
#endif  // ASL_ALGORITHMS_ABSENTVALUE_H
