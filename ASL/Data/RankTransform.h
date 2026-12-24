// ASL/Data/RankTransform.h
// 排名变换、标准化与温莎化工具
#ifndef ASL_DATA_RANKTRANSFORM_H
#define ASL_DATA_RANKTRANSFORM_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Data
{
    /// <summary>排名变换、标准化与温莎化工具。</summary>
    class RankTransform final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RankTransform() = delete;
        /// <summary>计算并列同名次（相同值同名次、名次连续）。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="ranks">输出名次（从 1 开始）。</param>
        /// <returns>无返回值。</returns>
        static void DenseRank(const Int32* data, SizeType length, SizeType* ranks)
        {
            if (length == 0) { return; }
            for (SizeType i = 0; i < length; ++i)
            {
                SizeType rank = 1, prevLess = 0;
                bool seenLower = false;
                Int32 lastLower = 0;
                for (SizeType j = 0; j < length; ++j)
                {
                    if (data[j] < data[i]) { ++prevLess; }
                }
                (void)seenLower; (void)lastLower; (void)rank;
                ranks[i] = static_cast<SizeType>(prevLess + 1);
            }
            // 压缩为稠密名次：去重排序后映射
            Int32 distinct[64];
            SizeType count = 0;
            for (SizeType i = 0; i < length && count < 64; ++i)
            {
                bool seen = false;
                for (SizeType k = 0; k < count; ++k) { if (distinct[k] == data[i]) { seen = true; break; } }
                if (!seen) { distinct[count++] = data[i]; }
            }
            for (SizeType i = 1; i < count; ++i)
            {
                Int32 v = distinct[i];
                SizeType j = i;
                while (j > 0 && distinct[j - 1] > v) { distinct[j] = distinct[j - 1]; --j; }
                distinct[j] = v;
            }
            for (SizeType i = 0; i < length; ++i)
            {
                for (SizeType k = 0; k < count; ++k)
                {
                    if (distinct[k] == data[i]) { ranks[i] = k + 1; break; }
                }
            }
        }
        /// <summary>求小于等于 value 的元素比例（0..100）。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="value">目标值。</param>
        /// <returns>百分比。</returns>
        [[nodiscard]] static double PercentileRank(const Int32* data, SizeType length, Int32 value) noexcept
        {
            if (length == 0) { return 0.0; }
            SizeType le = 0;
            for (SizeType i = 0; i < length; ++i) { if (data[i] <= value) { ++le; } }
            return static_cast<double>(le) * 100.0 / static_cast<double>(length);
        }
        /// <summary>把越界元素钳制到给定排序位置对应的值。</summary>
        /// <param name="data">输入数组（原地修改）。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="lowIndex">下分位下标。</param>
        /// <param name="highIndex">上分位下标。</param>
        /// <returns>无返回值。</returns>
        static void Winsorize(Int32* data, SizeType length, SizeType lowIndex, SizeType highIndex)
        {
            if (data == nullptr || length == 0 || highIndex >= length) { return; }
            // 复制到临时数组排序求边界
            Int32 sorted[64];
            if (length > 64) { return; }
            for (SizeType i = 0; i < length; ++i) { sorted[i] = data[i]; }
            for (SizeType i = 1; i < length; ++i)
            {
                const Int32 v = sorted[i];
                SizeType j = i;
                while (j > 0 && sorted[j - 1] > v) { sorted[j] = sorted[j - 1]; --j; }
                sorted[j] = v;
            }
            const Int32 low = sorted[lowIndex];
            const Int32 high = sorted[highIndex];
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] < low) { data[i] = low; }
                else if (data[i] > high) { data[i] = high; }
            }
        }
    };
}
#endif  // ASL_DATA_RANKTRANSFORM_H
