// ASL/Algorithms/UniqueInPlace.h
// 有序数组原地去重
#ifndef ASL_ALGORITHMS_UNIQUEINPLACE_H
#define ASL_ALGORITHMS_UNIQUEINPLACE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>有序数组原地去重工具。</summary>
    class UniqueInPlace final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UniqueInPlace() = delete;
        /// <summary>对升序数组原地去重，返回去重后的长度。</summary>
        /// <param name="data">已排序数组，允许被改写。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>去重后的元素个数。</returns>
        static SizeType Apply(Int32* data, SizeType count)
        {
            if (count == 0) { return 0; }
            SizeType used = 1;
            for (SizeType i = 1; i < count; ++i)
            {
                if (data[i] != data[used - 1]) { data[used++] = data[i]; }
            }
            return used;
        }
    };
}
#endif  // ASL_ALGORITHMS_UNIQUEINPLACE_H
