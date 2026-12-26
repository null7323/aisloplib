#pragma once

// ============================================================================
//  ASL/Security/Security.h
//  Security 门类汇总头（对应 System.Security.*）
//
//    * Principal.h —— System.Security.Principal
//                     IIdentity / IPrincipal / GenericIdentity / GenericPrincipal
//                     WindowsIdentity / WindowsPrincipal / WindowsImpersonationContext
//                     （Windows 部分由 ASL_ENABLE_PLATFORM_BINDINGS 控制）
//    * Claims.h —— System.Security.Claims（Claim / ClaimsIdentity / ClaimsPrincipal）
//    * Cryptography/X509Certificates.h —— System.Security.Cryptography.X509Certificates
//                     X509Certificate2（DER/PEM 解析、指纹、RSA 验签）
//
//  说明
//  --------------------------------------------------------------------------
//  密码学不在这里：AES / SHA / RSA 等属于 ASL::Cryptography
//  （对应 System.Security.Cryptography）。
//
//  本库补充
//  --------------------------------------------------------------------------
//    PasswordHasher —— PBKDF2-SHA256 口令哈希：加盐、PHC 记录、恒定时间校验、
//                      重哈希判定（.NET 只有裸的 Rfc2898DeriveBytes）
// ============================================================================

#include "PasswordHasher.h"
#include "Principal.h"
#include "Claims.h"
#include "AccessControl/AccessControl.h"
#include "Cryptography/X509Certificates.h"
#include "PasswordStrength.h"
#include "AclScanPerfKernels.h"
