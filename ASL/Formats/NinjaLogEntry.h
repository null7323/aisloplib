// ASL/Formats/NinjaLogEntry.h
// Ninja 构建日志 .ninja_log
#ifndef ASL_FORMATS_NINJALOGENTRY_H
#define ASL_FORMATS_NINJALOGENTRY_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>.ninja_log 摘要。</summary>
    struct NinjaLogFields
    {
        /// <summary>条目数（不含 # ninja log 头行）。</summary>
        SizeType EntryCount = 0;
        /// <summary>头行声明的版本，如 5。</summary>
        String HeaderVersion;
        /// <summary>首条记录的起始时间（毫秒）。</summary>
        UInt64 FirstStart = 0;
        /// <summary>首条记录的结束时间（毫秒）。</summary>
        UInt64 FirstEnd = 0;
        /// <summary>首条记录的输出文件路径。</summary>
        String FirstOutput;
    };

    /// <summary>.ninja_log 解析器。</summary>
    /// <remarks>
    /// 首行是 "# ninja log v5" 形式的版本声明，其后每条记录由制表符分成五列：
    /// 起始毫秒、结束毫秒、输出文件 mtime、输出路径、命令哈希。列数不足的行
    /// （例如被截断的尾部）直接跳过。
    /// </remarks>
    class NinjaLogEntry final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NinjaLogEntry() = delete;
        /// <summary>解析 .ninja_log 文本。</summary>
        /// <param name="text">文件文本。</param>
        /// <param name="fields">输出摘要。</param>
        /// <returns>条目数。</returns>
        static SizeType Parse(StringView text, NinjaLogFields& fields)
        {
            NinjaLogFields result;
            const Collections::List<StringView> lines = text.Split('\n');
            for (SizeType index = 0; index < lines.Count(); ++index)
            {
                const StringView line = lines[index].TrimEnd();
                if (line.IsEmpty()) { continue; }
                if (line.StartsWith(StringView("# ninja log v")))
                {
                    result.HeaderVersion = String(line.SubString(13));
                    continue;
                }
                if (line[0] == '#') { continue; }
                const Collections::List<StringView> parts = line.Split('\t');
                if (parts.Count() < 5) { continue; }
                if (result.EntryCount == 0)
                {
                    result.FirstStart = ToNumber(parts[0]);
                    result.FirstEnd = ToNumber(parts[1]);
                    result.FirstOutput = String(parts[3]);
                }
                ++result.EntryCount;
            }
            fields = std::move(result);
            return fields.EntryCount;
        }
        /// <summary>计算首条记录的耗时。</summary>
        /// <param name="fields">字段。</param>
        /// <returns>结束减起始的毫秒数；数据异常时返回 0。</returns>
        [[nodiscard]] static UInt64 FirstDuration(const NinjaLogFields& fields) noexcept
        {
            return fields.FirstEnd >= fields.FirstStart ? fields.FirstEnd - fields.FirstStart : 0;
        }
    private:
        /// <summary>把纯数字文本转成整数。</summary>
        /// <param name="text">纯数字文本。</param>
        /// <returns>数值；非数字字符按 0 处理。</returns>
        static UInt64 ToNumber(StringView text) noexcept
        {
            UInt64 value = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char ch = text[index];
                if (ch < '0' || ch > '9') { break; }
                value = value * 10 + static_cast<UInt64>(ch - '0');
            }
            return value;
        }
    };
}
#endif  // ASL_FORMATS_NINJALOGENTRY_H
