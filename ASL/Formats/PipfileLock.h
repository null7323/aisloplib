// ASL/Formats/PipfileLock.h
// Python 包管理器锁文件 Pipfile.lock
#ifndef ASL_FORMATS_PIPFILELOCK_H
#define ASL_FORMATS_PIPFILELOCK_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Pipfile.lock 摘要。</summary>
    struct PipfileLockFields
    {
        /// <summary>default 段里的包数（按 version 字段计）。</summary>
        SizeType DefaultCount = 0;
        /// <summary>develop 段里的包数（按 version 字段计）。</summary>
        SizeType DevelopCount = 0;
        /// <summary>第一个 version 字段的取值，如 ==2.0.1。</summary>
        String FirstVersion;
        /// <summary>是否出现 _meta 里的 sha256 字段。</summary>
        bool HasMetaHash = false;
    };

    /// <summary>Pipfile.lock 轻量扫描器。</summary>
    /// <remarks>
    /// 文件是 JSON：_meta 记录 pipfile-spec 与 hash，default / develop 两个对象各自
    /// 保存一份包表。扫描时按出现顺序记下当前所属段，落在 default 或 develop 段内的
    /// version 字段才计为包条目。
    /// </remarks>
    class PipfileLock final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PipfileLock() = delete;
        /// <summary>扫描 Pipfile.lock 文本。</summary>
        /// <param name="text">文件文本。</param>
        /// <param name="fields">输出摘要。</param>
        /// <returns>default 或 develop 段至少解析到一个包时返回 true。</returns>
        static bool Parse(StringView text, PipfileLockFields& fields)
        {
            if (text.IsEmpty()) { return false; }
            PipfileLockFields result;
            result.HasMetaHash = text.Contains(StringView("\"sha256\""));
            Int32 section = 0;
            SizeType cursor = 0;
            const SizeType textLength = text.Length();
            while (cursor < textLength)
            {
                if (text[cursor] != '"')
                {
                    ++cursor;
                    continue;
                }
                const SizeType close = text.IndexOf('"', cursor + 1);
                if (close == StringView::NPos) { break; }
                const StringView token = text.SubString(cursor + 1, close - cursor - 1);
                if (token == "default") { section = 1; }
                else if (token == "develop") { section = 2; }
                else if (token == "version" && section != 0)
                {
                    const SizeType value = text.IndexOf('"', close + 1);
                    if (value != StringView::NPos)
                    {
                        const SizeType end = text.IndexOf('"', value + 1);
                        if (end != StringView::NPos)
                        {
                            if (section == 1) { ++result.DefaultCount; }
                            else { ++result.DevelopCount; }
                            if (result.FirstVersion.IsEmpty())
                            {
                                result.FirstVersion = String(text.SubString(value + 1, end - value - 1));
                            }
                            cursor = end + 1;
                            continue;
                        }
                    }
                }
                cursor = close + 1;
            }
            fields = std::move(result);
            return fields.DefaultCount > 0 || fields.DevelopCount > 0;
        }
        /// <summary>判断是否有开发依赖。</summary>
        /// <param name="fields">字段。</param>
        /// <returns>develop 段非空时返回 true。</returns>
        [[nodiscard]] static bool HasDevelop(const PipfileLockFields& fields) noexcept
        {
            return fields.DevelopCount > 0;
        }
    };
}
#endif  // ASL_FORMATS_PIPFILELOCK_H
