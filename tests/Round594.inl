// ============================================================================
//  第 594 批：MimeMultipart 多段 MIME
//  oracle：boundary 提取、前言/分段/结尾、头部折行与大小写、正文含边界片段、
//          缺失结束边界、Build 往返与头部设置。
// ============================================================================
#include "../ASL/Formats/MimeMultipart.h"

static void TestRound594()
{
    using namespace ASL;
    using namespace ASL::Formats;

    CHECK_SECTION("MIME594 / boundary 提取");
    {
        CHECK(MimeMultipart::ExtractBoundary(StringView("multipart/form-data; boundary=abc123")) ==
              String("abc123"));
        CHECK(MimeMultipart::ExtractBoundary(
                  StringView("multipart/mixed; charset=utf-8; boundary=\"xy z\"")) ==
              String("xy z"));
        CHECK(MimeMultipart::ExtractBoundary(StringView("multipart/form-data")) == String(""));
        CHECK(MimeMultipart::ExtractBoundary(StringView("")) == String(""));
        CHECK(MimeMultipart::ExtractBoundary(StringView("BOUNDARY=Upper")) == String("Upper"));
    }

    CHECK_SECTION("MIME594 / 解析分段与前言结尾");
    {
        const String data(
            "This is preamble\r\n--BOUND\r\n"
            "Content-Disposition: form-data; name=\"a\"\r\n\r\n"
            "value-a\r\n"
            "--BOUND\r\n"
            "Content-Type: text/plain\r\n\r\n"
            "line1\r\nline2\r\n"
            "--BOUND--\r\n"
            "tail");
        MimeMultipart document;
        CHECK(MimeMultipart::Parse(StringView(data),
                                   StringView("multipart/form-data; boundary=BOUND"), document));
        CHECK(document.Boundary == String("BOUND"));
        CHECK(document.Preamble == String("This is preamble"));
        CHECK(document.Parts.Count() == 2);
        CHECK(document.Epilogue == String("tail"));
        CHECK(document.Parts[0].HeaderValue(StringView("Content-Disposition")) ==
              String("form-data; name=\"a\""));
        CHECK(document.Parts[0].Body == String("value-a"));
        CHECK(document.Parts[1].HeaderValue(StringView("content-type")) ==
              String("text/plain"));
        CHECK(document.Parts[1].Body == String("line1\nline2"));
        CHECK(document.ContentType().EndsWith(String("boundary=BOUND")));
        // 头部名大小写不敏感
        CHECK(document.Parts[0].FindHeader(StringView("CONTENT-DISPOSITION")) != nullptr);
        CHECK(document.Parts[0].FindHeader(StringView("missing")) == nullptr);
        CHECK(document.Parts[0].HeaderValue(StringView("missing")).IsEmpty());
    }

    CHECK_SECTION("MIME594 / 头部折行与正文边界片段");
    {
        const String data(
            "--B\r\n"
            "X-Long: part1\r\n"
            "  part2\r\n"
            "\r\n"
            "body\r\n"
            "--B\r\n"
            "\r\n"
            "abc--Bxyz\r\n"
            "--B--\r\n");
        MimeMultipart document;
        CHECK(MimeMultipart::ParseWithBoundary(StringView(data), StringView("B"), document));
        CHECK(document.Parts.Count() == 2);
        CHECK(document.Parts[0].HeaderValue(StringView("X-Long")) == String("part1 part2"));
        CHECK(document.Parts[0].Body == String("body"));
        CHECK(document.Parts[1].Body == String("abc--Bxyz"));

        // 空正文分段
        MimeMultipart empty;
        CHECK(MimeMultipart::ParseWithBoundary(
            StringView("--B\r\n\r\n\r\n--B--\r\n"), StringView("B"), empty));
        CHECK(empty.Parts.Count() == 1);
        CHECK(empty.Parts[0].Body.IsEmpty());
        CHECK(empty.Parts[0].Headers.Count() == 0);
    }

    CHECK_SECTION("MIME594 / 非法输入");
    {
        MimeMultipart document;
        CHECK(!MimeMultipart::Parse(StringView("--B\r\n\r\nx\r\n--B--\r\n"),
                                    StringView("multipart/form-data"), document));
        CHECK(!MimeMultipart::ParseWithBoundary(StringView(""), StringView("B"), document));
        CHECK(!MimeMultipart::ParseWithBoundary(
            StringView("--B\r\n\r\nx\r\n"), StringView("B"), document));
        CHECK(!MimeMultipart::ParseWithBoundary(
            StringView("no delimiters here"), StringView("B"), document));
        CHECK(!MimeMultipart::Parse(StringView("--B\r\n\r\nx\r\n--B--\r\n"),
                                    StringView("text/plain"), document));
    }

    CHECK_SECTION("MIME594 / Build 往返与头部设置");
    {
        MimeMultipart source;
        source.Boundary = String("XYZ");
        source.Preamble = String("pre");
        source.Epilogue = String("end");
        MimePart first;
        first.SetHeader(StringView("Content-Disposition"),
                        StringView("form-data; name=\"file\""));
        first.SetHeader(StringView("Content-Type"), StringView("text/plain"));
        first.Body = String("hello");
        MimePart second;
        second.SetHeader(StringView("X-Custom"), StringView("v1"));
        second.Body = String("world");
        source.Parts.PushBack(first);
        source.Parts.PushBack(second);

        const String encoded = source.Build();
        CHECK(encoded.StartsWith(String("pre\r\n--XYZ\r\n")));
        CHECK(encoded.EndsWith(String("--XYZ--\r\nend")));
        MimeMultipart parsed;
        CHECK(MimeMultipart::Parse(StringView(encoded),
                                   StringView("multipart/form-data; boundary=XYZ"), parsed));
        CHECK(parsed.Preamble == String("pre"));
        CHECK(parsed.Epilogue == String("end"));
        CHECK(parsed.Parts.Count() == 2);
        CHECK(parsed.Parts[0].HeaderValue(StringView("Content-Type")) == String("text/plain"));
        CHECK(parsed.Parts[0].Body == String("hello"));
        CHECK(parsed.Parts[1].HeaderValue(StringView("X-Custom")) == String("v1"));
        CHECK(parsed.Parts[1].Body == String("world"));

        // 覆盖已有头部
        parsed.Parts[0].SetHeader(StringView("content-type"), StringView("application/json"));
        CHECK(parsed.Parts[0].Headers.Count() == 2);
        CHECK(parsed.Parts[0].HeaderValue(StringView("Content-Type")) ==
              String("application/json"));
        CHECK(MimePart::EqualsIgnoreCase(StringView("AbC"), StringView("aBc")));
        CHECK(!MimePart::EqualsIgnoreCase(StringView("AbC"), StringView("abd")));
    }
}
