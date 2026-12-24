// ============================================================================
//  ASL/Formats/Edifact.h
//  UN/EDIFACT 交换文件解析与生成。
//
//    * 可选 UNA 服务字符串建议：组件/元素/小数点/释放/重复/段终止符，各一字节；
//    * 段 = 标签 + 元素（+ 分隔）+ 组件（: 分隔），以段终止符结束；
//    * 释放字符（默认 '?'）让紧随的字符按字面量处理；
//    * 解析时忽略 CR/LF，拒绝未终止的尾段与空文档；
//    * 生成时可选择写出 UNA，值中的分隔符会被正确转义。
// ============================================================================
#ifndef ASL_FORMATS_EDIFACT_H
#define ASL_FORMATS_EDIFACT_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>EDIFACT 服务字符（UNA 的 6 个字符）。</summary>
    struct EdifactSeparators
    {
        /// <summary>组件分隔符（默认 ':'）。</summary>
        char Component = ':';
        /// <summary>元素分隔符（默认 '+'）。</summary>
        char Element = '+';
        /// <summary>小数点记号（默认 '.'）。</summary>
        char Decimal = '.';
        /// <summary>释放字符（默认 '?'）。</summary>
        char Release = '?';
        /// <summary>重复分隔符（默认 '*'，仅版本 4 使用）。</summary>
        char Repetition = '*';
        /// <summary>段终止符（默认 '\''）。</summary>
        char Terminator = '\'';
    };

    /// <summary>一个 EDIFACT 段。</summary>
    struct EdifactSegment
    {
        /// <summary>段标签（如 UNB/BGM/DTM）。</summary>
        String Tag;
        /// <summary>元素列表；每个元素由若干组件组成。</summary>
        Collections::List<Collections::List<String>> Elements;

        /// <summary>元素数量。</summary>
        /// <returns>元素数。</returns>
        [[nodiscard]] Int32 ElementCount() const noexcept
        {
            return static_cast<Int32>(Elements.Count());
        }

        /// <summary>取第 element 个元素。</summary>
        /// <param name="element">元素下标。</param>
        /// <returns>元素指针；越界返回 nullptr。</returns>
        [[nodiscard]] const Collections::List<String>* Element(Int32 element) const
        {
            if (element < 0 || element >= static_cast<Int32>(Elements.Count()))
            {
                return nullptr;
            }
            return &Elements[element];
        }

        /// <summary>取第 element 个元素的第一个组件。</summary>
        /// <param name="element">元素下标。</param>
        /// <returns>组件文本；越界返回空串。</returns>
        [[nodiscard]] String Value(Int32 element) const
        {
            return Component(element, 0);
        }

        /// <summary>取指定元素与组件。</summary>
        /// <param name="element">元素下标。</param>
        /// <param name="component">组件下标。</param>
        /// <returns>组件文本；越界返回空串。</returns>
        [[nodiscard]] String Component(Int32 element, Int32 component) const
        {
            const Collections::List<String>* parts = Element(element);
            if (parts == nullptr || component < 0 || component >= static_cast<Int32>(parts->Count()))
            {
                return String();
            }
            return (*parts)[component];
        }

        /// <summary>设置第 element 个元素的第一个组件（必要时补空元素）。</summary>
        /// <param name="element">元素下标（>= 0）。</param>
        /// <param name="value">组件文本。</param>
        void SetValue(Int32 element, StringView value)
        {
            if (element < 0) { return; }
            while (static_cast<Int32>(Elements.Count()) <= element)
            {
                Collections::List<String> empty;
                empty.PushBack(String());
                Elements.PushBack(std::move(empty));
            }
            Collections::List<String>& parts = Elements[element];
            if (parts.Count() == 0) { parts.PushBack(String()); }
            parts[0] = String(value);
        }
    };

    /// <summary>一份 EDIFACT 交换文件。</summary>
    struct EdifactInterchange
    {
        /// <summary>解析/生成使用的服务字符。</summary>
        EdifactSeparators Separators;
        /// <summary>段列表（按出现顺序）。</summary>
        Collections::List<EdifactSegment> Segments;

        /// <summary>按标签查找第一个段。</summary>
        /// <param name="tag">段标签。</param>
        /// <returns>段指针；未找到返回 nullptr。</returns>
        [[nodiscard]] const EdifactSegment* Find(StringView tag) const
        {
            const SizeType SegmentsCount = Segments.Count();
            for (SizeType index = 0; index < SegmentsCount; ++index)
            {
                if (StringView(Segments[index].Tag) == tag) { return &Segments[index]; }
            }
            return nullptr;
        }

        /// <summary>统计指定标签的段数量。</summary>
        /// <param name="tag">段标签。</param>
        /// <returns>数量。</returns>
        [[nodiscard]] Int32 CountOf(StringView tag) const
        {
            Int32 count = 0;
            const SizeType SegmentsCount = Segments.Count();
            for (SizeType index = 0; index < SegmentsCount; ++index)
            {
                if (StringView(Segments[index].Tag) == tag) { ++count; }
            }
            return count;
        }
    };

    /// <summary>EDIFACT 编解码器。</summary>
    class Edifact final
    {
    public:
        /// <summary>解析 EDIFACT 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="interchange">输出；失败时保持不变。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, EdifactInterchange& interchange,
                          String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            EdifactInterchange parsed;
            SizeType index = 0;
            if (text.Length() >= 3 && StringView(text.Data(), 3) == StringView("UNA"))
            {
                if (text.Length() < 9)
                {
                    SetError(error, "UNA 不完整");
                    return false;
                }
                parsed.Separators.Component = text.Data()[3];
                parsed.Separators.Element = text.Data()[4];
                parsed.Separators.Decimal = text.Data()[5];
                parsed.Separators.Release = text.Data()[6];
                parsed.Separators.Repetition = text.Data()[7];
                parsed.Separators.Terminator = text.Data()[8];
                index = 9;
            }
            const EdifactSeparators& separators = parsed.Separators;

            EdifactSegment segment;
            Collections::List<String> element;
            String component;
            bool pending = false;      // 当前是否有未提交的内容
            bool elementStarted = false;
            bool inTag = true;         // 是否仍在读取段标签
            bool terminated = false;   // 是否至少遇到过一个段终止符

            const auto finishComponent = [&]()
            {
                element.PushBack(component);
                component = String();
            };
            const auto finishElement = [&]()
            {
                finishComponent();
                segment.Elements.PushBack(std::move(element));
                element = Collections::List<String>();
                elementStarted = false;
            };
            const auto finishSegment = [&]()
            {
                if (elementStarted) { finishElement(); }
                if (!segment.Tag.IsEmpty())
                {
                    parsed.Segments.PushBack(std::move(segment));
                    segment = EdifactSegment();
                }
                element = Collections::List<String>();
                component = String();
                pending = false;
                elementStarted = false;
                inTag = true;
                terminated = true;
            };

            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const char c = text.Data()[index++];
                if (c == '\r' || c == '\n') { continue; }
                if (c == separators.Terminator)
                {
                    finishSegment();
                    continue;
                }
                if (c == separators.Release)
                {
                    if (index >= text.Length())
                    {
                        SetError(error, "释放字符位于文本末尾");
                        return false;
                    }
                    inTag = false;
                    component.PushBack(text.Data()[index++]);
                    elementStarted = true;
                    pending = true;
                    continue;
                }
                if (c == separators.Component)
                {
                    inTag = false;
                    finishComponent();
                    elementStarted = true;
                    pending = true;
                    continue;
                }
                if (c == separators.Element)
                {
                    if (inTag && segment.Tag.IsEmpty())
                    {
                        SetError(error, "段标签为空");
                        return false;
                    }
                    inTag = false;
                    if (elementStarted) { finishElement(); }
                    elementStarted = true;
                    pending = true;
                    continue;
                }
                if (inTag)
                {
                    if (c == ' ' || c == '\t') { continue; }   // 段前缩进
                    segment.Tag.PushBack(c);
                    pending = true;
                    continue;
                }
                component.PushBack(c);
                elementStarted = true;
                pending = true;
            }

            if (pending || !segment.Tag.IsEmpty() || segment.Elements.Count() > 0)
            {
                SetError(error, "缺少段终止符");
                return false;
            }
            if (!terminated || parsed.Segments.Count() == 0)
            {
                SetError(error, "没有任何段");
                return false;
            }
            interchange = std::move(parsed);
            return true;
        }

        /// <summary>生成 EDIFACT 文本。</summary>
        /// <param name="interchange">交换文件。</param>
        /// <param name="writeUna">是否写出 UNA 服务字符串建议。</param>
        /// <returns>文本（每段以段终止符结束）。</returns>
        static String Write(const EdifactInterchange& interchange, bool writeUna = false)
        {
            const EdifactSeparators& separators = interchange.Separators;
            String text;
            if (writeUna)
            {
                text.Append("UNA");
                text.PushBack(separators.Component);
                text.PushBack(separators.Element);
                text.PushBack(separators.Decimal);
                text.PushBack(separators.Release);
                text.PushBack(separators.Repetition);
                text.PushBack(separators.Terminator);
            }
            for (SizeType index = 0; index < interchange.Segments.Count(); ++index)
            {
                const EdifactSegment& segment = interchange.Segments[index];
                text.Append(segment.Tag);
                for (SizeType elementIndex = 0; elementIndex < segment.Elements.Count();
                     ++elementIndex)
                {
                    text.PushBack(separators.Element);
                    const Collections::List<String>& parts = segment.Elements[elementIndex];
                    for (SizeType partIndex = 0; partIndex < parts.Count(); ++partIndex)
                    {
                        if (partIndex > 0) { text.PushBack(separators.Component); }
                        text.Append(Escape(StringView(parts[partIndex]), separators));
                    }
                }
                text.PushBack(separators.Terminator);
            }
            return text;
        }

        /// <summary>按当前服务字符转义文本（释放字符加在每个分隔符之前）。</summary>
        /// <param name="value">原文。</param>
        /// <param name="separators">服务字符。</param>
        /// <returns>转义文本。</returns>
        static String Escape(StringView value, const EdifactSeparators& separators)
        {
            String result;
            const SizeType valueLength = value.Length();
            for (SizeType index = 0; index < valueLength; ++index)
            {
                const char c = value.Data()[index];
                if (c == separators.Release || c == separators.Component ||
                    c == separators.Element || c == separators.Terminator ||
                    c == separators.Repetition)
                {
                    result.PushBack(separators.Release);
                }
                result.PushBack(c);
            }
            return result;
        }

    private:
        /// <summary>设置错误文本。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">说明。</param>
        static void SetError(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
        }
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_EDIFACT_H
