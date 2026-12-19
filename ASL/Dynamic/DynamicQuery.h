#pragma once

// ============================================================================
//  ASL/Dynamic/DynamicQuery.h
//  动态值查询管道 —— 在 DynamicValue(=JsonValue) 数组上做过滤/投影/分组/排序
//
//  路径语法
//  --------------------------------------------------------------------------
//  * 路径为点分隔的对象键序列，例如 <c>user.profile.age</c>；
//  * 空路径表示元素本身；
//  * 任一段缺失时视为“未解析到值”，不同操作按各自规则处理（见各函数说明）。
//
//  失败语义
//  --------------------------------------------------------------------------
//  * 输入不是数组、路径段非法或数值统计遇到非数字值时返回 false 并写入 error；
//  * 失败时不修改输出参数（原子写出）。
// ============================================================================

#include "DynamicDispatch.h"

#include <algorithm>
#include <vector>

namespace ASL::Dynamic
{
    /// <summary>DynamicValue 数组的查询与聚合工具。</summary>
    class DynamicQuery final
    {
    public:
        /// <summary>按路径解析结果与期望值判等来过滤数组元素。</summary>
        /// <param name="array">输入数组。</param>
        /// <param name="path">元素内的取值路径；空路径表示元素本身。</param>
        /// <param name="expected">期望值（JSON 等值比较）。</param>
        /// <param name="output">输出：匹配元素组成的新数组；失败时不变。</param>
        /// <param name="error">可选错误消息输出。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Filter(const DynamicValue& array, StringView path,
                                         const DynamicValue& expected, DynamicValue& output,
                                         String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (!array.IsArray())
            {
                return Fail(error, "input must be array");
            }
            DynamicValue result = DynamicValue::MakeArray();
            const auto& items = array.Items();
            for (SizeType i = 0; i < items.Count(); ++i)
            {
                const DynamicValue* value = nullptr;
                if (Resolve(items[i], path, value) && DynamicValueOps::Equals(*value, expected))
                {
                    result.Add(items[i]);
                }
            }
            output = std::move(result);
            return true;
        }

        /// <summary>统计满足条件的数组元素数量。</summary>
        /// <param name="array">输入数组。</param>
        /// <param name="path">元素内的取值路径；空路径表示元素本身。</param>
        /// <param name="expected">期望值。</param>
        /// <param name="count">输出：匹配数量；失败时不变。</param>
        /// <param name="error">可选错误消息输出。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Count(const DynamicValue& array, StringView path,
                                        const DynamicValue& expected, SizeType& count,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (!array.IsArray())
            {
                return Fail(error, "input must be array");
            }
            SizeType matched = 0;
            const auto& items = array.Items();
            for (SizeType i = 0; i < items.Count(); ++i)
            {
                const DynamicValue* value = nullptr;
                if (Resolve(items[i], path, value) && DynamicValueOps::Equals(*value, expected))
                {
                    ++matched;
                }
            }
            count = matched;
            return true;
        }

        /// <summary>投影数组：取每个元素指定路径的值组成新数组（缺失写 null）。</summary>
        /// <param name="array">输入数组。</param>
        /// <param name="path">取值路径；空路径表示元素本身。</param>
        /// <param name="output">输出：投影数组；失败时不变。</param>
        /// <param name="error">可选错误消息输出。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Select(const DynamicValue& array, StringView path,
                                         DynamicValue& output, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (!array.IsArray())
            {
                return Fail(error, "input must be array");
            }
            DynamicValue result = DynamicValue::MakeArray();
            const auto& items = array.Items();
            for (SizeType i = 0; i < items.Count(); ++i)
            {
                const DynamicValue* value = nullptr;
                if (Resolve(items[i], path, value))
                {
                    result.Add(*value);
                }
                else
                {
                    result.Add(DynamicValue());
                }
            }
            output = std::move(result);
            return true;
        }

        /// <summary>对指定路径的数值字段求和。</summary>
        /// <param name="array">输入数组。</param>
        /// <param name="path">数值字段路径。</param>
        /// <param name="sum">输出：总和；失败时不变。</param>
        /// <param name="error">可选错误消息输出。</param>
        /// <returns>所有元素均解析到数字时返回 true。</returns>
        [[nodiscard]] static bool Sum(const DynamicValue& array, StringView path,
                                      Float64& sum, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (!array.IsArray())
            {
                return Fail(error, "input must be array");
            }
            Float64 total = 0.0;
            const auto& items = array.Items();
            for (SizeType i = 0; i < items.Count(); ++i)
            {
                const DynamicValue* value = nullptr;
                if (!Resolve(items[i], path, value) || !value->IsNumber())
                {
                    String message("non-numeric value at index ");
                    AppendSize(message, i);
                    return Fail(error, message);
                }
                total += value->AsNumber();
            }
            sum = total;
            return true;
        }

        /// <summary>按路径值排序（稳定排序，缺失值按 null 排在最前）。</summary>
        /// <param name="array">输入数组。</param>
        /// <param name="path">排序键路径。</param>
        /// <param name="descending">true 为降序，false 为升序。</param>
        /// <param name="output">输出：排序后的新数组；失败时不变。</param>
        /// <param name="error">可选错误消息输出。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool OrderBy(const DynamicValue& array, StringView path,
                                          bool descending, DynamicValue& output,
                                          String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (!array.IsArray())
            {
                return Fail(error, "input must be array");
            }
            const auto& items = array.Items();
            struct Keyed
            {
                SizeType Index = 0;
                const DynamicValue* Key = nullptr;
            };
            std::vector<Keyed> order;
            order.reserve(items.Count());
            for (SizeType i = 0; i < items.Count(); ++i)
            {
                const DynamicValue* value = nullptr;
                if (!Resolve(items[i], path, value)) { value = nullptr; }
                order.push_back(Keyed{i, value});
            }
            std::stable_sort(order.begin(), order.end(),
                             [descending](const Keyed& left, const Keyed& right)
                             {
                                 const int compared = CompareKeys(left.Key, right.Key);
                                 return descending ? compared > 0 : compared < 0;
                             });
            DynamicValue result = DynamicValue::MakeArray();
            for (const Keyed& entry : order) { result.Add(items[entry.Index]); }
            output = std::move(result);
            return true;
        }

        /// <summary>按路径值去重，保留首次出现的元素。</summary>
        /// <param name="array">输入数组。</param>
        /// <param name="path">去重键路径。</param>
        /// <param name="output">输出：去重后的新数组；失败时不变。</param>
        /// <param name="error">可选错误消息输出。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Distinct(const DynamicValue& array, StringView path,
                                           DynamicValue& output, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (!array.IsArray())
            {
                return Fail(error, "input must be array");
            }
            const auto& items = array.Items();
            std::vector<DynamicValue> seen;
            DynamicValue result = DynamicValue::MakeArray();
            for (SizeType i = 0; i < items.Count(); ++i)
            {
                const DynamicValue* value = nullptr;
                DynamicValue fallback;
                if (!Resolve(items[i], path, value))
                {
                    fallback = DynamicValue();
                    value = &fallback;
                }
                bool duplicate = false;
                for (const DynamicValue& previous : seen)
                {
                    if (DynamicValueOps::Equals(previous, *value))
                    {
                        duplicate = true;
                        break;
                    }
                }
                if (!duplicate)
                {
                    seen.push_back(*value);
                    result.Add(items[i]);
                }
            }
            output = std::move(result);
            return true;
        }

        /// <summary>按键路径分组：输出对象，键为分组值的文本表示，值为元素数组。</summary>
        /// <param name="array">输入数组。</param>
        /// <param name="path">分组键路径。</param>
        /// <param name="output">输出：分组对象；失败时不变。</param>
        /// <param name="error">可选错误消息输出。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>字符串键取原文本，数字/布尔取紧凑 JSON 文本，null 取 "null"，
        /// 路径缺失取空串键。</remarks>
        [[nodiscard]] static bool GroupBy(const DynamicValue& array, StringView path,
                                          DynamicValue& output, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (!array.IsArray())
            {
                return Fail(error, "input must be array");
            }
            DynamicValue result = DynamicValue::MakeObject();
            const auto& items = array.Items();
            for (SizeType i = 0; i < items.Count(); ++i)
            {
                const DynamicValue* value = nullptr;
                const String key = Resolve(items[i], path, value)
                    ? KeyText(*value)
                    : String();
                const DynamicValue* existing = FindMember(result, key);
                if (existing == nullptr)
                {
                    DynamicValue bucket = DynamicValue::MakeArray();
                    bucket.Add(items[i]);
                    result.Set(key, std::move(bucket));
                }
                else
                {
                    DynamicValue updated = *existing;
                    updated.Add(items[i]);
                    result.Set(key, std::move(updated));
                }
            }
            output = std::move(result);
            return true;
        }

    private:
        /// <summary>写入错误消息并返回 false。</summary>
        /// <param name="error">可选错误输出。</param>
        /// <param name="message">错误文本。</param>
        /// <returns>恒为 false。</returns>
        [[nodiscard]] static bool Fail(String* error, StringView message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        /// <summary>在对象中按键查找成员值（空对象或无键时返回 nullptr）。</summary>
        /// <param name="object">待查找对象。</param>
        /// <param name="key">成员键。</param>
        /// <returns>命中值指针，否则 nullptr。</returns>
        [[nodiscard]] static const DynamicValue* FindMember(const DynamicValue& object,
                                                            StringView key)
        {
            if (!object.IsObject()) { return nullptr; }
            const auto& members = object.Members();
            for (SizeType i = 0; i < members.Count(); ++i)
            {
                if (StringView(members[i].First) == key) { return &members[i].Second; }
            }
            return nullptr;
        }

        /// <summary>解析点路径并返回命中的值指针。</summary>
        /// <param name="value">起点值。</param>
        /// <param name="path">点分隔路径；为空时返回起点。</param>
        /// <param name="output">输出：命中值指针；失败不修改。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Resolve(const DynamicValue& value, StringView path,
                                          const DynamicValue*& output)
        {
            if (path.IsEmpty())
            {
                output = &value;
                return true;
            }
            const DynamicValue* current = &value;
            SizeType position = 0;
            while (position <= path.Length())
            {
                SizeType dot = position;
                while (dot < path.Length() && path[dot] != '.') { ++dot; }
                const StringView segment = path.SubView(position, dot - position);
                if (segment.IsEmpty() || !current->IsObject())
                {
                    return false;
                }
                const DynamicValue* next = nullptr;
                const auto& members = current->Members();
                for (SizeType i = 0; i < members.Count(); ++i)
                {
                    if (StringView(members[i].First) == segment)
                    {
                        next = &members[i].Second;
                        break;
                    }
                }
                if (next == nullptr) { return false; }
                current = next;
                if (dot >= path.Length()) { break; }
                position = dot + 1;
            }
            output = current;
            return true;
        }

        /// <summary>把分组键值转为文本。</summary>
        /// <param name="value">键值。</param>
        /// <returns>键文本。</returns>
        [[nodiscard]] static String KeyText(const DynamicValue& value)
        {
            if (value.IsString()) { return value.AsString(); }
            if (value.IsNull()) { return String("null"); }
            return value.ToText(false);
        }

        /// <summary>比较两个排序键（缺失视为 null 最小）。</summary>
        /// <param name="left">左侧键，可为 nullptr。</param>
        /// <param name="right">右侧键，可为 nullptr。</param>
        /// <returns>负数表示 left 在前，正数表示 right 在前，0 表示相等。</returns>
        [[nodiscard]] static int CompareKeys(const DynamicValue* left,
                                             const DynamicValue* right)
        {
            const int leftRank = left == nullptr ? -1 : static_cast<int>(left->Type());
            const int rightRank = right == nullptr ? -1 : static_cast<int>(right->Type());
            if (left != nullptr && right != nullptr && left->IsNumber() && right->IsNumber())
            {
                const double a = left->AsNumber();
                const double b = right->AsNumber();
                return a < b ? -1 : (a > b ? 1 : 0);
            }
            if (leftRank != rightRank) { return leftRank < rightRank ? -1 : 1; }
            if (left == nullptr || right == nullptr) { return 0; }
            switch (left->Type())
            {
            case Serialization::JsonType::String:
            {
                const String a = left->AsString();
                const String b = right->AsString();
                const SizeType common = a.Length() < b.Length() ? a.Length() : b.Length();
                for (SizeType i = 0; i < common; ++i)
                {
                    if (a[i] != b[i]) { return a[i] < b[i] ? -1 : 1; }
                }
                return a.Length() < b.Length() ? -1 : (a.Length() > b.Length() ? 1 : 0);
            }
            case Serialization::JsonType::Boolean:
                return left->AsBoolean() == right->AsBoolean()
                    ? 0 : (left->AsBoolean() ? 1 : -1);
            default:
                return 0;
            }
        }

        /// <summary>追加无符号十进制整数。</summary>
        /// <param name="output">目标文本。</param>
        /// <param name="value">数值。</param>
        static void AppendSize(String& output, SizeType value)
        {
            char buffer[24];
            int count = 0;
            SizeType current = value;
            do
            {
                buffer[count++] = static_cast<char>('0' + current % 10);
                current /= 10;
            } while (current > 0);
            while (count > 0) { output.PushBack(buffer[--count]); }
        }
    };
}  // namespace ASL::Dynamic
