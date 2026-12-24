#pragma once

// ============================================================================
//  ASL/IO/Packaging/Package.h
//  OPC 包 —— 对应 System.IO.Packaging（Package / PackagePart / PackageRelationship）
//
//  OPC（Open Packaging Conventions, ECMA-376 Part 2）就是 .docx / .xlsx /
//  .vsdx / .nupkg 的容器格式：一个 ZIP，内含
//
//      /[Content_Types].xml          内容类型表（Default 按扩展名、Override 按部件）
//      /_rels/.rels                  包级关系
//      /<partUri>                    各个部件（任意字节）
//      /<dir>/_rels/<file>.rels      部件级关系
//
//  支持
//  --------------------------------------------------------------------------
//  * 打开 / 创建 / 修改包，添加删除部件，读写部件内容
//  * 包级与部件级关系（Internal 目标必须在包内，External 只记录 URI）
//  * Content_Types 的 Default / Override 双向维护
//
//  不支持
//  --------------------------------------------------------------------------
//  * 数字签名部件（_xmlsignatures）、加密、Interleaved 部件
//  * 流式写入（PackagePart 以字节数组承载内容，不提供 Stream）
// ============================================================================

#include "../../Core/Types.h"
#include "../../Runtime/Exceptions.h"
#include "../../Runtime/Convert.h"
#include "../../String.h"
#include "../../Collections/List.h"
#include "../../Collections/Dictionary.h"
#include "../../Time/DateTime.h"
#include "../../Xml/XmlNode.h"
#include "../Compression/Zip.h"
#include "../Path.h"

namespace ASL::IO::Packaging
{
    // ========================================================================
    //  枚举
    // ========================================================================
    /// <summary>类型 <c>FileMode</c>：职责与用法见下列公开成员。</summary>
    enum class FileMode : UInt8
    {
        /// <summary>枚举值 <c>Create</c>。</summary>
        Create = 1,
        /// <summary>枚举值 <c>Open</c>。</summary>
        Open = 2,
        /// <summary>枚举值 <c>OpenOrCreate</c>。</summary>
        OpenOrCreate = 3
    };

    /// <summary>类型 <c>FileAccess</c>：职责与用法见下列公开成员。</summary>
    enum class FileAccess : UInt8
    {
        /// <summary>枚举值 <c>Read</c>。</summary>
        Read = 1,
        /// <summary>枚举值 <c>Write</c>。</summary>
        Write = 2,
        /// <summary>枚举值 <c>ReadWrite</c>。</summary>
        ReadWrite = 3
    };

    /// <summary>类型 <c>TargetMode</c>：职责与用法见下列公开成员。</summary>
    enum class TargetMode : UInt8
    {
        /// <summary>枚举值 <c>Internal</c>。</summary>
        Internal = 0,
        /// <summary>枚举值 <c>External</c>。</summary>
        External = 1
    };

    /// <summary>类型 <c>CompressionOption</c>：职责与用法见下列公开成员。</summary>
    enum class CompressionOption : Int8
    {
        /// <summary>枚举值 <c>NotCompressed</c>。</summary>
        NotCompressed = -1,
        /// <summary>枚举值 <c>Normal</c>。</summary>
        Normal = 0,
        /// <summary>枚举值 <c>Maximum</c>。</summary>
        Maximum = 1,
        /// <summary>枚举值 <c>Fast</c>。</summary>
        Fast = 2,
        /// <summary>枚举值 <c>SuperFast</c>。</summary>
        SuperFast = 3
    };

    // ========================================================================
    //  PackageRelationship
    // ========================================================================
    /// <summary>类型 <c>PackageRelationship</c>：职责与用法见下列公开成员。</summary>
    class PackageRelationship
    {
    public:
        /// <summary>提供 <c>PackageRelationship</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        PackageRelationship() = default;

        /// <summary>提供 <c>PackageRelationship</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="id">外部标识符，用于在堆或表中稳定定位元素。</param>
        /// <param name="type">类型标识。</param>
        /// <param name="targetUri">其类型与用途由方法签名决定。</param>
        /// <param name="mode">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        PackageRelationship(String id, String type, String targetUri, TargetMode mode)
            : relationshipId(std::move(id))
            , relationshipType(std::move(type))
            , target(std::move(targetUri))
            , targetMode(mode)
        {}

        /// <summary>提供 <c>Id</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Id() const noexcept { return relationshipId; }
        /// <summary>提供 <c>RelationshipType</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& RelationshipType() const noexcept { return relationshipType; }
        /// <summary>提供 <c>TargetUri</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& TargetUri() const noexcept { return target; }
        /// <summary>提供 <c>TargetModeValue</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] TargetMode TargetModeValue() const noexcept { return targetMode; }

        /// <summary>设置 <c>SetId</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetId(const String& value) { relationshipId = value; }

    private:
        /// <summary>保存 <c>relationshipId</c> 的状态；类型与取值范围见声明。</summary>
        String relationshipId;
        /// <summary>保存 <c>relationshipType</c> 的状态；类型与取值范围见声明。</summary>
        String relationshipType;
        /// <summary>保存 <c>target</c> 的状态；类型与取值范围见声明。</summary>
        String target;
        /// <summary>保存 <c>targetMode</c> 的状态；类型与取值范围见声明。</summary>
        TargetMode targetMode = TargetMode::Internal;
    };

    // ========================================================================
    //  PackagePart
    // ========================================================================
    /// <summary>类型 <c>PackagePart</c>：职责与用法见下列公开成员。</summary>
    class PackagePart
    {
    public:
        /// <summary>提供 <c>PackagePart</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        PackagePart() = default;

        /// <summary>提供 <c>PackagePart</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="partUri">其类型与用途由方法签名决定。</param>
        /// <param name="contentType">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        PackagePart(String partUri, String contentType)
            : uri(std::move(partUri))
            , type(std::move(contentType))
        {}

        /// <summary>部件 URI，始终以 '/' 开头（对应 PackagePart.Uri）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Uri() const noexcept { return uri; }
        /// <summary>提供 <c>ContentType</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& ContentType() const noexcept { return type; }

        /// <summary>设置 <c>SetContentType</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetContentType(const String& value) { type = value; }

        /// <summary>获取 <c>GetBytes</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] const Collections::List<Byte>& GetBytes() const noexcept { return content; }
        /// <summary>获取 <c>GetBytes</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Collections::List<Byte>& GetBytes() noexcept { return content; }

        /// <summary>设置 <c>SetBytes</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetBytes(const Collections::List<Byte>& data) { content = data; }

        /// <summary>设置 <c>SetText</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetText(const String& text)
        {
            content.Clear();
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                content.PushBack(static_cast<Byte>(text[i]));
            }
        }

        /// <summary>获取 <c>GetText</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] String GetText() const
        {
            return String(reinterpret_cast<const char*>(content.Data()), content.Count());
        }

        /// <summary>提供 <c>Compression</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] CompressionOption Compression() const noexcept { return compression; }
        /// <summary>设置 <c>SetCompression</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetCompression(CompressionOption value) noexcept { compression = value; }

        // ---- 部件级关系 ----------------------------------------------------
        /// <summary>提供 <c>Relationships</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<PackageRelationship>& Relationships() noexcept
        {
            return relationships;
        }
        /// <summary>提供 <c>Relationships</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<PackageRelationship>& Relationships() const noexcept
        {
            return relationships;
        }

        /// <summary>函数 <c>CreateRelationship</c>：按参数完成对应操作。</summary>
        /// <param name="targetUri">输入参数 <c>targetUri</c>。</param>
        /// <param name="mode">输入参数 <c>mode</c>。</param>
        /// <param name="relationshipType">输入参数 <c>relationshipType</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] PackageRelationship CreateRelationship(const String& targetUri,
                                                            TargetMode mode,
                                                            const String& relationshipType)
        {
            PackageRelationship relationship(NextRelationshipId(), relationshipType, targetUri,
                                             mode);
            relationships.PushBack(relationship);
            return relationship;
        }

        /// <summary>提供 <c>NextRelationshipId</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String NextRelationshipId()
        {
            static Int64 counter = 1;
            StringBuilder builder;
            builder.Append("R");
            builder.Append(Runtime::Convert::ToString(counter++));
            return builder.ToStringMove();
        }

    private:
        /// <summary>保存 <c>uri</c> 的状态；类型与取值范围见声明。</summary>
        String uri;
        /// <summary>保存 <c>type</c> 的状态；类型与取值范围见声明。</summary>
        String type = String("application/octet-stream");
        /// <summary>保存 <c>content</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> content;
        /// <summary>保存 <c>relationships</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<PackageRelationship> relationships;
        /// <summary>保存 <c>compression</c> 的状态；类型与取值范围见声明。</summary>
        CompressionOption compression = CompressionOption::Normal;
    };

    // ========================================================================
    //  PackUriHelper
    // ========================================================================
    /// <summary>类型 <c>PackUriHelper</c>：职责与用法见下列公开成员。</summary>
    class PackUriHelper
    {
    public:
        /// <summary>把相对路径规范成 part URI（补前导 '/'，反斜杠转正斜杠）</summary>
        /// <param name="relativeUri">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String CreatePartUri(const String& relativeUri)
        {
            StringBuilder normalizedBuilder;
            const SizeType relativeUriLength = relativeUri.Length();
            for (SizeType i = 0; i < relativeUriLength; ++i)
            {
                const char ch = relativeUri[i];
                normalizedBuilder.Append(ch == '\\' ? '/' : ch);
            }
            String normalized = normalizedBuilder.ToString();
            if (normalized.IsEmpty() || normalized[0] != '/')
            {
                normalized = String("/") + normalized;
            }
            // 去掉重复斜杠与 "." / ".."
            Collections::List<String> segments;
            SizeType start = 0;
            while (start < normalized.Length())
            {
                SizeType end = start;
                while (end < normalized.Length() && normalized[end] != '/')
                {
                    ++end;
                }
                const String segment = normalized.SubString(start, end - start);
                if (!segment.IsEmpty() && segment.CompareTo(String(".")) != 0)
                {
                    if (segment.CompareTo(String("..")) == 0)
                    {
                        if (!segments.IsEmpty())
                        {
                            segments.PopBack();
                        }
                    }
                    else
                    {
                        segments.PushBack(segment);
                    }
                }
                start = end + 1;
            }
            StringBuilder resultBuilder;
            for (SizeType i = 0; i < segments.Count(); ++i)
            {
                resultBuilder.Append('/');
                resultBuilder.Append(segments[i].CStr());
            }
            String result = resultBuilder.ToString();
            if (result.IsEmpty())
            {
                result = String("/");
            }
            return result;
        }

        /// <summary>part URI 对应的内容类型 Default 键（扩展名，小写，不含点）</summary>
        /// <param name="partUri">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String ExtensionOf(const String& partUri)
        {
            SizeType dot = InvalidIndex;
            for (SizeType i = partUri.Length(); i > 0; --i)
            {
                if (partUri[i - 1] == '.')
                {
                    dot = i - 1;
                    break;
                }
                if (partUri[i - 1] == '/')
                {
                    break;
                }
            }
            if (dot == InvalidIndex)
            {
                return String();
            }
            StringBuilder extensionBuilder;
            for (SizeType i = dot + 1; i < partUri.Length(); ++i)
            {
                char ch = partUri[i];
                if (ch >= 'A' && ch <= 'Z')
                {
                    ch = static_cast<char>(ch - 'A' + 'a');
                }
                extensionBuilder.Append(ch);
            }
            return extensionBuilder.ToStringMove();
        }

        /// <summary>部件对应的关系部件 URI：/a/b.xml → /a/_rels/b.xml.rels</summary>
        /// <param name="partUri">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String GetRelationshipsPartUri(const String& partUri)
        {
            SizeType slash = InvalidIndex;
            const SizeType partUriLength = partUri.Length();
            for (SizeType i = 0; i < partUriLength; ++i)
            {
                if (partUri[i] == '/')
                {
                    slash = i;
                }
            }
            String directory = slash == InvalidIndex ? String() : partUri.SubString(0, slash);
            String name = slash == InvalidIndex ? partUri : partUri.SubString(slash + 1);
            return directory + String("/_rels/") + name + String(".rels");
        }
    };

    // ========================================================================
    //  Package
    // ========================================================================
    /// <summary>类型 <c>Package</c>：职责与用法见下列公开成员。</summary>
    class Package
    {
    public:
        /// <summary>提供 <c>Package</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Package() = default;

        /// <summary>提供 <c>~Package</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~Package() { Close(); }

        /// <summary>构造 <c>Package</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Package&amp;</c>。</param>
        Package(const Package&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        Package& operator=(const Package&) = delete;

        // ---- 打开 / 创建 ---------------------------------------------------
        /// <summary>函数 <c>TryOpen</c>：按参数完成对应操作。</summary>
        /// <param name="path">输入参数 <c>path</c>。</param>
        /// <param name="mode">输入参数 <c>mode</c>。</param>
        /// <param name="access">输入参数 <c>access</c>。</param>
        /// <param name="package">输入参数 <c>package</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryOpen(const String& path, FileMode mode, FileAccess access,
                                          Package& package);

        /// <summary>执行 <c>Close</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Close() noexcept
        {
            for (SizeType i = 0; i < parts.Count(); ++i)
            {
                delete parts[i];
            }
            parts.Clear();
            packageRelationships.Clear();
            contentTypes.Clear();
            partIndex.Clear();
            opened = false;
        }

        /// <summary>判断 <c>IsOpen</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsOpen() const noexcept { return opened; }
        /// <summary>提供 <c>FilePath</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& FilePath() const noexcept { return filePath; }

        // ---- 部件 ----------------------------------------------------------
        /// <summary>
        /// 注意：部件以堆对象持有（指针稳定），调用方拿到的 PackagePart* 在
        /// 后续 CreatePart 之后仍然有效
        /// </summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType PartCount() const noexcept { return parts.Count(); }

        /// <summary>提供 <c>PartAt</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] PackagePart* PartAt(SizeType index) const
        {
            return index < parts.Count() ? parts[index] : nullptr;
        }

        /// <summary>提供 <c>Parts</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<PackagePart*>& Parts() noexcept { return parts; }
        /// <summary>提供 <c>Parts</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<PackagePart*>& Parts() const noexcept { return parts; }

        /// <summary>获取 <c>GetPart</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="partUri">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] PackagePart* GetPart(const String& partUri)
        {
            const SizeType* index = partIndex.TryGetValue(PackUriHelper::CreatePartUri(partUri));
            return index == nullptr ? nullptr : parts[*index];
        }

        /// <summary>函数 <c>CreatePart</c>：按参数完成对应操作。</summary>
        /// <param name="partUri">输入参数 <c>partUri</c>。</param>
        /// <param name="contentType">输入参数 <c>contentType</c>。</param>
        /// <param name="compression">输入参数 <c>compression</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] PackagePart* CreatePart(const String& partUri, const String& contentType,
                                              CompressionOption compression =
                                                  CompressionOption::Normal)
        {
            const String normalized = PackUriHelper::CreatePartUri(partUri);
            PackagePart* existing = GetPart(normalized);
            if (existing != nullptr)
            {
                existing->SetContentType(contentType);
                existing->SetCompression(compression);
                return existing;
            }
            parts.PushBack(new PackagePart(normalized, contentType));
            partIndex[normalized] = parts.Count() - 1;
            return parts[parts.Count() - 1];
        }

        /// <summary>函数 <c>CreatePart</c>：按参数完成对应操作。</summary>
        /// <param name="partUri">输入参数 <c>partUri</c>。</param>
        /// <param name="contentType">输入参数 <c>contentType</c>。</param>
        /// <param name="content">输入参数 <c>content</c>。</param>
        /// <param name="compression">输入参数 <c>compression</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] PackagePart* CreatePart(const String& partUri, const String& contentType,
                                              const Collections::List<Byte>& content,
                                              CompressionOption compression =
                                                  CompressionOption::Normal)
        {
            PackagePart* part = CreatePart(partUri, contentType, compression);
            part->SetBytes(content);
            return part;
        }

        /// <summary>移除 <c>DeletePart</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="partUri">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool DeletePart(const String& partUri)
        {
            const String normalized = PackUriHelper::CreatePartUri(partUri);
            const SizeType* index = partIndex.TryGetValue(normalized);
            if (index == nullptr)
            {
                return false;
            }
            delete parts[*index];
            parts.RemoveAt(static_cast<Int32>(*index));
            RebuildIndex();
            return true;
        }

        // ---- 包级关系 ------------------------------------------------------
        /// <summary>提供 <c>Relationships</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<PackageRelationship>& Relationships() noexcept
        {
            return packageRelationships;
        }
        /// <summary>提供 <c>Relationships</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<PackageRelationship>& Relationships() const noexcept
        {
            return packageRelationships;
        }

        /// <summary>函数 <c>CreateRelationship</c>：按参数完成对应操作。</summary>
        /// <param name="targetUri">输入参数 <c>targetUri</c>。</param>
        /// <param name="mode">输入参数 <c>mode</c>。</param>
        /// <param name="relationshipType">输入参数 <c>relationshipType</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] PackageRelationship CreateRelationship(const String& targetUri,
                                                            TargetMode mode,
                                                            const String& relationshipType)
        {
            PackageRelationship relationship(PackagePart::NextRelationshipId(), relationshipType,
                                             targetUri, mode);
            packageRelationships.PushBack(relationship);
            return relationship;
        }

        // ---- 内容类型 ------------------------------------------------------
        /// <summary>提供 <c>ContentTypes</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::Dictionary<String, String>& ContentTypes() noexcept
        {
            return contentTypes;
        }

        /// <summary>设置 <c>SetDefaultContentType</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="extension">其类型与用途由方法签名决定。</param>
        /// <param name="contentType">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetDefaultContentType(const String& extension, const String& contentType)
        {
            contentTypes.InsertOrAssign(extension, contentType);
        }

        // ---- 保存 ----------------------------------------------------------
        /// <summary>提供 <c>Flush</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Flush();

        /// <summary>执行 <c>SaveToFile</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool SaveToFile(const String& path);

        /// <summary>打包成 ZIP 字节（便于测试或写入其它流）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<Byte> ToBytes() const;

    private:
        /// <summary>提供 <c>RebuildIndex</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void RebuildIndex()
        {
            partIndex.Clear();
            for (SizeType i = 0; i < parts.Count(); ++i)
            {
                partIndex[parts[i]->Uri()] = i;
            }
        }

        /// <summary>执行 <c>LoadFromZip</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool LoadFromZip(const Collections::List<Byte>& data);

        /// <summary>保存 <c>filePath</c> 的状态；类型与取值范围见声明。</summary>
        String filePath;
        /// <summary>保存 <c>parts</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<PackagePart*> parts;
        /// <summary>保存 <c>packageRelationships</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<PackageRelationship> packageRelationships;
        Collections::Dictionary<String, String> contentTypes;   // 扩展名 → MIME
        /// <summary>保存 <c>partIndex</c> 的状态；类型与取值范围见声明。</summary>
        Collections::Dictionary<String, SizeType> partIndex;
        /// <summary>保存 <c>access</c> 的状态；类型与取值范围见声明。</summary>
        FileAccess access = FileAccess::ReadWrite;
        /// <summary>保存 <c>opened</c> 的状态；类型与取值范围见声明。</summary>
        bool opened = false;
    };

    // ========================================================================
    //  实现
    // ========================================================================
    namespace Implementation
    {
        /// <summary>函数 <c>ReadZipText</c>：按参数完成对应操作。</summary>
        /// <param name="archive">输入参数 <c>archive</c>。</param>
        /// <param name="name">输入参数 <c>name</c>。</param>
        /// <param name="found">输入参数 <c>found</c>。</param>
        /// <returns>操作结果。</returns>
        inline String ReadZipText(const Compression::ZipArchive& archive, const String& name,
                                  bool& found)
        {
            found = false;
            Collections::List<Byte> bytes;
            if (!archive.ExtractEntry(name, bytes))
            {
                return String();
            }
            found = true;
            return String(reinterpret_cast<const char*>(bytes.Data()), bytes.Count());
        }

        /// <summary>执行 <c>RelationshipAbsoluteTarget</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="sourcePartUri">其类型与用途由方法签名决定。</param>
        /// <param name="target">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline String RelationshipAbsoluteTarget(const String& sourcePartUri, const String& target)
        {
            if (target.StartsWith("http://") || target.StartsWith("https://") ||
                target.StartsWith("file:") || target.StartsWith("/"))
            {
                return target;
            }
            // 相对目标：相对于源部件所在目录
            SizeType slash = InvalidIndex;
            const SizeType sourcePartUriLength = sourcePartUri.Length();
            for (SizeType i = 0; i < sourcePartUriLength; ++i)
            {
                if (sourcePartUri[i] == '/')
                {
                    slash = i;
                }
            }
            String directory = slash == InvalidIndex ? String() : sourcePartUri.SubString(0, slash);
            Collections::List<String> segments;
            SizeType start = 0;
            String combined = directory + String("/") + target;
            while (start <= combined.Length())
            {
                SizeType end = start;
                while (end < combined.Length() && combined[end] != '/')
                {
                    ++end;
                }
                const String segment = combined.SubString(start, end - start);
                if (!segment.IsEmpty())
                {
                    if (segment.CompareTo(String("..")) == 0)
                    {
                        if (!segments.IsEmpty())
                        {
                            segments.PopBack();
                        }
                    }
                    else if (segment.CompareTo(String(".")) != 0)
                    {
                        segments.PushBack(segment);
                    }
                }
                start = end + 1;
            }
            StringBuilder resultBuilder;
            for (SizeType i = 0; i < segments.Count(); ++i)
            {
                resultBuilder.Append('/');
                resultBuilder.Append(segments[i].CStr());
            }
            return resultBuilder.ToStringMove();
        }
    }  // namespace Implementation

    /// <summary>函数 <c>TryOpen</c>：按参数完成对应操作。</summary>
    /// <param name="path">输入参数 <c>path</c>。</param>
    /// <param name="mode">输入参数 <c>mode</c>。</param>
    /// <param name="fileAccess">输入参数 <c>fileAccess</c>。</param>
    /// <param name="package">输入参数 <c>package</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool Package::TryOpen(const String& path, FileMode mode, FileAccess fileAccess,
                                 Package& package)
    {
        package.Close();
        package.filePath = path;
        package.access = fileAccess;
        package.opened = true;

        if (mode == FileMode::Create)
        {
            return true;
        }

        Collections::List<Byte> bytes;
        if (!File::ReadAllBytes(path, bytes))
        {
            if (mode == FileMode::OpenOrCreate)
            {
                return true;   // 视为新建
            }
            package.opened = false;
            return false;
        }
        return package.LoadFromZip(bytes);
    }

    /// <summary>函数 <c>LoadFromZip</c>：按参数完成对应操作。</summary>
    /// <param name="data">输入参数 <c>data</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool Package::LoadFromZip(const Collections::List<Byte>& data)
    {
        Compression::ZipArchive archive;
        if (!archive.OpenFromMemory(data.Data(), data.Count()))
        {
            opened = false;
            return false;
        }

        // ---- [Content_Types].xml ----
        bool found = false;
        const String contentTypesXml =
            Implementation::ReadZipText(archive, String("[Content_Types].xml"), found);
        if (found)
        {
            Xml::XmlDocument document;
            try
            {
                document.LoadXml(contentTypesXml);
            }
            catch (const Runtime::Exception&)
            {
                opened = false;
                return false;
            }
            Xml::XmlElement* root = document.DocumentElement();
            if (root != nullptr)
            {
                const Collections::List<Xml::XmlNode*>& children = root->ChildNodes();
                for (SizeType i = 0; i < children.Count(); ++i)
                {
                    Xml::XmlNode* child = children[i];
                    if (child->NodeType() != Xml::XmlNodeType::Element)
                    {
                        continue;
                    }
                    Xml::XmlElement* element = static_cast<Xml::XmlElement*>(child);
                    if (element->LocalName().CompareTo(String("Default")) == 0)
                    {
                        contentTypes.InsertOrAssign(element->GetAttribute(String("Extension")),
                                                    element->GetAttribute(String("ContentType")));
                    }
                    else if (element->LocalName().CompareTo(String("Override")) == 0)
                    {
                        const String partName =
                            PackUriHelper::CreatePartUri(element->GetAttribute(String("PartName")));
                        PackagePart* part = CreatePart(partName,
                                                       element->GetAttribute(String("ContentType")));
                        (void)part;
                    }
                }
            }
        }

        // ---- 包级关系 ----
        const String rootRels =
            Implementation::ReadZipText(archive, String("_rels/.rels"), found);
        if (found)
        {
            Xml::XmlDocument document;
            try
            {
                document.LoadXml(rootRels);
            }
            catch (const Runtime::Exception&)
            {
                return false;
            }
            Xml::XmlElement* root = document.DocumentElement();
            if (root != nullptr)
            {
                const Collections::List<Xml::XmlNode*>& children = root->ChildNodes();
                for (SizeType i = 0; i < children.Count(); ++i)
                {
                    if (children[i]->NodeType() != Xml::XmlNodeType::Element)
                    {
                        continue;
                    }
                    Xml::XmlElement* element = static_cast<Xml::XmlElement*>(children[i]);
                    const String mode = element->GetAttribute(String("TargetMode"));
                    packageRelationships.PushBack(PackageRelationship(
                        element->GetAttribute(String("Id")),
                        element->GetAttribute(String("Type")),
                        element->GetAttribute(String("Target")),
                        mode.CompareTo(String("External")) == 0 ? TargetMode::External
                                                               : TargetMode::Internal));
                }
            }
        }

        // ---- 各部件 ----
        for (SizeType i = 0; i < archive.EntryCount(); ++i)
        {
            const Compression::ZipArchiveEntry& entry = archive.EntryAt(i);
            if (entry.IsDirectory())
            {
                continue;
            }
            const String name = entry.FullName;
            if (name.CompareTo(String("[Content_Types].xml")) == 0 ||
                name.CompareTo(String("_rels/.rels")) == 0)
            {
                continue;
            }
            // part 级关系部件单独处理
            if (name.Contains(String("/_rels/")))
            {
                continue;
            }
            Collections::List<Byte> content;
            if (!archive.ExtractEntry(entry, content))
            {
                return false;
            }
            const String partUri = PackUriHelper::CreatePartUri(name);
            if (GetPart(partUri) != nullptr)
            {
                GetPart(partUri)->SetBytes(content);
                continue;
            }
            PackagePart* part = CreatePart(partUri, String("application/octet-stream"));
            part->SetBytes(content);
        }

        // 未在 Override 中声明的部件用 Default 推断
        for (SizeType i = 0; i < parts.Count(); ++i)
        {
            if (parts[i]->ContentType().CompareTo(String("application/octet-stream")) != 0)
            {
                continue;
            }
            const String extension = PackUriHelper::ExtensionOf(parts[i]->Uri());
            const String* type = contentTypes.TryGetValue(extension);
            if (type != nullptr)
            {
                parts[i]->SetContentType(*type);
            }
        }

        // ---- part 级关系 ----
        for (SizeType i = 0; i < archive.EntryCount(); ++i)
        {
            const Compression::ZipArchiveEntry& entry = archive.EntryAt(i);
            const String name = entry.FullName;
            if (!name.Contains(String("/_rels/")) || !name.EndsWith(String(".rels")))
            {
                continue;
            }
            // a/_rels/b.xml.rels → 源部件 /a/b.xml
            SizeType marker = InvalidIndex;
            for (SizeType k = 0; k + 7 <= name.Length(); ++k)
            {
                if (name[k] == '/' && name.SubString(k, 7).CompareTo(String("/_rels/")) == 0)
                {
                    marker = k;
                }
            }
            if (marker == InvalidIndex)
            {
                continue;
            }
            String sourcePart = name.SubString(0, marker);
            String sourceName = name.SubString(marker + 7, name.Length() - marker - 7 - 5);
            const String sourceUri = PackUriHelper::CreatePartUri(sourcePart + String("/") + sourceName);
            PackagePart* part = GetPart(sourceUri);
            if (part == nullptr)
            {
                part = CreatePart(sourceUri, String("application/octet-stream"));
            }

            Collections::List<Byte> content;
            if (!archive.ExtractEntry(entry, content))
            {
                continue;
            }
            Xml::XmlDocument document;
            try
            {
                document.LoadXml(String(reinterpret_cast<const char*>(content.Data()),
                                        content.Count()));
            }
            catch (const Runtime::Exception&)
            {
                continue;
            }
            Xml::XmlElement* root = document.DocumentElement();
            if (root == nullptr)
            {
                continue;
            }
            const Collections::List<Xml::XmlNode*>& children = root->ChildNodes();
            for (SizeType k = 0; k < children.Count(); ++k)
            {
                if (children[k]->NodeType() != Xml::XmlNodeType::Element)
                {
                    continue;
                }
                Xml::XmlElement* element = static_cast<Xml::XmlElement*>(children[k]);
                const String mode = element->GetAttribute(String("TargetMode"));
                part->Relationships().PushBack(PackageRelationship(
                    element->GetAttribute(String("Id")),
                    element->GetAttribute(String("Type")),
                    element->GetAttribute(String("Target")),
                    mode.CompareTo(String("External")) == 0 ? TargetMode::External
                                                           : TargetMode::Internal));
            }
        }

        RebuildIndex();
        return true;
    }

    /// <summary>函数 <c>ToBytes</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline Collections::List<Byte> Package::ToBytes() const
    {
        // ---- [Content_Types].xml ----
        StringBuilder contentTypesXml;
        contentTypesXml.Append("<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n");
        contentTypesXml.Append("<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/"
                               "content-types\">");
        for (SizeType i = 0; i < parts.Count(); ++i)
        {
            const String extension = PackUriHelper::ExtensionOf(parts[i]->Uri());
            if (!extension.IsEmpty() && !contentTypes.ContainsKey(extension))
            {
                contentTypesXml.Append("<Default Extension=\"");
                contentTypesXml.Append(extension.CStr());
                contentTypesXml.Append("\" ContentType=\"");
                contentTypesXml.Append(parts[i]->ContentType().CStr());
                contentTypesXml.Append("\"/>");
            }
        }
        for (SizeType i = 0; i < parts.Count(); ++i)
        {
            contentTypesXml.Append("<Override PartName=\"");
            contentTypesXml.Append(parts[i]->Uri().CStr());
            contentTypesXml.Append("\" ContentType=\"");
            contentTypesXml.Append(parts[i]->ContentType().CStr());
            contentTypesXml.Append("\"/>");
        }
        contentTypesXml.Append("</Types>");

        struct Pending
        {
            /// <summary>保存 <c>name</c> 的状态；类型与取值范围见声明。</summary>
            String name;
            /// <summary>保存 <c>data</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<Byte> data;
        };
        Collections::List<Pending> pending;

        Pending types;
        types.name = String("[Content_Types].xml");
        const String typesText = contentTypesXml.ToString();
        for (SizeType i = 0; i < typesText.Length(); ++i)
        {
            types.data.PushBack(static_cast<Byte>(typesText[i]));
        }
        pending.PushBack(types);

        // ---- 包级关系 ----
        StringBuilder rootRels;
        rootRels.Append("<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n");
        rootRels.Append("<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/"
                        "relationships\">");
        for (SizeType i = 0; i < packageRelationships.Count(); ++i)
        {
            rootRels.Append("<Relationship Id=\"");
            rootRels.Append(packageRelationships[i].Id().CStr());
            rootRels.Append("\" Type=\"");
            rootRels.Append(packageRelationships[i].RelationshipType().CStr());
            rootRels.Append("\" Target=\"");
            rootRels.Append(packageRelationships[i].TargetUri().CStr());
            rootRels.Append("\"");
            if (packageRelationships[i].TargetModeValue() == TargetMode::External)
            {
                rootRels.Append(" TargetMode=\"External\"");
            }
            rootRels.Append("/>");
        }
        rootRels.Append("</Relationships>");
        if (!packageRelationships.IsEmpty())
        {
            Pending rels;
            rels.name = String("_rels/.rels");
            const String text = rootRels.ToString();
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                rels.data.PushBack(static_cast<Byte>(text[i]));
            }
            pending.PushBack(rels);
        }

        // ---- 部件与部件级关系 ----
        for (SizeType i = 0; i < parts.Count(); ++i)
        {
            const PackagePart& part = *parts[i];
            Pending body;
            body.name = part.Uri().StartsWith("/") ? part.Uri().SubString(1) : part.Uri();
            body.data = part.GetBytes();
            pending.PushBack(body);

            if (part.Relationships().IsEmpty())
            {
                continue;
            }
            const String relUri = PackUriHelper::GetRelationshipsPartUri(part.Uri());
            StringBuilder relsXml;
            relsXml.Append("<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n");
            relsXml.Append("<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/"
                           "relationships\">");
            for (SizeType k = 0; k < part.Relationships().Count(); ++k)
            {
                const PackageRelationship& relationship = part.Relationships()[k];
                relsXml.Append("<Relationship Id=\"");
                relsXml.Append(relationship.Id().CStr());
                relsXml.Append("\" Type=\"");
                relsXml.Append(relationship.RelationshipType().CStr());
                relsXml.Append("\" Target=\"");
                relsXml.Append(relationship.TargetUri().CStr());
                relsXml.Append("\"");
                if (relationship.TargetModeValue() == TargetMode::External)
                {
                    relsXml.Append(" TargetMode=\"External\"");
                }
                relsXml.Append("/>");
            }
            relsXml.Append("</Relationships>");

            Pending relPart;
            relPart.name = relUri.StartsWith("/") ? relUri.SubString(1) : relUri;
            const String text = relsXml.ToString();
            for (SizeType k = 0; k < text.Length(); ++k)
            {
                relPart.data.PushBack(static_cast<Byte>(text[k]));
            }
            pending.PushBack(relPart);
        }

        Compression::ZipArchive archive;
        archive.Open(String(), Compression::ZipArchiveMode::Create);
        for (SizeType i = 0; i < pending.Count(); ++i)
        {
            archive.AddEntry(pending[i].name, pending[i].data.Data(), pending[i].data.Count(), true);
        }
        return archive.ToBytes();
    }

    /// <summary>函数 <c>Flush</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline bool Package::Flush()
    {
        if (!opened)
        {
            return false;
        }
        if (filePath.IsEmpty())
        {
            return false;
        }
        const Collections::List<Byte> bytes = ToBytes();
        if (bytes.IsEmpty())
        {
            return false;
        }
        return File::WriteAllBytes(filePath, bytes.Data(), bytes.Count());
    }

    /// <summary>函数 <c>SaveToFile</c>：按参数完成对应操作。</summary>
    /// <param name="path">输入参数 <c>path</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool Package::SaveToFile(const String& path)
    {
        const Collections::List<Byte> bytes = ToBytes();
        if (bytes.IsEmpty())
        {
            return false;
        }
        filePath = path;
        return File::WriteAllBytes(path, bytes.Data(), bytes.Count());
    }

}  // namespace ASL::IO::Packaging
