#pragma once

// ============================================================================
//  ASL/Microsoft/Win32/Registry.h
//  Windows 注册表（对应 Microsoft.Win32.Registry / RegistryKey）
//
//  用法
//  --------------------------------------------------------------------------
//      auto key = Microsoft::Win32::Registry::CurrentUser()->CreateSubKey("Software\\ASL");
//      key->SetValue("Version", "1.0");
//      key->SetDword("Build", 42);
//      std::printf("%s\n", key->GetValue("Version").CStr());
//      key->DeleteValue("Build");
//
//  说明
//  --------------------------------------------------------------------------
//  * 只在 Windows + ASL_ENABLE_PLATFORM_BINDINGS 下可用；
//  * 根键是进程级单例（不拥有句柄，Close 无副作用），子键由 SharedPointer 托管，
//    析构时自动 RegCloseKey；
//  * 值统一以文本形式暴露，另外提供 GetDword/SetDword；二进制值以十六进制文本表示；
//  * 失败抛 Security::SecurityException（访问被拒）或 IO::IOException（不存在）。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Utility.h"
#include "../../Core/Features.h"
#include "../../Runtime/Exceptions.h"
#include "../../Runtime/Convert.h"
#include "../../String.h"
#include "../../Collections/List.h"
#include "../../Memory/Pointer.h"
#include "../../Security/Principal.h"

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_PLATFORM_BINDINGS

    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
    #include "../../Internal/WindowsAnsiMapping.h"

    #include <cstring>
#include <string>

namespace ASL::Microsoft::Win32
{
    namespace Implementation
    {
        /// <summary>执行 <c>ToWide</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] inline std::wstring ToWide(const String& text)
        {
            if (text.IsEmpty())
            {
                return std::wstring();
            }
            const int length = ::MultiByteToWideChar(CP_UTF8, 0, text.CStr(),
                                                     static_cast<int>(text.Length()), nullptr, 0);
            if (length <= 0)
            {
                return std::wstring();
            }
            std::wstring result(static_cast<SizeType>(length), L'\0');
            ::MultiByteToWideChar(CP_UTF8, 0, text.CStr(), static_cast<int>(text.Length()),
                                  result.data(), length);
            return result;
        }

        /// <summary>尝试完成 <c>TryParseUnsigned</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] inline bool TryParseUnsigned(const String& text, UInt64& result) noexcept
        {
            const char* begin = text.CStr();
            if (begin == nullptr || *begin == '\0')
            {
                return false;
            }
            char* end = nullptr;
            const unsigned long long parsed = std::strtoull(begin, &end, 10);
            if (end == begin || *end != '\0')
            {
                return false;
            }
            result = static_cast<UInt64>(parsed);
            return true;
        }

        /// <summary>从输入构造或解析出 <c>FromWide</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline String FromWide(const wchar_t* text, int length = -1)
        {
            if (text == nullptr)
            {
                return String();
            }
            const int sourceLength = length < 0 ? static_cast<int>(::wcslen(text)) : length;
            if (sourceLength <= 0)
            {
                return String();
            }
            const int size = ::WideCharToMultiByte(CP_UTF8, 0, text, sourceLength, nullptr, 0,
                                                   nullptr, nullptr);
            if (size <= 0)
            {
                return String();
            }
            std::string buffer(static_cast<SizeType>(size), '\0');
            ::WideCharToMultiByte(CP_UTF8, 0, text, sourceLength, buffer.data(), size, nullptr,
                                  nullptr);
            return String(buffer.c_str(), static_cast<SizeType>(size));
        }
    }  // namespace Implementation

    /// <summary>注册表值类型（对应 RegistryValueKind 的常用子集）</summary>
    enum class RegistryValueKind : UInt32
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = REG_NONE,
        /// <summary>枚举值 <c>String</c>。</summary>
        String = REG_SZ,
        /// <summary>枚举值 <c>ExpandString</c>。</summary>
        ExpandString = REG_EXPAND_SZ,
        /// <summary>枚举值 <c>Binary</c>。</summary>
        Binary = REG_BINARY,
        /// <summary>枚举值 <c>DWord</c>。</summary>
        DWord = REG_DWORD,
        /// <summary>枚举值 <c>MultiString</c>。</summary>
        MultiString = REG_MULTI_SZ,
        /// <summary>枚举值 <c>QWord</c>。</summary>
        QWord = REG_QWORD
    };

    /// <summary>类型 <c>RegistryKey</c>：职责与用法见下列公开成员。</summary>
    class RegistryKey
    {
    public:
        /// <summary>提供 <c>RegistryKey</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        RegistryKey() = default;

        /// <summary>提供 <c>RegistryKey</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="handle">其类型与用途由方法签名决定。</param>
        /// <param name="ownsHandle">其类型与用途由方法签名决定。</param>
        /// <param name="keyName">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        RegistryKey(HKEY handle, bool ownsHandle, String keyName)
            : keyHandle(handle)
            , owned(ownsHandle)
            , fullName(std::move(keyName))
        {}

        /// <summary>提供 <c>~RegistryKey</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~RegistryKey() { Close(); }

        /// <summary>构造 <c>RegistryKey</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const RegistryKey&amp;</c>。</param>
        RegistryKey(const RegistryKey&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        RegistryKey& operator=(const RegistryKey&) = delete;

        // ---- 基本信息 ------------------------------------------------------
        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Name() const noexcept { return fullName; }
        /// <summary>提供 <c>Handle</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] void* Handle() const noexcept { return keyHandle; }

        /// <summary>提供 <c>SubKeyCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType SubKeyCount() const
        {
            DWORD subKeys = 0;
            DWORD values = 0;
            if (::RegQueryInfoKeyW(keyHandle, nullptr, nullptr, nullptr, &subKeys, nullptr, nullptr,
                                   &values, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS)
            {
                return 0;
            }
            return static_cast<SizeType>(subKeys);
        }

        /// <summary>提供 <c>ValueCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType ValueCount() const
        {
            DWORD subKeys = 0;
            DWORD values = 0;
            if (::RegQueryInfoKeyW(keyHandle, nullptr, nullptr, nullptr, &subKeys, nullptr, nullptr,
                                   &values, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS)
            {
                return 0;
            }
            return static_cast<SizeType>(values);
        }

        // ---- 子键 ----------------------------------------------------------
        /// <summary>函数 <c>OpenSubKey</c>：按参数完成对应操作。</summary>
        /// <param name="subKeyName">输入参数 <c>subKeyName</c>。</param>
        /// <param name="writable">输入参数 <c>writable</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Memory::SharedPointer<RegistryKey> OpenSubKey(const String& subKeyName,
                                                                    bool writable = false) const
        {
            HKEY opened = nullptr;
            const LONG status = ::RegOpenKeyExW(keyHandle, Implementation::ToWide(subKeyName).c_str(),
                                                0, writable ? (KEY_READ | KEY_WRITE) : KEY_READ,
                                                &opened);
            if (status != ERROR_SUCCESS)
            {
                return Memory::SharedPointer<RegistryKey>();
            }
            Memory::SharedPointer<RegistryKey> key =
                Memory::MakeShared<RegistryKey>(opened, true, JoinName(subKeyName));
            return key;
        }

        /// <summary>构造并返回 <c>CreateSubKey</c> 描述的新实例或结果。</summary>
        /// <param name="subKeyName">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Memory::SharedPointer<RegistryKey> CreateSubKey(const String& subKeyName) const
        {
            DWORD disposition = 0;
            HKEY created = nullptr;
            const LONG status = ::RegCreateKeyExW(keyHandle, Implementation::ToWide(subKeyName).c_str(),
                                                  0, nullptr, 0, KEY_READ | KEY_WRITE, nullptr,
                                                  &created, &disposition);
            if (status != ERROR_SUCCESS)
            {
                Runtime::ThrowHelper::Throw<Security::SecurityException>(
                    String("RegCreateKeyEx failed for '") + subKeyName + String("' (error ") +
                    Runtime::Convert::ToString(static_cast<Int64>(status)) + String(")."));
            }
            return Memory::MakeShared<RegistryKey>(created, true, JoinName(subKeyName));
        }

        /// <summary>移除 <c>DeleteSubKey</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="subKeyName">其类型与用途由方法签名决定。</param>
        /// <param name="throwOnMissing">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void DeleteSubKey(const String& subKeyName, bool throwOnMissing = true) const
        {
            const LONG status = ::RegDeleteKeyW(keyHandle, Implementation::ToWide(subKeyName).c_str());
            if (status == ERROR_FILE_NOT_FOUND && !throwOnMissing)
            {
                return;
            }
            if (status != ERROR_SUCCESS)
            {
                Runtime::ThrowHelper::Throw<Runtime::IOException>(String("RegDeleteKey failed for '") + subKeyName +
                                           String("'."));
            }
        }

        /// <summary>移除 <c>DeleteSubKeyTree</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="subKeyName">其类型与用途由方法签名决定。</param>
        /// <param name="throwOnMissing">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void DeleteSubKeyTree(const String& subKeyName, bool throwOnMissing = true) const
        {
            const LONG status = ::RegDeleteTreeW(keyHandle, Implementation::ToWide(subKeyName).c_str());
            if (status == ERROR_FILE_NOT_FOUND && !throwOnMissing)
            {
                return;
            }
            if (status != ERROR_SUCCESS)
            {
                Runtime::ThrowHelper::Throw<Runtime::IOException>(String("RegDeleteTree failed for '") + subKeyName +
                                           String("'."));
            }
        }

        /// <summary>获取 <c>GetSubKeyNames</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Collections::List<String> GetSubKeyNames() const
        {
            Collections::List<String> names;
            DWORD index = 0;
            wchar_t buffer[512];
            for (;;)
            {
                DWORD length = static_cast<DWORD>(sizeof(buffer) / sizeof(buffer[0]));
                const LONG status = ::RegEnumKeyExW(keyHandle, index, buffer, &length, nullptr,
                                                    nullptr, nullptr, nullptr);
                if (status == ERROR_NO_MORE_ITEMS)
                {
                    break;
                }
                if (status != ERROR_SUCCESS)
                {
                    break;
                }
                names.PushBack(Implementation::FromWide(buffer, static_cast<int>(length)));
                ++index;
            }
            return names;
        }

        // ---- 值 ------------------------------------------------------------
        /// <summary>获取 <c>GetValueNames</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Collections::List<String> GetValueNames() const
        {
            Collections::List<String> names;
            DWORD index = 0;
            wchar_t buffer[512];
            for (;;)
            {
                DWORD length = static_cast<DWORD>(sizeof(buffer) / sizeof(buffer[0]));
                const LONG status = ::RegEnumValueW(keyHandle, index, buffer, &length, nullptr,
                                                    nullptr, nullptr, nullptr);
                if (status == ERROR_NO_MORE_ITEMS)
                {
                    break;
                }
                if (status != ERROR_SUCCESS)
                {
                    break;
                }
                names.PushBack(Implementation::FromWide(buffer, static_cast<int>(length)));
                ++index;
            }
            return names;
        }

        /// <summary>取值（文本形式）；不存在返回空串</summary>
        [[nodiscard]] String GetValue(const String& valueName,
                                      const String& defaultValue = String()) const
        {
            RegistryValueKind kind = RegistryValueKind::None;
            String text;
            if (!TryGetValue(valueName, text, kind))
            {
                return defaultValue;
            }
            return text;
        }

        /// <summary>函数 <c>TryGetValue</c>：按参数完成对应操作。</summary>
        /// <param name="valueName">输入参数 <c>valueName</c>。</param>
        /// <param name="text">输入参数 <c>text</c>。</param>
        /// <param name="kind">输入参数 <c>kind</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool TryGetValue(const String& valueName, String& text,
                                       RegistryValueKind& kind) const
        {
            DWORD type = REG_NONE;
            DWORD size = 0;
            const std::wstring wideName = Implementation::ToWide(valueName);
            if (::RegQueryValueExW(keyHandle, wideName.c_str(), nullptr, &type, nullptr, &size) !=
                ERROR_SUCCESS)
            {
                return false;
            }
            kind = static_cast<RegistryValueKind>(type);
            if (size == 0)
            {
                text = String();
                return true;
            }

            Collections::List<Byte> buffer;
            buffer.Resize(size + 2, static_cast<Byte>(0));
            if (::RegQueryValueExW(keyHandle, wideName.c_str(), nullptr, &type,
                                   reinterpret_cast<LPBYTE>(buffer.Data()), &size) != ERROR_SUCCESS)
            {
                return false;
            }

            switch (type)
            {
            case REG_SZ:
            case REG_EXPAND_SZ:
                text = Implementation::FromWide(reinterpret_cast<const wchar_t*>(buffer.Data()),
                                                static_cast<int>(size / sizeof(wchar_t)));
                break;
            case REG_DWORD:
            {
                DWORD value = 0;
                std::memcpy(&value, buffer.Data(), sizeof(DWORD));
                text = Runtime::Convert::ToString(static_cast<Int64>(value));
                break;
            }
            case REG_QWORD:
            {
                UInt64 value = 0;
                std::memcpy(&value, buffer.Data(), sizeof(UInt64));
                text = Runtime::Convert::ToString(static_cast<UInt64>(value));
                break;
            }
            case REG_MULTI_SZ:
            {
                StringBuilder builder;
                const wchar_t* cursor = reinterpret_cast<const wchar_t*>(buffer.Data());
                const SizeType count = size / sizeof(wchar_t);
                bool first = true;
                for (SizeType i = 0; i < count && cursor[i] != L'\0'; ++i)
                {
                    SizeType end = i;
                    while (end < count && cursor[end] != L'\0')
                    {
                        ++end;
                    }
                    if (!first)
                    {
                        builder.Append(';');
                    }
                    builder.Append(Implementation::FromWide(cursor + i, static_cast<int>(end - i)));
                    first = false;
                    i = end;
                }
                text = builder.ToString();
                break;
            }
            default:
            {
                // 二进制：十六进制
                StringBuilder builder;
                builder.Reserve(size * 2);
                static const char* digits = "0123456789ABCDEF";
                for (SizeType i = 0; i < size; ++i)
                {
                    const Byte value = buffer[i];
                    builder.Append(digits[value >> 4]);
                    builder.Append(digits[value & 0x0F]);
                }
                text = builder.ToString();
                break;
            }
            }
            return true;
        }

        /// <summary>设置 <c>SetValue</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="valueName">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetValue(const String& valueName, const String& value)
        {
            const std::wstring wideName = Implementation::ToWide(valueName);
            const std::wstring wideValue = Implementation::ToWide(value);
            const DWORD size = static_cast<DWORD>((wideValue.size() + 1) * sizeof(wchar_t));
            const LONG status = ::RegSetValueExW(keyHandle, wideName.c_str(), 0, REG_SZ,
                                                 reinterpret_cast<const BYTE*>(wideValue.c_str()),
                                                 size);
            if (status != ERROR_SUCCESS)
            {
                Runtime::ThrowHelper::Throw<Security::SecurityException>(
                    String("RegSetValueEx failed for '") + valueName + String("' (error ") +
                    Runtime::Convert::ToString(static_cast<Int64>(status)) + String(")."));
            }
        }

        /// <summary>设置 <c>SetDword</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="valueName">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetDword(const String& valueName, UInt32 value)
        {
            const std::wstring wideName = Implementation::ToWide(valueName);
            const LONG status = ::RegSetValueExW(keyHandle, wideName.c_str(), 0, REG_DWORD,
                                                 reinterpret_cast<const BYTE*>(&value),
                                                 sizeof(UInt32));
            if (status != ERROR_SUCCESS)
            {
                Runtime::ThrowHelper::Throw<Security::SecurityException>(
                    String("RegSetValueEx failed for '") + valueName + String("' (error ") +
                    Runtime::Convert::ToString(static_cast<Int64>(status)) + String(")."));
            }
        }

        /// <summary>设置 <c>SetQword</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="valueName">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetQword(const String& valueName, UInt64 value)
        {
            const std::wstring wideName = Implementation::ToWide(valueName);
            const LONG status = ::RegSetValueExW(keyHandle, wideName.c_str(), 0, REG_QWORD,
                                                 reinterpret_cast<const BYTE*>(&value),
                                                 sizeof(UInt64));
            if (status != ERROR_SUCCESS)
            {
                Runtime::ThrowHelper::Throw<Security::SecurityException>(
                    String("RegSetValueEx failed for '") + valueName + String("' (error ") +
                    Runtime::Convert::ToString(static_cast<Int64>(status)) + String(")."));
            }
        }

        /// <summary>获取 <c>GetDword</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="valueName">其类型与用途由方法签名决定。</param>
        /// <param name="defaultValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] UInt32 GetDword(const String& valueName, UInt32 defaultValue = 0) const
        {
            String text;
            RegistryValueKind kind = RegistryValueKind::None;
            if (!TryGetValue(valueName, text, kind))
            {
                return defaultValue;
            }
            UInt64 parsed = 0;
            if (!Implementation::TryParseUnsigned(text, parsed))
            {
                return defaultValue;
            }
            return static_cast<UInt32>(parsed);
        }

        /// <summary>获取 <c>GetQword</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="valueName">其类型与用途由方法签名决定。</param>
        /// <param name="defaultValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] UInt64 GetQword(const String& valueName, UInt64 defaultValue = 0) const
        {
            String text;
            RegistryValueKind kind = RegistryValueKind::None;
            if (!TryGetValue(valueName, text, kind))
            {
                return defaultValue;
            }
            UInt64 parsed = 0;
            if (!Implementation::TryParseUnsigned(text, parsed))
            {
                return defaultValue;
            }
            return parsed;
        }

        /// <summary>移除 <c>DeleteValue</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="valueName">其类型与用途由方法签名决定。</param>
        /// <param name="throwOnMissing">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void DeleteValue(const String& valueName, bool throwOnMissing = true) const
        {
            const LONG status =
                ::RegDeleteValueW(keyHandle, Implementation::ToWide(valueName).c_str());
            if (status == ERROR_FILE_NOT_FOUND && !throwOnMissing)
            {
                return;
            }
            if (status != ERROR_SUCCESS)
            {
                Runtime::ThrowHelper::Throw<Runtime::IOException>(String("RegDeleteValue failed for '") + valueName +
                                           String("'."));
            }
        }

        /// <summary>提供 <c>Flush</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Flush() const
        {
            ::RegFlushKey(keyHandle);
        }

        /// <summary>执行 <c>Close</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Close()
        {
            if (keyHandle != nullptr && owned)
            {
                ::RegCloseKey(keyHandle);
            }
            keyHandle = nullptr;
            owned = false;
        }

    private:
        /// <summary>提供 <c>JoinName</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="subKeyName">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String JoinName(const String& subKeyName) const
        {
            if (fullName.IsEmpty())
            {
                return subKeyName;
            }
            return fullName + String("\\") + subKeyName;
        }

        /// <summary>保存 <c>keyHandle</c> 的状态；类型与取值范围见声明。</summary>
        HKEY keyHandle = nullptr;
        /// <summary>保存 <c>owned</c> 的状态；类型与取值范围见声明。</summary>
        bool owned = false;
        /// <summary>保存 <c>fullName</c> 的状态；类型与取值范围见声明。</summary>
        String fullName;
    };

    /// <summary>根键（对应 Microsoft.Win32.Registry 的静态属性）</summary>
    class Registry final
    {
    public:
        /// <summary>提供 <c>ClassesRoot</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Memory::SharedPointer<RegistryKey> ClassesRoot()
        {
            return Root(HKEY_CLASSES_ROOT, "HKEY_CLASSES_ROOT");
        }

        /// <summary>提供 <c>CurrentUser</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Memory::SharedPointer<RegistryKey> CurrentUser()
        {
            return Root(HKEY_CURRENT_USER, "HKEY_CURRENT_USER");
        }

        /// <summary>提供 <c>LocalMachine</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Memory::SharedPointer<RegistryKey> LocalMachine()
        {
            return Root(HKEY_LOCAL_MACHINE, "HKEY_LOCAL_MACHINE");
        }

        /// <summary>提供 <c>Users</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Memory::SharedPointer<RegistryKey> Users()
        {
            return Root(HKEY_USERS, "HKEY_USERS");
        }

        /// <summary>提供 <c>CurrentConfig</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Memory::SharedPointer<RegistryKey> CurrentConfig()
        {
            return Root(HKEY_CURRENT_CONFIG, "HKEY_CURRENT_CONFIG");
        }

        /// <summary>提供 <c>PerformanceData</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Memory::SharedPointer<RegistryKey> PerformanceData()
        {
            return Root(HKEY_PERFORMANCE_DATA, "HKEY_PERFORMANCE_DATA");
        }

        /// <summary>按根键简称打开（"HKCU" / "HKLM" / "HKCR" / "HKU" / "HKCC"）</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Memory::SharedPointer<RegistryKey> OpenBaseKey(const String& name)
        {
            if (name.CompareTo(String("HKCU")) == 0 || name.CompareTo(String("HKEY_CURRENT_USER")) == 0)
            {
                return CurrentUser();
            }
            if (name.CompareTo(String("HKLM")) == 0 || name.CompareTo(String("HKEY_LOCAL_MACHINE")) == 0)
            {
                return LocalMachine();
            }
            if (name.CompareTo(String("HKCR")) == 0 || name.CompareTo(String("HKEY_CLASSES_ROOT")) == 0)
            {
                return ClassesRoot();
            }
            if (name.CompareTo(String("HKU")) == 0 || name.CompareTo(String("HKEY_USERS")) == 0)
            {
                return Users();
            }
            if (name.CompareTo(String("HKCC")) == 0 || name.CompareTo(String("HKEY_CURRENT_CONFIG")) == 0)
            {
                return CurrentConfig();
            }
            Runtime::ThrowHelper::Throw<Runtime::ArgumentException>(String("Unknown registry base key: ") + name,
                                             String("name"));
        }

    private:
        /// <summary>提供 <c>Root</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="handle">其类型与用途由方法签名决定。</param>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Memory::SharedPointer<RegistryKey> Root(HKEY handle, const char* name)
        {
            return Memory::MakeShared<RegistryKey>(handle, false, String(name));
        }
    };

}  // namespace ASL::Microsoft::Win32

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_PLATFORM_BINDINGS
