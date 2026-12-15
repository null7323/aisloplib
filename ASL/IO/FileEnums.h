#pragma once

// ============================================================================
//  ASL/IO/FileEnums.h
//  文件打开相关枚举与选项（对应 System.IO）
//
//  设计要点
//  --------------------------------------------------------------------------
//  * 数值与 .NET 10 完全一致，便于与托管代码交换配置；
//  * 放在 ASL::IO 主命名空间。IO::Packaging 下已有的同名枚举处于子命名空间，
//    二者互不冲突，也不重复定义；
//  * 纯枚举头，只依赖 Core/Types.h，不会引入循环依赖。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::IO
{
    /// <summary>对应 System.IO.FileAccess：对文件的读写访问权限。</summary>
    enum class FileAccess : UInt8
    {
        /// <summary>枚举值 <c>Read</c>。</summary>
        Read = 1,
        /// <summary>枚举值 <c>Write</c>。</summary>
        Write = 2,
        /// <summary>枚举值 <c>ReadWrite</c>。</summary>
        ReadWrite = 3
    };

    /// <summary>对应 System.IO.FileMode：操作系统应如何打开或创建文件。</summary>
    enum class FileMode : UInt8
    {
        /// <summary>枚举值 <c>CreateNew</c>。</summary>
        CreateNew = 1,
        /// <summary>枚举值 <c>Create</c>。</summary>
        Create = 2,
        /// <summary>枚举值 <c>Open</c>。</summary>
        Open = 3,
        /// <summary>枚举值 <c>OpenOrCreate</c>。</summary>
        OpenOrCreate = 4,
        /// <summary>枚举值 <c>Truncate</c>。</summary>
        Truncate = 5,
        /// <summary>枚举值 <c>Append</c>。</summary>
        Append = 6
    };

    /// <summary>对应 System.IO.FileShare：其它句柄可对同一文件执行的操作。</summary>
    enum class FileShare : UInt8
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,
        /// <summary>枚举值 <c>Read</c>。</summary>
        Read = 1,
        /// <summary>枚举值 <c>Write</c>。</summary>
        Write = 2,
        /// <summary>枚举值 <c>ReadWrite</c>。</summary>
        ReadWrite = 3,
        /// <summary>枚举值 <c>Delete</c>。</summary>
        Delete = 4,
        /// <summary>枚举值 <c>Inheritable</c>。</summary>
        Inheritable = 16
    };

    /// <summary>对应 System.IO.FileOptions：创建 FileStream 时的附加标志（可按位组合）。</summary>
    enum class FileOptions : UInt32
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,
        /// <summary>枚举值 <c>WriteThrough</c>。</summary>
        WriteThrough = 0x80000000u,
        /// <summary>枚举值 <c>Asynchronous</c>。</summary>
        Asynchronous = 0x40000000u,
        /// <summary>枚举值 <c>RandomAccess</c>。</summary>
        RandomAccess = 0x10000000u,
        /// <summary>枚举值 <c>DeleteOnClose</c>。</summary>
        DeleteOnClose = 0x04000000u,
        /// <summary>枚举值 <c>SequentialScan</c>。</summary>
        SequentialScan = 0x08000000u,
        /// <summary>枚举值 <c>Encrypted</c>。</summary>
        Encrypted = 0x00004000u
    };

    /// <summary>对应 System.IO.SearchOption：目录枚举是否递归进入子目录。</summary>
    enum class SearchOption : UInt8
    {
        /// <summary>枚举值 <c>TopDirectoryOnly</c>。</summary>
        TopDirectoryOnly = 0,
        /// <summary>枚举值 <c>AllDirectories</c>。</summary>
        AllDirectories = 1
    };

    /// <summary>按位或组合两个 FileOptions。</summary>
    /// <param name="left">左操作数。</param>
    /// <param name="right">右操作数。</param>
    /// <returns>组合后的选项。</returns>
    [[nodiscard]] constexpr FileOptions operator|(FileOptions left, FileOptions right) noexcept
    {
        return static_cast<FileOptions>(static_cast<UInt32>(left) | static_cast<UInt32>(right));
    }

    /// <summary>判断 FileOptions 中是否包含指定标志。</summary>
    /// <param name="value">待检测选项。</param>
    /// <param name="flag">目标标志。</param>
    /// <returns>包含时返回 true。</returns>
    [[nodiscard]] constexpr bool HasFlag(FileOptions value, FileOptions flag) noexcept
    {
        return (static_cast<UInt32>(value) & static_cast<UInt32>(flag)) != 0;
    }

    /// <summary>对应 System.IO.FileStreamOptions：打开 FileStream 时的选项集合。</summary>
    struct FileStreamOptions
    {
        /// <summary>保存 <c>Mode</c> 的状态；类型与取值范围见声明。</summary>
        FileMode Mode = FileMode::Open;
        /// <summary>保存 <c>Access</c> 的状态；类型与取值范围见声明。</summary>
        FileAccess Access = FileAccess::Read;
        /// <summary>保存 <c>Share</c> 的状态；类型与取值范围见声明。</summary>
        FileShare Share = FileShare::Read;
        /// <summary>保存 <c>Options</c> 的状态；类型与取值范围见声明。</summary>
        FileOptions Options = FileOptions::None;
        /// <summary>保存 <c>BufferSize</c> 的状态；类型与取值范围见声明。</summary>
        Int32 BufferSize = 4096;
        /// <summary>保存 <c>PreallocationSize</c> 的状态；类型与取值范围见声明。</summary>
        Int64 PreallocationSize = 0;
    };
}  // namespace ASL::IO
