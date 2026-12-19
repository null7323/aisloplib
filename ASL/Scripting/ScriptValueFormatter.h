#pragma once

// ============================================================================
//  ASL/Scripting/ScriptValueFormatter.h
//  脚本值文本格式化 —— 带缩进/排序/深度上限/循环检测的结构化输出
//
//  与 JSON.stringify 的差异
//  --------------------------------------------------------------------------
//  * 支持对象键按字典序排序，便于快照对比；
//  * 对循环引用输出 <c>"[Circular]"</c> 而不是抛错；
//  * 超过 MaxDepth 的非空容器输出 <c>...</c>；
//  * undefined / 函数 / 原生函数分别输出 <c>undefined</c> / <c>[Function]</c> /
//    <c>[Native]</c>，字符串与键名按 JSON 规则转义。
// ============================================================================

#include "ScriptValue.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace ASL::Scripting
{
    /// <summary>脚本值结构化文本格式化器。</summary>
    class ScriptValueFormatter final
    {
    public:
        /// <summary>格式化选项。</summary>
        struct Options final
        {
            /// <summary>每级缩进空格数（仅 Pretty 为 true 时生效）。</summary>
            SizeType IndentWidth = 2;
            /// <summary>是否多行缩进输出。</summary>
            bool Pretty = true;
            /// <summary>是否按字典序排序对象键。</summary>
            bool SortKeys = false;
            /// <summary>容器最大展开深度；达到上限的非空容器输出 "..."。</summary>
            SizeType MaxDepth = 32;
        };

        /// <summary>按选项格式化脚本值。</summary>
        /// <param name="runtime">脚本运行时（读取数组/对象池）。</param>
        /// <param name="value">待格式化的脚本值。</param>
        /// <param name="options">格式化选项。</param>
        /// <returns>文本结果。</returns>
        [[nodiscard]] static String Format(ScriptRuntime& runtime, const ScriptValue& value,
                                           const Options& options)
        {
            String output;
            std::vector<UInt32> active;
            FormatValue(runtime, value, options, 0, 0, active, output);
            return output;
        }

        /// <summary>以默认选项（两级缩进、多行、不排序）格式化脚本值。</summary>
        /// <param name="runtime">脚本运行时。</param>
        /// <param name="value">待格式化的脚本值。</param>
        /// <returns>多行文本。</returns>
        [[nodiscard]] static String Format(ScriptRuntime& runtime, const ScriptValue& value)
        {
            return Format(runtime, value, Options());
        }

        /// <summary>紧凑单行格式化（无空格缩进）。</summary>
        /// <param name="runtime">脚本运行时。</param>
        /// <param name="value">待格式化的脚本值。</param>
        /// <returns>单行文本。</returns>
        [[nodiscard]] static String Compact(ScriptRuntime& runtime, const ScriptValue& value)
        {
            Options options;
            options.Pretty = false;
            return Format(runtime, value, options);
        }

    private:
        /// <summary>递归格式化单个值。</summary>
        /// <param name="runtime">脚本运行时。</param>
        /// <param name="value">当前值。</param>
        /// <param name="options">选项。</param>
        /// <param name="depth">当前容器深度。</param>
        /// <param name="indent">当前行缩进空格数。</param>
        /// <param name="active">递归路径上处于展开状态的容器句柄。</param>
        /// <param name="output">输出文本。</param>
        static void FormatValue(ScriptRuntime& runtime, const ScriptValue& value,
                                const Options& options, SizeType depth, SizeType indent,
                                std::vector<UInt32>& active, String& output)
        {
            switch (value.Type())
            {
            case ScriptType::Undefined:
                output.Append(String("undefined"));
                return;
            case ScriptType::Null:
                output.Append(String("null"));
                return;
            case ScriptType::Boolean:
                output.Append(value.AsBoolean() ? String("true") : String("false"));
                return;
            case ScriptType::Number:
                AppendNumber(output, value.AsNumber());
                return;
            case ScriptType::String:
                output.Append(Serialization::JsonValue(value.AsString()).ToText(false));
                return;
            case ScriptType::Function:
                output.Append(String("[Function]"));
                return;
            case ScriptType::Native:
                output.Append(String("[Native]"));
                return;
            case ScriptType::Array:
            case ScriptType::Object:
                break;
            default:
                output.Append(String("null"));
                return;
            }
            const bool isArray = value.Type() == ScriptType::Array;
            const UInt32 handle = value.HandleValue();
            for (UInt32 activeHandle : active)
            {
                if (activeHandle == handle)
                {
                    output.Append(String("\"[Circular]\""));
                    return;
                }
            }
            if (isArray)
            {
                if (handle >= runtime.Arrays().size())
                {
                    output.Append(String("[]"));
                    return;
                }
            }
            else if (handle >= runtime.Objects().size())
            {
                output.Append(String("{}"));
                return;
            }
            if (isArray ? runtime.Arrays()[handle].Items.empty()
                        : runtime.Objects()[handle].Fields.IsEmpty())
            {
                output.Append(isArray ? String("[]") : String("{}"));
                return;
            }
            if (depth >= options.MaxDepth)
            {
                output.Append(String("..."));
                return;
            }
            active.push_back(handle);
            const SizeType childIndent = indent + options.IndentWidth;
            if (isArray)
            {
                const std::vector<ScriptValue>& items = runtime.Arrays()[handle].Items;
                output.PushBack('[');
                for (SizeType i = 0; i < items.size(); ++i)
                {
                    if (i > 0)
                    {
                        output.PushBack(',');
                    }
                    if (options.Pretty)
                    {
                        output.PushBack('\n');
                        AppendSpaces(output, childIndent);
                    }
                    FormatValue(runtime, items[i], options, depth + 1, childIndent,
                                active, output);
                }
                if (options.Pretty)
                {
                    output.PushBack('\n');
                    AppendSpaces(output, indent);
                }
                output.PushBack(']');
            }
            else
            {
                const auto& fields = runtime.Objects()[handle].Fields;
                std::vector<SizeType> order;
                order.reserve(fields.Count());
                for (SizeType i = 0; i < fields.Count(); ++i) { order.push_back(i); }
                if (options.SortKeys)
                {
                    std::sort(order.begin(), order.end(),
                              [&fields](SizeType a, SizeType b)
                              {
                                  return fields[a].Key < fields[b].Key;
                              });
                }
                output.PushBack('{');
                for (SizeType position = 0; position < order.size(); ++position)
                {
                    if (position > 0)
                    {
                        output.PushBack(',');
                    }
                    if (options.Pretty)
                    {
                        output.PushBack('\n');
                        AppendSpaces(output, childIndent);
                    }
                    const ScriptRuntime::ScriptField& field = fields[order[position]];
                    output.Append(Serialization::JsonValue(
                        String(field.Key.data(), field.Key.size())).ToText(false));
                    output.Append(options.Pretty ? String(": ") : String(":"));
                    FormatValue(runtime, field.Value, options, depth + 1, childIndent,
                                active, output);
                }
                if (options.Pretty)
                {
                    output.PushBack('\n');
                    AppendSpaces(output, indent);
                }
                output.PushBack('}');
            }
            active.pop_back();
        }

        /// <summary>按 JSON 规则格式化实数。</summary>
        /// <param name="output">目标文本。</param>
        /// <param name="number">数值。</param>
        static void AppendNumber(String& output, Float64 number)
        {
            if (number != number)
            {
                output.Append(String("NaN"));
                return;
            }
            if (std::isinf(number))
            {
                output.Append(number > 0 ? String("Infinity") : String("-Infinity"));
                return;
            }
            output.Append(Serialization::JsonValue(static_cast<double>(number)).ToText(false));
        }

        /// <summary>追加指定数量的空格。</summary>
        /// <param name="output">目标文本。</param>
        /// <param name="count">空格数。</param>
        static void AppendSpaces(String& output, SizeType count)
        {
            for (SizeType i = 0; i < count; ++i) { output.PushBack(' '); }
        }
    };
}  // namespace ASL::Scripting
