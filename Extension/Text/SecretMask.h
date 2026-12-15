#pragma once

// ============================================================================
//  Extension/SecretMask.h
//  敏感信息脱敏（日志 / 工单 / 前端展示）
//
//  内容
//  --------------------------------------------------------------------------
//    Mask       —— 通用掩码：保留左右若干字节，中间替换为掩码字符
//    Email      —— a***@example.com
//    Phone      —— 138****8000
//    IdCard     —— 前 6 后 4
//    BankCard   —— 只保留后 4 位
//    Token      —— 前 4 后 4
//    Name       —— 保留第一个字符（按 UTF-8 码点），其余每个码点一个 '*'
//
//  约定
//  --------------------------------------------------------------------------
//    * 除 Name 外都按**字节**处理，适合邮箱 / 手机号 / 卡号等 ASCII 场景；
//      含非 ASCII 的通用文本请先按码点切分再调用 Mask；
//    * 输入过短（保留位数之和 ≥ 长度）时全部替换为掩码，避免泄漏；
//    * 空输入返回空串；不修改入参，不做格式校验（Invalid 输入按普通文本处理）。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <string>

namespace ASL::Utility
{
    /// <summary>敏感信息脱敏工具。</summary>
    class SecretMask final
    {
    private:
        /// <summary>std::string 转 String。</summary>
        /// <param name="text">输入。</param>
        /// <returns>String。</returns>
        [[nodiscard]] static String ToXclString(const std::string& text)
        {
            return String(text.data(), text.size());
        }

        /// <summary>判断是否为 UTF-8 续字节。</summary>
        /// <param name="byte">字节。</param>
        /// <returns>续字节时 true。</returns>
        [[nodiscard]] static bool IsContinuation(unsigned char byte) noexcept
        {
            return (byte & 0xC0) == 0x80;
        }

    public:
        /// <summary>通用掩码。</summary>
        /// <param name="text">原文。</param>
        /// <param name="keepLeft">左侧保留字节数。</param>
        /// <param name="keepRight">右侧保留字节数。</param>
        /// <param name="mask">掩码字符。</param>
        /// <returns>脱敏文本。</returns>
        [[nodiscard]] static String Mask(const String& text, SizeType keepLeft,
                                         SizeType keepRight, char mask = '*')
        {
            if (text.IsEmpty()) { return String(); }
            const std::string source(text.Data(), text.Length());
            if (keepLeft + keepRight >= source.size())
            {
                return ToXclString(std::string(source.size(), mask));
            }
            std::string result;
            result.reserve(source.size());
            result.append(source, 0, keepLeft);
            result.append(source.size() - keepLeft - keepRight, mask);
            result.append(source, source.size() - keepRight, keepRight);
            return ToXclString(result);
        }

        /// <summary>邮箱脱敏：本地部分首字符 + ***，域名保留。</summary>
        /// <param name="email">邮箱。</param>
        /// <returns>脱敏邮箱。</returns>
        [[nodiscard]] static String Email(const String& email)
        {
            if (email.IsEmpty()) { return String(); }
            const std::string source(email.Data(), email.Length());
            const SizeType at = source.find('@');
            if (at == std::string::npos || at == 0 || at + 1 >= source.size())
            {
                return Mask(email, 1, 1);
            }
            const std::string domain = source.substr(at);
            if (at == 1) { return ToXclString(std::string("*") + domain); }
            return ToXclString(source.substr(0, 1) + "***" + domain);
        }

        /// <summary>手机号脱敏（前 3 后 4）。</summary>
        /// <param name="phone">号码。</param>
        /// <returns>脱敏号码。</returns>
        [[nodiscard]] static String Phone(const String& phone)
        {
            if (phone.Length() <= 7) { return Mask(phone, 1, 1); }
            return Mask(phone, 3, 4);
        }

        /// <summary>身份证脱敏（前 6 后 4）。</summary>
        /// <param name="id">证件号。</param>
        /// <returns>脱敏证件号。</returns>
        [[nodiscard]] static String IdCard(const String& id)
        {
            if (id.Length() <= 10) { return Mask(id, 1, 1); }
            return Mask(id, 6, 4);
        }

        /// <summary>银行卡脱敏（只留后 4 位）。</summary>
        /// <param name="card">卡号。</param>
        /// <returns>脱敏卡号。</returns>
        [[nodiscard]] static String BankCard(const String& card)
        {
            return Mask(card, 0, 4);
        }

        /// <summary>令牌脱敏（前 4 后 4）。</summary>
        /// <param name="token">令牌。</param>
        /// <returns>脱敏令牌。</returns>
        [[nodiscard]] static String Token(const String& token)
        {
            if (token.Length() <= 8) { return Mask(token, 1, 1); }
            return Mask(token, 4, 4);
        }

        /// <summary>姓名脱敏（保留首个码点，其余每个码点一个 *）。</summary>
        /// <param name="name">姓名。</param>
        /// <returns>脱敏姓名。</returns>
        [[nodiscard]] static String Name(const String& name)
        {
            if (name.IsEmpty()) { return String(); }
            const std::string source(name.Data(), name.Length());
            SizeType firstLength = 1;
            const unsigned char first = static_cast<unsigned char>(source[0]);
            if ((first & 0xE0) == 0xC0) { firstLength = 2; }
            else if ((first & 0xF0) == 0xE0) { firstLength = 3; }
            else if ((first & 0xF8) == 0xF0) { firstLength = 4; }
            if (firstLength > source.size()) { firstLength = 1; }
            std::string result = source.substr(0, firstLength);
            for (SizeType i = firstLength; i < source.size(); ++i)
            {
                if (!IsContinuation(static_cast<unsigned char>(source[i])))
                {
                    result.push_back('*');
                }
            }
            return ToXclString(result);
        }
    };
}
