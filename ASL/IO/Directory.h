#pragma once

// ============================================================================
//  ASL/IO/Directory.h
//  目录的创建、删除与枚举
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. CreateDirectory 是"递归创建"语义：中间缺失的层级会自动补上，
//     已存在时返回 true（幂等），与 .NET 的 Directory.CreateDirectory 一致。
//  2. 枚举接口支持通配符（'*' / '?'），Windows 上不区分大小写，
//     POSIX 上区分——差异由 Implementation::MatchPattern 统一处理。
//  3. 枚举结果是"完整路径"，可直接用于 File::ReadAllBytes 等接口。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"
#include "File.h"
#include "FileSystem.h"
#include "Path.h"

namespace ASL::IO
{
    /// <summary>类型 <c>Directory</c>：职责与用法见下列公开成员。</summary>
    class Directory final
    {
    private:
        /// <summary>枚举一种类型的条目（内部实现，Windows / POSIX 各一套）</summary>
        static bool Enumerate(const String& path, const String& pattern, bool wantDirectories,
                              Collections::List<String>& output)
        {
            output.Clear();
            output.Reserve(path.Length());
            if (path.IsEmpty())
            {
                return false;
            }

#if defined(_WIN32)
            std::wstring searchPath = Implementation::ToNativePath(path);
            if (!searchPath.empty() && searchPath.back() != L'\\' && searchPath.back() != L'/')
            {
                searchPath.push_back(L'\\');
            }
            // 一律用 "*" 枚举，再由 MatchPattern 统一过滤。
            // FindFirstFile 的 "?" 语义与 POSIX 不一致（遇到扩展名分隔点会错配），
            // 交给自己的匹配器才能保证两个平台行为相同。
            searchPath += L"*";
            std::string patternText(pattern.CStr(), pattern.Length());

            WIN32_FIND_DATAW data;
            HANDLE handle = ::FindFirstFileW(searchPath.c_str(), &data);
            if (handle == INVALID_HANDLE_VALUE)
            {
                return false;
            }

            do
            {
                if (std::wcscmp(data.cFileName, L".") == 0 || std::wcscmp(data.cFileName, L"..") == 0)
                {
                    continue;
                }
                bool isDirectory = (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
                if (isDirectory != wantDirectories)
                {
                    continue;
                }
                String name = Implementation::FromNativePath(std::wstring(data.cFileName));
                std::string nameText(name.CStr(), name.Length());
                if (!Implementation::MatchPattern(patternText.c_str(), nameText.c_str()))
                {
                    continue;
                }
                output.PushBack(Path::Combine(path, name));
            } while (::FindNextFileW(handle, &data) != 0);

            ::FindClose(handle);
            return true;
#else
            Implementation::NativePath nativePath = Implementation::ToNativePath(path);
            DIR* directory = ::opendir(nativePath.c_str());
            if (directory == nullptr)
            {
                return false;
            }

            // 通配符匹配需要以 '\0' 结尾，先把 String 复制成本地缓冲
            std::string patternText(pattern.CStr(), pattern.Length());

            struct dirent* entry = nullptr;
            while ((entry = ::readdir(directory)) != nullptr)
            {
                if (std::strcmp(entry->d_name, ".") == 0 || std::strcmp(entry->d_name, "..") == 0)
                {
                    continue;
                }
                String name(entry->d_name);
                std::string nameText(name.CStr(), name.Length());
                if (!Implementation::MatchPattern(patternText.c_str(), nameText.c_str()))
                {
                    continue;
                }

                String fullPath = Path::Combine(path, name);
                struct stat status;
                if (::stat(Implementation::ToNativePath(fullPath).c_str(), &status) != 0)
                {
                    continue;
                }
                bool isDirectory = S_ISDIR(status.st_mode);
                if (isDirectory != wantDirectories)
                {
                    continue;
                }
                output.PushBack(fullPath);
            }
            ::closedir(directory);
            return true;
#endif
        }

    public:
        // --------------------------------------------------------------------
        // 存在性
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Exists</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool Exists(const String& path) noexcept
        {
            Implementation::FileSystemEntry entry = Implementation::QueryEntry(path);
            return entry.exists && entry.isDirectory;
        }

        // --------------------------------------------------------------------
        // 创建 / 删除
        // --------------------------------------------------------------------
        /// <summary>递归创建；已存在或创建成功返回 true</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool CreateDirectory(const String& path)
        {
            if (path.IsEmpty())
            {
                return false;
            }
            if (Exists(path))
            {
                return true;
            }

            // 先递归创建父目录，再创建自己
            String parent = Path::GetDirectoryName(path);
            if (!parent.IsEmpty() && parent != path && !Exists(parent))
            {
                if (!CreateDirectory(parent))
                {
                    return false;
                }
            }

#if defined(_WIN32)
            if (::CreateDirectoryW(Implementation::ToNativePath(path).c_str(), nullptr) != 0)
            {
                return true;
            }
            // 可能被其它线程抢先创建
            return ::GetLastError() == ERROR_ALREADY_EXISTS && Exists(path);
#else
            if (::mkdir(Implementation::ToNativePath(path).c_str(), 0755) == 0)
            {
                return true;
            }
            return errno == EEXIST && Exists(path);
#endif
        }

        /// <summary>删除目录；recursive 为 true 时先清空内容</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <param name="recursive">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool Delete(const String& path, bool recursive = false)
        {
            if (!Exists(path))
            {
                return false;
            }

            if (recursive)
            {
                // 先清空内容再删自己：任一子项删不掉就直接失败，
                // 否则随后的 RemoveDirectory 只会以 ERROR_DIR_NOT_EMPTY 失败，
                // 调用方拿不到"哪个文件没删掉"的有效信息。
                Collections::List<String> files;
                if (Enumerate(path, String("*"), false, files))
                {
                    for (SizeType i = 0; i < files.Count(); ++i)
                    {
                        if (!File::Delete(files[i]))
                        {
                            return false;
                        }
                    }
                }
                Collections::List<String> directories;
                if (Enumerate(path, String("*"), true, directories))
                {
                    for (SizeType i = 0; i < directories.Count(); ++i)
                    {
                        if (!Delete(directories[i], true))
                        {
                            return false;
                        }
                    }
                }
            }

#if defined(_WIN32)
            return ::RemoveDirectoryW(Implementation::ToNativePath(path).c_str()) != 0;
#else
            return ::rmdir(Implementation::ToNativePath(path).c_str()) == 0;
#endif
        }

        // --------------------------------------------------------------------
        // 枚举
        // --------------------------------------------------------------------
        /// <summary>当前目录下匹配 pattern 的文件（不递归）</summary>
        static bool GetFiles(const String& path, const String& pattern,
                             Collections::List<String>& output)
        {
            return Enumerate(path, pattern, false, output);
        }

        /// <summary>获取 <c>GetFiles</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <param name="pattern">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        static Collections::List<String> GetFiles(const String& path, const String& pattern)
        {
            Collections::List<String> output;
            Enumerate(path, pattern, false, output);
            return output;
        }

        /// <summary>当前目录下的子目录（不递归）</summary>
        static bool GetDirectories(const String& path, const String& pattern,
                                   Collections::List<String>& output)
        {
            return Enumerate(path, pattern, true, output);
        }

        /// <summary>获取 <c>GetDirectories</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <param name="pattern">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        static Collections::List<String> GetDirectories(const String& path, const String& pattern)
        {
            Collections::List<String> output;
            Enumerate(path, pattern, true, output);
            return output;
        }

        /// <summary>递归枚举（深度优先，先文件后子目录）</summary>
        static void EnumerateFiles(const String& path, const String& pattern, bool recursive,
                                   Collections::List<String>& output)
        {
            Collections::List<String> files;
            if (Enumerate(path, pattern, false, files))
            {
                for (SizeType i = 0; i < files.Count(); ++i)
                {
                    output.PushBack(files[i]);
                }
            }
            if (!recursive)
            {
                return;
            }

            Collections::List<String> directories;
            if (Enumerate(path, String("*"), true, directories))
            {
                for (SizeType i = 0; i < directories.Count(); ++i)
                {
                    EnumerateFiles(directories[i], pattern, true, output);
                }
            }
        }
    };
}  // namespace ASL::IO
