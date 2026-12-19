// ============================================================================
//  ASL/Compression/MtfFast.h
//  字节 Move-To-Front 变换：位置表 O(1) 编码 + 顺序表解码
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  Burrows-Wheeler 变换后的字节流存在强烈的局部重复，Move-To-Front 把
//  重复字节映射为小索引（0、1、2…），利于后续 RLE/熵编码。每次从 256 项
//  符号表查找位置并移到表头是 O(256) 的分支循环；本文件用 256 项位置
//  反向表把查找降为一次数组访问，仅移动受影响前缀。
// ============================================================================
#ifndef ASL_COMPRESSION_MTFFAST_H
#define ASL_COMPRESSION_MTFFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Compression
{
    /// <summary>字节 Move-To-Front 编解码器。</summary>
    class MtfFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MtfFast() = delete;

        /// <summary>执行 Move-To-Front 变换。</summary>
        /// <param name="input">原始字节流。</param>
        /// <returns>索引字节流（长度与输入相同）。</returns>
        [[nodiscard]] static String Encode(StringView input)
        {
            String output;
            const SizeType length = input.Length();
            if (length == 0) { return output; }
            UInt8 symbols[256];
            UInt8 positions[256];
            for (int i = 0; i < 256; ++i)
            {
                symbols[i] = static_cast<UInt8>(i);
                positions[i] = static_cast<UInt8>(i);
            }
            output.Reserve(length);
            for (SizeType k = 0; k < length; ++k)
            {
                const UInt8 value = static_cast<UInt8>(input[k]);
                SizeType index = positions[value];
                output.PushBack(static_cast<char>(index));
                if (index == 0) { continue; }
                while (index > 0)
                {
                    const UInt8 moved = symbols[index - 1];
                    symbols[index] = moved;
                    positions[moved] = static_cast<UInt8>(index);
                    --index;
                }
                symbols[0] = value;
                positions[value] = 0;
            }
            return output;
        }

        /// <summary>逆 Move-To-Front 变换，还原原始字节流。</summary>
        /// <param name="input">索引字节流（每字节作为 0..255 索引）。</param>
        /// <returns>还原字节流（长度相同）。</returns>
        [[nodiscard]] static String Decode(StringView input)
        {
            String output;
            const SizeType length = input.Length();
            if (length == 0) { return output; }
            UInt8 symbols[256];
            for (int i = 0; i < 256; ++i) { symbols[i] = static_cast<UInt8>(i); }
            output.Reserve(length);
            for (SizeType k = 0; k < length; ++k)
            {
                const SizeType index = static_cast<unsigned char>(input[k]);
                const UInt8 value = symbols[index];
                output.PushBack(static_cast<char>(value));
                for (SizeType j = index; j > 0; --j)
                {
                    symbols[j] = symbols[j - 1];
                }
                symbols[0] = value;
            }
            return output;
        }
    };
}  // namespace ASL::Compression

#endif  // ASL_COMPRESSION_MTFFAST_H
