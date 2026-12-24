#pragma once

// ============================================================================
//  ASL/Configuration/Configuration.h
//  Configuration 模块汇总头（已合并原 *Fast.h 工具类）
// ============================================================================

// ---- 合并自 Configuration/EnvExpandFast.h ----
// ============================================================================
//  ASL/Configuration/EnvExpandFast.h
//  环境变量风格展开：$VAR、${VAR} 与 $$ 转义，回调解析单遍写出
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  配置文件、容器启动参数与模板常包含 $NAME 或 ${NAME} 占位符。先正则
//  查找再分段拼接会产生多份临时串；本文件单遍扫描文本，识别合法变量名
//  后一次回调取得替换视图并直接追加到输出，未闭合或非法形式原样保留，
//  $$ 输出单个 $，并附带表驱动重载便于测试与静态配置。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Configuration
{
    /// <summary>环境变量占位符展开工具。</summary>
    class EnvExpandFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        EnvExpandFast() = delete;

        /// <summary>判断名称是否由字母/下划线开头且仅含字母数字下划线。</summary>
        /// <param name="name">变量名。</param>
        /// <returns>合法返回 true；空串或含非法字符返回 false。</returns>
        [[nodiscard]] static bool IsValidName(StringView name) noexcept
        {
            if (name.IsEmpty() || !IsNameStart(name[0])) { return false; }
            for (SizeType i = 1; i < name.Length(); ++i)
            {
                if (!IsNamePart(name[i])) { return false; }
            }
            return true;
        }

        /// <summary>使用回调解析变量并展开文本。</summary>
        /// <typeparam name="TResolver">可调用类型，接收变量名 StringView 并返回 StringView 替换值。</typeparam>
        /// <param name="text">含占位符的文本。</param>
        /// <param name="resolve">变量解析回调；未知变量返回空视图表示展开为空。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        template <typename TResolver>
        [[nodiscard]] static SizeType Expand(StringView text, TResolver resolve,
                                              String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            const SizeType length = text.Length();
            SizeType i = 0;
            while (i < length)
            {
                const char ch = text[i];
                if (ch != '$')
                {
                    output.PushBack(ch);
                    ++i;
                    continue;
                }
                if (i + 1 >= length)
                {
                    output.PushBack('$');
                    ++i;
                    continue;
                }
                const char next = text[i + 1];
                if (next == '$')
                {
                    output.PushBack('$');
                    i += 2;
                    continue;
                }
                if (next == '{')
                {
                    SizeType close = i + 2;
                    while (close < length && text[close] != '}') { ++close; }
                    if (close < length)
                    {
                        const StringView name = text.SubView(i + 2, close - (i + 2));
                        if (IsValidName(name))
                        {
                            AppendView(output, resolve(name));
                            i = close + 1;
                            continue;
                        }
                    }
                    output.PushBack('$');
                    ++i;
                    continue;
                }
                if (IsNameStart(next))
                {
                    SizeType end = i + 2;
                    while (end < length && IsNamePart(text[end])) { ++end; }
                    const StringView name = text.SubView(i + 1, end - (i + 1));
                    AppendView(output, resolve(name));
                    i = end;
                    continue;
                }
                output.PushBack('$');
                ++i;
            }
            return output.Length();
        }

        /// <summary>使用名称/值表展开文本（同名取第一次出现）。</summary>
        /// <param name="text">含占位符的文本。</param>
        /// <param name="names">变量名数组。</param>
        /// <param name="values">变量值数组，与 names 等长。</param>
        /// <param name="count">表项个数。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType ExpandTable(StringView text,
                                                    const StringView* names,
                                                    const StringView* values,
                                                    SizeType count,
                                                    String& output)
        {
            auto lookup = [names, values, count](StringView name) -> StringView
            {
                if (names == nullptr || values == nullptr) { return StringView(); }
                for (SizeType i = 0; i < count; ++i)
                {
                    if (names[i] == name) { return values[i]; }
                }
                return StringView();
            };
            return Expand(text, lookup, output);
        }

    private:
        [[nodiscard]] static bool IsNameStart(char ch) noexcept
        {
            return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || ch == '_';
        }

        [[nodiscard]] static bool IsNamePart(char ch) noexcept
        {
            return IsNameStart(ch) || (ch >= '0' && ch <= '9');
        }

        static void AppendView(String& output, StringView value)
        {
            if (value.IsEmpty()) { return; }
            output.Reserve(output.Length() + value.Length());
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i)
            {
                output.PushBack(value[i]);
            }
        }
    };
}  // namespace ASL::Configuration

// ---- 合并自 Configuration/IniScanFast.h ----
// ============================================================================
//  ASL/Configuration/IniScanFast.h
//  INI 配置快速扫描：单遍分行、节跟踪、注释跳过与首匹配查询
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  工具配置与插件设置常用轻量 INI 文本。逐字符状态机在本场景过重，而
//  简单的按 '=' 切分又漏掉节上下文与行号定位。本文件按行扫描：跳过 UTF-8
//  BOM、空行与 ';'/'#' 注释，识别 [section] 并跟踪当前节，在首个 '=' 处
//  拆分键值并去除首尾空白，错误携带行号且失败不修改既有条目列表。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Configuration
{
    /// <summary>INI 文件解析器与条目查询工具。</summary>
    class IniScanFast final
    {
    public:
        /// <summary>解析出的一条键值配置项。</summary>
        struct Entry
        {
            /// <summary>所属节名（全局节为空串）。</summary>
            String Section;
            /// <summary>键名（已去除两端空白）。</summary>
            String Key;
            /// <summary>值文本（已去除两端空白，保留内部内容）。</summary>
            String Value;
            /// <summary>物理行号（从 1 开始，含注释与空行）。</summary>
            SizeType Line = 0;
        };

        /// <summary>静态类，禁止实例化。</summary>
        IniScanFast() = delete;

        /// <summary>解析 INI 文本为条目列表。</summary>
        /// <param name="text">INI 文本。</param>
        /// <param name="output">成功时覆盖写入条目；失败保持不变。</param>
        /// <param name="error">可选：失败时写入含行号的错误说明。</param>
        /// <returns>全部行合法返回 true；空节名、未闭合节头或缺少等号返回 false。</returns>
        static bool Parse(StringView text, Collections::List<Entry>& output,
                           String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Collections::List<Entry> collected;
            String section;
            SizeType pos = 0;
            if (text.Length() >= 3 &&
                static_cast<UInt8>(text[0]) == 0xEFu &&
                static_cast<UInt8>(text[1]) == 0xBBu &&
                static_cast<UInt8>(text[2]) == 0xBFu)
            {
                pos = 3;
            }
            SizeType lineNumber = 0;
            const SizeType textLength = text.Length();
            while (pos < textLength)
            {
                SizeType end = pos;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r')
                {
                    ++end;
                }
                ++lineNumber;
                const StringView line = Trim(text.SubView(pos, end - pos));
                if (end < text.Length())
                {
                    if (text[end] == '\r' && end + 1 < text.Length() &&
                        text[end + 1] == '\n')
                    {
                        pos = end + 2;
                    }
                    else
                    {
                        pos = end + 1;
                    }
                }
                else
                {
                    pos = text.Length();
                }
                if (line.IsEmpty() || line[0] == ';' || line[0] == '#') { continue; }
                if (line[0] == '[')
                {
                    if (line[line.Length() - 1] != ']' || line.Length() <= 2)
                    {
                        return Fail(error, lineNumber, "invalid section header");
                    }
                    const StringView name = Trim(line.SubView(1, line.Length() - 2));
                    if (name.IsEmpty())
                    {
                        return Fail(error, lineNumber, "empty section name");
                    }
                    section = String(name);
                    continue;
                }
                const SizeType equals = line.IndexOf('=');
                if (equals == InvalidIndex)
                {
                    return Fail(error, lineNumber, "missing '='");
                }
                const StringView key = Trim(line.SubView(0, equals));
                if (key.IsEmpty())
                {
                    return Fail(error, lineNumber, "empty key");
                }
                Entry entry;
                entry.Section = section;
                entry.Key = String(key);
                entry.Value = String(Trim(line.SubView(equals + 1)));
                entry.Line = lineNumber;
                collected.PushBack(std::move(entry));
            }
            output = std::move(collected);
            return true;
        }

        /// <summary>按节名与键名查询首个匹配值。</summary>
        /// <param name="entries">已解析条目列表。</param>
        /// <param name="section">节名，全局节传空视图。</param>
        /// <param name="key">键名（区分大小写精确匹配）。</param>
        /// <param name="value">命中时写入值副本，未命中保持不变。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] static bool TryGet(const Collections::List<Entry>& entries,
                                          StringView section, StringView key,
                                          String& value)
        {
            for (SizeType i = 0; i < entries.Count(); ++i)
            {
                if (StringView(entries[i].Section) == section &&
                    StringView(entries[i].Key) == key)
                {
                    value = entries[i].Value;
                    return true;
                }
            }
            return false;
        }

    private:
        static StringView Trim(StringView text) noexcept
        {
            SizeType begin = 0;
            SizeType end = text.Length();
            while (begin < end && (text[begin] == ' ' || text[begin] == '\t')) { ++begin; }
            while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t')) { --end; }
            return StringView(text.Data() + begin, end - begin);
        }

        static bool Fail(String* error, SizeType line, const char* message)
        {
            if (error != nullptr)
            {
                *error = String("line ") + String(std::to_string(line).c_str()) +
                         String(": ") + String(message);
            }
            return false;
        }
    };
}  // namespace ASL::Configuration

// ---- 合并自 Configuration/SettingMergeFast.h ----
// ============================================================================
//  ASL/Configuration/SettingMergeFast.h
//  分层配置合并：有序键值表查找、覆盖合并与变更计数
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  默认配置与环境/用户覆盖常按升序键表保存。逐项线性搜索与临时字典会
//  带来 O(n²) 或分配开销；本文件用二分查找与双指针归并生成生效配置，
//  同键时覆盖层优先，并统计新增或被改动的配置项数量。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Configuration
{
    /// <summary>有序配置键值表的查询与分层合并工具。</summary>
    class SettingMergeFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SettingMergeFast() = delete;

        /// <summary>在升序配置表中二分查找键。</summary>
        /// <param name="keys">升序键数组。</param>
        /// <param name="values">值数组。</param>
        /// <param name="count">条目数。</param>
        /// <param name="key">目标键。</param>
        /// <param name="value">成功时写入值。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] static bool Lookup(const StringView* keys,
                                           const UInt64* values,
                                           SizeType count, StringView key,
                                           UInt64& value) noexcept
        {
            if (keys == nullptr || values == nullptr || count == 0)
            {
                return false;
            }
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType mid = low + (high - low) / 2;
                const Int32 cmp = Compare(keys[mid], key);
                if (cmp < 0) { low = mid + 1; }
                else { high = mid; }
            }
            if (low < count && Compare(keys[low], key) == 0)
            {
                value = values[low];
                return true;
            }
            return false;
        }

        /// <summary>合并默认层与覆盖层（覆盖层优先）。</summary>
        /// <param name="baseKeys">默认层升序键数组。</param>
        /// <param name="baseValues">默认层值数组。</param>
        /// <param name="baseCount">默认层条目数。</param>
        /// <param name="overrideKeys">覆盖层升序键数组。</param>
        /// <param name="overrideValues">覆盖层值数组。</param>
        /// <param name="overrideCount">覆盖层条目数。</param>
        /// <param name="outKeys">输出升序键数组。</param>
        /// <param name="outValues">输出值数组。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>实际写出条目数；参数非法返回 0。</returns>
        [[nodiscard]] static SizeType Merge(
            const StringView* baseKeys, const UInt64* baseValues,
            SizeType baseCount, const StringView* overrideKeys,
            const UInt64* overrideValues, SizeType overrideCount,
            StringView* outKeys, UInt64* outValues, SizeType capacity) noexcept
        {
            if (outKeys == nullptr || outValues == nullptr || capacity == 0 ||
                (baseCount > 0 &&
                 (baseKeys == nullptr || baseValues == nullptr)) ||
                (overrideCount > 0 &&
                 (overrideKeys == nullptr || overrideValues == nullptr)))
            {
                return 0;
            }
            SizeType i = 0;
            SizeType j = 0;
            SizeType written = 0;
            while ((i < baseCount || j < overrideCount) && written < capacity)
            {
                Int32 cmp = 1;
                if (i < baseCount && j < overrideCount)
                {
                    cmp = Compare(baseKeys[i], overrideKeys[j]);
                }
                else if (i >= baseCount)
                {
                    cmp = 1;
                }
                else
                {
                    cmp = -1;
                }
                if (cmp < 0)
                {
                    outKeys[written] = baseKeys[i];
                    outValues[written] = baseValues[i];
                    ++i;
                }
                else if (cmp > 0)
                {
                    outKeys[written] = overrideKeys[j];
                    outValues[written] = overrideValues[j];
                    ++j;
                }
                else
                {
                    outKeys[written] = overrideKeys[j];
                    outValues[written] = overrideValues[j];
                    ++i;
                    ++j;
                }
                ++written;
            }
            return written;
        }

        /// <summary>统计覆盖层带来的新增或值变更项数。</summary>
        /// <param name="baseKeys">默认层升序键数组。</param>
        /// <param name="baseValues">默认层值数组。</param>
        /// <param name="baseCount">默认层条目数。</param>
        /// <param name="overrideKeys">覆盖层升序键数组。</param>
        /// <param name="overrideValues">覆盖层值数组。</param>
        /// <param name="overrideCount">覆盖层条目数。</param>
        /// <returns>新增或改写的配置项数。</returns>
        [[nodiscard]] static SizeType CountOverrides(
            const StringView* baseKeys, const UInt64* baseValues,
            SizeType baseCount, const StringView* overrideKeys,
            const UInt64* overrideValues, SizeType overrideCount) noexcept
        {
            if (overrideKeys == nullptr || overrideValues == nullptr)
            {
                return 0;
            }
            SizeType changes = 0;
            for (SizeType j = 0; j < overrideCount; ++j)
            {
                UInt64 existing = 0;
                if (!Lookup(baseKeys, baseValues, baseCount, overrideKeys[j],
                            existing) ||
                    existing != overrideValues[j])
                {
                    ++changes;
                }
            }
            return changes;
        }

    private:
        [[nodiscard]] static Int32 Compare(StringView left,
                                             StringView right) noexcept
        {
            const SizeType limit = left.Length() < right.Length()
                                 ? left.Length() : right.Length();
            for (SizeType i = 0; i < limit; ++i)
            {
                const unsigned char a = static_cast<unsigned char>(left[i]);
                const unsigned char b = static_cast<unsigned char>(right[i]);
                if (a != b) { return a < b ? -1 : 1; }
            }
            if (left.Length() == right.Length()) { return 0; }
            return left.Length() < right.Length() ? -1 : 1;
        }
    };
}  // namespace ASL::Configuration
