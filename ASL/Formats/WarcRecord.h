// ASL/Formats/WarcRecord.h
// WARC 记录头
#ifndef ASL_FORMATS_WARCRECORD_H
#define ASL_FORMATS_WARCRECORD_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>WARC 记录头摘要。</summary>
    struct WarcHeaderRecord
    {
        /// <summary>协议版本（如 1.1）。</summary>
        String Version;
        /// <summary>记录类型（response / request / warcinfo ...）。</summary>
        String RecordType;
        /// <summary>目标 URI。</summary>
        String TargetUri;
        /// <summary>记录日期文本。</summary>
        String Date;
        /// <summary>内容类型。</summary>
        String ContentType;
        /// <summary>内容长度（字节）。</summary>
        UInt64 ContentLength = 0;
        /// <summary>记录头的配对条数。</summary>
        SizeType HeaderCount = 0;
    };

    /// <summary>WARC 记录头解析器。</summary>
    /// <remarks>
    /// 记录以 "WARC/1.1" 版本行开始，随后是 "字段: 值" 的头部，空行结束。
    /// 头部字段名大小写不敏感，长度字段是无符号十进制；正文不在这里解析，
    /// 调用方按 ContentLength 自行跳过。
    /// </remarks>
    class WarcRecordParser final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WarcRecordParser() = delete;
        /// <summary>解析首个记录头。</summary>
        /// <param name="text">记录文本。</param>
        /// <param name="record">输出摘要。</param>
        /// <returns>成功解析返回 true。</returns>
        static bool Parse(StringView text, WarcHeaderRecord& record)
        {
            WarcHeaderRecord result;
            const Collections::List<StringView> lines = text.Split('\n');
            if (lines.Count() == 0) { return false; }
            const StringView version = lines[0].Trim();
            if (!version.StartsWith(StringView("WARC/")))
            {
                return false;
            }
            result.Version = String(version.SubString(5));
            for (SizeType index = 1; index < lines.Count(); ++index)
            {
                const StringView line = lines[index].Trim();
                if (line.IsEmpty()) { break; }
                const SizeType colon = line.IndexOf(':');
                if (colon == StringView::NPos) { continue; }
                const StringView key = line.SubString(0, colon).Trim();
                const StringView value = line.SubString(colon + 1).Trim();
                ++result.HeaderCount;
                if (EqualsIgnoreCase(key, StringView("WARC-Type")))
                {
                    result.RecordType = String(value);
                }
                else if (EqualsIgnoreCase(key, StringView("WARC-Target-URI")))
                {
                    result.TargetUri = String(value);
                }
                else if (EqualsIgnoreCase(key, StringView("WARC-Date")))
                {
                    result.Date = String(value);
                }
                else if (EqualsIgnoreCase(key, StringView("Content-Type")))
                {
                    result.ContentType = String(value);
                }
                else if (EqualsIgnoreCase(key, StringView("Content-Length")))
                {
                    result.ContentLength = ParseUInt(value);
                }
            }
            record = std::move(result);
            return true;
        }
    private:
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
        /// <summary>解析无符号整数。</summary>
        /// <param name="text">文本。</param>
        /// <returns>数值。</returns>
        static UInt64 ParseUInt(StringView text) noexcept
        {
            UInt64 value = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char ch = text.Data()[index];
                if (ch < '0' || ch > '9') { continue; }
                value = value * 10 + static_cast<UInt64>(ch - '0');
            }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_WARCRECORD_H
