// ============================================================================
//  ASL/Formats/X12Edi.h
//  ANSI X12 EDI 交换文件读写（段/元素层）
//
//    * 解析 ~ 结束段、* 分隔元素，忽略段间空白与换行；
//    * 校验首段 ISA、末段 IEA 与段标识格式；
//    * 写出规范单行形式；封装缺失/空段报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_X12EDI_H
#define ASL_FORMATS_X12EDI_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>X12 段。</summary>
    struct X12Segment final
    {
        /// <summary>两到三字符段标识（如 ISA、GS、ST）。</summary>
        String Tag;
        /// <summary>元素值列表（不含 Tag，组件分隔符 > 原样保留）。</summary>
        Collections::List<String> Elements;
    };

    /// <summary>X12 交换文档。</summary>
    struct X12Document final
    {
        /// <summary>段列表；首段 ISA、末段 IEA。</summary>
        Collections::List<X12Segment> Segments;
    };

    /// <summary>X12 EDI 解析与写出。</summary>
    class X12Edi final
    {
    public:
        /// <summary>解析 X12 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, X12Document& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            X12Document document;
            SizeType start = 0;
            const SizeType textLength = text.Length();
            while (start < textLength)
            {
                SizeType end = start;
                while (end < text.Length() && text[end] != '~') { ++end; }
                StringView segment(text.Data() + start, end - start);
                if (end < text.Length()) { start = end + 1; }
                else { start = text.Length(); }
                while (!segment.IsEmpty() && (segment[0] == ' ' || segment[0] == '\t' ||
                                              segment[0] == '\r' || segment[0] == '\n'))
                {
                    segment = StringView(segment.Data() + 1, segment.Length() - 1);
                }
                while (!segment.IsEmpty() && (segment[segment.Length() - 1] == ' ' ||
                                              segment[segment.Length() - 1] == '\t' ||
                                              segment[segment.Length() - 1] == '\r' ||
                                              segment[segment.Length() - 1] == '\n'))
                {
                    segment = StringView(segment.Data(), segment.Length() - 1);
                }
                if (segment.IsEmpty()) { continue; }
                X12Segment parsed;
                SizeType i = 0;
                while (i < segment.Length() && segment[i] != '*') { ++i; }
                parsed.Tag = String(StringView(segment.Data(), i));
                if (!ValidTag(parsed.Tag)) { return Fail(error, "invalid segment tag"); }
                for (SizeType j = 0; j < parsed.Tag.Length(); ++j)
                {
                    if (parsed.Tag[j] >= 'a' && parsed.Tag[j] <= 'z')
                    {
                        return Fail(error, "lowercase segment tag");
                    }
                }
                while (i < segment.Length())
                {
                    ++i;  // '*'
                    const SizeType begin = i;
                    while (i < segment.Length() && segment[i] != '*') { ++i; }
                    parsed.Elements.PushBack(String(StringView(segment.Data() + begin, i - begin)));
                }
                document.Segments.PushBack(std::move(parsed));
            }
            if (document.Segments.Count() < 2) { return Fail(error, "too few segments"); }
            if (document.Segments[0].Tag != String("ISA"))
            {
                return Fail(error, "missing ISA");
            }
            if (document.Segments.Back().Tag != String("IEA"))
            {
                return Fail(error, "missing IEA");
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 X12 文本（段末带 ~）。</summary>
        /// <param name="document">交换文档。</param>
        /// <returns>X12 文本；非法段时返回空串。</returns>
        [[nodiscard]] static String Write(const X12Document& document)
        {
            if (document.Segments.Count() < 2 ||
                document.Segments[0].Tag != String("ISA") ||
                document.Segments.Back().Tag != String("IEA"))
            {
                return String();
            }
            String output;
            for (const X12Segment& segment : document.Segments)
            {
                if (!ValidTag(segment.Tag)) { return String(); }
                output.Append(segment.Tag);
                for (const String& element : segment.Elements)
                {
                    output.PushBack('*');
                    output.Append(element);
                }
                output.PushBack('~');
            }
            return output;
        }

    private:
        static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static bool ValidTag(StringView tag)
        {
            if (tag.Length() < 2 || tag.Length() > 3) { return false; }
            const SizeType tagLength = tag.Length();
            for (SizeType i = 0; i < tagLength; ++i)
            {
                const char ch = tag[i];
                if (!((ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9'))) { return false; }
            }
            return true;
        }
    };
}  // namespace ASL::Formats
#endif
