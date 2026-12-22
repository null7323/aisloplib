// ASL/Formats/BrotliStreamHeader.h
// Brotli 流识别
#ifndef ASL_FORMATS_BROTLISTREAMHEADER_H
#define ASL_FORMATS_BROTLISTREAMHEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Brotli 流（无固定魔数）的识别结果。</summary>
    struct BrotliStreamHeader
    {
        /// <summary>是否可能是 Brotli 数据。</summary>
        bool LooksLikeBrotli = false;
        /// <summary>识别出的其他容器名（gzip / zstd / xz / bzip2 / lz4 / zip），空表示未命中。</summary>
        String DetectedContainer;
        /// <summary>容器魔数字节数（用于跳过容器头）。</summary>
        SizeType MagicSize = 0;
    };

    /// <summary>Brotli 流识别器。</summary>
    /// <remarks>
    /// Brotli 没有魔数，首字节直接是压缩流的窗口位，因此无法"正向"识别，
    /// 只能先排除已知容器：gzip、zstd、xz、bzip2、lz4、zip 各有固定魔数，
    /// 命中就说明不是裸 Brotli。其余非空数据按 Brotli 处理。
    /// </remarks>
    class BrotliStreamHeaderParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BrotliStreamHeaderParser() = delete;
        /// <summary>识别数据是否为裸 Brotli 流。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="header">输出识别结果。</param>
        /// <returns>LooksLikeBrotli 的值。</returns>
        static bool Parse(const Byte* data, SizeType length, BrotliStreamHeader& header)
        {
            BrotliStreamHeader result;
            if (data == nullptr || length == 0)
            {
                header = std::move(result);
                return false;
            }
            if (length >= 3 && data[0] == 0x1F && data[1] == 0x8B)
            {
                result.DetectedContainer = String("gzip");
                result.MagicSize = 2;
            }
            else if (length >= 4 && data[0] == 0x28 && data[1] == 0xB5 && data[2] == 0x2F &&
                     data[3] == 0xFD)
            {
                result.DetectedContainer = String("zstd");
                result.MagicSize = 4;
            }
            else if (length >= 6 && data[0] == 0xFD && data[1] == 0x37 && data[2] == 0x7A &&
                     data[3] == 0x58 && data[4] == 0x5A && data[5] == 0x00)
            {
                result.DetectedContainer = String("xz");
                result.MagicSize = 6;
            }
            else if (length >= 4 && data[0] == 0x42 && data[1] == 0x5A && data[2] == 0x68)
            {
                result.DetectedContainer = String("bzip2");
                result.MagicSize = 3;
            }
            else if (length >= 4 && data[0] == 0x04 && data[1] == 0x22 && data[2] == 0x4D &&
                     data[3] == 0x18)
            {
                result.DetectedContainer = String("lz4");
                result.MagicSize = 4;
            }
            else if (length >= 4 && data[0] == 'P' && data[1] == 'K' && data[2] == 0x03 &&
                     data[3] == 0x04)
            {
                result.DetectedContainer = String("zip");
                result.MagicSize = 4;
            }
            else
            {
                result.LooksLikeBrotli = true;
            }
            const bool okay = result.LooksLikeBrotli;
            header = std::move(result);
            return okay;
        }
        /// <summary>判断识别结果是否与其他容器冲突。</summary>
        /// <param name="header">识别结果。</param>
        /// <returns>命中其他容器返回 true。</returns>
        [[nodiscard]] static bool ConflictsWithContainer(const BrotliStreamHeader& header) noexcept
        {
            return !header.DetectedContainer.IsEmpty();
        }
    };
}
#endif  // ASL_FORMATS_BROTLISTREAMHEADER_H
