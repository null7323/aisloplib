// ASL/Collections/FreeSlotBitset.h
// 位图空闲槽分配
#ifndef ASL_COLLECTIONS_FREESLOTBITSET_H
#define ASL_COLLECTIONS_FREESLOTBITSET_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{
    /// <summary>位图空闲槽分配工具。</summary>
    class FreeSlotBitset final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FreeSlotBitset() = delete;
        /// <summary>在位图中查找首个空闲位并置位，返回槽位下标。</summary>
        /// <param name="bits">位图字节数组，长度至少为 (bitCount + 7) / 8。</param>
        /// <param name="bitCount">总位数。</param>
        /// <param name="index">输出分配到的位下标。</param>
        /// <returns>存在空闲位返回 true。</returns>
        [[nodiscard]] static bool Acquire(UInt8* bits, SizeType bitCount, SizeType& index)
        {
            for (SizeType i = 0; i < bitCount; ++i)
            {
                const SizeType byteIndex = i >> 3;
                const UInt8 mask = static_cast<UInt8>(1u << (i & 7u));
                if ((bits[byteIndex] & mask) == 0)
                {
                    bits[byteIndex] = static_cast<UInt8>(bits[byteIndex] | mask);
                    index = i;
                    return true;
                }
            }
            return false;
        }
        /// <summary>释放位图中指定槽位。</summary>
        /// <param name="bits">位图字节数组。</param>
        /// <param name="bitCount">总位数。</param>
        /// <param name="index">待释放的位下标。</param>
        /// <returns>下标合法且原为占用状态返回 true。</returns>
        [[nodiscard]] static bool Release(UInt8* bits, SizeType bitCount, SizeType index)
        {
            if (index >= bitCount) { return false; }
            const SizeType byteIndex = index >> 3;
            const UInt8 mask = static_cast<UInt8>(1u << (index & 7u));
            if ((bits[byteIndex] & mask) == 0) { return false; }
            bits[byteIndex] = static_cast<UInt8>(bits[byteIndex] & static_cast<UInt8>(~mask));
            return true;
        }
    };
}
#endif  // ASL_COLLECTIONS_FREESLOTBITSET_H
