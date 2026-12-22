// ASL/Formats/MultipartFormData.h
// multipart/form-data 请求体骨架
#ifndef ASL_FORMATS_MULTIPARTFORMDATA_H
#define ASL_FORMATS_MULTIPARTFORMDATA_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>multipart/form-data 摘要字段。</summary>
    struct MultipartFormDataInfo
    {
        /// <summary>从 Content-Type 取出的 boundary 值。</summary>
        String Boundary;
        /// <summary>各 part 的 name 属性（按出现顺序）。</summary>
        Collections::List<String> Names;
        /// <summary>part 总数，含解析不出 name 的 part。</summary>
        SizeType PartCount = 0;
    };

    /// <summary>multipart/form-data 解析器。</summary>
    /// <remarks>
    /// Content-Type 形如 multipart/form-data; boundary=----X1，boundary 可能带引号。
    /// 正文里每个 part 以 "--boundary" 开始，之后是头部与空行，再是内容；
    /// 结尾分隔符是 "--boundary--"。这里只统计 part 数量与 name，不保存内容。
    /// </remarks>
    class MultipartFormData final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MultipartFormData() = delete;

        /// <summary>解析 multipart 请求。</summary>
        /// <param name="contentType">Content-Type 头值。</param>
        /// <param name="body">请求体字节。</param>
        /// <param name="info">输出摘要。</param>
        /// <returns>part 数量；boundary 缺失返回 0。</returns>
        static SizeType Parse(StringView contentType, StringView body, MultipartFormDataInfo& info)
        {
            MultipartFormDataInfo result;
            result.Boundary = ExtractBoundary(contentType);
            if (result.Boundary.IsEmpty()) { return 0; }
            String marker("--");
            marker.Append(result.Boundary);
            StringView cursor = body;
            SizeType position = cursor.IndexOf(marker.View());
            while (position != StringView::NPos)
            {
                const SizeType partStart = position + marker.Length();
                const SizeType next = cursor.IndexOf(marker.View(), partStart);
                const SizeType partEnd = next == StringView::NPos ? cursor.Length() : next;
                if (partStart >= partEnd) { break; }
                const StringView part = cursor.SubString(partStart, partEnd - partStart);
                if (part.StartsWith(StringView("--"))) { break; }
                const String name = PartName(part);
                if (!name.IsEmpty()) { result.Names.PushBack(name); }
                ++result.PartCount;
                position = next;
            }
            info = std::move(result);
            return info.PartCount;
        }

        /// <summary>从 Content-Type 取 boundary 参数。</summary>
        /// <param name="contentType">Content-Type 头值。</param>
        /// <returns>boundary 值；不存在返回空串。</returns>
        static String ExtractBoundary(StringView contentType)
        {
            const StringView key("boundary=");
            const SizeType position = contentType.IndexOf(key);
            if (position == StringView::NPos) { return String(); }
            StringView value = contentType.SubString(position + key.Length()).Trim();
            if (value.Length() >= 2 && value.Data()[0] == '"')
            {
                const SizeType close = value.IndexOf('"', 1);
                return String(close == StringView::NPos ? value.SubString(1) : value.SubString(1, close - 1));
            }
            const SizeType semicolon = value.IndexOf(';');
            if (semicolon != StringView::NPos) { value = value.SubString(0, semicolon); }
            return String(value.Trim());
        }

    private:
        /// <summary>取 part 头里的 name 属性。</summary>
        /// <param name="part">part 文本。</param>
        /// <returns>属性值；不存在返回空串。</returns>
        static String PartName(StringView part)
        {
            const StringView key("name=\"");
            const SizeType position = part.IndexOf(key);
            if (position == StringView::NPos) { return String(); }
            const SizeType start = position + key.Length();
            const SizeType close = part.IndexOf('"', start);
            if (close == StringView::NPos) { return String(); }
            return String(part.SubString(start, close - start));
        }
    };
}
#endif  // ASL_FORMATS_MULTIPARTFORMDATA_H
