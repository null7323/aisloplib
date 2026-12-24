#pragma once

// ============================================================================
//  ASL/OSLibrary/Windows/Environment.h
//  进程环境变量枚举与查询
//
//  只读语义：Enumerate 快照当前进程的环境块，TryGet/Get 做大小写不敏感的
//  名字查找，Expand 走 ExpandEnvironmentStringsW 展开 %VAR% 形式。
//    * Enumerate() —— 全部变量（跳过隐藏的 "=C:" 驱动器变量），按名字升序；
//    * TryGet / Get / Contains —— 单变量查询；
//    * Expand(text) —— 展开 %NAME% 引用（未知引用保持原样）。
// ============================================================================

#include "Internal/Api.h"
#include "../../Core/Types.h"
#include "../../Collections/List.h"
#include "../../String.h"

#include <algorithm>
#include <string>
#include <vector>

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API

namespace ASL::OSLibrary::Windows
{
    /// <summary>一个环境变量的快照。</summary>
    struct EnvironmentVariable final
    {
        /// <summary>变量名。</summary>
        String Name;
        /// <summary>变量值。</summary>
        String Value;
    };

    /// <summary>环境变量静态门面。</summary>
    class Environment final
    {
    public:
        /// <summary>构造 <c>Environment</c>：按参数初始化实例。</summary>
        Environment() = delete;

        /// <summary>枚举当前进程的全部环境变量（按名字升序）。</summary>
        /// <returns>变量列表；环境块不可读时为空。</returns>
        [[nodiscard]] static Collections::List<EnvironmentVariable> Enumerate()
        {
            Collections::List<EnvironmentVariable> variables;
            wchar_t* block = ::GetEnvironmentStringsW();
            if (block == nullptr) { return variables; }
            for (const wchar_t* cursor = block; *cursor != L'\0';
                 cursor += std::wcslen(cursor) + 1)
            {
                // 以 '=' 开头的条目是隐藏的驱动器工作目录变量，不对外暴露。
                if (*cursor == L'=') { continue; }
                const wchar_t* equals = std::wcschr(cursor, L'=');
                if (equals == nullptr) { continue; }
                EnvironmentVariable variable;
                variable.Name = Internal::Narrow(cursor,
                                                 static_cast<int>(equals - cursor));
                variable.Value = Internal::Narrow(equals + 1);
                variables.PushBack(std::move(variable));
            }
            ::FreeEnvironmentStringsW(block);
            std::sort(variables.begin(), variables.end(),
                      [](const EnvironmentVariable& left,
                         const EnvironmentVariable& right)
                      {
                          return left.Name < right.Name;
                      });
            return variables;
        }

        /// <summary>按名字读取变量（大小写不敏感）。</summary>
        /// <param name="name">变量名。</param>
        /// <param name="value">输出值。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] static bool TryGet(const String& name, String& value)
        {
            if (name.IsEmpty()) { return false; }
            for (const EnvironmentVariable& variable : Enumerate())
            {
                if (EqualsIgnoreCase(variable.Name, name))
                {
                    value = variable.Value;
                    return true;
                }
            }
            return false;
        }

        /// <summary>按名字读取变量，缺失时返回回退值。</summary>
        /// <param name="name">变量名。</param>
        /// <param name="fallback">回退值。</param>
        /// <returns>变量值或回退值。</returns>
        [[nodiscard]] static String Get(const String& name,
                                        const String& fallback = String())
        {
            String value;
            return TryGet(name, value) ? value : fallback;
        }

        /// <summary>是否存在指定变量。</summary>
        /// <param name="name">变量名。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] static bool Contains(const String& name)
        {
            String value;
            return TryGet(name, value);
        }

        /// <summary>展开 %NAME% 引用（未知引用保持原样）。</summary>
        /// <param name="text">含引用的文本。</param>
        /// <returns>展开后的文本。</returns>
        [[nodiscard]] static String Expand(const String& text)
        {
            if (text.IsEmpty()) { return String(); }
            const std::wstring wide = Internal::Widen(text);
            const DWORD needed = ::ExpandEnvironmentStringsW(wide.c_str(), nullptr, 0);
            if (needed == 0) { return text; }
            std::vector<wchar_t> buffer(static_cast<SizeType>(needed), L'\0');
            const DWORD written = ::ExpandEnvironmentStringsW(wide.c_str(), buffer.data(),
                                                              needed);
            if (written == 0 || written > needed) { return text; }
            return Internal::Narrow(buffer.data(), static_cast<int>(written - 1));
        }

    private:
        /// <summary>ASCII 忽略大小写比较。</summary>
        /// <param name="left">左串。</param>
        /// <param name="right">右串。</param>
        /// <returns>相等返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(const String& left, const String& right)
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
}  // namespace ASL::OSLibrary::Windows

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
