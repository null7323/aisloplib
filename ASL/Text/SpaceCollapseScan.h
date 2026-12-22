// ASL/Text/SpaceCollapseScan.h
// 就地折叠连续空白
#ifndef ASL_TEXT_SPACECOLLAPSESCAN_H
#define ASL_TEXT_SPACECOLLAPSESCAN_H
#include "../Core/Types.h"
namespace ASL::Text
{
    /// <summary>把连续空白折叠为单个空格（就地）。</summary>
    /// <remarks>
    /// 读写下标分离，单遍扫描即可完成；不分配内存，
    /// 折叠结果始终不长于输入，因此可以直接写回原缓冲。
    /// </remarks>
    class SpaceCollapseScan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SpaceCollapseScan() = delete;
        /// <summary>就地折叠空白，返回新长度。</summary>
        /// <param name="data">字符缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="trimEnds">是否同时去掉首尾空白。</param>
        /// <returns>折叠后的长度。</returns>
        static SizeType Collapse(char* data, SizeType length, bool trimEnds) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType written = 0;
            bool pendingSpace = false;
            for (SizeType i = 0; i < length; ++i)
            {
                if (IsSpace(data[i]))
                {
                    pendingSpace = true;
                    continue;
                }
                if (pendingSpace)
                {
                    if (!trimEnds || written > 0) { data[written++] = ' '; }
                    pendingSpace = false;
                }
                data[written++] = data[i];
            }
            return written;
        }
        /// <summary>统计折叠后需要的字节数（不修改输入）。</summary>
        /// <param name="data">字符缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="trimEnds">是否去掉首尾空白。</param>
        /// <returns>折叠后的长度。</returns>
        [[nodiscard]] static SizeType CollapsedLength(const char* data, SizeType length,
                                                     bool trimEnds) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType written = 0;
            bool pendingSpace = false;
            for (SizeType i = 0; i < length; ++i)
            {
                if (IsSpace(data[i]))
                {
                    pendingSpace = true;
                    continue;
                }
                if (pendingSpace && (!trimEnds || written > 0)) { ++written; }
                pendingSpace = false;
                ++written;
            }
            return written;
        }
    private:
        /// <summary>ASCII 空白判定。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>是空白返回 true。</returns>
        [[nodiscard]] static bool IsSpace(char ch) noexcept
        {
            return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\v' || ch == '\f';
        }
    };
}
#endif  // ASL_TEXT_SPACECOLLAPSESCAN_H
