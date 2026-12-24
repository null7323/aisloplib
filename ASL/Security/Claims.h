#pragma once

// ============================================================================
//  ASL/Security/Claims.h
//  基于声明的身份 —— 对应 System.Security.Claims
//
//  内容
//  --------------------------------------------------------------------------
//    Claim / ClaimTypes / ClaimsIdentity / ClaimsPrincipal
//
//  说明
//  --------------------------------------------------------------------------
//  * 声明（Claim）= 类型 + 值 + 颁发者；ClaimTypes 提供常用类型 URI；
//  * ClaimsIdentity 实现 Security::Principal::IIdentity，可与 GenericPrincipal
//    等现有类型混用；
//  * ClaimsPrincipal::IsInRole 按 ClaimTypes::Role 判断。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "Principal.h"

namespace ASL::Security::Claims
{
    // ========================================================================
    //  Claim
    // ========================================================================
    /// <summary>类型 <c>Claim</c>：职责与用法见下列公开成员。</summary>
    class Claim
    {
    public:
        /// <summary>提供 <c>Claim</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Claim() = default;

        /// <summary>构造 <c>Claim</c>：按参数初始化实例。</summary>
        /// <param name="claimType">输入参数 <c>claimType</c>。</param>
        /// <param name="claimValue">输入参数 <c>claimValue</c>。</param>
        /// <param name="claimIssuer">输入参数 <c>claimIssuer</c>。</param>
        /// <param name="claimOriginalIssuer">输入参数 <c>claimOriginalIssuer</c>。</param>
        Claim(String claimType, String claimValue, String claimIssuer = String("LOCAL AUTHORITY"),
              String claimOriginalIssuer = String())
            : type(std::move(claimType))
            , value(std::move(claimValue))
            , issuer(std::move(claimIssuer))
            , originalIssuer(claimOriginalIssuer.IsEmpty() ? issuer : std::move(claimOriginalIssuer))
        {}

        /// <summary>提供 <c>Type</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Type() const noexcept { return type; }
        /// <summary>提供 <c>Value</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Value() const noexcept { return value; }
        /// <summary>提供 <c>Issuer</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] const String& Issuer() const noexcept { return issuer; }
        /// <summary>提供 <c>OriginalIssuer</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& OriginalIssuer() const noexcept { return originalIssuer; }
        /// <summary>提供 <c>ValueType</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& ValueType() const noexcept { return valueType; }

        /// <summary>设置 <c>SetValueType</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value_">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetValueType(const String& value_) { valueType = value_; }

    private:
        /// <summary>保存 <c>type</c> 的状态；类型与取值范围见声明。</summary>
        String type;
        /// <summary>保存 <c>value</c> 的状态；类型与取值范围见声明。</summary>
        String value;
        /// <summary>保存 <c>issuer</c> 的状态；类型与取值范围见声明。</summary>
        String issuer;
        /// <summary>保存 <c>originalIssuer</c> 的状态；类型与取值范围见声明。</summary>
        String originalIssuer;
        /// <summary>保存 <c>valueType</c> 的状态；类型与取值范围见声明。</summary>
        String valueType = String("http://www.w3.org/2001/XMLSchema#string");
    };

    // ========================================================================
    //  ClaimTypes —— 常用声明类型（与 .NET 的常量一致）
    // ========================================================================
    /// <summary>类型 <c>ClaimTypes</c>：职责与用法见下列公开成员。</summary>
    class ClaimTypes
    {
    public:
        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static const char* Name() noexcept { return "http://schemas.xmlsoap.org/ws/2005/05/identity/claims/name"; }
        /// <summary>提供 <c>Role</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static const char* Role() noexcept { return "http://schemas.microsoft.com/ws/2008/06/identity/claims/role"; }
        /// <summary>提供 <c>Email</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static const char* Email() noexcept { return "http://schemas.xmlsoap.org/ws/2005/05/identity/claims/emailaddress"; }
        /// <summary>提供 <c>NameIdentifier</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static const char* NameIdentifier() noexcept { return "http://schemas.xmlsoap.org/ws/2005/05/identity/claims/nameidentifier"; }
        /// <summary>提供 <c>GivenName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static const char* GivenName() noexcept { return "http://schemas.xmlsoap.org/ws/2005/05/identity/claims/givenname"; }
        /// <summary>提供 <c>Surname</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static const char* Surname() noexcept { return "http://schemas.xmlsoap.org/ws/2005/05/identity/claims/surname"; }
        /// <summary>提供 <c>Country</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        static const char* Country() noexcept { return "http://schemas.xmlsoap.org/ws/2005/05/identity/claims/country"; }
        /// <summary>提供 <c>DateOfBirth</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static const char* DateOfBirth() noexcept { return "http://schemas.xmlsoap.org/ws/2005/05/identity/claims/dateofbirth"; }
        /// <summary>提供 <c>PostalCode</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static const char* PostalCode() noexcept { return "http://schemas.xmlsoap.org/ws/2005/05/identity/claims/postalcode"; }
        /// <summary>提供 <c>AuthenticationMethod</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static const char* AuthenticationMethod() noexcept { return "http://schemas.microsoft.com/ws/2008/06/identity/claims/authenticationmethod"; }
        /// <summary>提供 <c>AuthenticationInstant</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static const char* AuthenticationInstant() noexcept { return "http://schemas.microsoft.com/ws/2008/06/identity/claims/authenticationinstant"; }
        /// <summary>提供 <c>Thumbprint</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static const char* Thumbprint() noexcept { return "http://schemas.microsoft.com/ws/2008/06/identity/claims/thumbprint"; }
        /// <summary>提供 <c>Uri</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static const char* Uri() noexcept { return "http://schemas.xmlsoap.org/ws/2005/05/identity/claims/uri"; }
    };

    // ========================================================================
    //  ClaimsIdentity
    // ========================================================================
    /// <summary>类型 <c>ClaimsIdentity</c>：职责与用法见下列公开成员。</summary>
    class ClaimsIdentity : public Principal::IIdentity
    {
    public:
        /// <summary>提供 <c>ClaimsIdentity</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ClaimsIdentity() = default;

        /// <summary>提供 <c>ClaimsIdentity</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="initialClaims">其类型与用途由方法签名决定。</param>
        /// <param name="authenticationType">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ClaimsIdentity(Collections::List<Claim> initialClaims, String authenticationType = String())
            : claims(std::move(initialClaims))
            , authenticationTypeName(std::move(authenticationType))
        {
            RefreshName();
        }

        /// <summary>提供 <c>ClaimsIdentity</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="authenticationType">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ClaimsIdentity(String name, String authenticationType)
            : authenticationTypeName(std::move(authenticationType))
        {
            claims.PushBack(Claim(String(ClaimTypes::Name()), std::move(name)));
            RefreshName();
        }

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String Name() const override { return nameValue; }
        /// <summary>提供 <c>AuthenticationType</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String AuthenticationType() const override { return authenticationTypeName; }

        /// <summary>判断 <c>IsAuthenticated</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsAuthenticated() const override
        {
            return !authenticationTypeName.IsEmpty();
        }

        /// <summary>提供 <c>Claims</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<Claim>& Claims() const noexcept { return claims; }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="claim">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddClaim(const Claim& claim)
        {
            claims.PushBack(claim);
            RefreshName();
        }

        /// <summary>移除 <c>RemoveClaim</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="claim">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void RemoveClaim(const Claim& claim)
        {
            for (SizeType i = 0; i < claims.Count(); ++i)
            {
                if (claims[i].Type().CompareTo(claim.Type()) == 0 &&
                    claims[i].Value().CompareTo(claim.Value()) == 0)
                {
                    claims.RemoveAt(static_cast<Int32>(i));
                    break;
                }
            }
            RefreshName();
        }

        /// <summary>判断当前对象是否具有 <c>HasClaim</c> 描述的特征或成员。</summary>
        /// <param name="claimType">其类型与用途由方法签名决定。</param>
        /// <param name="claimValue">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool HasClaim(const String& claimType, const String& claimValue) const
        {
            const SizeType claimsCount = claims.Count();
            for (SizeType i = 0; i < claimsCount; ++i)
            {
                if (claims[i].Type().CompareTo(claimType) == 0 &&
                    claims[i].Value().CompareTo(claimValue) == 0)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>提供 <c>FindFirst</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="claimType">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] const Claim* FindFirst(const String& claimType) const
        {
            const SizeType claimsCount = claims.Count();
            for (SizeType i = 0; i < claimsCount; ++i)
            {
                if (claims[i].Type().CompareTo(claimType) == 0)
                {
                    return &claims[i];
                }
            }
            return nullptr;
        }

        /// <summary>提供 <c>FindAll</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="claimType">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Collections::List<Claim> FindAll(const String& claimType) const
        {
            Collections::List<Claim> result;
            const SizeType claimsCount = claims.Count();
            for (SizeType i = 0; i < claimsCount; ++i)
            {
                if (claims[i].Type().CompareTo(claimType) == 0)
                {
                    result.PushBack(claims[i]);
                }
            }
            return result;
        }

        /// <summary>设置 <c>SetLabel</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetLabel(const String& value) { label = value; }
        /// <summary>提供 <c>Label</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Label() const noexcept { return label; }

    private:
        /// <summary>提供 <c>RefreshName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void RefreshName()
        {
            const Claim* claim = FindFirst(String(ClaimTypes::Name()));
            if (claim != nullptr)
            {
                nameValue = claim->Value();
            }
        }

        /// <summary>保存 <c>claims</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Claim> claims;
        /// <summary>保存 <c>authenticationTypeName</c> 的状态；类型与取值范围见声明。</summary>
        String authenticationTypeName;
        /// <summary>保存 <c>nameValue</c> 的状态；类型与取值范围见声明。</summary>
        String nameValue;
        /// <summary>保存 <c>label</c> 的状态；类型与取值范围见声明。</summary>
        String label;
    };

    // ========================================================================
    //  ClaimsPrincipal
    // ========================================================================
    /// <summary>类型 <c>ClaimsPrincipal</c>：职责与用法见下列公开成员。</summary>
    class ClaimsPrincipal : public Principal::IPrincipal
    {
    public:
        /// <summary>提供 <c>ClaimsPrincipal</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ClaimsPrincipal() = default;

        /// <summary>提供 <c>ClaimsPrincipal</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="identities">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ClaimsPrincipal(Collections::List<ClaimsIdentity> identities)
            : identities(std::move(identities))
        {}

        /// <summary>提供 <c>ClaimsPrincipal</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="identity">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ClaimsPrincipal(const ClaimsIdentity& identity)
        {
            identities.PushBack(identity);
        }

        /// <summary>提供 <c>Identity</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Memory::SharedPointer<Principal::IIdentity> Identity() const override
        {
            for (SizeType i = 0; i < identities.Count(); ++i)
            {
                if (identities[i].IsAuthenticated())
                {
                    return Memory::MakeShared<ClaimsIdentity>(identities[i]);
                }
            }
            if (!identities.IsEmpty())
            {
                return Memory::MakeShared<ClaimsIdentity>(identities[0]);
            }
            return Memory::MakeShared<ClaimsIdentity>();
        }

        /// <summary>判断 <c>IsInRole</c> 描述的条件是否成立。</summary>
        /// <param name="role">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsInRole(const String& role) const override
        {
            for (SizeType i = 0; i < identities.Count(); ++i)
            {
                if (identities[i].HasClaim(String(ClaimTypes::Role()), role))
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>提供 <c>Identities</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<ClaimsIdentity>& Identities() const noexcept
        {
            return identities;
        }

        /// <summary>提供 <c>FindAll</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="claimType">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Collections::List<Claim> FindAll(const String& claimType) const
        {
            Collections::List<Claim> result;
            const SizeType identitiesCount = identities.Count();
            for (SizeType i = 0; i < identitiesCount; ++i)
            {
                const Collections::List<Claim> found = identities[i].FindAll(claimType);
                for (SizeType c = 0; c < found.Count(); ++c)
                {
                    result.PushBack(found[c]);
                }
            }
            return result;
        }

        /// <summary>提供 <c>FindFirst</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="claimType">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] const Claim* FindFirst(const String& claimType) const
        {
            const SizeType identitiesCount = identities.Count();
            for (SizeType i = 0; i < identitiesCount; ++i)
            {
                const Claim* claim = identities[i].FindFirst(claimType);
                if (claim != nullptr)
                {
                    return claim;
                }
            }
            return nullptr;
        }

        /// <summary>判断当前对象是否具有 <c>HasClaim</c> 描述的特征或成员。</summary>
        /// <param name="claimType">其类型与用途由方法签名决定。</param>
        /// <param name="claimValue">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool HasClaim(const String& claimType, const String& claimValue) const
        {
            const SizeType identitiesCount = identities.Count();
            for (SizeType i = 0; i < identitiesCount; ++i)
            {
                if (identities[i].HasClaim(claimType, claimValue))
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="identity">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddIdentity(const ClaimsIdentity& identity) { identities.PushBack(identity); }

    private:
        /// <summary>保存 <c>identities</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<ClaimsIdentity> identities;
    };

}  // namespace ASL::Security::Claims
