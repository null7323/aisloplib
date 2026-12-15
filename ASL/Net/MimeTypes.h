#pragma once

// ============================================================================
//  ASL/Net/MimeTypes.h
//  扩展名 ↔ MIME 类型（静态文件服务 / 上传校验的常用映射）
//
//  内容
//  --------------------------------------------------------------------------
//    ForExtension(pathOrExtension)    "a/b/index.html" / ".html" / "html" → text/html
//    ExtensionFor(mimeType)           text/html → ".html"（未知返回空串）
//    StripParameters(mimeType)        去掉 "; charset=utf-8" 之类的参数
//    TryGetCharset(mimeType, out)     取参数里的 charset
//    WithCharset(mimeType, charset)   拼出 "text/html; charset=utf-8"
//    IsText(mimeType)                 text/* 与若干文本型 application/*
//    AreEquivalent(left, right)       忽略大小写与参数后比较
//
//  约定
//  --------------------------------------------------------------------------
//  * 输入大小写不敏感；扩展名可带前导点，也可以直接给完整文件名；
//  * 未知扩展名统一返回 application/octet-stream（HTTP 的安全默认值），
//    而不是空串——空 Content-Type 会让浏览器自行嗅探，反而不安全；
//  * 表内只收录常见类型，宁可落到 octet-stream 也不猜；
//  * 本模块不做"内容嗅探"，只按名字映射；安全场景请勿仅凭扩展名信任内容。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Net
{
    /// <summary>MIME 类型映射静态门面。</summary>
    class MimeTypes final
    {
    private:
        /// <summary>一条映射。</summary>
        struct Entry
        {
            /// <summary>扩展名（不含点，小写）。</summary>
            const char* Extension;
            /// <summary>MIME 类型。</summary>
            const char* Type;
        };

        /// <summary>内置映射表。</summary>
        /// <returns>表引用。</returns>
        static const Entry* Table(SizeType& count) noexcept
        {
            static const Entry entries[] = {
                {"html", "text/html"},
                {"htm", "text/html"},
                {"xhtml", "application/xhtml+xml"},
                {"css", "text/css"},
                {"js", "text/javascript"},
                {"mjs", "text/javascript"},
                {"json", "application/json"},
                {"map", "application/json"},
                {"xml", "application/xml"},
                {"txt", "text/plain"},
                {"md", "text/markdown"},
                {"csv", "text/csv"},
                {"tsv", "text/tab-separated-values"},
                {"yaml", "application/yaml"},
                {"yml", "application/yaml"},
                {"toml", "application/toml"},
                {"svg", "image/svg+xml"},
                {"png", "image/png"},
                {"jpg", "image/jpeg"},
                {"jpeg", "image/jpeg"},
                {"gif", "image/gif"},
                {"webp", "image/webp"},
                {"avif", "image/avif"},
                {"bmp", "image/bmp"},
                {"ico", "image/x-icon"},
                {"tif", "image/tiff"},
                {"tiff", "image/tiff"},
                {"woff", "font/woff"},
                {"woff2", "font/woff2"},
                {"ttf", "font/ttf"},
                {"otf", "font/otf"},
                {"mp3", "audio/mpeg"},
                {"wav", "audio/wav"},
                {"ogg", "audio/ogg"},
                {"flac", "audio/flac"},
                {"mp4", "video/mp4"},
                {"webm", "video/webm"},
                {"mkv", "video/x-matroska"},
                {"mov", "video/quicktime"},
                {"pdf", "application/pdf"},
                {"zip", "application/zip"},
                {"gz", "application/gzip"},
                {"tar", "application/x-tar"},
                {"7z", "application/x-7z-compressed"},
                {"rar", "application/vnd.rar"},
                {"wasm", "application/wasm"},
                {"exe", "application/octet-stream"},
                {"bin", "application/octet-stream"},
                {"doc", "application/msword"},
                {"docx", "application/vnd.openxmlformats-officedocument.wordprocessingml.document"},
                {"xls", "application/vnd.ms-excel"},
                {"xlsx", "application/vnd.openxmlformats-officedocument.spreadsheetml.sheet"},
                {"ppt", "application/vnd.ms-powerpoint"},
                {"pptx", "application/vnd.openxmlformats-officedocument.presentationml.presentation"},
                {"epub", "application/epub+zip"},
            };
            count = sizeof(entries) / sizeof(entries[0]);
            return entries;
        }

        /// <summary>取"最后一个点之后"的扩展名并转小写。</summary>
        /// <param name="pathOrExtension">路径或扩展名。</param>
        /// <returns>扩展名（无扩展名时为空）。</returns>
        [[nodiscard]] static String NormalizeExtension(const String& pathOrExtension)
        {
            if (pathOrExtension.IsEmpty()) { return String(); }
            String candidate = pathOrExtension;
            // 允许直接给 ".html"
            const SizeType slash = candidate.LastIndexOf('/');
            if (slash != InvalidIndex) { candidate = candidate.SubString(slash + 1); }
            const SizeType backslash = candidate.LastIndexOf('\\');
            if (backslash != InvalidIndex) { candidate = candidate.SubString(backslash + 1); }
            const SizeType dot = candidate.LastIndexOf('.');
            if (dot == InvalidIndex)
            {
                return candidate.ToLowerInvariant();
            }
            if (dot + 1 >= candidate.Length()) { return String(); }
            return candidate.SubString(dot + 1).ToLowerInvariant();
        }

    public:
        /// <summary>由文件名或扩展名查 MIME 类型。</summary>
        /// <param name="pathOrExtension">文件名 / ".ext" / "ext"。</param>
        /// <returns>MIME 类型；未知返回 application/octet-stream。</returns>
        [[nodiscard]] static String ForExtension(const String& pathOrExtension)
        {
            const String extension = NormalizeExtension(pathOrExtension);
            if (extension.IsEmpty()) { return String("application/octet-stream"); }
            SizeType count = 0;
            const Entry* entries = Table(count);
            for (SizeType i = 0; i < count; ++i)
            {
                if (extension == String(entries[i].Extension))
                {
                    return String(entries[i].Type);
                }
            }
            return String("application/octet-stream");
        }

        /// <summary>由 MIME 类型反查扩展名。</summary>
        /// <param name="mimeType">MIME 类型（可带参数）。</param>
        /// <returns>形如 ".html"；未知返回空串。</returns>
        [[nodiscard]] static String ExtensionFor(const String& mimeType)
        {
            const String bare = StripParameters(mimeType).ToLowerInvariant();
            // 通用二进制没有"有意义的扩展名"，不要返回第一个 .exe
            if (bare == String("application/octet-stream")) { return String(); }
            SizeType count = 0;
            const Entry* entries = Table(count);
            for (SizeType i = 0; i < count; ++i)
            {
                if (bare == String(entries[i].Type))
                {
                    return String(".") + String(entries[i].Extension);
                }
            }
            return String();
        }

        /// <summary>去掉参数，只留 type/subtype。</summary>
        /// <param name="mimeType">MIME 类型。</param>
        /// <returns>不带参数的 MIME 类型（已去首尾空白）。</returns>
        [[nodiscard]] static String StripParameters(const String& mimeType)
        {
            const SizeType semicolon = mimeType.IndexOf(';');
            const String head = semicolon == InvalidIndex
                              ? mimeType : mimeType.SubString(0, semicolon);
            return head.Trim();
        }

        /// <summary>取 charset 参数。</summary>
        /// <param name="mimeType">MIME 类型。</param>
        /// <param name="charset">输出：字符集名（小写）。</param>
        /// <returns>存在 charset 参数时 true。</returns>
        [[nodiscard]] static bool TryGetCharset(const String& mimeType, String& charset)
        {
            const String lower = mimeType.ToLowerInvariant();
            SizeType cursor = lower.IndexOf(';');
            while (cursor != InvalidIndex && cursor + 1 < lower.Length())
            {
                const SizeType next = lower.IndexOf(';', cursor + 1);
                const String parameter = (next == InvalidIndex
                                        ? lower.SubString(cursor + 1)
                                        : lower.SubString(cursor + 1, next - cursor - 1)).Trim();
                const SizeType equals = parameter.IndexOf('=');
                if (equals != InvalidIndex)
                {
                    const String name = parameter.SubString(0, equals).Trim();
                    if (name == String("charset"))
                    {
                        String value = parameter.SubString(equals + 1).Trim();
                        if (value.Length() >= 2 && value[0] == '"' && value[value.Length() - 1] == '"')
                        {
                            value = value.SubString(1, value.Length() - 2);
                        }
                        charset = value;
                        return !charset.IsEmpty();
                    }
                }
                cursor = next;
            }
            return false;
        }

        /// <summary>拼出带 charset 的 MIME 类型。</summary>
        /// <param name="mimeType">MIME 类型（可带参数，会被替换）。</param>
        /// <param name="charset">字符集。</param>
        /// <returns>"type; charset=xxx"。</returns>
        [[nodiscard]] static String WithCharset(const String& mimeType, const String& charset)
        {
            const String bare = StripParameters(mimeType);
            if (charset.IsEmpty()) { return bare; }
            return bare + String("; charset=") + charset;
        }

        /// <summary>是否为文本型 MIME（可用文本方式处理）。</summary>
        /// <param name="mimeType">MIME 类型。</param>
        /// <returns>文本型时 true。</returns>
        [[nodiscard]] static bool IsText(const String& mimeType)
        {
            const String bare = StripParameters(mimeType).ToLowerInvariant();
            if (bare.StartsWith(String("text/"))) { return true; }
            static const char* const textual[] = {
                "application/json", "application/xml", "application/yaml",
                "application/toml", "application/javascript", "application/xhtml+xml",
                "application/x-www-form-urlencoded", "image/svg+xml"};
            for (const char* candidate : textual)
            {
                if (bare == String(candidate)) { return true; }
            }
            return false;
        }

        /// <summary>忽略大小写与参数比较两个 MIME 类型。</summary>
        /// <param name="left">左值。</param>
        /// <param name="right">右值。</param>
        /// <returns>等价时 true。</returns>
        [[nodiscard]] static bool AreEquivalent(const String& left, const String& right)
        {
            return StripParameters(left).ToLowerInvariant() ==
                   StripParameters(right).ToLowerInvariant();
        }
    };
}
