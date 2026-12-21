// ASL/IO/ByteSizeAlign.h
// 字节对齐向上取整
#ifndef ASL_IO_BYTESIZEALIGN_H
#define ASL_IO_BYTESIZEALIGN_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::IO
{
    /// <summary>字节对齐向上取整工具。</summary>
    class ByteSizeAlign final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ByteSizeAlign() = delete;
        /// <summary>将字节数向上对齐到指定边界。</summary>
        /// <param name="size">原始字节数。</param>
        /// <param name="alignment">对齐边界，需大于 0。</param>
        /// <returns>对齐后的字节数；alignment 为 0 时返回原值。</returns>
        [[nodiscard]] static SizeType Align(SizeType size, SizeType alignment)
        {
            if (alignment == 0) { return size; }
            const SizeType rem = size % alignment;
            return rem == 0 ? size : size + (alignment - rem);
        }
    };
}
#endif  // ASL_IO_BYTESIZEALIGN_H
