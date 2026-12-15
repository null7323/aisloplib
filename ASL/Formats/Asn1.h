#pragma once

// ============================================================================
//  ASL/Formats/Asn1.h
//  System.Formats.Asn1 的命名空间别名
//
//  DER 读写实现放在 Cryptography/Asn1.h（它与 RSA / X509 同属密码学基础设施），
//  这里按 .NET 的命名空间再导出一次，方便按 System.Formats.Asn1 的写法使用：
//
//      ASL::Formats::Asn1::DerReader reader(bytes);
//      ASL::Formats::Asn1::DerWriter writer;
// ============================================================================

#include "../Cryptography/Asn1.h"

namespace ASL::Formats::Asn1
{
    /// <summary>别名 <c>ASL::Cryptography::Asn1::Asn1Exception</c>：等价于声明中的目标类型。</summary>
    using ASL::Cryptography::Asn1::Asn1Exception;
    /// <summary>别名 <c>ASL::Cryptography::Asn1::DerReader</c>：等价于声明中的目标类型。</summary>
    using ASL::Cryptography::Asn1::DerReader;
    /// <summary>别名 <c>ASL::Cryptography::Asn1::DerWriter</c>：等价于声明中的目标类型。</summary>
    using ASL::Cryptography::Asn1::DerWriter;
    /// <summary>别名 <c>ASL::Cryptography::Asn1::TagClass</c>：等价于声明中的目标类型。</summary>
    using ASL::Cryptography::Asn1::TagClass;
    /// <summary>别名 <c>ASL::Cryptography::Asn1::UniversalTag</c>：等价于声明中的目标类型。</summary>
    using ASL::Cryptography::Asn1::UniversalTag;
}  // namespace ASL::Formats::Asn1
