#pragma once

// ============================================================================
//  ASL/Formats/JavaClass.h
//  Java .class 文件读写：常量池、访问标志、字段、方法与属性
//
//  约定：Parse 失败时写入 error 且不修改 output；Write 非法文档返回空串。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>Java 常量池项。</summary>
    struct JavaConstant
    {
        /// <summary>常量标签（1=Utf8，3=Integer，4=Float，5=Long，6=Double，7=Class...）。</summary>
        UInt8 Tag = 1;
        /// <summary>Utf8 文本（Tag=1）。</summary>
        String Text;
        /// <summary>u32 位模式（Tag=3/4）。</summary>
        UInt32 IntBits = 0;
        /// <summary>u64 位模式（Tag=5/6）。</summary>
        UInt64 LongBits = 0;
        /// <summary>第一索引（类/字符串/引用/描述符）。</summary>
        UInt16 Index1 = 0;
        /// <summary>第二索引（NameAndType 等）。</summary>
        UInt16 Index2 = 0;
        /// <summary>MethodHandle 引用类型。</summary>
        UInt8 ReferenceKind = 0;
    };

    /// <summary>Java 属性。</summary>
    struct JavaAttribute
    {
        /// <summary>属性名常量索引。</summary>
        UInt16 NameIndex = 0;
        /// <summary>属性原始内容。</summary>
        String Info;
    };

    /// <summary>Java 字段或方法。</summary>
    struct JavaMember
    {
        /// <summary>访问标志。</summary>
        UInt16 AccessFlags = 0;
        /// <summary>名称常量索引。</summary>
        UInt16 NameIndex = 0;
        /// <summary>描述符常量索引。</summary>
        UInt16 DescriptorIndex = 0;
        /// <summary>属性列表。</summary>
        Collections::List<JavaAttribute> Attributes;
    };

    /// <summary>Java 类文件文档。</summary>
    struct JavaClassDocument
    {
        /// <summary>次版本号。</summary>
        UInt16 MinorVersion = 0;
        /// <summary>主版本号（52=Java 8）。</summary>
        UInt16 MajorVersion = 52;
        /// <summary>常量池（索引从 1 开始，Constants[0] 为占位）。</summary>
        Collections::List<JavaConstant> Constants;
        /// <summary>类访问标志。</summary>
        UInt16 AccessFlags = 0x0021;
        /// <summary>本类常量索引。</summary>
        UInt16 ThisClass = 1;
        /// <summary>父类常量索引（0 表示 Object 无父类）。</summary>
        UInt16 SuperClass = 0;
        /// <summary>接口常量索引列表。</summary>
        Collections::List<UInt16> Interfaces;
        /// <summary>字段列表。</summary>
        Collections::List<JavaMember> Fields;
        /// <summary>方法列表。</summary>
        Collections::List<JavaMember> Methods;
        /// <summary>类属性列表。</summary>
        Collections::List<JavaAttribute> Attributes;
    };

    /// <summary>Java .class 文件编解码器。</summary>
    class JavaClass final
    {
    public:
        /// <summary>解析 .class 字节序列；失败时不修改 output。</summary>
        [[nodiscard]] static bool Parse(StringView input, JavaClassDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (input.Length() < 10 || ReadBE32(input, 0) != 0xCAFEBABEu)
            {
                return Fail(error, "invalid class magic");
            }
            JavaClassDocument document;
            document.MinorVersion = ReadBE16(input, 4);
            document.MajorVersion = ReadBE16(input, 6);
            const UInt16 constantCount = ReadBE16(input, 8);
            if (constantCount == 0) { return Fail(error, "empty constant pool"); }
            SizeType pos = 10;
            JavaConstant slotZero;
            slotZero.Tag = 0;
            document.Constants.PushBack(slotZero);
            for (UInt16 i = 1; i < constantCount; ++i)
            {
                if (pos >= input.Length()) { return Fail(error, "truncated constant pool"); }
                JavaConstant constant;
                constant.Tag = static_cast<UInt8>(input[pos++]);
                switch (constant.Tag)
                {
                case 1:
                {
                    if (pos + 2 > input.Length()) { return Fail(error, "truncated utf8"); }
                    const UInt16 length = ReadBE16(input, pos);
                    pos += 2;
                    if (length > input.Length() - pos) { return Fail(error, "truncated utf8"); }
                    constant.Text = String(input.SubView(pos, length));
                    pos += length;
                    break;
                }
                case 3:
                case 4:
                    if (pos + 4 > input.Length()) { return Fail(error, "truncated number"); }
                    constant.IntBits = ReadBE32(input, pos);
                    pos += 4;
                    break;
                case 5:
                case 6:
                    if (pos + 8 > input.Length()) { return Fail(error, "truncated long"); }
                    constant.LongBits = (static_cast<UInt64>(ReadBE32(input, pos)) << 32) |
                                        ReadBE32(input, pos + 4);
                    pos += 8;
                    break;
                case 7:
                case 8:
                case 16:
                    if (pos + 2 > input.Length()) { return Fail(error, "truncated index"); }
                    constant.Index1 = ReadBE16(input, pos);
                    pos += 2;
                    break;
                case 9:
                case 10:
                case 11:
                case 12:
                case 18:
                    if (pos + 4 > input.Length()) { return Fail(error, "truncated pair"); }
                    constant.Index1 = ReadBE16(input, pos);
                    constant.Index2 = ReadBE16(input, pos + 2);
                    pos += 4;
                    break;
                case 15:
                    if (pos + 3 > input.Length()) { return Fail(error, "truncated handle"); }
                    constant.ReferenceKind = static_cast<UInt8>(input[pos]);
                    constant.Index1 = ReadBE16(input, pos + 1);
                    pos += 3;
                    break;
                default:
                    return Fail(error, "unsupported constant tag");
                }
                document.Constants.PushBack(std::move(constant));
                if ((constant.Tag == 5 || constant.Tag == 6) && i + 1 < constantCount)
                {
                    JavaConstant empty;
                    empty.Tag = 0;
                    document.Constants.PushBack(empty);
                    ++i;
                }
            }
            if (pos + 8 > input.Length()) { return Fail(error, "truncated class header"); }
            document.AccessFlags = ReadBE16(input, pos);
            document.ThisClass = ReadBE16(input, pos + 2);
            document.SuperClass = ReadBE16(input, pos + 4);
            const UInt16 interfaceCount = ReadBE16(input, pos + 6);
            pos += 8;
            if (pos + static_cast<SizeType>(interfaceCount) * 2 > input.Length())
            {
                return Fail(error, "truncated interfaces");
            }
            for (UInt16 i = 0; i < interfaceCount; ++i)
            {
                document.Interfaces.PushBack(ReadBE16(input, pos));
                pos += 2;
            }
            if (!ParseMembers(input, pos, document.Fields, error) ||
                !ParseMembers(input, pos, document.Methods, error) ||
                !ParseAttributes(input, pos, document.Attributes, error))
            {
                return false;
            }
            if (pos != input.Length()) { return Fail(error, "trailing bytes"); }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 .class 字节序列；非法文档返回空串。</summary>
        [[nodiscard]] static String Write(const JavaClassDocument& document)
        {
            if (document.Constants.IsEmpty() || document.Constants.Count() > 65535)
            {
                return String();
            }
            if (document.Constants[0].Tag != 0) { return String(); }
            String output;
            AppendBE32(0xCAFEBABEu, output);
            AppendBE16(document.MinorVersion, output);
            AppendBE16(document.MajorVersion, output);
            AppendBE16(static_cast<UInt16>(document.Constants.Count()), output);
            for (SizeType i = 1; i < document.Constants.Count(); ++i)
            {
                const JavaConstant& constant = document.Constants[i];
                if (constant.Tag == 0) { continue; }
                output.PushBack(static_cast<char>(constant.Tag));
                switch (constant.Tag)
                {
                case 1:
                    if (constant.Text.Length() > 65535) { return String(); }
                    AppendBE16(static_cast<UInt16>(constant.Text.Length()), output);
                    output.Append(constant.Text);
                    break;
                case 3:
                case 4:
                    AppendBE32(constant.IntBits, output);
                    break;
                case 5:
                case 6:
                    AppendBE32(static_cast<UInt32>(constant.LongBits >> 32), output);
                    AppendBE32(static_cast<UInt32>(constant.LongBits & 0xFFFFFFFFu), output);
                    break;
                case 7:
                case 8:
                case 16:
                    AppendBE16(constant.Index1, output);
                    break;
                case 9:
                case 10:
                case 11:
                case 12:
                case 18:
                    AppendBE16(constant.Index1, output);
                    AppendBE16(constant.Index2, output);
                    break;
                case 15:
                    output.PushBack(static_cast<char>(constant.ReferenceKind));
                    AppendBE16(constant.Index1, output);
                    break;
                default:
                    return String();
                }
            }
            AppendBE16(document.AccessFlags, output);
            AppendBE16(document.ThisClass, output);
            AppendBE16(document.SuperClass, output);
            AppendBE16(static_cast<UInt16>(document.Interfaces.Count()), output);
            for (SizeType i = 0; i < document.Interfaces.Count(); ++i)
            {
                AppendBE16(document.Interfaces[i], output);
            }
            if (!WriteMembers(document.Fields, output) ||
                !WriteMembers(document.Methods, output) ||
                !WriteAttributes(document.Attributes, output))
            {
                return String();
            }
            return output;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static bool ParseAttributes(StringView input, SizeType& pos,
                                                  Collections::List<JavaAttribute>& out,
                                                  String* error)
        {
            if (pos + 2 > input.Length()) { return Fail(error, "truncated attribute count"); }
            const UInt16 count = ReadBE16(input, pos);
            pos += 2;
            for (UInt16 i = 0; i < count; ++i)
            {
                if (pos + 6 > input.Length()) { return Fail(error, "truncated attribute"); }
                JavaAttribute attribute;
                attribute.NameIndex = ReadBE16(input, pos);
                const UInt32 length = ReadBE32(input, pos + 2);
                pos += 6;
                if (length > input.Length() - pos || length > 0x7FFFFFFFu)
                {
                    return Fail(error, "attribute overflow");
                }
                attribute.Info = String(input.SubView(pos, length));
                pos += length;
                out.PushBack(std::move(attribute));
            }
            return true;
        }

        [[nodiscard]] static bool ParseMembers(StringView input, SizeType& pos,
                                               Collections::List<JavaMember>& out,
                                               String* error)
        {
            if (pos + 2 > input.Length()) { return Fail(error, "truncated member count"); }
            const UInt16 count = ReadBE16(input, pos);
            pos += 2;
            for (UInt16 i = 0; i < count; ++i)
            {
                if (pos + 8 > input.Length()) { return Fail(error, "truncated member"); }
                JavaMember member;
                member.AccessFlags = ReadBE16(input, pos);
                member.NameIndex = ReadBE16(input, pos + 2);
                member.DescriptorIndex = ReadBE16(input, pos + 4);
                pos += 6;
                if (!ParseAttributes(input, pos, member.Attributes, error)) { return false; }
                out.PushBack(std::move(member));
            }
            return true;
        }

        [[nodiscard]] static bool WriteAttributes(const Collections::List<JavaAttribute>& attributes,
                                                  String& output)
        {
            if (attributes.Count() > 65535) { return false; }
            AppendBE16(static_cast<UInt16>(attributes.Count()), output);
            for (SizeType i = 0; i < attributes.Count(); ++i)
            {
                AppendBE16(attributes[i].NameIndex, output);
                AppendBE32(static_cast<UInt32>(attributes[i].Info.Length()), output);
                output.Append(attributes[i].Info);
            }
            return true;
        }

        [[nodiscard]] static bool WriteMembers(const Collections::List<JavaMember>& members,
                                               String& output)
        {
            if (members.Count() > 65535) { return false; }
            AppendBE16(static_cast<UInt16>(members.Count()), output);
            for (SizeType i = 0; i < members.Count(); ++i)
            {
                const JavaMember& member = members[i];
                AppendBE16(member.AccessFlags, output);
                AppendBE16(member.NameIndex, output);
                AppendBE16(member.DescriptorIndex, output);
                if (!WriteAttributes(member.Attributes, output)) { return false; }
            }
            return true;
        }

        [[nodiscard]] static UInt16 ReadBE16(StringView input, SizeType offset)
        {
            return static_cast<UInt16>(
                (static_cast<UInt16>(static_cast<unsigned char>(input[offset])) << 8) |
                static_cast<unsigned char>(input[offset + 1]));
        }

        [[nodiscard]] static UInt32 ReadBE32(StringView input, SizeType offset)
        {
            return (static_cast<UInt32>(static_cast<unsigned char>(input[offset])) << 24) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 1])) << 16) |
                   (static_cast<UInt32>(static_cast<unsigned char>(input[offset + 2])) << 8) |
                   static_cast<UInt32>(static_cast<unsigned char>(input[offset + 3]));
        }

        static void AppendBE16(UInt16 value, String& output)
        {
            output.PushBack(static_cast<char>((value >> 8) & 0xFFu));
            output.PushBack(static_cast<char>(value & 0xFFu));
        }

        static void AppendBE32(UInt32 value, String& output)
        {
            for (SizeType shift = 24; ; shift -= 8)
            {
                output.PushBack(static_cast<char>((value >> shift) & 0xFFu));
                if (shift == 0) { break; }
            }
        }
    };
}  // namespace ASL::Formats
