// ASL/Net/HttpMultipartBuild.h
// multipart/form-data 报文构建工具
#ifndef ASL_NET_HTTPMULTIPARTBUILD_H
#define ASL_NET_HTTPMULTIPARTBUILD_H
#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Runtime/Convert.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <utility>
namespace ASL::Net
{
    /// <summary>multipart/form-data 报文构建工具。</summary>
    class HttpMultipartBuild final
    {
    public:
        /// <summary>静态工具类，禁止实例化。</summary>
        HttpMultipartBuild() = delete;

        /// <summary>由种子生成确定性 multipart 边界字符串。</summary>
        /// <param name="seed">种子值。</param>
        /// <returns>边界文本（不含前导双横线）。</returns>
        [[nodiscard]] static String Boundary(UInt32 seed) noexcept
        {
            UInt32 x = seed ^ 0xA5A5A5A5u;
            static const char kHex[] = "0123456789abcdef";
            char buf[24];
            for (SizeType i = 0; i < 24; ++i)
            {
                x ^= x << 13; x ^= x >> 17; x ^= x << 5;
                buf[i] = kHex[x & 0xFu];
            }
            return String("----ASLBoundary") + String(buf, 24);
        }

        /// <summary>构造单个 multipart 文本部件。</summary>
        /// <param name="name">表单字段名。</param>
        /// <param name="body">部件内容。</param>
        /// <param name="boundary">边界文本。</param>
        /// <returns>部件文本（含首尾 CRLF）。</returns>
        [[nodiscard]] static String Part(StringView name, StringView body, StringView boundary) noexcept
        {
            return String("--") + String(boundary) + String("\r\nContent-Disposition: form-data; name=\"") +
                   String(name) + String("\"\r\n\r\n") + String(body) + String("\r\n");
        }

        /// <summary>构造带文件名与内容类型的 multipart 文件部件。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="filename">文件名。</param>
        /// <param name="contentType">MIME 类型。</param>
        /// <param name="body">文件内容。</param>
        /// <param name="boundary">边界文本。</param>
        /// <returns>文件部件文本。</returns>
        [[nodiscard]] static String FilePart(StringView name, StringView filename, StringView contentType, StringView body, StringView boundary) noexcept
        {
            return String("--") + String(boundary) + String("\r\nContent-Disposition: form-data; name=\"") +
                   String(name) + String("\"; filename=\"") + String(filename) + String("\"\r\nContent-Type: ") +
                   String(contentType) + String("\r\n\r\n") + String(body) + String("\r\n");
        }

        /// <summary>构造 multipart 结束边界行。</summary>
        /// <param name="boundary">边界文本。</param>
        /// <returns>结束行文本。</returns>
        [[nodiscard]] static String Close(StringView boundary) noexcept
        {
            return String("--") + String(boundary) + String("--\r\n");
        }

        /// <summary>构造 multipart/form-data 的 Content-Type 头值。</summary>
        /// <param name="boundary">边界文本。</param>
        /// <returns>Content-Type 头值。</returns>
        [[nodiscard]] static String ContentType(StringView boundary) noexcept
        {
            return String("multipart/form-data; boundary=") + String(boundary);
        }

    };
}
#endif  // ASL_NET_HTTPMULTIPARTBUILD_H
