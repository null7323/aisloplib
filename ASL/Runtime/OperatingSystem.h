#pragma once

// ============================================================================
//  ASL/Runtime/OperatingSystem.h
//  OperatingSystem / OSPlatform —— 对应 System.OperatingSystem / OSPlatform
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. IsWindows / IsLinux / IsMacOS / IsFreeBSD … 都是编译期常量分支，
//     常量折叠后只剩一个 return true/false，没有运行期开销。
//  2. OSPlatform 是值类型（对应 .NET 的 readonly struct），可以自由比较、
//     放入容器；Windows / Linux / OSX / FreeBSD 是预置实例。
//  3. 与 .NET 一样，判断"是否某个平台"推荐用 IsOSPlatform(OSPlatform)，
//     而不是散落的宏。
// ============================================================================

#include "../Core/Types.h"
#include "Environment.h"

namespace ASL
{
    // ========================================================================
    //  OSPlatform
    // ========================================================================
    /// <summary>类型 <c>OSPlatform</c>：职责与用法见下列公开成员。</summary>
    class OSPlatform
    {
    private:
        /// <summary>保存 <c>name</c> 的状态；类型与取值范围见声明。</summary>
        const char* name;

        /// <summary>提供 <c>OSPlatform</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="platformName">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit constexpr OSPlatform(const char* platformName) noexcept
            : name(platformName)
        {}

    public:
        /// <summary>提供 <c>OSPlatform</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr OSPlatform() noexcept
            : name("")
        {}

        /// <summary>对应 OSPlatform.Create(string)</summary>
        /// <param name="platformName">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr OSPlatform Create(const char* platformName) noexcept
        {
            return OSPlatform(platformName);
        }

        /// <summary>提供 <c>Windows</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr OSPlatform Windows() noexcept { return OSPlatform("WINDOWS"); }
        /// <summary>提供 <c>Linux</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr OSPlatform Linux() noexcept { return OSPlatform("LINUX"); }
        /// <summary>提供 <c>OSX</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr OSPlatform OSX() noexcept { return OSPlatform("OSX"); }
        /// <summary>提供 <c>FreeBSD</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr OSPlatform FreeBSD() noexcept { return OSPlatform("FREEBSD"); }

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const char* Name() const noexcept { return name; }

        /// <summary>平台名按忽略大小写比较（.NET 的 OSPlatform 也是这个口径）</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Equals(const OSPlatform& other) const noexcept
        {
            const char* left = name;
            const char* right = other.name;
            while (*left != '\0' && *right != '\0')
            {
                char a = *left;
                char b = *right;
                if (a >= 'a' && a <= 'z')
                {
                    a = static_cast<char>(a - 'a' + 'A');
                }
                if (b >= 'a' && b <= 'z')
                {
                    b = static_cast<char>(b - 'a' + 'A');
                }
                if (a != b)
                {
                    return false;
                }
                ++left;
                ++right;
            }
            return *left == '\0' && *right == '\0';
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            return String(name);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const OSPlatform& other) const noexcept { return Equals(other); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const OSPlatform& other) const noexcept { return !Equals(other); }
    };

    // ========================================================================
    //  OperatingSystem
    // ========================================================================
    /// <summary>类型 <c>OperatingSystem</c>：职责与用法见下列公开成员。</summary>
    class OperatingSystem
    {
    public:
        /// <summary>判断 <c>IsWindows</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static constexpr bool IsWindows() noexcept
        {
#if defined(_WIN32)
            return true;
#else
            return false;
#endif
        }

        /// <summary>判断 <c>IsWindows7</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static constexpr bool IsWindows7() noexcept { return false; }
        /// <summary>判断 <c>IsWindows10</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static constexpr bool IsWindows10() noexcept { return false; }

        /// <summary>判断 <c>IsLinux</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static constexpr bool IsLinux() noexcept
        {
#if defined(__linux__)
            return true;
#else
            return false;
#endif
        }

        /// <summary>判断 <c>IsMacOS</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static constexpr bool IsMacOS() noexcept
        {
#if defined(__APPLE__) && defined(__MACH__)
            return true;
#else
            return false;
#endif
        }

        /// <summary>判断 <c>IsFreeBSD</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static constexpr bool IsFreeBSD() noexcept
        {
#if defined(__FreeBSD__)
            return true;
#else
            return false;
#endif
        }

        /// <summary>判断 <c>IsAndroid</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static constexpr bool IsAndroid() noexcept
        {
#if defined(__ANDROID__)
            return true;
#else
            return false;
#endif
        }

        /// <summary>判断 <c>IsIOS</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static constexpr bool IsIOS() noexcept
        {
#if defined(__APPLE__) && defined(TARGET_OS_IPHONE)
            return true;
#else
            return false;
#endif
        }

        /// <summary>是否运行在浏览器（WASM）里 —— 桌面端恒为 false，与 .NET 一致</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static constexpr bool IsBrowser() noexcept
        {
#if defined(__EMSCRIPTEN__)
            return true;
#else
            return false;
#endif
        }

        /// <summary>对应 OperatingSystem.IsOSPlatform(OSPlatform)</summary>
        /// <param name="platform">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsOSPlatform(const OSPlatform& platform) noexcept
        {
            if (platform == OSPlatform::Windows())
            {
                return IsWindows();
            }
            if (platform == OSPlatform::Linux())
            {
                return IsLinux();
            }
            if (platform == OSPlatform::OSX())
            {
                return IsMacOS();
            }
            if (platform == OSPlatform::FreeBSD())
            {
                return IsFreeBSD();
            }
            return false;
        }

        /// <summary>对应 OperatingSystem.IsOSPlatform(string)</summary>
        /// <param name="platform">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsOSPlatform(const char* platform) noexcept
        {
            return IsOSPlatform(OSPlatform::Create(platform));
        }
    };
}  // namespace ASL
