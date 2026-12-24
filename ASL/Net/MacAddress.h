#pragma once

/// <summary>
/// ASL/Net/MacAddress.h —— 6 字节 IEEE 802 MAC（物理）地址的值类型。
/// </summary>
/// <remarks>
/// 设计要点
/// ---------------------------------------------------------------------------
/// 1. 内部只有 6 个字节，默认构造为全 0（以太网空地址），可平凡拷贝、值语义，
///    放进容器不需要任何额外分配；比较按字节逐位进行。
/// 2. TryParse 同时接受三种常见写法且大小写不敏感：
///    "AA:BB:CC:DD:EE:FF"（冒号）、"AA-BB-CC-DD-EE-FF"（连字符）、
///    "AABB.CCDD.EEFF"（点分四十六进制）。严格校验总长度与分隔符，
///    拒绝 5 段、非十六进制字符、混合分隔符和超长输入。
/// 3. ToString 固定输出 17 字符的冒号分隔大写形式，三种写法解析后结果一致，
///    便于把 MAC 地址作为规范化键写入日志或配置。
/// 4. IsMulticast / IsLocallyAdministered 判定首字节的 I/G 位（bit0）与
///    U/L 位（bit1）；广播是全 FF 的特殊组播地址，IsUnicast 因此也排除它。
/// 5. 字符串工具复用 ASL::StringView / ASL::String，字节视图复用
///    ASL::Collections::Span&lt;const Byte&gt;，不依赖 Uri 或 socket 平台头。
/// </remarks>

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/Span.h"

namespace ASL::Net
{
    /// <summary>
    /// MAC（Media Access Control）地址：固定的 6 字节序列。
    /// </summary>
    /// <remarks>
    /// 不提供任何会改变对象的解析副作用以外的操作；Remove/修改字节请通过
    /// 重新构造或重新 TryParse 完成。所有字节序均为“书写顺序”，即
    /// ToString 的第 1 组对应 bytes_[0]。
    /// </remarks>
    class MacAddress
    {
    public:
        /// <summary>MAC 地址的字节数，恒为 6。</summary>
        static constexpr SizeType ByteLength = 6;

    private:
        /// <summary>按书写顺序存放的 6 个字节。</summary>
        Byte bytes_[ByteLength];

    public:
        /// <summary>默认构造：六字节全部为 0（空地址）。</summary>
        /// <remarks>构造后 Bytes() 指向对象自身的 6 字节缓冲，无需堆分配。</remarks>
        MacAddress() noexcept
            : bytes_{}
        {}

        /// <summary>尝试解析文本为 MAC 地址，失败时保持 out 的原值不变。</summary>
        /// <remarks>
        /// 先按文本里出现的分隔符选择格式，再用“固定组数 × 固定位宽”的严格
        /// 扫描校验每一个十六进制字符与分隔位置，最后要求游标恰好走到末尾。
        /// 因此 5 段、7 段、非十六进制字符、混合分隔符、首尾空白、超长或
        /// 少字符的输入都会返回 false。字符比较大小写不敏感。
        /// </remarks>
        /// <param name="text">待解析文本；空视图或空指针按失败处理。</param>
        /// <param name="out">解析成功时写入结果，失败时保持原值。</param>
        /// <returns>文本是三种受支持格式之一时返回 true，否则返回 false。</returns>
        static bool TryParse(StringView text, MacAddress& out) noexcept
        {
            const char* data = text.Data();
            const SizeType length = text.Length();
            if (data == nullptr || length == 0)
            {
                return false;
            }

            // 由分隔符确定组宽：冒号/连字符是 6 组 2 位，点号是 3 组 4 位。
            char separator = '\0';
            SizeType groupDigits = 0;
            SizeType groupCount = 0;
            if (Contains(text, ':'))
            {
                separator = ':';
                groupDigits = 2;
                groupCount = 6;
            }
            else if (Contains(text, '-'))
            {
                separator = '-';
                groupDigits = 2;
                groupCount = 6;
            }
            else if (Contains(text, '.'))
            {
                separator = '.';
                groupDigits = 4;
                groupCount = 3;
            }
            else
            {
                return false;
            }

            Byte result[ByteLength] = {};
            SizeType cursor = 0;
            SizeType byteIndex = 0;
            for (SizeType group = 0; group < groupCount; ++group)
            {
                if (group != 0)
                {
                    if (cursor >= length || data[cursor] != separator)
                    {
                        return false;   // 分隔符缺失或混用了另一种分隔符
                    }
                    ++cursor;
                }
                for (SizeType digit = 0; digit < groupDigits; digit += 2)
                {
                    if (cursor + 1 >= length)
                    {
                        return false;   // 当前组不足 groupDigits 个十六进制字符
                    }
                    Byte high = 0;
                    Byte low = 0;
                    if (!HexDigit(data[cursor], high) || !HexDigit(data[cursor + 1], low))
                    {
                        return false;   // 非十六进制字符
                    }
                    result[byteIndex++] = static_cast<Byte>((high << 4) | low);
                    cursor += 2;
                }
            }
            if (cursor != length)
            {
                return false;           // 末尾还有多余字符（超长）
            }

            for (SizeType i = 0; i < ByteLength; ++i)
            {
                out.bytes_[i] = result[i];
            }
            return true;
        }

        /// <summary>就地把当前对象解析为文本表示的 MAC 地址，失败时保持原值不变。</summary>
        /// <remarks>等价于用一个临时对象调用双参数 TryParse 后写回 *this。</remarks>
        /// <param name="text">待解析文本，格式要求同双参数重载。</param>
        /// <returns>解析成功返回 true，格式非法返回 false。</returns>
        bool TryParse(StringView text) noexcept
        {
            MacAddress parsed;
            if (!TryParse(text, parsed))
            {
                return false;
            }
            *this = parsed;
            return true;
        }

        /// <summary>格式化为冒号分隔、两位一组、大写十六进制的 17 字符文本。</summary>
        /// <remarks>
        /// 三种输入格式解析后都产出同一字符串，可直接作为规范化键使用；
        /// 缓冲区由栈上数组提供，返回的字符串内容已拷贝，不引用本对象。
        /// </remarks>
        /// <returns>形如 "AA:BB:CC:DD:EE:FF" 的字符串。</returns>
        [[nodiscard]] String ToString() const
        {
            static const char digits[] = "0123456789ABCDEF";
            char buffer[17];
            SizeType length = 0;
            for (SizeType i = 0; i < ByteLength; ++i)
            {
                if (i != 0)
                {
                    buffer[length++] = ':';
                }
                buffer[length++] = digits[bytes_[i] >> 4];
                buffer[length++] = digits[bytes_[i] & 0x0F];
            }
            return String(buffer, length);
        }

        /// <summary>取得 6 字节的只读视图，顺序与 ToString 的分组一致。</summary>
        /// <remarks>
        /// 视图指向对象自身的缓冲，不拥有内存；对象销毁后不可再使用。
        /// 返回 const 元素类型，调用方无法借该视图修改地址。
        /// </remarks>
        /// <returns>覆盖 6 个字节的只读 Span。</returns>
        [[nodiscard]] Collections::Span<const Byte> Bytes() const noexcept
        {
            return Collections::Span<const Byte>(bytes_, ByteLength);
        }

        /// <summary>逐字节相等比较。</summary>
        /// <param name="other">另一个 MAC 地址。</param>
        /// <returns>六个字节完全相同返回 true。</returns>
        [[nodiscard]] bool operator==(const MacAddress& other) const noexcept
        {
            for (SizeType i = 0; i < ByteLength; ++i)
            {
                if (bytes_[i] != other.bytes_[i])
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>逐字节不等比较。</summary>
        /// <param name="other">另一个 MAC 地址。</param>
        /// <returns>任一字节不同返回 true。</returns>
        [[nodiscard]] bool operator!=(const MacAddress& other) const noexcept
        {
            return !(*this == other);
        }

        /// <summary>判断是否为组播地址：首字节最低位（I/G 位，bit0）为 1。</summary>
        /// <remarks>I/G = Individual/Group；为 1 表示目标是一组站点。</remarks>
        /// <returns>首字节 bit0 置位返回 true。</returns>
        [[nodiscard]] bool IsMulticast() const noexcept
        {
            return (bytes_[0] & 0x01u) != 0;
        }

        /// <summary>判断是否为本地管理地址：首字节次低位（U/L 位，bit1）为 1。</summary>
        /// <remarks>U/L = Universal/Locally Administered；为 1 表示本地分配而非 IEEE 全局唯一。</remarks>
        /// <returns>首字节 bit1 置位返回 true。</returns>
        [[nodiscard]] bool IsLocallyAdministered() const noexcept
        {
            return (bytes_[0] & 0x02u) != 0;
        }

        /// <summary>判断是否为广播地址：六个字节全为 FF。</summary>
        /// <remarks>广播是组播的特例，因此 IsBroadcast() 为真时 IsMulticast() 也一定为真。</remarks>
        /// <returns>全部字节等于 0xFF 返回 true。</returns>
        [[nodiscard]] bool IsBroadcast() const noexcept
        {
            for (SizeType i = 0; i < ByteLength; ++i)
            {
                if (bytes_[i] != 0xFFu)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>判断是否为单播（individual）地址：既非组播也非广播。</summary>
        /// <remarks>
        /// 直接以 I/G 位为准：bit0 为 0 即为单播；广播地址的 bit0 为 1，
        /// 已被 IsMulticast 排除，无需再单独判全 FF。
        /// </remarks>
        /// <returns>首字节 bit0 为 0 返回 true。</returns>
        [[nodiscard]] bool IsUnicast() const noexcept
        {
            return !IsMulticast();
        }

    private:
        /// <summary>把一个 ASCII 字符解释为 0..15 的十六进制值。</summary>
        /// <param name="character">待判定字符，大小写均可。</param>
        /// <param name="value">转换成功时写入 0..15 的数值。</param>
        /// <returns>是十六进制数字返回 true，否则返回 false 且 value 不变。</returns>
        static bool HexDigit(char character, Byte& value) noexcept
        {
            if (character >= '0' && character <= '9')
            {
                value = static_cast<Byte>(character - '0');
                return true;
            }
            if (character >= 'a' && character <= 'f')
            {
                value = static_cast<Byte>(character - 'a' + 10);
                return true;
            }
            if (character >= 'A' && character <= 'F')
            {
                value = static_cast<Byte>(character - 'A' + 10);
                return true;
            }
            return false;
        }

        /// <summary>扫描视图，判断其中是否出现指定字符。</summary>
        /// <param name="text">待扫描的视图。</param>
        /// <param name="target">目标字符。</param>
        /// <returns>出现至少一次返回 true。</returns>
        static bool Contains(StringView text, char target) noexcept
        {
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == target)
                {
                    return true;
                }
            }
            return false;
        }
    };
}  // namespace ASL::Net
