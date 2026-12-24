// ASL/Net/UrlScanKernels.h
// URL 百分号编码与结构扫描内核
#ifndef ASL_NET_URLSCANKERNELS_H
#define ASL_NET_URLSCANKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>URL 百分号编码与结构扫描内核工具。</summary>
    class UrlScanKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        UrlScanKernels() = delete;
        /// <summary>对 URL 文本做百分号编码。</summary>
        /// <param name="input">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <param name="encodeSlash">是否编码 '/'。</param>
        /// <returns>输出字节数。</returns>
        static SizeType PercentEncode(StringView input, String& output, bool encodeSlash = false)
        {
            output.Clear();
            output.Reserve(input.Length());
            static const char hex[] = "0123456789ABCDEF";
            const SizeType inputLength = input.Length();
            for (SizeType i = 0; i < inputLength; ++i)
            {
                const unsigned char ch = static_cast<unsigned char>(input[i]);
                const bool unreserved = (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
                    (ch >= '0' && ch <= '9') || ch == '-' || ch == '_' || ch == '.' || ch == '~';
                if (unreserved || (ch == '/' && !encodeSlash)) { output.PushBack(static_cast<char>(ch)); continue; }
                output.PushBack('%');
                output.PushBack(hex[ch >> 4]);
                output.PushBack(hex[ch & 0x0Fu]);
            }
            return output.Length();
        }
        /// <summary>百分号解码（'+' 保持字面量）。</summary>
        /// <param name="input">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>编码合法返回 true。</returns>
        [[nodiscard]] static bool PercentDecode(StringView input, String& output)
        {
            output.Clear();
            output.Reserve(input.Length());
            const SizeType inputLength = input.Length();
            for (SizeType i = 0; i < inputLength; ++i)
            {
                if (input[i] != '%') { output.PushBack(input[i]); continue; }
                if (i + 2 >= input.Length()) { output.Clear(); return false; }
                const int high = Hex(input[i + 1]);
                const int low = Hex(input[i + 2]);
                if (high < 0 || low < 0) { output.Clear(); return false; }
                output.PushBack(static_cast<char>((high << 4) | low));
                i += 2;
            }
            return true;
        }
        /// <summary>判断 URL 是否带合法协议前缀。</summary>
        /// <param name="url">URL 文本。</param>
        /// <returns>存在协议返回 true。</returns>
        [[nodiscard]] static bool HasScheme(StringView url) noexcept
        {
            if (url.IsEmpty() || !IsAlpha(url[0])) { return false; }
            for (SizeType i = 1; i < url.Length(); ++i)
            {
                const char ch = url[i];
                if (ch == ':') { return true; }
                if (ch == '/' || ch == '?' || ch == '#') { return false; }
                if (!IsAlpha(ch) && !(ch >= '0' && ch <= '9') &&
                    ch != '+' && ch != '-' && ch != '.') { return false; }
            }
            return false;
        }
        /// <summary>提取 URL 的路径部分。</summary>
        /// <param name="url">URL 文本。</param>
        /// <returns>路径视图；不存在返回空视图。</returns>
        [[nodiscard]] static StringView ExtractPath(StringView url) noexcept
        {
            SizeType start = 0;
            for (SizeType i = 0; i + 2 < url.Length(); ++i)
            {
                if (url[i] == ':' && url[i + 1] == '/' && url[i + 2] == '/')
                {
                    start = i + 3;
                    break;
                }
            }
            if (start == 0 && url.Length() >= 2 && url[0] == '/' && url[1] == '/') { start = 2; }
            if (start == 0) { return url; }
            SizeType i = start;
            while (i < url.Length() && url[i] != '/' && url[i] != '?' && url[i] != '#') { ++i; }
            if (i >= url.Length() || url[i] != '/') { return StringView(); }
            SizeType end = i;
            while (end < url.Length() && url[end] != '?' && url[end] != '#') { ++end; }
            return url.SubView(i, end - i);
        }
        /// <summary>提取 URL 的查询串（不含 '?'）。</summary>
        /// <param name="url">URL 文本。</param>
        /// <returns>查询串视图。</returns>
        [[nodiscard]] static StringView ExtractQuery(StringView url) noexcept
        {
            SizeType question = InvalidIndex;
            const SizeType urlLength = url.Length();
            for (SizeType i = 0; i < urlLength; ++i)
            {
                if (url[i] == '?') { question = i; break; }
                if (url[i] == '#') { return StringView(); }
            }
            if (question == InvalidIndex) { return StringView(); }
            SizeType end = question + 1;
            while (end < url.Length() && url[end] != '#') { ++end; }
            return url.SubView(question + 1, end - question - 1);
        }
    private:
        /// <summary>十六进制字符转数值。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>0-15 或 -1。</returns>
        [[nodiscard]] static int Hex(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'f') { return ch - 'a' + 10; }
            if (ch >= 'A' && ch <= 'F') { return ch - 'A' + 10; }
            return -1;
        }
        /// <summary>判断 ASCII 字母。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>字母返回 true。</returns>
        [[nodiscard]] static bool IsAlpha(char ch) noexcept
        {
            return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
        }
    };
}
#endif  // ASL_NET_URLSCANKERNELS_H
