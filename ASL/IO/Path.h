#pragma once

// ============================================================================
//  ASL/IO/Path.h
//  路径字符串处理
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 所有对外接口都用 ASL::String（UTF-8）。Windows 上真正调用系统 API 之前
//     统一转成 UTF-16（MultiByteToWideChar / WideCharToMultiByte），
//     这样中文、emoji 路径都不会被 ANSI 代码页弄坏。
//  2. 这里只做"字符串层面"的路径运算，不访问文件系统：
//     Combine / GetFileName / Normalize 等纯函数可以放心在任意位置调用。
//  3. 分隔符同时接受 '/' 与 '\\'（Windows 历史遗留），输出时统一用平台分隔符。
// ============================================================================

#include "../Collections/Span.h"
#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

#include <chrono>
#include <cstdlib>
#include <string>

#if defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
    #include "../Internal/WindowsAnsiMapping.h"
#else
    #include <sys/stat.h>
    #include <unistd.h>
#endif

namespace ASL::IO
{
    namespace Implementation
    {
        /// <summary>平台原生路径类型：Windows 为 UTF-16，POSIX 为 UTF-8 字节串</summary>
#if defined(_WIN32)
        /// <summary>别名 <c>NativePath</c>：等价于声明中的目标类型。</summary>
        using NativePath = std::wstring;

        /// <summary>UTF-8 → UTF-16；失败返回空串</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline std::wstring Utf8ToWide(const char* text, SizeType length)
        {
            if (text == nullptr || length == 0)
            {
                return std::wstring();
            }
            // 先问长度（cchWideChar = 0），再按长度分配，避免缓冲区溢出
            int required = ::MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text,
                                                 static_cast<int>(length), nullptr, 0);
            if (required <= 0)
            {
                return std::wstring();
            }
            std::wstring result(static_cast<SizeType>(required), L'\0');
            int written = ::MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text,
                                                static_cast<int>(length), result.data(), required);
            if (written <= 0)
            {
                return std::wstring();
            }
            return result;
        }

        /// <summary>UTF-16 → UTF-8</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline String WideToUtf8(const wchar_t* text, SizeType length)
        {
            if (text == nullptr || length == 0)
            {
                return String();
            }
            int required = ::WideCharToMultiByte(CP_UTF8, 0, text, static_cast<int>(length),
                                                 nullptr, 0, nullptr, nullptr);
            if (required <= 0)
            {
                return String();
            }
            Collections::List<char> buffer;
            buffer.Resize(static_cast<SizeType>(required));
            int written = ::WideCharToMultiByte(CP_UTF8, 0, text, static_cast<int>(length),
                                                buffer.Data(), required, nullptr, nullptr);
            if (written <= 0)
            {
                return String();
            }
            return String(buffer.Data(), static_cast<SizeType>(written));
        }

        /// <summary>执行 <c>ToNativePath</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] inline NativePath ToNativePath(const String& path)
        {
            return Utf8ToWide(path.CStr(), path.Length());
        }

        /// <summary>从输入构造或解析出 <c>FromNativePath</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline String FromNativePath(const std::wstring& path)
        {
            return WideToUtf8(path.c_str(), path.size());
        }
#else
        /// <summary>别名 <c>NativePath</c>：等价于声明中的目标类型。</summary>
        using NativePath = std::string;

        /// <summary>执行 <c>ToNativePath</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] inline NativePath ToNativePath(const String& path)
        {
            return NativePath(path.CStr(), path.Length());
        }

        /// <summary>从输入构造或解析出 <c>FromNativePath</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline String FromNativePath(const NativePath& path)
        {
            return String(path.c_str(), path.size());
        }
#endif
    }  // namespace Implementation

    // ========================================================================
    //  Path
    // ========================================================================
    /// <summary>类型 <c>Path</c>：职责与用法见下列公开成员。</summary>
    class Path final
    {
    public:
        /// <summary>平台首选分隔符</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr char DirectorySeparator() noexcept
        {
#if defined(_WIN32)
            return '\\';
#else
            return '/';
#endif
        }

        /// <summary>提供 <c>AltDirectorySeparator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr char AltDirectorySeparator() noexcept
        {
            return '/';
        }

        /// <summary>提供 <c>VolumeSeparator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr char VolumeSeparator() noexcept
        {
            return ':';
        }

        /// <summary>是否为路径分隔符（Windows 同时接受两种）</summary>
        /// <param name="character">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr bool IsSeparator(char character) noexcept
        {
#if defined(_WIN32)
            return character == '/' || character == '\\';
#else
            return character == '/';
#endif
        }

        // --------------------------------------------------------------------
        // 拼接
        // --------------------------------------------------------------------
        /// <summary>拼接两段路径；第二段是绝对路径时直接返回第二段</summary>
        /// <param name="left">其类型与用途由方法签名决定。</param>
        /// <param name="right">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String Combine(const String& left, const String& right)
        {
            if (left.IsEmpty())
            {
                return right;
            }
            if (right.IsEmpty())
            {
                return left;
            }
            if (IsPathRooted(right))
            {
                return right;
            }

            StringBuilder builder;
            builder.Append(left);
            if (!IsSeparator(left[left.Length() - 1]))
            {
                builder.Append(DirectorySeparator());
            }
            // 跳过右操作数开头的多余分隔符
            SizeType start = 0;
            while (start < right.Length() && IsSeparator(right[start]))
            {
                ++start;
            }
            for (SizeType i = start; i < right.Length(); ++i)
            {
                // 统一成平台分隔符，避免出现 "dir/sub\file" 这样的混排
                builder.Append(IsSeparator(right[i]) ? DirectorySeparator() : right[i]);
            }
            return builder.ToStringMove();
        }

        /// <summary>把另一个对象的内容合并进当前对象；冲突处理见实现。</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="second">其类型与用途由方法签名决定。</param>
        /// <param name="third">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String Combine(const String& first, const String& second, const String& third)
        {
            return Combine(Combine(first, second), third);
        }

        // --------------------------------------------------------------------
        // 拆分
        // --------------------------------------------------------------------
        /// <summary>最后一个分隔符之后的部分</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String GetFileName(const String& path)
        {
            return GetFileName(path.Data(), path.Length());
        }

        /// <summary>取文件名部分（指针 + 长度，直接切片，只分配结果）。</summary>
        /// <param name="data">路径起始位置。</param>
        /// <param name="length">路径长度。</param>
        /// <returns>文件名；路径以分隔符结尾时为空串。</returns>
        [[nodiscard]] static String GetFileName(const char* data, SizeType length)
        {
            const SizeType index = LastSeparatorIndex(data, length);
            if (index == InvalidIndex)
            {
                return String(data, length);
            }
            return String(data + index + 1, length - index - 1);
        }

        /// <summary>取文件名部分（C 字符串版，不构造输入串）。</summary>
        /// <param name="path">路径。</param>
        /// <returns>文件名。</returns>
        [[nodiscard]] static String GetFileName(const char* path)
        {
            return path == nullptr ? String() : GetFileName(path, ::ASL::Memory::Detail::StringLength(path));
        }

        /// <summary>GetFileName（视图版，零拷贝）。</summary>
        /// <param name="path">路径视图。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String GetFileName(StringView path)
        {
            return GetFileName(path.Data(), path.Length());
        }

        /// <summary>去掉文件名后的目录；没有目录部分时返回空串</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String GetDirectoryName(const String& path)
        {
            return GetDirectoryName(path.Data(), path.Length());
        }

        /// <summary>取目录部分（指针 + 长度，直接切片）。</summary>
        /// <param name="data">路径起始位置。</param>
        /// <param name="length">路径长度。</param>
        /// <returns>目录；没有目录部分时返回空串。</returns>
        [[nodiscard]] static String GetDirectoryName(const char* data, SizeType length)
        {
            const SizeType index = LastSeparatorIndex(data, length);
            if (index == InvalidIndex)
            {
                return String();
            }
            if (index == 0)
            {
                return String(data, 1);   // 根目录 "/"
            }
            return String(data, index);
        }

        /// <summary>取目录部分（C 字符串版）。</summary>
        /// <param name="path">路径。</param>
        /// <returns>目录。</returns>
        [[nodiscard]] static String GetDirectoryName(const char* path)
        {
            return path == nullptr ? String() : GetDirectoryName(path, ::ASL::Memory::Detail::StringLength(path));
        }

        /// <summary>GetDirectoryName（视图版，零拷贝）。</summary>
        /// <param name="path">路径视图。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String GetDirectoryName(StringView path)
        {
            return GetDirectoryName(path.Data(), path.Length());
        }

        /// <summary>扩展名（含前导点）；没有扩展名返回空串</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String GetExtension(const String& path)
        {
            return GetExtension(path.Data(), path.Length());
        }

        /// <summary>取扩展名（指针 + 长度；不再先切出文件名再切扩展名）。</summary>
        /// <param name="data">路径起始位置。</param>
        /// <param name="length">路径长度。</param>
        /// <returns>扩展名（含点号）；没有时返回空串。</returns>
        [[nodiscard]] static String GetExtension(const char* data, SizeType length)
        {
            const SizeType separatorIndex = LastSeparatorIndex(data, length);
            const SizeType searchStart = (separatorIndex == InvalidIndex) ? 0 : separatorIndex + 1;
            for (SizeType i = length; i > searchStart; --i)
            {
                if (data[i - 1] == '.')
                {
                    return String(data + i - 1, length - i + 1);
                }
            }
            return String();
        }

        /// <summary>取扩展名（C 字符串版）。</summary>
        /// <param name="path">路径。</param>
        /// <returns>扩展名。</returns>
        [[nodiscard]] static String GetExtension(const char* path)
        {
            return path == nullptr ? String() : GetExtension(path, ::ASL::Memory::Detail::StringLength(path));
        }

        /// <summary>GetExtension（视图版，零拷贝）。</summary>
        /// <param name="path">路径视图。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String GetExtension(StringView path)
        {
            return GetExtension(path.Data(), path.Length());
        }

        /// <summary>判断当前对象是否具有 <c>HasExtension</c> 描述的特征或成员。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool HasExtension(const String& path)
        {
            return HasExtension(path.Data(), path.Length());
        }

        /// <summary>是否带扩展名（指针版，不分配任何缓冲区）。</summary>
        /// <param name="data">路径起始位置。</param>
        /// <param name="length">路径长度。</param>
        /// <returns>带扩展名时为 true。</returns>
        [[nodiscard]] static bool HasExtension(const char* data, SizeType length) noexcept
        {
            const SizeType separatorIndex = LastSeparatorIndex(data, length);
            const SizeType searchStart = (separatorIndex == InvalidIndex) ? 0 : separatorIndex + 1;
            for (SizeType i = length; i > searchStart; --i)
            {
                if (data[i - 1] == '.')
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>是否带扩展名（C 字符串版，零分配）。</summary>
        /// <param name="path">路径。</param>
        /// <returns>带扩展名时为 true。</returns>
        [[nodiscard]] static bool HasExtension(const char* path) noexcept
        {
            return path != nullptr && HasExtension(path, ::ASL::Memory::Detail::StringLength(path));
        }

        /// <summary>是否带扩展名（视图版，零分配）。</summary>
        /// <param name="path">路径视图。</param>
        /// <returns>带扩展名时为 true。</returns>
        [[nodiscard]] static bool HasExtension(StringView path) noexcept
        {
            return HasExtension(path.Data(), path.Length());
        }

        /// <summary>不含扩展名的文件名</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static String GetFileNameWithoutExtension(const String& path)
        {
            return GetFileNameWithoutExtension(path.Data(), path.Length());
        }

        /// <summary>取不含扩展名的文件名（指针 + 长度，一次扫描）。</summary>
        /// <param name="data">路径起始位置。</param>
        /// <param name="length">路径长度。</param>
        /// <returns>文件名（无扩展名）。</returns>
        [[nodiscard]] static String GetFileNameWithoutExtension(const char* data, SizeType length)
        {
            const SizeType separatorIndex = LastSeparatorIndex(data, length);
            const SizeType nameStart = (separatorIndex == InvalidIndex) ? 0 : separatorIndex + 1;
            for (SizeType i = length; i > nameStart; --i)
            {
                if (data[i - 1] == '.')
                {
                    return String(data + nameStart, i - 1 - nameStart);
                }
            }
            return String(data + nameStart, length - nameStart);
        }

        /// <summary>取不含扩展名的文件名（C 字符串版）。</summary>
        /// <param name="path">路径。</param>
        /// <returns>文件名（无扩展名）。</returns>
        [[nodiscard]] static String GetFileNameWithoutExtension(const char* path)
        {
            return path == nullptr ? String() : GetFileNameWithoutExtension(path, ::ASL::Memory::Detail::StringLength(path));
        }

        /// <summary>取不含扩展名的文件名（视图版，零拷贝）。</summary>
        /// <param name="path">路径视图。</param>
        /// <returns>文件名（无扩展名）。</returns>
        [[nodiscard]] static String GetFileNameWithoutExtension(StringView path)
        {
            return GetFileNameWithoutExtension(path.Data(), path.Length());
        }

        /// <summary>替换扩展名；extension 需自带点号，可为空串（表示去掉扩展名）</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <param name="extension">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static String ChangeExtension(const String& path, const String& extension)
        {
            SizeType index = LastSeparatorIndex(path);
            SizeType searchStart = (index == InvalidIndex) ? 0 : index + 1;
            SizeType dotIndex = InvalidIndex;
            for (SizeType i = path.Length(); i > searchStart; --i)
            {
                if (path[i - 1] == '.')
                {
                    dotIndex = i - 1;
                    break;
                }
            }
            if (dotIndex == InvalidIndex)
            {
                return extension.IsEmpty() ? path : path + extension;
            }
            return path.SubString(0, dotIndex) + extension;
        }

        /// <summary>路径根：Windows 返回 "C:\" 或 "\\"，POSIX 返回 "/"；相对路径返回空串</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static String GetPathRoot(const String& path)
        {
            if (path.IsEmpty())
            {
                return String();
            }
#if defined(_WIN32)
            if (path.Length() >= 2 && path[1] == VolumeSeparator())
            {
                StringBuilder builder;
                builder.Append(path[0]);
                builder.Append(path[1]);
                if (path.Length() > 2 && IsSeparator(path[2]))
                {
                    builder.Append(DirectorySeparator());
                }
                return builder.ToStringMove();
            }
            if (IsSeparator(path[0]))
            {
                // UNC 路径：\\server\share
                SizeType index = 1;
                int separators = 0;
                while (index < path.Length() && separators < 2)
                {
                    if (IsSeparator(path[index]))
                    {
                        ++separators;
                    }
                    ++index;
                }
                return path.SubString(0, index);
            }
            return String();
#else
            return IsSeparator(path[0]) ? String("/") : String();
#endif
        }

        /// <summary>判断 <c>IsPathRooted</c> 描述的条件是否成立。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsPathRooted(const String& path)
        {
            return !GetPathRoot(path).IsEmpty();
        }

        /// <summary>判断 <c>IsAbsolute</c> 描述的条件是否成立。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsAbsolute(const String& path)
        {
            return IsPathRooted(path);
        }

        // --------------------------------------------------------------------
        // 规整化（纯字符串运算，不访问文件系统）
        // --------------------------------------------------------------------
        /// <summary>消掉 "." 与 ".."，合并重复分隔符；保留根与结尾分隔符</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static String Normalize(const String& path)
        {
            if (path.IsEmpty())
            {
                return path;
            }

            String root = GetPathRoot(path);
            bool rooted = !root.IsEmpty();

            Collections::List<Collections::Span<const char>> segments;
            bool trailingSeparator = false;
            SizeType index = root.Length();

            const SizeType pathLength = path.Length();
            while (index < pathLength)
            {
                while (index < path.Length() && IsSeparator(path[index]))
                {
                    ++index;
                }
                if (index >= path.Length())
                {
                    trailingSeparator = true;
                    break;
                }

                SizeType start = index;
                while (index < path.Length() && !IsSeparator(path[index]))
                {
                    ++index;
                }
                SizeType length = index - start;

                if (length == 1 && path[start] == '.')
                {
                    continue;                       // "." 直接忽略
                }
                if (length == 2 && path[start] == '.' && path[start + 1] == '.')
                {
                    if (!segments.IsEmpty() && !IsParentSegment(segments.Back()))
                    {
                        segments.PopBack();         // "a/b/.." -> "a"
                        continue;
                    }
                    if (rooted)
                    {
                        continue;                   // 已经到根，多余的 ".." 丢弃
                    }
                }
                segments.PushBack(Collections::Span<const char>(path.CStr() + start, length));
            }

            if (segments.IsEmpty())
            {
                return root.IsEmpty() ? String(".") : root;
            }

            StringBuilder builder;
            builder.Append(root);
            for (SizeType i = 0; i < segments.Count(); ++i)
            {
                if (i > 0 || (!root.IsEmpty() && !IsSeparator(root[root.Length() - 1])))
                {
                    builder.Append(DirectorySeparator());
                }
                builder.Append(segments[i].Data(), segments[i].Count());
            }
            if (trailingSeparator)
            {
                builder.Append(DirectorySeparator());
            }
            return builder.ToStringMove();
        }

        /// <summary>转为绝对路径（基于当前工作目录），并规整化</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static String GetFullPath(const String& path);

        /// <summary>系统临时目录（带结尾分隔符）</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static String GetTempPath();

        /// <summary>生成一个不存在的临时文件路径（不创建文件）</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static String GetTempFileName();

        /// <summary>当前工作目录</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static String GetCurrentDirectory();

        /// <summary>切换工作目录</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        static bool SetCurrentDirectory(const String& path);

    private:
        /// <summary>提供 <c>LastSeparatorIndex</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SizeType LastSeparatorIndex(const String& path) noexcept
        {
            return LastSeparatorIndex(path.Data(), path.Length());
        }

        /// <summary>最后一个目录分隔符的下标（指针 + 长度，不构造 <see cref="String"/>）。</summary>
        /// <param name="data">路径起始位置。</param>
        /// <param name="length">路径长度。</param>
        /// <returns>下标；没有分隔符时返回 <c>InvalidIndex</c>。</returns>
        [[nodiscard]] static SizeType LastSeparatorIndex(const char* data, SizeType length) noexcept
        {
            for (SizeType i = length; i > 0; --i)
            {
                if (IsSeparator(data[i - 1]))
                {
                    // 结尾的分隔符不算（"C:\dir\" 的文件名应为空）
                    if (i == length)
                    {
                        continue;
                    }
                    return i - 1;
                }
            }
            return InvalidIndex;
        }

        /// <summary>判断 <c>IsParentSegment</c> 描述的条件是否成立。</summary>
        /// <param name="segment">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsParentSegment(const Collections::Span<const char>& segment) noexcept
        {
            return segment.Count() == 2 && segment[0] == '.' && segment[1] == '.';
        }

        /// <summary>获取 <c>GetExtensionOfFileName</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="fileName">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static String GetExtensionOfFileName(const String& fileName)
        {
            for (SizeType i = fileName.Length(); i > 0; --i)
            {
                if (fileName[i - 1] == '.')
                {
                    return fileName.SubString(i - 1, fileName.Length() - i + 1);
                }
            }
            return String();
        }
    };

    // ------------------------------------------------------------------------
    // 依赖文件系统的路径操作（定义放在类之后，避免类内互相引用）
    // ------------------------------------------------------------------------
    /// <summary>函数 <c>GetCurrentDirectory</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline String Path::GetCurrentDirectory()
    {
#if defined(_WIN32)
        DWORD required = ::GetCurrentDirectoryW(0, nullptr);
        if (required == 0)
        {
            return String();
        }
        std::wstring buffer(static_cast<SizeType>(required), L'\0');
        DWORD written = ::GetCurrentDirectoryW(required, buffer.data());
        if (written == 0 || written >= required)
        {
            return String();
        }
        buffer.resize(written);
        return Implementation::FromNativePath(buffer);
#else
        char buffer[4096];
        if (::getcwd(buffer, sizeof(buffer)) == nullptr)
        {
            return String();
        }
        return String(buffer);
#endif
    }

    /// <summary>函数 <c>SetCurrentDirectory</c>：按参数完成对应操作。</summary>
    /// <param name="path">输入参数 <c>path</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool Path::SetCurrentDirectory(const String& path)
    {
#if defined(_WIN32)
        return ::SetCurrentDirectoryW(Implementation::ToNativePath(path).c_str()) != 0;
#else
        return ::chdir(Implementation::ToNativePath(path).c_str()) == 0;
#endif
    }

    /// <summary>函数 <c>GetTempPath</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline String Path::GetTempPath()
    {
#if defined(_WIN32)
        DWORD required = ::GetTempPathW(0, nullptr);
        if (required == 0)
        {
            return String();
        }
        std::wstring buffer(static_cast<SizeType>(required), L'\0');
        DWORD written = ::GetTempPathW(required, buffer.data());
        if (written == 0)
        {
            return String();
        }
        buffer.resize(written);
        return Implementation::FromNativePath(buffer);
#else
        const char* temporary = std::getenv("TMPDIR");
        String base = (temporary != nullptr && *temporary != '\0') ? String(temporary) : String("/tmp");
        if (!base.EndsWith("/"))
        {
            base = base + String("/");
        }
        return base;
#endif
    }

    /// <summary>函数 <c>GetTempFileName</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline String Path::GetTempFileName()
    {
        UInt64 seed = static_cast<UInt64>(std::chrono::high_resolution_clock::now().time_since_epoch().count());
        UInt64 mixed = seed ^ (seed >> 17) ^ (seed << 13) ^ reinterpret_cast<UInt64>(&seed);

        char name[32];
        const char* digits = "0123456789abcdef";
        for (int i = 0; i < 16; ++i)
        {
            name[i] = digits[mixed & 0x0F];
            mixed >>= 4;
            if (mixed == 0 && i >= 7)
            {
                // 提前取完则把剩余位补齐为 0，仍然保持 16 字符定长
                for (int j = i + 1; j < 16; ++j)
                {
                    name[j] = '0';
                }
                break;
            }
        }
        name[16] = '\0';

        StringBuilder builder;
        builder.Append(GetTempPath());
        builder.Append("xcl-");
        builder.Append(name, 16);
        builder.Append(".tmp");
        return builder.ToStringMove();
    }

    /// <summary>函数 <c>GetFullPath</c>：按参数完成对应操作。</summary>
    /// <param name="path">输入参数 <c>path</c>。</param>
    /// <returns>操作结果。</returns>
    inline String Path::GetFullPath(const String& path)
    {
        if (path.IsEmpty())
        {
            return GetCurrentDirectory();
        }
        if (IsPathRooted(path))
        {
            return Normalize(path);
        }
        return Normalize(Combine(GetCurrentDirectory(), path));
    }

}  // namespace ASL::IO
