#pragma once

// ============================================================================
//  ASL/Xml/Resolvers/XmlResolver.h
//  XML 外部资源解析（对应 System.Xml.XmlResolver / XmlUrlResolver /
//  XmlPreloadedResolver）
//
//  用途
//  --------------------------------------------------------------------------
//  XML 文档可以通过 URI 引用外部实体、外部 DTD 或包含文件。XmlResolver 就是
//  把"URI → 字节流"这一步抽象出来的钩子：
//    * XmlUrlResolver      —— 本地文件与 file:// URI（不做网络请求，
//                             需要 HTTP 时由调用方自己实现子类）；
//    * XmlPreloadedResolver —— 预先登记在内存里的 URI（测试、离线文档、
//                             把资源打包进程序时最常用）。
//
//  安全提示
//  --------------------------------------------------------------------------
//  解析不可信 XML 时不要打开 DTD / 外部实体（XXE 攻击）：XmlReaderSettings
//  的 DtdProcessing 默认为 Prohibit，XmlResolver 只在调用方显式请求时才用到。
// ============================================================================

#include "../../Collections/Dictionary.h"
#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../IO/File.h"
#include "../../Runtime/Exceptions.h"
#include "../../String.h"
#include "../XmlNode.h"

namespace ASL::Xml::Resolvers
{
    // ========================================================================
    //  XmlResolver
    // ========================================================================
    /// <summary>类型 <c>XmlResolver</c>：职责与用法见下列公开成员。</summary>
    class XmlResolver
    {
    public:
        /// <summary>提供 <c>~XmlResolver</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~XmlResolver() = default;

        /// <summary>把相对 URI 解析成绝对 URI；失败返回 false</summary>
        virtual bool ResolveUri(const String& baseUri, const String& relativeUri,
                                String& absoluteUri)
        {
            if (relativeUri.IsEmpty())
            {
                absoluteUri = baseUri;
                return !absoluteUri.IsEmpty();
            }
            // 已经是绝对 URI（含 scheme）或绝对路径
            if (HasScheme(relativeUri) || IsAbsolutePath(relativeUri))
            {
                absoluteUri = relativeUri;
                return true;
            }
            if (baseUri.IsEmpty())
            {
                return false;
            }
            String directory = baseUri;
            SizeType separator = 0;
            bool found = false;
            const SizeType baseUriLength = baseUri.Length();
            for (SizeType i = 0; i < baseUriLength; ++i)
            {
                if (baseUri[i] == '/' || baseUri[i] == '\\')
                {
                    separator = i;
                    found = true;
                }
            }
            if (found)
            {
                directory = baseUri.SubString(0, separator + 1);
            }
            absoluteUri = directory + relativeUri;
            return true;
        }

        /// <summary>读取 URI 指向的内容；失败返回 false</summary>
        virtual bool GetEntity(const String& /*absoluteUri*/, Collections::List<Byte>& /*data*/)
        {
            return false;
        }

        /// <summary>读取为文本（UTF-8）</summary>
        /// <param name="absoluteUri">其类型与用途由方法签名决定。</param>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual bool GetString(const String& absoluteUri, String& text)
        {
            Collections::List<Byte> data;
            if (!GetEntity(absoluteUri, data))
            {
                return false;
            }
            if (data.IsEmpty())
            {
                text = String();
                return true;
            }
            text = String(reinterpret_cast<const char*>(data.Data()), data.Count());
            return true;
        }

        /// <summary>直接解析成 DOM 文档</summary>
        /// <param name="document">其类型与用途由方法签名决定。</param>
        /// <param name="baseUri">其类型与用途由方法签名决定。</param>
        /// <param name="relativeUri">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool LoadDocument(XmlDocument& document, const String& baseUri, const String& relativeUri)
        {
            String absolute;
            if (!ResolveUri(baseUri, relativeUri, absolute))
            {
                return false;
            }
            String text;
            if (!GetString(absolute, text))
            {
                return false;
            }
            document.LoadXml(text);
            return true;
        }

    protected:
        /// <summary>判断当前对象是否具有 <c>HasScheme</c> 描述的特征或成员。</summary>
        /// <param name="uri">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool HasScheme(const String& uri)
        {
            SizeType colon = uri.IndexOf(':');
            if (colon == InvalidIndex || colon < 2)
            {
                return false;
            }
            for (SizeType i = 0; i < colon; ++i)
            {
                char character = uri[i];
                bool valid = (character >= 'a' && character <= 'z') ||
                             (character >= 'A' && character <= 'Z') ||
                             (i > 0 && ((character >= '0' && character <= '9') ||
                                        character == '+' || character == '-' || character == '.'));
                if (!valid)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>判断 <c>IsAbsolutePath</c> 描述的条件是否成立。</summary>
        /// <param name="uri">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsAbsolutePath(const String& uri)
        {
            if (uri.Length() >= 1 && (uri[0] == '/' || uri[0] == '\\'))
            {
                return true;
            }
            // Windows 盘符
            return uri.Length() >= 2 && uri[1] == ':' &&
                   ((uri[0] >= 'a' && uri[0] <= 'z') || (uri[0] >= 'A' && uri[0] <= 'Z'));
        }
    };

    // ========================================================================
    //  XmlUrlResolver —— 本地文件
    // ========================================================================
    /// <summary>类型 <c>XmlUrlResolver</c>：职责与用法见下列公开成员。</summary>
    class XmlUrlResolver : public XmlResolver
    {
    public:
        /// <summary>可选的基准目录：相对路径按它解析</summary>
        String BaseDirectory;

        /// <summary>提供 <c>XmlUrlResolver</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XmlUrlResolver() = default;

        /// <summary>提供 <c>XmlUrlResolver</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="baseDirectory">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit XmlUrlResolver(String baseDirectory)
            : BaseDirectory(std::move(baseDirectory))
        {}

        /// <summary>提供 <c>ResolveUri</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="baseUri">其类型与用途由方法签名决定。</param>
        /// <param name="relativeUri">其类型与用途由方法签名决定。</param>
        /// <param name="absoluteUri">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool ResolveUri(const String& baseUri, const String& relativeUri, String& absoluteUri) override
        {
            if (!BaseDirectory.IsEmpty() && !relativeUri.IsEmpty() &&
                !HasScheme(relativeUri) && !IsAbsolutePath(relativeUri))
            {
                String directory = BaseDirectory;
                if (directory.Length() > 0)
                {
                    char last = directory[directory.Length() - 1];
                    if (last != '/' && last != '\\')
                    {
                        directory = directory + String("/");
                    }
                }
                absoluteUri = directory + relativeUri;
                return true;
            }
            return XmlResolver::ResolveUri(baseUri, relativeUri, absoluteUri);
        }

        /// <summary>获取 <c>GetEntity</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="absoluteUri">其类型与用途由方法签名决定。</param>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        bool GetEntity(const String& absoluteUri, Collections::List<Byte>& data) override
        {
            String path = StripFileScheme(absoluteUri);
            if (path.IsEmpty())
            {
                return false;
            }
            return IO::File::ReadAllBytes(path, data);
        }

    private:
        /// <summary>提供 <c>StripFileScheme</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="uri">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String StripFileScheme(const String& uri)
        {
            if (uri.StartsWith(String("file://")))
            {
                String rest = uri.SubString(7);
                // file:///C:/x → C:/x（去掉多余的前导斜杠）
                if (rest.Length() >= 3 && rest[0] == '/' && rest[2] == ':')
                {
                    return rest.SubString(1);
                }
                return rest;
            }
            if (HasScheme(uri))
            {
                return String();   // 非 file scheme：本解析器不处理网络
            }
            return uri;
        }
    };

    // ========================================================================
    //  XmlPreloadedResolver —— 内存中的 URI → 内容
    // ========================================================================
    /// <summary>类型 <c>XmlPreloadedResolver</c>：职责与用法见下列公开成员。</summary>
    class XmlPreloadedResolver : public XmlResolver
    {
    private:
        /// <summary>保存 <c>entries</c> 的状态；类型与取值范围见声明。</summary>
        Collections::Dictionary<String, Collections::List<Byte>> entries;

    public:
        /// <summary>提供 <c>XmlPreloadedResolver</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        XmlPreloadedResolver() = default;

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="uri">其类型与用途由方法签名决定。</param>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Add(const String& uri, const Byte* data, SizeType length)
        {
            Collections::List<Byte> content;
            if (length > 0)
            {
                content.PushRange(data, length);
            }
            entries.InsertOrAssign(uri, std::move(content));
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="uri">其类型与用途由方法签名决定。</param>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Add(const String& uri, const String& text)
        {
            Add(uri, reinterpret_cast<const Byte*>(text.CStr()), text.Length());
        }

        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="uri">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Contains(const String& uri) const
        {
            return entries.Contains(uri);
        }

        /// <summary>获取 <c>GetEntity</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="absoluteUri">其类型与用途由方法签名决定。</param>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        bool GetEntity(const String& absoluteUri, Collections::List<Byte>& data) override
        {
            const Collections::List<Byte>* content = entries.TryGetValue(absoluteUri);
            if (content == nullptr)
            {
                return false;
            }
            data = *content;
            return true;
        }

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return entries.Count();
        }
    };
}  // namespace ASL::Xml::Resolvers
