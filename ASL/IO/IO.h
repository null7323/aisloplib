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
