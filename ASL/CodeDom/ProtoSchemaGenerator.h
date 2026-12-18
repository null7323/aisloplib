// ============================================================================
//  ASL/CodeDom/ProtoSchemaGenerator.h
//  Protocol Buffers（proto3）schema 生成器：消息 + 服务 + RPC
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  CodeDom/ 已能生成 C++ / C# / SQL，但网络服务框架的契约描述（.proto）仍然要
//  手写。字段编号、repeated 修饰、stream 方向这些细节一旦写错，只能靠 protoc
//  报错才发现。把描述结构渲染成 .proto 文本，可以让编号分配与命名校验集中在一处。
//
//  生成内容
//  --------------------------------------------------------------------------
//    * syntax = "proto3"; + 可选 package；
//    * message：字段类型映射、repeated、字段编号右对齐前的单空格；
//    * service：一元 RPC 与三种流式方向（client/server/bidi）；
//    * 2 空格缩进、LF 行尾、结构与结构之间恰好一个空行。
//
//  校验（失败时不修改输出）
//  --------------------------------------------------------------------------
//  消息/字段/RPC 名必须是标识符；字段编号范围 1..536870911 且同一消息内不重复；
//  字段名不重复；rpc 名不重复；请求/响应类型名不能为空。
// ============================================================================
#ifndef ASL_CODEDOM_PROTOSCHEMAGENERATOR_H
#define ASL_CODEDOM_PROTOSCHEMAGENERATOR_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
#include "CodeBuilder.h"

namespace ASL::CodeDom
{
    /// <summary>proto 字段描述。</summary>
    struct ProtoField
    {
        /// <summary>类型（可用 ASL 类型名，生成时映射）。</summary>
        String Type;
        /// <summary>字段名。</summary>
        String Name;
        /// <summary>字段编号（1..536870911）。</summary>
        Int32 Number = 0;
        /// <summary>是否 repeated。</summary>
        bool Repeated = false;
    };

    /// <summary>proto 消息描述。</summary>
    struct ProtoMessage
    {
        /// <summary>消息名。</summary>
        String Name;
        /// <summary>字段列表。</summary>
        Collections::List<ProtoField> Fields;
    };

    /// <summary>proto RPC 描述。</summary>
    struct ProtoRpc
    {
        /// <summary>方法名。</summary>
        String Name;
        /// <summary>请求消息类型。</summary>
        String RequestType;
        /// <summary>响应消息类型。</summary>
        String ResponseType;
        /// <summary>是否客户端流式。</summary>
        bool ClientStreaming = false;
        /// <summary>是否服务端流式。</summary>
        bool ServerStreaming = false;
    };

    /// <summary>proto 服务描述。</summary>
    struct ProtoService
    {
        /// <summary>服务名。</summary>
        String Name;
        /// <summary>方法列表。</summary>
        Collections::List<ProtoRpc> Methods;
    };

    /// <summary>proto 文件描述。</summary>
    struct ProtoFile
    {
        /// <summary>包名（可空，多级用点分隔）。</summary>
        String Package;
        /// <summary>消息列表。</summary>
        Collections::List<ProtoMessage> Messages;
        /// <summary>服务列表。</summary>
        Collections::List<ProtoService> Services;
    };

    /// <summary>proto3 schema 生成器。</summary>
    class ProtoSchemaGenerator final
    {
    public:
        /// <summary>字段编号上限。</summary>
        static constexpr Int32 MaxFieldNumber = 536870911;

        /// <summary>静态类，禁止实例化。</summary>
        ProtoSchemaGenerator() = delete;

        /// <summary>把描述渲染成 .proto 文本。</summary>
        /// <param name="file">文件描述。</param>
        /// <param name="output">输出文本；失败时保持不变。</param>
        /// <param name="error">可选错误说明。</param>
        /// <returns>成功返回 true。</returns>
        static bool Emit(const ProtoFile& file, String& output, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (!file.Package.IsEmpty() && !IsValidDottedName(StringView(file.Package)))
            {
                SetNamedError(error, "package 不是合法名字：", file.Package);
                return false;
            }
            for (SizeType index = 0; index < file.Messages.Count(); ++index)
            {
                if (!ValidateMessage(file.Messages[index], error)) { return false; }
            }
            for (SizeType index = 0; index < file.Services.Count(); ++index)
            {
                if (!ValidateService(file.Services[index], error)) { return false; }
            }

            CodeWriter writer(String("\n"), 2);
            writer.Line(String("syntax = \"proto3\";"));
            if (!file.Package.IsEmpty())
            {
                writer.BlankLine();
                writer.Line(String("package ") + file.Package + String(";"));
            }
            for (SizeType index = 0; index < file.Messages.Count(); ++index)
            {
                writer.BlankLine();
                const ProtoMessage& message = file.Messages[index];
                writer.Line(String("message ") + message.Name);
                writer.Line(String("{"));
                writer.Indent();
                for (SizeType fieldIndex = 0; fieldIndex < message.Fields.Count();
                     ++fieldIndex)
                {
                    const ProtoField& field = message.Fields[fieldIndex];
                    String line;
                    if (field.Repeated) { line.Append("repeated "); }
                    line.Append(MapType(StringView(field.Type)));
                    line.PushBack(' ');
                    line.Append(field.Name);
                    line.Append(" = ");
                    AppendInt(line, field.Number);
                    line.PushBack(';');
                    writer.Line(line);
                }
                writer.Unindent();
                writer.Line(String("}"));
            }
            for (SizeType index = 0; index < file.Services.Count(); ++index)
            {
                writer.BlankLine();
                const ProtoService& service = file.Services[index];
                writer.Line(String("service ") + service.Name);
                writer.Line(String("{"));
                writer.Indent();
                for (SizeType methodIndex = 0; methodIndex < service.Methods.Count();
                     ++methodIndex)
                {
                    const ProtoRpc& method = service.Methods[methodIndex];
                    String line("rpc ");
                    line.Append(method.Name);
                    line.Append(" (");
                    if (method.ClientStreaming) { line.Append("stream "); }
                    line.Append(method.RequestType);
                    line.Append(") returns (");
                    if (method.ServerStreaming) { line.Append("stream "); }
                    line.Append(method.ResponseType);
                    line.Append(");");
                    writer.Line(line);
                }
                writer.Unindent();
                writer.Line(String("}"));
            }
            output = writer.Text();
            return true;
        }

        /// <summary>ASL 类型名映射为 proto3 标量类型。</summary>
        /// <param name="type">类型名。</param>
        /// <returns>proto 类型名；未知类型原样返回。</returns>
        static String MapType(StringView type)
        {
            const String name(type.Trim());
            if (name == String("Int32")) { return String("int32"); }
            if (name == String("Int64")) { return String("int64"); }
            if (name == String("UInt32")) { return String("uint32"); }
            if (name == String("UInt64")) { return String("uint64"); }
            if (name == String("Int16")) { return String("int32"); }
            if (name == String("UInt16")) { return String("uint32"); }
            if (name == String("Int8")) { return String("int32"); }
            if (name == String("UInt8")) { return String("uint32"); }
            if (name == String("Float32")) { return String("float"); }
            if (name == String("Float64")) { return String("double"); }
            if (name == String("Boolean")) { return String("bool"); }
            if (name == String("String")) { return String("string"); }
            if (name == String("Bytes")) { return String("bytes"); }
            return name;
        }

        /// <summary>是否为合法 proto 标识符。</summary>
        /// <param name="name">名字。</param>
        /// <returns>合法返回 true。</returns>
        static bool IsValidIdentifier(StringView name)
        {
            const StringView trimmed = name.Trim();
            if (trimmed.IsEmpty()) { return false; }
            for (SizeType index = 0; index < trimmed.Length(); ++index)
            {
                const char c = trimmed.Data()[index];
                const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
                const bool digit = c >= '0' && c <= '9';
                if (index == 0)
                {
                    if (!letter && c != '_') { return false; }
                    continue;
                }
                if (!letter && !digit && c != '_' && c != '.') { return false; }
            }
            return true;
        }

    private:
        /// <summary>点分隔名字校验。</summary>
        /// <param name="name">名字。</param>
        /// <returns>合法返回 true。</returns>
        static bool IsValidDottedName(StringView name)
        {
            const StringView trimmed = name.Trim();
            if (trimmed.IsEmpty()) { return false; }
            SizeType start = 0;
            while (start <= trimmed.Length())
            {
                SizeType end = start;
                while (end < trimmed.Length() && trimmed.Data()[end] != '.') { ++end; }
                const StringView part = trimmed.SubString(start, end - start);
                if (part.IsEmpty()) { return false; }
                for (SizeType index = 0; index < part.Length(); ++index)
                {
                    const char c = part.Data()[index];
                    const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
                    const bool digit = c >= '0' && c <= '9';
                    if (index == 0)
                    {
                        if (!letter && c != '_') { return false; }
                        continue;
                    }
                    if (!letter && !digit && c != '_') { return false; }
                }
                if (end >= trimmed.Length()) { break; }
                start = end + 1;
            }
            return true;
        }

        /// <summary>校验一个消息。</summary>
        /// <param name="message">消息。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>合法返回 true。</returns>
        static bool ValidateMessage(const ProtoMessage& message, String* error)
        {
            if (!IsValidIdentifier(StringView(message.Name)) ||
                message.Name.Contains(String(".")))
            {
                SetNamedError(error, "消息名不是合法标识符：", message.Name);
                return false;
            }
            for (SizeType index = 0; index < message.Fields.Count(); ++index)
            {
                const ProtoField& field = message.Fields[index];
                if (!IsValidIdentifier(StringView(field.Name)) ||
                    field.Name.Contains(String(".")))
                {
                    SetNamedError(error, "字段名不是合法标识符：", field.Name);
                    return false;
                }
                if (field.Type.IsEmpty())
                {
                    SetNamedError(error, "字段缺少类型：", field.Name);
                    return false;
                }
                if (field.Number < 1 || field.Number > MaxFieldNumber)
                {
                    SetNamedError(error, "字段编号越界：", field.Name);
                    return false;
                }
                for (SizeType other = 0; other < index; ++other)
                {
                    if (message.Fields[other].Number == field.Number)
                    {
                        SetNamedError(error, "字段编号重复：", field.Name);
                        return false;
                    }
                    if (message.Fields[other].Name == field.Name)
                    {
                        SetNamedError(error, "字段名重复：", field.Name);
                        return false;
                    }
                }
            }
            return true;
        }

        /// <summary>校验一个服务。</summary>
        /// <param name="service">服务。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>合法返回 true。</returns>
        static bool ValidateService(const ProtoService& service, String* error)
        {
            if (!IsValidIdentifier(StringView(service.Name)) ||
                service.Name.Contains(String(".")))
            {
                SetNamedError(error, "服务名不是合法标识符：", service.Name);
                return false;
            }
            for (SizeType index = 0; index < service.Methods.Count(); ++index)
            {
                const ProtoRpc& method = service.Methods[index];
                if (!IsValidIdentifier(StringView(method.Name)) ||
                    method.Name.Contains(String(".")))
                {
                    SetNamedError(error, "RPC 名不是合法标识符：", method.Name);
                    return false;
                }
                if (method.RequestType.IsEmpty())
                {
                    SetNamedError(error, "RPC 缺少请求类型：", method.Name);
                    return false;
                }
                if (method.ResponseType.IsEmpty())
                {
                    SetNamedError(error, "RPC 缺少响应类型：", method.Name);
                    return false;
                }
                for (SizeType other = 0; other < index; ++other)
                {
                    if (service.Methods[other].Name == method.Name)
                    {
                        SetNamedError(error, "RPC 名重复：", method.Name);
                        return false;
                    }
                }
            }
            return true;
        }

        /// <summary>追加十进制整数。</summary>
        /// <param name="text">目标文本。</param>
        /// <param name="value">数值。</param>
        static void AppendInt(String& text, Int32 value)
        {
            char buffer[16];
            SizeType length = 0;
            Int64 remaining = value < 0 ? -static_cast<Int64>(value) : value;
            if (value < 0) { text.PushBack('-'); }
            do
            {
                buffer[length++] = static_cast<char>('0' + remaining % 10);
                remaining /= 10;
            } while (remaining != 0 && length < 16);
            while (length > 0) { text.PushBack(buffer[--length]); }
        }

        /// <summary>设置带名字的错误文本。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="prefix">前缀。</param>
        /// <param name="name">名字。</param>
        static void SetNamedError(String* error, const char* prefix, const String& name)
        {
            if (error == nullptr) { return; }
            String text(prefix);
            text.Append(name);
            *error = std::move(text);
        }
    };
}  // namespace ASL::CodeDom

#endif  // ASL_CODEDOM_PROTOSCHEMAGENERATOR_H
