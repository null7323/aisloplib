#pragma once

// ============================================================================
//  ASL/CodeDom/OpenApiEmitter.h
//  OpenAPI 3.0 YAML 生成 —— 由操作模型生成 paths / parameters / responses
//
//  生成内容
//  --------------------------------------------------------------------------
//  * openapi: 3.0.3 与 info.{title, version, description}；
//  * 按路径首次出现顺序归组，再按操作顺序输出 HTTP 方法；
//  * 每个操作输出 operationId、summary、parameters（name/in/required/
//    description/schema.type）与 responses（状态码单引号、description，
//    可选 application/json 响应 schema，数组类型输出 items）。
//
//  校验
//  --------------------------------------------------------------------------
//  * title / version 非空，路径以 '/' 开头；
//  * 方法限定 get/post/put/delete/patch/head/options/trace（大小写不敏感）；
//  * 同一路径不允许重复方法；参数 in 限于 query/header/path/cookie，
//    path 参数必须 Required；响应至少一个且状态码不重复。
//  失败时输出参数保持不变。
// ============================================================================

#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>OpenAPI 参数描述。</summary>
    struct OpenApiParameter final
    {
        /// <summary>参数名。</summary>
        String Name;
        /// <summary>参数位置：query / header / path / cookie。</summary>
        String In = String("query");
        /// <summary>是否必填。</summary>
        bool Required = false;
        /// <summary>参数类型（常用语言类型名）。</summary>
        String Type = String("String");
        /// <summary>参数说明。</summary>
        String Description;
    };

    /// <summary>OpenAPI 响应描述。</summary>
    struct OpenApiResponse final
    {
        /// <summary>HTTP 状态码文本，默认 "200"。</summary>
        String Status = String("200");
        /// <summary>响应说明，默认 "OK"。</summary>
        String Description = String("OK");
        /// <summary>响应体类型；为空表示无响应体。</summary>
        String SchemaType;
    };

    /// <summary>OpenAPI 操作描述。</summary>
    struct OpenApiOperation final
    {
        /// <summary>HTTP 方法（get/post/put/delete/patch/head/options/trace）。</summary>
        String Method = String("get");
        /// <summary>路径模板（以 '/' 开头）。</summary>
        String Path;
        /// <summary>操作标识。</summary>
        String OperationId;
        /// <summary>操作摘要。</summary>
        String Summary;
        /// <summary>参数列表。</summary>
        Collections::List<OpenApiParameter> Parameters;
        /// <summary>响应列表（至少一个）。</summary>
        Collections::List<OpenApiResponse> Responses;
    };

    /// <summary>OpenAPI 文档元信息。</summary>
    struct OpenApiInfo final
    {
        /// <summary>API 标题。</summary>
        String Title = String("API");
        /// <summary>API 版本。</summary>
        String Version = String("1.0.0");
        /// <summary>API 描述。</summary>
        String Description;
    };

    /// <summary>OpenAPI 文档模型。</summary>
    struct OpenApiDocument final
    {
        /// <summary>文档元信息。</summary>
        OpenApiInfo Info;
        /// <summary>操作列表（可为空）。</summary>
        Collections::List<OpenApiOperation> Operations;
    };

    /// <summary>OpenAPI 3.0 YAML 生成器。</summary>
    class OpenApiEmitter final
    {
    public:
        /// <summary>生成 OpenAPI YAML 文档。</summary>
        /// <param name="document">文档模型。</param>
        /// <param name="output">输出：YAML 文本；失败时保持不变。</param>
        /// <param name="error">可选错误消息输出。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Emit(const OpenApiDocument& document, String& output,
                                       String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (document.Info.Title.IsEmpty())
            {
                return Fail(error, "info title must not be empty");
            }
            if (document.Info.Version.IsEmpty())
            {
                return Fail(error, "info version must not be empty");
            }
            for (SizeType i = 0; i < document.Operations.Count(); ++i)
            {
                const OpenApiOperation& operation = document.Operations[i];
                const String method = Lower(operation.Method);
                if (!IsValidMethod(method))
                {
                    return Fail(error, "invalid http method: ", operation.Method);
                }
                if (operation.Path.IsEmpty() || operation.Path[0] != '/')
                {
                    return Fail(error, "path must start with '/': ", operation.Path);
                }
                if (operation.Responses.IsEmpty())
                {
                    return Fail(error, "operation requires at least one response: ", operation.Path);
                }
                for (SizeType j = 0; j < i; ++j)
                {
                    if (Lower(document.Operations[j].Method) == method &&
                        document.Operations[j].Path == operation.Path)
                    {
                        return Fail(error, "duplicate operation: ", method + String(" ") +
                                    operation.Path);
                    }
                }
                for (SizeType p = 0; p < operation.Parameters.Count(); ++p)
                {
                    const OpenApiParameter& parameter = operation.Parameters[p];
                    if (parameter.Name.IsEmpty())
                    {
                        return Fail(error, "parameter missing name");
                    }
                    if (parameter.Type.IsEmpty())
                    {
                        return Fail(error, "parameter missing type: ", parameter.Name);
                    }
                    const String location = Lower(parameter.In);
                    if (location != String("query") && location != String("header") &&
                        location != String("path") && location != String("cookie"))
                    {
                        return Fail(error, "invalid parameter location: ", parameter.In);
                    }
                    if (location == String("path") && !parameter.Required)
                    {
                        return Fail(error, "path parameter must be required: ", parameter.Name);
                    }
                    for (SizeType q = 0; q < p; ++q)
                    {
                        if (operation.Parameters[q].Name == parameter.Name &&
                            Lower(operation.Parameters[q].In) == location)
                        {
                            return Fail(error, "duplicate parameter: ", parameter.Name);
                        }
                    }
                }
                for (SizeType r = 0; r < operation.Responses.Count(); ++r)
                {
                    const OpenApiResponse& response = operation.Responses[r];
                    if (response.Status.IsEmpty())
                    {
                        return Fail(error, "response missing status");
                    }
                    if (response.Description.IsEmpty())
                    {
                        return Fail(error, "response missing description: ", response.Status);
                    }
                    for (SizeType q = 0; q < r; ++q)
                    {
                        if (operation.Responses[q].Status == response.Status)
                        {
                            return Fail(error, "duplicate response status: ", response.Status);
                        }
                    }
                }
            }

            String text("openapi: 3.0.3\ninfo:\n  title: ");
            text.Append(YamlScalar(document.Info.Title));
            text.Append(String("\n  version: "));
            text.Append(YamlScalar(document.Info.Version));
            text.PushBack('\n');
            if (!document.Info.Description.IsEmpty())
            {
                text.Append(String("  description: "));
                text.Append(YamlScalar(document.Info.Description));
                text.PushBack('\n');
            }
            if (document.Operations.IsEmpty())
            {
                text.Append(String("paths: {}\n"));
                output = std::move(text);
                return true;
            }
            text.Append(String("paths:\n"));
            // 收集唯一路径（保持首次出现顺序）。
            Collections::List<String> paths;
            for (SizeType i = 0; i < document.Operations.Count(); ++i)
            {
                bool seen = false;
                for (SizeType k = 0; k < paths.Count(); ++k)
                {
                    if (paths[k] == document.Operations[i].Path) { seen = true; break; }
                }
                if (!seen) { paths.PushBack(document.Operations[i].Path); }
            }
            for (SizeType p = 0; p < paths.Count(); ++p)
            {
                text.Append(String("  "));
                text.Append(YamlScalar(paths[p]));
                text.Append(String(":\n"));
                for (SizeType i = 0; i < document.Operations.Count(); ++i)
                {
                    const OpenApiOperation& operation = document.Operations[i];
                    if (operation.Path != paths[p]) { continue; }
                    text.Append(String("    "));
                    text.Append(Lower(operation.Method));
                    text.Append(String(":\n"));
                    if (!operation.OperationId.IsEmpty())
                    {
                        text.Append(String("      operationId: "));
                        text.Append(YamlScalar(operation.OperationId));
                        text.PushBack('\n');
                    }
                    if (!operation.Summary.IsEmpty())
                    {
                        text.Append(String("      summary: "));
                        text.Append(YamlScalar(operation.Summary));
                        text.PushBack('\n');
                    }
                    if (!operation.Parameters.IsEmpty())
                    {
                        text.Append(String("      parameters:\n"));
                        for (SizeType k = 0; k < operation.Parameters.Count(); ++k)
                        {
                            const OpenApiParameter& parameter = operation.Parameters[k];
                            text.Append(String("        - name: "));
                            text.Append(YamlScalar(parameter.Name));
                            text.PushBack('\n');
                            text.Append(String("          in: "));
                            text.Append(Lower(parameter.In));
                            text.PushBack('\n');
                            if (parameter.Required)
                            {
                                text.Append(String("          required: true\n"));
                            }
                            if (!parameter.Description.IsEmpty())
                            {
                                text.Append(String("          description: "));
                                text.Append(YamlScalar(parameter.Description));
                                text.PushBack('\n');
                            }
                            text.Append(String("          schema:\n            type: "));
                            text.Append(MapType(StringView(parameter.Type)));
                            text.PushBack('\n');
                        }
                    }
                    text.Append(String("      responses:\n"));
                    for (SizeType k = 0; k < operation.Responses.Count(); ++k)
                    {
                        const OpenApiResponse& response = operation.Responses[k];
                        text.Append(String("        '"));
                        text.Append(QuoteSingle(response.Status));
                        text.Append(String("':\n          description: "));
                        text.Append(YamlScalar(response.Description));
                        text.PushBack('\n');
                        if (!response.SchemaType.IsEmpty())
                        {
                            text.Append(String("          content:\n            application/json:\n              schema:\n                type: "));
                            const StringView schemaType = StringView(response.SchemaType);
                            if (IsArrayType(schemaType))
                            {
                                text.Append(String("array\n                items:\n                  type: "));
                                text.Append(MapType(schemaType.SubView(0, schemaType.Length() - 2).Trim()));
                            }
                            else
                            {
                                text.Append(MapType(schemaType));
                            }
                            text.PushBack('\n');
                        }
                    }
                }
            }
            output = std::move(text);
            return true;
        }

        /// <summary>把常用类型名映射为 OpenAPI schema type。</summary>
        /// <param name="type">类型名（数组返回 array）。</param>
        /// <returns>Schema type 文本。</returns>
        [[nodiscard]] static String MapType(StringView type)
        {
            if (IsArrayType(type)) { return String("array"); }
            if (type == StringView("Int8") || type == StringView("Int16") ||
                type == StringView("Int32") || type == StringView("Int64") ||
                type == StringView("UInt8") || type == StringView("UInt16") ||
                type == StringView("UInt32") || type == StringView("UInt64") ||
                type == StringView("Byte"))
            {
                return String("integer");
            }
            if (type == StringView("Float32") || type == StringView("Float64"))
            {
                return String("number");
            }
            if (type == StringView("Boolean")) { return String("boolean"); }
            if (type == StringView("String") || type == StringView("DateTime") ||
                type == StringView("Bytes"))
            {
                return String("string");
            }
            return String("object");
        }

    private:
        /// <summary>判断是否为数组类型。</summary>
        /// <param name="type">类型名。</param>
        /// <returns>以 "[]" 结尾返回 true。</returns>
        [[nodiscard]] static bool IsArrayType(StringView type) noexcept
        {
            return type.Length() > 2 && type[type.Length() - 2] == '[' &&
                   type[type.Length() - 1] == ']';
        }

        /// <summary>判断是否为受支持 HTTP 方法（已小写）。</summary>
        /// <param name="method">小写方法名。</param>
        /// <returns>受支持返回 true。</returns>
        [[nodiscard]] static bool IsValidMethod(const String& method)
        {
            return method == String("get") || method == String("post") ||
                   method == String("put") || method == String("delete") ||
                   method == String("patch") || method == String("head") ||
                   method == String("options") || method == String("trace");
        }

        /// <summary>ASCII 转小写。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>小写文本。</returns>
        [[nodiscard]] static String Lower(const String& text)
        {
            String output(text);
            for (SizeType i = 0; i < output.Length(); ++i)
            {
                if (output[i] >= 'A' && output[i] <= 'Z')
                {
                    output[i] = static_cast<char>(output[i] - 'A' + 'a');
                }
            }
            return output;
        }

        /// <summary>输出 YAML 标量；含特殊字符时加双引号转义。</summary>
        /// <param name="value">原始文本。</param>
        /// <returns>YAML 标量文本。</returns>
        [[nodiscard]] static String YamlScalar(const String& value)
        {
            bool needsQuote = value.IsEmpty();
            for (SizeType i = 0; i < value.Length() && !needsQuote; ++i)
            {
                const char ch = value[i];
                if (ch == ':' || ch == '#' || ch == '\n' || ch == '\r' || ch == '\t' ||
                    ch == '"' || ch == '\\' || ch == '\'')
                {
                    needsQuote = true;
                }
            }
            if (!needsQuote) { return value; }
            String output("\"");
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i)
            {
                const char ch = value[i];
                if (ch == '\\' || ch == '"')
                {
                    output.PushBack('\\');
                    output.PushBack(ch);
                }
                else if (ch == '\n') { output.Append(String("\\n")); }
                else if (ch == '\r') { output.Append(String("\\r")); }
                else if (ch == '\t') { output.Append(String("\\t")); }
                else { output.PushBack(ch); }
            }
            output.PushBack('"');
            return output;
        }

        /// <summary>转义单引号字符串内容。</summary>
        /// <param name="value">原始文本。</param>
        /// <returns>转义后文本。</returns>
        [[nodiscard]] static String QuoteSingle(const String& value)
        {
            String output;
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i)
            {
                if (value[i] == '\'') { output.Append(String("''")); }
                else { output.PushBack(value[i]); }
            }
            return output;
        }

        /// <summary>写入错误消息并返回 false。</summary>
        /// <param name="error">可选错误输出。</param>
        /// <param name="message">固定消息。</param>
        /// <returns>恒为 false。</returns>
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        /// <summary>写入带细节的错误消息并返回 false。</summary>
        /// <param name="error">可选错误输出。</param>
        /// <param name="prefix">消息前缀。</param>
        /// <param name="detail">细节文本。</param>
        /// <returns>恒为 false。</returns>
        [[nodiscard]] static bool Fail(String* error, const char* prefix, const String& detail)
        {
            if (error != nullptr)
            {
                String message(prefix);
                message.Append(detail);
                *error = std::move(message);
            }
            return false;
        }
    };
}  // namespace ASL::CodeDom
