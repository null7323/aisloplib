// ASL/Formats/MemcachedFrame.h
// memcached 文本协议命令行
#ifndef ASL_FORMATS_MEMCACHEDFRAME_H
#define ASL_FORMATS_MEMCACHEDFRAME_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>memcached 文本命令字段。</summary>
    struct MemcachedFrameInfo
    {
        /// <summary>命令，如 set / get / delete。</summary>
        String Command;
        /// <summary>键名。</summary>
        String Key;
        /// <summary>标志位。</summary>
        UInt32 Flags = 0;
        /// <summary>过期时间（秒）。</summary>
        UInt32 ExpiryTime = 0;
        /// <summary>数据字节数。</summary>
        SizeType DataBytes = 0;
        /// <summary>是否带 noreply 后缀。</summary>
        bool NoReply = false;
    };

    /// <summary>memcached 文本协议解析器。</summary>
    class MemcachedFrame final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MemcachedFrame() = delete;
        /// <summary>解析一行命令。</summary>
        /// <param name="line">命令行文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>命令与键齐备时返回 true。</returns>
        static bool Parse(StringView line, MemcachedFrameInfo& info)
        {
            const Collections::List<StringView> tokens = Tokenize(line);
            if (tokens.Count() < 2) { return false; }
            MemcachedFrameInfo result;
            result.Command = String(tokens[0]);
            result.Key = String(tokens[1]);
            if (tokens.Count() >= 5)
            {
                SizeType flags = 0;
                SizeType expiry = 0;
                SizeType bytes = 0;
                if (!TryParseNumber(tokens[2], flags)) { return false; }
                if (!TryParseNumber(tokens[3], expiry)) { return false; }
                if (!TryParseNumber(tokens[4], bytes)) { return false; }
                result.Flags = static_cast<UInt32>(flags);
                result.ExpiryTime = static_cast<UInt32>(expiry);
                result.DataBytes = bytes;
            }
            if (tokens.Count() >= 6 && tokens[5].Equals(StringView("noreply"))) { result.NoReply = true; }
            info = std::move(result);
            return true;
        }
        /// <summary>判断是否为存储类命令。</summary>
        /// <param name="command">命令文本。</param>
        /// <returns>set / add / replace / append / prepend 之一返回 true。</returns>
        [[nodiscard]] static bool IsStorageCommand(StringView command) noexcept
        {
            return command.Equals(StringView("set")) || command.Equals(StringView("add"))
                || command.Equals(StringView("replace")) || command.Equals(StringView("append"))
                || command.Equals(StringView("prepend"));
        }
    private:
        /// <summary>按空格切分命令行，忽略空白片段。</summary>
        /// <param name="line">命令行文本。</param>
        /// <returns>词元列表。</returns>
        static Collections::List<StringView> Tokenize(StringView line)
        {
            Collections::List<StringView> tokens;
            SizeType index = 0;
            const SizeType lineLength = line.Length();
            while (index < lineLength)
            {
                while (index < line.Length() && IsSpace(line[index])) { ++index; }
                const SizeType start = index;
                while (index < line.Length() && !IsSpace(line[index])) { ++index; }
                if (index > start) { tokens.PushBack(line.SubView(start, index - start)); }
            }
            return tokens;
        }
        /// <summary>判断字符是否为空白。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>空格、回车或换行返回 true。</returns>
        [[nodiscard]] static bool IsSpace(char ch) noexcept
        {
            return ch == ' ' || ch == '\r' || ch == '\n' || ch == '\t';
        }
        /// <summary>把纯数字文本转成整数。</summary>
        /// <param name="text">文本。</param>
        /// <param name="value">输出数值。</param>
        /// <returns>全为数字时返回 true。</returns>
        static bool TryParseNumber(StringView text, SizeType& value) noexcept
        {
            if (text.IsEmpty()) { return false; }
            SizeType result = 0;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                const char ch = text[index];
                if (ch < '0' || ch > '9') { return false; }
                result = result * 10 + static_cast<SizeType>(ch - '0');
            }
            value = result;
            return true;
        }
    };
}
#endif  // ASL_FORMATS_MEMCACHEDFRAME_H
