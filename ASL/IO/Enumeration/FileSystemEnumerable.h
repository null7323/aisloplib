#pragma once

// ============================================================================
//  ASL/IO/Enumeration/FileSystemEnumerable.h
//  文件系统枚举（对应 System.IO.Enumeration 命名空间）
//
//  与 Directory::GetFiles 的区别
//  --------------------------------------------------------------------------
//    * Directory::GetFiles       —— 只返回路径字符串，一次性把整个目录读进 List；
//    * FileSystemEnumerable<T>   —— 逐桶枚举（每次只读一个目录），带属性过滤、
//                                   递归深度、结果投影（transform），可以边枚举
//                                   边处理，不需要把整棵树放进内存。
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 结果通过 GetEnumerator() 拉取，MoveNext/Current 与 .NET 的用法一致；
//  2. 每个目录枚举一次、过滤一次，属性通过 stat / GetFileAttributes 补全；
//  3. 模式匹配自己实现（Simple / Win32 两种语义），避免 FindFirstFile 与
//     POSIX fnmatch 在 "?" 与 "." 上的行为差异。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Delegate.h"
#include "../../Core/Types.h"
#include "../../Runtime/Exceptions.h"
#include "../../String.h"
#include "../../Time/DateTime.h"
#include "../Directory.h"
#include "../FileSystem.h"
#include "../Path.h"

#include <functional>
#include <memory>

namespace ASL::IO::Enumeration
{
    // ========================================================================
    //  FileAttributes
    // ========================================================================
    /// <summary>类型 <c>FileAttributes</c>：职责与用法见下列公开成员。</summary>
    enum class FileAttributes : Int32
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,
        /// <summary>枚举值 <c>ReadOnly</c>。</summary>
        ReadOnly = 1,
        /// <summary>枚举值 <c>Hidden</c>。</summary>
        Hidden = 2,
        /// <summary>枚举值 <c>System</c>。</summary>
        System = 4,
        /// <summary>枚举值 <c>Directory</c>。</summary>
        Directory = 16,
        /// <summary>枚举值 <c>Archive</c>。</summary>
        Archive = 32,
        /// <summary>枚举值 <c>Device</c>。</summary>
        Device = 64,
        /// <summary>枚举值 <c>Normal</c>。</summary>
        Normal = 128,
        /// <summary>枚举值 <c>Temporary</c>。</summary>
        Temporary = 256,
        /// <summary>枚举值 <c>SparseFile</c>。</summary>
        SparseFile = 512,
        /// <summary>枚举值 <c>ReparsePoint</c>。</summary>
        ReparsePoint = 1024,
        /// <summary>枚举值 <c>Compressed</c>。</summary>
        Compressed = 2048,
        /// <summary>枚举值 <c>Offline</c>。</summary>
        Offline = 4096,
        /// <summary>枚举值 <c>NotContentIndexed</c>。</summary>
        NotContentIndexed = 8192,
        /// <summary>枚举值 <c>Encrypted</c>。</summary>
        Encrypted = 16384
    };

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline FileAttributes operator|(FileAttributes left, FileAttributes right) noexcept
    {
        return static_cast<FileAttributes>(static_cast<Int32>(left) | static_cast<Int32>(right));
    }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline FileAttributes operator&(FileAttributes left, FileAttributes right) noexcept
    {
        return static_cast<FileAttributes>(static_cast<Int32>(left) & static_cast<Int32>(right));
    }

    // ---- FileAttributesExtensions 的枚举/类型辅助 ----
    /// <summary>类型 <c>FileAttributesExtensions</c>：职责与用法见下列公开成员。</summary>
    class FileAttributesExtensions
    {
    public:
    /// <summary>判断当前对象是否具有 <c>HasFlag</c> 描述的特征或成员。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <param name="flag">其类型与用途由方法签名决定。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    [[nodiscard]] static inline bool HasFlag(FileAttributes value, FileAttributes flag) noexcept
    {
        return (static_cast<Int32>(value) & static_cast<Int32>(flag)) != 0;
    }
    };

    // ========================================================================
    //  匹配选项
    // ========================================================================
    /// <summary>类型 <c>MatchType</c>：职责与用法见下列公开成员。</summary>
    enum class MatchType : UInt8
    {
        /// <summary>枚举值 <c>Simple</c>。</summary>
        Simple = 0,
        /// <summary>枚举值 <c>Win32</c>。</summary>
        Win32 = 1
    };

    /// <summary>类型 <c>MatchCasing</c>：职责与用法见下列公开成员。</summary>
    enum class MatchCasing : UInt8
    {
        /// <summary>枚举值 <c>PlatformDefault</c>。</summary>
        PlatformDefault = 0,
        /// <summary>枚举值 <c>CaseSensitive</c>。</summary>
        CaseSensitive = 1,
        /// <summary>枚举值 <c>CaseInsensitive</c>。</summary>
        CaseInsensitive = 2
    };

    /// <summary>类型 <c>EnumerationOptions</c>：职责与用法见下列公开成员。</summary>
    class EnumerationOptions
    {
    public:
        /// <summary>保存 <c>RecurseSubdirectories</c> 的状态；类型与取值范围见声明。</summary>
        bool RecurseSubdirectories;
        /// <summary>保存 <c>IgnoreInaccessible</c> 的状态；类型与取值范围见声明。</summary>
        bool IgnoreInaccessible;
        /// <summary>保存 <c>AttributesToSkip</c> 的状态；类型与取值范围见声明。</summary>
        FileAttributes AttributesToSkip;
        /// <summary>保存 <c>MatchType</c> 的状态；类型与取值范围见声明。</summary>
        MatchType MatchType;
        /// <summary>保存 <c>MatchCasing</c> 的状态；类型与取值范围见声明。</summary>
        MatchCasing MatchCasing;
        /// <summary>保存 <c>MaxRecursionDepth</c> 的状态；类型与取值范围见声明。</summary>
        Int32 MaxRecursionDepth;
        /// <summary>保存 <c>ReturnSpecialDirectories</c> 的状态；类型与取值范围见声明。</summary>
        bool ReturnSpecialDirectories;

        /// <summary>提供 <c>EnumerationOptions</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        EnumerationOptions() noexcept
            : RecurseSubdirectories(false)
            , IgnoreInaccessible(true)
            , AttributesToSkip(FileAttributes::Hidden | FileAttributes::System)
            , MatchType(MatchType::Simple)
            , MatchCasing(MatchCasing::PlatformDefault)
            , MaxRecursionDepth(32)
            , ReturnSpecialDirectories(false)
        {}

        /// <summary>与 Directory.GetFiles 行为一致：不递归、不跳过隐藏项、Win32 匹配</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static EnumerationOptions Compatible() noexcept
        {
            EnumerationOptions options;
            options.AttributesToSkip = FileAttributes::None;
            options.MatchType = MatchType::Win32;
            return options;
        }
    };

    // ========================================================================
    //  FileSystemName —— 通配符匹配
    // ========================================================================
    /// <summary>类型 <c>FileSystemName</c>：职责与用法见下列公开成员。</summary>
    class FileSystemName
    {
    private:
        /// <summary>判断 <c>IsUpper</c> 描述的条件是否成立。</summary>
        /// <param name="character">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        static bool IsUpper(char character) noexcept
        {
            return character >= 'A' && character <= 'Z';
        }

        /// <summary>迭代式通配符匹配（'*' 任意长度，'?' 单字符），带一次回溯</summary>
        /// <param name="pattern">其类型与用途由方法签名决定。</param>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="ignoreCase">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        static bool MatchCore(const char* pattern, const char* text, bool ignoreCase) noexcept
        {
            auto normalize = [ignoreCase](char character) -> char
            {
                if (ignoreCase && IsUpper(character))
                {
                    return static_cast<char>(character - 'A' + 'a');
                }
                return character;
            };

            const char* patternCursor = pattern;
            const char* textCursor = text;
            const char* starPosition = nullptr;
            const char* starTextPosition = nullptr;

            while (*textCursor != '\0')
            {
                if (*patternCursor == '*')
                {
                    starPosition = patternCursor++;
                    starTextPosition = textCursor;
                    continue;
                }
                if (*patternCursor == '?' ||
                    (*patternCursor != '\0' && normalize(*patternCursor) == normalize(*textCursor)))
                {
                    ++patternCursor;
                    ++textCursor;
                    continue;
                }
                if (starPosition != nullptr)
                {
                    patternCursor = starPosition + 1;
                    textCursor = ++starTextPosition;
                    continue;
                }
                return false;
            }
            while (*patternCursor == '*')
            {
                ++patternCursor;
            }
            return *patternCursor == '\0';
        }

    public:
        /// <summary>DOS 风格表达式 → 简单表达式：末尾的 "*.*" 等价于 "*"，"." 等价于 "?"</summary>
        /// <param name="expression">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static String TranslateWin32Expression(const String& expression)
        {
            if (expression.IsEmpty())
            {
                return String("*");
            }
            if (expression == String("*.*") || expression == String("*."))
            {
                return String("*");
            }
            StringBuilder builder;
            const SizeType expressionLength = expression.Length();
            for (SizeType i = 0; i < expressionLength; ++i)
            {
                builder.Append(expression[i]);
            }
            return builder.ToStringMove();
        }

        /// <summary>函数 <c>MatchesSimpleExpression</c>：按参数完成对应操作。</summary>
        /// <param name="name">输入参数 <c>name</c>。</param>
        /// <param name="pattern">输入参数 <c>pattern</c>。</param>
        /// <param name="ignoreCase">输入参数 <c>ignoreCase</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool MatchesSimpleExpression(const String& name, const String& pattern,
                                                          bool ignoreCase = false) noexcept
        {
            return MatchCore(pattern.CStr(), name.CStr(), ignoreCase);
        }

        /// <summary>函数 <c>MatchesWin32Expression</c>：按参数完成对应操作。</summary>
        /// <param name="name">输入参数 <c>name</c>。</param>
        /// <param name="pattern">输入参数 <c>pattern</c>。</param>
        /// <param name="ignoreCase">输入参数 <c>ignoreCase</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool MatchesWin32Expression(const String& name, const String& pattern,
                                                         bool ignoreCase = false) noexcept
        {
            // Win32 语义：通配符后面的 ".*" 视为 ".*"（DOS 的 8.3 习惯），
            // 这里用 TranslateWin32Expression 归一化后再匹配，行为可预测。
            String translated = TranslateWin32Expression(pattern);
            return MatchCore(translated.CStr(), name.CStr(), ignoreCase);
        }
    };

    // ========================================================================
    //  FileSystemEntry
    // ========================================================================
    /// <summary>类型 <c>FileSystemEntry</c>：职责与用法见下列公开成员。</summary>
    struct FileSystemEntry
    {
        String DirectoryPath;      ///< 所在目录（不含结尾分隔符）
        String FileName;           ///< 文件名（不含目录）
        String RootDirectory;      ///< 枚举起始目录
        /// <summary>保存 <c>Length</c> 的状态；类型与取值范围见声明。</summary>
        Int64 Length;
        /// <summary>保存 <c>IsDirectory</c> 的状态；类型与取值范围见声明。</summary>
        bool IsDirectory;
        /// <summary>保存 <c>Attributes</c> 的状态；类型与取值范围见声明。</summary>
        FileAttributes Attributes;
        /// <summary>保存 <c>CreationTimeUtc</c> 的状态；类型与取值范围见声明。</summary>
        Time::DateTime CreationTimeUtc;
        /// <summary>保存 <c>LastAccessTimeUtc</c> 的状态；类型与取值范围见声明。</summary>
        Time::DateTime LastAccessTimeUtc;
        /// <summary>保存 <c>LastWriteTimeUtc</c> 的状态；类型与取值范围见声明。</summary>
        Time::DateTime LastWriteTimeUtc;

        /// <summary>提供 <c>FileSystemEntry</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        FileSystemEntry() noexcept
            : Length(0)
            , IsDirectory(false)
            , Attributes(FileAttributes::None)
        {}

        /// <summary>判断 <c>IsHidden</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsHidden() const noexcept
        {
            return FileAttributesExtensions::HasFlag(Attributes, FileAttributes::Hidden);
        }

        /// <summary>判断 <c>IsReadOnly</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsReadOnly() const noexcept
        {
            return FileAttributesExtensions::HasFlag(Attributes, FileAttributes::ReadOnly);
        }

        /// <summary>提供 <c>FullPath</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String FullPath() const
        {
            return Path::Combine(DirectoryPath, FileName);
        }

        /// <summary>相对枚举根的路径</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String ToSpecifiedFullPath() const
        {
            if (RootDirectory.IsEmpty())
            {
                return FullPath();
            }
            String full = FullPath();
            if (full.Length() > RootDirectory.Length() &&
                full.SubString(0, RootDirectory.Length()) == RootDirectory)
            {
                SizeType start = RootDirectory.Length();
                while (start < full.Length() && (full[start] == '\\' || full[start] == '/'))
                {
                    ++start;
                }
                return full.SubString(start);
            }
            return full;
        }

        /// <summary>扩展名（含点），没有则为空</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String Extension() const
        {
            SizeType dot = InvalidIndex;
            const SizeType FileNameLength = FileName.Length();
            for (SizeType i = 0; i < FileNameLength; ++i)
            {
                if (FileName[i] == '.')
                {
                    dot = i;
                }
            }
            return dot == InvalidIndex ? String() : FileName.SubString(dot);
        }
    };

    namespace Implementation
    {
        /// <summary>补全属性与时间戳（Windows 用 GetFileAttributesEx，POSIX 用 stat）</summary>
        inline void FillEntry(FileSystemEntry& entry, const String& fullPath,
                              const String& fileName, bool isDirectory)
        {
            entry.FileName = fileName;
            entry.IsDirectory = isDirectory;
            IO::Implementation::FileSystemEntry info = IO::Implementation::QueryEntry(fullPath);
            entry.Length = info.size;
            entry.CreationTimeUtc = info.creationTimeUtc;
            entry.LastWriteTimeUtc = info.lastWriteTimeUtc;
            entry.LastAccessTimeUtc = info.lastWriteTimeUtc;
#if defined(_WIN32)
            DWORD attributes = ::GetFileAttributesW(IO::Implementation::ToNativePath(fullPath).c_str());
            if (attributes != INVALID_FILE_ATTRIBUTES)
            {
                entry.Attributes = static_cast<FileAttributes>(static_cast<Int32>(attributes));
            }
#else
            // POSIX 没有隐藏位：以 '.' 开头即为隐藏
            if (!fileName.IsEmpty() && fileName[0] == '.')
            {
                entry.Attributes = FileAttributes::Hidden;
            }
#endif
        }
    }  // namespace Implementation

    // ========================================================================
    //  FileSystemEnumerable<TResult>
    // ========================================================================
    template <typename TResult>
    /// <summary>类型 <c>FileSystemEnumerable</c>：职责与用法见下列公开成员。</summary>
    class FileSystemEnumerable
    {
    public:
        /// <summary>别名 <c>Transform</c>：等价于声明中的目标类型。</summary>
        using Transform = Delegate<TResult(const FileSystemEntry&)>;

    private:
        /// <summary>类型 <c>PendingDirectory</c>：职责与用法见下列公开成员。</summary>
        struct PendingDirectory
        {
            /// <summary>保存 <c>Path</c> 的状态；类型与取值范围见声明。</summary>
            String Path;
            /// <summary>保存 <c>Depth</c> 的状态；类型与取值范围见声明。</summary>
            Int32 Depth;
        };

        /// <summary>类型 <c>State</c>：职责与用法见下列公开成员。</summary>
        struct State
        {
            /// <summary>保存 <c>rootDirectory</c> 的状态；类型与取值范围见声明。</summary>
            String rootDirectory;
            /// <summary>保存 <c>pattern</c> 的状态；类型与取值范围见声明。</summary>
            String pattern;
            /// <summary>保存 <c>options</c> 的状态；类型与取值范围见声明。</summary>
            EnumerationOptions options;
            /// <summary>保存 <c>transform</c> 的状态；类型与取值范围见声明。</summary>
            Transform transform;

            Collections::List<PendingDirectory> pendingDirectories;   // 待枚举目录（BFS）
            Collections::List<TResult> batch;               // 当前目录的结果
            /// <summary>保存 <c>batchIndex</c> 的状态；类型与取值范围见声明。</summary>
            SizeType batchIndex;
            /// <summary>保存 <c>finished</c> 的状态；类型与取值范围见声明。</summary>
            bool finished;
            /// <summary>保存 <c>started</c> 的状态；类型与取值范围见声明。</summary>
            bool started;

            /// <summary>函数 <c>State</c>：按参数完成对应操作。</summary>
            /// <param name="root">输入参数 <c>root</c>。</param>
            /// <param name="searchPattern">输入参数 <c>searchPattern</c>。</param>
            /// <param name="enumerationOptions">输入参数 <c>enumerationOptions</c>。</param>
            /// <param name="projection">输入参数 <c>projection</c>。</param>
            /// <returns>操作结果。</returns>
            State(String root, String searchPattern, EnumerationOptions enumerationOptions,
                  Transform projection)
                : rootDirectory(std::move(root))
                , pattern(std::move(searchPattern))
                , options(enumerationOptions)
                , transform(std::move(projection))
                , batchIndex(0)
                , finished(false)
                , started(false)
            {}
        };

        /// <summary>保存 <c>rootDirectory</c> 的状态；类型与取值范围见声明。</summary>
        String rootDirectory;
        /// <summary>保存 <c>pattern</c> 的状态；类型与取值范围见声明。</summary>
        String pattern;
        /// <summary>保存 <c>options</c> 的状态；类型与取值范围见声明。</summary>
        EnumerationOptions options;
        /// <summary>保存 <c>transform</c> 的状态；类型与取值范围见声明。</summary>
        Transform transform;

        /// <summary>提供 <c>ShouldSkip</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="entry">其类型与用途由方法签名决定。</param>
        /// <param name="options">可选项；默认值表示采用实现推荐的默认行为。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool ShouldSkip(const FileSystemEntry& entry, const EnumerationOptions& options)
        {
            if (FileAttributesExtensions::HasFlag(entry.Attributes, options.AttributesToSkip))
            {
                return true;
            }
            return false;
        }

        /// <summary>判断 <c>IsCaseInsensitive</c> 描述的条件是否成立。</summary>
        /// <param name="options">可选项；默认值表示采用实现推荐的默认行为。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        static bool IsCaseInsensitive(const EnumerationOptions& options)
        {
            switch (options.MatchCasing)
            {
            case MatchCasing::CaseSensitive:
                return false;
            case MatchCasing::CaseInsensitive:
                return true;
            case MatchCasing::PlatformDefault:
            default:
#if defined(_WIN32)
                return true;
#else
                return false;
#endif
            }
        }

        /// <summary>提供 <c>Matches</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="current">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool Matches(const String& name, const State& current)
        {
            if (current.pattern.IsEmpty() || current.pattern == String("*"))
            {
                return true;
            }
            bool ignoreCase = IsCaseInsensitive(current.options);
            if (current.options.MatchType == MatchType::Win32)
            {
                return FileSystemName::MatchesWin32Expression(name, current.pattern, ignoreCase);
            }
            return FileSystemName::MatchesSimpleExpression(name, current.pattern, ignoreCase);
        }

        /// <summary>枚举一个目录，把匹配项投影后放进 batch</summary>
        /// <param name="current">其类型与用途由方法签名决定。</param>
        /// <param name="directory">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void EnumerateDirectory(State& current, const String& directory)
        {
            Collections::List<String> files;
            Collections::List<String> directories;
            if (!Directory::GetFiles(directory, String("*"), files) ||
                !Directory::GetDirectories(directory, String("*"), directories))
            {
                if (!current.options.IgnoreInaccessible)
                {
                    Runtime::ThrowHelpers::ThrowIo("Failed to enumerate directory");
                }
                return;
            }

            for (SizeType i = 0; i < directories.Count(); ++i)
            {
                const String& fullPath = directories[i];
                String name = Path::GetFileName(fullPath);
                FileSystemEntry entry;
                entry.DirectoryPath = directory;
                entry.RootDirectory = current.rootDirectory;
                Implementation::FillEntry(entry, fullPath, name, true);
                if (ShouldSkip(entry, current.options))
                {
                    continue;
                }
                if (Matches(name, current))
                {
                    current.batch.PushBack(current.transform(entry));
                }
            }

            for (SizeType i = 0; i < files.Count(); ++i)
            {
                const String& fullPath = files[i];
                String name = Path::GetFileName(fullPath);
                FileSystemEntry entry;
                entry.DirectoryPath = directory;
                entry.RootDirectory = current.rootDirectory;
                Implementation::FillEntry(entry, fullPath, name, false);
                if (ShouldSkip(entry, current.options))
                {
                    continue;
                }
                if (Matches(name, current))
                {
                    current.batch.PushBack(current.transform(entry));
                }
            }
        }

        /// <summary>提供 <c>QueueSubdirectories</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="current">其类型与用途由方法签名决定。</param>
        /// <param name="directory">其类型与用途由方法签名决定。</param>
        /// <param name="depth">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void QueueSubdirectories(State& current, const String& directory, Int32 depth)
        {
            if (!current.options.RecurseSubdirectories || depth >= current.options.MaxRecursionDepth)
            {
                return;
            }
            Collections::List<String> directories;
            if (!Directory::GetDirectories(directory, String("*"), directories))
            {
                return;
            }
            for (SizeType i = 0; i < directories.Count(); ++i)
            {
                current.pendingDirectories.PushBack(PendingDirectory{ directories[i], depth + 1 });
            }
        }

    public:
        // --------------------------------------------------------------------
        //  Enumerator
        // --------------------------------------------------------------------
        /// <summary>类型 <c>Enumerator</c>：职责与用法见下列公开成员。</summary>
        class Enumerator
        {
        private:
            State state;          // 每个枚举器独占自己的遍历状态（可移动，不可复制）
            /// <summary>保存 <c>current</c> 的状态；类型与取值范围见声明。</summary>
            TResult current;
            /// <summary>保存 <c>hasCurrent</c> 的状态；类型与取值范围见声明。</summary>
            bool hasCurrent;

        public:
            /// <summary>函数 <c>Enumerator</c>：按参数完成对应操作。</summary>
            /// <param name="directory">输入参数 <c>directory</c>。</param>
            /// <param name="searchPattern">输入参数 <c>searchPattern</c>。</param>
            /// <param name="enumerationOptions">输入参数 <c>enumerationOptions</c>。</param>
            /// <param name="projection">输入参数 <c>projection</c>。</param>
            /// <param name="moveToFirst">输入参数 <c>moveToFirst</c>。</param>
            /// <returns>操作结果。</returns>
            Enumerator(const String& directory, const String& searchPattern,
                       const EnumerationOptions& enumerationOptions, const Transform& projection,
                       bool moveToFirst = false)
                : state(directory, searchPattern, enumerationOptions, projection)
                , current()
                , hasCurrent(false)
            {
                if (moveToFirst)
                {
                    (void)MoveNext();
                }
            }

            /// <summary>函数 <c>Enumerator</c>：按参数完成对应操作。</summary>
            /// <param name="arg1">输入参数 <c>const Enumerator&amp;</c>。</param>
            /// <returns>操作结果。</returns>
            Enumerator(const Enumerator&) = delete;
            /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
            Enumerator& operator=(const Enumerator&) = delete;
            /// <summary>函数 <c>Enumerator</c>：按参数完成对应操作。</summary>
            /// <param name="arg1">输入参数 <c>Enumerator&amp;&amp;</c>。</param>
            /// <returns>操作结果。</returns>
            Enumerator(Enumerator&&) noexcept = default;
            /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
            Enumerator& operator=(Enumerator&&) noexcept = default;

            /// <summary>提供 <c>MoveNext</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] bool MoveNext()
            {
                if (state.finished)
                {
                    hasCurrent = false;
                    return false;
                }

                if (!state.started)
                {
                    state.started = true;
                    state.pendingDirectories.PushBack(PendingDirectory{ state.rootDirectory, 0 });
                }

                while (true)
                {
                    if (state.batchIndex < state.batch.Count())
                    {
                        current = state.batch[state.batchIndex++];
                        hasCurrent = true;
                        return true;
                    }
                    if (state.pendingDirectories.IsEmpty())
                    {
                        state.finished = true;
                        hasCurrent = false;
                        return false;
                    }
                    PendingDirectory pending = state.pendingDirectories[0];
                    state.pendingDirectories.Erase(state.pendingDirectories.Begin());
                    state.batch.Clear();
                    state.batchIndex = 0;
                    EnumerateDirectory(state, pending.Path);
                    QueueSubdirectories(state, pending.Path, pending.Depth);
                }
            }

            /// <summary>提供 <c>Current</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] const TResult& Current() const
            {
                return current;
            }

            /// <summary>判断当前对象是否具有 <c>HasCurrent</c> 描述的特征或成员。</summary>
            /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
            [[nodiscard]] bool HasCurrent() const noexcept
            {
                return hasCurrent;
            }
        };

        // --------------------------------------------------------------------
        // 构造
        // --------------------------------------------------------------------
        /// <summary>构造 <c>FileSystemEnumerable</c>：按参数初始化实例。</summary>
        /// <param name="directory">输入参数 <c>directory</c>。</param>
        /// <param name="transform">输入参数 <c>transform</c>。</param>
        /// <param name="enumerationOptions">输入参数 <c>enumerationOptions</c>。</param>
        FileSystemEnumerable(String directory, Transform transform,
                             EnumerationOptions enumerationOptions = EnumerationOptions())
            : rootDirectory(std::move(directory))
            , pattern(String("*"))
            , options(enumerationOptions)
            , transform(std::move(transform))
        {}

        /// <summary>构造 <c>FileSystemEnumerable</c>：按参数初始化实例。</summary>
        /// <param name="directory">输入参数 <c>directory</c>。</param>
        /// <param name="searchPattern">输入参数 <c>searchPattern</c>。</param>
        /// <param name="transform">输入参数 <c>transform</c>。</param>
        /// <param name="enumerationOptions">输入参数 <c>enumerationOptions</c>。</param>
        FileSystemEnumerable(String directory, String searchPattern, Transform transform,
                             EnumerationOptions enumerationOptions = EnumerationOptions())
            : rootDirectory(std::move(directory))
            , pattern(std::move(searchPattern))
            , options(enumerationOptions)
            , transform(std::move(transform))
        {}

        /// <summary>获取 <c>GetEnumerator</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Enumerator GetEnumerator() const
        {
            return Enumerator(rootDirectory, pattern, options, transform);
        }

        /// <summary>一次性取全部结果（内部逐目录枚举，最后一次返回）</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Collections::List<TResult> ToList() const
        {
            Collections::List<TResult> results;
            Enumerator enumerator(rootDirectory, pattern, options, transform);
            while (enumerator.MoveNext())
            {
                results.PushBack(enumerator.Current());
            }
            return results;
        }
    };
}  // namespace ASL::IO::Enumeration
