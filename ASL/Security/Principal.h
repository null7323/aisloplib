#pragma once

// ============================================================================
//  ASL/Security/Principal.h
//  身份与角色（对应 System.Security.Principal）
//
//  内容
//  --------------------------------------------------------------------------
//    Security::SecurityException
//    Security::Principal::IIdentity / IPrincipal        身份与主体契约
//    Security::Principal::GenericIdentity / GenericPrincipal
//    Security::Principal::WindowsIdentity / WindowsPrincipal（仅 Windows）
//    Security::Principal::WindowsImpersonationContext   （仅 Windows）
//    Security::Principal::WindowsBuiltInRole
//
//  说明
//  --------------------------------------------------------------------------
//  * Windows 部分由 ASL_ENABLE_PLATFORM_BINDINGS 控制；关闭后这些类型不出现，
//    只保留与平台无关的 Generic 实现。
//  * WindowsIdentity 直接持有进程令牌（OpenProcessToken + DuplicateTokenEx），
//    Impersonate() 返回的上下文析构时自动 Undo（RevertToSelf）。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Utility.h"
#include "../Core/Features.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Memory/Allocator.h"
#include "../Memory/Pointer.h"

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_PLATFORM_BINDINGS
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
    #include "../Internal/WindowsAnsiMapping.h"
#endif

namespace ASL::Security
{
    /// <summary>类型 <c>SecurityException</c>：职责与用法见下列公开成员。</summary>
    class SecurityException : public Runtime::SystemException
    {
    public:
        /// <summary>提供 <c>SecurityException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SecurityException() noexcept : Runtime::SystemException(String("Security error")) {}
        /// <summary>提供 <c>SecurityException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit SecurityException(String text) noexcept : Runtime::SystemException(std::move(text)) {}
    };

    namespace Principal
    {
        // ====================================================================
        //  契约
        // ====================================================================
        /// <summary>类型 <c>IIdentity</c>：职责与用法见下列公开成员。</summary>
        class IIdentity
        {
        public:
            /// <summary>提供 <c>~IIdentity</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            virtual ~IIdentity() = default;

            /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] virtual String Name() const = 0;
            /// <summary>提供 <c>AuthenticationType</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] virtual String AuthenticationType() const = 0;
            /// <summary>判断 <c>IsAuthenticated</c> 描述的条件是否成立。</summary>
            /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
            [[nodiscard]] virtual bool IsAuthenticated() const = 0;
        };

        /// <summary>类型 <c>IPrincipal</c>：职责与用法见下列公开成员。</summary>
        class IPrincipal
        {
        public:
            /// <summary>提供 <c>~IPrincipal</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            virtual ~IPrincipal() = default;

            /// <summary>提供 <c>Identity</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] virtual Memory::SharedPointer<IIdentity> Identity() const = 0;
            /// <summary>判断 <c>IsInRole</c> 描述的条件是否成立。</summary>
            /// <param name="role">其类型与用途由方法签名决定。</param>
            /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
            [[nodiscard]] virtual bool IsInRole(const String& role) const = 0;
        };

        // ====================================================================
        //  GenericIdentity / GenericPrincipal
        // ====================================================================
        /// <summary>类型 <c>GenericIdentity</c>：职责与用法见下列公开成员。</summary>
        class GenericIdentity : public IIdentity
        {
        public:
            /// <summary>提供 <c>GenericIdentity</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="name">名称标识。</param>
            /// <param name="authenticationType">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            GenericIdentity(String name, String authenticationType = String("Generic"))
                : identityName(std::move(name))
                , authenticationTypeName(std::move(authenticationType))
            {}

            /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] String Name() const override { return identityName; }

            /// <summary>提供 <c>AuthenticationType</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] String AuthenticationType() const override
            {
                return authenticationTypeName;
            }

            /// <summary>判断 <c>IsAuthenticated</c> 描述的条件是否成立。</summary>
            /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
            [[nodiscard]] bool IsAuthenticated() const override
            {
                return !identityName.IsEmpty();
            }

            /// <summary>设置 <c>SetName</c> 对应的值；校验与副作用见实现。</summary>
            /// <param name="value">要写入、比较或匹配的值。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void SetName(const String& value) { identityName = value; }
            /// <summary>设置 <c>SetAuthenticationType</c> 对应的值；校验与副作用见实现。</summary>
            /// <param name="value">要写入、比较或匹配的值。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void SetAuthenticationType(const String& value) { authenticationTypeName = value; }

        private:
            /// <summary>保存 <c>identityName</c> 的状态；类型与取值范围见声明。</summary>
            String identityName;
            /// <summary>保存 <c>authenticationTypeName</c> 的状态；类型与取值范围见声明。</summary>
            String authenticationTypeName;
        };

        /// <summary>类型 <c>GenericPrincipal</c>：职责与用法见下列公开成员。</summary>
        class GenericPrincipal : public IPrincipal
        {
        public:
            /// <summary>构造 <c>GenericPrincipal</c>：按参数初始化实例。</summary>
            /// <param name="identityValue">输入参数 <c>identityValue</c>。</param>
            /// <param name="roleList">输入参数 <c>roleList</c>。</param>
            explicit GenericPrincipal(Memory::SharedPointer<IIdentity> identityValue,
                                      Collections::List<String> roleList = Collections::List<String>())
                : identityPointer(std::move(identityValue))
                , roles(std::move(roleList))
            {}

            /// <summary>提供 <c>Identity</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] Memory::SharedPointer<IIdentity> Identity() const override
            {
                return identityPointer;
            }

            /// <summary>判断 <c>IsInRole</c> 描述的条件是否成立。</summary>
            /// <param name="role">其类型与用途由方法签名决定。</param>
            /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
            [[nodiscard]] bool IsInRole(const String& role) const override
            {
                for (SizeType i = 0; i < roles.Count(); ++i)
                {
                    if (roles[i].CompareTo(role) == 0)
                    {
                        return true;
                    }
                }
                return false;
            }

            /// <summary>提供 <c>Roles</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] const Collections::List<String>& Roles() const noexcept { return roles; }

            /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
            /// <param name="role">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void AddRole(const String& role) { roles.PushBack(role); }
            /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void ClearRoles() { roles.Clear(); }

        private:
            /// <summary>保存 <c>identityPointer</c> 的状态；类型与取值范围见声明。</summary>
            Memory::SharedPointer<IIdentity> identityPointer;
            /// <summary>保存 <c>roles</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<String> roles;
        };

        // ====================================================================
        //  Windows 平台绑定
        // ====================================================================
        /// <summary>类型 <c>WindowsBuiltInRole</c>：职责与用法见下列公开成员。</summary>
        enum class WindowsBuiltInRole : Int32
        {
            /// <summary>枚举值 <c>User</c>。</summary>
            User = 1,
            /// <summary>枚举值 <c>Administrator</c>。</summary>
            Administrator = 2,
            /// <summary>枚举值 <c>Guest</c>。</summary>
            Guest = 3,
            /// <summary>枚举值 <c>PowerUser</c>。</summary>
            PowerUser = 4,
            /// <summary>枚举值 <c>AccountOperator</c>。</summary>
            AccountOperator = 5,
            /// <summary>枚举值 <c>SystemOperator</c>。</summary>
            SystemOperator = 6,
            /// <summary>枚举值 <c>PrintOperator</c>。</summary>
            PrintOperator = 7,
            /// <summary>枚举值 <c>BackupOperator</c>。</summary>
            BackupOperator = 8,
            /// <summary>枚举值 <c>Replicator</c>。</summary>
            Replicator = 9
        };

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_PLATFORM_BINDINGS

        class WindowsIdentity;

        /// <summary>模拟上下文：析构即撤销（对应 WindowsImpersonationContext.IDisposable）</summary>
        class WindowsImpersonationContext
        {
            /// <summary>字段 <c>WindowsIdentity</c>：保存所属类型的状态。</summary>
            friend class WindowsIdentity;

        public:
            /// <summary>提供 <c>WindowsImpersonationContext</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            WindowsImpersonationContext() = default;
            /// <summary>提供 <c>~WindowsImpersonationContext</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            ~WindowsImpersonationContext() { Undo(); }

            /// <summary>函数 <c>WindowsImpersonationContext</c>：按参数完成对应操作。</summary>
            /// <param name="arg1">输入参数 <c>const WindowsImpersonationContext&amp;</c>。</param>
            /// <returns>操作结果。</returns>
            WindowsImpersonationContext(const WindowsImpersonationContext&) = delete;
            /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
            WindowsImpersonationContext& operator=(const WindowsImpersonationContext&) = delete;

            /// <summary>提供 <c>WindowsImpersonationContext</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="other">参与比较或合并的另一个对象。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            WindowsImpersonationContext(WindowsImpersonationContext&& other) noexcept
                : undone(other.undone)
            {
                other.undone = true;
            }

            /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
            /// <param name="other">输入参数 <c>other</c>。</param>
            /// <returns>操作结果。</returns>
            WindowsImpersonationContext& operator=(WindowsImpersonationContext&& other) noexcept
            {
                if (this != &other)
                {
                    Undo();
                    undone = other.undone;
                    other.undone = true;
                }
                return *this;
            }

            /// <summary>提供 <c>Undo</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void Undo()
            {
                if (undone)
                {
                    return;
                }
                ::RevertToSelf();
                undone = true;
            }

            /// <summary>判断 <c>IsUndone</c> 描述的条件是否成立。</summary>
            /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
            [[nodiscard]] bool IsUndone() const noexcept { return undone; }

        private:
            /// <summary>保存 <c>undone</c> 的状态；类型与取值范围见声明。</summary>
            bool undone = false;
        };

        /// <summary>类型 <c>WindowsIdentity</c>：职责与用法见下列公开成员。</summary>
        class WindowsIdentity : public IIdentity
        {
        public:
            /// <summary>提供 <c>WindowsIdentity</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            WindowsIdentity() = default;

            /// <summary>提供 <c>~WindowsIdentity</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            ~WindowsIdentity() override
            {
                if (tokenHandle != nullptr)
                {
                    ::CloseHandle(tokenHandle);
                    tokenHandle = nullptr;
                }
            }

            /// <summary>构造 <c>WindowsIdentity</c>：按参数初始化实例。</summary>
            /// <param name="arg1">输入参数 <c>const WindowsIdentity&amp;</c>。</param>
            WindowsIdentity(const WindowsIdentity&) = delete;
            /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
            WindowsIdentity& operator=(const WindowsIdentity&) = delete;

            /// <summary>当前进程令牌</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] static Memory::SharedPointer<WindowsIdentity> GetCurrent()
            {
                HANDLE token = nullptr;
                if (!::OpenProcessToken(::GetCurrentProcess(), TOKEN_QUERY | TOKEN_DUPLICATE, &token))
                {
                    Runtime::ThrowHelper::Throw<SecurityException>(String("OpenProcessToken failed."));
                }
                Memory::SharedPointer<WindowsIdentity> identity = Memory::MakeShared<WindowsIdentity>();
                identity->tokenHandle = token;
                identity->Refresh();
                return identity;
            }

            /// <summary>匿名令牌（不打开进程令牌，仅用于表示"未认证"）</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] static Memory::SharedPointer<WindowsIdentity> GetAnonymous()
            {
                Memory::SharedPointer<WindowsIdentity> identity = Memory::MakeShared<WindowsIdentity>();
                identity->Refresh();
                return identity;
            }

            /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] String Name() const override { return userName; }

            /// <summary>提供 <c>AuthenticationType</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] String AuthenticationType() const override
            {
                return tokenHandle != nullptr ? String("NTLM") : String();
            }

            /// <summary>判断 <c>IsAuthenticated</c> 描述的条件是否成立。</summary>
            /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
            [[nodiscard]] bool IsAuthenticated() const override
            {
                return tokenHandle != nullptr && !userName.IsEmpty();
            }

            /// <summary>提供 <c>Token</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
            [[nodiscard]] void* Token() const noexcept { return tokenHandle; }

            /// <summary>是否属于某个内建角色</summary>
            /// <param name="role">其类型与用途由方法签名决定。</param>
            /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
            [[nodiscard]] bool IsInRole(WindowsBuiltInRole role) const
            {
                if (tokenHandle == nullptr)
                {
                    return false;
                }
                WELL_KNOWN_SID_TYPE sidType = WinBuiltinUsersSid;
                switch (role)
                {
                case WindowsBuiltInRole::User:            sidType = WinBuiltinUsersSid; break;
                case WindowsBuiltInRole::Administrator:   sidType = WinBuiltinAdministratorsSid; break;
                case WindowsBuiltInRole::Guest:           sidType = WinBuiltinGuestsSid; break;
                case WindowsBuiltInRole::PowerUser:       sidType = WinBuiltinPowerUsersSid; break;
                case WindowsBuiltInRole::AccountOperator: sidType = WinBuiltinAccountOperatorsSid; break;
                case WindowsBuiltInRole::SystemOperator:  sidType = WinBuiltinSystemOperatorsSid; break;
                case WindowsBuiltInRole::PrintOperator:   sidType = WinBuiltinPrintOperatorsSid; break;
                case WindowsBuiltInRole::BackupOperator:  sidType = WinBuiltinBackupOperatorsSid; break;
                case WindowsBuiltInRole::Replicator:      sidType = WinBuiltinReplicatorSid; break;
                }

                BYTE buffer[SECURITY_MAX_SID_SIZE];
                DWORD size = SECURITY_MAX_SID_SIZE;
                if (!::CreateWellKnownSid(sidType, nullptr, buffer, &size))
                {
                    return false;
                }
                BOOL isMember = 0;
                if (!::CheckTokenMembership(tokenHandle, buffer, &isMember))
                {
                    return false;
                }
                return isMember != 0;
            }

            /// <summary>模拟该身份；失败抛 SecurityException</summary>
            /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
            [[nodiscard]] Memory::SharedPointer<WindowsImpersonationContext> Impersonate() const
            {
                if (tokenHandle == nullptr)
                {
                    Runtime::ThrowHelper::Throw<SecurityException>(String("Cannot impersonate without a token."));
                }
                HANDLE duplicate = nullptr;
                if (!::DuplicateTokenEx(tokenHandle, TOKEN_ALL_ACCESS, nullptr, SecurityImpersonation,
                                        TokenImpersonation, &duplicate))
                {
                    Runtime::ThrowHelper::Throw<SecurityException>(String("DuplicateTokenEx failed."));
                }
                if (!::ImpersonateLoggedOnUser(duplicate))
                {
                    ::CloseHandle(duplicate);
                    Runtime::ThrowHelper::Throw<SecurityException>(String("ImpersonateLoggedOnUser failed."));
                }
                ::CloseHandle(duplicate);
                return Memory::MakeShared<WindowsImpersonationContext>();
            }

        private:
            /// <summary>提供 <c>Refresh</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void Refresh()
            {
                userName = String();
                if (tokenHandle == nullptr)
                {
                    return;
                }

                DWORD required = 0;
                ::GetTokenInformation(tokenHandle, TokenUser, nullptr, 0, &required);
                if (required == 0)
                {
                    return;
                }
                // 走分配器的 RAII 缓冲：中途抛异常也不会漏这块内存
                Memory::ArrayOwner<Byte> bufferOwner(static_cast<SizeType>(required));
                Byte* buffer = bufferOwner.Data();
                if (buffer == nullptr ||
                    !::GetTokenInformation(tokenHandle, TokenUser, buffer, required, &required))
                {
                    return;
                }

                const TOKEN_USER* tokenUser = reinterpret_cast<const TOKEN_USER*>(buffer);
                char accountName[256] = { 0 };
                char domainName[256] = { 0 };
                DWORD accountLength = sizeof(accountName);
                DWORD domainLength = sizeof(domainName);
                SID_NAME_USE use = SidTypeUser;
                if (::LookupAccountSidA(nullptr, tokenUser->User.Sid, accountName, &accountLength,
                                        domainName, &domainLength, &use))
                {
                    if (domainName[0] != '\0')
                    {
                        userName = String(domainName) + String("\\") + String(accountName);
                    }
                    else
                    {
                        userName = String(accountName);
                    }
                }
                // bufferOwner 析构时归还
            }

            /// <summary>保存 <c>tokenHandle</c> 的状态；类型与取值范围见声明。</summary>
            HANDLE tokenHandle = nullptr;
            /// <summary>保存 <c>userName</c> 的状态；类型与取值范围见声明。</summary>
            String userName;
        };

        /// <summary>类型 <c>WindowsPrincipal</c>：职责与用法见下列公开成员。</summary>
        class WindowsPrincipal : public IPrincipal
        {
        public:
            /// <summary>提供 <c>WindowsPrincipal</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="identityValue">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            explicit WindowsPrincipal(Memory::SharedPointer<WindowsIdentity> identityValue)
                : windowsIdentity(std::move(identityValue))
            {}

            /// <summary>提供 <c>Identity</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] Memory::SharedPointer<IIdentity> Identity() const override
            {
                return windowsIdentity;
            }

            /// <summary>判断 <c>IsInRole</c> 描述的条件是否成立。</summary>
            /// <param name="role">其类型与用途由方法签名决定。</param>
            /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
            [[nodiscard]] bool IsInRole(const String& role) const override
            {
                if (role.CompareTo(String("Administrator")) == 0)
                {
                    return IsInRole(WindowsBuiltInRole::Administrator);
                }
                if (role.CompareTo(String("User")) == 0)
                {
                    return IsInRole(WindowsBuiltInRole::User);
                }
                if (role.CompareTo(String("Guest")) == 0)
                {
                    return IsInRole(WindowsBuiltInRole::Guest);
                }
                return false;
            }

            /// <summary>判断 <c>IsInRole</c> 描述的条件是否成立。</summary>
            /// <param name="role">其类型与用途由方法签名决定。</param>
            /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
            [[nodiscard]] bool IsInRole(WindowsBuiltInRole role) const
            {
                return windowsIdentity != nullptr && windowsIdentity->IsInRole(role);
            }

            /// <summary>提供 <c>WindowsIdentityValue</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] Memory::SharedPointer<WindowsIdentity> WindowsIdentityValue() const
            {
                return windowsIdentity;
            }

        private:
            /// <summary>保存 <c>windowsIdentity</c> 的状态；类型与取值范围见声明。</summary>
            Memory::SharedPointer<WindowsIdentity> windowsIdentity;
        };

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_PLATFORM_BINDINGS
    }  // namespace Principal
}  // namespace ASL::Security
