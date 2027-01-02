#pragma once

// ============================================================================
//  ASL/Xml/XmlWriter.h
//  XML 写出器（对应 System.Xml.XmlWriter）
//
//  行为约定
//  --------------------------------------------------------------------------
//  * 开始标签是"延迟闭合"的：WriteStartElement 之后还可以继续
//    WriteAttributeString，直到写入第一个子节点/文本时才补上 '>'；
//    这样可以避免调用方自己记状态；
//  * 属性必须在任何内容之前写完，否则抛 InvalidOperationException
//    （与 .NET 一致）；
//  * Indent = true 时按层级自动换行缩进；纯文本内容不缩进（否则会改变
//    文本语义）。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"

#include "../IO/File.h"
#include "XmlReader.h"

namespace ASL::Xml
{
    /// <summary>类型 <c>XmlWriterSettings</c>：职责与用法见下列公开成员。</summary>
    class XmlWriterSettings
    {
    public:
        /// <summary>保存 <c>Indent</c> 的状态；类型与取值范围见声明。</summary>
        bool Indent;
        /// <summary>保存 <c>IndentChars</c> 的状态；类型与取值范围见声明。</summary>
        SizeType IndentChars;
        /// <summary>保存 <c>OmitXmlDeclaration</c> 的状态；类型与取值范围见声明。</summary>
        bool OmitXmlDeclaration;
        /// <summary>保存 <c>Encoding</c> 的状态；类型与取值范围见声明。</summary>
        String Encoding;

        /// <summary>提供 <c>XmlWriterSettings</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XmlWriterSettings() noexcept
            : Indent(true)
            , IndentChars(2)
            , OmitXmlDeclaration(false)
            , Encoding("utf-8")
        {}
    };

    /// <summary>类型 <c>XmlWriter</c>：职责与用法见下列公开成员。</summary>
    class XmlWriter
    {
    private:
        /// <summary>保存 <c>buffer</c> 的状态；类型与取值范围见声明。</summary>
        StringBuilder buffer;
        /// <summary>保存 <c>settings</c> 的状态；类型与取值范围见声明。</summary>
        XmlWriterSettings settings;
        /// <summary>保存 <c>openElements</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<String> openElements;
        bool startTagOpen;      ///< 当前元素已写 "<name"，还没补 '>'
        bool hasContent;        ///< 当前元素是否已经有子内容
        /// <summary>保存 <c>documentStarted</c> 的状态；类型与取值范围见声明。</summary>
        bool documentStarted;

        /// <summary>执行 <c>WriteIndent</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteIndent()
        {
            if (!settings.Indent)
            {
                return;
            }
            for (SizeType i = 0; i < openElements.Count(); ++i)
            {
                for (SizeType c = 0; c < settings.IndentChars; ++c)
                {
                    buffer.Append(' ');
                }
            }
        }

        /// <summary>执行 <c>CloseStartTag</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void CloseStartTag()
        {
            if (!startTagOpen)
            {
                return;
            }
            buffer.Append('>');
            startTagOpen = false;
        }

    public:
        /// <summary>提供 <c>XmlWriter</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="writerSettings">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit XmlWriter(XmlWriterSettings writerSettings = XmlWriterSettings())
            : settings(std::move(writerSettings))
            , startTagOpen(false)
            , hasContent(false)
            , documentStarted(false)
        {}

        // --------------------------------------------------------------------
        // 文档
        // --------------------------------------------------------------------
        /// <summary>执行 <c>WriteStartDocument</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteStartDocument()
        {
            if (documentStarted)
            {
                return;
            }
            documentStarted = true;
            if (settings.OmitXmlDeclaration)
            {
                return;
            }
            buffer.Append("<?xml version=\"1.0\" encoding=\"");
            buffer.Append(settings.Encoding.CStr(), settings.Encoding.Length());
            buffer.Append("\"?>");
            if (settings.Indent)
            {
                buffer.Append('\n');
            }
        }

        /// <summary>执行 <c>WriteEndDocument</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteEndDocument()
        {
            while (!openElements.IsEmpty())
            {
                WriteEndElement();
            }
            Flush();
        }

        // --------------------------------------------------------------------
        // 元素
        // --------------------------------------------------------------------
        /// <summary>执行 <c>WriteStartElement</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteStartElement(const String& name)
        {
            if (!documentStarted)
            {
                WriteStartDocument();
            }
            CloseStartTag();
            if (!openElements.IsEmpty() && (!hasContent || settings.Indent))
            {
                if (settings.Indent)
                {
                    buffer.Append('\n');
                }
            }
            WriteIndent();
            buffer.Append('<');
            buffer.Append(name.CStr(), name.Length());
            openElements.PushBack(name);
            startTagOpen = true;
            hasContent = false;
        }

        /// <summary>执行 <c>WriteEndElement</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteEndElement()
        {
            if (openElements.IsEmpty())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("No open element to close");
            }
            String name = openElements[openElements.Count() - 1];
            openElements.PopBack();

            if (startTagOpen)
            {
                // 空元素：写成自闭合形式
                buffer.Append("/>");
                startTagOpen = false;
            }
            else
            {
                if (settings.Indent && hasContent)
                {
                    buffer.Append('\n');
                    WriteIndent();
                }
                buffer.Append("</");
                buffer.Append(name.CStr(), name.Length());
                buffer.Append('>');
            }
            hasContent = true;
            if (!openElements.IsEmpty())
            {
                hasContent = true;
            }
        }

        /// <summary>执行 <c>WriteElementString</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteElementString(const String& name, const String& value)
        {
            WriteStartElement(name);
            WriteString(value);
            WriteEndElement();
        }

        /// <summary>执行 <c>WriteAttributeString</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteAttributeString(const String& name, const String& value)
        {
            if (!startTagOpen)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation(
                    "Attributes must be written before any content");
            }
            buffer.Append(' ');
            buffer.Append(name.CStr(), name.Length());
            buffer.Append("=\"");
            Implementation::AppendEscapedAttribute(buffer, value);
            buffer.Append('"');
        }

        // --------------------------------------------------------------------
        // 内容
        // --------------------------------------------------------------------
        /// <summary>执行 <c>WriteString</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteString(const String& text)
        {
            if (text.IsEmpty())
            {
                return;
            }
            CloseStartTag();
            Implementation::AppendEscapedText(buffer, text);
            hasContent = true;
        }

        /// <summary>执行 <c>WriteRaw</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteRaw(const String& text)
        {
            CloseStartTag();
            buffer.Append(text.CStr(), text.Length());
            hasContent = true;
        }

        /// <summary>执行 <c>WriteCData</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteCData(const String& text)
        {
            CloseStartTag();
            buffer.Append("<![CDATA[");
            // CDATA 里不能出现 "]]>"，按规范拆分
            String remaining = text;
            while (true)
            {
                SizeType end = remaining.IndexOf(String("]]>"));
                if (end == InvalidIndex)
                {
                    buffer.Append(remaining.CStr(), remaining.Length());
                    break;
                }
                String head = remaining.SubString(0, end + 2);
                buffer.Append(head.CStr(), head.Length());
                buffer.Append("]]><![CDATA[");
                remaining = remaining.SubString(end + 3);
            }
            buffer.Append("]]>");
            hasContent = true;
        }

        /// <summary>执行 <c>WriteComment</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteComment(const String& text)
        {
            CloseStartTag();
            if (settings.Indent && hasContent)
            {
                buffer.Append('\n');
                WriteIndent();
            }
            buffer.Append("<!--");
            buffer.Append(text.CStr(), text.Length());
            buffer.Append("-->");
            hasContent = true;
        }

        /// <summary>执行 <c>WriteProcessingInstruction</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="target">其类型与用途由方法签名决定。</param>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WriteProcessingInstruction(const String& target, const String& data)
        {
            CloseStartTag();
            buffer.Append("<?");
            buffer.Append(target.CStr(), target.Length());
            if (!data.IsEmpty())
            {
                buffer.Append(' ');
                buffer.Append(data.CStr(), data.Length());
            }
            buffer.Append("?>");
            hasContent = true;
        }

        // --------------------------------------------------------------------
        // 输出
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Flush</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Flush()
        {
            CloseStartTag();
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            return buffer.ToString();
        }

        /// <summary>返回 <c>Length</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Length() const noexcept
        {
            return buffer.Length();
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset()
        {
            buffer.Clear();
            openElements.Clear();
            startTagOpen = false;
            hasContent = false;
            documentStarted = false;
        }

        /// <summary>执行 <c>SaveToFile</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool SaveToFile(const String& path) const
        {
            return IO::File::WriteAllText(path, buffer.ToString());
        }
    };
}  // namespace ASL::Xml
