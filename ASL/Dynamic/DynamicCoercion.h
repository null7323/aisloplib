#pragma once

// ============================================================================
//  ASL/Dynamic/DynamicCoercion.h
//  动态值路径读取与标量强制转换
//
//  路径语法
//  --------------------------------------------------------------------------
//  支持对象键与数组下标：<c>user.roles[0].name</c>；空路径表示根值。
//
//  转换规则
//  --------------------------------------------------------------------------
//  * 整数：Integer 原值；Real 向零截断；Boolean 为 0/1；String 严格十进制整数；
//    其余失败；
//  * 浮点：Integer/Real 数值；Boolean 0/1；String 为整数或实数文本；其余失败；
//  * 布尔：Boolean 原值；Number 非零且非 NaN；String 去除空白后非空且不等于
//    "false"/"0"；Null 为 false；数组/对象为 true；
//  * 文本：String 原样；Null → "null"；Boolean → "true"/"false"；数字与容器
//    使用紧凑 JSON 文本。
//  所有带默认值/回退值的接口在值缺失或无法转换时返回回退值，不抛出异常。
// ============================================================================

#include "DynamicDispatch.h"
#include "VariantFormat.h"

namespace ASL::Dynamic
{
    /// <summary>动态值路径访问与标量强转工具。</summary>
    class DynamicCoercion final
    {
    public:
        /// <summary>按键/下标路径查找值指针。</summary>
        /// <param name="root">根值。</param>
        /// <param name="path">路径（点分隔键与 [下标]）；空路径返回根。</param>
        /// <param name="output">输出：命中值指针；失败时不变。</param>
        /// <returns>路径存在返回 true。</returns>
        [[nodiscard]] static bool FindPath(const DynamicValue& root, StringView path,
                                           const DynamicValue*& output)
        {
            if (path.IsEmpty())
            {
                output = &root;
                return true;
            }
            const DynamicValue* current = &root;
            SizeType position = 0;
            bool expectKey = true;
            const SizeType pathLength = path.Length();
            while (position < pathLength)
            {
                const char ch = path[position];
                if (ch == '.')
                {
                    if (expectKey) { return false; }
                    expectKey = true;
                    ++position;
                    continue;
                }
                if (ch == '[')
                {
                    if (!current->IsArray()) { return false; }
                    ++position;
                    const SizeType start = position;
                    SizeType index = 0;
                    while (position < path.Length() && path[position] >= '0' &&
                           path[position] <= '9')
                    {
                        index = index * 10 + static_cast<SizeType>(path[position] - '0');
                        ++position;
                    }
                    if (position == start || position >= path.Length() || path[position] != ']')
                    {
                        return false;
                    }
                    ++position;
                    if (index >= current->Count()) { return false; }
                    current = &(*current)[index];
                    expectKey = false;
                    continue;
                }
                if (!expectKey) { return false; }
                if (!current->IsObject()) { return false; }
                SizeType end = position;
                while (end < path.Length() && path[end] != '.' && path[end] != '[') { ++end; }
                if (end == position) { return false; }
                const StringView key = path.SubView(position, end - position);
                const auto& members = current->Members();
                const DynamicValue* next = nullptr;
                for (SizeType i = 0; i < members.Count(); ++i)
                {
                    if (StringView(members[i].First) == key)
                    {
                        next = &members[i].Second;
                        break;
                    }
                }
                if (next == nullptr) { return false; }
                current = next;
                position = end;
                expectKey = false;
            }
            output = current;
            return true;
        }

        /// <summary>按路径读取值，缺失时返回回退值副本。</summary>
        /// <param name="root">根值。</param>
        /// <param name="path">路径。</param>
        /// <param name="fallback">缺失回退值。</param>
        /// <returns>命中的值副本或 fallback。</returns>
        [[nodiscard]] static DynamicValue GetPathOr(const DynamicValue& root, StringView path,
                                                    const DynamicValue& fallback)
        {
            const DynamicValue* value = nullptr;
            return FindPath(root, path, value) ? *value : fallback;
        }

        /// <summary>尝试把动态值转换为整数。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="output">输出：整数；失败时不变。</param>
        /// <returns>转换成功返回 true。</returns>
        [[nodiscard]] static bool TryGetInt64(const DynamicValue& value, Int64& output) noexcept
        {
            if (value.IsNumber())
            {
                if (value.IsIntegerValue())
                {
                    output = value.AsInteger();
                    return true;
                }
                const double number = value.AsNumber();
                if (number != number || number < -9.2233720368547758e18 ||
                    number > 9.2233720368547758e18)
                {
                    return false;
                }
                output = static_cast<Int64>(number);
                return true;
            }
            if (value.IsBoolean())
            {
                output = value.AsBoolean() ? 1 : 0;
                return true;
            }
            if (value.IsString())
            {
                const String text = value.AsString();
                return VariantFormat::TryParseInt(StringView(text).Trim(), output);
            }
            return false;
        }

        /// <summary>把动态值转换为整数，失败返回回退值。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="fallback">回退值。</param>
        /// <returns>整数值或回退值。</returns>
        [[nodiscard]] static Int64 ToInt64(const DynamicValue& value, Int64 fallback = 0) noexcept
        {
            Int64 result = fallback;
            (void)TryGetInt64(value, result);
            return result;
        }

        /// <summary>尝试把动态值转换为浮点数。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="output">输出：浮点值；失败时不变。</param>
        /// <returns>转换成功返回 true。</returns>
        [[nodiscard]] static bool TryGetDouble(const DynamicValue& value,
                                               Float64& output) noexcept
        {
            if (value.IsNumber())
            {
                output = value.AsNumber();
                return true;
            }
            if (value.IsBoolean())
            {
                output = value.AsBoolean() ? 1.0 : 0.0;
                return true;
            }
            if (value.IsString())
            {
                const String text = value.AsString();
                const StringView trimmed = StringView(text).Trim();
                Int64 integer = 0;
                if (VariantFormat::TryParseInt(trimmed, integer))
                {
                    output = static_cast<Float64>(integer);
                    return true;
                }
                return VariantFormat::TryParseReal(trimmed, output);
            }
            return false;
        }

        /// <summary>把动态值转换为浮点数，失败返回回退值。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="fallback">回退值。</param>
        /// <returns>浮点值或回退值。</returns>
        [[nodiscard]] static Float64 ToDouble(const DynamicValue& value,
                                              Float64 fallback = 0.0) noexcept
        {
            Float64 result = fallback;
            (void)TryGetDouble(value, result);
            return result;
        }

        /// <summary>按文档化真值规则把动态值转换为布尔。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="output">输出：布尔值。</param>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] static bool ToBoolean(const DynamicValue& value, bool& output) noexcept
        {
            if (value.IsNull()) { output = false; return true; }
            if (value.IsBoolean()) { output = value.AsBoolean(); return true; }
            if (value.IsNumber())
            {
                if (value.IsIntegerValue())
                {
                    output = value.AsUnsignedInteger() != 0 || value.AsInteger() != 0;
                }
                else
                {
                    const double number = value.AsNumber();
                    output = number != 0.0 && number == number;
                }
                return true;
            }
            if (value.IsString())
            {
                const String text = value.AsString();
                const StringView trimmed = StringView(text).Trim();
                if (trimmed.IsEmpty() || trimmed == StringView("false") ||
                    trimmed == StringView("0"))
                {
                    output = false;
                }
                else
                {
                    output = true;
                }
                return true;
            }
            output = true;   // 数组 / 对象
            return true;
        }

        /// <summary>把动态值转换为文本。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>文本表示。</returns>
        [[nodiscard]] static String ToString(const DynamicValue& value)
        {
            if (value.IsString()) { return value.AsString(); }
            if (value.IsNull()) { return String("null"); }
            return value.ToText(false);
        }

        /// <summary>把数组逐元素转为文本列表；非数组返回空列表。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>文本列表。</returns>
        [[nodiscard]] static Collections::List<String> ToStringList(const DynamicValue& value)
        {
            Collections::List<String> list;
            if (!value.IsArray()) { return list; }
            const auto& items = value.Items();
            for (SizeType i = 0; i < items.Count(); ++i)
            {
                list.PushBack(ToString(items[i]));
            }
            return list;
        }

        /// <summary>按路径读取整数值（借助默认值回退）。</summary>
        /// <param name="root">根值。</param>
        /// <param name="path">路径。</param>
        /// <param name="fallback">缺失或无法转换时的回退值。</param>
        /// <returns>整数值或回退值。</returns>
        [[nodiscard]] static Int64 GetInt64(const DynamicValue& root, StringView path,
                                            Int64 fallback = 0) noexcept
        {
            const DynamicValue* value = nullptr;
            if (!FindPath(root, path, value)) { return fallback; }
            return ToInt64(*value, fallback);
        }

        /// <summary>按路径读取文本值（缺失或非标量返回回退值）。</summary>
        /// <param name="root">根值。</param>
        /// <param name="path">路径。</param>
        /// <param name="fallback">缺失时的回退值。</param>
        /// <returns>文本值或回退值。</returns>
        [[nodiscard]] static String GetString(const DynamicValue& root, StringView path,
                                              const String& fallback = String())
        {
            const DynamicValue* value = nullptr;
            if (!FindPath(root, path, value)) { return fallback; }
            return ToString(*value);
        }

        /// <summary>按路径读取布尔值。</summary>
        /// <param name="root">根值。</param>
        /// <param name="path">路径。</param>
        /// <param name="fallback">缺失时的回退值。</param>
        /// <returns>布尔值或回退值。</returns>
        [[nodiscard]] static bool GetBool(const DynamicValue& root, StringView path,
                                          bool fallback = false) noexcept
        {
            const DynamicValue* value = nullptr;
            if (!FindPath(root, path, value)) { return fallback; }
            bool result = fallback;
            (void)ToBoolean(*value, result);
            return result;
        }

    private:
        /// <summary>禁用实例化。</summary>
        DynamicCoercion() = delete;
    };
}  // namespace ASL::Dynamic
