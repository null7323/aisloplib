// ASL/Net/PortListKernels.h
// 端口列表解析与匹配内核
#ifndef ASL_NET_PORTLISTKERNELS_H
#define ASL_NET_PORTLISTKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>端口列表解析与匹配内核内核。</summary>
    class PortListKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PortListKernels() = delete;
        /// <summary>解析逗号分隔端口号及区间（如 80,443,8000-8010）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="ports">输出端口数组。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>展开后端口数，格式或容量非法返回 0。</returns>
        static SizeType Parse(StringView text, UInt16* ports, SizeType capacity)
        {
            if (text.IsEmpty()) { return 0; }
            SizeType written = 0, i = 0;
            const SizeType textLength = text.Length();
            while (i < textLength)
            {
                const SizeType start = i;
                UInt32 low = 0;
                while (i < text.Length() && text[i] >= '0' && text[i] <= '9')
                {
                    low = low * 10u + static_cast<UInt32>(text[i] - '0');
                    ++i;
                    if (low > 65535u) { return 0; }
                }
                if (i == start) { return 0; }
                UInt32 high = low;
                if (i < text.Length() && text[i] == '-')
                {
                    ++i;
                    const SizeType hstart = i;
                    high = 0;
                    while (i < text.Length() && text[i] >= '0' && text[i] <= '9')
                    {
                        high = high * 10u + static_cast<UInt32>(text[i] - '0');
                        ++i;
                        if (high > 65535u) { return 0; }
                    }
                    if (i == hstart || high < low) { return 0; }
                }
                if (high - low + 1u > capacity - written) { return 0; }
                for (UInt32 p = low; p <= high; ++p) { ports[written++] = static_cast<UInt16>(p); }
                if (i < text.Length())
                {
                    if (text[i] != ',') { return 0; }
                    ++i;
                    if (i == text.Length()) { return 0; }
                }
            }
            return written;
        }
        /// <summary>判断端口列表中是否包含目标端口。</summary>
        /// <param name="ports">端口数组。</param>
        /// <param name="count">元素数。</param>
        /// <param name="target">目标端口。</param>
        /// <returns>包含返回 true。</returns>
        [[nodiscard]] static bool Contains(const UInt16* ports, SizeType count, UInt16 target) noexcept
        {
            for (SizeType i = 0; i < count; ++i)
            {
                if (ports[i] == target) { return true; }
            }
            return false;
        }
        /// <summary>把端口数组格式化为逗号分隔文本。</summary>
        /// <param name="ports">端口数组。</param>
        /// <param name="count">元素数。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Format(const UInt16* ports, SizeType count, String& output)
        {
            output.Clear();
            output.Reserve(count);
            char digits[5];
            for (SizeType i = 0; i < count; ++i)
            {
                if (i > 0) { output.PushBack(','); }
                UInt32 v = ports[i]; SizeType n = 0;
                do { digits[n++] = static_cast<char>('0' + v % 10u); v /= 10u; } while (v != 0);
                while (n > 0) { output.PushBack(digits[--n]); }
            }
            return output.Length();
        }
    };
}
#endif  // ASL_NET_PORTLISTKERNELS_H
