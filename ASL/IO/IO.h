#pragma once

// ============================================================================
//  ASL/IO/IO.h
//  IO 门类汇总头
//
//  顶层
//  --------------------------------------------------------------------------
//    Path.h        —— 路径字符串运算（Combine / Normalize / GetFullPath ...）
//    FileSystem.h  —— 内部原语：路径转换、文件信息、通配符匹配
//    File.h        —— 整文件读写、复制、移动、时间戳
//    Directory.h   —— 目录创建（递归）、删除、枚举
//    FileSystemInfo.h —— FileInfo / DirectoryInfo / DriveInfo（绑定路径的对象）
//    FileEnums.h   —— FileAccess / FileMode / FileShare / FileOptions /
//                     SearchOption / FileStreamOptions（.NET 口径）
//    Stream.h      —— Stream 抽象 + SeekOrigin + NullStream + MemoryStream + FileStream
//    RandomAccess.h —— SafeFileHandle + RandomAccess（同步偏移读写，无异步族）
//    Readers.h     —— BinaryReader / BinaryWriter / StringReader / StringWriter /
//                     BufferedStream（内部带 TextReader.h）
//    FileSystemWatcher.h —— 目录变更监视（事件队列 + WaitForChange）
//
//  子命名空间（与 .NET 的 System.IO.* 一一对应）
//  --------------------------------------------------------------------------
//    IO::Enumeration  —— FileSystemEnumerable<T> / FileSystemEntry /
//                        EnumerationOptions / FileSystemName
//    IO::Pipes        —— 匿名管道 / 命名管道（PipeStream 家族）
//    IO::Pipelines    —— Pipe / PipeReader / PipeWriter（缓冲区解耦）
//    IO::Compression  —— DEFLATE / gzip / zlib / ZIP 归档
//    IO::Hashing      —— NonCryptographicHashAlgorithm 基类 + Crc32 / Crc32C /
//                        Crc64 / XxHash32 / XxHash64 / XxHash3 / XxHash128
//    IO::IsolatedStorage —— IsolatedStorageFile（按用户/机器的沙箱目录）
// ============================================================================

#include "Path.h"
#include "FileSystem.h"
#include "File.h"
#include "Directory.h"
#include "FileSystemInfo.h"
#include "FileEnums.h"
#include "Stream.h"
#include "RecordFraming.h"
#include "RandomAccess.h"
#include "Readers.h"
#include "AtomicFile.h"
#include "TempDirectory.h"
#include "FileLock.h"
#include "PathTemplate.h"
#include "FileSystemWatcher.h"
#include "MemoryMappedFiles/MemoryMappedFiles.h"

#include "Enumeration/Enumeration.h"
#include "Pipes/Pipes.h"
#include "Pipelines/Pipelines.h"
#include "Compression/Compression.h"
#include "Hashing/Hashing.h"
#include "Hashing/Crc32C.h"
#include "Hashing/XxHash3.h"
#include "IsolatedStorage/IsolatedStorageFile.h"
#include "Packaging/Package.h"
#include "LineTail.h"

// ---- 合并自 IO/ByteSizeFormat.h ----
// ============================================================================
//  ASL/IO/ByteSizeFormat.h
//  字节量可读格式互转：1024 进制缩放、一位小数与溢出保护
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  日志、监控面板与 CLI 参数常需要在原始字节数和 "1.5 KB" 这类可读文本
//  之间转换。用浮点格式化既慢又可能丢失大整数精度；本文件完全使用整数
//  除法与 0..9 小数位生成文本，解析时按单位乘回 1024 的幂并检测溢出，
//  失败不改输出。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::IO
{
    /// <summary>字节数量与人类可读单位的互转工具。</summary>
    class ByteSizeFormat final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ByteSizeFormat() = delete;

        /// <summary>把字节数格式化为 B/KB/MB/GB/TB 文本（保留一位小数）。</summary>
        /// <param name="bytes">字节数。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType Format(UInt64 bytes, String& output)
        {
            output.Clear();
            static const char* units[] = { "B", "KB", "MB", "GB", "TB" };
            SizeType unit = 0;
            UInt64 scaled = bytes;
            while (scaled >= 1024ull && unit + 1 < 5)
            {
                scaled /= 1024ull;
                ++unit;
            }
            AppendUInt(output, scaled);
            if (unit > 0)
            {
                UInt64 divisor = 1;
                for (SizeType i = 0; i < unit; ++i) { divisor *= 1024ull; }
                const UInt64 fraction = ((bytes % divisor) * 10ull) / divisor;
                output.PushBack('.');
                output.PushBack(static_cast<char>('0' + fraction));
                output.PushBack(' ');
                Append(output, StringView(units[unit]));
            }
            else
            {
                output.PushBack(' ');
                output.PushBack('B');
            }
            return output.Length();
        }

        /// <summary>解析带可选单位的字节量文本。</summary>
        /// <param name="text">如 "512"、"1.5 KB"、"2 MiB"。</param>
        /// <param name="output">成功时写入字节数；失败保持不变。</param>
        /// <returns>合法且无溢出返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, UInt64& output) noexcept
        {
            SizeType pos = 0;
            UInt64 integerPart = 0;
            if (!ReadUInt(text, pos, integerPart)) { return false; }
            UInt64 fraction = 0;
            UInt64 fractionDivisor = 1;
            if (pos < text.Length() && text[pos] == '.')
            {
                ++pos;
                if (pos >= text.Length() || text[pos] < '0' || text[pos] > '9')
                {
                    return false;
                }
                while (pos < text.Length() && text[pos] >= '0' && text[pos] <= '9')
                {
                    if (fractionDivisor < 1000000000ull)
                    {
                        fraction = fraction * 10ull +
                                   static_cast<UInt64>(text[pos] - '0');
                        fractionDivisor *= 10ull;
                    }
                    ++pos;
                }
            }
            while (pos < text.Length() && text[pos] == ' ') { ++pos; }
            UInt64 scale = 1;
            if (pos < text.Length() && !ParseUnit(text.SubView(pos), scale))
            {
                return false;
            }
            if (scale != 1 &&
                integerPart > 0xFFFFFFFFFFFFFFFFull / scale)
            {
                return false;
            }
            UInt64 result = integerPart * scale;
            if (fraction != 0)
            {
                const UInt64 extra = (fraction * scale) / fractionDivisor;
                if (result > 0xFFFFFFFFFFFFFFFFull - extra) { return false; }
                result += extra;
            }
            output = result;
            return true;
        }

        /// <summary>解析字节单位后缀并给出 1024 进制倍率。</summary>
        /// <param name="unit">单位文本（忽略大小写与末尾 i）。</param>
        /// <param name="scale">成功时写入倍率。</param>
        /// <returns>识别成功返回 true；空串视为 B。</returns>
        [[nodiscard]] static bool ParseUnit(StringView unit,
                                              UInt64& scale) noexcept
        {
            if (unit.IsEmpty())
            {
                scale = 1;
                return true;
            }
            if (unit.Length() > 1 && Lower(unit[unit.Length() - 1]) == 'b')
            {
                SizeType letters = unit.Length() - 1;
                if (letters > 0 &&
                    (unit[letters - 1] == 'i' || unit[letters - 1] == 'I'))
                {
                    --letters;
                }
                unit = unit.SubView(0, letters);
            }
            if (unit.IsEmpty())
            {
                scale = 1;
                return true;
            }
            if (unit.Length() != 1) { return false; }
            switch (Lower(unit[0]))
            {
            case 'b': scale = 1ull; return true;
            case 'k': scale = 1024ull; return true;
            case 'm': scale = 1024ull * 1024ull; return true;
            case 'g': scale = 1024ull * 1024ull * 1024ull; return true;
            case 't':
                scale = 1024ull * 1024ull * 1024ull * 1024ull;
                return true;
            default: return false;
            }
        }

    private:
        [[nodiscard]] static char Lower(char ch) noexcept
        {
            return (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch + 32) : ch;
        }

        static void AppendUInt(String& output, UInt64 value)
        {
            char digits[24];
            SizeType count = 0;
            do
            {
                digits[count++] = static_cast<char>('0' + value % 10ull);
                value /= 10ull;
            } while (value != 0);
            for (SizeType i = count; i > 0; --i)
            {
                output.PushBack(digits[i - 1]);
            }
        }

        static void Append(String& output, StringView text)
        {
            output.Reserve(output.Length() + text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                output.PushBack(text[i]);
            }
        }

        [[nodiscard]] static bool ReadUInt(StringView text, SizeType& pos,
                                             UInt64& value) noexcept
        {
            if (pos >= text.Length() || text[pos] < '0' || text[pos] > '9')
            {
                return false;
            }
            UInt64 result = 0;
            while (pos < text.Length() && text[pos] >= '0' && text[pos] <= '9')
            {
                const UInt64 digit = static_cast<UInt64>(text[pos] - '0');
                if (result > (0xFFFFFFFFFFFFFFFFull - digit) / 10ull)
                {
                    return false;
                }
                result = result * 10ull + digit;
                ++pos;
            }
            value = result;
            return true;
        }
    };
}  // namespace ASL::IO

// ---- 合并自 IO/FileNameSanitize.h ----
// ============================================================================
//  ASL/IO/FileNameSanitize.h
//  文件名净化：非法字符替换、首尾点空格修剪、Windows 保留名规避与长度限制
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::IO
{
    /// <summary>跨平台文件名净化工具（不作文件系统存在性检查）。</summary>
    class FileNameSanitize final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FileNameSanitize() = delete;

        /// <summary>净化文件名或单段路径。</summary>
        /// <param name="name">原始名称。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <param name="windows">是否额外替换 Windows 禁用字符并规避保留名。</param>
        /// <param name="maxLength">最大字节数；0 表示不限制。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Sanitize(StringView name, String& output,
                                  bool windows = true, SizeType maxLength = 255)
        {
            output.Clear();
            output.Reserve(name.Length());
            const SizeType nameLength = name.Length();
            for (SizeType index = 0; index < nameLength; ++index)
            {
                const unsigned char ch = static_cast<unsigned char>(name[index]);
                bool invalid = ch < 0x20 || ch == 0x7F || ch == '/' || ch == '\\';
                if (windows &&
                    (ch == ':' || ch == '*' || ch == '?' || ch == '"' ||
                     ch == '<' || ch == '>' || ch == '|'))
                {
                    invalid = true;
                }
                output.PushBack(invalid ? '_' : static_cast<char>(ch));
            }
            TrimTrailing(output);
            if (output.IsEmpty()) { output.PushBack('_'); }
            if (windows && IsReserved(output))
            {
                String prefixed;
                prefixed.PushBack('_');
                for (SizeType index = 0; index < output.Length(); ++index)
                {
                    prefixed.PushBack(output[index]);
                }
                output = prefixed;
            }
            if (maxLength != 0 && output.Length() > maxLength)
            {
                String truncated;
                for (SizeType index = 0; index < maxLength; ++index)
                {
                    truncated.PushBack(output[index]);
                }
                TrimTrailing(truncated);
                if (truncated.IsEmpty()) { truncated.PushBack('_'); }
                output = truncated;
            }
            return output.Length();
        }

        /// <summary>判断名称是否为 Windows 保留设备名（大小写不敏感，忽略扩展名）。</summary>
        /// <param name="name">文件名。</param>
        /// <returns>属于 CON/PRN/AUX/NUL/COM1-9/LPT1-9 返回 true。</returns>
        [[nodiscard]] static bool IsReserved(StringView name) noexcept
        {
            SizeType baseLength = 0;
            while (baseLength < name.Length() && name[baseLength] != '.') { ++baseLength; }
            const StringView base = name.SubString(0, baseLength);
            if (EqualsIgnoreCase(base, StringView("CON")) ||
                EqualsIgnoreCase(base, StringView("PRN")) ||
                EqualsIgnoreCase(base, StringView("AUX")) ||
                EqualsIgnoreCase(base, StringView("NUL")))
            {
                return true;
            }
            if (base.Length() == 4)
            {
                if (EqualsIgnoreCase(base.SubString(0, 3), StringView("COM")) ||
                    EqualsIgnoreCase(base.SubString(0, 3), StringView("LPT")))
                {
                    const char digit = base[3];
                    return digit >= '1' && digit <= '9';
                }
            }
            return false;
        }

    private:
        /// <summary>去除末尾的点与空格。</summary>
        /// <param name="text">待修剪字符串。</param>
        static void TrimTrailing(String& text) noexcept
        {
            SizeType length = text.Length();
            SizeType end = length;
            while (end > 0 && (text[end - 1] == '.' || text[end - 1] == ' ')) { --end; }
            if (end == length) { return; }
            String trimmed;
            for (SizeType index = 0; index < end; ++index)
            {
                trimmed.PushBack(text[index]);
            }
            text = trimmed;
        }

        /// <summary>ASCII 大小写不敏感比较。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>长度相同且忽略大小写一致返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left,
                                                     StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType index = 0; index < leftLength; ++index)
            {
                char a = left[index];
                char b = right[index];
                if (a >= 'a' && a <= 'z') { a = static_cast<char>(a - 'a' + 'A'); }
                if (b >= 'a' && b <= 'z') { b = static_cast<char>(b - 'a' + 'A'); }
                if (a != b) { return false; }
            }
            return true;
        }
    };
}  // namespace ASL::IO

// ---- 合并自 IO/PathNormalize.h ----
// ============================================================================
//  ASL/IO/PathNormalize.h
//  词法路径规范化：折叠分隔符与点段、处理 .. 回退、保留绝对/相对语义
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  配置里的相对路径、归档条目与日志路径常含有重复斜杠、./ 与 a/../。
//  若直接拼接到文件系统，既产生不稳定字符串又可能留下目录穿越段。本文件
//  只做词法规范化：统一 '/'、去掉 '.'、在可回退时消去 '..'（相对路径
//  开头无法回退的 '..' 保留），并附带文件名、扩展名与绝对路径判定。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"

namespace ASL::IO
{
    /// <summary>POSIX 风格词法路径规范化与组成部分提取工具。</summary>
    class PathNormalize final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PathNormalize() = delete;

        /// <summary>判断路径是否以分隔符开头（绝对路径）。</summary>
        /// <param name="path">路径文本。</param>
        /// <returns>以 '/' 或 '\\' 开头返回 true。</returns>
        [[nodiscard]] static bool IsAbsolute(StringView path) noexcept
        {
            if (path.IsEmpty()) { return false; }
            return IsSeparator(path[0]);
        }

        /// <summary>规范化路径文本（'\\' 视为分隔符，输出统一用 '/'）。</summary>
        /// <param name="path">原始路径。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType Normalize(StringView path, String& output)
        {
            output.Clear();
            if (path.IsEmpty())
            {
                output.PushBack('.');
                return 1;
            }
            const bool absolute = IsSeparator(path[0]);
            Collections::List<StringView> parts;
            SizeType pos = 0;
            const SizeType length = path.Length();
            while (pos < length)
            {
                while (pos < length && IsSeparator(path[pos])) { ++pos; }
                if (pos >= length) { break; }
                const SizeType start = pos;
                while (pos < length && !IsSeparator(path[pos])) { ++pos; }
                const StringView segment = path.SubView(start, pos - start);
                if (segment == StringView(".")) { continue; }
                if (segment == StringView(".."))
                {
                    if (parts.Count() > 0 &&
                        !(parts[parts.Count() - 1] == StringView("..")))
                    {
                        parts.PopBack();
                    }
                    else if (!absolute)
                    {
                        parts.PushBack(segment);
                    }
                    continue;
                }
                parts.PushBack(segment);
            }
            if (absolute) { output.PushBack('/'); }
            for (SizeType i = 0; i < parts.Count(); ++i)
            {
                if (i != 0) { output.PushBack('/'); }
                const StringView part = parts[i];
                output.Reserve(output.Length() + part.Length());
                for (SizeType j = 0; j < part.Length(); ++j)
                {
                    output.PushBack(part[j]);
                }
            }
            if (output.IsEmpty()) { output.PushBack('.'); }
            return output.Length();
        }

        /// <summary>提取最后一个分隔符之后的文件名词。</summary>
        /// <param name="path">路径文本。</param>
        /// <returns>文件名视图；尾部为分隔符或空路径时为空。</returns>
        [[nodiscard]] static StringView FileName(StringView path) noexcept
        {
            SizeType lastSeparator = static_cast<SizeType>(-1);
            const SizeType pathLength = path.Length();
            for (SizeType i = 0; i < pathLength; ++i)
            {
                if (IsSeparator(path[i])) { lastSeparator = i; }
            }
            if (lastSeparator == static_cast<SizeType>(-1)) { return path; }
            const SizeType start = lastSeparator + 1;
            return path.SubView(start, path.Length() - start);
        }

        /// <summary>提取文件名最后一个点开始的扩展名（含点）。</summary>
        /// <param name="path">路径文本。</param>
        /// <returns>扩展名视图；无扩展名或以点开头的隐藏文件返回空。</returns>
        [[nodiscard]] static StringView Extension(StringView path) noexcept
        {
            SizeType baseStart = 0;
            const SizeType pathLength = path.Length();
            for (SizeType i = 0; i < pathLength; ++i)
            {
                if (IsSeparator(path[i])) { baseStart = i + 1; }
            }
            SizeType dot = static_cast<SizeType>(-1);
            for (SizeType i = baseStart; i < path.Length(); ++i)
            {
                if (path[i] == '.') { dot = i; }
            }
            if (dot == static_cast<SizeType>(-1) || dot == baseStart)
            {
                return StringView();
            }
            return path.SubView(dot, path.Length() - dot);
        }

    private:
        [[nodiscard]] static bool IsSeparator(char ch) noexcept
        {
            return ch == '/' || ch == '\\';
        }
    };
}  // namespace ASL::IO

// ---- 合并自 IO/PathTree.h ----
// ============================================================================
//  ASL/IO/PathTree.h
//  路径树词法：段深度、父路径、共同祖先与包含关系
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  虚拟文件系统、归档浏览器与沙箱校验需要判断路径层级、父目录以及
//  某路径是否位于根目录之内。调用操作系统 API 既慢又依赖文件是否存在；
//  本文件只做词法段分析，统一 '/' 与 '\\'，可安全用于未落地路径。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "StreamScanPerfKernels.h"

namespace ASL::IO
{
    /// <summary>路径层级、父路径与祖先关系词法工具。</summary>
    class PathTree final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PathTree() = delete;

        /// <summary>统计路径中的有效段数（忽略分隔符与点段）。</summary>
        /// <param name="path">路径文本。</param>
        /// <returns>段数；根路径返回 0。</returns>
        [[nodiscard]] static SizeType Depth(StringView path) noexcept
        {
            SizeType depth = 0;
            SizeType pos = 0;
            const SizeType pathLength = path.Length();
            while (pos < pathLength)
            {
                while (pos < path.Length() && IsSep(path[pos])) { ++pos; }
                if (pos >= path.Length()) { break; }
                const SizeType start = pos;
                while (pos < path.Length() && !IsSep(path[pos])) { ++pos; }
                const StringView seg = path.SubView(start, pos - start);
                if (seg != StringView(".")) { ++depth; }
            }
            return depth;
        }

        /// <summary>提取父路径（词法，不检查文件系统）。</summary>
        /// <param name="path">路径文本。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>父路径字节数；根路径返回 "/"，无父段返回 "."。</returns>
        [[nodiscard]] static SizeType Parent(StringView path, String& output)
        {
            output.Clear();
            output.Reserve(path.Length());
            const bool absolute = !path.IsEmpty() && IsSep(path[0]);
            Collections::List<StringView> parts;
            Split(path, parts);
            if (parts.Count() <= 1)
            {
                output.PushBack(absolute ? '/' : '.');
                return output.Length();
            }
            parts.PopBack();
            if (absolute) { output.PushBack('/'); }
            for (SizeType i = 0; i < parts.Count(); ++i)
            {
                if (i != 0) { output.PushBack('/'); }
                Append(output, parts[i]);
            }
            return output.Length();
        }

        /// <summary>计算两条路径的最长公共祖先段。</summary>
        /// <param name="left">第一条路径。</param>
        /// <param name="right">第二条路径。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>祖先路径字节数；无公共段返回 "/" 或 "."。</returns>
        [[nodiscard]] static SizeType CommonAncestor(StringView left,
                                                       StringView right,
                                                       String& output)
        {
            output.Clear();
            output.Reserve(left.Length());
            const bool absolute = (!left.IsEmpty() && IsSep(left[0])) &&
                                  (!right.IsEmpty() && IsSep(right[0]));
            Collections::List<StringView> a;
            Collections::List<StringView> b;
            Split(left, a);
            Split(right, b);
            SizeType common = 0;
            const SizeType limit = a.Count() < b.Count() ? a.Count() : b.Count();
            while (common < limit && a[common] == b[common]) { ++common; }
            if (absolute) { output.PushBack('/'); }
            for (SizeType i = 0; i < common; ++i)
            {
                if (i != 0) { output.PushBack('/'); }
                Append(output, a[i]);
            }
            if (output.IsEmpty()) { output.PushBack('.'); }
            return output.Length();
        }

        /// <summary>判断 path 是否在 ancestor 之下（按完整段匹配）。</summary>
        /// <param name="ancestor">祖先路径。</param>
        /// <param name="path">待检查路径。</param>
        /// <returns>path 的段序列以 ancestor 开头返回 true；根祖先匹配任意路径。</returns>
        [[nodiscard]] static bool IsWithin(StringView ancestor,
                                             StringView path) noexcept
        {
            Collections::List<StringView> a;
            Collections::List<StringView> b;
            Split(ancestor, a);
            Split(path, b);
            if (a.Count() > b.Count()) { return false; }
            for (SizeType i = 0; i < a.Count(); ++i)
            {
                if (a[i] != b[i]) { return false; }
            }
            return true;
        }

    private:
        [[nodiscard]] static bool IsSep(char ch) noexcept
        {
            return ch == '/' || ch == '\\';
        }

        static void Split(StringView path, Collections::List<StringView>& parts)
        {
            SizeType pos = 0;
            const SizeType length = path.Length();
            while (pos < length)
            {
                while (pos < length && IsSep(path[pos])) { ++pos; }
                if (pos >= length) { break; }
                const SizeType start = pos;
                while (pos < length && !IsSep(path[pos])) { ++pos; }
                const StringView seg = path.SubView(start, pos - start);
                if (seg != StringView(".")) { parts.PushBack(seg); }
            }
        }

        static void Append(String& output, StringView text)
        {
            output.Reserve(output.Length() + text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                output.PushBack(text[i]);
            }
        }
    };
}  // namespace ASL::IO

// ---- 合并自 IO/FileNameHashFast.h（已移除 Fast 后缀）----
namespace ASL::IO
{
    /// <summary>文件名的稳定哈希与等价判定。</summary>
    /// <remarks>
    /// 目录索引常需要"文件名 → 桶"的映射；这里把 ASCII 大写折叠为小写后
    /// 做 FNV-1a，保证大小写不同的同名文件命中同一个桶。
    /// </remarks>
    class FileNameHash final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FileNameHash() = delete;
        /// <summary>计算文件名哈希。</summary>
        /// <param name="name">文件名。</param>
        /// <param name="ignoreCase">是否忽略 ASCII 大小写。</param>
        /// <returns>64 位哈希。</returns>
        [[nodiscard]] static UInt64 Hash(StringView name, bool ignoreCase = true) noexcept
        {
            UInt64 hash = 14695981039346656037ull;
            const SizeType nameLength = name.Length();
            for (SizeType i = 0; i < nameLength; ++i)
            {
                char ch = name.Data()[i];
                if (ignoreCase && ch >= 'A' && ch <= 'Z') { ch = static_cast<char>(ch - 'A' + 'a'); }
                hash ^= static_cast<Byte>(ch);
                hash *= 1099511628211ull;
            }
            return hash;
        }
        /// <summary>比较两个文件名（可选忽略大小写）。</summary>
        /// <param name="left">左文件名。</param>
        /// <param name="right">右文件名。</param>
        /// <param name="ignoreCase">是否忽略大小写。</param>
        /// <returns>相同返回 true。</returns>
        [[nodiscard]] static bool Equals(StringView left, StringView right,
                                         bool ignoreCase = true) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType i = 0; i < leftLength; ++i)
            {
                char a = left.Data()[i];
                char b = right.Data()[i];
                if (ignoreCase)
                {
                    if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                    if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                }
                if (a != b) { return false; }
            }
            return true;
        }
        /// <summary>映射到桶下标。</summary>
        /// <param name="name">文件名。</param>
        /// <param name="bucketCount">桶数（2 的幂）。</param>
        /// <returns>桶下标。</returns>
        [[nodiscard]] static SizeType Bucket(StringView name, SizeType bucketCount) noexcept
        {
            if (bucketCount == 0) { return 0; }
            return static_cast<SizeType>(Hash(name) & static_cast<UInt64>(bucketCount - 1));
        }
        /// <summary>取扩展名（含点，大小写保留）。</summary>
        /// <param name="name">文件名。</param>
        /// <returns>扩展名视图；无扩展名返回空视图。</returns>
        [[nodiscard]] static StringView Extension(StringView name) noexcept
        {
            SizeType dot = name.Length();
            for (SizeType i = name.Length(); i > 0; --i)
            {
                const char ch = name.Data()[i - 1];
                if (ch == '.')
                {
                    dot = i - 1;
                    break;
                }
                if (ch == '/' || ch == '\\') { return StringView(); }
            }
            if (dot >= name.Length()) { return StringView(); }
            return name.SubString(dot);
        }
    };
}

// ---- 合并自 IO/PathCompareFast.h（已移除 Fast 后缀）----
namespace ASL::IO
{
    /// <summary>路径比较（大小写不敏感、分隔符归一）。</summary>
    /// <remarks>
    /// Windows 路径常见反斜杠与正斜杠混用、盘符大小写不一；
    /// 比较时把 '\\' 视为 '/'、字母折叠为小写，避免先规范化再比较的分配。
    /// </remarks>
    class PathCompare final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PathCompare() = delete;
        /// <summary>比较两个路径是否等价。</summary>
        /// <param name="left">左路径。</param>
        /// <param name="right">右路径。</param>
        /// <returns>等价返回 true。</returns>
        [[nodiscard]] static bool Equals(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType i = 0; i < leftLength; ++i)
            {
                if (Normalize(left.Data()[i]) != Normalize(right.Data()[i])) { return false; }
            }
            return true;
        }
        /// <summary>路径哈希（与 Equals 一致的等价类）。</summary>
        /// <param name="path">路径。</param>
        /// <returns>64 位哈希。</returns>
        [[nodiscard]] static UInt64 Hash(StringView path) noexcept
        {
            UInt64 hash = 14695981039346656037ull;
            const SizeType pathLength = path.Length();
            for (SizeType i = 0; i < pathLength; ++i)
            {
                hash ^= static_cast<Byte>(Normalize(path.Data()[i]));
                hash *= 1099511628211ull;
            }
            return hash;
        }
        /// <summary>比较两个路径的字典序（按归一化字符）。</summary>
        /// <param name="left">左路径。</param>
        /// <param name="right">右路径。</param>
        /// <returns>左小返回 -1，相等返回 0，左大返回 1。</returns>
        [[nodiscard]] static int Compare(StringView left, StringView right) noexcept
        {
            const SizeType limit = left.Length() < right.Length() ? left.Length() : right.Length();
            for (SizeType i = 0; i < limit; ++i)
            {
                const char a = Normalize(left.Data()[i]);
                const char b = Normalize(right.Data()[i]);
                if (a != b) { return a < b ? -1 : 1; }
            }
            if (left.Length() == right.Length()) { return 0; }
            return left.Length() < right.Length() ? -1 : 1;
        }
    private:
        /// <summary>字符归一化（分隔符与大小写）。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>归一化字符。</returns>
        [[nodiscard]] static char Normalize(char ch) noexcept
        {
            if (ch == '\\') { return '/'; }
            if (ch >= 'A' && ch <= 'Z') { return static_cast<char>(ch - 'A' + 'a'); }
            return ch;
        }
    };
}
