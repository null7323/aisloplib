#pragma once

// ============================================================================
//  ASL/IO/FileSystem.h
//  文件系统底层原语（供 File / Directory 共用）
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 这里集中处理三件平台差异：
//       * UTF-8 路径 ↔ 平台原生路径（Windows 用宽字符 API）
//       * 文件时间戳（FILETIME 从 1601 年起 / POSIX 用 time_t）
//       * 通配符匹配（Windows 上不区分大小写，POSIX 区分）
//  2. 所有函数都不抛异常：失败用 false / 0 / 空值表达，
//     具体原因可用 GetLastSystemError() 查询。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Time/DateTime.h"
#include "Path.h"

#include <cstdio>

#if defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
    #include "../Internal/WindowsAnsiMapping.h"
#else
    #include <cerrno>
    #include <dirent.h>
    #include <sys/stat.h>
    #include <unistd.h>
#endif

namespace ASL::IO::Implementation
{
    /// <summary>最近一次系统错误码</summary>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline Int32 GetLastSystemError() noexcept
    {
#if defined(_WIN32)
        return static_cast<Int32>(::GetLastError());
#else
        return errno;
#endif
    }

    /// <summary>文件 / 目录的基本信息</summary>
    struct FileSystemEntry
    {
        /// <summary>保存 <c>exists</c> 的状态；类型与取值范围见声明。</summary>
        bool exists = false;
        /// <summary>保存 <c>isDirectory</c> 的状态；类型与取值范围见声明。</summary>
        bool isDirectory = false;
        /// <summary>保存 <c>size</c> 的状态；类型与取值范围见声明。</summary>
        Int64 size = 0;
        /// <summary>保存 <c>creationTimeUtc</c> 的状态；类型与取值范围见声明。</summary>
        Time::DateTime creationTimeUtc;
        /// <summary>保存 <c>lastWriteTimeUtc</c> 的状态；类型与取值范围见声明。</summary>
        Time::DateTime lastWriteTimeUtc;
    };

#if defined(_WIN32)
    /// <summary>FILETIME（1601-01-01 起，100ns）→ DateTime</summary>
    /// <param name="fileTime">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline Time::DateTime FromFileTime(const FILETIME& fileTime) noexcept
    {
        UInt64 value = (static_cast<UInt64>(fileTime.dwHighDateTime) << 32) | fileTime.dwLowDateTime;
        constexpr UInt64 epochDifference = 116444736000000000ull;   // 1601 → 1970 的 100ns 数
        Int64 ticks = static_cast<Int64>(value) - static_cast<Int64>(epochDifference);
        return Time::DateTime::FromTicks(ticks, Time::DateTimeKind::Utc);
    }
#else
    /// <summary>time_t（秒）→ DateTime</summary>
    /// <param name="seconds">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline Time::DateTime FromUnixSeconds(Int64 seconds) noexcept
    {
        return Time::DateTime::FromUnixTimeSeconds(seconds);
    }
#endif

    /// <summary>查询路径信息；不存在时 exists == false</summary>
    /// <param name="path">文件或路径字符串。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline FileSystemEntry QueryEntry(const String& path) noexcept
    {
        FileSystemEntry entry;
        if (path.IsEmpty())
        {
            return entry;
        }

#if defined(_WIN32)
        WIN32_FILE_ATTRIBUTE_DATA data;
        if (::GetFileAttributesExW(ToNativePath(path).c_str(), GetFileExInfoStandard, &data) == 0)
        {
            return entry;
        }
        entry.exists = true;
        entry.isDirectory = (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        entry.size = (static_cast<Int64>(data.nFileSizeHigh) << 32) | static_cast<Int64>(data.nFileSizeLow);
        entry.creationTimeUtc = FromFileTime(data.ftCreationTime);
        entry.lastWriteTimeUtc = FromFileTime(data.ftLastWriteTime);
#else
        struct stat status;
        if (::stat(ToNativePath(path).c_str(), &status) != 0)
        {
            return entry;
        }
        entry.exists = true;
        entry.isDirectory = S_ISDIR(status.st_mode);
        entry.size = static_cast<Int64>(status.st_size);
        entry.creationTimeUtc = FromUnixSeconds(static_cast<Int64>(status.st_ctime));
        entry.lastWriteTimeUtc = FromUnixSeconds(static_cast<Int64>(status.st_mtime));
#endif
        return entry;
    }

    /// <summary>通配符匹配：支持 '*' 与 '?'，Windows 上忽略大小写</summary>
    /// <param name="pattern">其类型与用途由方法签名决定。</param>
    /// <param name="text">输入文本（UTF-8 编码）。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline bool MatchPattern(const char* pattern, const char* text) noexcept
    {
#if defined(_WIN32)
        auto toLower = [](char c) -> char
        {
            return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
        };
#else
        auto toLower = [](char c) -> char { return c; };
#endif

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
            if (*patternCursor == '?' || toLower(*patternCursor) == toLower(*textCursor))
            {
                ++patternCursor;
                ++textCursor;
                continue;
            }
            if (starPosition != nullptr)
            {
                // 回溯：让上一个 '*' 多吃一个字符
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
}  // namespace ASL::IO::Implementation
