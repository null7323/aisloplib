#pragma once

/// <summary>
/// ASL/Agent/SystemTools.h —— 有副作用的系统工具集（header-only）。
/// 提供 grep / read_file / write_file / list_dir / glob / shell / apply_patch 七个工具：
/// grep 与 apply_patch 的匹配判定是纯文本操作，其余工具会接触文件系统或启动子进程，
/// 因此全部经过 ToolSandbox 策略检查。
/// </summary>
/// <remarks>
/// <para>
/// 安全边界（务必读完）：
/// 1. 默认全禁。ToolSandbox 的 AllowFileRead / AllowFileWrite / AllowDirectoryList /
///    AllowShell 默认都是 false，且 AllowedRoots / DeniedCommands 默认空；调用方必须**显式**
///    打开对应开关并给出允许的根目录，工具才可能执行。仅"注册成功"不代表可用。
/// 2. 每次调用都重新走一遍策略：read_file/write_file/apply_patch/list_dir/glob 先
///    ResolvePath，shell 先 CheckCommand；任何一步拒绝都直接返回 "error: ... not allowed"
///    文本，不会降级、不会猜测、不会绕过。
/// 3. 注册时按值快照 ToolSandbox（见各 Register* 的 remarks）。注册之后再修改
///    调用方手里的 sandbox 对象，不会影响已注册的处理器；要换策略请重新注册。
/// 4. shell 只把 command 原样交给系统 shell（CreateProcessA cmd.exe /c 或
///    /bin/sh -c），**绝不**把命令拼接进系统调用的其它参数。命令白名单/黑名单由
///    ToolSandbox::CheckCommand 负责，本文件不实现第二套策略。
/// 5. timeout_ms 自第 76 轮起是真超时：Windows 用 CreateProcessA + 匿名管道 +
///    分片等待（超时 TerminateProcess），POSIX 用 waitpid(WNOHANG) 轮询 +
///    SIGKILL；超时结果带 exit=-1 (timeout) 前缀与 [timeout] 标记。
/// </para>
/// <para>
/// 所有处理器都不抛异常：内部一律使用 std::error_code 重载与返回值判断，
/// 最外层再兜一层 catch(...)，任何失败都以 "error: " 开头的文本返回，
/// 便于模型读懂并自我纠正。
/// </para>
/// <para>
/// 依赖：Agent 目录的 ToolHelpers / ToolRegistry / ToolSchema / ToolSandbox，
/// 以及 Core/Types.h、String.h、Collections/List.h、Serialization/Json.h。
/// </para>
/// </remarks>

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Serialization/Json.h"
#include "ToolHelpers.h"
#include "ToolRegistry.h"
#include "ToolSchema.h"
#include "ToolSandbox.h"

#if defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
    #include "../Internal/WindowsAnsiMapping.h"
#else
    #include <poll.h>
    #include <signal.h>
    #include <sys/wait.h>
    #include <unistd.h>
    #include <chrono>
#endif

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

namespace ASL::Agent
{
    /// <summary>
    /// 系统工具集合：把 grep / read_file / write_file / list_dir / glob / shell
    /// 注册进 ToolRegistry。类本身不持有状态（工作目录放在函数内静态变量里），
    /// 所有方法都是静态的。
    /// </summary>
    /// <remarks>
    /// 线程安全：SetWorkingDirectory 与读取工作目录之间没有任何同步，
    /// 建议在启动阶段设置一次、之后只读。工具处理器本身不写共享状态。
    /// </remarks>
    class SystemTools final
    {
    public:
        /// <summary>
        /// 设置相对路径的解析基准目录（交给 ToolSandbox::ResolvePath 的第二参数）。
        /// </summary>
        /// <param name="directory">基准目录；空视图表示"跟随进程当前目录"。</param>
        /// <remarks>
        /// 这里只保存一份副本，不校验目录是否存在——路径合法性由 ResolvePath
        /// 在每次调用时判定。空值即"进程当前目录"，这一语义由 ToolSandbox 解释。
        /// </remarks>
        static void SetWorkingDirectory(StringView directory)
        {
            WorkingDirectory() = directory.ToString();
        }

        /// <summary>
        /// 注册 "grep"：按行做字面量子串匹配。
        /// </summary>
        /// <param name="registry">目标注册表。</param>
        /// <returns>注册成功返回 true；同名工具已存在返回 false（不覆盖原处理器）。</returns>
        /// <remarks>
        /// 纯文本处理，不读文件、不启动进程，因此不需要 ToolSandbox。
        /// 参数：pattern(string)、text(string)、ignore_case(bool，默认 false)、
        /// max_matches(integer，默认 100，0 表示不限)。
        /// 返回 "行号:内容" 以 '\n' 连接；无匹配返回空字符串；空 pattern 返回
        /// "error: empty pattern"。大小写折叠只覆盖 ASCII A-Z，不做 Unicode 折叠。
        /// </remarks>
        static bool RegisterGrep(ToolRegistry& registry)
        {
            return registry.Register(
                String("grep"),
                String("Search multi-line text line by line for a literal substring (no regular "
                       "expressions). Returns each hit as \"line:content\" joined by newlines, or an "
                       "empty string when nothing matches. Set max_matches to 0 for no limit."),
                ToolHelpers::Params({
                    ToolHelpers::Text("pattern", "Literal substring to look for; must not be empty."),
                    ToolHelpers::Text("text", "Text to search, may contain newlines."),
                    ToolHelpers::Flag("ignore_case", "Case-insensitive matching (ASCII only).", false),
                    ToolHelpers::WholeNumber("max_matches",
                                             "Maximum number of hits to return; 0 means unlimited.",
                                             false),
                }),
                [](const Serialization::JsonValue& arguments)
                { return Guarded([&arguments] { return Grep(arguments); },
                                 "error: cannot search"); });
        }

        /// <summary>
        /// 注册 "read_file"：读取允许根目录内的文本文件。
        /// </summary>
        /// <param name="registry">目标注册表。</param>
        /// <param name="sandbox">安全策略；按值快照进处理器。</param>
        /// <returns>注册成功返回 true；同名工具已存在返回 false（不覆盖原处理器）。</returns>
        /// <remarks>
        /// 参数：path(string)。先判 AllowFileRead，再 ResolvePath；任一失败返回
        /// "error: path not allowed"。文件不存在/打不开返回 "error: cannot open"。
        /// 最多读 sandbox.MaxReadBytes 字节（0 表示一个字节也不读，按字面执行而非"不限"），
        /// 超出时在末尾追加
        /// "\n[truncated]"。以二进制方式读取后按文本返回，因此原样保留 \r\n。
        /// </remarks>
        static bool RegisterReadFile(ToolRegistry& registry, const ToolSandbox& sandbox)
        {
            ToolSandbox policy = sandbox;
            return registry.Register(
                String("read_file"),
                String("Read a text file whose resolved path lies under an allowed root. Returns the "
                       "file content, truncated to the sandbox byte limit with a trailing "
                       "[truncated] marker."),
                ToolHelpers::Params({
                    ToolHelpers::Text("path", "File path; relative paths resolve against the working directory."),
                }),
                [policy](const Serialization::JsonValue& arguments)
                { return Guarded([&arguments, &policy] { return ReadFile(arguments, policy); },
                                 "error: cannot open"); });
        }

        /// <summary>
        /// 注册 "write_file"：在允许根目录内写入文本文件。
        /// </summary>
        /// <param name="registry">目标注册表。</param>
        /// <param name="sandbox">安全策略；按值快照进处理器。</param>
        /// <returns>注册成功返回 true；同名工具已存在返回 false（不覆盖原处理器）。</returns>
        /// <remarks>
        /// 参数：path(string，必填)、content(string，必填)、append(bool，默认 false)。
        /// 先判 AllowFileWrite，再 ResolvePath；任一失败返回 "error: path not allowed"。
        /// content 超过 sandbox.MaxReadBytes（复用读取上限作为写入上限）返回
        /// "error: content too large"；父目录不存在返回 "error: cannot write"。
        /// 成功返回 "ok: wrote &lt;bytes&gt; bytes"，append 时为
        /// "ok: appended &lt;bytes&gt; bytes"，打开的二进制流写失败也返回
        /// "error: cannot write"。
        /// </remarks>
        static bool RegisterWriteFile(ToolRegistry& registry, const ToolSandbox& sandbox)
        {
            ToolSandbox policy = sandbox;
            return registry.Register(
                String("write_file"),
                String("Write a text file whose resolved path lies under an allowed root. Returns "
                       "\"ok: wrote <bytes> bytes\" (or \"ok: appended <bytes> bytes\" when append "
                       "is true). Parent directories are never created."),
                ToolHelpers::Params({
                    ToolHelpers::Text("path", "File path; relative paths resolve against the working directory."),
                    ToolHelpers::Text("content", "Text content to write (UTF-8 bytes, written verbatim)."),
                    ToolHelpers::Flag("append", "Append to the file instead of overwriting it.", false),
                }),
                [policy](const Serialization::JsonValue& arguments)
                { return Guarded([&arguments, &policy] { return WriteFile(arguments, policy); },
                                 "error: cannot write"); });
        }

        /// <summary>
        /// 注册 "list_dir"：列出一个允许目录的条目。
        /// </summary>
        /// <param name="registry">目标注册表。</param>
        /// <param name="sandbox">安全策略；按值快照进处理器。</param>
        /// <returns>注册成功返回 true；同名工具已存在返回 false（不覆盖原处理器）。</returns>
        /// <remarks>
        /// 参数：path(string)。先判 AllowDirectoryList，再 ResolvePath；任一失败返回
        /// "error: path not allowed"。ResolvePath 只做路径边界判定，不再要求
        /// AllowFileRead，因此列目录可以独立于读文件权限开启。
        /// 每行 "d &lt;name&gt;"（目录）或 "f &lt;name&gt;"
        /// （文件），按名称升序；空目录返回空串；列举失败返回 "error: cannot list"。
        /// 不递归，不跟随符号链接判断类型（类型取目录项自身）。
        /// </remarks>
        static bool RegisterListDirectory(ToolRegistry& registry, const ToolSandbox& sandbox)
        {
            ToolSandbox policy = sandbox;
            return registry.Register(
                String("list_dir"),
                String("List a directory (non-recursive). Each line is \"d <name>\" for a directory "
                       "or \"f <name>\" for a file, sorted by name."),
                ToolHelpers::Params({
                    ToolHelpers::Text("path", "Directory path; relative paths resolve against the working directory."),
                }),
                [policy](const Serialization::JsonValue& arguments)
                { return Guarded([&arguments, &policy] { return ListDirectory(arguments, policy); },
                                 "error: cannot list"); });
        }

        /// <summary>
        /// 注册 "glob"：在沙箱根内按简化通配符查找文件。
        /// </summary>
        /// <param name="registry">目标注册表。</param>
        /// <param name="sandbox">安全策略；按值快照进处理器。</param>
        /// <returns>注册成功返回 true；同名工具已存在返回 false（不覆盖原处理器）。</returns>
        /// <remarks>
        /// 参数：pattern(string，必填)、max_results(integer，默认 200，0 表示不限)。
        /// 先判 AllowDirectoryList；为 false 时返回 "error: path not allowed"。
        /// pattern 相对于 AllowedRoots 首项（为空则工作目录，再为空则进程当前目录），
        /// 支持 '*'、'?' 与独立段 '**'，是简化实现而非完整 glob（详见 Glob/MatchSegments
        /// 注释）。只返回文件，按 '/' 分隔的相对路径升序，每行一个；无匹配返回空串。
        /// </remarks>
        static bool RegisterGlob(ToolRegistry& registry, const ToolSandbox& sandbox)
        {
            ToolSandbox policy = sandbox;
            return registry.Register(
                String("glob"),
                String("Find files under the sandbox root with a simplified glob pattern "
                       "(* within a segment, ? for one character, ** for any number of "
                       "directory levels). Returns sorted root-relative paths joined by "
                       "newlines; an empty string means no matches."),
                ToolHelpers::Params({
                    ToolHelpers::Text("pattern", "Root-relative pattern, e.g. \"src/*.h\", \"**/*.txt\", \"*.md\"."),
                    ToolHelpers::WholeNumber("max_results", "Maximum number of paths to return; 0 means unlimited.", false),
                }),
                [policy](const Serialization::JsonValue& arguments)
                { return Guarded([&arguments, &policy] { return Glob(arguments, policy); },
                                 "error: cannot list"); });
        }

        /// <summary>
        /// 注册 "shell"：执行一条 shell 命令并捕获输出。
        /// </summary>
        /// <param name="registry">目标注册表。</param>
        /// <param name="sandbox">安全策略；按值快照进处理器。</param>
        /// <returns>注册成功返回 true；同名工具已存在返回 false（不覆盖原处理器）。</returns>
        /// <remarks>
        /// 参数：command(string)、timeout_ms(integer，默认 5000，仅为建议值)。
        /// 先判 AllowShell，再 CheckCommand；任一失败返回 "error: command not allowed"。
        /// 返回 "exit=&lt;code&gt;\n&lt;合并后的 stdout+stderr&gt;"，输出最多
        /// sandbox.MaxReadBytes 字节（按字面执行，0 即不捕获），超出追加 "[truncated]"。
        /// 命令原样交给 shell，不做任何拼接或转义。
        /// </remarks>
        static bool RegisterShell(ToolRegistry& registry, const ToolSandbox& sandbox)
        {
            ToolSandbox policy = sandbox;
            return registry.Register(
                String("shell"),
                String("Run a shell command and capture its merged stdout and stderr. Returns "
                       "\"exit=<code>\" followed by a newline and the output. Requires an "
                       "explicitly enabled sandbox and a command accepted by its policy; "
                       "timeout_ms is advisory only."),
                ToolHelpers::Params({
                    ToolHelpers::Text("command", "Command line passed verbatim to the system shell."),
                    ToolHelpers::WholeNumber("timeout_ms",
                                             "Suggested timeout in milliseconds (advisory, not enforced).",
                                             false),
                }),
                [policy](const Serialization::JsonValue& arguments)
                { return Guarded([&arguments, &policy] { return RunShell(arguments, policy); },
                                 "error: cannot run command"); });
        }

        /// <summary>
        /// 注册 "apply_patch"：对文件做精确匹配的查找替换（文本补丁）。
        /// </summary>
        /// <param name="registry">目标注册表。</param>
        /// <param name="sandbox">安全策略；按值快照进处理器。</param>
        /// <returns>注册成功返回 true；同名工具已存在返回 false（不覆盖原处理器）。</returns>
        /// <remarks>
        /// 参数：path(string)、old_text(string)、new_text(string)、
        /// replace_all(boolean，默认 false)。
        /// 先判 AllowFileWrite，再 ResolvePath；任一失败返回 "error: path not allowed"。
        /// 文件不存在返回 "error: cannot open"；文件超过 sandbox.MaxReadBytes 返回
        /// "error: file too large"——补丁必须整文件读入后整体替换，不能像
        /// read_file 那样截断（截断会把未读入的尾部一起丢掉），因此超限一律
        /// fail-closed。old_text 为空串返回 "error: empty old_text"。
        /// 统计非重叠出现次数：0 次返回 "error: old_text not found"；多于 1 次
        /// 且未开 replace_all 返回 "error: ambiguous match (N occurrences)"——
        /// 宁可拒绝也不替调用方猜要改哪一处，要求显式确认后才批量替换。
        /// 成功返回 "ok: replaced N occurrence(s)"，整体截断重写（与 write_file
        /// 相同的 ofstream 路径，不创建父目录）。
        /// </remarks>
        static bool RegisterApplyPatch(ToolRegistry& registry, const ToolSandbox& sandbox)
        {
            ToolSandbox policy = sandbox;
            return registry.Register(
                String("apply_patch"),
                String("Apply an exact-match text patch to a file: replace occurrences of "
                       "old_text with new_text. Fails when old_text is missing, or when it "
                       "matches more than once and replace_all is false. Returns "
                       "\"ok: replaced <n> occurrence(s)\"."),
                ToolHelpers::Params({
                    ToolHelpers::Text("path",
                                      "File path; relative paths resolve against the working directory."),
                    ToolHelpers::Text("old_text",
                                      "Exact text to find (must match verbatim, including whitespace)."),
                    ToolHelpers::Text("new_text", "Replacement text (may be empty to delete)."),
                    ToolHelpers::Flag("replace_all",
                                      "Replace every occurrence instead of just one.", false),
                }),
                [policy](const Serialization::JsonValue& arguments)
                { return Guarded([&arguments, &policy] { return ApplyPatch(arguments, policy); },
                                 "error: cannot write"); });
        }

    private:
        /// <summary>策略检查失败与读写失败的统一错误文本约定：一律以 "error: " 开头。</summary>
        static constexpr const char* PathNotAllowed = "error: path not allowed";

        /// <summary>工作目录的进程内唯一存储。</summary>
        /// <returns>可写引用；空表示跟随进程当前目录。</returns>
        [[nodiscard]] static String& WorkingDirectory()
        {
            static String directory;
            return directory;
        }

        /// <summary>最外层异常兜底：保证处理器不向 ToolRegistry 抛异常。</summary>
        /// <param name="body">实际执行体。</param>
        /// <param name="failure">异常时返回的 "error: ..." 文本。</param>
        /// <returns>执行体结果，或失败文本。</returns>
        template <typename Body>
        [[nodiscard]] static String Guarded(const Body& body, const char* failure)
        {
            try
            {
                return body();
            }
            catch (...)
            {
                return String(failure);
            }
        }

        /// <summary>把整数格式化成十进制文本（避免依赖流与本地化）。</summary>
        /// <param name="value">待格式化值。</param>
        /// <returns>十进制文本；格式化失败返回空串。</returns>
        [[nodiscard]] static String FormatInteger(Int64 value)
        {
            char buffer[32] = {};
            const int written = std::snprintf(buffer, sizeof(buffer), "%lld",
                                              static_cast<long long>(value));
            if (written <= 0)
            {
                return String();
            }
            return String(buffer, static_cast<SizeType>(written));
        }

        /// <summary>ASCII 大小写折叠（非 A-Z 原样返回，不做 locale / Unicode 折叠）。</summary>
        /// <param name="value">输入字符。</param>
        /// <returns>折叠后的字符。</returns>
        [[nodiscard]] static char FoldAscii(char value) noexcept
        {
            return (value >= 'A' && value <= 'Z') ? static_cast<char>(value - 'A' + 'a') : value;
        }

        /// <summary>判断一行里是否包含字面量子串（朴素扫描，不编译正则）。</summary>
        /// <param name="line">行内容视图。</param>
        /// <param name="needle">要查找的子串（必须非空）。</param>
        /// <param name="ignoreCase">是否做 ASCII 大小写折叠。</param>
        /// <returns>包含返回 true。</returns>
        [[nodiscard]] static bool ContainsLiteral(StringView line, StringView needle,
                                                  bool ignoreCase) noexcept
        {
            const SizeType needleLength = needle.Length();
            if (needleLength == 0)
            {
                return true;
            }
            const SizeType lineLength = line.Length();
            if (lineLength < needleLength)
            {
                return false;
            }

            const SizeType last = lineLength - needleLength;
            for (SizeType start = 0; start <= last; ++start)
            {
                bool equal = true;
                for (SizeType offset = 0; offset < needleLength; ++offset)
                {
                    const char left = line[start + offset];
                    const char right = needle[offset];
                    const bool same = ignoreCase ? (FoldAscii(left) == FoldAscii(right)) : (left == right);
                    if (!same)
                    {
                        equal = false;
                        break;
                    }
                }
                if (equal)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>把 ASL 的 UTF-8 路径文本转成 std::filesystem::path。</summary>
        /// <param name="text">已解析出的路径文本（UTF-8）。</param>
        /// <returns>文件系统路径。</returns>
        /// <remarks>
        /// 与 ToolSandbox 内部的转换保持一致：有 char8_t 时按 UTF-8 构造，
        /// 避免 MSVC 把窄字符串当 ANSI 代码页导致非 ASCII 路径错乱。
        /// </remarks>
        [[nodiscard]] static std::filesystem::path ToPath(const String& text)
        {
            if (text.IsEmpty())
            {
                return std::filesystem::path();
            }
            const std::string narrow(text.CStr(), text.Length());
#if defined(__cpp_char8_t)
            const std::u8string utf8(reinterpret_cast<const char8_t*>(narrow.data()), narrow.size());
            return std::filesystem::path(utf8);
#else
            return std::filesystem::path(narrow);
#endif
        }

        /// <summary>把文件名转成 ASL 字符串（统一按 UTF-8 输出）。</summary>
        /// <param name="path">文件系统路径。</param>
        /// <returns>文件名文本。</returns>
        [[nodiscard]] static String FromPath(const std::filesystem::path& path)
        {
#if defined(__cpp_char8_t)
            const std::u8string text = path.u8string();
            return String(reinterpret_cast<const char*>(text.data()),
                          static_cast<SizeType>(text.size()));
#else
            const std::string text = path.u8string();
            return String(text.data(), static_cast<SizeType>(text.size()));
#endif
        }

        /// <summary>grep 的实际实现。</summary>
        /// <param name="arguments">实参对象。</param>
        /// <returns>"行号:内容" 文本集合，或 "error: empty pattern"。</returns>
        [[nodiscard]] static String Grep(const Serialization::JsonValue& arguments)
        {
            const String pattern = arguments.Get("pattern").AsString();
            if (pattern.IsEmpty())
            {
                return String("error: empty pattern");
            }

            const String text = arguments.Get("text").AsString();
            const bool ignoreCase = arguments.Get("ignore_case").AsBoolean(false);
            Int64 maxMatches = arguments.Get("max_matches").AsInteger(100);
            if (maxMatches < 0)
            {
                maxMatches = 0;  // 负数没有意义，按"不限"处理
            }

            const StringView source = text.View();
            const StringView needle = pattern.View();

            String output;
            SizeType lineNumber = 0;
            SizeType matches = 0;
            SizeType cursor = 0;
            while (cursor < source.Length())
            {
                SizeType end = cursor;
                while (end < source.Length() && source[end] != '\n')
                {
                    ++end;
                }

                ++lineNumber;
                StringView line = source.SubView(cursor, end - cursor);
                if (!line.IsEmpty() && line.Back() == '\r')
                {
                    line = line.SubView(0, line.Length() - 1);
                }

                const bool limitReached = (maxMatches != 0) &&
                                          (matches >= static_cast<SizeType>(maxMatches));
                if (limitReached)
                {
                    break;
                }

                if (ContainsLiteral(line, needle, ignoreCase))
                {
                    if (!output.IsEmpty())
                    {
                        output.PushBack('\n');
                    }
                    output.Append(FormatInteger(static_cast<Int64>(lineNumber)));
                    output.PushBack(':');
                    output.Append(line);
                    ++matches;
                }

                cursor = end + 1;
            }

            return output;
        }

        /// <summary>read_file 的实际实现。</summary>
        /// <param name="arguments">实参对象。</param>
        /// <param name="sandbox">策略快照。</param>
        /// <returns>文件文本（可带截断标记），或 "error: ..." 文本。</returns>
        [[nodiscard]] static String ReadFile(const Serialization::JsonValue& arguments,
                                             const ToolSandbox& sandbox)
        {
            if (!sandbox.AllowFileRead)
            {
                return String(PathNotAllowed);
            }

            const String requested = arguments.Get("path").AsString();
            String resolved;
            if (!sandbox.ResolvePath(requested, WorkingDirectory(), resolved) || resolved.IsEmpty())
            {
                return String(PathNotAllowed);
            }

            std::error_code status;
            const std::filesystem::path target = ToPath(resolved);
            if (!std::filesystem::is_regular_file(target, status) || status)
            {
                return String("error: cannot open");
            }

            std::ifstream stream(target, std::ios::binary);
            if (!stream.is_open())
            {
                return String("error: cannot open");
            }

            // MaxReadBytes 按字面执行：0 表示"一个字节也不读"（fail-closed），
            // 绝不解释成"不限"——安全上限一旦被当成无限配额就是漏洞。
            const SizeType limit = sandbox.MaxReadBytes;
            String content;
            char buffer[4096];
            bool truncated = false;
            while (true)
            {
                stream.read(buffer, static_cast<std::streamsize>(sizeof(buffer)));
                const std::streamsize received = stream.gcount();
                if (received <= 0)
                {
                    break;
                }

                SizeType take = static_cast<SizeType>(received);
                if (content.Length() + take > limit)
                {
                    take = limit - content.Length();
                    truncated = true;
                }
                if (take > 0)
                {
                    content.Append(buffer, take);
                }
                if (truncated)
                {
                    break;
                }
            }

            if (truncated)
            {
                content.Append("\n[truncated]");
            }
            return content;
        }

        /// <summary>write_file 的实际实现。</summary>
        /// <param name="arguments">实参对象。</param>
        /// <param name="sandbox">策略快照。</param>
        /// <returns>"ok: wrote/appended &lt;bytes&gt; bytes"，或 "error: ..." 文本。</returns>
        /// <remarks>
        /// 不创建父目录：如果允许写入一个不存在的目录树，调用方就能用一次写操作
        /// 顺带把整个目录结构建出来，隐式扩大可写面。这里要求父目录必须已存在，
        /// 与 ResolvePath 的根边界检查形成两道独立的收紧。
        /// 打开/写入/关闭任一步失败都返回 "error: cannot write"，不抛异常。
        /// </remarks>
        [[nodiscard]] static String WriteFile(const Serialization::JsonValue& arguments,
                                              const ToolSandbox& sandbox)
        {
            if (!sandbox.AllowFileWrite)
            {
                return String(PathNotAllowed);
            }

            // 必填字符串必须是真正的 string。JsonValue::AsString 对错误类型会回退成
            // 空串，若不显式拦截，缺失 content 会被当成"写一个空文件"而返回 ok。
            const Serialization::JsonValue pathValue = arguments.Get("path");
            const Serialization::JsonValue contentValue = arguments.Get("content");
            if (!pathValue.IsString() || !contentValue.IsString())
            {
                return String("error: invalid arguments");
            }

            const String requested = pathValue.AsString();
            String resolved;
            if (!sandbox.ResolvePath(requested, WorkingDirectory(), resolved) || resolved.IsEmpty())
            {
                return String(PathNotAllowed);
            }

            const String content = contentValue.AsString();
            if (content.Length() > sandbox.MaxReadBytes)
            {
                return String("error: content too large");
            }

            const std::filesystem::path target = ToPath(resolved);
            const std::filesystem::path parent = target.parent_path();
            std::error_code status;
            if (!parent.empty() && !std::filesystem::is_directory(parent, status))
            {
                return String("error: cannot write");
            }

            const bool append = arguments.Get("append").AsBoolean(false);
            std::ios_base::openmode mode = std::ios::binary | std::ios::out;
            if (append)
            {
                mode |= std::ios::app;
            }
            std::ofstream stream(target, mode);
            if (!stream.is_open())
            {
                return String("error: cannot write");
            }

            stream.write(content.CStr(), static_cast<std::streamsize>(content.Length()));
            stream.close();
            if (!stream)
            {
                return String("error: cannot write");
            }

            String result(append ? "ok: appended " : "ok: wrote ");
            result.Append(FormatInteger(static_cast<Int64>(content.Length())));
            result.Append(" bytes");
            return result;
        }

        /// <summary>apply_patch 的实际实现。</summary>
        /// <param name="arguments">实参对象。</param>
        /// <param name="sandbox">策略快照。</param>
        /// <returns>"ok: replaced N occurrence(s)"，或 "error: ..." 文本。</returns>
        /// <remarks>
        /// 两遍扫描：先数出现次数（做 fail-closed 判定），确认要替换后再构造
        /// 新内容——不在第一次扫描时就改写，否则"未命中/有歧义"的判定要在
        /// 已经改写一半的内容上做，无法保证拒绝路径零副作用。
        /// </remarks>
        [[nodiscard]] static String ApplyPatch(const Serialization::JsonValue& arguments,
                                               const ToolSandbox& sandbox)
        {
            if (!sandbox.AllowFileWrite)
            {
                return String(PathNotAllowed);
            }

            // 必填字符串必须是真正的 string：AsString 对错误类型回退空串，
            // 不拦截的话缺失 old_text 会被当成"补丁内容为空"而静默通过。
            const Serialization::JsonValue pathValue = arguments.Get("path");
            const Serialization::JsonValue oldValue = arguments.Get("old_text");
            const Serialization::JsonValue newValue = arguments.Get("new_text");
            if (!pathValue.IsString() || !oldValue.IsString() || !newValue.IsString())
            {
                return String("error: invalid arguments");
            }

            const String requested = pathValue.AsString();
            String resolved;
            if (!sandbox.ResolvePath(requested, WorkingDirectory(), resolved) || resolved.IsEmpty())
            {
                return String(PathNotAllowed);
            }

            const String oldText = oldValue.AsString();
            const String newText = newValue.AsString();
            if (oldText.IsEmpty())
            {
                return String("error: empty old_text");
            }

            const std::filesystem::path target = ToPath(resolved);
            std::error_code status;
            if (!std::filesystem::is_regular_file(target, status) || status)
            {
                return String("error: cannot open");
            }

            std::ifstream stream(target, std::ios::binary);
            if (!stream.is_open())
            {
                return String("error: cannot open");
            }

            const SizeType limit = sandbox.MaxReadBytes;
            String content;
            char buffer[4096];
            while (true)
            {
                stream.read(buffer, static_cast<std::streamsize>(sizeof(buffer)));
                const std::streamsize received = stream.gcount();
                if (received <= 0)
                {
                    break;
                }
                content.Append(buffer, static_cast<SizeType>(received));
                if (content.Length() > limit)
                {
                    return String("error: file too large");
                }
            }
            stream.close();

            // 第一遍：统计非重叠出现次数
            SizeType occurrences = 0;
            {
                SizeType cursor = 0;
                while (cursor <= content.Length())
                {
                    const SizeType relative = content.SubView(cursor).IndexOf(oldText);
                    if (relative == InvalidIndex)
                    {
                        break;
                    }
                    ++occurrences;
                    cursor = cursor + relative + oldText.Length();
                }
            }
            if (occurrences == 0)
            {
                return String("error: old_text not found");
            }
            const bool replaceAll = arguments.Get("replace_all").AsBoolean(false);
            if (occurrences > 1 && !replaceAll)
            {
                String ambiguous("error: ambiguous match (");
                ambiguous.Append(FormatInteger(static_cast<Int64>(occurrences)));
                ambiguous.Append(" occurrences)");
                return ambiguous;
            }

            // 第二遍：构造替换后的内容（未命中的判定已在前一步完成）
            String patched;
            SizeType cursor = 0;
            while (cursor <= content.Length())
            {
                const SizeType relative = content.SubView(cursor).IndexOf(oldText);
                if (relative == InvalidIndex)
                {
                    break;
                }
                const SizeType hit = cursor + relative;
                patched.Append(content.Data() + cursor, hit - cursor);
                if (!newText.IsEmpty())
                {
                    patched.Append(newText.Data(), newText.Length());
                }
                cursor = hit + oldText.Length();
            }
            patched.Append(content.Data() + cursor, content.Length() - cursor);

            std::ofstream output(target, std::ios::binary | std::ios::out);
            if (!output.is_open())
            {
                return String("error: cannot write");
            }
            output.write(patched.CStr(), static_cast<std::streamsize>(patched.Length()));
            output.close();
            if (!output)
            {
                return String("error: cannot write");
            }

            String result("ok: replaced ");
            result.Append(FormatInteger(static_cast<Int64>(occurrences)));
            result.Append(occurrences == 1 ? " occurrence" : " occurrences");
            return result;
        }

        /// <summary>list_dir 的实际实现。</summary>
        /// <param name="arguments">实参对象。</param>
        /// <param name="sandbox">策略快照。</param>
        /// <returns>排序后的条目文本，或 "error: ..." 文本。</returns>
        [[nodiscard]] static String ListDirectory(const Serialization::JsonValue& arguments,
                                                  const ToolSandbox& sandbox)
        {
            if (!sandbox.AllowDirectoryList)
            {
                return String(PathNotAllowed);
            }

            const String requested = arguments.Get("path").AsString();
            String resolved;
            if (!sandbox.ResolvePath(requested, WorkingDirectory(), resolved) || resolved.IsEmpty())
            {
                return String(PathNotAllowed);
            }

            std::error_code status;
            const std::filesystem::path target = ToPath(resolved);
            if (!std::filesystem::is_directory(target, status) || status)
            {
                return String("error: cannot list");
            }

            /// <summary>一条目录项：名称 + 是否为目录。</summary>
            struct Entry final
            {
                String Name;
                bool IsDirectory = false;
            };

            Collections::List<Entry> entries;
            std::filesystem::directory_iterator iterator(target, status);
            if (status)
            {
                return String("error: cannot list");
            }

            const std::filesystem::directory_iterator finish;
            while (iterator != finish)
            {
                std::error_code kindStatus;
                const bool isDirectory = iterator->is_directory(kindStatus);
                if (kindStatus)
                {
                    return String("error: cannot list");
                }

                Entry entry;
                entry.Name = FromPath(iterator->path().filename());
                entry.IsDirectory = isDirectory;
                entries.Add(std::move(entry));

                iterator.increment(status);
                if (status)
                {
                    return String("error: cannot list");
                }
            }

            std::sort(entries.Begin(), entries.End(),
                      [](const Entry& left, const Entry& right)
                      { return left.Name.View() < right.Name.View(); });

            String output;
            for (SizeType index = 0; index < entries.Count(); ++index)
            {
                if (!output.IsEmpty())
                {
                    output.PushBack('\n');
                }
                output.Append(entries[index].IsDirectory ? "d " : "f ");
                output.Append(entries[index].Name);
            }
            return output;
        }

        /// <summary>把文件系统路径转成以 '/' 分隔的 UTF-8 文本。</summary>
        /// <param name="path">文件系统路径。</param>
        /// <returns>分隔符统一为 '/' 的文本。</returns>
        /// <remarks>
        /// 必须用 generic_u8string 而非 u8string：后者在 Windows 上产出反斜杠，
        /// 会让结果路径与 pattern 的 '/' 分隔符约定不一致。
        /// </remarks>
        [[nodiscard]] static String FromPathGeneric(const std::filesystem::path& path)
        {
#if defined(__cpp_char8_t)
            const std::u8string text = path.generic_u8string();
            return String(reinterpret_cast<const char*>(text.data()),
                          static_cast<SizeType>(text.size()));
#else
            const std::string text = path.generic_string();
            return String(text.data(), static_cast<SizeType>(text.size()));
#endif
        }

        /// <summary>按 '/' 与 '\' 切分路径文本，忽略空段。</summary>
        /// <param name="value">待切分文本。</param>
        /// <param name="parts">输出段列表（追加写入）。</param>
        /// <remarks>
        /// 同时接受两种分隔符，让 Windows 风格输入也能工作；忽略空段使 "a//b"
        /// 与 "a/b" 等价，首尾分隔符不会制造永远匹配不上的空段。
        /// </remarks>
        static void SplitSegments(StringView value, Collections::List<String>& parts)
        {
            SizeType start = 0;
            for (SizeType index = 0; index <= value.Length(); ++index)
            {
                const bool atEnd = (index == value.Length());
                if (!atEnd && value[index] != '/' && value[index] != '\\')
                {
                    continue;
                }
                if (index > start)
                {
                    parts.Add(String(value.Data() + start, index - start));
                }
                start = index + 1;
            }
        }

        /// <summary>单段通配符匹配：'*' 匹配任意长度，'?' 匹配一个字符，其余字面匹配。</summary>
        /// <param name="pattern">段模式。</param>
        /// <param name="text">待匹配的文件名 / 目录名。</param>
        /// <returns>匹配返回 true。</returns>
        /// <remarks>
        /// 经典的线性回溯算法，不做正则编译。大小写敏感、按 UTF-8 字节比较：
        /// 这是简化版 glob，跨平台行为完全确定，且不会引入 &lt;regex&gt; 的构造成本
        /// 与实现差异。'*' 与 '?' 只作用于单段，天然不会跨 '/'。
        /// </remarks>
        [[nodiscard]] static bool MatchSegment(StringView pattern, StringView text) noexcept
        {
            SizeType p = 0;
            SizeType t = 0;
            SizeType star = InvalidIndex;
            SizeType starMatch = 0;
            const SizeType textLength = text.Length();
            while (t < textLength)
            {
                if (p < pattern.Length() && (pattern[p] == '?' || pattern[p] == text[t]))
                {
                    ++p;
                    ++t;
                }
                else if (p < pattern.Length() && pattern[p] == '*')
                {
                    star = p++;
                    starMatch = t;
                }
                else if (star != InvalidIndex)
                {
                    p = star + 1;
                    t = ++starMatch;
                }
                else
                {
                    return false;
                }
            }
            while (p < pattern.Length() && pattern[p] == '*')
            {
                ++p;
            }
            return p == pattern.Length();
        }

        /// <summary>逐段匹配 pattern 与相对路径；独立段 '**' 匹配任意层数目录（含 0 层）。</summary>
        /// <param name="pattern">切分后的模式段。</param>
        /// <param name="patternIndex">当前模式段下标。</param>
        /// <param name="parts">切分后的候选路径段。</param>
        /// <param name="partIndex">当前路径段下标。</param>
        /// <returns>完全匹配返回 true。</returns>
        /// <remarks>
        /// '**' 分支先试"吞 0 段"，再递归试"吞更多段"，靠回溯覆盖所有层数。
        /// 其余段交给 <see cref="MatchSegment"/>，因此 '*'/'?' 不会跨段生效。
        /// </remarks>
        [[nodiscard]] static bool MatchSegments(const Collections::List<String>& pattern,
                                                SizeType patternIndex,
                                                const Collections::List<String>& parts,
                                                SizeType partIndex) noexcept
        {
            if (patternIndex == pattern.Count())
            {
                return partIndex == parts.Count();
            }

            const StringView segment = pattern[patternIndex].View();
            if (segment.Length() == 2 && segment[0] == '*' && segment[1] == '*')
            {
                if (MatchSegments(pattern, patternIndex + 1, parts, partIndex))
                {
                    return true;
                }
                return partIndex < parts.Count()
                    && MatchSegments(pattern, patternIndex, parts, partIndex + 1);
            }

            if (partIndex >= parts.Count())
            {
                return false;
            }
            return MatchSegment(segment, parts[partIndex].View())
                && MatchSegments(pattern, patternIndex + 1, parts, partIndex + 1);
        }

        /// <summary>确定 glob 的遍历根：AllowedRoots 首项，否则工作目录 / 进程当前目录。</summary>
        /// <param name="sandbox">策略快照。</param>
        /// <param name="rootOut">成功时写入规范化后的绝对根路径。</param>
        /// <returns>无法确定根目录时返回 false。</returns>
        /// <remarks>
        /// 根目录也走 ResolvePath，复用同一套路径规范化与边界判定。AllowedRoots
        /// 为空时 ResolvePath 等价于"接受任意绝对路径"，此时回退工作目录不会绕过
        /// 沙箱；首项为空串时同样回退，避免拿空路径去遍历。
        /// </remarks>
        [[nodiscard]] static bool ResolveGlobRoot(const ToolSandbox& sandbox, String& rootOut)
        {
            String rootText;
            if (sandbox.AllowedRoots.Count() > 0)
            {
                rootText = sandbox.AllowedRoots[0];
            }
            if (rootText.IsEmpty())
            {
                rootText = WorkingDirectory();
            }
            if (rootText.IsEmpty())
            {
                std::error_code error;
                const std::filesystem::path current = std::filesystem::current_path(error);
                if (error)
                {
                    return false;
                }
                rootOut = FromPath(current);
                return true;
            }

            String resolved;
            if (!sandbox.ResolvePath(rootText, WorkingDirectory(), resolved) || resolved.IsEmpty())
            {
                return false;
            }
            rootOut = resolved;
            return true;
        }

        /// <summary>glob 的实际实现。</summary>
        /// <param name="arguments">实参对象。</param>
        /// <param name="sandbox">策略快照。</param>
        /// <returns>排序后的相对路径（换行连接），或 "error: ..." 文本；无匹配返回空串。</returns>
        /// <remarks>
        /// 用 recursive_directory_iterator + error_code 收集候选，并开启
        /// skip_permission_denied：无权限的条目被跳过；增量遍历本身报错时停止，
        /// 全程不抛异常。默认不跟随目录符号链接（不设置 follow_directory_symlink），且只收常规文件，
        /// 因此符号链接既不会被展开成逃逸路径，也不会出现在结果里。
        /// 不用 &lt;regex&gt;：跨平台行为与性能都更差，自写的段匹配器完全可控。
        /// </remarks>
        [[nodiscard]] static String Glob(const Serialization::JsonValue& arguments,
                                         const ToolSandbox& sandbox)
        {
            if (!sandbox.AllowDirectoryList)
            {
                return String(PathNotAllowed);
            }

            const Serialization::JsonValue patternValue = arguments.Get("pattern");
            if (!patternValue.IsString())
            {
                return String("error: invalid arguments");
            }
            const String patternText = patternValue.AsString();

            Int64 maxResults = arguments.Get("max_results").AsInteger(200);
            if (maxResults < 0)
            {
                maxResults = 0;  // 负数没有意义，按"不限"处理
            }

            String root;
            if (!ResolveGlobRoot(sandbox, root) || root.IsEmpty())
            {
                return String("error: cannot list");
            }

            Collections::List<String> patternSegments;
            SplitSegments(patternText.View(), patternSegments);
            if (patternSegments.IsEmpty())
            {
                return String();  // 空 pattern 不匹配任何文件
            }

            const std::filesystem::path rootPath = ToPath(root);
            std::error_code status;
            if (!std::filesystem::is_directory(rootPath, status) || status)
            {
                return String("error: cannot list");
            }

            Collections::List<String> matches;
            std::error_code walkError;
            std::filesystem::recursive_directory_iterator iterator(
                rootPath, std::filesystem::directory_options::skip_permission_denied, walkError);
            const std::filesystem::recursive_directory_iterator finish;
            while (!walkError && iterator != finish)
            {
                std::error_code kindError;
                const std::filesystem::file_status kind = iterator->symlink_status(kindError);
                if (!kindError && std::filesystem::is_regular_file(kind))
                {
                    const std::filesystem::path relative = iterator->path().lexically_relative(rootPath);
                    const String relativeText = FromPathGeneric(relative);
                    if (!relativeText.IsEmpty())
                    {
                        Collections::List<String> parts;
                        SplitSegments(relativeText.View(), parts);
                        const bool matched = MatchSegments(patternSegments, 0, parts, 0);
                        if (matched)
                        {
                            matches.Add(relativeText);
                        }
                    }
                }
                iterator.increment(walkError);
                // 遍历中途报错就停止：剩余条目不可达，保留已收集结果即可。
                // 不再向 stderr 打印诊断——工具层不应把噪声写到宿主进程的日志。
            }

            std::sort(matches.Begin(), matches.End(),
                      [](const String& left, const String& right)
                      { return left.View() < right.View(); });

            // maxResults==0 表示"不限"（与 grep 一致）；正数时取较小的那个上限。
            const SizeType limit =
                (maxResults == 0 || static_cast<UInt64>(maxResults) >= static_cast<UInt64>(matches.Count()))
                    ? matches.Count()
                    : static_cast<SizeType>(maxResults);
            String output;
            for (SizeType index = 0; index < limit; ++index)
            {
                if (!output.IsEmpty())
                {
                    output.PushBack('\n');
                }
                output.Append(matches[index]);
            }
            return output;
        }

        /// <summary>shell 的实际实现。</summary>
        /// <param name="arguments">实参对象。</param>
        /// <param name="sandbox">策略快照。</param>
        /// <returns>"exit=&lt;code&gt;\n&lt;output&gt;"，或 "error: ..." 文本。</returns>
        /// <remarks>
        /// 超时说明（重要，不假装支持）：popen/_popen 只有"打开管道—关闭并等待退出"
        /// 两个动作，没有可中断的等待原语，标准库层面拿不到子进程句柄。要实现真正的
        /// 超时必须改成 CreateProcess + 管道 + WaitForSingleObject/TerminateProcess
        /// （Windows）或 fork/exec + poll + kill（POSIX），那会引入 &lt;windows.h&gt; /
        /// &lt;sys/wait.h&gt; 并与本仓库的 Windows 头文件卫生规则冲突，因此本轮不做：
        /// timeout_ms 仅作为建议值接受、校验范围后丢弃，函数会一直等到命令自己结束。
        /// </remarks>
        // --------------------------------------------------------------------
        //  shell 真超时（第 76 轮）：CreateProcess/waitpid + kill 替换 _popen。
        //  _popen 没有可中断的等待原语，标准库层面拿不到子进程句柄，
        //  因此 timeout_ms 之前只是"建议值"。本实现给出真正的超时语义：
        //  超时即 kill 子进程，输出里保留已捕获的部分并追加 [timeout] 标记。
        // --------------------------------------------------------------------

        /// <summary>shell 子进程的执行结果。</summary>
        struct ShellProcessResult final
        {
            /// <summary>退出码；超时被 kill 时为 -1。</summary>
            Int64 ExitCode = -1;
            /// <summary>是否因超时被终止。</summary>
            bool TimedOut = false;
            /// <summary>已捕获的输出（受 limit 约束）。</summary>
            String Output;
            /// <summary>输出是否因超过 limit 被截断。</summary>
            bool Truncated = false;
        };

#if defined(_WIN32)
        /// <summary>Windows 实现：CreateProcessW + 匿名管道 + 分片等待。</summary>
        /// <param name="command">命令文本（经 cmd.exe /c 执行）。</param>
        /// <param name="timeoutMs">超时毫秒数（>0）。</param>
        /// <param name="limit">输出捕获上限。</param>
        /// <returns>执行结果。</returns>
        /// <remarks>
        /// 读取循环用 WaitForSingleObject 的 100ms 分片 + PeekNamedPipe 探测
        /// 可读字节，避免阻塞式 ReadFile 在"子进程挂死且管道无数据"时卡住
        /// 整个超时判定。超时路径：TerminateProcess 后仍 WaitForSingleObject
        /// 等句柄退出，避免僵尸句柄。
        /// </remarks>
        [[nodiscard]] static ShellProcessResult RunShellProcess(StringView command,
                                                                Int64 timeoutMs,
                                                                SizeType limit)
        {
            ShellProcessResult result;

            SECURITY_ATTRIBUTES inherit;
            inherit.nLength = sizeof(inherit);
            inherit.bInheritHandle = TRUE;
            inherit.lpSecurityDescriptor = nullptr;

            HANDLE stdoutRead = nullptr;
            HANDLE stdoutWrite = nullptr;
            if (!::CreatePipe(&stdoutRead, &stdoutWrite, &inherit, 0))
            {
                result.ExitCode = -1;
                return result;
            }
            // 父进程的读端不得被子进程继承
            ::SetHandleInformation(stdoutRead, HANDLE_FLAG_INHERIT, 0);

            HANDLE stdinRead = nullptr;
            HANDLE stdinWrite = nullptr;
            if (!::CreatePipe(&stdinRead, &stdinWrite, &inherit, 0))
            {
                ::CloseHandle(stdoutRead);
                ::CloseHandle(stdoutWrite);
                result.ExitCode = -1;
                return result;
            }
            // 立即关闭子进程的 stdin 写端：让子进程在 stdin 上看到 EOF
            ::CloseHandle(stdinWrite);

            STARTUPINFOA startup;
            std::memset(&startup, 0, sizeof(startup));
            startup.cb = sizeof(startup);
            startup.dwFlags = STARTF_USESTDHANDLES;
            startup.hStdOutput = stdoutWrite;
            startup.hStdError = stdoutWrite;
            startup.hStdInput = stdinRead;

            // 经 cmd.exe /c 执行，保持与 _popen 相同的 shell 语义
            std::string commandLine = "cmd.exe /c ";
            commandLine.append(command.Data(), command.Length());
            std::vector<char> mutableLine(commandLine.begin(), commandLine.end());
            mutableLine.push_back('\0');

            PROCESS_INFORMATION created;
            std::memset(&created, 0, sizeof(created));
            const BOOL started = ::CreateProcessA(
                nullptr, mutableLine.data(), nullptr, nullptr, TRUE,
                CREATE_NO_WINDOW, nullptr, nullptr, &startup, &created);

            // 管道写端在父进程一侧必须关闭，否则读端永远看不到 EOF
            ::CloseHandle(stdoutWrite);
            ::CloseHandle(stdinRead);

            if (started == 0)
            {
                ::CloseHandle(stdoutRead);
                result.ExitCode = -1;
                return result;
            }
            ::CloseHandle(created.hThread);

            const HANDLE process = created.hProcess;
            const ULONGLONG deadline = ::GetTickCount64() +
                                       static_cast<ULONGLONG>(timeoutMs);
            char buffer[4096];
            SizeType captured = 0;

            while (true)
            {
                // 排空管道里当前可读的数据（PeekNamedPipe 不阻塞）
                DWORD available = 0;
                while (::PeekNamedPipe(stdoutRead, nullptr, 0, nullptr, &available, nullptr) &&
                       available > 0)
                {
                    DWORD toRead = available < sizeof(buffer)
                                       ? available
                                       : static_cast<DWORD>(sizeof(buffer));
                    DWORD received = 0;
                    if (!::ReadFile(stdoutRead, buffer, toRead, &received, nullptr) ||
                        received == 0)
                    {
                        break;
                    }
                    SizeType take = static_cast<SizeType>(received);
                    if (captured + take > limit)
                    {
                        take = (limit > captured) ? (limit - captured) : 0;
                        result.Truncated = true;
                    }
                    result.Output.Append(buffer, take);
                    captured += take;
                    if (result.Truncated)
                    {
                        break;
                    }
                }
                if (result.Truncated)
                {
                    break;
                }

                const DWORD wait = ::WaitForSingleObject(process, 100);
                if (wait == WAIT_OBJECT_0)
                {
                    // 子进程已退出：必须把管道读到 EOF——否则最后一次写入与
                    // 退出之间的数据会留在管道里被丢弃（竞态丢输出）。
                    while (true)
                    {
                        DWORD received = 0;
                        if (!::ReadFile(stdoutRead, buffer, sizeof(buffer), &received,
                                        nullptr) ||
                            received == 0)
                        {
                            break;
                        }
                        SizeType take = static_cast<SizeType>(received);
                        if (captured + take > limit)
                        {
                            take = (limit > captured) ? (limit - captured) : 0;
                            result.Truncated = true;
                        }
                        if (take > 0)
                        {
                            result.Output.Append(buffer, take);
                            captured += take;
                        }
                        if (result.Truncated)
                        {
                            break;
                        }
                    }
                    break;
                }
                if (::GetTickCount64() >= deadline)
                {
                    ::TerminateProcess(process, static_cast<UINT>(-1));
                    ::WaitForSingleObject(process, INFINITE);
                    result.TimedOut = true;
                    break;
                }
            }

            // 截断即终止：否则父进程关掉句柄后子进程仍在后台写管道，
            // 既成为孤儿进程，又让 GetExitCodeProcess 返回 STILL_ACTIVE(259)。
            if (result.Truncated)
            {
                ::TerminateProcess(process, static_cast<UINT>(-1));
                ::WaitForSingleObject(process, INFINITE);
            }

            DWORD exitCode = static_cast<DWORD>(-1);
            (void)::GetExitCodeProcess(process, &exitCode);
            result.ExitCode = (result.TimedOut || result.Truncated)
                                  ? static_cast<Int64>(-1)
                                  : static_cast<Int64>(exitCode);
            ::CloseHandle(stdoutRead);
            ::CloseHandle(process);
            return result;
        }
#else
        /// <summary>POSIX 实现：fork + /bin/sh -c + waitpid(WNOHANG) 轮询。</summary>
        /// <param name="command">命令文本（经 /bin/sh -c 执行）。</param>
        /// <param name="timeoutMs">超时毫秒数（>0）。</param>
        /// <param name="limit">输出捕获上限。</param>
        /// <returns>执行结果。</returns>
        /// <remarks>
        /// 超时路径：kill(pid, SIGKILL) 后 waitpid 收尸，避免僵尸进程；
        /// SIGPIPE 忽略沿用 popen 时代的语义（读端提前关闭不炸父进程）。
        /// </remarks>
        [[nodiscard]] static ShellProcessResult RunShellProcess(StringView command,
                                                                Int64 timeoutMs,
                                                                SizeType limit)
        {
            ShellProcessResult result;
            int pipeFds[2];
            if (::pipe(pipeFds) != 0)
            {
                result.ExitCode = -1;
                return result;
            }

            const pid_t pid = ::fork();
            if (pid < 0)
            {
                ::close(pipeFds[0]);
                ::close(pipeFds[1]);
                result.ExitCode = -1;
                return result;
            }
            if (pid == 0)
            {
                ::dup2(pipeFds[1], STDOUT_FILENO);
                ::dup2(pipeFds[1], STDERR_FILENO);
                ::close(pipeFds[0]);
                ::close(pipeFds[1]);
                std::string text(command.Data(), command.Length());
                ::execl("/bin/sh", "sh", "-c", text.c_str(), static_cast<char*>(nullptr));
                ::_exit(127);
            }

            ::close(pipeFds[1]);

            ::signal(SIGPIPE, SIG_IGN);
            // 用 steady_clock 而不是墙上时钟：单调、不受系统时间调整影响。
            const auto deadline = std::chrono::steady_clock::now() +
                                  std::chrono::milliseconds(timeoutMs);
            char buffer[4096];
            SizeType captured = 0;
            bool childExited = false;
            int status = 0;

            while (true)
            {
                // 非阻塞探测可读数据（fd 保持阻塞模式，由 poll 控制等待窗口）
                struct pollfd pollSet;
                pollSet.fd = pipeFds[0];
                pollSet.events = POLLIN;
                const int ready = ::poll(&pollSet, 1, 100);
                if (ready > 0)
                {
                    while (true)
                    {
                        const ssize_t received = ::read(pipeFds[0], buffer, sizeof(buffer));
                        if (received <= 0)
                        {
                            childExited = true;   // EOF：写端已全部关闭
                            break;
                        }
                        SizeType take = static_cast<SizeType>(received);
                        if (captured + take > limit)
                        {
                            take = (limit > captured) ? (limit - captured) : 0;
                            result.Truncated = true;
                        }
                        if (take > 0)
                        {
                            result.Output.Append(buffer, static_cast<SizeType>(take));
                            captured += take;
                        }
                        if (result.Truncated)
                        {
                            break;
                        }
                    }
                    if (result.Truncated)
                    {
                        ::kill(pid, SIGKILL);
                        (void)::waitpid(pid, &status, 0);
                        result.TimedOut = false;
                        result.ExitCode = static_cast<Int64>(-1);
                        ::close(pipeFds[0]);
                        return result;
                    }
                }

                int waitStatus = 0;
                const pid_t done = ::waitpid(pid, &waitStatus, WNOHANG);
                if (done == pid)
                {
                    childExited = true;
                    result.ExitCode = WIFEXITED(waitStatus)
                                          ? static_cast<Int64>(WEXITSTATUS(waitStatus))
                                          : static_cast<Int64>(-1);
                    break;
                }

                if (std::chrono::steady_clock::now() >= deadline)
                {
                    ::kill(pid, SIGKILL);
                    (void)::waitpid(pid, &status, 0);
                    result.TimedOut = true;
                    result.ExitCode = static_cast<Int64>(-1);
                    // 排空剩余输出
                    while (true)
                    {
                        const ssize_t received = ::read(pipeFds[0], buffer, sizeof(buffer));
                        if (received <= 0) { break; }
                        SizeType take = static_cast<SizeType>(received);
                        if (captured + take > limit)
                        {
                            take = limit - captured;
                        }
                        if (take > 0)
                        {
                            result.Output.Append(buffer, static_cast<SizeType>(take));
                            captured += take;
                        }
                        else
                        {
                            break;
                        }
                    }
                    ::close(pipeFds[0]);
                    return result;
                }
            }

            ::close(pipeFds[0]);
            (void)childExited;
        }
#endif

        [[nodiscard]] static String RunShell(const Serialization::JsonValue& arguments,
                                             const ToolSandbox& sandbox)
        {
            if (!sandbox.AllowShell)
            {
                return String("error: command not allowed");
            }

            const String command = arguments.Get("command").AsString();
            if (command.IsEmpty())
            {
                return String("error: empty command");
            }
            if (!sandbox.CheckCommand(command))
            {
                return String("error: command not allowed");
            }

            // timeout_ms 现在是**真超时**（第 76 轮）：超时即 kill 子进程。
            Int64 timeoutMs = arguments.Get("timeout_ms").AsInteger(5000);
            if (timeoutMs <= 0)
            {
                timeoutMs = 5000;
            }

            // 与 read_file 同一约定：MaxReadBytes==0 表示不捕获任何输出字节（fail-closed）。
            const ShellProcessResult shell = RunShellProcess(
                command.View(), timeoutMs, sandbox.MaxReadBytes);

            const Int64 exitCode = shell.ExitCode;
            const String output = shell.Output;
            const bool truncated = shell.Truncated;
            const bool timedOut = shell.TimedOut;

            String result("exit=");
            result.Append(FormatInteger(exitCode));
            if (timedOut)
            {
                result.Append(" (timeout)");
            }
            result.PushBack('\n');
            result.Append(output);
            if (timedOut)
            {
                result.Append("\n[timeout]");
            }
            if (truncated)
            {
                result.Append("\n[truncated]");
            }
            return result;
        }
    };
}  // namespace ASL::Agent
