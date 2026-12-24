// ASL/Formats/VorbisComment.h
// Vorbis 注释块
#ifndef ASL_FORMATS_VORBISCOMMENT_H
#define ASL_FORMATS_VORBISCOMMENT_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Vorbis 注释块。</summary>
    struct VorbisCommentBlock
    {
        /// <summary>编码器名称。</summary>
        String Vendor;
        /// <summary>全部 "KEY=value" 条目。</summary>
        Collections::List<String> Comments;
    };

    /// <summary>Vorbis 注释解析器。</summary>
    /// <remarks>
    /// 块布局是小端长度前缀加原始字节：厂商串长度、厂商串、条目数，
    /// 然后是每条目（长度 + "KEY=value"）。键名大小写不敏感，
    /// 因此查找时把两边都折叠再比较，但条目本身按原样保留。
    /// </remarks>
    class VorbisComment final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VorbisComment() = delete;
        /// <summary>解析注释块。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="block">输出注释块。</param>
        /// <returns>解析出的条目个数。</returns>
        static SizeType Parse(const Byte* data, SizeType length, VorbisCommentBlock& block)
        {
            VorbisCommentBlock result;
            SizeType cursor = 0;
            UInt32 vendorLength = 0;
            if (!ReadUInt32(data, length, cursor, vendorLength)) { return 0; }
            if (cursor + vendorLength > length) { return 0; }
            for (SizeType index = 0; index < vendorLength; ++index)
            {
                result.Vendor.PushBack(static_cast<char>(data[cursor + index]));
            }
            cursor += vendorLength;
            UInt32 count = 0;
            if (!ReadUInt32(data, length, cursor, count)) { return 0; }
            for (UInt32 item = 0; item < count; ++item)
            {
                UInt32 size = 0;
                if (!ReadUInt32(data, length, cursor, size)) { break; }
                if (cursor + size > length) { break; }
                String entry;
                for (SizeType index = 0; index < size; ++index)
                {
                    entry.PushBack(static_cast<char>(data[cursor + index]));
                }
                result.Comments.PushBack(std::move(entry));
                cursor += size;
            }
            block = std::move(result);
            return block.Comments.Count();
        }
        /// <summary>按键名取第一个匹配的值。</summary>
        /// <param name="block">注释块。</param>
        /// <param name="key">键名（大小写不敏感）。</param>
        /// <returns>值；缺失返回空串。</returns>
        [[nodiscard]] static String ValueOf(const VorbisCommentBlock& block, StringView key)
        {
            for (SizeType index = 0; index < block.Comments.Count(); ++index)
            {
                const String& entry = block.Comments[index];
                const SizeType equals = entry.IndexOf('=');
                if (equals == StringView::NPos) { continue; }
                if (EqualsIgnoreCase(entry.SubView(0, equals), key))
                {
                    return String(entry.SubView(equals + 1));
                }
            }
            return String();
        }
    private:
        /// <summary>读取小端 32 位整数。</summary>
        /// <param name="data">字节缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="cursor">游标，成功后前移 4。</param>
        /// <param name="value">输出值。</param>
        /// <returns>成功返回 true。</returns>
        static bool ReadUInt32(const Byte* data, SizeType length, SizeType& cursor,
                               UInt32& value) noexcept
        {
            if (data == nullptr || cursor + 4 > length) { return false; }
            value = static_cast<UInt32>(data[cursor]) |
                    (static_cast<UInt32>(data[cursor + 1]) << 8) |
                    (static_cast<UInt32>(data[cursor + 2]) << 16) |
                    (static_cast<UInt32>(data[cursor + 3]) << 24);
            cursor += 4;
            return true;
        }
        /// <summary>忽略大小写比较。</summary>
        /// <param name="left">左串。</param>
        /// <param name="right">右串。</param>
        /// <returns>相等返回 true。</returns>
        static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType index = 0; index < leftLength; ++index)
            {
                char a = left.Data()[index];
                char b = right.Data()[index];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_FORMATS_VORBISCOMMENT_H
