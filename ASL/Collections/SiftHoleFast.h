// ASL/Collections/SiftHoleFast.h
// 堆的挖洞式下沉/上浮
#ifndef ASL_COLLECTIONS_SIFTHOLEFAST_H
#define ASL_COLLECTIONS_SIFTHOLEFAST_H
#include "../Core/Types.h"
namespace ASL::Collections
{
    /// <summary>二叉堆的挖洞式调整（减少数据交换）。</summary>
    /// <remarks>
    /// 常规实现每层做一次 swap（三次移动）；挖洞法把待调整元素暂存，
    /// 每层只把子节点上移一次，最后一次性落位，移动次数降为约 1/3。
    /// </remarks>
    class SiftHoleFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SiftHoleFast() = delete;
        /// <summary>大顶堆下沉。</summary>
        /// <param name="data">堆数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="index">待下沉下标。</param>
        /// <returns>最终落位下标。</returns>
        static SizeType SiftDown(Int32* data, SizeType count, SizeType index) noexcept
        {
            if (data == nullptr || index >= count) { return index; }
            const Int32 value = data[index];
            SizeType hole = index;
            while (true)
            {
                const SizeType left = hole * 2 + 1;
                if (left >= count) { break; }
                SizeType larger = left;
                const SizeType right = left + 1;
                if (right < count && data[right] > data[left]) { larger = right; }
                if (data[larger] <= value) { break; }
                data[hole] = data[larger];
                hole = larger;
            }
            data[hole] = value;
            return hole;
        }
        /// <summary>大顶堆上浮。</summary>
        /// <param name="data">堆数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="index">待上浮下标。</param>
        /// <returns>最终落位下标。</returns>
        static SizeType SiftUp(Int32* data, SizeType count, SizeType index) noexcept
        {
            if (data == nullptr || index >= count) { return index; }
            const Int32 value = data[index];
            SizeType hole = index;
            while (hole > 0)
            {
                const SizeType parent = (hole - 1) / 2;
                if (data[parent] >= value) { break; }
                data[hole] = data[parent];
                hole = parent;
            }
            data[hole] = value;
            return hole;
        }
        /// <summary>自底向上建堆。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>下沉次数。</returns>
        static SizeType MakeHeap(Int32* data, SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return 0; }
            SizeType operations = 0;
            for (SizeType index = count / 2; index > 0; --index)
            {
                SiftDown(data, count, index - 1);
                ++operations;
            }
            return operations;
        }
        /// <summary>校验数组是否满足大顶堆性质。</summary>
        /// <param name="data">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>满足返回 true。</returns>
        [[nodiscard]] static bool IsHeap(const Int32* data, SizeType count) noexcept
        {
            if (data == nullptr) { return true; }
            for (SizeType index = 1; index < count; ++index)
            {
                const SizeType parent = (index - 1) / 2;
                if (data[parent] < data[index]) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_COLLECTIONS_SIFTHOLEFAST_H
