// ASL/Formats/Mp4BoxTree.h
// ISO BMFF（MP4）顶层 box 遍历
#ifndef ASL_FORMATS_MP4BOXTREE_H
#define ASL_FORMATS_MP4BOXTREE_H
#include "../Core/Types.h"
#include "../Collections/List.h"
namespace ASL::Formats
{
    /// <summary>一个 box 的位置与类型。</summary>
    struct Mp4Box
    {
        /// <summary>box 类型四字符码。</summary>
        char Type[5] = {0, 0, 0, 0, 0};
        /// <summary>box 起始偏移。</summary>
        SizeType Offset = 0;
        /// <summary>box 总长度（含头部）。</summary>
        UInt64 Size = 0;
        /// <summary>头部长度（8 或 16）。</summary>
        SizeType HeaderSize = 8;
    };

    /// <summary>ISO BMFF box 遍历器。</summary>
    class Mp4BoxTree final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Mp4BoxTree() = delete;
        /// <summary>枚举 [offset, offset+length) 范围内的 box。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <param name="offset">起始偏移。</param>
        /// <param name="length">扫描长度（0 表示到结尾）。</param>
        /// <param name="boxes">输出 box 列表（先清空）。</param>
        /// <returns>box 个数（遇到越界即停止）。</returns>
        static SizeType Enumerate(const Byte* data, SizeType count, SizeType offset, UInt64 length,
                                  Collections::List<Mp4Box>& boxes)
        {
            boxes.Clear();
            boxes.Reserve(count);
            if (data == nullptr) { return 0; }
            SizeType cursor = offset;
            const UInt64 end = length == 0 ? count : (offset + length > count ? count : offset + length);
            while (cursor + 8 <= end)
            {
                Mp4Box box;
                box.Offset = cursor;
                box.Size = ReadBigEndian32(data + cursor);
                box.Type[0] = static_cast<char>(data[cursor + 4]);
                box.Type[1] = static_cast<char>(data[cursor + 5]);
                box.Type[2] = static_cast<char>(data[cursor + 6]);
                box.Type[3] = static_cast<char>(data[cursor + 7]);
                if (box.Size == 1)
                {
                    if (cursor + 16 > end) { break; }
                    box.Size = ReadBigEndian64(data + cursor + 8);
                    box.HeaderSize = 16;
                }
                else if (box.Size == 0)
                {
                    box.Size = end - cursor;
                }
                if (box.Size < box.HeaderSize || cursor + box.Size > end) { break; }
                boxes.PushBack(box);
                cursor += static_cast<SizeType>(box.Size);
            }
            return boxes.Count();
        }
        /// <summary>按四字符码查找 box。</summary>
        /// <param name="boxes">box 列表。</param>
        /// <param name="type">四字符码。</param>
        /// <returns>命中返回指针，否则 nullptr。</returns>
        [[nodiscard]] static const Mp4Box* Find(const Collections::List<Mp4Box>& boxes,
                                                const char* type)
        {
            for (SizeType index = 0; index < boxes.Count(); ++index)
            {
                if (EqualsType(boxes[index].Type, type)) { return &boxes[index]; }
            }
            return nullptr;
        }
        /// <summary>判断文件是否为 ISO BMFF（首个 box 类型属于常见集合）。</summary>
        /// <param name="data">数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>是 BMFF 返回 true。</returns>
        [[nodiscard]] static bool IsBmff(const Byte* data, SizeType count) noexcept
        {
            if (data == nullptr || count < 8) { return false; }
            char type[5] = {0, 0, 0, 0, 0};
            for (SizeType i = 0; i < 4; ++i) { type[i] = static_cast<char>(data[4 + i]); }
            return EqualsType(type, "ftyp") || EqualsType(type, "styp") || EqualsType(type, "moov")
                || EqualsType(type, "free") || EqualsType(type, "mdat");
        }
    private:
        /// <summary>四字符码比较。</summary>
        /// <param name="left">左码。</param>
        /// <param name="right">右码（C 串）。</param>
        /// <returns>相同返回 true。</returns>
        [[nodiscard]] static bool EqualsType(const char* left, const char* right) noexcept
        {
            for (SizeType i = 0; i < 4; ++i)
            {
                if (left[i] != right[i]) { return false; }
            }
            return true;
        }
        /// <summary>读 32 位大端。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>值。</returns>
        [[nodiscard]] static UInt32 ReadBigEndian32(const Byte* source) noexcept
        {
            return (static_cast<UInt32>(source[0]) << 24) | (static_cast<UInt32>(source[1]) << 16)
                | (static_cast<UInt32>(source[2]) << 8) | static_cast<UInt32>(source[3]);
        }
        /// <summary>读 64 位大端。</summary>
        /// <param name="source">源指针。</param>
        /// <returns>值。</returns>
        [[nodiscard]] static UInt64 ReadBigEndian64(const Byte* source) noexcept
        {
            return (static_cast<UInt64>(ReadBigEndian32(source)) << 32)
                | ReadBigEndian32(source + 4);
        }
    };
}
#endif  // ASL_FORMATS_MP4BOXTREE_H
