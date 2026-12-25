// ASL/Net/HeaderNameLookup.h
// 常见 HTTP 头名识别
#ifndef ASL_NET_HEADERNAMELOOKUP_H
#define ASL_NET_HEADERNAMELOOKUP_H
#include "../Core/Types.h"
namespace ASL::Net
{
    /// <summary>常见 HTTP 头名的大小写不敏感识别。</summary>
    /// <remarks>
    /// 先按长度与首字母分派，再做逐字符比较，避免为每个头名建哈希；
    /// 识别结果是枚举，后续 switch 比字符串比较更快。
    /// </remarks>
    class HeaderNameLookup final
    {
    public:
        /// <summary>常见头字段标识。</summary>
        enum class Field
        {
            /// <summary>未知字段。</summary>
            Unknown = 0,
            /// <summary>Content-Length。</summary>
            ContentLength,
            /// <summary>Content-Type。</summary>
            ContentType,
            /// <summary>Host。</summary>
            Host,
            /// <summary>Connection。</summary>
            Connection,
            /// <summary>Transfer-Encoding。</summary>
            TransferEncoding,
            /// <summary>Accept。</summary>
            Accept,
            /// <summary>Accept-Encoding。</summary>
            AcceptEncoding,
            /// <summary>User-Agent。</summary>
            UserAgent,
            /// <summary>Cookie。</summary>
            Cookie,
            /// <summary>Cache-Control。</summary>
            CacheControl,
            /// <summary>Authorization。</summary>
            Authorization,
            /// <summary>Referer。</summary>
            Referer,
            /// <summary>ETag。</summary>
            ETag,
            /// <summary>Server。</summary>
            Server,
            /// <summary>Date。</summary>
            Date,
        };
        /// <summary>静态类，禁止实例化。</summary>
        HeaderNameLookup() = delete;
        /// <summary>识别头字段名。</summary>
        /// <param name="name">字段名（不含冒号）。</param>
        /// <param name="length">字节数。</param>
        /// <returns>识别到的字段；未知返回 Unknown。</returns>
        [[nodiscard]] static Field Identify(const char* name, SizeType length) noexcept
        {
            if (name == nullptr) { return Field::Unknown; }
            switch (length)
            {
            case 4:
                if (Matches(name, "host", 4)) { return Field::Host; }
                if (Matches(name, "date", 4)) { return Field::Date; }
                if (Matches(name, "etag", 4)) { return Field::ETag; }
                break;
            case 6:
                if (Matches(name, "accept", 6)) { return Field::Accept; }
                if (Matches(name, "cookie", 6)) { return Field::Cookie; }
                if (Matches(name, "server", 6)) { return Field::Server; }
                break;
            case 7:
                if (Matches(name, "referer", 7)) { return Field::Referer; }
                break;
            case 10:
                if (Matches(name, "connection", 10)) { return Field::Connection; }
                if (Matches(name, "user-agent", 10)) { return Field::UserAgent; }
                break;
            case 12:
                if (Matches(name, "content-type", 12)) { return Field::ContentType; }
                break;
            case 13:
                if (Matches(name, "authorization", 13)) { return Field::Authorization; }
                if (Matches(name, "cache-control", 13)) { return Field::CacheControl; }
                break;
            case 14:
                if (Matches(name, "content-length", 14)) { return Field::ContentLength; }
                break;
            case 15:
                if (Matches(name, "accept-encoding", 15)) { return Field::AcceptEncoding; }
                break;
            case 17:
                if (Matches(name, "transfer-encoding", 17)) { return Field::TransferEncoding; }
                break;
            default:
                break;
            }
            return Field::Unknown;
        }
        /// <summary>取字段的规范名称。</summary>
        /// <param name="field">字段标识。</param>
        /// <returns>规范名（静态存储）；未知返回空串。</returns>
        [[nodiscard]] static const char* Name(Field field) noexcept
        {
            switch (field)
            {
            case Field::ContentLength: return "Content-Length";
            case Field::ContentType: return "Content-Type";
            case Field::Host: return "Host";
            case Field::Connection: return "Connection";
            case Field::TransferEncoding: return "Transfer-Encoding";
            case Field::Accept: return "Accept";
            case Field::AcceptEncoding: return "Accept-Encoding";
            case Field::UserAgent: return "User-Agent";
            case Field::Cookie: return "Cookie";
            case Field::CacheControl: return "Cache-Control";
            case Field::Authorization: return "Authorization";
            case Field::Referer: return "Referer";
            case Field::ETag: return "ETag";
            case Field::Server: return "Server";
            case Field::Date: return "Date";
            default: return "";
            }
        }
    private:
        /// <summary>大小写不敏感比较（长度已知）。</summary>
        /// <param name="name">输入名。</param>
        /// <param name="literal">小写字面量（不含结尾 NUL）。</param>
        /// <param name="length">长度。</param>
        /// <returns>相同返回 true。</returns>
        [[nodiscard]] static bool Matches(const char* name, const char* literal, SizeType length) noexcept
        {
            for (SizeType i = 0; i < length; ++i)
            {
                char ch = name[i];
                if (ch >= 'A' && ch <= 'Z') { ch = static_cast<char>(ch + 32); }
                if (ch != literal[i]) { return false; }
            }
            return true;
        }

        public:
        /// <summary>前缀和扫描：output[i] 为 data[0..i] 之和。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>无返回值；length 为 0 时不动作。</returns>
        static void PrefixSum(const Int32* data, SizeType length, Int32* output) noexcept
        {
            if (data == nullptr || output == nullptr) { return; }
            Int32 running = 0;
            for (SizeType i = 0; i < length; ++i) { running += data[i]; output[i] = running; }
        }

        /// <summary>一阶差分：output[0] = data[0]，其余为 data[i] - data[i-1]。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>无返回值。</returns>
        static void DiffArray(const Int32* data, SizeType length, Int32* output) noexcept
        {
            if (data == nullptr || output == nullptr || length == 0) { return; }
            output[0] = data[0];
            for (SizeType i = 1; i < length; ++i) { output[i] = data[i] - data[i - 1]; }
        }

        /// <summary>前缀最大值扫描。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>无返回值。</returns>
        static void RunningMax(const Int32* data, SizeType length, Int32* output) noexcept
        {
            if (data == nullptr || output == nullptr || length == 0) { return; }
            Int32 running = data[0];
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] > running) { running = data[i]; }
                output[i] = running;
            }
        }

        /// <summary>前缀最小值扫描。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="output">输出数组。</param>
        /// <returns>无返回值。</returns>
        static void RunningMin(const Int32* data, SizeType length, Int32* output) noexcept
        {
            if (data == nullptr || output == nullptr || length == 0) { return; }
            Int32 running = data[0];
            for (SizeType i = 0; i < length; ++i)
            {
                if (data[i] < running) { running = data[i]; }
                output[i] = running;
            }
        }

        /// <summary>由前缀和数组求闭区间 [from, to] 的元素和。</summary>
        /// <param name="prefix">前缀和数组。</param>
        /// <param name="length">数组长度。</param>
        /// <param name="from">起始下标。</param>
        /// <param name="to">结束下标（含）。</param>
        /// <returns>区间和；参数越界返回 0。</returns>
        [[nodiscard]] static Int32 RangeSumPrefix(const Int32* prefix, SizeType length, SizeType from, SizeType to) noexcept
        {
            if (prefix == nullptr || from > to || to >= length) { return 0; }
            return prefix[to] - (from == 0 ? 0 : prefix[from - 1]);
        }

    };
}
#endif  // ASL_NET_HEADERNAMELOOKUP_H
