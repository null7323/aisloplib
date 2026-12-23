// ASL/Net/MacKernels.h
// MAC 地址解析与分类内核
#ifndef ASL_NET_MACKERNELS_H
#define ASL_NET_MACKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>MAC 地址解析与分类内核工具。</summary>
    class MacKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MacKernels() = delete;
        /// <summary>解析冒号或连字符分隔的 MAC 地址。</summary>
        /// <param name="text">MAC 文本。</param>
        /// <param name="address">输出 6 字节地址。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool ParseMac(StringView text, UInt8 address[6]) noexcept
        {
            if (address == nullptr || text.Length() != 17) { return false; }
            const char separator = text[2];
            if (separator != ':' && separator != '-') { return false; }
            for (SizeType group = 0; group < 6; ++group)
            {
                const SizeType offset = group * 3;
                if (group > 0 && text[offset - 1] != separator) { return false; }
                const int high = Nibble(text[offset]);
                const int low = Nibble(text[offset + 1]);
                if (high < 0 || low < 0) { return false; }
                address[group] = static_cast<UInt8>((high << 4) | low);
            }
            return true;
        }
        /// <summary>格式化 MAC 地址为冒号分隔文本。</summary>
        /// <param name="address">6 字节地址。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <param name="upper">是否大写。</param>
        /// <returns>输出字节数（固定 17）。</returns>
        static SizeType FormatMac(const UInt8 address[6], String& output, bool upper = false)
        {
            output.Clear();
            const char* digits = upper ? "0123456789ABCDEF" : "0123456789abcdef";
            for (SizeType i = 0; i < 6; ++i)
            {
                if (i > 0) { output.PushBack(':'); }
                output.PushBack(digits[address[i] >> 4]);
                output.PushBack(digits[address[i] & 0x0Fu]);
            }
            return output.Length();
        }
        /// <summary>判断是否为组播 MAC（首字节最低位为 1）。</summary>
        /// <param name="address">6 字节地址。</param>
        /// <returns>组播返回 true。</returns>
        [[nodiscard]] static bool IsMulticast(const UInt8 address[6]) noexcept
        {
            return (address[0] & 1u) != 0;
        }
        /// <summary>判断是否为本地管理 MAC（首字节次低位为 1）。</summary>
        /// <param name="address">6 字节地址。</param>
        /// <returns>本地管理返回 true。</returns>
        [[nodiscard]] static bool IsLocallyAdministered(const UInt8 address[6]) noexcept
        {
            return (address[0] & 2u) != 0;
        }
        /// <summary>把 6 字节 MAC 地址按大端组装为 48 位整数。</summary>
        /// <param name="address">6 字节地址。</param>
        /// <returns>48 位整数值。</returns>
        [[nodiscard]] static UInt64 ToUInt64(const UInt8 address[6]) noexcept
        {
            UInt64 value = 0;
            for (SizeType i = 0; i < 6; ++i) { value = (value << 8) | address[i]; }
            return value;
        }
    private:
        /// <summary>十六进制字符转数值。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>0-15 或 -1。</returns>
        [[nodiscard]] static int Nibble(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
            if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
            return -1;
        }
    };
}
#endif  // ASL_NET_MACKERNELS_H
