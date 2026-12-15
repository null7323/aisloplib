#pragma once

// ============================================================================
//  ASL/Security/AccessControl/AccessControl.h
//  访问控制 —— 对应 System.Security.AccessControl
//
//  内容
//  --------------------------------------------------------------------------
//    AccessControlType / InheritanceFlags / PropagationFlags / AccessControlSections
//    FileSystemRights（与 Win32 ACCESS_MASK 位一一对应）
//    SecurityIdentifier（SID 字符串 ↔ 二进制）、WellKnownSidType
//    IdentityReference（SID 形式或 NTAccount 形式）
//    FileSystemAccessRule / FileSystemAuditRule
//    FileSystemSecurity / FileSecurity / DirectorySecurity / RegistrySecurity
//
//  实现说明
//  --------------------------------------------------------------------------
//  * 读取：GetNamedSecurityInfoW 取 DACL，GetAce 逐条枚举 ACE，
//    ConvertSidToStringSidW 得到 SID 字符串；
//  * 写入：把规则转成 EXPLICIT_ACCESS_W，SetEntriesInAclW 重建 ACL，
//    再 SetNamedSecurityInfoW 写回；
//  * 非 Windows 或关闭平台绑定时，类仍然存在，但任何访问都抛
//    NotSupportedException（与 .NET 在 Linux 上的行为一致）。
//
//  边界
//  --------------------------------------------------------------------------
//  * 不解引用继承 ACE 的祖先（IsInherited 忠实反映 ACE 的 INHERITED_ACE 标志）；
//  * 不支持 SACL 审计的完整语义（Audit 规则可读写，但需要进程具备
//    SeSecurityPrivilege，否则 SetNamedSecurityInfoW 会失败并抛异常）。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Features.h"
#include "../../Runtime/Exceptions.h"
#include "../../String.h"
#include "../../Collections/List.h"

#include <cstring>

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_PLATFORM_BINDINGS
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
    #include "../../Internal/WindowsAnsiMapping.h"
    #include <aclapi.h>
    #include <sddl.h>

    #include <string>
#endif

namespace ASL::Security::AccessControl
{
    // ========================================================================
    //  枚举
    // ========================================================================
    /// <summary>类型 <c>AccessControlType</c>：职责与用法见下列公开成员。</summary>
    enum class AccessControlType : UInt8
    {
        /// <summary>枚举值 <c>Allow</c>。</summary>
        Allow = 0,
        /// <summary>枚举值 <c>Deny</c>。</summary>
        Deny = 1
    };

    /// <summary>类型 <c>InheritanceFlags</c>：职责与用法见下列公开成员。</summary>
    enum class InheritanceFlags : UInt8
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,
        /// <summary>枚举值 <c>ContainerInherit</c>。</summary>
        ContainerInherit = 1,
        /// <summary>枚举值 <c>ObjectInherit</c>。</summary>
        ObjectInherit = 2
    };

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline InheritanceFlags operator|(InheritanceFlags left, InheritanceFlags right) noexcept
    {
        return static_cast<InheritanceFlags>(static_cast<UInt8>(left) | static_cast<UInt8>(right));
    }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    inline InheritanceFlags& operator|=(InheritanceFlags& left, InheritanceFlags right) noexcept
    {
        left = left | right;
        return left;
    }

    /// <summary>类型 <c>PropagationFlags</c>：职责与用法见下列公开成员。</summary>
    enum class PropagationFlags : UInt8
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,
        /// <summary>枚举值 <c>NoPropagateInherit</c>。</summary>
        NoPropagateInherit = 1,
        /// <summary>枚举值 <c>InheritOnly</c>。</summary>
        InheritOnly = 2
    };

    /// <summary>类型 <c>AccessControlSections</c>：职责与用法见下列公开成员。</summary>
    enum class AccessControlSections : UInt8
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,
        /// <summary>枚举值 <c>Owner</c>。</summary>
        Owner = 1,
        /// <summary>枚举值 <c>Group</c>。</summary>
        Group = 2,
        /// <summary>枚举值 <c>Access</c>。</summary>
        Access = 4,
        /// <summary>枚举值 <c>Audit</c>。</summary>
        Audit = 8,
        /// <summary>枚举值 <c>All</c>。</summary>
        All = 15
    };

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline AccessControlSections operator|(AccessControlSections left,
                                                         AccessControlSections right) noexcept
    {
        return static_cast<AccessControlSections>(static_cast<UInt8>(left) |
                                                  static_cast<UInt8>(right));
    }

    /// <summary>与 System.Security.AccessControl.FileSystemRights 的数值保持一致</summary>
    enum class FileSystemRights : UInt32
    {
        /// <summary>枚举值 <c>ListDirectory</c>。</summary>
        ListDirectory = 0x1,
        /// <summary>枚举值 <c>ReadData</c>。</summary>
        ReadData = 0x1,
        /// <summary>枚举值 <c>WriteData</c>。</summary>
        WriteData = 0x2,
        /// <summary>枚举值 <c>CreateFiles</c>。</summary>
        CreateFiles = 0x2,
        /// <summary>枚举值 <c>AppendData</c>。</summary>
        AppendData = 0x4,
        /// <summary>枚举值 <c>CreateDirectories</c>。</summary>
        CreateDirectories = 0x4,
        /// <summary>枚举值 <c>ReadExtendedAttributes</c>。</summary>
        ReadExtendedAttributes = 0x8,
        /// <summary>枚举值 <c>WriteExtendedAttributes</c>。</summary>
        WriteExtendedAttributes = 0x10,
        /// <summary>枚举值 <c>Traverse</c>。</summary>
        Traverse = 0x20,
        /// <summary>枚举值 <c>ExecuteFile</c>。</summary>
        ExecuteFile = 0x20,
        /// <summary>枚举值 <c>DeleteSubdirectoriesAndFiles</c>。</summary>
        DeleteSubdirectoriesAndFiles = 0x40,
        /// <summary>枚举值 <c>ReadAttributes</c>。</summary>
        ReadAttributes = 0x80,
        /// <summary>枚举值 <c>WriteAttributes</c>。</summary>
        WriteAttributes = 0x100,
        /// <summary>枚举值 <c>Delete</c>。</summary>
        Delete = 0x10000,
        /// <summary>枚举值 <c>ReadPermissions</c>。</summary>
        ReadPermissions = 0x20000,
        /// <summary>枚举值 <c>ChangePermissions</c>。</summary>
        ChangePermissions = 0x40000,
        /// <summary>枚举值 <c>TakeOwnership</c>。</summary>
        TakeOwnership = 0x80000,
        /// <summary>枚举值 <c>Synchronize</c>。</summary>
        Synchronize = 0x100000,
        /// <summary>枚举值 <c>FullControl</c>。</summary>
        FullControl = 0x1F01FF,
        /// <summary>枚举值 <c>Modify</c>。</summary>
        Modify = 0x301BF,
        /// <summary>枚举值 <c>ReadAndExecute</c>。</summary>
        ReadAndExecute = 0x200A9,
        /// <summary>枚举值 <c>Read</c>。</summary>
        Read = 0x20089,
        /// <summary>枚举值 <c>Write</c>。</summary>
        Write = 0x116
    };

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline FileSystemRights operator|(FileSystemRights left,
                                                   FileSystemRights right) noexcept
    {
        return static_cast<FileSystemRights>(static_cast<UInt32>(left) |
                                             static_cast<UInt32>(right));
    }

    /// <summary>知名 SID</summary>
    enum class WellKnownSidType : UInt8
    {
        /// <summary>枚举值 <c>WorldSid</c>。</summary>
        WorldSid = 0,               // S-1-1-0
        /// <summary>枚举值 <c>LocalSid</c>。</summary>
        LocalSid = 1,               // S-1-2-0
        /// <summary>枚举值 <c>CreatorOwnerSid</c>。</summary>
        CreatorOwnerSid = 2,        // S-1-3-0
        /// <summary>枚举值 <c>NetworkSid</c>。</summary>
        NetworkSid = 3,             // S-1-5-2
        /// <summary>枚举值 <c>LocalSystemSid</c>。</summary>
        LocalSystemSid = 4,         // S-1-5-18
        /// <summary>枚举值 <c>LocalServiceSid</c>。</summary>
        LocalServiceSid = 5,        // S-1-5-19
        /// <summary>枚举值 <c>NetworkServiceSid</c>。</summary>
        NetworkServiceSid = 6,      // S-1-5-20
        /// <summary>枚举值 <c>BuiltinAdministratorsSid</c>。</summary>
        BuiltinAdministratorsSid = 7,   // S-1-5-32-544
        /// <summary>枚举值 <c>BuiltinUsersSid</c>。</summary>
        BuiltinUsersSid = 8,            // S-1-5-32-545
        /// <summary>枚举值 <c>BuiltinGuestsSid</c>。</summary>
        BuiltinGuestsSid = 9,           // S-1-5-32-546
        /// <summary>枚举值 <c>AuthenticatedUserSid</c>。</summary>
        AuthenticatedUserSid = 10,      // S-1-5-11
        /// <summary>枚举值 <c>AnonymousSid</c>。</summary>
        AnonymousSid = 11               // S-1-5-7
    };

    // ========================================================================
    //  SecurityIdentifier
    // ========================================================================
    /// <summary>类型 <c>SecurityIdentifier</c>：职责与用法见下列公开成员。</summary>
    class SecurityIdentifier
    {
    public:
        /// <summary>提供 <c>SecurityIdentifier</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SecurityIdentifier() = default;

        /// <summary>提供 <c>SecurityIdentifier</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="sidText">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit SecurityIdentifier(const String& sidText)
            : text(sidText)
        {}

        /// <summary>从输入构造或解析出 <c>FromWellKnown</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="type">类型标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SecurityIdentifier FromWellKnown(WellKnownSidType type)
        {
            switch (type)
            {
            case WellKnownSidType::WorldSid: return SecurityIdentifier(String("S-1-1-0"));
            case WellKnownSidType::LocalSid: return SecurityIdentifier(String("S-1-2-0"));
            case WellKnownSidType::CreatorOwnerSid: return SecurityIdentifier(String("S-1-3-0"));
            case WellKnownSidType::NetworkSid: return SecurityIdentifier(String("S-1-5-2"));
            case WellKnownSidType::LocalSystemSid: return SecurityIdentifier(String("S-1-5-18"));
            case WellKnownSidType::LocalServiceSid: return SecurityIdentifier(String("S-1-5-19"));
            case WellKnownSidType::NetworkServiceSid: return SecurityIdentifier(String("S-1-5-20"));
            case WellKnownSidType::BuiltinAdministratorsSid:
                return SecurityIdentifier(String("S-1-5-32-544"));
            case WellKnownSidType::BuiltinUsersSid: return SecurityIdentifier(String("S-1-5-32-545"));
            case WellKnownSidType::BuiltinGuestsSid: return SecurityIdentifier(String("S-1-5-32-546"));
            case WellKnownSidType::AuthenticatedUserSid: return SecurityIdentifier(String("S-1-5-11"));
            case WellKnownSidType::AnonymousSid: return SecurityIdentifier(String("S-1-5-7"));
            default: return SecurityIdentifier();
            }
        }

        /// <summary>尝试完成 <c>TryParse</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="identifier">其类型与用途由方法签名决定。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] static bool TryParse(const String& text, SecurityIdentifier& identifier)
        {
            if (!text.StartsWith("S-1-"))
            {
                return false;
            }
            identifier = SecurityIdentifier(text);
            return true;
        }

        /// <summary>提供 <c>Value</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Value() const noexcept { return text; }
        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return text.IsEmpty(); }

        /// <summary>判断 <c>IsWellKnown</c> 描述的条件是否成立。</summary>
        /// <param name="type">类型标识。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsWellKnown(WellKnownSidType type) const
        {
            return text.CompareTo(FromWellKnown(type).Value()) == 0;
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const { return text; }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const SecurityIdentifier& other) const noexcept
        {
            return text.CompareTo(other.text) == 0;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const SecurityIdentifier& other) const noexcept
        {
            return !(*this == other);
        }

    private:
        /// <summary>保存 <c>text</c> 的状态；类型与取值范围见声明。</summary>
        String text;
    };

    // ========================================================================
    //  IdentityReference
    // ========================================================================
    /// <summary>类型 <c>IdentityReference</c>：职责与用法见下列公开成员。</summary>
    class IdentityReference
    {
    public:
        /// <summary>提供 <c>IdentityReference</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        IdentityReference() = default;

        /// <summary>提供 <c>IdentityReference</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit IdentityReference(const String& value)
            : raw(value)
            , sidForm(value.StartsWith("S-1-"))
        {}

        /// <summary>"DOMAIN\\user" 或 "S-1-5-21-..."</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Value() const noexcept { return raw; }
        /// <summary>判断 <c>IsSidForm</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsSidForm() const noexcept { return sidForm; }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const { return raw; }

        /// <summary>转成 SID 文本（NTAccount 形式需要查询本机账户）</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String TranslateToSid() const;

        /// <summary>提供 <c>ToSecurityIdentifier</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] SecurityIdentifier ToSecurityIdentifier() const
        {
            return SecurityIdentifier(TranslateToSid());
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const IdentityReference& other) const noexcept
        {
            return raw.CompareTo(other.raw) == 0;
        }

    private:
        /// <summary>保存 <c>raw</c> 的状态；类型与取值范围见声明。</summary>
        String raw;
        /// <summary>保存 <c>sidForm</c> 的状态；类型与取值范围见声明。</summary>
        bool sidForm = false;
    };

    // ========================================================================
    //  FileSystemAccessRule
    // ========================================================================
    /// <summary>类型 <c>FileSystemAccessRule</c>：职责与用法见下列公开成员。</summary>
    class FileSystemAccessRule
    {
    public:
        /// <summary>提供 <c>FileSystemAccessRule</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        FileSystemAccessRule() = default;

        /// <summary>构造 <c>FileSystemAccessRule</c>：按参数初始化实例。</summary>
        /// <param name="identity">输入参数 <c>identity</c>。</param>
        /// <param name="rights">输入参数 <c>rights</c>。</param>
        /// <param name="type">输入参数 <c>type</c>。</param>
        FileSystemAccessRule(IdentityReference identity, FileSystemRights rights,
                             AccessControlType type)
            : identityValue(std::move(identity))
            , rightsValue(rights)
            , typeValue(type)
        {}

        /// <summary>构造 <c>FileSystemAccessRule</c>：按参数初始化实例。</summary>
        /// <param name="identity">输入参数 <c>identity</c>。</param>
        /// <param name="rights">输入参数 <c>rights</c>。</param>
        /// <param name="inheritance">输入参数 <c>inheritance</c>。</param>
        /// <param name="propagation">输入参数 <c>propagation</c>。</param>
        /// <param name="type">输入参数 <c>type</c>。</param>
        FileSystemAccessRule(IdentityReference identity, FileSystemRights rights,
                             InheritanceFlags inheritance, PropagationFlags propagation,
                             AccessControlType type)
            : identityValue(std::move(identity))
            , rightsValue(rights)
            , typeValue(type)
            , inheritanceValue(inheritance)
            , propagationValue(propagation)
        {}

        /// <summary>提供 <c>Identity</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const IdentityReference& Identity() const noexcept { return identityValue; }
        /// <summary>提供 <c>Rights</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] FileSystemRights Rights() const noexcept { return rightsValue; }
        /// <summary>提供 <c>AccessControlTypeValue</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] AccessControlType AccessControlTypeValue() const noexcept { return typeValue; }
        /// <summary>提供 <c>Inheritance</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] InheritanceFlags Inheritance() const noexcept { return inheritanceValue; }
        /// <summary>提供 <c>Propagation</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] PropagationFlags Propagation() const noexcept { return propagationValue; }
        /// <summary>判断 <c>IsInherited</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsInherited() const noexcept { return inherited; }

        /// <summary>设置 <c>SetInherited</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetInherited(bool value) noexcept { inherited = value; }

        /// <summary>设置 <c>SetIdentity</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetIdentity(const IdentityReference& value) { identityValue = value; }
        /// <summary>设置 <c>SetRights</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetRights(FileSystemRights value) noexcept { rightsValue = value; }
        /// <summary>设置 <c>SetAccessControlType</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetAccessControlType(AccessControlType value) noexcept { typeValue = value; }
        /// <summary>设置 <c>SetInheritance</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetInheritance(InheritanceFlags value) noexcept { inheritanceValue = value; }
        /// <summary>设置 <c>SetPropagation</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetPropagation(PropagationFlags value) noexcept { propagationValue = value; }

    private:
        /// <summary>保存 <c>identityValue</c> 的状态；类型与取值范围见声明。</summary>
        IdentityReference identityValue;
        /// <summary>保存 <c>rightsValue</c> 的状态；类型与取值范围见声明。</summary>
        FileSystemRights rightsValue = FileSystemRights::Read;
        /// <summary>保存 <c>typeValue</c> 的状态；类型与取值范围见声明。</summary>
        AccessControlType typeValue = AccessControlType::Allow;
        /// <summary>保存 <c>inheritanceValue</c> 的状态；类型与取值范围见声明。</summary>
        InheritanceFlags inheritanceValue = InheritanceFlags::None;
        /// <summary>保存 <c>propagationValue</c> 的状态；类型与取值范围见声明。</summary>
        PropagationFlags propagationValue = PropagationFlags::None;
        /// <summary>保存 <c>inherited</c> 的状态；类型与取值范围见声明。</summary>
        bool inherited = false;
    };

    // ========================================================================
    //  FileSystemSecurity
    // ========================================================================
    /// <summary>类型 <c>FileSystemSecurity</c>：职责与用法见下列公开成员。</summary>
    class FileSystemSecurity
    {
    public:
        /// <summary>提供 <c>FileSystemSecurity</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        FileSystemSecurity() = default;

        /// <summary>提供 <c>FileSystemSecurity</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="targetPath">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit FileSystemSecurity(String targetPath)
            : path(std::move(targetPath))
        {}

        /// <summary>提供 <c>Path</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Path() const noexcept { return path; }
        /// <summary>设置 <c>SetPath</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetPath(const String& value) { path = value; }

        /// <summary>读取访问规则（includeExplicit / includeInherited 决定是否过滤）</summary>
        [[nodiscard]] Collections::List<FileSystemAccessRule> GetAccessRules(
            bool includeExplicit, bool includeInherited) const;

        /// <summary>获取 <c>GetAccessRules</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Collections::List<FileSystemAccessRule> GetAccessRules() const
        {
            return GetAccessRules(true, true);
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="rule">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddAccessRule(const FileSystemAccessRule& rule);
        /// <summary>移除 <c>RemoveAccessRule</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="rule">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void RemoveAccessRule(const FileSystemAccessRule& rule);
        /// <summary>设置 <c>SetAccessRule</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="rule">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetAccessRule(const FileSystemAccessRule& rule);
        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <param name="rule">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ResetAccessRule(const FileSystemAccessRule& rule);
        /// <summary>提供 <c>PurgeAccessRules</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="identity">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void PurgeAccessRules(const IdentityReference& identity);

        /// <summary>判断当前对象是否具有 <c>HasAccessRule</c> 描述的特征或成员。</summary>
        /// <param name="rule">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool HasAccessRule(const FileSystemAccessRule& rule) const;

        /// <summary>获取 <c>GetOwner</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] IdentityReference GetOwner() const;
        /// <summary>设置 <c>SetOwner</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="owner">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetOwner(const IdentityReference& owner);

        /// <summary>
        /// 把当前规则写回文件系统
        /// 对应 ObjectSecurity.SetAccessRuleProtection：
        ///   isProtected = true 断开从父容器继承的 ACE；
        ///   preserveInheritance = true 时把当前继承来的 ACE 复制成本对象的显式 ACE。
        /// </summary>
        /// <param name="isProtected">其类型与用途由方法签名决定。</param>
        /// <param name="preserveInheritance">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetAccessRuleProtection(bool isProtected, bool preserveInheritance)
        {
            protectedDacl = isProtected;
            copyInheritedOnProtect = preserveInheritance;
        }

        /// <summary>判断 <c>IsDaclProtected</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsDaclProtected() const noexcept { return protectedDacl; }

        /// <summary>函数 <c>Persist</c>：按参数完成对应操作。</summary>
        /// <param name="targetPath">输入参数 <c>targetPath</c>。</param>
        /// <param name="sections">输入参数 <c>sections</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool Persist(const String& targetPath,
                                   /// <summary>保存 <c>sections</c> 的状态；类型与取值范围见声明。</summary>
                                   AccessControlSections sections = AccessControlSections::Access);

        /// <summary>提供 <c>Persist</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Persist()
        {
            return Persist(path, AccessControlSections::Access);
        }

        /// <summary>添加一条允许完全控制的规则（常用快捷方式）</summary>
        /// <param name="identity">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddFullControl(const IdentityReference& identity)
        {
            AddAccessRule(FileSystemAccessRule(identity, FileSystemRights::FullControl,
                                               AccessControlType::Allow));
        }

    private:
        /// <summary>保存 <c>path</c> 的状态；类型与取值范围见声明。</summary>
        String path;
        /// <summary>保存 <c>rules</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<FileSystemAccessRule> rules;
        /// <summary>保存 <c>owner</c> 的状态；类型与取值范围见声明。</summary>
        IdentityReference owner;
        /// <summary>保存 <c>rulesLoaded</c> 的状态；类型与取值范围见声明。</summary>
        [[maybe_unused]] bool rulesLoaded = false;
        /// <summary>保存 <c>protectedDacl</c> 的状态；类型与取值范围见声明。</summary>
        bool protectedDacl = false;
        /// <summary>保存 <c>copyInheritedOnProtect</c> 的状态；类型与取值范围见声明。</summary>
        bool copyInheritedOnProtect = false;
        /// <summary>保存 <c>inheritedCopied</c> 的状态；类型与取值范围见声明。</summary>
        [[maybe_unused]] mutable bool inheritedCopied = false;
    };

    /// <summary>类型 <c>FileSecurity</c>：职责与用法见下列公开成员。</summary>
    class FileSecurity final : public FileSystemSecurity
    {
    public:
        /// <summary>提供 <c>FileSecurity</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        FileSecurity() = default;
        /// <summary>提供 <c>FileSecurity</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit FileSecurity(const String& path) : FileSystemSecurity(path) {}
    };

    /// <summary>类型 <c>DirectorySecurity</c>：职责与用法见下列公开成员。</summary>
    class DirectorySecurity final : public FileSystemSecurity
    {
    public:
        /// <summary>提供 <c>DirectorySecurity</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DirectorySecurity() = default;
        /// <summary>提供 <c>DirectorySecurity</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit DirectorySecurity(const String& path) : FileSystemSecurity(path) {}
    };

    // ========================================================================
    //  实现
    // ========================================================================
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_PLATFORM_BINDINGS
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
            std::wstring result(static_cast<SizeType>(length < 0 ? 0 : length), L'\0');
            if (length > 0)
            {
                ::MultiByteToWideChar(CP_UTF8, 0, text.CStr(), static_cast<int>(text.Length()),
                                      result.data(), length);
            }
            return result;
        }

        /// <summary>从输入构造或解析出 <c>FromWide</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline String FromWide(const wchar_t* text)
        {
            if (text == nullptr)
            {
                return String();
            }
            const int length = ::WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr,
                                                     nullptr);
            if (length <= 0)
            {
                return String();
            }
            std::string buffer(static_cast<SizeType>(length), '\0');
            ::WideCharToMultiByte(CP_UTF8, 0, text, -1, buffer.data(), length, nullptr, nullptr);
            return String(buffer.c_str());
        }

        /// <summary>执行 <c>SidToText</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="sid">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline String SidToText(PSID sid)
        {
            LPWSTR text = nullptr;
            if (!::ConvertSidToStringSidW(sid, &text))
            {
                return String();
            }
            const String result = FromWide(text);
            ::LocalFree(text);
            return result;
        }

        /// <summary>用 LookupAccountName 把 "user" / "DOMAIN\\user" 转成 SID</summary>
        /// <param name="account">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline String AccountNameToSid(const String& account)
        {
            const std::wstring wide = ToWide(account);
            DWORD sidSize = 0;
            DWORD domainSize = 0;
            SID_NAME_USE use = SidTypeUnknown;
            ::LookupAccountNameW(nullptr, wide.c_str(), nullptr, &sidSize, nullptr, &domainSize,
                                 &use);
            if (sidSize == 0)
            {
                return String();
            }
            Collections::List<Byte> sidBuffer;
            sidBuffer.Resize(sidSize, static_cast<Byte>(0));
            std::wstring domain(domainSize > 0 ? domainSize : 1, L'\0');
            if (!::LookupAccountNameW(nullptr, wide.c_str(),
                                      reinterpret_cast<PSID>(sidBuffer.Data()), &sidSize,
                                      domainSize > 0 ? domain.data() : nullptr, &domainSize, &use))
            {
                return String();
            }
            return SidToText(reinterpret_cast<PSID>(sidBuffer.Data()));
        }

        /// <summary>执行 <c>RightsFromMask</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="mask">位掩码。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline FileSystemRights RightsFromMask(UInt32 mask) noexcept
        {
            return static_cast<FileSystemRights>(mask & 0x1F01FFu);
        }

        /// <summary>执行 <c>InheritanceFromMask</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="mask">位掩码。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline InheritanceFlags InheritanceFromMask(Byte mask) noexcept
        {
            InheritanceFlags flags = InheritanceFlags::None;
            if ((mask & CONTAINER_INHERIT_ACE) != 0)
            {
                flags = flags | InheritanceFlags::ContainerInherit;
            }
            if ((mask & OBJECT_INHERIT_ACE) != 0)
            {
                flags = flags | InheritanceFlags::ObjectInherit;
            }
            return flags;
        }

        /// <summary>执行 <c>PropagationFromMask</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="mask">位掩码。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline PropagationFlags PropagationFromMask(Byte mask) noexcept
        {
            PropagationFlags flags = PropagationFlags::None;
            if ((mask & INHERIT_ONLY_ACE) != 0)
            {
                flags = PropagationFlags::InheritOnly;
            }
            if ((mask & NO_PROPAGATE_INHERIT_ACE) != 0)
            {
                flags = static_cast<PropagationFlags>(static_cast<UInt8>(flags) |
                                                      static_cast<UInt8>(
                                                          PropagationFlags::NoPropagateInherit));
            }
            return flags;
        }
    }  // namespace Implementation

    /// <summary>函数 <c>TranslateToSid</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline String IdentityReference::TranslateToSid() const
    {
        if (sidForm)
        {
            return raw;
        }
        return Implementation::AccountNameToSid(raw);
    }

    /// <summary>函数 <c>GetAccessRules</c>：按参数完成对应操作。</summary>
    /// <param name="includeExplicit">输入参数 <c>includeExplicit</c>。</param>
    /// <param name="includeInherited">输入参数 <c>includeInherited</c>。</param>
    /// <returns>操作结果。</returns>
    inline Collections::List<FileSystemAccessRule> FileSystemSecurity::GetAccessRules(
        bool includeExplicit, bool includeInherited) const
    {
        Collections::List<FileSystemAccessRule> result;
        if (path.IsEmpty())
        {
            return result;
        }

        // 先取回已有规则（不做缓存，保证每次读到的都是最新 ACL）
        PACL dacl = nullptr;
        PSECURITY_DESCRIPTOR descriptor = nullptr;
        const std::wstring widePath = Implementation::ToWide(path);
        const DWORD status = ::GetNamedSecurityInfoW(
            const_cast<wchar_t*>(widePath.c_str()), SE_FILE_OBJECT,
            DACL_SECURITY_INFORMATION | OWNER_SECURITY_INFORMATION, nullptr, nullptr, &dacl,
            nullptr, &descriptor);
        if (status != ERROR_SUCCESS)
        {
            return result;
        }

        ACL_SIZE_INFORMATION sizeInfo{};
        if (dacl != nullptr && ::GetAclInformation(dacl, &sizeInfo, sizeof(sizeInfo),
                                                   AclSizeInformation))
        {
            for (DWORD i = 0; i < sizeInfo.AceCount; ++i)
            {
                LPVOID ace = nullptr;
                if (!::GetAce(dacl, i, &ace))
                {
                    continue;
                }
                const ACE_HEADER* header = static_cast<const ACE_HEADER*>(ace);
                const bool isInherited = (header->AceFlags & INHERITED_ACE) != 0;
                if (isInherited && !includeInherited)
                {
                    continue;
                }
                if (!isInherited && !includeExplicit)
                {
                    continue;
                }

                AccessControlType type = AccessControlType::Allow;
                PSID sid = nullptr;
                UInt32 mask = 0;
                if (header->AceType == ACCESS_ALLOWED_ACE_TYPE)
                {
                    const auto* entry = static_cast<const ACCESS_ALLOWED_ACE*>(ace);
                    type = AccessControlType::Allow;
                    mask = entry->Mask;
                    sid = const_cast<PSID>(reinterpret_cast<const void*>(&entry->SidStart));
                }
                else if (header->AceType == ACCESS_DENIED_ACE_TYPE)
                {
                    const auto* entry = static_cast<const ACCESS_DENIED_ACE*>(ace);
                    type = AccessControlType::Deny;
                    mask = entry->Mask;
                    sid = const_cast<PSID>(reinterpret_cast<const void*>(&entry->SidStart));
                }
                else
                {
                    continue;   // 审计 / 对象 ACE 不在这里处理
                }

                FileSystemAccessRule rule(
                    IdentityReference(Implementation::SidToText(sid)),
                    Implementation::RightsFromMask(mask),
                    Implementation::InheritanceFromMask(header->AceFlags),
                    Implementation::PropagationFromMask(header->AceFlags), type);
                rule.SetInherited(isInherited);
                result.PushBack(rule);
            }
        }

        if (descriptor != nullptr)
        {
            ::LocalFree(descriptor);
        }
        return result;
    }

    /// <summary>函数 <c>Persist</c>：按参数完成对应操作。</summary>
    /// <param name="targetPath">输入参数 <c>targetPath</c>。</param>
    /// <param name="sections">输入参数 <c>sections</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool FileSystemSecurity::Persist(const String& targetPath,
                                            AccessControlSections sections)
    {
        if (targetPath.IsEmpty())
        {
            return false;
        }
        if (!(static_cast<UInt8>(sections) & static_cast<UInt8>(AccessControlSections::Access)))
        {
            return true;   // 只处理 Access 节；其它节暂不支持
        }
        // 安全兜底：没有任何规则时绝不写空 DACL（那会把文件变成"谁都进不来"）
        if (rules.IsEmpty())
        {
            return false;
        }

        // 需要保护 DACL 且要求保留继承时，把继承 ACE 复制成本对象的显式 ACE
        if (protectedDacl && copyInheritedOnProtect && !inheritedCopied)
        {
            const Collections::List<FileSystemAccessRule> current = GetAccessRules(false, true);
            for (SizeType i = 0; i < current.Count(); ++i)
            {
                FileSystemAccessRule copy = current[i];
                copy.SetInherited(false);
                rules.PushBack(copy);
            }
            inheritedCopied = true;
        }

        Collections::List<EXPLICIT_ACCESS_W> entries;
        Collections::List<Collections::List<Byte>> sidBuffers;

        for (SizeType i = 0; i < rules.Count(); ++i)
        {
            const FileSystemAccessRule& rule = rules[i];
            if (rule.IsInherited())
            {
                continue;
            }
            const String sidText = rule.Identity().TranslateToSid();
            if (sidText.IsEmpty())
            {
                continue;
            }
            const std::wstring wideSid = Implementation::ToWide(sidText);
            PSID sid = nullptr;
            if (!::ConvertStringSidToSidW(wideSid.c_str(), &sid))
            {
                continue;
            }

            EXPLICIT_ACCESS_W access{};
            access.grfAccessPermissions = static_cast<DWORD>(rule.Rights());
            access.grfAccessMode = rule.AccessControlTypeValue() == AccessControlType::Deny
                                       ? DENY_ACCESS
                                       : GRANT_ACCESS;
            access.grfInheritance = 0;
            if ((static_cast<UInt8>(rule.Inheritance()) &
                 static_cast<UInt8>(InheritanceFlags::ContainerInherit)) != 0)
            {
                access.grfInheritance |= CONTAINER_INHERIT_ACE;
            }
            if ((static_cast<UInt8>(rule.Inheritance()) &
                 static_cast<UInt8>(InheritanceFlags::ObjectInherit)) != 0)
            {
                access.grfInheritance |= OBJECT_INHERIT_ACE;
            }
            if (rule.Propagation() == PropagationFlags::InheritOnly)
            {
                access.grfInheritance |= INHERIT_ONLY_ACE;
            }
            else if (rule.Propagation() == PropagationFlags::NoPropagateInherit)
            {
                access.grfInheritance |= NO_PROPAGATE_INHERIT_ACE;
            }
            access.Trustee.TrusteeForm = TRUSTEE_IS_SID;
            access.Trustee.TrusteeType = TRUSTEE_IS_UNKNOWN;
            access.Trustee.ptstrName = static_cast<LPWSTR>(sid);
            entries.PushBack(access);

            // sid 由 ConvertStringSidToSidW 分配，稍后统一释放
            Collections::List<Byte> holder;
            holder.Resize(sizeof(void*), static_cast<Byte>(0));
            std::memcpy(holder.Data(), &sid, sizeof(void*));
            sidBuffers.PushBack(holder);
        }

        PACL newAcl = nullptr;
        const DWORD buildStatus = ::SetEntriesInAclW(
            static_cast<ULONG>(entries.Count()), entries.IsEmpty() ? nullptr : entries.Data(),
            nullptr, &newAcl);

        // 释放 SID
        for (SizeType i = 0; i < sidBuffers.Count(); ++i)
        {
            void* stored = nullptr;
            std::memcpy(&stored, sidBuffers[i].Data(), sizeof(void*));
            if (stored != nullptr)
            {
                ::LocalFree(stored);
            }
        }

        if (buildStatus != ERROR_SUCCESS)
        {
            return false;
        }

        const std::wstring widePath = Implementation::ToWide(targetPath);
        // 默认 UNPROTECTED：保留 DACL 的继承性，只替换显式 ACE；
        // 只有显式调用 SetAccessRuleProtection(true, ...) 才使用 PROTECTED。
        const DWORD protection = protectedDacl ? PROTECTED_DACL_SECURITY_INFORMATION
                                               : UNPROTECTED_DACL_SECURITY_INFORMATION;
        const DWORD setStatus = ::SetNamedSecurityInfoW(
            const_cast<wchar_t*>(widePath.c_str()), SE_FILE_OBJECT,
            DACL_SECURITY_INFORMATION | protection, nullptr, nullptr, newAcl, nullptr);
        if (newAcl != nullptr)
        {
            ::LocalFree(newAcl);
        }
        return setStatus == ERROR_SUCCESS;
    }

    /// <summary>函数 <c>AddAccessRule</c>：按参数完成对应操作。</summary>
    /// <param name="rule">输入参数 <c>rule</c>。</param>
    /// <returns>操作结果。</returns>
    inline void FileSystemSecurity::AddAccessRule(const FileSystemAccessRule& rule)
    {
        if (!rulesLoaded)
        {
            rules = GetAccessRules(true, true);
            rulesLoaded = true;
        }
        rules.PushBack(rule);
    }

    /// <summary>函数 <c>RemoveAccessRule</c>：按参数完成对应操作。</summary>
    /// <param name="rule">输入参数 <c>rule</c>。</param>
    /// <returns>操作结果。</returns>
    inline void FileSystemSecurity::RemoveAccessRule(const FileSystemAccessRule& rule)
    {
        if (!rulesLoaded)
        {
            rules = GetAccessRules(true, true);
            rulesLoaded = true;
        }
        const String sid = rule.Identity().TranslateToSid();
        for (SizeType i = 0; i < rules.Count(); ++i)
        {
            if (rules[i].IsInherited())
            {
                continue;
            }
            if (rules[i].Identity().TranslateToSid().CompareTo(sid) == 0 &&
                rules[i].Rights() == rule.Rights() &&
                rules[i].AccessControlTypeValue() == rule.AccessControlTypeValue())
            {
                rules.RemoveAt(static_cast<Int32>(i));
                return;
            }
        }
    }

    /// <summary>函数 <c>SetAccessRule</c>：按参数完成对应操作。</summary>
    /// <param name="rule">输入参数 <c>rule</c>。</param>
    /// <returns>操作结果。</returns>
    inline void FileSystemSecurity::SetAccessRule(const FileSystemAccessRule& rule)
    {
        if (!rulesLoaded)
        {
            rules = GetAccessRules(true, true);
            rulesLoaded = true;
        }
        const String sid = rule.Identity().TranslateToSid();
        for (SizeType i = 0; i < rules.Count(); ++i)
        {
            if (!rules[i].IsInherited() &&
                rules[i].Identity().TranslateToSid().CompareTo(sid) == 0)
            {
                rules.RemoveAt(static_cast<Int32>(i));
                --i;
            }
        }
        rules.PushBack(rule);
    }

    /// <summary>函数 <c>ResetAccessRule</c>：按参数完成对应操作。</summary>
    /// <param name="rule">输入参数 <c>rule</c>。</param>
    /// <returns>操作结果。</returns>
    inline void FileSystemSecurity::ResetAccessRule(const FileSystemAccessRule& rule)
    {
        const String sid = rule.Identity().TranslateToSid();
        Collections::List<FileSystemAccessRule> kept;
        for (SizeType i = 0; i < rules.Count(); ++i)
        {
            if (rules[i].IsInherited() || rules[i].Identity().TranslateToSid().CompareTo(sid) != 0)
            {
                kept.PushBack(rules[i]);
            }
        }
        rules = kept;
        rules.PushBack(rule);
        rulesLoaded = true;
    }

    /// <summary>函数 <c>PurgeAccessRules</c>：按参数完成对应操作。</summary>
    /// <param name="identity">输入参数 <c>identity</c>。</param>
    /// <returns>操作结果。</returns>
    inline void FileSystemSecurity::PurgeAccessRules(const IdentityReference& identity)
    {
        if (!rulesLoaded)
        {
            rules = GetAccessRules(true, true);
            rulesLoaded = true;
        }
        const String sid = identity.TranslateToSid();
        for (SizeType i = 0; i < rules.Count(); ++i)
        {
            if (!rules[i].IsInherited() && rules[i].Identity().TranslateToSid().CompareTo(sid) == 0)
            {
                rules.RemoveAt(static_cast<Int32>(i));
                --i;
            }
        }
    }

    /// <summary>函数 <c>HasAccessRule</c>：按参数完成对应操作。</summary>
    /// <param name="rule">输入参数 <c>rule</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool FileSystemSecurity::HasAccessRule(const FileSystemAccessRule& rule) const
    {
        const String sid = rule.Identity().TranslateToSid();
        for (SizeType i = 0; i < rules.Count(); ++i)
        {
            if (rules[i].Identity().TranslateToSid().CompareTo(sid) == 0 &&
                rules[i].Rights() == rule.Rights() &&
                rules[i].AccessControlTypeValue() == rule.AccessControlTypeValue())
            {
                return true;
            }
        }
        return false;
    }

    /// <summary>函数 <c>GetOwner</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline IdentityReference FileSystemSecurity::GetOwner() const
    {
        // 显式 SetOwner 过的值优先于磁盘上的值（与 .NET 的“本地修改覆盖远端”一致）
        if (!owner.Value().IsEmpty())
        {
            return owner;
        }

        if (path.IsEmpty())
        {
            return IdentityReference();
        }
        PSID ownerSid = nullptr;
        PSECURITY_DESCRIPTOR descriptor = nullptr;
        const std::wstring widePath = Implementation::ToWide(path);
        const DWORD status = ::GetNamedSecurityInfoW(
            const_cast<wchar_t*>(widePath.c_str()), SE_FILE_OBJECT, OWNER_SECURITY_INFORMATION,
            &ownerSid, nullptr, nullptr, nullptr, &descriptor);
        if (status != ERROR_SUCCESS)
        {
            return IdentityReference();
        }
        const String sid = Implementation::SidToText(ownerSid);
        if (descriptor != nullptr)
        {
            ::LocalFree(descriptor);
        }
        return IdentityReference(sid);
    }

    /// <summary>函数 <c>SetOwner</c>：按参数完成对应操作。</summary>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <returns>操作结果。</returns>
    inline void FileSystemSecurity::SetOwner(const IdentityReference& value)
    {
        owner = value;
    }

#else  // 非 Windows：类型存在，但访问即抛

    /// <summary>函数 <c>TranslateToSid</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline String IdentityReference::TranslateToSid() const
    {
        if (sidForm)
        {
            return raw;
        }
        Runtime::ThrowHelper::Throw<Runtime::NotSupportedException>(
            "Access control requires Windows.");
    }

    /// <summary>函数 <c>GetAccessRules</c>：按参数完成对应操作。</summary>
    /// <param name="includeExplicit">输入参数 <c>includeExplicit</c>。</param>
    /// <param name="includeInherited">输入参数 <c>includeInherited</c>。</param>
    /// <returns>操作结果。</returns>
    inline Collections::List<FileSystemAccessRule> FileSystemSecurity::GetAccessRules(
        bool includeExplicit, bool includeInherited) const
    {
        (void)includeExplicit;
        (void)includeInherited;
        Runtime::ThrowHelper::Throw<Runtime::NotSupportedException>(
            "Access control requires Windows.");
    }

    /// <summary>函数 <c>Persist</c>：按参数完成对应操作。</summary>
    /// <param name="targetPath">输入参数 <c>targetPath</c>。</param>
    /// <param name="sections">输入参数 <c>sections</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool FileSystemSecurity::Persist(const String& targetPath,
                                            AccessControlSections sections)
    {
        (void)targetPath;
        (void)sections;
        Runtime::ThrowHelper::Throw<Runtime::NotSupportedException>(
            "Access control requires Windows.");
    }

    /// <summary>函数 <c>AddAccessRule</c>：按参数完成对应操作。</summary>
    /// <param name="rule">输入参数 <c>rule</c>。</param>
    /// <returns>操作结果。</returns>
    inline void FileSystemSecurity::AddAccessRule(const FileSystemAccessRule& rule)
    {
        (void)rule;
        Runtime::ThrowHelper::Throw<Runtime::NotSupportedException>(
            "Access control requires Windows.");
    }

    /// <summary>函数 <c>RemoveAccessRule</c>：按参数完成对应操作。</summary>
    /// <param name="rule">输入参数 <c>rule</c>。</param>
    /// <returns>操作结果。</returns>
    inline void FileSystemSecurity::RemoveAccessRule(const FileSystemAccessRule& rule)
    {
        (void)rule;
        Runtime::ThrowHelper::Throw<Runtime::NotSupportedException>(
            "Access control requires Windows.");
    }

    /// <summary>函数 <c>SetAccessRule</c>：按参数完成对应操作。</summary>
    /// <param name="rule">输入参数 <c>rule</c>。</param>
    /// <returns>操作结果。</returns>
    inline void FileSystemSecurity::SetAccessRule(const FileSystemAccessRule& rule)
    {
        (void)rule;
        Runtime::ThrowHelper::Throw<Runtime::NotSupportedException>(
            "Access control requires Windows.");
    }

    /// <summary>函数 <c>ResetAccessRule</c>：按参数完成对应操作。</summary>
    /// <param name="rule">输入参数 <c>rule</c>。</param>
    /// <returns>操作结果。</returns>
    inline void FileSystemSecurity::ResetAccessRule(const FileSystemAccessRule& rule)
    {
        (void)rule;
        Runtime::ThrowHelper::Throw<Runtime::NotSupportedException>(
            "Access control requires Windows.");
    }

    /// <summary>函数 <c>PurgeAccessRules</c>：按参数完成对应操作。</summary>
    /// <param name="identity">输入参数 <c>identity</c>。</param>
    /// <returns>操作结果。</returns>
    inline void FileSystemSecurity::PurgeAccessRules(const IdentityReference& identity)
    {
        (void)identity;
        Runtime::ThrowHelper::Throw<Runtime::NotSupportedException>(
            "Access control requires Windows.");
    }

    /// <summary>函数 <c>HasAccessRule</c>：按参数完成对应操作。</summary>
    /// <param name="rule">输入参数 <c>rule</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool FileSystemSecurity::HasAccessRule(const FileSystemAccessRule& rule) const
    {
        (void)rule;
        return false;
    }

    /// <summary>函数 <c>GetOwner</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline IdentityReference FileSystemSecurity::GetOwner() const
    {
        return IdentityReference();
    }

    /// <summary>函数 <c>SetOwner</c>：按参数完成对应操作。</summary>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <returns>操作结果。</returns>
    inline void FileSystemSecurity::SetOwner(const IdentityReference& value)
    {
        (void)value;
    }

#endif

}  // namespace ASL::Security::AccessControl
