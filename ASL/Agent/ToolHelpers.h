#pragma once

/// <summary>
/// ASL/Agent/ToolHelpers.h —— ToolSchema::Parameter 的一行式工厂集合。
/// 仅构造参数声明，不发起网络请求，不依赖 AI 客户端；纯 header-only 工具类。
/// </summary>

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "ToolSchema.h"

namespace ASL::Agent
{
    /// <summary>
    /// 为 ToolSchema::Parameter 提供按常见 JSON Schema 形态分类的静态工厂，
    /// 让工具注册处可以用一行代码完成参数的名称、类型、描述与必填性设置。
    /// </summary>
    /// <remarks>
    /// 所有工厂均返回按值构造的 Parameter；枚举取值与数组元素 schema 由对应
    /// 工厂填充，其余字段保持 ToolSchema::Parameter 的默认值。
    /// </remarks>
    class ToolHelpers final
    {
    public:
        /// <summary>创建字符串（JSON string）参数。</summary>
        /// <param name="name">参数名。</param>
        /// <param name="description">参数描述。</param>
        /// <param name="required">是否必填，默认必填。</param>
        /// <returns>类型为 String 的参数声明。</returns>
        [[nodiscard]] static ToolSchema::Parameter Text(const String& name, const String& description,
                                                        bool required = true) noexcept
        {
            ToolSchema::Parameter parameter;
            parameter.Name = name;
            parameter.Type = ToolSchema::ValueType::String;
            parameter.Description = description;
            parameter.Required = required;
            return parameter;
        }

        /// <summary>创建整数（JSON integer）参数。</summary>
        /// <param name="name">参数名。</param>
        /// <param name="description">参数描述。</param>
        /// <param name="required">是否必填，默认必填。</param>
        /// <returns>类型为 Integer 的参数声明。</returns>
        [[nodiscard]] static ToolSchema::Parameter WholeNumber(const String& name, const String& description,
                                                               bool required = true) noexcept
        {
            ToolSchema::Parameter parameter;
            parameter.Name = name;
            parameter.Type = ToolSchema::ValueType::Integer;
            parameter.Description = description;
            parameter.Required = required;
            return parameter;
        }

        /// <summary>创建浮点数（JSON number）参数。</summary>
        /// <param name="name">参数名。</param>
        /// <param name="description">参数描述。</param>
        /// <param name="required">是否必填，默认必填。</param>
        /// <returns>类型为 Number 的参数声明。</returns>
        [[nodiscard]] static ToolSchema::Parameter Decimal(const String& name, const String& description,
                                                           bool required = true) noexcept
        {
            ToolSchema::Parameter parameter;
            parameter.Name = name;
            parameter.Type = ToolSchema::ValueType::Number;
            parameter.Description = description;
            parameter.Required = required;
            return parameter;
        }

        /// <summary>创建布尔（JSON boolean）参数。</summary>
        /// <param name="name">参数名。</param>
        /// <param name="description">参数描述。</param>
        /// <param name="required">是否必填，默认必填。</param>
        /// <returns>类型为 Boolean 的参数声明。</returns>
        [[nodiscard]] static ToolSchema::Parameter Flag(const String& name, const String& description,
                                                        bool required = true) noexcept
        {
            ToolSchema::Parameter parameter;
            parameter.Name = name;
            parameter.Type = ToolSchema::ValueType::Boolean;
            parameter.Description = description;
            parameter.Required = required;
            return parameter;
        }

        /// <summary>创建字符串枚举参数，枚举取值按输入顺序写入 EnumValues。</summary>
        /// <param name="name">参数名。</param>
        /// <param name="description">参数描述。</param>
        /// <param name="choices">允许的枚举取值列表。</param>
        /// <param name="required">是否必填，默认必填。</param>
        /// <returns>类型为 String 且带 EnumValues 的参数声明。</returns>
        [[nodiscard]] static ToolSchema::Parameter Choice(const String& name, const String& description,
                                                          const Collections::List<String>& choices,
                                                          bool required = true)
        {
            ToolSchema::Parameter parameter;
            parameter.Name = name;
            parameter.Type = ToolSchema::ValueType::String;
            parameter.Description = description;
            parameter.EnumValues = choices;
            parameter.Required = required;
            return parameter;
        }

        /// <summary>创建字符串数组参数，元素 schema 固定为 {"type":"string"}。</summary>
        /// <param name="name">参数名。</param>
        /// <param name="description">参数描述。</param>
        /// <param name="required">是否必填，默认必填。</param>
        /// <returns>类型为 Array 且 Items 为字符串元素 schema 的参数声明。</returns>
        [[nodiscard]] static ToolSchema::Parameter TextList(const String& name, const String& description,
                                                            bool required = true)
        {
            ToolSchema::Parameter parameter;
            parameter.Name = name;
            parameter.Type = ToolSchema::ValueType::Array;
            parameter.Description = description;
            parameter.Required = required;

            JsonValue items = JsonValue::MakeObject();
            items.Set("type", JsonValue("string"));
            parameter.Items = items;
            return parameter;
        }

        /// <summary>把若干参数声明打包成 List，元素顺序与输入一致。</summary>
        /// <param name="values">参数声明的初始化列表。</param>
        /// <returns>按输入顺序排列的参数列表。</returns>
        [[nodiscard]] static Collections::List<ToolSchema::Parameter> Params(
            std::initializer_list<ToolSchema::Parameter> values)
        {
            return Collections::List<ToolSchema::Parameter>(values);
        }
    };
}
