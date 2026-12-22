// ASL/Formats/AbcNotation.h
// ABC 记谱法文件头
#ifndef ASL_FORMATS_ABCNOTATION_H
#define ASL_FORMATS_ABCNOTATION_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>ABC 谱头部字段。</summary>
    struct AbcNotationDocument
    {
        /// <summary>X: 参考号。</summary>
        String Reference;
        /// <summary>T: 标题。</summary>
        String Title;
        /// <summary>M: 拍号（如 4/4）。</summary>
        String Meter;
        /// <summary>L: 默认音符时值（如 1/8）。</summary>
        String DefaultNoteLength;
        /// <summary>K: 调号，标志头部结束。</summary>
        String Key;
        /// <summary>识别到的头部字段行数。</summary>
        SizeType HeaderCount = 0;
    };

    /// <summary>ABC 记谱法解析器。</summary>
    /// <remarks>
    /// ABC 是纯文本记谱：头部是若干 "字母:值" 行，X 为编号、T 为标题、
    /// M 为拍号、L 为默认时值、K 为调号（必须存在且是最后一条头部字段），
    /// 之后才是音符正文。以 % 开头的行为注释。本类只取头部字段，不解析音符。
    /// </remarks>
    class AbcNotation final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AbcNotation() = delete;
        /// <summary>解析 ABC 头部字段。</summary>
        /// <param name="text">文件全文。</param>
        /// <param name="document">输出摘要。</param>
        /// <returns>识别到的头部字段行数。</returns>
        static SizeType Parse(StringView text, AbcNotationDocument& document)
        {
            AbcNotationDocument result;
            const Collections::List<StringView> lines = text.Split('\n');
            bool inBody = false;
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                const StringView line = lines[index].Trim();
                if (line.IsEmpty() || line.Data()[0] == '%') { continue; }
                if (inBody || line.Length() < 2 || line.Data()[1] != ':') { continue; }
                const char field = line.Data()[0];
                const StringView value = line.SubView(2).Trim();
                if (field == 'X') { result.Reference = String(value); }
                else if (field == 'T') { result.Title = String(value); }
                else if (field == 'M') { result.Meter = String(value); }
                else if (field == 'L') { result.DefaultNoteLength = String(value); }
                else if (field == 'K') { result.Key = String(value); inBody = true; }
                else { continue; }
                ++result.HeaderCount;
            }
            document = std::move(result);
            return document.HeaderCount;
        }
        /// <summary>粗略判断是否为 ABC 谱。</summary>
        /// <param name="text">文件全文。</param>
        /// <returns>含 K: 字段返回 true。</returns>
        [[nodiscard]] static bool IsValid(StringView text) noexcept
        {
            return text.Contains(StringView("K:"));
        }
        /// <summary>判断是否取到了调号。</summary>
        /// <param name="document">摘要。</param>
        /// <returns>K: 字段非空返回 true。</returns>
        [[nodiscard]] static bool HasKeyField(const AbcNotationDocument& document) noexcept
        {
            return !document.Key.IsEmpty();
        }
    };
}
#endif  // ASL_FORMATS_ABCNOTATION_H
