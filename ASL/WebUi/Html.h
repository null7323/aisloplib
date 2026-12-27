#pragma once

// ============================================================================
//  ASL/WebUi/Html.h
//  轻量 HTML 生成：转义、属性、元素、完整文档、流式构建器与模板渲染。
//  所有动态文本一律转义，避免把普通字符串变成注入点。
//
//  性能设计：
//    * Escape / EscapeTo 用共享 SIMD 内核定位 & < > " ' 五个特殊字节，
//      未命中区间整块拷贝（AVX2 32 字节 / SSE2 16 字节 / 标量回退）；
//    * 所有元素拼接走 StringBuilder 直写，不构造临时 List<HtmlAttribute>；
//    * HtmlBuilder 支持嵌套标签的流式书写，全程零中间字符串。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Features.h"
#include "../Core/PerfKernelCommon.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Collections/Dictionary.h"

#include <utility>

namespace ASL::WebUi
{
    /// <summary>HTML 属性（名值对）。</summary>
    struct HtmlAttribute final
    {
        /// <summary>属性名。</summary>
        String Name;
        /// <summary>属性值。</summary>
        String Value;
    };

    /// <summary>HTML 片段构造工具（全静态）。</summary>
    class Html final
    {
    public:
        /// <summary>转义 HTML 特殊字符（&amp; &lt; &gt; &quot; &apos;）。</summary>
        /// <param name="text">原文。</param>
        /// <returns>可安全放入文本节点或属性值的字符串。</returns>
        [[nodiscard]] static String Escape(StringView text)
        {
            StringBuilder builder;
            EscapeTo(builder, text);
            return builder.ToStringMove();
        }

        /// <summary>把转义后的文本追加到已有构建器，避免中间字符串分配。</summary>
        /// <param name="builder">目标构建器。</param>
        /// <param name="text">原文。</param>
        /// <returns>自身构建器引用，便于链式调用。</returns>
        /// <remarks>
        /// 单次扫描 32/16 字节块：先做 5 路 SIMD 比较得到命中位图，
        /// 无命中整块拷贝，有命中按位图逐项转义，避免每个特殊字符都重新分派查找内核。
        /// </remarks>
        static StringBuilder& EscapeTo(StringBuilder& builder, StringView text)
        {
            const char* data = text.Data();
            const SizeType length = text.Length();
            SizeType cleanStart = 0;
            SizeType done = 0;
#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
            if (length >= 32)
            {
                auto avx2Body = [&]() ASL_AVX2_TARGET -> SizeType
                {
                    const __m256i amp = _mm256_set1_epi8('&');
                    const __m256i lt = _mm256_set1_epi8('<');
                    const __m256i gt = _mm256_set1_epi8('>');
                    const __m256i quot = _mm256_set1_epi8('"');
                    const __m256i apos = _mm256_set1_epi8('\'');
                    SizeType i = 0;
                    for (; i + 32 <= length; i += 32)
                    {
                        const __m256i v =
                            _mm256_loadu_si256(reinterpret_cast<const __m256i*>(data + i));
                        __m256i m = _mm256_cmpeq_epi8(v, amp);
                        m = _mm256_or_si256(m, _mm256_cmpeq_epi8(v, lt));
                        m = _mm256_or_si256(m, _mm256_cmpeq_epi8(v, gt));
                        m = _mm256_or_si256(m, _mm256_cmpeq_epi8(v, quot));
                        m = _mm256_or_si256(m, _mm256_cmpeq_epi8(v, apos));
                        UInt32 bits = static_cast<UInt32>(_mm256_movemask_epi8(m));
                        if (bits == 0) { continue; }
                        if (i > cleanStart) { builder.Append(data + cleanStart, i - cleanStart); }
                        SizeType pos = 0;
                        while (bits != 0)
                        {
                            const SizeType bit = BitOperations::CountTrailingZeros(bits);
                            builder.Append(data + i + pos, bit - pos);
                            AppendEntity(builder, data[i + bit]);
                            pos = bit + 1;
                            bits &= bits - 1;
                        }
                        builder.Append(data + i + pos, 32 - pos);
                        cleanStart = i + 32;
                    }
                    return i;
                };
#if ASL_HAS_AVX2
                done = avx2Body();
#else
                done = ::ASL::Detail::RuntimeHasAvx2() ? avx2Body() : 0;
#endif
            }
#endif
#if ASL_HAS_SSE2 && !ASL_HAS_AVX2
            if (done == 0 && length >= 16)
            {
                const __m128i amp = _mm_set1_epi8('&');
                const __m128i lt = _mm_set1_epi8('<');
                const __m128i gt = _mm_set1_epi8('>');
                const __m128i quot = _mm_set1_epi8('"');
                const __m128i apos = _mm_set1_epi8('\'');
                while (done + 16 <= length)
                {
                    const __m128i v = _mm_loadu_si128(
                        reinterpret_cast<const __m128i*>(data + done));
                    __m128i m = _mm_cmpeq_epi8(v, amp);
                    m = _mm_or_si128(m, _mm_cmpeq_epi8(v, lt));
                    m = _mm_or_si128(m, _mm_cmpeq_epi8(v, gt));
                    m = _mm_or_si128(m, _mm_cmpeq_epi8(v, quot));
                    m = _mm_or_si128(m, _mm_cmpeq_epi8(v, apos));
                    UInt32 bits = static_cast<UInt32>(_mm_movemask_epi8(m));
                    if (bits != 0)
                    {
                        if (done > cleanStart) { builder.Append(data + cleanStart, done - cleanStart); }
                        SizeType pos = 0;
                        while (bits != 0)
                        {
                            const SizeType bit = BitOperations::CountTrailingZeros(bits);
                            builder.Append(data + done + pos, bit - pos);
                            AppendEntity(builder, data[done + bit]);
                            pos = bit + 1;
                            bits &= bits - 1;
                        }
                        builder.Append(data + done + pos, 16 - pos);
                        cleanStart = done + 16;
                    }
                    done += 16;
                }
            }
#endif
            if (done > cleanStart)
            {
                builder.Append(data + cleanStart, done - cleanStart);
            }
            if (length > done)
            {
                AppendEscapedScalar(builder, data + done, length - done);
            }
            return builder;
        }

        /// <summary>属性名安全检查：仅允许 ASCII 字母、数字、下划线、连字符与冒号。</summary>
        /// <param name="name">待检查的属性名。</param>
        /// <returns>可用作 HTML 属性名时返回 true。</returns>
        [[nodiscard]] static bool IsSafeName(StringView name) noexcept
        {
            const SizeType length = name.Length();
            if (length == 0)
            {
                return false;
            }
            for (SizeType i = 0; i < length; ++i)
            {
                const char c = name[i];
                const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
                const bool digit = (c >= '0' && c <= '9');
                if (!letter && !digit && c != '_' && c != '-' && c != ':')
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>向构建器追加一个转义后的属性片段（含前导空格）。</summary>
        /// <param name="builder">目标构建器。</param>
        /// <param name="name">属性名；非安全名称会被忽略。</param>
        /// <param name="value">属性值，自动做 HTML 转义。</param>
        /// <returns>写入成功返回 true，属性名非法时返回 false。</returns>
        static bool AppendAttribute(StringBuilder& builder, StringView name, StringView value)
        {
            if (!IsSafeName(name))
            {
                return false;
            }
            builder.Append(' ');
            builder.Append(name);
            builder.Append("=\"");
            EscapeTo(builder, value);
            builder.Append('"');
            return true;
        }

        /// <summary>向构建器追加属性值列表（每个属性含前导空格）。</summary>
        /// <param name="builder">目标构建器。</param>
        /// <param name="attributes">属性名值对。</param>
        /// <returns>写入的属性个数。</returns>
        static SizeType AppendAttributes(
            StringBuilder& builder,
            const Collections::List<HtmlAttribute>& attributes)
        {
            SizeType written = 0;
            for (const HtmlAttribute& attribute : attributes)
            {
                if (AppendAttribute(builder, StringView(attribute.Name),
                                    StringView(attribute.Value)))
                {
                    ++written;
                }
            }
            return written;
        }

        /// <summary>构造一个属性片段（含前导空格）。</summary>
        /// <param name="attribute">属性。</param>
        /// <returns>` name="escaped-value"`，属性名非法时为空串。</returns>
        [[nodiscard]] static String Attribute(const HtmlAttribute& attribute)
        {
            StringBuilder builder;
            if (!AppendAttribute(builder, StringView(attribute.Name),
                                 StringView(attribute.Value)))
            {
                return String();
            }
            return builder.ToStringMove();
        }

        /// <summary>向构建器写入已含属性的开始标签（不含结尾的 &gt;）。</summary>
        /// <param name="builder">目标构建器。</param>
        /// <param name="tag">标签名。</param>
        /// <param name="attributes">预拼好的属性片段（每个属性以空格开头）。</param>
        /// <returns>写入成功返回 true；标签名非法时返回 false。</returns>
        static bool AppendTagStart(StringBuilder& builder, StringView tag,
                                   StringView attributes = StringView())
        {
            if (!IsSafeName(tag))
            {
                return false;
            }
            builder.Append('<');
            builder.Append(tag);
            builder.Append(attributes);
            return true;
        }

        /// <summary>向构建器写入结束标签。</summary>
        /// <param name="builder">目标构建器。</param>
        /// <param name="tag">标签名。</param>
        /// <returns>无。</returns>
        static void AppendTagEnd(StringBuilder& builder, StringView tag)
        {
            builder.Append("</");
            builder.Append(tag);
            builder.Append('>');
        }

        /// <summary>构造普通元素。</summary>
        /// <param name="tag">标签名。</param>
        /// <param name="content">已生成的内容（不会再次转义）。</param>
        /// <param name="attributes">属性列表。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String Element(
            StringView tag, const String& content,
            const Collections::List<HtmlAttribute>& attributes = {})
        {
            StringBuilder builder;
            if (!AppendTagStart(builder, tag)) { return String(); }
            AppendAttributes(builder, attributes);
            builder.Append('>');
            builder.Append(StringView(content));
            AppendTagEnd(builder, tag);
            return builder.ToStringMove();
        }

        /// <summary>用预拼属性文本构造元素，免属性列表分配。</summary>
        /// <param name="tag">标签名。</param>
        /// <param name="content">已生成的内容（不会再次转义）。</param>
        /// <param name="attributes">预拼属性片段（如 ` class="card"`）。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String Element(
            StringView tag, StringView content, StringView attributes = StringView())
        {
            StringBuilder builder;
            if (!AppendTagStart(builder, tag)) { return String(); }
            builder.Append(attributes);
            builder.Append('>');
            builder.Append(content);
            AppendTagEnd(builder, tag);
            return builder.ToStringMove();
        }

        /// <summary>构造文本元素：标签之间的内容自动转义。</summary>
        /// <param name="tag">标签名。</param>
        /// <param name="text">纯文本内容。</param>
        /// <param name="attributes">预拼属性片段。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String TextElement(
            StringView tag, StringView text, StringView attributes = StringView())
        {
            StringBuilder builder;
            if (!AppendTagStart(builder, tag)) { return String(); }
            builder.Append(attributes);
            builder.Append('>');
            EscapeTo(builder, text);
            AppendTagEnd(builder, tag);
            return builder.ToStringMove();
        }

        /// <summary>构造空元素（input/br/img 等）。</summary>
        /// <param name="tag">标签名。</param>
        /// <param name="attributes">属性列表。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String VoidElement(
            StringView tag,
            const Collections::List<HtmlAttribute>& attributes = {})
        {
            StringBuilder builder;
            if (!AppendTagStart(builder, tag)) { return String(); }
            AppendAttributes(builder, attributes);
            builder.Append('>');
            return builder.ToStringMove();
        }

        /// <summary>用预拼属性文本构造空元素。</summary>
        /// <param name="tag">标签名。</param>
        /// <param name="attributes">预拼属性片段。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String VoidElement(StringView tag, StringView attributes)
        {
            StringBuilder builder;
            if (!AppendTagStart(builder, tag)) { return String(); }
            builder.Append(attributes);
            builder.Append('>');
            return builder.ToStringMove();
        }

        /// <summary>生成完整 HTML 文档。</summary>
        /// <param name="title">标题（转义后写入 title 元素）。</param>
        /// <param name="body">正文片段。</param>
        /// <param name="styles">可选内联 CSS（原样写入 style 元素）。</param>
        /// <returns>完整文档字符串。</returns>
        [[nodiscard]] static String Document(StringView title, const String& body,
                                             StringView styles = StringView())
        {
            StringBuilder builder;
            builder.Append("<!DOCTYPE html><html><head><meta charset=\"utf-8\">"
                           "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">");
            builder.Append(TextElement(StringView("title"), title));
            if (!styles.IsEmpty())
            {
                builder.Append(Element(StringView("style"), styles));
            }
            builder.Append("</head><body>");
            builder.Append(StringView(body));
            builder.Append("</body></html>");
            return builder.ToStringMove();
        }

    private:
        /// <summary>追加单个特殊字符对应的 HTML 实体。</summary>
        /// <param name="builder">目标构建器。</param>
        /// <param name="c">特殊字符。</param>
        /// <returns>无。</returns>
        static void AppendEntity(StringBuilder& builder, char c)
        {
            switch (c)
            {
            case '&': builder.Append("&amp;"); break;
            case '<': builder.Append("&lt;"); break;
            case '>': builder.Append("&gt;"); break;
            case '"': builder.Append("&quot;"); break;
            default:  builder.Append("&apos;"); break;
            }
        }

        /// <summary>标量路径：逐段扫描并转义剩余文本。</summary>
        /// <param name="builder">目标构建器。</param>
        /// <param name="data">文本起始指针。</param>
        /// <param name="length">文本长度。</param>
        /// <returns>无。</returns>
        static void AppendEscapedScalar(StringBuilder& builder, const char* data,
                                        SizeType length)
        {
            SizeType start = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                const char c = data[i];
                if (c == '&' || c == '<' || c == '>' || c == '"' || c == '\'')
                {
                    if (i > start) { builder.Append(data + start, i - start); }
                    AppendEntity(builder, c);
                    start = i + 1;
                }
            }
            if (length > start) { builder.Append(data + start, length - start); }
        }
    };

    /// <summary>流式 HTML 构建器：链式打开/关闭标签、写文本与属性，零中间字符串。</summary>
    class HtmlBuilder final
    {
    public:
        /// <summary>构造空构建器。</summary>
        HtmlBuilder() = default;

        /// <summary>构造并预留输出容量。</summary>
        /// <param name="initialCapacity">预期字符容量。</param>
        explicit HtmlBuilder(SizeType initialCapacity)
        {
            storage_.Reserve(initialCapacity);
        }

        /// <summary>开始一个标签但不闭合尖括号，随后可链式调用 Attr()。</summary>
        /// <param name="tag">标签名。</param>
        /// <returns>自身引用。</returns>
        HtmlBuilder& Begin(StringView tag)
        {
            if (Html::AppendTagStart(storage_, tag))
            {
                openTag_ = true;
            }
            return *this;
        }

        /// <summary>为当前未闭合的开始标签追加一个属性。</summary>
        /// <param name="name">属性名。</param>
        /// <param name="value">属性值，自动转义。</param>
        /// <returns>自身引用。</returns>
        HtmlBuilder& Attr(StringView name, StringView value)
        {
            if (openTag_)
            {
                (void)Html::AppendAttribute(storage_, name, value);
            }
            return *this;
        }

        /// <summary>追加预拼属性片段。</summary>
        /// <param name="attributes">以空格开头的属性文本。</param>
        /// <returns>自身引用。</returns>
        HtmlBuilder& AttrRaw(StringView attributes)
        {
            if (openTag_)
            {
                storage_.Append(attributes);
            }
            return *this;
        }

        /// <summary>闭合当前开始标签的尖括号。</summary>
        /// <returns>自身引用。</returns>
        HtmlBuilder& EndBegin()
        {
            if (openTag_)
            {
                storage_.Append('>');
                openTag_ = false;
            }
            return *this;
        }

        /// <summary>一次写入带可选属性的开始标签。</summary>
        /// <param name="tag">标签名。</param>
        /// <param name="attributes">预拼属性片段。</param>
        /// <returns>自身引用。</returns>
        HtmlBuilder& Open(StringView tag, StringView attributes = StringView())
        {
            return Begin(tag).AttrRaw(attributes).EndBegin();
        }

        /// <summary>写入闭合标签。</summary>
        /// <param name="tag">标签名。</param>
        /// <returns>自身引用。</returns>
        HtmlBuilder& Close(StringView tag)
        {
            EndBegin();
            Html::AppendTagEnd(storage_, tag);
            return *this;
        }

        /// <summary>写入一个空元素。</summary>
        /// <param name="tag">标签名。</param>
        /// <param name="attributes">预拼属性片段。</param>
        /// <returns>自身引用。</returns>
        HtmlBuilder& Void(StringView tag, StringView attributes = StringView())
        {
            EndBegin();
            if (Html::AppendTagStart(storage_, tag))
            {
                storage_.Append(attributes);
                storage_.Append('>');
            }
            return *this;
        }

        /// <summary>写入自动转义的文本。</summary>
        /// <param name="text">纯文本。</param>
        /// <returns>自身引用。</returns>
        HtmlBuilder& Text(StringView text)
        {
            EndBegin();
            (void)Html::EscapeTo(storage_, text);
            return *this;
        }

        /// <summary>写入原始 HTML 片段（不转义）。</summary>
        /// <param name="markup">HTML 片段。</param>
        /// <returns>自身引用。</returns>
        HtmlBuilder& Raw(StringView markup)
        {
            EndBegin();
            storage_.Append(markup);
            return *this;
        }

        /// <summary>当前已生成的字符数。</summary>
        /// <returns>字符数。</returns>
        [[nodiscard]] SizeType Length() const noexcept { return storage_.Length(); }

        /// <summary>清空内容但保留容量。</summary>
        /// <returns>自身引用。</returns>
        HtmlBuilder& Clear() noexcept
        {
            storage_.Clear();
            openTag_ = false;
            return *this;
        }

        /// <summary>复制成字符串（构建器保持可用）。</summary>
        /// <returns>生成的 HTML 文本。</returns>
        [[nodiscard]] String ToString() const { return storage_.ToString(); }

        /// <summary>移出字符串（零拷贝，构建器变为空）。</summary>
        /// <returns>生成的 HTML 文本。</returns>
        [[nodiscard]] String ToStringMove() noexcept { return storage_.ToStringMove(); }

    private:
        StringBuilder storage_;
        bool openTag_ = false;
    };

    /// <summary>轻量模板引擎：用双花括号占位符替换变量并自动转义。</summary>
    /// <remarks>
    /// `{{name}}` 替换为转义后的值，`{{{name}}}` 替换为原始值（用于已生成的 HTML 片段），
    /// 未知占位符替换为空串；不执行脚本或表达式，避免模板注入。
    /// </remarks>
    class HtmlTemplate final
    {
    public:
        /// <summary>按键值列表渲染模板。</summary>
        /// <param name="pattern">模板文本。</param>
        /// <param name="values">变量名与取值列表。</param>
        /// <returns>渲染后的 HTML 文本。</returns>
        [[nodiscard]] static String Render(
            StringView pattern,
            const Collections::List<std::pair<String, String>>& values)
        {
            return RenderImpl(pattern, values);
        }

        /// <summary>用零拷贝视图键值列表渲染模板（免键名与值拷贝）。</summary>
        /// <param name="pattern">模板文本。</param>
        /// <param name="values">变量名与取值的只读视图对。</param>
        /// <returns>渲染后的 HTML 文本。</returns>
        [[nodiscard]] static String Render(
            StringView pattern,
            const Collections::List<std::pair<StringView, StringView>>& values)
        {
            return RenderImpl(pattern, values);
        }

        /// <summary>按键值字典渲染模板。</summary>
        /// <param name="pattern">模板文本。</param>
        /// <param name="values">变量名到取值的映射。</param>
        /// <returns>渲染后的 HTML 文本。</returns>
        [[nodiscard]] static String Render(
            StringView pattern,
            const Collections::Dictionary<String, String>& values)
        {
            Collections::List<std::pair<StringView, StringView>> items;
            items.Reserve(values.Count());
            for (const auto& entry : values)
            {
                items.Add(std::make_pair(StringView(entry.First), StringView(entry.Second)));
            }
            return RenderImpl(pattern, items);
        }

    private:
        /// <summary>模板渲染内核：单遍扫描占位符并按视图查找变量。</summary>
        /// <typeparam name="Values">键值容器类型。</typeparam>
        /// <param name="pattern">模板文本。</param>
        /// <param name="values">变量名与取值。</param>
        /// <returns>渲染后的 HTML 文本。</returns>
        template <typename Values>
        [[nodiscard]] static String RenderImpl(StringView pattern, const Values& values)
        {
            StringBuilder output;
            if (pattern.Length() > 128) { output.Reserve(pattern.Length() + 16); }
            SizeType cursor = 0;
            const SizeType length = pattern.Length();
            const SizeType valueCount = values.Count();
            while (cursor < length)
            {
                SizeType begin = pattern.IndexOf('{', cursor);
                while (begin != InvalidIndex &&
                       (begin + 1 >= length || pattern[begin + 1] != '{'))
                {
                    begin = pattern.IndexOf('{', begin + 1);
                }
                if (begin == InvalidIndex)
                {
                    output.Append(pattern.Data() + cursor, length - cursor);
                    break;
                }
                if (begin > cursor)
                {
                    output.Append(pattern.Data() + cursor, begin - cursor);
                }
                const bool raw = (begin + 2 < length && pattern[begin + 2] == '{');
                const SizeType openLength = raw ? 3u : 2u;
                const char* closeToken = raw ? "}}}" : "}}";
                const SizeType closeLength = raw ? 3u : 2u;
                const SizeType close = pattern.IndexOf(closeToken, begin + openLength);
                if (close == InvalidIndex)
                {
                    output.Append(pattern.Data() + begin, length - begin);
                    break;
                }
                const StringView key(pattern.Data() + begin + openLength,
                                     close - begin - openLength);
                for (SizeType i = 0; i < valueCount; ++i)
                {
                    const auto& item = values[static_cast<SizeType>(i)];
                    const StringView name = StringView(item.first);
                    if (name.Length() == key.Length() &&
                        std::memcmp(name.Data(), key.Data(), key.Length()) == 0)
                    {
                        const StringView found = StringView(item.second);
                        if (!found.IsEmpty())
                        {
                            if (raw) { output.Append(found); }
                            else { (void)Html::EscapeTo(output, found); }
                        }
                        break;
                    }
                }
                cursor = close + closeLength;
            }
            return output.ToStringMove();
        }
    };
}  // namespace ASL::WebUi
