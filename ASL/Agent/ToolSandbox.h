#pragma once

/// <summary>
/// ASL/Agent/ToolSandbox.h —— 有副作用工具（读文件 / 列目录 / shell）的安全策略。
/// </summary>
/// <remarks>
/// 本头文件只做策略判定，不执行任何 I/O 或命令；header-only、无全局状态。
/// 把路径边界与命令过滤集中到一处，避免每个工具各自实现一套容易写错的检查。
/// 默认全部拒绝（AllowShell / AllowFileRead / AllowFileWrite / AllowDirectoryList
/// 均为 false），调用方必须显式开启所需能力并配置根目录或拒绝列表。
/// </remarks>

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <string>

namespace ASL::Agent
{
    /// <summary>
    /// 工具沙箱策略：路径白名单、命令黑名单与大小上限。
    /// </summary>
    /// <remarks>
    /// <para>
    /// 路径检查的核心是「按路径组件比较前缀」，而不是按字符串比较前缀。
    /// 字符串前缀会把 <c>C:\data2</c> 判成位于 <c>C:\data</c> 之内，
    /// 也会被大小写、分隔符、<c>..</c> 等形式绕过；组件比较先把两边规范化，
    /// 再逐段比较，只有完全相同的组件序列才视为父子关系。
    /// </para>
    /// <para>
    /// 规范化优先使用 <c>std::filesystem::weakly_canonical</c>：对已存在的部分
    /// 解析符号链接与 <c>..</c>，对不存在的尾部只做词法归一化。因此「根内文件
    /// 是指向根外的符号链接」也会被解析到根外并被拒绝。只有在
    /// <c>weakly_canonical</c> 报错时才退回 <c>absolute + lexically_normal</c>，
    /// 后者不触碰文件系统，仍能挡住 <c>..</c> 逃逸。
    /// </para>
    /// <para>
    /// 大小写处理：Windows 文件系统语义上不区分大小写，本实现把路径组件转成
    /// UTF-8 后按 ASCII 大小写折叠比较；非 ASCII 字符按字节精确比较。取舍是
    /// 不依赖进程 locale、不做额外磁盘查询，且只会「更严格」而不会误放行；
    /// 没有使用 <c>equivalent</c>，因为它只适用于已存在的路径，而策略必须能
    /// 在目标尚不存在时给出结论。
    /// </para>
    /// </remarks>
    struct ToolSandbox final
    {
        /// <summary>是否允许执行 shell 命令；默认禁止。</summary>
        bool AllowShell = false;

        /// <summary>是否允许读取文件；默认禁止。仅 read_file 工具检查此项。</summary>
        bool AllowFileRead = false;

        /// <summary>是否允许写入文件；默认禁止。仅 write_file 工具检查此项。</summary>
        /// <remarks>
        /// 与 AllowFileRead 相互独立：能读不代表能写，反之亦然。写操作同样只由
        /// ResolvePath 做路径边界判定，本开关不参与路径解析，避免两套权限逻辑耦合。
        /// </remarks>
        bool AllowFileWrite = false;

        /// <summary>是否允许列举目录；默认禁止。</summary>
        /// <remarks>
        /// 路径边界仍由 <see cref="ResolvePath"/> 统一判定；列举工具在调用它之前
        /// 必须自行确认本开关为 true，本结构体不代替工具做能力分派。
        /// </remarks>
        bool AllowDirectoryList = false;

        /// <summary>
        /// 允许访问的根目录列表。空列表表示「不限制根」，但仍受 Allow* 开关约束。
        /// </summary>
        /// <remarks>
        /// 相对根目录与相对待检查路径一样，按 <c>currentDirectory</c> 解析。
        /// 列表非空但条目全为空串时按「没有可用根」处理，即拒绝所有路径（fail-closed）。
        /// </remarks>
        Collections::List<String> AllowedRoots;

        /// <summary>
        /// 禁止的 shell 命令子串（大小写不敏感）。命令包含任一条目即拒绝。
        /// </summary>
        /// <remarks>
        /// 默认留空，由调用方按自身威胁模型填充；空条目会被忽略，不会变成「拒绝全部」。
        /// </remarks>
        Collections::List<String> DeniedCommands;

        /// <summary>单次读取允许的最大字节数，默认 64 KiB。</summary>
        SizeType MaxReadBytes = 64 * 1024;

        /// <summary>允许执行的最长命令长度（按字节计），默认 512。</summary>
        SizeType MaxCommandLength = 512;

        /// <summary>
        /// 把路径规范化，并检查是否位于 <see cref="AllowedRoots"/> 之内。
        /// </summary>
        /// <param name="path">待检查路径，可为相对路径或绝对路径。</param>
        /// <param name="currentDirectory">相对路径的基准目录；为空时使用进程当前目录。</param>
        /// <param name="normalizedOut">成功时写入规范化后的绝对路径；失败时保持不变。</param>
        /// <returns>允许访问时为 true。</returns>
        /// <remarks>
        /// <para>
        /// 只做路径解析与根目录边界判定，<b>不检查</b>
        /// AllowFileRead/AllowFileWrite/AllowDirectoryList：权限由具体工具各自的前置
        /// 布尔门控制。早期版本把 AllowFileRead 当总开关，会导致「列目录必须同时
        /// 开读文件」的耦合，已修正。
        /// </para>
        /// <para>
        /// 判定顺序：拒绝空路径 → 解析为绝对路径 → 规范化（解析已存在部分的符号链接
        /// 与 <c>..</c>）→ 按组件逐段匹配根目录。根目录本身视为位于根内。
        /// </para>
        /// <para>
        /// 为什么必须按组件比较：<c>C:\data2</c> 以字符串 <c>C:\data</c> 为前缀，
        /// 但它是完全不同的目录；<c>C:\data\..\data2</c> 经词法归一化后同样会暴露
        /// 这种误判。组件比较要求根目录的每一段都与候选路径的对应段相等（Windows
        /// 下折叠 ASCII 大小写），从而同时挡住「兄弟目录」「<c>..</c> 逃逸」和
        /// 分隔符混用。
        /// </para>
        /// </remarks>
        [[nodiscard]] bool ResolvePath(StringView path, StringView currentDirectory,
                                       String& normalizedOut) const
        {
            std::filesystem::path resolved;
            if (!TryNormalizePath(path, currentDirectory, resolved))
            {
                return false;
            }

            if (AllowedRoots.Count() == 0)
            {
                normalizedOut = ToXclString(resolved);
                return true;
            }

            const SizeType AllowedRootsCount = AllowedRoots.Count();
            for (SizeType index = 0; index < AllowedRootsCount; ++index)
            {
                const String& rootText = AllowedRoots[index];
                if (rootText.IsEmpty())
                {
                    continue;
                }

                std::filesystem::path root;
                if (!TryNormalizePath(rootText.View(), currentDirectory, root))
                {
                    continue;
                }
                root = WithoutTrailingSeparator(root);

                if (IsWithinRoot(resolved, root))
                {
                    normalizedOut = ToXclString(resolved);
                    return true;
                }
            }

            return false;
        }

        /// <summary>
        /// 判断命令是否允许执行。
        /// </summary>
        /// <param name="command">待执行的命令文本。</param>
        /// <returns>允许执行时为 true。</returns>
        /// <remarks>
        /// 依次检查：<see cref="AllowShell"/> 已开启、命令非空、长度不超过
        /// <see cref="MaxCommandLength"/>、不包含 <see cref="DeniedCommands"/>
        /// 中任一子串（大小写不敏感）。空命令一律拒绝，空拒绝项会被跳过。
        /// 长度按 UTF-8 字节数计算。
        /// </remarks>
        [[nodiscard]] bool CheckCommand(StringView command) const
        {
            if (!AllowShell)
            {
                return false;
            }
            if (command.Length() == 0 || command.Length() > MaxCommandLength)
            {
                return false;
            }

            const SizeType DeniedCommandsCount = DeniedCommands.Count();
            for (SizeType index = 0; index < DeniedCommandsCount; ++index)
            {
                const String& denied = DeniedCommands[index];
                if (denied.IsEmpty())
                {
                    continue;
                }
                if (ContainsIgnoreCase(command, denied.View()))
                {
                    return false;
                }
            }

            return true;
        }

        /// <summary>
        /// 大小写不敏感的子串查找，供 <see cref="CheckCommand"/> 复用。
        /// </summary>
        /// <param name="text">被搜索的文本。</param>
        /// <param name="needle">要查找的子串；为空时返回 false。</param>
        /// <returns>找到子串时为 true。</returns>
        /// <remarks>
        /// 只折叠 ASCII 字母，非 ASCII 字节按原值比较；不依赖进程 locale，
        /// 避免拒绝列表的匹配结果随宿主环境变化。
        /// </remarks>
        [[nodiscard]] static bool ContainsIgnoreCase(StringView text, StringView needle) noexcept
        {
            if (needle.Length() == 0 || needle.Length() > text.Length())
            {
                return false;
            }

            const SizeType lastStart = text.Length() - needle.Length();
            for (SizeType start = 0; start <= lastStart; ++start)
            {
                SizeType offset = 0;
                while (offset < needle.Length()
                       && FoldAscii(text[start + offset]) == FoldAscii(needle[offset]))
                {
                    ++offset;
                }
                if (offset == needle.Length())
                {
                    return true;
                }
            }
            return false;
        }

    private:
        /// <summary>把 ASCII 大写字母折叠为小写；其余字符原样返回。</summary>
        /// <param name="value">输入字符。</param>
        /// <returns>折叠后的字符。</returns>
        [[nodiscard]] static char FoldAscii(char value) noexcept
        {
            const unsigned char byte = static_cast<unsigned char>(value);
            if (byte >= static_cast<unsigned char>('A') && byte <= static_cast<unsigned char>('Z'))
            {
                return static_cast<char>(byte - static_cast<unsigned char>('A')
                                         + static_cast<unsigned char>('a'));
            }
            return value;
        }

        /// <summary>比较两个字符串是否 ASCII 大小写不敏感地相等。</summary>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <returns>相等时为 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length())
            {
                return false;
            }
            if (left.Length() == 0)
            {
                return true;
            }
            return std::equal(left.Data(), left.Data() + left.Length(), right.Data(),
                              [](char a, char b) noexcept
                              {
                                  return FoldAscii(a) == FoldAscii(b);
                              });
        }

        /// <summary>把 ASL 的 UTF-8 文本转换为 <c>std::filesystem::path</c>。</summary>
        /// <param name="text">UTF-8 文本。</param>
        /// <returns>文件系统路径。</returns>
        [[nodiscard]] static std::filesystem::path ToFilesystemPath(StringView text)
        {
            if (text.Length() == 0)
            {
                return std::filesystem::path();
            }

            const std::string narrow(text.Data(), text.Length());
#if defined(__cpp_char8_t)
            const std::u8string utf8(reinterpret_cast<const char8_t*>(narrow.data()), narrow.size());
            return std::filesystem::path(utf8);
#else
            return std::filesystem::path(narrow);
#endif
        }

        /// <summary>把规范化后的路径转回 ASL 的 UTF-8 字符串。</summary>
        /// <param name="value">文件系统路径。</param>
        /// <returns>UTF-8 文本。</returns>
        [[nodiscard]] static String ToXclString(const std::filesystem::path& value)
        {
#if defined(__cpp_char8_t)
            const std::u8string text = value.u8string();
            return String(reinterpret_cast<const char*>(text.data()), text.size());
#else
            const std::string text = value.u8string();
            return String(text.data(), text.size());
#endif
        }

        /// <summary>
        /// 把输入路径解析为绝对路径并做词法 / 符号链接归一化。
        /// </summary>
        /// <param name="rawText">原始路径文本。</param>
        /// <param name="baseText">相对路径的基准目录；为空时使用进程当前目录。</param>
        /// <param name="normalizedOut">成功时写入规范化结果。</param>
        /// <returns>成功时为 true。</returns>
        /// <remarks>
        /// 相对路径先与基准目录拼接；基准目录本身也是相对路径时，再相对进程当前
        /// 目录解析。规范化失败时退回 <c>absolute + lexically_normal</c>，保证
        /// <c>..</c> 一定被消解；两种方式都无法得到绝对路径时返回 false。
        /// </remarks>
        [[nodiscard]] static bool TryNormalizePath(StringView rawText, StringView baseText,
                                                   std::filesystem::path& normalizedOut)
        {
            if (rawText.Length() == 0)
            {
                return false;
            }

            const std::filesystem::path raw = ToFilesystemPath(rawText);
            if (raw.empty())
            {
                return false;
            }

            std::filesystem::path combined = raw;
            if (raw.is_relative())
            {
                std::filesystem::path base;
                if (baseText.Length() == 0)
                {
                    std::error_code error;
                    base = std::filesystem::current_path(error);
                    if (error)
                    {
                        return false;
                    }
                }
                else
                {
                    base = ToFilesystemPath(baseText);
                    if (base.is_relative())
                    {
                        std::error_code error;
                        const std::filesystem::path workingDirectory = std::filesystem::current_path(error);
                        if (error)
                        {
                            return false;
                        }
                        base = workingDirectory / base;
                    }
                }
                combined = base / raw;
            }

            std::error_code error;
            std::filesystem::path resolved = std::filesystem::weakly_canonical(combined, error);
            if (error)
            {
                error.clear();
                resolved = std::filesystem::absolute(combined, error);
                if (error)
                {
                    return false;
                }
                resolved = resolved.lexically_normal();
            }

            if (resolved.empty() || resolved.is_relative())
            {
                return false;
            }

            normalizedOut = resolved;
            return true;
        }

        /// <summary>比较两个路径组件是否相等（Windows 下忽略 ASCII 大小写）。</summary>
        /// <param name="left">左组件。</param>
        /// <param name="right">右组件。</param>
        /// <returns>相等时为 true。</returns>
        [[nodiscard]] static bool ComponentEquals(const std::filesystem::path& left,
                                                  const std::filesystem::path& right)
        {
            const std::string leftText = ComponentText(left);
            const std::string rightText = ComponentText(right);
#if ASL_PLATFORM_WINDOWS
            return EqualsIgnoreCase(leftText, rightText);
#else
            return leftText == rightText;
#endif
        }

        /// <summary>取得路径组件的 UTF-8 文本。</summary>
        /// <param name="component">单个路径组件。</param>
        /// <returns>组件文本。</returns>
        [[nodiscard]] static std::string ComponentText(const std::filesystem::path& component)
        {
#if defined(__cpp_char8_t)
            const std::u8string text = component.generic_u8string();
            return std::string(reinterpret_cast<const char*>(text.data()), text.size());
#else
            return component.generic_u8string();
#endif
        }

        /// <summary>
        /// 去掉路径末尾的分隔符（根路径本身除外）。
        /// </summary>
        /// <param name="value">已规范化的路径。</param>
        /// <returns>末尾不带多余分隔符的路径。</returns>
        /// <remarks>
        /// 路径迭代器会为以分隔符结尾的路径额外产生一个空组件，例如
        /// <c>C:\data\</c> 的组件是 <c>C:</c>、<c>/</c>、<c>data</c>、空串。
        /// 根目录若带尾部分隔符，组件前缀比较会把合法的根内路径判成不匹配；
        /// 因此在匹配前统一修剪根目录。根路径本身（<c>C:\</c> 或 <c>/</c>）
        /// 不做修剪，否则会丢失根目录组件。
        /// </remarks>
        [[nodiscard]] static std::filesystem::path WithoutTrailingSeparator(
            const std::filesystem::path& value)
        {
            std::filesystem::path result = value;
            while (!result.empty() && result.filename().empty() && result != result.root_path())
            {
                const std::filesystem::path parent = result.parent_path();
                if (parent == result)
                {
                    break;
                }
                result = parent;
            }
            return result;
        }

        /// <summary>
        /// 判断 <paramref name="candidate"/> 是否等于根目录或位于其下。
        /// </summary>
        /// <param name="candidate">已规范化的候选路径。</param>
        /// <param name="root">已规范化的根目录。</param>
        /// <returns>位于根内时为 true。</returns>
        /// <remarks>
        /// 逐段比较，根的组件序列必须完整出现在候选路径开头；根自身返回 true。
        /// 这正是与字符串前缀匹配的关键差异：<c>C:\data2</c> 的组件是
        /// <c>C:</c>、<c>\</c>、<c>data2</c>，与根 <c>C:\data</c> 的
        /// <c>data</c> 段不相等，因此不会被误判为根内路径。
        /// </remarks>
        [[nodiscard]] static bool IsWithinRoot(const std::filesystem::path& candidate,
                                               const std::filesystem::path& root)
        {
            auto candidatePart = candidate.begin();
            const auto candidateEnd = candidate.end();

            for (auto rootPart = root.begin(); rootPart != root.end(); ++rootPart)
            {
                if (candidatePart == candidateEnd)
                {
                    return false;
                }
                if (!ComponentEquals(*candidatePart, *rootPart))
                {
                    return false;
                }
                ++candidatePart;
            }

            return true;
        }
    };
}
