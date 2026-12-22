// ASL/Formats/Iso20022Header.h
// ISO 20022 XML 报文根元素与命名空间
#ifndef ASL_FORMATS_ISO20022HEADER_H
#define ASL_FORMATS_ISO20022HEADER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>ISO 20022 报文头部字段。</summary>
    struct Iso20022Fields
    {
        /// <summary>根元素名（规范报文固定为 Document）。</summary>
        String RootElement;
        /// <summary>默认命名空间 URI。</summary>
        String Namespace;
        /// <summary>消息类型（命名空间最后一段，如 pain.001.001.09）。</summary>
        String MessageType;
        /// <summary>消息版本（消息类型最后一段，如 09）。</summary>
        String Version;
    };

    /// <summary>ISO 20022 XML 头部解析器。</summary>
    /// <remarks>
    /// 规范报文的根元素形如
    /// &lt;Document xmlns="urn:iso:std:iso:20022:tech:xsd:pain.001.001.09"&gt;，
    /// 命名空间尾部既编码了业务域（pain、pacs、camt），也编码了消息版本。
    /// 解析器只读取根元素名、默认命名空间以及由它派生的消息类型与版本，
    /// 不做 XML 语法层面的完整校验。
    /// </remarks>
    class Iso20022Header final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Iso20022Header() = delete;
        /// <summary>解析报文头。</summary>
        /// <param name="text">XML 文本。</param>
        /// <param name="fields">输出字段。</param>
        /// <returns>同时找到 Document 根元素与默认命名空间时返回 true。</returns>
        static bool Parse(StringView text, Iso20022Fields& fields)
        {
            if (text.IndexOf(StringView("<Document")) == StringView::NPos) { return false; }
            const SizeType attribute = text.IndexOf(StringView("xmlns=\""));
            if (attribute == StringView::NPos) { return false; }
            const SizeType begin = attribute + 7;
            SizeType end = begin;
            while (end < text.Length() && text.Data()[end] != '"') { ++end; }
            if (end >= text.Length() || end == begin) { return false; }
            Iso20022Fields result;
            result.RootElement = String("Document");
            result.Namespace = String(text.SubString(begin, end - begin));
            result.MessageType = MessageTypeFromNamespace(StringView(result.Namespace));
            const SizeType dot = result.MessageType.LastIndexOf('.');
            if (dot != StringView::NPos) { result.Version = result.MessageType.SubString(dot + 1); }
            fields = std::move(result);
            return true;
        }
        /// <summary>从命名空间 URI 提取消息类型。</summary>
        /// <param name="nameSpace">命名空间 URI。</param>
        /// <returns>最后一个冒号之后的部分；无冒号时返回整串。</returns>
        [[nodiscard]] static String MessageTypeFromNamespace(StringView nameSpace)
        {
            const SizeType colon = nameSpace.LastIndexOf(':');
            if (colon == StringView::NPos) { return String(nameSpace); }
            return String(nameSpace.SubString(colon + 1));
        }
        /// <summary>快速判断文本是否像一份 ISO 20022 报文。</summary>
        /// <param name="text">XML 文本。</param>
        /// <returns>含 Document 根元素且命名空间前缀匹配时返回 true。</returns>
        [[nodiscard]] static bool Validate(StringView text) noexcept
        {
            return text.Contains(StringView("<Document")) &&
                text.Contains(StringView("urn:iso:std:iso:20022"));
        }
    };
}
#endif  // ASL_FORMATS_ISO20022HEADER_H
