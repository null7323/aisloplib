// ASL/Formats/IffChunk.h
// IFF / RIFF 风格块遍历（大端）
#ifndef ASL_FORMATS_IFFCHUNK_H
#define ASL_FORMATS_IFFCHUNK_H
#include "../Core/Types.h"
#include "../Collections/List.h"
namespace ASL::Formats
{
    /// <summary>IFF 块。</summary>
    struct IffChunk
    {
        /// <summary>四字符块 ID。</summary>
        char Id[5] = {0, 0, 0, 0, 0};
        /// <summary>负载长度。</summary>
        UInt32 Size = 0;
        /// <summary>负载起始偏移。</summary>
        SizeType PayloadOffset = 0;
    };

    /// <summary>IFF 块遍历器。</summary>
    class IffChunkScan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        IffChunkScan() = delete;
        /// <summary>遍历容器块内的子块。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="offset">子块区起始偏移。</param>
        /// <param name="length">子块区长度（0 表示到结尾）。</param>
        /// <param name="chunks">输出块列表（先清空）。</param>
        /// <returns>块个数。</returns>
        static SizeType Enumerate(const Byte* data, SizeType count, SizeType offset, UInt64 length,
                                  Collections::List<IffChunk>& chunks)
        {
            chunks.Clear();
            chunks.Reserve(count);
            if (data == nullptr) { return 0; }
            const UInt64 end = length == 0 ? count
                                           : (offset + length > count ? count : offset + length);
            SizeType cursor = offset;
            while (cursor + 8 <= end)
            {
                IffChunk chunk;
                for (SizeType index = 0; index < 4; ++index)
                {
                    chunk.Id[index] = static_cast<char>(data[cursor + index]);
                }
                chunk.Size = ReadBigEndian32(data + cursor + 4);
                chunk.PayloadOffset = cursor + 8;
                if (chunk.PayloadOffset + chunk.Size > end) { break; }
                chunks.PushBack(chunk);
                // IFF 要求块长度为偶数，奇数字节补一个填充字节。
                cursor = chunk.PayloadOffset + chunk.Size + (chunk.Size & 1u);
            }
            return chunks.Count();
        }
        /// <summary>按 ID 查找块。</summary>
        /// <param name="chunks">块列表。</param>
        /// <param name="id">四字符 ID。</param>
        /// <returns>命中返回指针，否则 nullptr。</returns>
        [[nodiscard]] static const IffChunk* Find(const Collections::List<IffChunk>& chunks,
                                                  const char* id)
        {
            for (SizeType index = 0; index < chunks.Count(); ++index)
            {
                bool matched = true;
                for (SizeType i = 0; i < 4; ++i)
                {
                    if (chunks[index].Id[i] != id[i])
                    {
                        matched = false;
                        break;
                    }
                }
                if (matched) { return &chunks[index]; }
            }
            return nullptr;
        }
    private:
        /// <summary>读 32 位大端。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>值。</returns>
        [[nodiscard]] static UInt32 ReadBigEndian32(const Byte* source) noexcept
        {
            return (static_cast<UInt32>(source[0]) << 24) | (static_cast<UInt32>(source[1]) << 16)
                | (static_cast<UInt32>(source[2]) << 8) | static_cast<UInt32>(source[3]);
        }
    };
}
#endif  // ASL_FORMATS_IFFCHUNK_H
