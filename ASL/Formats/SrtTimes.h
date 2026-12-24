// ASL/Formats/SrtTimes.h
// SubRip 字幕时间轴
#ifndef ASL_FORMATS_SRTTIMES_H
#define ASL_FORMATS_SRTTIMES_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>一条 SRT 字幕。</summary>
    struct SrtSubtitleCue
    {
        /// <summary>字幕序号（文件里写的那个）。</summary>
        SizeType Index = 0;
        /// <summary>起始时间文本。</summary>
        String Start;
        /// <summary>结束时间文本。</summary>
        String End;
        /// <summary>正文（多行以换行拼接）。</summary>
        String Text;
    };

    /// <summary>SRT 字幕摘要。</summary>
    struct SrtDocument
    {
        /// <summary>字幕列表。</summary>
        Collections::List<SrtSubtitleCue> Cues;
    };

    /// <summary>SubRip 字幕解析器。</summary>
    /// <remarks>
    /// 每块由"序号行 + 时间轴行 + 若干正文行 + 空行"组成。
    /// 时间轴形如 00:00:01,000 --> 00:00:03,000，逗号是毫秒分隔符；
    /// 正文可能跨多行，因此只在遇到空行时才结束当前字幕。
    /// </remarks>
    class SrtTimes final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SrtTimes() = delete;
        /// <summary>解析 SRT 文本。</summary>
        /// <param name="text">文本。</param>
        /// <param name="document">输出摘要。</param>
        /// <returns>字幕条数。</returns>
        static SizeType Parse(StringView text, SrtDocument& document)
        {
            SrtDocument result;
            const Collections::List<StringView> lines = text.Split('\n');
            SrtSubtitleCue current;
            bool open = false;
            SizeType pendingIndex = 0;
            SizeType sequence = 0;
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                const StringView line = lines[index].Trim();
                if (line.IsEmpty())
                {
                    if (open)
                    {
                        result.Cues.PushBack(std::move(current));
                        current = SrtSubtitleCue();
                        open = false;
                    }
                    continue;
                }
                const SizeType arrow = line.IndexOf(StringView("-->"));
                if (arrow != StringView::NPos)
                {
                    if (open)
                    {
                        result.Cues.PushBack(std::move(current));
                        current = SrtSubtitleCue();
                    }
                    ++sequence;
                    current.Index = pendingIndex != 0 ? pendingIndex : sequence;
                    current.Start = String(line.SubString(0, arrow).Trim());
                    StringView rest = line.SubString(arrow + 3).Trim();
                    const SizeType space = rest.IndexOf(' ');
                    current.End = String(space == StringView::NPos ? rest : rest.SubString(0, space));
                    open = true;
                    pendingIndex = 0;
                    continue;
                }
                if (!open)
                {
                    if (IsDigits(line)) { pendingIndex = static_cast<SizeType>(ToNumber(line)); }
                    continue;
                }
                if (!current.Text.IsEmpty()) { current.Text.PushBack('\n'); }
                current.Text.Append(line);
            }
            if (open) { result.Cues.PushBack(std::move(current)); }
            document = std::move(result);
            return document.Cues.Count();
        }
        /// <summary>把 SRT 时间戳换算成毫秒。</summary>
        /// <param name="text">形如 00:00:01,000 的文本。</param>
        /// <returns>毫秒数；无法解析返回 0。</returns>
        [[nodiscard]] static Int64 ParseTimestamp(StringView text) noexcept
        {
            Int64 parts[4] = {0, 0, 0, 0};
            SizeType slot = 0;
            Int64 value = 0;
            bool hasValue = false;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char ch = text.Data()[index];
                if (ch >= '0' && ch <= '9')
                {
                    value = value * 10 + static_cast<Int64>(ch - '0');
                    hasValue = true;
                    continue;
                }
                if (hasValue && slot < 4)
                {
                    parts[slot] = value;
                    ++slot;
                    value = 0;
                    hasValue = false;
                }
            }
            if (hasValue && slot < 4) { parts[slot] = value; }
            return parts[0] * 3600000 + parts[1] * 60000 + parts[2] * 1000 + parts[3];
        }
    private:
        /// <summary>判断是否全为数字。</summary>
        /// <param name="text">文本。</param>
        /// <returns>非空且全为数字返回 true。</returns>
        static bool IsDigits(StringView text) noexcept
        {
            if (text.IsEmpty()) { return false; }
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char ch = text.Data()[index];
                if (ch < '0' || ch > '9') { return false; }
            }
            return true;
        }
        /// <summary>把纯数字文本转成整数。</summary>
        /// <param name="text">文本。</param>
        /// <returns>数值。</returns>
        static UInt64 ToNumber(StringView text) noexcept
        {
            UInt64 value = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                value = value * 10 + static_cast<UInt64>(text.Data()[index] - '0');
            }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_SRTTIMES_H
