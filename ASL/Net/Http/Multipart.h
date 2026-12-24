#pragma once

// ============================================================================
//  ASL/Net/Http/Multipart.h
//  multipart/form-data 解析（RFC 7578 / RFC 2046 的 boundary 规则）
//
//  用途
//  --------------------------------------------------------------------------
//  浏览器上传表单、以及很多 API 的"带文件的 POST"都用这个格式：
//
//      --boundary
//      Content-Disposition: form-data; name="title"
//
//      报告
//      --boundary
//      Content-Disposition: form-data; name="file"; filename="a.pdf"
//      Content-Type: application/pdf
//
//      <二进制>
//      --boundary--
//
//  与 JSON 不同，它没有长度前缀，必须靠 boundary 扫描；body 里出现"像 boundary
//  但又不完整"的字节是常态，所以扫描必须按完整分隔符（CRLF + "--" + boundary）
//  匹配。
//
//  设计
//  --------------------------------------------------------------------------
//  * 解析在内存里做一次线性扫描，不复制整个输入；
//  * boundary 提取支持带引号的形式（`boundary="----abc"`），大小写不敏感；
//  * 头部解析容忍多余空格、参数顺序任意、`name` 与 `filename` 都支持转义引号；
//  * 缺失 `Content-Disposition` 的段也会被保留（Name 为空），便于排错；
//  * 任何结构性错误（找不到结束边界、头部未以空行结束）都返回 false，
//    且不向调用方返回半截结果；
//  * 只处理 CRLF 版本（RFC 要求），但宽松接受裸 LF，避免被手工构造的请求卡住。
//
//  边界
//  --------------------------------------------------------------------------
//  * 不解析 `filename*=UTF-8''...`（RFC 5987）的百分号编码，原样保留；
//  * 不做流式解析（超大上传应在上层先落到临时文件，再按需分块解析）；
//  * 不做嵌套 multipart/mixed 的递归展开。
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../String.h"

#include <utility>

namespace ASL::Net::Http
{
    /// <summary>part 的一个原始头部。</summary>
    struct MultipartHeader final
    {
        /// <summary>头名（保持原始大小写）。</summary>
        String Name;
        /// <summary>头值（已去除首尾空白）。</summary>
        String Value;
    };

    /// <summary>multipart 的一个部分。</summary>
    struct MultipartPart final
    {
        /// <summary>Content-Disposition 的 name 参数（表单字段名）。</summary>
        String Name;
        /// <summary>Content-Disposition 的 filename 参数（有值表示文件上传）。</summary>
        String FileName;
        /// <summary>Content-Type 头的值（未声明时为空）。</summary>
        String ContentType;
        /// <summary>全部原始头部，按出现顺序。</summary>
        Collections::List<MultipartHeader> Headers;
        /// <summary>原始 body 字节（不含前后的 CRLF）。</summary>
        Collections::List<Byte> Body;

        /// <summary>是否是文件上传（有 filename）。</summary>
        /// <returns>有 filename 时 true。</returns>
        [[nodiscard]] bool IsFile() const noexcept { return !FileName.IsEmpty(); }

        /// <summary>把 body 当作 UTF-8 文本返回（不做校验）。</summary>
        /// <returns>文本；空 body 返回空串。</returns>
        [[nodiscard]] String BodyAsText() const
        {
            if (Body.IsEmpty())
            {
                return String();
            }
            return String(reinterpret_cast<const char*>(Body.Data()), Body.Count());
        }

        /// <summary>按名字查一个原始头部（大小写不敏感）。</summary>
        /// <param name="name">头名。</param>
        /// <returns>头值；不存在时返回空串。</returns>
        [[nodiscard]] String FindHeader(const String& name) const
        {
            const String lowered = name.ToLower();
            const SizeType HeadersCount = Headers.Count();
            for (SizeType index = 0; index < HeadersCount; ++index)
            {
                if (Headers[index].Name.ToLower() == lowered)
                {
                    return Headers[index].Value;
                }
            }
            return String();
        }
    };

    /// <summary>multipart/form-data 解析器。</summary>
    class MultipartParser final
    {
    private:
        /// <summary>表示"没找到"的下标。</summary>
        static constexpr SizeType NotFound = static_cast<SizeType>(-1);

        /// <summary>在字节流里查找 ASCII 子串。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">数据长度。</param>
        /// <param name="needle">待查找的串。</param>
        /// <param name="needleLength">串长。</param>
        /// <param name="start">起始位置。</param>
        /// <returns>下标，找不到返回 NotFound。</returns>
        [[nodiscard]] static SizeType FindBytes(const Byte* data, SizeType length,
                                                const char* needle, SizeType needleLength,
                                                SizeType start) noexcept
        {
            if (needleLength == 0 || start > length || needleLength > length - start)
            {
                return NotFound;
            }
            const SizeType last = length - needleLength;
            for (SizeType index = start; index <= last; ++index)
            {
                bool matched = true;
                for (SizeType offset = 0; offset < needleLength; ++offset)
                {
                    if (data[index + offset] != static_cast<Byte>(needle[offset]))
                    {
                        matched = false;
                        break;
                    }
                }
                if (matched)
                {
                    return index;
                }
            }
            return NotFound;
        }

        /// <summary>去掉首尾空白。</summary>
        /// <param name="text">输入。</param>
        /// <returns>去除后的副本。</returns>
        [[nodiscard]] static String Trim(const String& text)
        {
            SizeType begin = 0;
            SizeType end = text.Length();
            while (begin < end)
            {
                const char character = text[begin];
                if (character != ' ' && character != '\t')
                {
                    break;
                }
                ++begin;
            }
            while (end > begin)
            {
                const char character = text[end - 1];
                if (character != ' ' && character != '\t')
                {
                    break;
                }
                --end;
            }
            if (begin == 0 && end == text.Length())
            {
                return text;
            }
            return text.SubString(begin, end - begin);
        }

        /// <summary>去掉一层双引号并处理 \" 转义。</summary>
        /// <param name="text">输入值。</param>
        /// <returns>解包后的值。</returns>
        [[nodiscard]] static String Unquote(const String& text)
        {
            if (text.Length() < 2 || text[0] != '"' || text[text.Length() - 1] != '"')
            {
                return text;
            }
            String result;
            for (SizeType index = 1; index + 1 < text.Length(); ++index)
            {
                const char character = text[index];
                if (character == '\\' && index + 2 < text.Length())
                {
                    ++index;
                    result.PushBack(text[index]);
                    continue;
                }
                result.PushBack(character);
            }
            return result;
        }

        /// <summary>解析 Content-Disposition 里的 name / filename 参数。</summary>
        /// <param name="value">头的值（分号之后的部分）。</param>
        /// <param name="part">写入目标。</param>
        static void ParseDispositionParameters(const String& value, MultipartPart& part)
        {
            SizeType position = 0;
            const SizeType valueLength = value.Length();
            while (position < valueLength)
            {
                SizeType semicolon = position;
                while (semicolon < value.Length() && value[semicolon] != ';')
                {
                    ++semicolon;
                }
                const String segment = Trim(value.SubString(position, semicolon - position));
                position = semicolon < value.Length() ? semicolon + 1 : value.Length();

                SizeType equals = 0;
                while (equals < segment.Length() && segment[equals] != '=')
                {
                    ++equals;
                }
                if (equals >= segment.Length())
                {
                    continue;   // 没有等号，例如开头的 "form-data"
                }
                const String key = Trim(segment.SubString(0, equals)).ToLower();
                const String rawValue = Trim(segment.SubString(equals + 1, segment.Length() - equals - 1));
                const String parsed = Unquote(rawValue);

                if (key == String("name"))
                {
                    part.Name = parsed;
                }
                else if (key == String("filename"))
                {
                    part.FileName = parsed;
                }
            }
        }

        /// <summary>解析一段头部字节。</summary>
        /// <param name="data">头部起点。</param>
        /// <param name="length">头部长度（不含结尾空行）。</param>
        /// <param name="part">写入目标。</param>
        /// <returns>结构性错误时 false。</returns>
        [[nodiscard]] static bool ParseHeaders(const Byte* data, SizeType length, MultipartPart& part)
        {
            SizeType lineStart = 0;
            while (lineStart < length)
            {
                SizeType lineEnd = lineStart;
                // 注意边界：头部区间不含结尾空行的 CRLF，最后一行可能没有行尾，
                // 因此判断条件必须是 lineEnd < length 而不是 lineEnd + 1 < length，
                // 否则最后一行会少读一个字节（Name 的结尾引号就是这么丢的）
                while (lineEnd < length)
                {
                    if (lineEnd + 1 < length && data[lineEnd] == '\r' &&
                        data[lineEnd + 1] == '\n')
                    {
                        break;
                    }
                    ++lineEnd;
                }
                const SizeType lineLength = lineEnd - lineStart;
                if (lineLength > 0)
                {
                    const String line(reinterpret_cast<const char*>(data + lineStart), lineLength);
                    SizeType colon = 0;
                    while (colon < line.Length() && line[colon] != ':')
                    {
                        ++colon;
                    }
                    if (colon < line.Length())
                    {
                        MultipartHeader header;
                        header.Name = Trim(line.SubString(0, colon));
                        header.Value = Trim(line.SubString(colon + 1, line.Length() - colon - 1));
                        part.Headers.PushBack(header);

                        const String lowered = header.Name.ToLower();
                        if (lowered == String("content-disposition"))
                        {
                            ParseDispositionParameters(header.Value, part);
                        }
                        else if (lowered == String("content-type"))
                        {
                            part.ContentType = header.Value;
                        }
                    }
                    else
                    {
                        return false;   // 头部行没有冒号
                    }
                }
                lineStart = lineEnd + 2 <= length ? lineEnd + 2 : length;
            }
            return true;
        }

    public:
        /// <summary>从 Content-Type 头里取出 boundary。</summary>
        /// <param name="contentType">完整的 Content-Type 值。</param>
        /// <param name="boundary">输出 boundary（不含前导 "--"）。</param>
        /// <returns>找到时 true。</returns>
        [[nodiscard]] static bool TryGetBoundary(const String& contentType, String& boundary)
        {
            const String lowered = contentType.ToLower();
            const SizeType marker = lowered.IndexOf(String("boundary="));
            // IndexOf 未命中时返回 (SizeType)-1，用"不小于长度"判断即可，
            // 不必依赖具体的哨兵常量名
            if (marker >= contentType.Length())
            {
                return false;
            }
            SizeType start = marker + 9;
            if (start >= contentType.Length())
            {
                return false;
            }
            if (contentType[start] == '"')
            {
                ++start;
                SizeType end = start;
                while (end < contentType.Length() && contentType[end] != '"')
                {
                    ++end;
                }
                boundary = contentType.SubString(start, end - start);
                return !boundary.IsEmpty();
            }
            SizeType end = start;
            while (end < contentType.Length() && contentType[end] != ';')
            {
                ++end;
            }
            boundary = Trim(contentType.SubString(start, end - start));
            return !boundary.IsEmpty();
        }

        /// <summary>解析 multipart 数据。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">数据长度。</param>
        /// <param name="boundary">boundary（不含前导 "--"）。</param>
        /// <param name="parts">输出部分列表；失败时不修改。</param>
        /// <returns>结构完整时 true。</returns>
        [[nodiscard]] static bool Parse(const void* data, SizeType length, const String& boundary,
                                        Collections::List<MultipartPart>& parts)
        {
            if (data == nullptr || length == 0 || boundary.IsEmpty())
            {
                return false;
            }
            const Byte* bytes = static_cast<const Byte*>(data);

            // 分隔符形如 "--boundary"
            const String delimiter = String("--") + boundary;
            const SizeType delimiterLength = delimiter.Length();

            SizeType position = FindBytes(bytes, length, delimiter.Data(), delimiterLength, 0);
            if (position == NotFound)
            {
                return false;
            }
            position += delimiterLength;

            Collections::List<MultipartPart> collected;
            while (true)
            {
                // 结束标记：紧跟 "--"
                if (position + 1 < length && bytes[position] == '-' && bytes[position + 1] == '-')
                {
                    parts = std::move(collected);
                    return true;
                }
                // 每个分隔符后必须是换行
                if (position + 1 < length && bytes[position] == '\r' && bytes[position + 1] == '\n')
                {
                    position += 2;
                }
                else if (position < length && bytes[position] == '\n')
                {
                    position += 1;
                }
                else
                {
                    return false;
                }

                // 头部与 body 之间用空行分隔
                static const char separatorHeader[] = "\r\n\r\n";
                const SizeType headerEnd =
                    FindBytes(bytes, length, separatorHeader, 4, position);
                if (headerEnd == NotFound)
                {
                    return false;
                }
                const SizeType bodyStart = headerEnd + 4;

                // 下一个分隔符（前面带 CRLF，不属于 body）。
                // 必须**从 body 起点**开始找：body 自身可能以 "--boundary" 开头，
                // 若从头部起点开始搜，会误命中"头部结束的 CRLF + body 开头"这一段。
                const String separator = String("\r\n") + delimiter;
                const SizeType next = FindBytes(bytes, length, separator.Data(), separator.Length(),
                                                bodyStart);
                if (next == NotFound)
                {
                    return false;
                }

                MultipartPart part;
                if (!ParseHeaders(bytes + position, headerEnd - position, part))
                {
                    return false;
                }
                for (SizeType index = bodyStart; index < next; ++index)
                {
                    part.Body.PushBack(bytes[index]);
                }
                collected.PushBack(std::move(part));

                position = next + separator.Length();
            }
        }

        /// <summary>直接按 Content-Type 解析。</summary>
        /// <param name="data">数据起点。</param>
        /// <param name="length">数据长度。</param>
        /// <param name="contentType">Content-Type 头。</param>
        /// <param name="parts">输出部分列表。</param>
        /// <returns>boundary 缺失或结构错误时 false。</returns>
        [[nodiscard]] static bool ParseWithContentType(const void* data, SizeType length,
                                                       const String& contentType,
                                                       Collections::List<MultipartPart>& parts)
        {
            String boundary;
            if (!TryGetBoundary(contentType, boundary))
            {
                return false;
            }
            return Parse(data, length, boundary, parts);
        }
    };
}  // namespace ASL::Net::Http
