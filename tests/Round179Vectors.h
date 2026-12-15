// 由 tools/round179_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // 分句
    struct SenNCase { const char* text; int sentenceCount; int firstLength; };
    inline constexpr SenNCase SenNCases[] = {
        {
            "Hello world. How are you? I am fine!", 3, 11
        },
        {
            "One two three", 1, 13
        },
        {
            "A. B. C.", 3, 1
        },
        {
            "No punctuation here", 1, 19
        },
    };

    // 标题大小写
    struct TitNCase { const char* input; const char* expected; };
    inline constexpr TitNCase TitNCases[] = {
        {
            "the quick brown fox", "The Quick Brown Fox"
        },
        {
            "a tale of two cities", "A Tale of Two Cities"
        },
        {
            "war and peace", "War and Peace"
        },
        {
            "hello world", "Hello World"
        },
    };

    // 姓名解析
    struct NamNCase { const char* full; const char* first; const char* last; };
    inline constexpr NamNCase NamNCases[] = {
        {
            "John Smith", "John", "Smith"
        },
        {
            "Mary Jane Watson", "Mary Jane", "Watson"
        },
        {
            "Cher", "Cher", ""
        },
        {
            "van Gogh Vincent", "van Gogh", "Vincent"
        },
    };

    // URL 规范化
    struct UrlNCase { const char* input; const char* expected; };
    inline constexpr UrlNCase UrlNCases[] = {
        {
            "HTTP://Example.COM:80/", "http://example.com"
        },
        {
            "https://Example.com:443/a/b", "https://example.com/a/b"
        },
        {
            "http://example.com/path/", "http://example.com/path/"
        },
        {
            "ftp://Host:21/x", "ftp://host:21/x"
        },
    };

    // 文本相似度
    struct SimNCase { const char* a; const char* b; int distance; };
    inline constexpr SimNCase SimNCases[] = {
        {
            "kitten", "sitting", 3
        },
        {
            "flaw", "lawn", 2
        },
        {
            "abc", "abc", 0
        },
        {
            "", "abc", 3
        },
    };

    // 自动换行
    struct WrapNCase { const char* text; int width; int lineCount; int maxLineLength; };
    inline constexpr WrapNCase WrapNCases[] = {
        {
            "the quick brown fox jumps", 10, 3, 9
        },
        {
            "a bb ccc dddd", 5, 3, 4
        },
        {
            "one", 3, 1, 3
        },
        {
            "aaa bbb ccc", 3, 3, 3
        },
    };

}  // namespace ASL::Test
