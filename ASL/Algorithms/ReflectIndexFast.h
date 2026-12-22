// ASL/Algorithms/ReflectIndexFast.h
// 镜像（反射延拓）下标
#ifndef ASL_ALGORITHMS_REFLECTINDEXFAST_H
#define ASL_ALGORITHMS_REFLECTINDEXFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>按镜像方式把任意整数下标折回合法范围。</summary>
    /// <remarks>
    /// 端点不重复，周期为 2 * (length - 1)，所以长度 5 的序列 -1 映射到 1、5 映射到 3；
    /// 长度为 1 或 0 时恒为 0。常用于小波与边界延拓，可避免端点被重复加权。
    /// </remarks>
    class ReflectIndexFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ReflectIndexFast() = delete;
        /// <summary>镜像折回 0..length-1。</summary>
        /// <param name="index">原始下标，可为负。</param>
        /// <param name="length">元素个数。</param>
        /// <returns>镜像后的下标。</returns>
        [[nodiscard]] static SizeType Index(Int64 index, SizeType length) noexcept
        {
            if (length <= 1) { return 0; }
            const Int64 span = static_cast<Int64>(length) - 1;
            const Int64 period = 2 * span;
            Int64 remainder = index % period;
            if (remainder < 0) { remainder += period; }
            if (remainder > span) { remainder = period - remainder; }
            return static_cast<SizeType>(remainder);
        }
        /// <summary>镜像折回后转有符号。</summary>
        /// <param name="index">原始下标，可为负。</param>
        /// <param name="length">元素个数。</param>
        /// <returns>镜像结果的 Int64 视图。</returns>
        [[nodiscard]] static Int64 Signed(Int64 index, SizeType length) noexcept
        {
            return static_cast<Int64>(Index(index, length));
        }
        /// <summary>把一段下标区间镜像折回合法范围。</summary>
        /// <param name="first">区间起点。</param>
        /// <param name="last">区间终点。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="begin">输出折回后的起点。</param>
        /// <param name="end">输出折回后的终点。</param>
        static void Range(Int64 first, Int64 last, SizeType length, SizeType& begin,
                          SizeType& end) noexcept
        {
            if (length == 0)
            {
                begin = 0;
                end = 0;
                return;
            }
            begin = Index(first, length);
            end = Index(last, length);
            if (begin > end)
            {
                const SizeType temporary = begin;
                begin = end;
                end = temporary;
            }
        }
    };
}
#endif  // ASL_ALGORITHMS_REFLECTINDEXFAST_H
