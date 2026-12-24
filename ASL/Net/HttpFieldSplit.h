// ASL/Net/HttpFieldSplit.h
// HTTP 头字段拆分
#ifndef ASL_NET_HTTPFIELDSPLIT_H
#define ASL_NET_HTTPFIELDSPLIT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>HTTP 头字段拆分工具。</summary>
    class HttpFieldSplit final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpFieldSplit() = delete;
        /// <summary>按首个冒号拆分 HTTP 头行并裁剪两侧空白。</summary>
        /// <param name="line">头行文本。</param>
        /// <param name="name">输出字段名视图。</param>
        /// <param name="value">输出字段值视图。</param>
        /// <returns>存在非空字段名返回 true。</returns>
        [[nodiscard]] static bool Split(StringView line, StringView& name, StringView& value)
        {
            name = StringView();
            value = StringView();
            SizeType colon = InvalidIndex;
            const SizeType lineLength = line.Length();
            for (SizeType i = 0; i < lineLength; ++i)
            {
                if (line[i] == ':') { colon = i; break; }
            }
            if (colon == InvalidIndex) { return false; }
            SizeType nameBegin = 0, nameEnd = colon;
            while (nameBegin < nameEnd && IsBlank(line[nameBegin])) { ++nameBegin; }
            while (nameEnd > nameBegin && IsBlank(line[nameEnd - 1])) { --nameEnd; }
            if (nameBegin == nameEnd) { return false; }
            SizeType valueBegin = colon + 1, valueEnd = line.Length();
            while (valueBegin < valueEnd && IsBlank(line[valueBegin])) { ++valueBegin; }
            while (valueEnd > valueBegin && IsBlank(line[valueEnd - 1])) { --valueEnd; }
            name = line.SubView(nameBegin, nameEnd - nameBegin);
            value = line.SubView(valueBegin, valueEnd - valueBegin);
            return true;
        }
    private:
        /// <summary>是否为空格或制表符。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>空白返回 true。</returns>
        [[nodiscard]] static bool IsBlank(char ch) noexcept
        {
            return ch == ' ' || ch == '\t';
        }
    };
}
#endif  // ASL_NET_HTTPFIELDSPLIT_H
