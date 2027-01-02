#pragma once

#include "../../Runtime/ThrowHelper.h"

// ============================================================================
//  ASL/OSLibrary/Windows/Registry.h
//  Windows 注册表薄封装
//
//  公开接口只暴露 ASL 类型；键句柄由 UniqueRegistryKey 管理，字符串统一走
//  UTF-8 <-> UTF-16 桥接。查询失败返回 false，创建/写入失败抛 Win32Exception。
// ============================================================================

#include "Internal/Api.h"
#include "Error.h"
#include "Handles.h"
#include "../../Collections/List.h"

#include <vector>

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API

namespace ASL::OSLibrary::Windows
{
    /// <summary>注册表根键。</summary>
    enum class RegistryHive : UInt32
    {
        /// <summary>枚举值 <c>ClassesRoot</c>。</summary>
        ClassesRoot = 0,
        /// <summary>枚举值 <c>CurrentUser</c>。</summary>
        CurrentUser = 1,
        /// <summary>枚举值 <c>LocalMachine</c>。</summary>
        LocalMachine = 2,
        /// <summary>枚举值 <c>Users</c>。</summary>
        Users = 3,
        /// <summary>枚举值 <c>CurrentConfig</c>。</summary>
        CurrentConfig = 4,
    };

    /// <summary>注册表键访问权限。</summary>
    enum class RegistryAccess : UInt32
    {
        /// <summary>枚举值 <c>Read</c>。</summary>
        Read = 0x20019u,
        /// <summary>枚举值 <c>ReadWrite</c>。</summary>
        ReadWrite = 0x2001Fu,
    };

    /// <summary>注册表值类型（与 Win32 REG_* 对齐）。</summary>
    enum class RegistryValueType : UInt32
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
        /// <summary>枚举值 <c>QWord</c>。</summary>
        QWord = REG_QWORD,
        /// <summary>枚举值 <c>MultiString</c>。</summary>
        MultiString = REG_MULTI_SZ,
        /// <summary>枚举值 <c>Unknown</c>。</summary>
        Unknown = 0xFFFFFFFFu,
    };

    /// <summary>只读或可写的注册表键。</summary>
    class RegistryKey final
    {
    private:
        UniqueRegistryKey handle;

        [[nodiscard]] static HKEY Root(RegistryHive hive) noexcept
        {
            switch (hive)
            {
            case RegistryHive::ClassesRoot:   return HKEY_CLASSES_ROOT;
            case RegistryHive::CurrentUser:   return HKEY_CURRENT_USER;
            case RegistryHive::LocalMachine:  return HKEY_LOCAL_MACHINE;
            case RegistryHive::Users:         return HKEY_USERS;
            case RegistryHive::CurrentConfig: return HKEY_CURRENT_CONFIG;
            }
            return nullptr;
        }

        explicit RegistryKey(HKEY value) noexcept
            : handle(reinterpret_cast<NativeHandle>(value))
        {}

        [[nodiscard]] static HKEY Native(const RegistryKey& key) noexcept
        {
            return static_cast<HKEY>(key.handle.Get());
        }

    public:
        /// <summary>构造空键。</summary>
        RegistryKey() noexcept = default;

        /// <summary>构造 <c>RegistryKey</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const RegistryKey&amp;</c>。</param>
        RegistryKey(const RegistryKey&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const RegistryKey&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        RegistryKey& operator=(const RegistryKey&) = delete;
        /// <summary>构造 <c>RegistryKey</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>RegistryKey&amp;&amp;</c>。</param>
        RegistryKey(RegistryKey&&) noexcept = default;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>RegistryKey&amp;&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        RegistryKey& operator=(RegistryKey&&) noexcept = default;

        /// <summary>是否持有有效键。</summary>
        [[nodiscard]] bool IsValid() const noexcept { return handle.IsValid(); }
        /// <summary>是否持有有效键。</summary>
        explicit operator bool() const noexcept { return IsValid(); }

        /// <summary>打开根键下的子键；失败返回空对象。</summary>
        [[nodiscard]] static RegistryKey TryOpen(RegistryHive hive, const String& subKey,
                                                  RegistryAccess access = RegistryAccess::Read) noexcept
        {
            HKEY opened = nullptr;
            const std::wstring path = Internal::Widen(subKey);
            const LONG status = ::RegOpenKeyExW(Root(hive), path.c_str(), 0,
                                                static_cast<REGSAM>(access), &opened);
            return status == ERROR_SUCCESS ? RegistryKey(opened) : RegistryKey();
        }

        /// <summary>打开根键下的子键；失败抛 Win32Exception。</summary>
        [[nodiscard]] static RegistryKey Open(RegistryHive hive, const String& subKey,
                                              RegistryAccess access = RegistryAccess::Read)
        {
            RegistryKey result = TryOpen(hive, subKey, access);
            if (!result.IsValid())
            {
                Runtime::ThrowHelper::Throw<Win32Exception>("RegOpenKeyEx", static_cast<UInt32>(::GetLastError()));
            }
            return result;
        }

        /// <summary>尝试创建或打开根键下的子键；权限不足时返回空对象。</summary>
        [[nodiscard]] static RegistryKey TryCreate(RegistryHive hive, const String& subKey,
                                                   RegistryAccess access = RegistryAccess::ReadWrite) noexcept
        {
            HKEY created = nullptr;
            DWORD disposition = 0;
            const std::wstring path = Internal::Widen(subKey);
            const LONG status = ::RegCreateKeyExW(Root(hive), path.c_str(), 0, nullptr,
                                                  REG_OPTION_NON_VOLATILE,
                                                  static_cast<REGSAM>(access), nullptr,
                                                  &created, &disposition);
            return status == ERROR_SUCCESS ? RegistryKey(created) : RegistryKey();
        }

        /// <summary>创建或打开根键下的子键。</summary>
        [[nodiscard]] static RegistryKey Create(RegistryHive hive, const String& subKey,
                                                RegistryAccess access = RegistryAccess::ReadWrite)
        {
            RegistryKey result = TryCreate(hive, subKey, access);
            if (!result.IsValid())
            {
                Runtime::ThrowHelper::Throw<Win32Exception>("RegCreateKeyEx", static_cast<UInt32>(::GetLastError()));
            }
            return result;
        }

        /// <summary>删除根键下的空子键。</summary>
        [[nodiscard]] static bool Delete(RegistryHive hive, const String& subKey) noexcept
        {
            const std::wstring path = Internal::Widen(subKey);
            return ::RegDeleteKeyW(Root(hive), path.c_str()) == ERROR_SUCCESS;
        }

        /// <summary>读取字符串值。</summary>
        [[nodiscard]] bool TryGetString(const String& valueName, String& result) const
        {
            if (!IsValid()) { return false; }
            const std::wstring name = Internal::Widen(valueName);
            DWORD type = 0;
            DWORD bytes = 0;
            LONG status = ::RegQueryValueExW(Native(*this), name.c_str(), nullptr, &type,
                                             nullptr, &bytes);
            if (status != ERROR_SUCCESS || (type != REG_SZ && type != REG_EXPAND_SZ) ||
                bytes < sizeof(wchar_t))
            {
                return false;
            }
            Collections::List<wchar_t> buffer;
            buffer.Resize(static_cast<SizeType>((bytes + sizeof(wchar_t) - 1) / sizeof(wchar_t)));
            status = ::RegQueryValueExW(Native(*this), name.c_str(), nullptr, &type,
                                        reinterpret_cast<LPBYTE>(buffer.Data()), &bytes);
            if (status != ERROR_SUCCESS) { return false; }
            const SizeType length = bytes / sizeof(wchar_t);
            result = Internal::Narrow(buffer.Data(), static_cast<int>(length));
            return true;
        }

        /// <summary>写入字符串值；valueName 为空表示默认值。</summary>
        void SetString(const String& valueName, const String& value)
        {
            if (!IsValid()) { Runtime::ThrowHelper::Throw<Win32Exception>("RegSetValueEx", ERROR_INVALID_HANDLE); }
            const std::wstring name = Internal::Widen(valueName);
            const std::wstring text = Internal::Widen(value);
            const DWORD bytes = static_cast<DWORD>((text.size() + 1) * sizeof(wchar_t));
            const LONG status = ::RegSetValueExW(Native(*this), name.c_str(), 0, REG_SZ,
                                                  reinterpret_cast<const BYTE*>(text.c_str()), bytes);
            if (status != ERROR_SUCCESS)
            {
                Runtime::ThrowHelper::Throw<Win32Exception>("RegSetValueEx", static_cast<UInt32>(status));
            }
        }

        /// <summary>读取 32 位整数值。</summary>
        [[nodiscard]] bool TryGetUInt32(const String& valueName, UInt32& result) const noexcept
        {
            if (!IsValid()) { return false; }
            const std::wstring name = Internal::Widen(valueName);
            DWORD type = 0;
            DWORD bytes = sizeof(DWORD);
            DWORD value = 0;
            const LONG status = ::RegQueryValueExW(Native(*this), name.c_str(), nullptr, &type,
                                                   reinterpret_cast<LPBYTE>(&value), &bytes);
            if (status != ERROR_SUCCESS || type != REG_DWORD || bytes != sizeof(DWORD))
            {
                return false;
            }
            result = static_cast<UInt32>(value);
            return true;
        }

        /// <summary>写入 32 位整数值。</summary>
        void SetUInt32(const String& valueName, UInt32 value)
        {
            if (!IsValid()) { Runtime::ThrowHelper::Throw<Win32Exception>("RegSetValueEx", ERROR_INVALID_HANDLE); }
            const std::wstring name = Internal::Widen(valueName);
            const DWORD raw = static_cast<DWORD>(value);
            const LONG status = ::RegSetValueExW(Native(*this), name.c_str(), 0, REG_DWORD,
                                                  reinterpret_cast<const BYTE*>(&raw), sizeof(raw));
            if (status != ERROR_SUCCESS)
            {
                Runtime::ThrowHelper::Throw<Win32Exception>("RegSetValueEx", static_cast<UInt32>(status));
            }
        }

        /// <summary>删除值；不存在时返回 false。</summary>
        [[nodiscard]] bool DeleteValue(const String& valueName) noexcept
        {
            if (!IsValid()) { return false; }
            const std::wstring name = Internal::Widen(valueName);
            return ::RegDeleteValueW(Native(*this), name.c_str()) == ERROR_SUCCESS;
        }

        /// <summary>删除子键；只适用于空子键。</summary>
        [[nodiscard]] bool DeleteSubKey(const String& subKey) noexcept
        {
            if (!IsValid()) { return false; }
            const std::wstring name = Internal::Widen(subKey);
            return ::RegDeleteKeyW(Native(*this), name.c_str()) == ERROR_SUCCESS;
        }

        /// <summary>本键直接包含的值个数。</summary>
        /// <returns>值个数；键无效时为 0。</returns>
        [[nodiscard]] UInt32 ValueCount() const noexcept
        {
            DWORD values = 0;
            if (!IsValid() ||
                ::RegQueryInfoKeyW(Native(*this), nullptr, nullptr, nullptr, nullptr,
                                   nullptr, nullptr, &values, nullptr, nullptr, nullptr,
                                   nullptr) != ERROR_SUCCESS)
            {
                return 0;
            }
            return static_cast<UInt32>(values);
        }

        /// <summary>按索引取值名（RegEnumValue 顺序）。</summary>
        /// <param name="index">值下标。</param>
        /// <param name="name">输出值名；默认值输出空串。</param>
        /// <returns>下标有效时 true。</returns>
        [[nodiscard]] bool ValueNameAt(UInt32 index, String& name) const
        {
            if (!IsValid()) { return false; }
            std::vector<wchar_t> buffer(512, L'\0');
            DWORD length = static_cast<DWORD>(buffer.size());
            const LONG status = ::RegEnumValueW(Native(*this), static_cast<DWORD>(index),
                                                buffer.data(), &length, nullptr, nullptr,
                                                nullptr, nullptr);
            if (status != ERROR_SUCCESS) { return false; }
            name = Internal::Narrow(buffer.data(), static_cast<int>(length));
            return true;
        }

        /// <summary>本键直接包含的子键个数。</summary>
        /// <returns>子键个数；键无效时为 0。</returns>
        [[nodiscard]] UInt32 SubKeyCount() const noexcept
        {
            DWORD subKeys = 0;
            if (!IsValid() ||
                ::RegQueryInfoKeyW(Native(*this), nullptr, nullptr, nullptr, &subKeys,
                                   nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
                                   nullptr) != ERROR_SUCCESS)
            {
                return 0;
            }
            return static_cast<UInt32>(subKeys);
        }

        /// <summary>按索引取子键名（RegEnumKeyEx 顺序）。</summary>
        /// <param name="index">子键下标。</param>
        /// <param name="name">输出子键名。</param>
        /// <returns>下标有效时 true。</returns>
        [[nodiscard]] bool SubKeyNameAt(UInt32 index, String& name) const
        {
            if (!IsValid()) { return false; }
            std::vector<wchar_t> buffer(512, L'\0');
            DWORD length = static_cast<DWORD>(buffer.size());
            const LONG status = ::RegEnumKeyExW(Native(*this), static_cast<DWORD>(index),
                                                buffer.data(), &length, nullptr, nullptr,
                                                nullptr, nullptr);
            if (status != ERROR_SUCCESS) { return false; }
            name = Internal::Narrow(buffer.data(), static_cast<int>(length));
            return true;
        }

        /// <summary>查询值类型（不读取数据）。</summary>
        /// <param name="valueName">值名。</param>
        /// <param name="type">输出类型；未识别类型为 Unknown。</param>
        /// <returns>值存在时 true。</returns>
        [[nodiscard]] bool TryGetType(const String& valueName, RegistryValueType& type) const noexcept
        {
            if (!IsValid()) { return false; }
            const std::wstring name = Internal::Widen(valueName);
            DWORD native = 0;
            const LONG status = ::RegQueryValueExW(Native(*this), name.c_str(), nullptr,
                                                   &native, nullptr, nullptr);
            if (status != ERROR_SUCCESS) { return false; }
            switch (native)
            {
            case REG_NONE:        type = RegistryValueType::None; break;
            case REG_SZ:          type = RegistryValueType::String; break;
            case REG_EXPAND_SZ:   type = RegistryValueType::ExpandString; break;
            case REG_BINARY:      type = RegistryValueType::Binary; break;
            case REG_DWORD:       type = RegistryValueType::DWord; break;
            case REG_QWORD:       type = RegistryValueType::QWord; break;
            case REG_MULTI_SZ:    type = RegistryValueType::MultiString; break;
            default:              type = RegistryValueType::Unknown; break;
            }
            return true;
        }

        /// <summary>读取 64 位整数值。</summary>
        /// <param name="valueName">值名。</param>
        /// <param name="result">输出数值。</param>
        /// <returns>类型与长度匹配时 true。</returns>
        [[nodiscard]] bool TryGetQWord(const String& valueName, UInt64& result) const noexcept
        {
            if (!IsValid()) { return false; }
            const std::wstring name = Internal::Widen(valueName);
            DWORD type = 0;
            DWORD bytes = sizeof(ULONGLONG);
            ULONGLONG value = 0;
            const LONG status = ::RegQueryValueExW(Native(*this), name.c_str(), nullptr, &type,
                                                   reinterpret_cast<LPBYTE>(&value), &bytes);
            if (status != ERROR_SUCCESS || type != REG_QWORD || bytes != sizeof(ULONGLONG))
            {
                return false;
            }
            result = static_cast<UInt64>(value);
            return true;
        }

        /// <summary>写入 64 位整数值。</summary>
        /// <param name="valueName">值名。</param>
        /// <param name="value">数值。</param>
        void SetQWord(const String& valueName, UInt64 value)
        {
            if (!IsValid()) { Runtime::ThrowHelper::Throw<Win32Exception>("RegSetValueEx", ERROR_INVALID_HANDLE); }
            const std::wstring name = Internal::Widen(valueName);
            const ULONGLONG raw = static_cast<ULONGLONG>(value);
            const LONG status = ::RegSetValueExW(Native(*this), name.c_str(), 0, REG_QWORD,
                                                 reinterpret_cast<const BYTE*>(&raw), sizeof(raw));
            if (status != ERROR_SUCCESS)
            {
                Runtime::ThrowHelper::Throw<Win32Exception>("RegSetValueEx", static_cast<UInt32>(status));
            }
        }

        /// <summary>读取二进制值。</summary>
        /// <param name="valueName">值名。</param>
        /// <param name="result">输出字节序列。</param>
        /// <returns>值为 REG_BINARY 时 true。</returns>
        [[nodiscard]] bool TryGetBinary(const String& valueName, std::vector<UInt8>& result) const
        {
            if (!IsValid()) { return false; }
            const std::wstring name = Internal::Widen(valueName);
            DWORD type = 0;
            DWORD bytes = 0;
            LONG status = ::RegQueryValueExW(Native(*this), name.c_str(), nullptr, &type,
                                             nullptr, &bytes);
            if (status != ERROR_SUCCESS || type != REG_BINARY) { return false; }
            std::vector<UInt8> buffer(bytes, 0);
            status = ::RegQueryValueExW(Native(*this), name.c_str(), nullptr, &type,
                                        buffer.data(), &bytes);
            if (status != ERROR_SUCCESS) { return false; }
            buffer.resize(bytes);
            result = std::move(buffer);
            return true;
        }

        /// <summary>写入二进制值。</summary>
        /// <param name="valueName">值名。</param>
        /// <param name="data">字节指针；空序列可传 nullptr。</param>
        /// <param name="size">字节数。</param>
        void SetBinary(const String& valueName, const UInt8* data, SizeType size)
        {
            if (!IsValid()) { Runtime::ThrowHelper::Throw<Win32Exception>("RegSetValueEx", ERROR_INVALID_HANDLE); }
            const std::wstring name = Internal::Widen(valueName);
            const DWORD bytes = static_cast<DWORD>(size);
            const LONG status = ::RegSetValueExW(Native(*this), name.c_str(), 0, REG_BINARY,
                                                 data, bytes);
            if (status != ERROR_SUCCESS)
            {
                Runtime::ThrowHelper::Throw<Win32Exception>("RegSetValueEx", static_cast<UInt32>(status));
            }
        }

        /// <summary>读取多字符串值（REG_MULTI_SZ）。</summary>
        /// <param name="valueName">值名。</param>
        /// <param name="result">输出字符串列表。</param>
        /// <returns>类型匹配时 true。</returns>
        [[nodiscard]] bool TryGetMultiString(const String& valueName,
                                             std::vector<String>& result) const
        {
            if (!IsValid()) { return false; }
            const std::wstring name = Internal::Widen(valueName);
            DWORD type = 0;
            DWORD bytes = 0;
            LONG status = ::RegQueryValueExW(Native(*this), name.c_str(), nullptr, &type,
                                             nullptr, &bytes);
            if (status != ERROR_SUCCESS || type != REG_MULTI_SZ || bytes < sizeof(wchar_t))
            {
                return false;
            }
            std::vector<wchar_t> buffer(bytes / sizeof(wchar_t) + 1, L'\0');
            status = ::RegQueryValueExW(Native(*this), name.c_str(), nullptr, &type,
                                        reinterpret_cast<LPBYTE>(buffer.data()), &bytes);
            if (status != ERROR_SUCCESS) { return false; }
            std::vector<String> values;
            SizeType start = 0;
            const SizeType total = bytes / sizeof(wchar_t);
            for (SizeType i = 0; i < total; ++i)
            {
                if (buffer[i] != L'\0') { continue; }
                if (i == start) { break; }   // 双 NUL 结束
                values.push_back(
                    Internal::Narrow(buffer.data() + start, static_cast<int>(i - start)));
                start = i + 1;
            }
            result = std::move(values);
            return true;
        }

        /// <summary>写入多字符串值（REG_MULTI_SZ）。</summary>
        /// <param name="valueName">值名。</param>
        /// <param name="values">字符串列表。</param>
        void SetMultiString(const String& valueName, const std::vector<String>& values)
        {
            if (!IsValid()) { Runtime::ThrowHelper::Throw<Win32Exception>("RegSetValueEx", ERROR_INVALID_HANDLE); }
            const std::wstring name = Internal::Widen(valueName);
            std::wstring packed;
            for (const String& value : values)
            {
                packed += Internal::Widen(value);
                packed.push_back(L'\0');
            }
            packed.push_back(L'\0');
            const DWORD bytes = static_cast<DWORD>(packed.size() * sizeof(wchar_t));
            const LONG status = ::RegSetValueExW(Native(*this), name.c_str(), 0, REG_MULTI_SZ,
                                                 reinterpret_cast<const BYTE*>(packed.data()),
                                                 bytes);
            if (status != ERROR_SUCCESS)
            {
                Runtime::ThrowHelper::Throw<Win32Exception>("RegSetValueEx", static_cast<UInt32>(status));
            }
        }
    };

    /// <summary>注册表静态门面。</summary>
    class Registry final
    {
    public:
        /// <summary>构造 <c>Registry</c>：按参数初始化实例。</summary>
        Registry() = delete;

        /// <summary>函数 <c>CurrentUser</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static RegistryKey CurrentUser() noexcept
        {
            return RegistryKey::TryOpen(RegistryHive::CurrentUser, String(), RegistryAccess::Read);
        }

        /// <summary>函数 <c>LocalMachine</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static RegistryKey LocalMachine() noexcept
        {
            return RegistryKey::TryOpen(RegistryHive::LocalMachine, String(), RegistryAccess::Read);
        }

        /// <summary>函数 <c>Delete</c>：按参数完成对应操作。</summary>
        /// <param name="hive">输入参数 <c>hive</c>。</param>
        /// <param name="subKey">输入参数 <c>subKey</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool Delete(RegistryHive hive, const String& subKey) noexcept
        {
            return RegistryKey::Delete(hive, subKey);
        }

        /// <summary>函数 <c>Open</c>：按参数完成对应操作。</summary>
        /// <param name="hive">输入参数 <c>hive</c>。</param>
        /// <param name="subKey">输入参数 <c>subKey</c>。</param>
        /// <param name="access">输入参数 <c>access</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static RegistryKey Open(RegistryHive hive, const String& subKey,
                                              RegistryAccess access = RegistryAccess::Read) noexcept
        {
            return RegistryKey::TryOpen(hive, subKey, access);
        }
    };
}  // namespace ASL::OSLibrary::Windows

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
