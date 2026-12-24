#pragma once

// ============================================================================
//  ASL/Text/TextFormatting.h
//  文本格式化与模板：SprintfFormat / MustacheTemplate / TemplateRenderer / PluralRules / Sparkline
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  五种都以 String 为输入输出做格式化：printf 风格、Mustache 模板、通用模板渲染、复数形式、终端迷你图。
//  共享 String/StringView 接口与「不分配中间结果」的约定。
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "Encoding.h"

#include <utility>

namespace ASL::Text
{
    // ========================================================================
    //  //  ASL/Text/SprintfFormat.h
    //  //  printf 风格格式化子集：%d %x %s %%
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Text/ 下有 LexicalCast/Format 等类型安全设施，但没有"给定格式串与参数
    //  //  动态拼接"的接口。日志、命令行输出、模板化消息仍常用 printf 风格。本文件
    //  //  实现 %d/%x/%s/%% 四个指令，可用 Python 独立对拍。
    //  //
    //  //  实现要点
    //  //  * 逐字符扫描，遇 '%' 读下一个字符决定指令；
    //  //  * %d 取整数参数（含负数），%x 输出小写十六进制，%s 取字符串；
    //  //  * 未知指令原样输出（不崩溃）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  参数不足时按 0/空串处理；不支持宽度/精度修饰。
    // ========================================================================


    /// <summary>printf 风格格式化器。</summary>
    class SprintfFormat final
    {
    private:
        /// <summary>追加十进制整数。</summary>
        static void AppendInteger(String& output, Int64 value)
        {
            if (value == 0)
            {
                output.Append('0');
                return;
            }
            const bool negative = value < 0;
            UInt64 magnitude = negative
                ? static_cast<UInt64>(-(value + 1)) + 1ull : static_cast<UInt64>(value);
            char digits[24];
            int count = 0;
            while (magnitude > 0 && count < 24)
            {
                digits[count++] = static_cast<char>('0' + (magnitude % 10));
                magnitude /= 10;
            }
            if (negative) { output.Append('-'); }
            while (count > 0) { output.Append(digits[--count]); }
        }

        /// <summary>追加小写十六进制。</summary>
        static void AppendHex(String& output, UInt64 value)
        {
            if (value == 0)
            {
                output.Append('0');
                return;
            }
            const char* alphabet = "0123456789abcdef";
            char digits[16];
            int count = 0;
            while (value > 0 && count < 16)
            {
                digits[count++] = alphabet[value & 0xF];
                value >>= 4;
            }
            while (count > 0) { output.Append(digits[--count]); }
        }

    public:
        /// <summary>构造 <c>SprintfFormat</c>：按参数初始化实例。</summary>
        SprintfFormat() = delete;

        /// <summary>格式化一个整数与字符串参数。</summary>
        /// <param name="format">格式串。</param>
        /// <param name="integer">整数参数。</param>
        /// <param name="text">字符串参数。</param>
        /// <returns>格式化结果。</returns>
        [[nodiscard]] static String Format(StringView format, Int64 integer, StringView text)
        {
            String output;
            const SizeType formatLength = format.Length();
            for (SizeType i = 0; i < formatLength; ++i)
            {
                if (format[i] != '%')
                {
                    output.Append(format[i]);
                    continue;
                }
                if (i + 1 >= format.Length())
                {
                    output.Append('%');
                    break;
                }
                ++i;
                const char directive = format[i];
                if (directive == 'd') { AppendInteger(output, integer); }
                else if (directive == 'x') { AppendHex(output, static_cast<UInt64>(integer)); }
                else if (directive == 's') { output.Append(text); }
                else if (directive == '%') { output.Append('%'); }
                else
                {
                    output.Append('%');
                    output.Append(directive);
                }
            }
            return output;
        }
    };

    // ========================================================================
    //  //  ASL/Text/MustacheTemplate.h
    //  //  Mustache 最小模板替换：{{key}} 变量展开
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Text/ 有格式化与模板相关设施，但缺一个"单变量多次替换"的轻量模板。配置
    //  //  消息、日志前缀、邮件主题常用它。本文件实现最小语义（无 section/partial），
    //  //  可用 Python 独立对拍。
    //  //
    //  //  实现要点
    //  //  * 扫描 '{{' ... '}}'，中间为 key；与给定 key 相同则替换为 value；
    //  //  * 不同 key 原样保留（便于多轮替换）；
    //  //  * 未闭合的 '{{' 原样输出。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  value 含 '{{' 不会被二次展开（单遍扫描）。
    // ========================================================================


    /// <summary>Mustache 最小模板渲染器。</summary>
    class MustacheTemplate final
    {
    public:
        /// <summary>构造 <c>MustacheTemplate</c>：按参数初始化实例。</summary>
        MustacheTemplate() = delete;

        /// <summary>替换一个变量。</summary>
        /// <param name="templateText">模板。</param>
        /// <param name="key">变量名。</param>
        /// <param name="value">替换值。</param>
        /// <returns>渲染结果。</returns>
        [[nodiscard]] static String Render(StringView templateText, StringView key, StringView value)
        {
            String output;
            SizeType i = 0;
            while (i < templateText.Length())
            {
                if (i + 1 < templateText.Length() && templateText[i] == '{'
                    && templateText[i + 1] == '{')
                {
                    // 找 "}}"
                    SizeType close = i + 2;
                    while (close + 1 < templateText.Length()
                        && !(templateText[close] == '}' && templateText[close + 1] == '}'))
                    {
                        ++close;
                    }
                    if (close + 1 >= templateText.Length())
                    {
                        // 未闭合，原样输出剩余
                        output.Append(templateText.SubView(i));
                        break;
                    }
                    const StringView name = templateText.SubView(i + 2, close - (i + 2));
                    if (name == key)
                    {
                        output.Append(value);
                    }
                    else
                    {
                        // 保留原样（含 {{ }}）
                        output.Append(templateText.SubView(i, close + 2 - i));
                    }
                    i = close + 2;
                }
                else
                {
                    output.Append(templateText[i]);
                    ++i;
                }
            }
            return output;
        }
    };

    // ========================================================================
    //  TemplateRenderer
    // ========================================================================


    /// <summary>模板渲染选项（值语义，可按聚合方式初始化）。</summary>
    struct TemplateOptions final
    {
        /// <summary>占位符起始分隔符，默认 "{{"；为空时文本中不存在可识别的占位符。</summary>
        String Open = String("{{");

        /// <summary>占位符结束分隔符，默认 "}}"；为空时所有占位符都视为未闭合。</summary>
        String Close = String("}}");

        /// <summary>是否对替换值做 HTML 实体转义，默认 false。对 &amp;、&lt;、&gt;、双引号、单引号五个字符转义，单引号使用十进制数字实体。</summary>
        bool HtmlEscape = false;

        /// <summary>未知键策略：true 保留原占位符文本（含分隔符），false 替换为空串；默认 false。</summary>
        bool KeepMissing = false;
    };

    /// <summary>轻量字符串模板渲染器；所有入口都是静态函数，无状态且线程安全。</summary>
    /// <remarks>
    /// 典型用法：
    ///   Collections::List&lt;std::pair&lt;String, String&gt;&gt; values;
    ///   values.PushBack(std::pair&lt;String, String&gt;(String("name"), String("ASL")));
    ///   String s = TemplateRenderer::Render(StringView("Hi {{ name }}!"), values);
    /// </remarks>
    class TemplateRenderer final
    {
    private:
        /// <summary>在键值对列表中按键查找，返回值的地址。</summary>
        /// <param name="values">键值对列表。</param>
        /// <param name="name">已去除首尾空白的占位符名。</param>
        /// <returns>命中时指向对应值的指针，未命中返回 nullptr。</returns>
        [[nodiscard]] static const String* FindValue(
            const Collections::List<std::pair<String, String>>& values,
            StringView name)
        {
            for (SizeType i = 0; i < values.Count(); ++i)
            {
                const std::pair<String, String>& entry = values[i];
                if (entry.first.View() == name)
                {
                    return &entry.second;
                }
            }
            return nullptr;
        }

        /// <summary>把一段文本中的 HTML 特殊字符转义后追加到输出缓冲。</summary>
        /// <param name="output">目标输出缓冲。</param>
        /// <param name="value">待转义的文本。</param>
        /// <remarks>单引号用十进制实体，兼容全部 HTML 版本；仅替换值参与转义。</remarks>
        static void AppendHtmlEscaped(StringBuilder& output, StringView value)
        {
            SizeType plainStart = 0;
            const SizeType length = value.Length();
            const char* data = value.Data();
            for (SizeType i = 0; i < length; ++i)
            {
                StringView entity;
                switch (data[i])
                {
                    case '&':  entity = StringView("&amp;");  break;
                    case '<':  entity = StringView("&lt;");   break;
                    case '>':  entity = StringView("&gt;");   break;
                    case '"':  entity = StringView("&quot;"); break;
                    case '\'': entity = StringView("&#39;");  break;
                    default: continue;
                }
                output.Append(value.SubView(plainStart, i - plainStart));
                output.Append(entity);
                plainStart = i + 1;
            }
            output.Append(value.SubView(plainStart));
        }

    public:
        /// <summary>渲染模板：单遍扫描，替换已知占位符，并按选项处理未知键、转义与分隔符。</summary>
        /// <param name="text">模板文本。</param>
        /// <param name="values">键值对列表；键为占位符名，值为替换文本。</param>
        /// <param name="options">渲染选项；省略时使用默认分隔符、不转义、未知键替换为空串。</param>
        /// <returns>渲染后的字符串；空模板返回空串。</returns>
        [[nodiscard]] static String Render(StringView text,
            const Collections::List<std::pair<String, String>>& values,
            const TemplateOptions& options = {})
        {
            StringBuilder output;
            if (text.IsEmpty())
            {
                return output.ToStringMove();
            }

            const StringView open = options.Open.View();
            const StringView close = options.Close.View();
            if (open.IsEmpty() || close.IsEmpty())
            {
                return String(text);
            }

            const SizeType length = text.Length();
            SizeType index = 0;
            SizeType literalStart = 0;
            bool inPlaceholder = false;
            SizeType placeholderStart = 0;
            SizeType nameStart = 0;

            while (index < length)
            {
                if (!inPlaceholder)
                {
                    if (text.SubView(index).StartsWith(open))
                    {
                        inPlaceholder = true;
                        placeholderStart = index;
                        nameStart = index + open.Length();
                        index = nameStart;
                        continue;
                    }
                    ++index;
                    continue;
                }

                if (text.SubView(index).StartsWith(close))
                {
                    const StringView name = text.SubView(nameStart, index - nameStart).Trim();
                    output.Append(text.SubView(literalStart, placeholderStart - literalStart));

                    const String* found = FindValue(values, name);
                    if (found != nullptr)
                    {
                        if (options.HtmlEscape)
                        {
                            AppendHtmlEscaped(output, found->View());
                        }
                        else
                        {
                            output.Append(*found);
                        }
                    }
                    else if (options.KeepMissing)
                    {
                        output.Append(text.SubView(placeholderStart,
                            index + close.Length() - placeholderStart));
                    }

                    literalStart = index + close.Length();
                    index = literalStart;
                    inPlaceholder = false;
                    continue;
                }
                ++index;
            }

            /// <remarks>扫描结束时若仍在占位符内，literalStart 仍指向起始分隔符处，
            /// 这次整段追加会把未闭合占位符原样写回。</remarks>
            output.Append(text.SubView(literalStart));
            return output.ToStringMove();
        }
    };

    // ========================================================================
    //  //  ASL/Text/PluralRules.h
    //  //  复数规则：按语言选择单数/复数形式（CLDR 子集）
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Text/ 有格式化与本地化相关设施，但没有复数选择。多语言文案（"1 item /
    //  //  2 items"、俄语的三形式、阿拉伯语的六形式）都依赖 CLDR 规则。本文件实现
    //  //  英语/中文/俄语/波兰语的最小规则集，可用 Python 独立对拍。
    //  //
    //  //  实现要点
    //  //  * 英语/德语类：n==1 单数，否则复数；
    //  //  * 中文/日文：无复数区分（恒为 other）；
    //  //  * 俄语：n%10==1 且 n%100!=11 -> one；n%10 in 2..4 且 n%100 not in 12..14
    //  //    -> few；否则 many。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  负数按绝对值处理；语言枚举外的默认走英语规则。
    // ========================================================================


    /// <summary>复数形式。</summary>
    enum class PluralForm : Int32
    {
        /// <summary>单数。</summary>
        One = 0,
        /// <summary>少数（俄语 2-4）。</summary>
        Few = 1,
        /// <summary>多数。</summary>
        Many = 2,
        /// <summary>其他/无区分。</summary>
        Other = 3
    };

    /// <summary>复数规则选择器。</summary>
    class PluralRules final
    {
    public:
        /// <summary>构造 <c>PluralRules</c>：按参数初始化实例。</summary>
        PluralRules() = delete;

        /// <summary>英语规则。</summary>
        /// <param name="count">数量。</param>
        /// <returns>形式。</returns>
        [[nodiscard]] static PluralForm English(Int64 count) noexcept
        {
            return (count == 1) ? PluralForm::One : PluralForm::Many;
        }

        /// <summary>中文规则（无复数区分）。</summary>
        /// <param name="count">数量。</param>
        /// <returns>恒为 Other。</returns>
        [[nodiscard]] static PluralForm Chinese(Int64 count) noexcept
        {
            (void)count;
            return PluralForm::Other;
        }

        /// <summary>俄语规则。</summary>
        /// <param name="count">数量。</param>
        /// <returns>形式。</returns>
        [[nodiscard]] static PluralForm Russian(Int64 count) noexcept
        {
            UInt64 value = (count < 0) ? static_cast<UInt64>(-(count + 1)) + 1ull
                                        : static_cast<UInt64>(count);
            const UInt64 mod10 = value % 10ull;
            const UInt64 mod100 = value % 100ull;
            if (mod10 == 1 && mod100 != 11) { return PluralForm::One; }
            if (mod10 >= 2 && mod10 <= 4 && !(mod100 >= 12 && mod100 <= 14))
            {
                return PluralForm::Few;
            }
            return PluralForm::Many;
        }

        /// <summary>按语言名选择规则。</summary>
        /// <param name="language">语言（en/zh/ru）。</param>
        /// <param name="count">数量。</param>
        /// <returns>形式。</returns>
        [[nodiscard]] static PluralForm Select(StringView language, Int64 count) noexcept
        {
            if (language == StringView("zh") || language == StringView("ja"))
            {
                return Chinese(count);
            }
            if (language == StringView("ru") || language == StringView("uk"))
            {
                return Russian(count);
            }
            return English(count);
        }

        /// <summary>形式名（调试用）。</summary>
        /// <param name="form">形式。</param>
        /// <returns>名称。</returns>
        [[nodiscard]] static StringView FormName(PluralForm form) noexcept
        {
            switch (form)
            {
                case PluralForm::One: return StringView("one");
                case PluralForm::Few: return StringView("few");
                case PluralForm::Many: return StringView("many");
                default: return StringView("other");
            }
        }
    };

    // ========================================================================
    //  //  ASL/Text/Sparkline.h
    //  //  Sparkline：把数值序列压成一行 Unicode 块字符的紧凑文本图
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  日志、终端仪表盘、CLI 报表常用 "▁▂▃▄▅▆▇█" 表示趋势，每个数据点只占一个
    //  //  字符宽。本文件把"归一化到 8 档 + UTF-8 编码"封装成无状态工具，避免各处
    //  //  重复实现且档位规则不一致。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 取序列 min/max，把每个值线性映射到 [0,7]：idx = (v-min)*7/(max-min)，
    //  //    用整数除法（向下取整），避免浮点误差；
    //  //  * 全相等时全用最低档 U+2581（避免除零，也保证输出宽度 = 输入点数）；
    //  //  * 用 Utf8Codec::EncodeUtf8 逐点编码 U+2581+idx，结果拼成 String。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  空序列返回空串；非有限值（NaN/inf）在调用方负责过滤，本工具按整数比较处理。
    // ========================================================================


    /// <summary>Sparkline：数值序列到 Unicode 块字符文本图。</summary>
    class Sparkline final
    {
    private:
        /// <summary>最低档块字符码点 U+2581。</summary>
        static constexpr UInt32 BaseBlock = 0x2581;
        /// <summary>档位数量。</summary>
        static constexpr Int64 Levels = 8;

    public:
        /// <summary>构造 <c>Sparkline</c>：按参数初始化实例。</summary>
        Sparkline() = delete;

        /// <summary>把一段整数格式化为 sparkline。</summary>
        /// <typeparam name="Iterator">随机访问迭代器类型。</typeparam>
        /// <param name="first">首元素。</param>
        /// <param name="last">尾后元素。</param>
        /// <returns>UTF-8 编码的块字符序列。</returns>
        template <typename Iterator>
        [[nodiscard]] static String Format(Iterator first, Iterator last)
        {
            const SizeType count = static_cast<SizeType>(last - first);
            if (count == 0)
            {
                return String();
            }
            Int64 minimum = static_cast<Int64>(*first);
            Int64 maximum = minimum;
            for (Iterator it = first; it != last; ++it)
            {
                const Int64 value = static_cast<Int64>(*it);
                if (value < minimum) { minimum = value; }
                if (value > maximum) { maximum = value; }
            }

            String result;
            char buffer[8];
            for (Iterator it = first; it != last; ++it)
            {
                Int64 level = 0;
                if (maximum > minimum)
                {
                    level = (static_cast<Int64>(*it) - minimum) * (Levels - 1) / (maximum - minimum);
                }
                const UInt32 codePoint = BaseBlock + static_cast<UInt32>(level);
                const SizeType written = Utf8Codec::EncodeUtf8(codePoint, buffer);
                result += String(buffer, written);
            }
            return result;
        }

        /// <summary>把 List 格式化为 sparkline。</summary>
        /// <param name="values">数值列表。</param>
        /// <returns>UTF-8 编码的块字符序列。</returns>
        [[nodiscard]] static String Format(const Collections::List<Int64>& values)
        {
            return Format(values.Begin(), values.End());
        }
    };

}  // namespace ASL::Text
