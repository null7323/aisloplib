// ============================================================================
//  ASL/Text/Utf16AsciiFast.h
//  UTF-16 ↔ UTF-8 的纯 ASCII 快速转换：批量窄化/宽化 + 快速失败
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  Windows API、注册表与资源文件普遍给出 UTF-16，而库内文本与协议使用
//  UTF-8。绝大多数标识符、路径与配置值只含 ASCII：只需逐单元判断高 9 位
//  是否为 0，然后连续写字节或单元，不必进入代理对与多字节编码路径。
//  非 ASCII 出现时立即返回 false 且不修改调用方输出，由调用方回退通用编码器。
// ============================================================================
#ifndef ASL_TEXT_UTF16ASCIIFAST_H
#define ASL_TEXT_UTF16ASCIIFAST_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>UTF-16 与 UTF-8 的 ASCII 快速转换器。</summary>
    class Utf16AsciiFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Utf16AsciiFast() = delete;

        /// <summary>判断 UTF-16 单元序列是否全部落在 ASCII 范围。</summary>
        /// <param name="data">UTF-16 单元指针（可为空，此时 units 必须为 0）。</param>
        /// <param name="units">单元个数。</param>
        /// <returns>全部 ≤ U+007F 返回 true；空序列返回 true。</returns>
        [[nodiscard]] static bool IsAscii(const UInt16* data, SizeType units) noexcept
        {
            if (data == nullptr) { return units == 0; }
            for (SizeType i = 0; i < units; ++i)
            {
                if ((data[i] & 0xFF80u) != 0) { return false; }
            }
            return true;
        }

        /// <summary>计算 UTF-16 序列的连续 ASCII 前缀长度。</summary>
        /// <param name="data">UTF-16 单元指针。</param>
        /// <param name="units">单元个数。</param>
        /// <returns>首个非 ASCII 单元下标；全 ASCII 返回 units。</returns>
        [[nodiscard]] static SizeType AsciiPrefixLength(const UInt16* data,
                                                         SizeType units) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType i = 0;
            while (i < units && (data[i] & 0xFF80u) == 0) { ++i; }
            return i;
        }

        /// <summary>统计 UTF-16 序列中非 ASCII 的单元个数。</summary>
        /// <param name="data">UTF-16 单元指针。</param>
        /// <param name="units">单元个数。</param>
        /// <returns>高位非零单元个数。</returns>
        [[nodiscard]] static SizeType CountNonAscii(const UInt16* data,
                                                     SizeType units) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType count = 0;
            for (SizeType i = 0; i < units; ++i)
            {
                if ((data[i] & 0xFF80u) != 0) { ++count; }
            }
            return count;
        }

        /// <summary>把纯 ASCII 的 UTF-16 序列追加为 UTF-8 字节。</summary>
        /// <param name="data">UTF-16 单元指针。</param>
        /// <param name="units">单元个数。</param>
        /// <param name="output">字节追加目标；遇到非 ASCII 时保持不变。</param>
        /// <returns>全部为 ASCII 并完成追加返回 true。</returns>
        static bool AppendAsUtf8(const UInt16* data, SizeType units, String& output)
        {
            if (!IsAscii(data, units)) { return false; }
            if (units == 0) { return true; }
            output.Reserve(output.Length() + units);
            for (SizeType i = 0; i < units; ++i)
            {
                output.PushBack(static_cast<char>(data[i]));
            }
            return true;
        }

        /// <summary>把纯 ASCII 的 UTF-8 文本转换为 UTF-16 单元序列。</summary>
        /// <param name="text">UTF-8 文本；必须全部为 ASCII。</param>
        /// <param name="output">单元追加目标；遇到非 ASCII 时保持不变。</param>
        /// <returns>全部为 ASCII 并完成追加返回 true。</returns>
        static bool AppendUtf16(StringView text, Collections::List<UInt16>& output)
        {
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if (static_cast<unsigned char>(text[i]) >= 0x80u) { return false; }
            }
            output.Reserve(output.Count() + text.Length());
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                output.PushBack(static_cast<UInt16>(
                    static_cast<unsigned char>(text[i])));
            }
            return true;
        }

        /// <summary>纯 ASCII 的 UTF-16 转 UTF-8；返回新字符串，失败返回空串。</summary>
        /// <param name="data">UTF-16 单元指针。</param>
        /// <param name="units">单元个数。</param>
        /// <returns>UTF-8 字符串；含非 ASCII 时返回空串。</returns>
        [[nodiscard]] static String ToUtf8OrEmpty(const UInt16* data,
                                                   SizeType units)
        {
            String output;
            if (!AppendAsUtf8(data, units, output)) { return String(); }
            return output;
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_UTF16ASCIIFAST_H
