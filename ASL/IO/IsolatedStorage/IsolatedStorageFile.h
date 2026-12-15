#pragma once

// ============================================================================
//  ASL/IO/IsolatedStorage/IsolatedStorageFile.h
//  隔离存储（对应 System.IO.IsolatedStorage）
//
//    IsolatedStorageScope   —— 隔离范围（按用户 / 按机器；可叠加 Roaming）
//    IsolatedStorageException
//    IsolatedStorageFile    —— 一个"沙箱目录"：文件与子目录操作都只接受
//                              相对路径，越界路径（.. / 绝对路径）会被拒绝
//
//  目录布局
//  --------------------------------------------------------------------------
//    Windows：%LOCALAPPDATA%\ASL\IsolatedStorage\<scope>\<application>
//    POSIX  ：$HOME/.local/share/ASL/IsolatedStorage/<scope>/<application>
//    取不到用户目录时退化为系统临时目录，保证任何环境都能用。
//
//  用法
//  --------------------------------------------------------------------------
//      auto store = IO::IsolatedStorage::IsolatedStorageFile::GetUserStoreForAssembly("MyApp");
//      store.CreateDirectory(String("cache"));
//      store.WriteAllText(String("cache/a.txt"), String("hello"));
//      String text = store.ReadAllText(String("cache/a.txt"));
//      for (const String& name : store.GetFileNames(String("*"))) { ... }
//
//  与 .NET 的差异
//  --------------------------------------------------------------------------
//  * 不做配额（Quota）与程序集强名称隔离：隔离维度只有 scope + 应用名；
//  * 所有路径都按"相对根目录"解释，绝对路径与包含 ".." 的路径会抛
//    IsolatedStorageException（.NET 会做类似的规范化检查）。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../IO/Directory.h"
#include "../../IO/File.h"
#include "../../IO/Path.h"
#include "../../Runtime/Environment.h"
#include "../../Runtime/Exceptions.h"
#include "../../String.h"

#include <utility>

namespace ASL::IO::IsolatedStorage
{
    // ========================================================================
    //  枚举与异常
    // ========================================================================
    /// <summary>类型 <c>IsolatedStorageScope</c>：职责与用法见下列公开成员。</summary>
    enum class IsolatedStorageScope : UInt32
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,
        /// <summary>枚举值 <c>User</c>。</summary>
        User = 1,
        /// <summary>枚举值 <c>Domain</c>。</summary>
        Domain = 2,
        /// <summary>枚举值 <c>Assembly</c>。</summary>
        Assembly = 4,
        /// <summary>枚举值 <c>Roaming</c>。</summary>
        Roaming = 8,
        /// <summary>枚举值 <c>Machine</c>。</summary>
        Machine = 16,

        /// <summary>枚举值 <c>UserAssembly</c>。</summary>
        UserAssembly = User | Assembly,
        /// <summary>枚举值 <c>UserDomain</c>。</summary>
        UserDomain = User | Domain,
        /// <summary>枚举值 <c>UserAssemblyRoaming</c>。</summary>
        UserAssemblyRoaming = User | Assembly | Roaming,
        /// <summary>枚举值 <c>UserDomainRoaming</c>。</summary>
        UserDomainRoaming = User | Domain | Roaming,
        /// <summary>枚举值 <c>MachineAssembly</c>。</summary>
        MachineAssembly = Machine | Assembly,
        /// <summary>枚举值 <c>MachineDomain</c>。</summary>
        MachineDomain = Machine | Domain
    };

    /// <summary>类型 <c>IsolatedStorageException</c>：职责与用法见下列公开成员。</summary>
    class IsolatedStorageException : public Runtime::Exception
    {
    public:
        /// <summary>提供 <c>IsolatedStorageException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        IsolatedStorageException()
            : Runtime::Exception(String("Isolated storage operation failed"))
        {}

        /// <summary>提供 <c>IsolatedStorageException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        explicit IsolatedStorageException(const String& message)
            : Runtime::Exception(message)
        {}
    };

    // ========================================================================
    //  IsolatedStorageFile
    // ========================================================================
    /// <summary>类型 <c>IsolatedStorageFile</c>：职责与用法见下列公开成员。</summary>
    class IsolatedStorageFile
    {
    private:
        /// <summary>保存 <c>rootPath</c> 的状态；类型与取值范围见声明。</summary>
        String rootPath;
        /// <summary>保存 <c>application</c> 的状态；类型与取值范围见声明。</summary>
        String application;
        /// <summary>保存 <c>isolationScope</c> 的状态；类型与取值范围见声明。</summary>
        IsolatedStorageScope isolationScope;

        // --------------------------------------------------------------------
        // 根目录计算
        // --------------------------------------------------------------------
        /// <summary>提供 <c>ScopeDirectory</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="scope">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String ScopeDirectory(IsolatedStorageScope scope)
        {
            if ((static_cast<UInt32>(scope) & static_cast<UInt32>(IsolatedStorageScope::Machine)) != 0)
            {
                return String("machine");
            }
            if ((static_cast<UInt32>(scope) & static_cast<UInt32>(IsolatedStorageScope::Roaming)) != 0)
            {
                return String("user-roaming");
            }
            return String("user");
        }

        /// <summary>提供 <c>BaseDirectory</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String BaseDirectory()
        {
#if defined(_WIN32)
            String local = Runtime::Environment::GetEnvironmentVariable("LOCALAPPDATA");
            if (!local.IsEmpty())
            {
                return local;
            }
            String profile = Runtime::Environment::GetEnvironmentVariable("USERPROFILE");
            if (!profile.IsEmpty())
            {
                return profile;
            }
#else
            String home = Runtime::Environment::GetEnvironmentVariable("HOME");
            if (!home.IsEmpty())
            {
                String data = Path::Combine(home, String(".local"));
                return Path::Combine(data, String("share"));
            }
#endif
            return Path::GetTempPath();
        }

        /// <summary>校验相对路径：不允许绝对路径、盘符、以及 ".." 片段</summary>
        /// <param name="relativePath">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void ValidateRelativePath(const String& relativePath)
        {
            if (relativePath.IsEmpty())
            {
                Runtime::ThrowHelper::Throw<IsolatedStorageException>(String("Path cannot be empty"));
            }
            // 绝对路径：以 / 或 \ 开头，或形如 C:
            if (relativePath[0] == '/' || relativePath[0] == '\\' ||
                (relativePath.Length() >= 2 && relativePath[1] == ':'))
            {
                Runtime::ThrowHelper::Throw<IsolatedStorageException>(
                    String("Isolated storage paths must be relative: ") + relativePath);
            }
            // 逐段检查 ".."
            SizeType start = 0;
            while (start <= relativePath.Length())
            {
                SizeType end = start;
                while (end < relativePath.Length() && relativePath[end] != '/' && relativePath[end] != '\\')
                {
                    ++end;
                }
                if (end - start == 2 && relativePath[start] == '.' && relativePath[start + 1] == '.')
                {
                    Runtime::ThrowHelper::Throw<IsolatedStorageException>(
                        String("Isolated storage paths cannot contain '..': ") + relativePath);
                }
                start = end + 1;
            }
        }

    public:
        /// <summary>提供 <c>IsolatedStorageFile</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        IsolatedStorageFile() = default;

        /// <summary>提供 <c>IsolatedStorageFile</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="root">其类型与用途由方法签名决定。</param>
        /// <param name="applicationName">其类型与用途由方法签名决定。</param>
        /// <param name="scope">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        IsolatedStorageFile(String root, String applicationName, IsolatedStorageScope scope)
            : rootPath(std::move(root))
            , application(std::move(applicationName))
            , isolationScope(scope)
        {}

        // --------------------------------------------------------------------
        // 工厂
        // --------------------------------------------------------------------
        /// <summary>函数 <c>GetStore</c>：按参数完成对应操作。</summary>
        /// <param name="scope">输入参数 <c>scope</c>。</param>
        /// <param name="applicationName">输入参数 <c>applicationName</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static IsolatedStorageFile GetStore(IsolatedStorageScope scope,
                                                          const String& applicationName)
        {
            String root = Path::Combine(BaseDirectory(), String("ASL"));
            root = Path::Combine(root, String("IsolatedStorage"));
            root = Path::Combine(root, ScopeDirectory(scope));
            if (!applicationName.IsEmpty())
            {
                root = Path::Combine(root, applicationName);
            }
            if (!Directory::Exists(root))
            {
                (void)Directory::CreateDirectory(root);
            }
            return IsolatedStorageFile(root, applicationName, scope);
        }

        /// <summary>用调用方指定的根目录（测试 / 便携应用常用）</summary>
        [[nodiscard]] static IsolatedStorageFile GetStore(IsolatedStorageScope scope,
                                                          const String& applicationName,
                                                          const String& rootOverride)
        {
            String root = Path::Combine(rootOverride, ScopeDirectory(scope));
            if (!applicationName.IsEmpty())
            {
                root = Path::Combine(root, applicationName);
            }
            if (!Directory::Exists(root))
            {
                (void)Directory::CreateDirectory(root);
            }
            return IsolatedStorageFile(root, applicationName, scope);
        }

        /// <summary>获取 <c>GetUserStoreForAssembly</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="applicationName">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static IsolatedStorageFile GetUserStoreForAssembly(const String& applicationName)
        {
            return GetStore(IsolatedStorageScope::UserAssembly, applicationName);
        }

        /// <summary>获取 <c>GetUserStoreForDomain</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="applicationName">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static IsolatedStorageFile GetUserStoreForDomain(const String& applicationName)
        {
            return GetStore(IsolatedStorageScope::UserDomain, applicationName);
        }

        /// <summary>获取 <c>GetMachineStoreForAssembly</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="applicationName">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static IsolatedStorageFile GetMachineStoreForAssembly(const String& applicationName)
        {
            return GetStore(IsolatedStorageScope::MachineAssembly, applicationName);
        }

        // --------------------------------------------------------------------
        // 属性
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Root</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Root() const noexcept { return rootPath; }
        /// <summary>提供 <c>ApplicationName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& ApplicationName() const noexcept { return application; }
        /// <summary>提供 <c>Scope</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] IsolatedStorageScope Scope() const noexcept { return isolationScope; }

        /// <summary>相对路径 → 绝对路径（含越界校验）</summary>
        /// <param name="relativePath">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String GetFullPath(const String& relativePath) const
        {
            ValidateRelativePath(relativePath);
            return Path::Combine(rootPath, relativePath);
        }

        // --------------------------------------------------------------------
        // 查询
        // --------------------------------------------------------------------
        /// <summary>提供 <c>FileExists</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="relativePath">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool FileExists(const String& relativePath) const
        {
            return File::Exists(GetFullPath(relativePath));
        }

        /// <summary>提供 <c>DirectoryExists</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="relativePath">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool DirectoryExists(const String& relativePath) const
        {
            return Directory::Exists(GetFullPath(relativePath));
        }

        /// <summary>获取 <c>GetFileSize</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="relativePath">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Int64 GetFileSize(const String& relativePath) const
        {
            return File::GetLength(GetFullPath(relativePath));
        }

        /// <summary>根目录下的文件名（不含子目录，按名字排序由调用方决定）</summary>
        /// <param name="pattern">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Collections::List<String> GetFileNames(const String& pattern = String("*")) const
        {
            Collections::List<String> results;
            Collections::List<String> fullPaths;
            if (!Directory::GetFiles(rootPath, pattern, fullPaths))
            {
                return results;
            }
            for (SizeType i = 0; i < fullPaths.Count(); ++i)
            {
                results.PushBack(Path::GetFileName(fullPaths[i]));
            }
            return results;
        }

        /// <summary>获取 <c>GetDirectoryNames</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="pattern">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Collections::List<String> GetDirectoryNames(const String& pattern = String("*")) const
        {
            Collections::List<String> results;
            Collections::List<String> fullPaths;
            if (!Directory::GetDirectories(rootPath, pattern, fullPaths))
            {
                return results;
            }
            for (SizeType i = 0; i < fullPaths.Count(); ++i)
            {
                results.PushBack(Path::GetFileName(fullPaths[i]));
            }
            return results;
        }

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const
        {
            return GetFileNames().IsEmpty() && GetDirectoryNames().IsEmpty();
        }

        /// <summary>统计已占用字节数（递归）</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] Int64 UsedSpace() const
        {
            Int64 total = 0;
            Collections::List<String> files;
            if (Directory::GetFiles(rootPath, String("*"), files))
            {
                for (SizeType i = 0; i < files.Count(); ++i)
                {
                    Int64 length = File::GetLength(files[i]);
                    if (length > 0)
                    {
                        total += length;
                    }
                }
            }
            Collections::List<String> directories;
            if (Directory::GetDirectories(rootPath, String("*"), directories))
            {
                for (SizeType i = 0; i < directories.Count(); ++i)
                {
                    Collections::List<String> nested;
                    if (Directory::GetFiles(directories[i], String("*"), nested))
                    {
                        for (SizeType j = 0; j < nested.Count(); ++j)
                        {
                            Int64 length = File::GetLength(nested[j]);
                            if (length > 0)
                            {
                                total += length;
                            }
                        }
                    }
                }
            }
            return total;
        }

        // --------------------------------------------------------------------
        // 修改
        // --------------------------------------------------------------------
        /// <summary>构造并返回 <c>CreateDirectory</c> 描述的新实例或结果。</summary>
        /// <param name="relativePath">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void CreateDirectory(const String& relativePath) const
        {
            String full = GetFullPath(relativePath);
            if (!Directory::CreateDirectory(full))
            {
                Runtime::ThrowHelper::Throw<IsolatedStorageException>(
                    String("Cannot create directory: ") + relativePath);
            }
        }

        /// <summary>移除 <c>DeleteDirectory</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="relativePath">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void DeleteDirectory(const String& relativePath) const
        {
            String full = GetFullPath(relativePath);
            if (!Directory::Delete(full, true))
            {
                Runtime::ThrowHelper::Throw<IsolatedStorageException>(
                    String("Cannot delete directory: ") + relativePath);
            }
        }

        /// <summary>构造并返回 <c>CreateFile</c> 描述的新实例或结果。</summary>
        /// <param name="relativePath">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void CreateFile(const String& relativePath) const
        {
            String full = GetFullPath(relativePath);
            if (!File::WriteAllBytes(full, Collections::List<Byte>()))
            {
                Runtime::ThrowHelper::Throw<IsolatedStorageException>(
                    String("Cannot create file: ") + relativePath);
            }
        }

        /// <summary>移除 <c>DeleteFile</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="relativePath">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void DeleteFile(const String& relativePath) const
        {
            if (!File::Delete(GetFullPath(relativePath)))
            {
                Runtime::ThrowHelper::Throw<IsolatedStorageException>(
                    String("Cannot delete file: ") + relativePath);
            }
        }

        /// <summary>执行 <c>WriteAllText</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="relativePath">其类型与用途由方法签名决定。</param>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteAllText(const String& relativePath, const String& text) const
        {
            if (!File::WriteAllText(GetFullPath(relativePath), text))
            {
                Runtime::ThrowHelper::Throw<IsolatedStorageException>(
                    String("Cannot write file: ") + relativePath);
            }
        }

        /// <summary>执行 <c>ReadAllText</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="relativePath">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String ReadAllText(const String& relativePath) const
        {
            return File::ReadAllText(GetFullPath(relativePath));
        }

        /// <summary>执行 <c>WriteAllBytes</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="relativePath">其类型与用途由方法签名决定。</param>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteAllBytes(const String& relativePath, const Collections::List<Byte>& data) const
        {
            if (!File::WriteAllBytes(GetFullPath(relativePath), data))
            {
                Runtime::ThrowHelper::Throw<IsolatedStorageException>(
                    String("Cannot write file: ") + relativePath);
            }
        }

        /// <summary>执行 <c>ReadAllBytes</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="relativePath">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Byte> ReadAllBytes(const String& relativePath) const
        {
            return File::ReadAllBytes(GetFullPath(relativePath));
        }

        /// <summary>删除整个隔离存储（.NET 的 Remove）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Remove() const
        {
            if (Directory::Exists(rootPath))
            {
                (void)Directory::Delete(rootPath, true);
            }
        }
    };
}  // namespace ASL::IO::IsolatedStorage
