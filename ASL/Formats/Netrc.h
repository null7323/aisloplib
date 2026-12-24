// ============================================================================
//  ASL/Formats/Netrc.h
//  .netrc 文件解析与生成（ftp/curl 常用的登录凭据配置）。
//
//  语法要点：
//    * 记录以 machine <名称> 或 default 开始，随后跟 login/password/account；
//    * macdef <名称> 后直到空行为止的文本作为宏体；
//    * 行首 '#' 视为注释；字段顺序不限；token 以空白分隔；
//    * 值中不允许空白（与 netrc 原始格式一致），Find 支持 default 回退。
// ============================================================================
#ifndef ASL_FORMATS_NETRC_H
#define ASL_FORMATS_NETRC_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>一条 netrc 凭据记录。</summary>
    struct NetrcEntry
    {
        /// <summary>机器名；default 记录固定为 "default"。</summary>
        String Machine;
        /// <summary>登录名。</summary>
        String Login;
        /// <summary>密码。</summary>
        String Password;
        /// <summary>账号（可选）。</summary>
        String Account;
        /// <summary>宏名称（macdef）。</summary>
        String MacdefName;
        /// <summary>宏体（多行，原样保存，不含结尾空行）。</summary>
        String MacdefBody;

        /// <summary>是否为 default 记录。</summary>
        /// <returns>机器名为 default 返回 true。</returns>
        [[nodiscard]] bool IsDefault() const noexcept
        {
            return Machine == String("default");
        }
    };

    /// <summary>.netrc 文档。</summary>
    class Netrc
    {
    public:
        /// <summary>记录列表（按出现顺序）。</summary>
        Collections::List<NetrcEntry> Entries;

        /// <summary>追加一条记录。</summary>
        /// <param name="entry">记录。</param>
        void Add(NetrcEntry entry) { Entries.PushBack(std::move(entry)); }

        /// <summary>查找指定机器的记录（先精确匹配，再回退 default）。</summary>
        /// <param name="machine">机器名（主机名）。</param>
        /// <returns>记录指针；找不到返回 nullptr。</returns>
        [[nodiscard]] const NetrcEntry* Find(StringView machine) const
        {
            const SizeType EntriesCount = Entries.Count();
            for (SizeType index = 0; index < EntriesCount; ++index)
            {
                if (StringView(Entries[index].Machine) == machine) { return &Entries[index]; }
            }
            for (SizeType index = 0; index < Entries.Count(); ++index)
            {
                if (Entries[index].IsDefault()) { return &Entries[index]; }
            }
            return nullptr;
        }

        /// <summary>解析 .netrc 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="out">解析结果；失败时保持不变。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, Netrc& out)
        {
            Parser parser(text);
            Netrc result;
            if (!parser.ParseAll(result)) { return false; }
            out = std::move(result);
            return true;
        }

        /// <summary>生成 .netrc 文本。</summary>
        /// <returns>文本。</returns>
        [[nodiscard]] String ToString() const
        {
            String output;
            for (SizeType index = 0; index < Entries.Count(); ++index)
            {
                const NetrcEntry& entry = Entries[index];
                if (entry.IsDefault()) { output.Append("default\n"); }
                else
                {
                    output.Append("machine ");
                    output.Append(entry.Machine);
                    output.PushBack('\n');
                }
                if (!entry.Login.IsEmpty())
                {
                    output.Append("  login ");
                    output.Append(entry.Login);
                    output.PushBack('\n');
                }
                if (!entry.Password.IsEmpty())
                {
                    output.Append("  password ");
                    output.Append(entry.Password);
                    output.PushBack('\n');
                }
                if (!entry.Account.IsEmpty())
                {
                    output.Append("  account ");
                    output.Append(entry.Account);
                    output.PushBack('\n');
                }
                if (!entry.MacdefName.IsEmpty())
                {
                    output.Append("  macdef ");
                    output.Append(entry.MacdefName);
                    output.PushBack('\n');
                    output.Append(entry.MacdefBody);
                    output.Append("\n\n");
                }
            }
            return output;
        }

    private:
        /// <summary>游标式解析器。</summary>
        struct Parser
        {
            /// <summary>输入文本。</summary>
            String text;
            /// <summary>当前下标。</summary>
            SizeType pos = 0;

            /// <summary>构造解析器。</summary>
            /// <param name="source">输入。</param>
            explicit Parser(StringView source) : text(source) {}

            /// <summary>是否到达末尾。</summary>
            /// <returns>末尾返回 true。</returns>
            [[nodiscard]] bool AtEnd() const noexcept { return pos >= text.Length(); }

            /// <summary>当前字符。</summary>
            /// <returns>字符；越界返回 '\0'。</returns>
            [[nodiscard]] char Peek() const noexcept
            {
                return pos < text.Length() ? text.Data()[pos] : '\0';
            }

            /// <summary>跳过空白与行首注释（不跨过换行）。</summary>
            void SkipSpaces()
            {
                while (!AtEnd())
                {
                    const char c = Peek();
                    if (c == ' ' || c == '\t' || c == '\r')
                    {
                        ++pos;
                        continue;
                    }
                    break;
                }
            }

            /// <summary>跳过整行（含换行）。</summary>
            void SkipLine()
            {
                while (!AtEnd() && Peek() != '\n') { ++pos; }
                if (!AtEnd()) { ++pos; }
            }

            /// <summary>跳过空白、换行与注释行。</summary>
            void SkipIgnorable()
            {
                while (!AtEnd())
                {
                    SkipSpaces();
                    if (AtEnd()) { return; }
                    if (Peek() == '\n')
                    {
                        ++pos;
                        continue;
                    }
                    if (Peek() == '#' && (pos == 0 || text.Data()[pos - 1] == '\n'))
                    {
                        SkipLine();
                        continue;
                    }
                    return;
                }
            }

            /// <summary>读取一个 token。</summary>
            /// <param name="token">输出。</param>
            /// <returns>读到返回 true。</returns>
            bool ReadToken(String& token)
            {
                token = String();
                SkipSpaces();
                while (!AtEnd())
                {
                    const char c = Peek();
                    if (c == ' ' || c == '\t' || c == '\r' || c == '\n') { break; }
                    token.PushBack(c);
                    ++pos;
                }
                return !token.IsEmpty();
            }

            /// <summary>读取 macdef 主体（直到空行）。</summary>
            /// <param name="body">输出主体。</param>
            void ReadMacdefBody(String& body)
            {
                body = String();
                if (!AtEnd() && Peek() == '\n') { ++pos; }
                while (!AtEnd())
                {
                    const SizeType lineStart = pos;
                    SizeType lineEnd = pos;
                    while (lineEnd < text.Length() && text.Data()[lineEnd] != '\n') { ++lineEnd; }
                    SizeType contentStart = lineStart;
                    SizeType contentEnd = lineEnd;
                    if (contentEnd > contentStart && text.Data()[contentEnd - 1] == '\r')
                    {
                        --contentEnd;
                    }
                    while (contentStart < contentEnd &&
                           (text.Data()[contentStart] == ' ' || text.Data()[contentStart] == '\t'))
                    {
                        ++contentStart;
                    }
                    while (contentEnd > contentStart &&
                           (text.Data()[contentEnd - 1] == ' ' || text.Data()[contentEnd - 1] == '\t'))
                    {
                        --contentEnd;
                    }
                    if (contentStart == contentEnd)
                    {
                        // 空行（或仅空白）：宏结束，吞掉换行
                        pos = lineEnd < text.Length() ? lineEnd + 1 : lineEnd;
                        return;
                    }
                    if (!body.IsEmpty()) { body.PushBack('\n'); }
                    body.Append(StringView(text.Data() + contentStart, contentEnd - contentStart));
                    pos = lineEnd < text.Length() ? lineEnd + 1 : lineEnd;
                }
            }

            /// <summary>解析全部记录。</summary>
            /// <param name="out">输出文档。</param>
            /// <returns>成功返回 true。</returns>
            bool ParseAll(Netrc& out)
            {
                NetrcEntry current;
                bool haveEntry = false;
                while (true)
                {
                    SkipIgnorable();
                    if (AtEnd()) { break; }
                    String keyword;
                    if (!ReadToken(keyword)) { break; }
                    if (keyword == String("machine") || keyword == String("default"))
                    {
                        if (haveEntry) { out.Entries.PushBack(current); }
                        current = NetrcEntry();
                        if (keyword == String("default"))
                        {
                            current.Machine = String("default");
                        }
                        else
                        {
                            String name;
                            SkipSpaces();
                            if (!ReadToken(name)) { return false; }
                            current.Machine = name;
                        }
                        haveEntry = true;
                        continue;
                    }
                    if (!haveEntry) { return false; }
                    if (keyword == String("login"))
                    {
                        if (!ReadToken(current.Login)) { return false; }
                        continue;
                    }
                    if (keyword == String("password"))
                    {
                        if (!ReadToken(current.Password)) { return false; }
                        continue;
                    }
                    if (keyword == String("account"))
                    {
                        if (!ReadToken(current.Account)) { return false; }
                        continue;
                    }
                    if (keyword == String("macdef"))
                    {
                        SkipIgnorable();
                        if (!ReadToken(current.MacdefName)) { return false; }
                        ReadMacdefBody(current.MacdefBody);
                        continue;
                    }
                    return false;
                }
                if (haveEntry) { out.Entries.PushBack(current); }
                return true;
            }
        };
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_NETRC_H
