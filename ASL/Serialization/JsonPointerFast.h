// ============================================================================
//  ASL/Serialization/JsonPointerFast.h
//  RFC 6901 JSON Pointer 词法工具：转义/还原、合法性、路径分段与数组下标
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  配置补丁、JSON Patch 与调试路径常用 /a/b~1c 指向子值，其中 ~1 表示
//  '/'、~0 表示 '~'。每次按 '/' 盲目拆分会把转义斜杠误当分隔符；本文件
//  提供令牌转义与严格还原、整体合法性校验、按原始段提取以及符合 RFC
//  的无前导零数组下标解析，全部对视图操作无需构造中间路径。
// ============================================================================
#ifndef ASL_SERIALIZATION_JSONPOINTERFAST_H
#define ASL_SERIALIZATION_JSONPOINTERFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Serialization
{
    /// <summary>JSON Pointer 转义、分段与数组下标解析工具。</summary>
    class JsonPointerFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JsonPointerFast() = delete;

        /// <summary>把单个引用令牌转义为 JSON Pointer 片段。</summary>
        /// <param name="token">原始键名。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>转义后长度。</returns>
        [[nodiscard]] static SizeType EscapeToken(StringView token, String& output)
        {
            output.Clear();
            output.Reserve(token.Length());
            for (SizeType i = 0; i < token.Length(); ++i)
            {
                const char ch = token[i];
                if (ch == '~') { output.PushBack('~'); output.PushBack('0'); }
                else if (ch == '/') { output.PushBack('~'); output.PushBack('1'); }
                else { output.PushBack(ch); }
            }
            return output.Length();
        }

        /// <summary>还原 JSON Pointer 令牌中的 ~0 与 ~1 转义。</summary>
        /// <param name="token">已转义令牌。</param>
        /// <param name="output">输出字符串，先清空后写入；非法输入保持不变。</param>
        /// <returns>成功返回 true；~ 后不是 0 或 1 返回 false。</returns>
        [[nodiscard]] static bool UnescapeToken(StringView token, String& output)
        {
            for (SizeType i = 0; i < token.Length(); ++i)
            {
                if (token[i] == '~')
                {
                    if (i + 1 >= token.Length() ||
                        (token[i + 1] != '0' && token[i + 1] != '1'))
                    {
                        return false;
                    }
                    ++i;
                }
            }
            output.Clear();
            output.Reserve(token.Length());
            for (SizeType i = 0; i < token.Length(); ++i)
            {
                if (token[i] == '~')
                {
                    output.PushBack(token[i + 1] == '0' ? '~' : '/');
                    ++i;
                }
                else
                {
                    output.PushBack(token[i]);
                }
            }
            return true;
        }

        /// <summary>校验整条 JSON Pointer 的语法。</summary>
        /// <param name="pointer">指针文本；空串表示整个文档。</param>
        /// <returns>空串或以 / 开头且转义合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(StringView pointer) noexcept
        {
            if (pointer.IsEmpty()) { return true; }
            if (pointer[0] != '/') { return false; }
            for (SizeType i = 1; i < pointer.Length(); ++i)
            {
                if (pointer[i] == '~')
                {
                    if (i + 1 >= pointer.Length() ||
                        (pointer[i + 1] != '0' && pointer[i + 1] != '1'))
                    {
                        return false;
                    }
                    ++i;
                }
            }
            return true;
        }

        /// <summary>统计 JSON Pointer 中的令牌个数。</summary>
        /// <param name="pointer">指针文本。</param>
        /// <returns>令牌个数；空指针返回 0，非法指针也返回 0。</returns>
        [[nodiscard]] static SizeType CountTokens(StringView pointer) noexcept
        {
            if (pointer.IsEmpty() || !IsValid(pointer)) { return 0; }
            SizeType count = 0;
            for (SizeType i = 0; i < pointer.Length(); ++i)
            {
                if (pointer[i] == '/') { ++count; }
            }
            return count;
        }

        /// <summary>按序号提取指针中的原始（未反转义）令牌视图。</summary>
        /// <param name="pointer">指针文本。</param>
        /// <param name="index">令牌序号，从 0 开始。</param>
        /// <param name="rawToken">成功时写入原始令牌视图。</param>
        /// <returns>存在该令牌返回 true；空指针或越界返回 false。</returns>
        [[nodiscard]] static bool GetToken(StringView pointer, SizeType index,
                                             StringView& rawToken) noexcept
        {
            if (pointer.IsEmpty() || !IsValid(pointer)) { return false; }
            SizeType current = 0;
            SizeType start = 1;
            for (SizeType i = 1; i <= pointer.Length(); ++i)
            {
                if (i == pointer.Length() || pointer[i] == '/')
                {
                    if (current == index)
                    {
                        rawToken = pointer.SubView(start, i - start);
                        return true;
                    }
                    ++current;
                    start = i + 1;
                }
            }
            return false;
        }

        /// <summary>把数组令牌解析为非负下标（禁止前导零）。</summary>
        /// <param name="rawToken">未反转义的令牌，如 "0" 或 "12"。</param>
        /// <param name="index">成功时写入下标。</param>
        /// <returns>合法返回 true；空串、负号、前导零、非数字或溢出返回 false。</returns>
        [[nodiscard]] static bool ArrayIndex(StringView rawToken,
                                               SizeType& index) noexcept
        {
            const SizeType length = rawToken.Length();
            if (length == 0) { return false; }
            if (rawToken[0] < '0' || rawToken[0] > '9') { return false; }
            if (length > 1 && rawToken[0] == '0') { return false; }
            UInt64 value = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                const char ch = rawToken[i];
                if (ch < '0' || ch > '9') { return false; }
                const UInt64 digit = static_cast<UInt64>(ch - '0');
                if (value > (0xFFFFFFFFFFFFFFFFull - digit) / 10ull)
                {
                    return false;
                }
                value = value * 10ull + digit;
                if (value > static_cast<UInt64>(static_cast<SizeType>(-1)))
                {
                    return false;
                }
            }
            index = static_cast<SizeType>(value);
            return true;
        }
    };
}  // namespace ASL::Serialization

#endif  // ASL_SERIALIZATION_JSONPOINTERFAST_H
