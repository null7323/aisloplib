// ASL/Formats/EthereumAddress.h
// 以太坊 0x 十六进制地址
#ifndef ASL_FORMATS_ETHEREUMADDRESS_H
#define ASL_FORMATS_ETHEREUMADDRESS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>以太坊地址字段。</summary>
    struct EthereumAddressInfo
    {
        /// <summary>去掉 0x 前缀的小写十六进制（40 个字符）。</summary>
        String Hex;
        /// <summary>原文是否带 0x 前缀。</summary>
        bool HasPrefix = false;
        /// <summary>是否大小写混写（EIP-55 校验和形态）。</summary>
        bool IsChecksummed = false;
        /// <summary>是否合法。</summary>
        bool IsValid = false;
    };

    /// <summary>以太坊地址校验与规范化。</summary>
    /// <remarks>
    /// 地址是 20 字节，文本为可选的 0x 前缀加 40 个十六进制字符。
    /// EIP-55 的校验和需要 Keccak-256，本库不做哈希，只按"是否混用大小写"
    /// 识别校验和形态（混写才可能是校验和地址）。
    /// </remarks>
    class EthereumAddress final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        EthereumAddress() = delete;

        /// <summary>十六进制部分长度。</summary>
        static constexpr SizeType HexLength = 40;

        /// <summary>校验地址长度与字符集。</summary>
        /// <param name="address">地址文本，可带 0x 前缀。</param>
        /// <returns>恰好 40 个十六进制字符返回 true。</returns>
        static bool Validate(StringView address) noexcept
        {
            const StringView text = address.Trim();
            if (!LengthOk(text)) { return false; }
            const StringView hex = text.SubString(text.Length() - HexLength);
            for (SizeType index = 0; index < hex.Length(); ++index)
            {
                if (HexValue(hex.Data()[index]) < 0) { return false; }
            }
            return true;
        }

        /// <summary>规范化成不带前缀的小写十六进制。</summary>
        /// <param name="address">地址文本。</param>
        /// <returns>小写十六进制；非法地址返回空串。</returns>
        static String Normalize(StringView address)
        {
            if (!Validate(address)) { return String(); }
            const StringView text = address.Trim();
            const StringView hex = text.SubString(text.Length() - HexLength);
            String result;
            for (SizeType index = 0; index < hex.Length(); ++index)
            {
                const char ch = hex.Data()[index];
                result.PushBack(ch >= 'A' && ch <= 'F' ? static_cast<char>(ch + 32) : ch);
            }
            return result;
        }

        /// <summary>判断是否是混合大小写（校验和式）地址。</summary>
        /// <param name="address">地址文本。</param>
        /// <returns>合法地址且同时含大小写字母返回 true。</returns>
        static bool IsChecksummed(StringView address) noexcept
        {
            if (!Validate(address)) { return false; }
            const StringView text = address.Trim();
            const StringView hex = text.SubString(text.Length() - HexLength);
            bool hasLower = false;
            bool hasUpper = false;
            for (SizeType index = 0; index < hex.Length(); ++index)
            {
                const char ch = hex.Data()[index];
                if (ch >= 'a' && ch <= 'f') { hasLower = true; }
                else if (ch >= 'A' && ch <= 'F') { hasUpper = true; }
            }
            return hasLower && hasUpper;
        }

        /// <summary>解析地址各字段。</summary>
        /// <param name="address">地址文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>合法返回 true。</returns>
        static bool Parse(StringView address, EthereumAddressInfo& info)
        {
            if (!Validate(address)) { return false; }
            const StringView text = address.Trim();
            EthereumAddressInfo result;
            result.HasPrefix = text.Length() == HexLength + 2;
            result.Hex = Normalize(text);
            result.IsChecksummed = IsChecksummed(text);
            result.IsValid = true;
            info = std::move(result);
            return true;
        }

    private:
        /// <summary>检查长度与 0x 前缀形态。</summary>
        /// <param name="text">地址文本。</param>
        /// <returns>恰好 40 位，或 0x 前缀加 40 位时返回 true。</returns>
        static bool LengthOk(StringView text) noexcept
        {
            if (text.Length() == HexLength) { return true; }
            return text.Length() == HexLength + 2 && text.Data()[0] == '0'
                && (text.Data()[1] == 'x' || text.Data()[1] == 'X');
        }

        /// <summary>十六进制字符转数值。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>0-15；非法返回 -1。</returns>
        static int HexValue(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
            if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
            return -1;
        }
    };
}
#endif  // ASL_FORMATS_ETHEREUMADDRESS_H
