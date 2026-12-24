#pragma once

// ============================================================================
//  ASL/Serialization/JsonPatchApplier.h
//  JSON Patch（RFC 6902）+ JSON Pointer（RFC 6901）——基于 JsonValue 的值语义实现
//
//  内容
//  --------------------------------------------------------------------------
//    JsonPatchOperation  —— 一条已解析的操作
//    JsonPatchApplier           —— TryParse / Apply / Apply（便捷入口）
//
//  语义要点（严格按 RFC 6902 / RFC 6901）
//  --------------------------------------------------------------------------
//  1. 指针："": 根；"/" 分段；"~1" 解码成 '/'、"~0" 解码成 '~'。
//     单趟解码保证每个转义对只解一次（"~01" → "~1"），等价于
//     "先 ~1 后 ~0" 且不会把解出来的 '~' 再当转义前缀吃掉。
//     非法转义、数组下标非数字 / 有前导零 / 越界、指针不以 '/' 开头
//     都返回 false 并写 error。
//  2. add：对象成员存在则覆盖（保留键序）、不存在则追加；数组下标等于长度
//     表示追加，大于长度失败；"-" 表示追加。根路径 add 替换整个文档。
//  3. remove / replace：目标必须存在。
//  4. move：from 必须存在；path 是 from 的**真子路径**时失败（不能移进自己）；
//     from 等于 path 时是空操作。
//  5. copy：深拷贝。
//  6. test：语义深比较——对象键序无关、数组有序、数字按数值比较
//     （两个整数走 64 位精确比较，整数与浮点混比也不会因 double 精度误判）。
//  7. 原子性：Apply 在文档的深拷贝上逐条执行，全部成功后才提交；任一操作
//     失败时 document 保持调用前状态。代价是整篇文档一次深拷贝（O(document)），
//     比"边改边记 undo 日志"简单得多，也不依赖 JsonValue 的内部可变接口。
//  8. 全程不抛异常；错误信息带失败下标，例如
//     "op 2 (remove /a/0): path not found"。
//
//  依赖
//  --------------------------------------------------------------------------
//    仅 ../Core/Types.h、../String.h、../Collections/List.h、Json.h 与标准库；
//    有意**不** include Extension/Formats/JsonPointer.h（那是另一套 JsonNode
//    类型，且 Formats 不应反过来依赖 Serialization）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"
#include "Json.h"

#include <cmath>
#include <utility>

namespace ASL::Serialization
{
    /// <summary>一条 JSON Patch 操作（RFC 6902 的 operation object）。</summary>
    struct JsonPatchOperation final
    {
        /// <summary>操作名：add / remove / replace / move / copy / test。</summary>
        String Op;
        /// <summary>目标位置（JSON Pointer），如 "/a/0/b"；空串表示整个文档。</summary>
        String Path;
        /// <summary>来源位置，仅 move / copy 使用（空串表示整个文档）。</summary>
        String From;
        /// <summary>操作值，add / replace / test 使用；JSON null 也是合法值。</summary>
        JsonValue Value;
    };

    /// <summary>JSON Patch 的实现细节（不属于公开 API）。</summary>
    namespace JsonPatchApplierDetail
    {
        /// <summary>指针分词结果，每段已做 ~0 / ~1 反转义。</summary>
        using PointerTokens = Collections::List<String>;

        /// <summary>数组下标上限（用于溢出检查）。</summary>
        inline constexpr SizeType MaxIndexValue = ~static_cast<SizeType>(0);

        /// <summary>64 位有符号整数上限，用于无符号 / 有符号混比。</summary>
        inline constexpr UInt64 MaxSignedValue = 0x7FFFFFFFFFFFFFFFULL;

        /// <summary>把 RFC 6901 指针切分成已反转义的段。</summary>
        /// <param name="pointer">指针文本（"" 表示根）。</param>
        /// <param name="tokens">分词输出，函数开头清空。</param>
        /// <param name="error">失败原因输出。</param>
        /// <returns>格式合法时 true。</returns>
        [[nodiscard]] inline bool Tokenize(const String& pointer, PointerTokens& tokens,
                                           String& error)
        {
            tokens.Clear();
            if (pointer.IsEmpty())
            {
                return true;   // "" 指向整个文档
            }
            if (pointer[0] != '/')
            {
                error = String("JSON pointer must start with '/'");
                return false;
            }

            String current;
            for (SizeType i = 1; i < pointer.Length(); ++i)
            {
                const char character = pointer[i];
                if (character == '/')
                {
                    tokens.PushBack(current);
                    current.Clear();
                    continue;
                }
                if (character == '~')
                {
                    // 单趟解码：每个 "~0" / "~1" 只消费一次。于是 "~01" → "~1"，
                    // 与"先替换 ~1 再替换 ~0"的结果一致，也不会出现二次解码。
                    if (i + 1 >= pointer.Length())
                    {
                        error = String("dangling '~' in JSON pointer");
                        return false;
                    }
                    const char next = pointer[i + 1];
                    if (next == '0')
                    {
                        current.PushBack('~');
                    }
                    else if (next == '1')
                    {
                        current.PushBack('/');
                    }
                    else
                    {
                        error = String("invalid escape in JSON pointer");
                        return false;
                    }
                    ++i;
                    continue;
                }
                current.PushBack(character);
            }
            tokens.PushBack(current);   // 末尾分段；"/" 切出一个空键 ""
            return true;
        }

        /// <summary>解析数组下标段（RFC 6901：禁止前导零，且不允许溢出）。</summary>
        /// <param name="token">段文本。</param>
        /// <param name="index">下标输出。</param>
        /// <returns>是合法下标时 true。</returns>
        [[nodiscard]] inline bool ParseIndex(const String& token, SizeType& index) noexcept
        {
            if (token.IsEmpty())
            {
                return false;
            }
            if (token.Length() > 1 && token[0] == '0')
            {
                return false;
            }
            SizeType value = 0;
            const SizeType tokenLength = token.Length();
            for (SizeType i = 0; i < tokenLength; ++i)
            {
                const char character = token[i];
                if (character < '0' || character > '9')
                {
                    return false;
                }
                const SizeType digit = static_cast<SizeType>(character - '0');
                if (value > (MaxIndexValue - digit) / 10)
                {
                    return false;
                }
                value = value * 10 + digit;
            }
            index = value;
            return true;
        }

        /// <summary>按指针定位到子值。</summary>
        /// <param name="root">根值。</param>
        /// <param name="tokens">指针分词。</param>
        /// <returns>命中时返回指向文档内部的值，否则 nullptr。</returns>
        /// <remarks>返回的指针在文档被修改后可能失效，调用方需自行控制生命周期。</remarks>
        [[nodiscard]] inline const JsonValue* Resolve(const JsonValue& root,
                                                     const PointerTokens& tokens)
        {
            const JsonValue* current = &root;
            for (SizeType depth = 0; depth < tokens.Count(); ++depth)
            {
                const String& token = tokens[depth];
                if (current->IsObject())
                {
                    const JsonValue::ObjectStorage& members = current->Members();
                    const JsonValue* next = nullptr;
                    for (SizeType i = 0; i < members.Count(); ++i)
                    {
                        if (members[i].First == token)
                        {
                            next = &members[i].Second;
                            break;
                        }
                    }
                    if (next == nullptr)
                    {
                        return nullptr;
                    }
                    current = next;
                }
                else if (current->IsArray())
                {
                    SizeType index = 0;
                    if (!ParseIndex(token, index) || index >= current->Count())
                    {
                        return nullptr;
                    }
                    current = &current->Items()[index];
                }
                else
                {
                    return nullptr;   // 标量没有子节点
                }
            }
            return current;
        }

        /// <summary>两个整数是否数值相等（区分有符号 / 无符号，避免位模式误判）。</summary>
        /// <param name="left">值 A。</param>
        /// <param name="right">值 B。</param>
        /// <returns>相等时 true。</returns>
        [[nodiscard]] inline bool IntegersEqual(const JsonValue& left, const JsonValue& right) noexcept
        {
            if (!left.IsUnsignedValue() && !right.IsUnsignedValue())
            {
                return left.AsInteger() == right.AsInteger();
            }
            if (left.IsUnsignedValue() && right.IsUnsignedValue())
            {
                return left.AsUnsignedInteger() == right.AsUnsignedInteger();
            }
            const JsonValue& unsignedSide = left.IsUnsignedValue() ? left : right;
            const JsonValue& signedSide = left.IsUnsignedValue() ? right : left;
            if (unsignedSide.AsUnsignedInteger() > MaxSignedValue)
            {
                return false;   // 超出 Int64 上界的无符号值不可能等于任何有符号值
            }
            return static_cast<Int64>(unsignedSide.AsUnsignedInteger()) == signedSide.AsInteger();
        }

        /// <summary>整数与浮点数是否数值相等（按数值而非按 double 近似）。</summary>
        /// <param name="integerValue">整数一侧。</param>
        /// <param name="other">浮点一侧。</param>
        /// <returns>相等时 true。</returns>
        [[nodiscard]] inline bool IntegerEqualsDouble(const JsonValue& integerValue,
                                                      double other) noexcept
        {
            if (!std::isfinite(other) || std::floor(other) != other)
            {
                return false;   // 非整数浮点不可能等于整数
            }
            constexpr double TwoPow63 = 9223372036854775808.0;    // 2^63
            constexpr double TwoPow64 = 18446744073709551616.0;   // 2^64
            if (other < -TwoPow63 || other >= TwoPow64)
            {
                return false;   // 超出 64 位整数可表示范围
            }
            if (other >= 0.0)
            {
                if (integerValue.IsUnsignedValue())
                {
                    return integerValue.AsUnsignedInteger() == static_cast<UInt64>(other);
                }
                if (integerValue.AsInteger() < 0)
                {
                    return false;
                }
                return static_cast<UInt64>(integerValue.AsInteger()) == static_cast<UInt64>(other);
            }
            if (integerValue.IsUnsignedValue())
            {
                return false;   // 无符号整数不会是负数
            }
            return integerValue.AsInteger() == static_cast<Int64>(other);
        }

        /// <summary>两个数字是否数值相等。</summary>
        /// <param name="left">值 A。</param>
        /// <param name="right">值 B。</param>
        /// <returns>相等时 true。</returns>
        [[nodiscard]] inline bool NumbersEqual(const JsonValue& left, const JsonValue& right) noexcept
        {
            if (left.IsIntegerValue() && right.IsIntegerValue())
            {
                return IntegersEqual(left, right);
            }
            if (left.IsIntegerValue())
            {
                return IntegerEqualsDouble(left, right.AsNumber());
            }
            if (right.IsIntegerValue())
            {
                return IntegerEqualsDouble(right, left.AsNumber());
            }
            return left.AsNumber() == right.AsNumber();
        }

        /// <summary>语义深比较：对象键序无关、数组有序、数字按数值比较。</summary>
        /// <param name="left">值 A。</param>
        /// <param name="right">值 B。</param>
        /// <returns>深度相等时 true。</returns>
        [[nodiscard]] inline bool DeepEqual(const JsonValue& left, const JsonValue& right)
        {
            if (left.Type() != right.Type())
            {
                return false;
            }
            switch (left.Type())
            {
            case JsonType::Null:
                return true;

            case JsonType::Boolean:
                return left.AsBoolean() == right.AsBoolean();

            case JsonType::Number:
                return NumbersEqual(left, right);

            case JsonType::String:
                return left.StringValue() == right.StringValue();

            case JsonType::Array:
            {
                if (left.Count() != right.Count())
                {
                    return false;
                }
                for (SizeType i = 0; i < left.Count(); ++i)
                {
                    if (!DeepEqual(left.Items()[i], right.Items()[i]))
                    {
                        return false;
                    }
                }
                return true;
            }

            case JsonType::Object:
            {
                const JsonValue::ObjectStorage& members = left.Members();
                if (members.Count() != right.Count())
                {
                    return false;
                }
                for (SizeType i = 0; i < members.Count(); ++i)
                {
                    const JsonValue* other = right.Find(members[i].First.CStr());
                    if (other == nullptr || !DeepEqual(members[i].Second, *other))
                    {
                        return false;
                    }
                }
                return true;
            }
            }
            return false;
        }

        /// <summary>在数组指定位置插入元素（重建数组：JsonValue 未暴露原位插入）。</summary>
        /// <param name="array">目标数组。</param>
        /// <param name="index">插入位置，允许等于长度（追加）。</param>
        /// <param name="value">待插入值。</param>
        /// <param name="error">失败原因输出。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] inline bool InsertArrayElement(JsonValue& array, SizeType index,
                                                     const JsonValue& value, String& error)
        {
            if (!array.IsArray())
            {
                error = String("parent is not an array");
                return false;
            }
            if (index > array.Count())
            {
                error = String("array index out of range");
                return false;
            }
            JsonValue rebuilt = JsonValue::MakeArray();
            for (SizeType i = 0; i < index; ++i)
            {
                rebuilt.Add(array.Items()[i]);
            }
            rebuilt.Add(value);
            for (SizeType i = index; i < array.Count(); ++i)
            {
                rebuilt.Add(array.Items()[i]);
            }
            array = std::move(rebuilt);
            return true;
        }

        /// <summary>删除数组指定下标（重建数组）。</summary>
        /// <param name="array">目标数组。</param>
        /// <param name="index">待删除下标（调用方保证合法）。</param>
        /// <param name="error">失败原因输出。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] inline bool RemoveArrayElement(JsonValue& array, SizeType index, String& error)
        {
            if (!array.IsArray() || index >= array.Count())
            {
                error = String("path not found");
                return false;
            }
            JsonValue rebuilt = JsonValue::MakeArray();
            for (SizeType i = 0; i < array.Count(); ++i)
            {
                if (i != index)
                {
                    rebuilt.Add(array.Items()[i]);
                }
            }
            array = std::move(rebuilt);
            return true;
        }

        /// <summary>在父节点的最后一段上执行 add。</summary>
        /// <param name="parent">父值（对象或数组）。</param>
        /// <param name="token">最后一段。</param>
        /// <param name="value">待插入值。</param>
        /// <param name="error">失败原因输出。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] inline bool AddMember(JsonValue& parent, const String& token,
                                            const JsonValue& value, String& error)
        {
            if (parent.IsObject())
            {
                parent.Set(token, value);   // 已存在则覆盖（保持键序），否则追加
                return true;
            }
            if (parent.IsArray())
            {
                if (token.Length() == 1 && token[0] == '-')
                {
                    parent.Add(value);      // "-" 表示在末尾追加
                    return true;
                }
                SizeType index = 0;
                if (!ParseIndex(token, index))
                {
                    error = String("invalid array index");
                    return false;
                }
                return InsertArrayElement(parent, index, value, error);
            }
            error = String("path not found");   // 父节点是标量
            return false;
        }

        /// <summary>在父节点的最后一段上执行 remove。</summary>
        /// <param name="parent">父值（对象或数组）。</param>
        /// <param name="token">最后一段。</param>
        /// <param name="error">失败原因输出。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] inline bool RemoveMember(JsonValue& parent, const String& token, String& error)
        {
            if (parent.IsObject())
            {
                if (!parent.Remove(token.CStr()))
                {
                    error = String("path not found");
                    return false;
                }
                return true;
            }
            if (parent.IsArray())
            {
                SizeType index = 0;
                if (!ParseIndex(token, index))
                {
                    error = String("invalid array index");
                    return false;
                }
                if (index >= parent.Count())
                {
                    error = String("path not found");
                    return false;
                }
                return RemoveArrayElement(parent, index, error);
            }
            error = String("path not found");
            return false;
        }

        /// <summary>在父节点的最后一段上执行 replace（目标必须存在）。</summary>
        /// <param name="parent">父值（对象或数组）。</param>
        /// <param name="token">最后一段。</param>
        /// <param name="value">新值。</param>
        /// <param name="error">失败原因输出。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] inline bool ReplaceMember(JsonValue& parent, const String& token,
                                                const JsonValue& value, String& error)
        {
            if (parent.IsObject())
            {
                if (!parent.Contains(token.CStr()))
                {
                    error = String("path not found");
                    return false;
                }
                parent.Set(token, value);
                return true;
            }
            if (parent.IsArray())
            {
                SizeType index = 0;
                if (!ParseIndex(token, index))
                {
                    error = String("invalid array index");
                    return false;
                }
                if (index >= parent.Count())
                {
                    error = String("path not found");
                    return false;
                }
                parent[index] = value;
                return true;
            }
            error = String("path not found");
            return false;
        }

        /// <summary>下钻到目标位置的**父节点**，再交给 leaf 处理最后一段。</summary>
        /// <typeparam name="LeafOperation">形如 bool(JsonValue&amp;) 的可调用对象。</typeparam>
        /// <param name="node">当前节点。</param>
        /// <param name="tokens">指针分词。</param>
        /// <param name="depth">当前已消费的段数。</param>
        /// <param name="stopDepth">父节点所在的深度（tokens.Count() - 1）。</param>
        /// <param name="leaf">最后一段的处理动作。</param>
        /// <param name="error">失败原因输出。</param>
        /// <returns>成功时 true。</returns>
        /// <remarks>
        /// JsonValue 只暴露了 const 的对象成员视图，没有可写的成员引用；
        /// 这里用"拷贝子值 → 递归 → 成功后写回"的方式下钻，代价是每层一次
        /// 深拷贝（路径长度通常很小），换来的是完全不依赖 const_cast。
        /// 失败时上层不会写回，因此半成品只留在临时副本里。
        /// </remarks>
        template <typename LeafOperation>
        [[nodiscard]] inline bool DescendToParent(JsonValue& node, const PointerTokens& tokens,
                                                  SizeType depth, SizeType stopDepth,
                                                  LeafOperation& leaf, String& error)
        {
            if (depth == stopDepth)
            {
                return leaf(node);
            }

            const String& token = tokens[depth];
            if (node.IsObject())
            {
                const JsonValue::ObjectStorage& members = node.Members();
                for (SizeType i = 0; i < members.Count(); ++i)
                {
                    if (!(members[i].First == token))
                    {
                        continue;
                    }
                    JsonValue child = members[i].Second;
                    if (!DescendToParent(child, tokens, depth + 1, stopDepth, leaf, error))
                    {
                        return false;
                    }
                    node.Set(token, child);
                    return true;
                }
                error = String("path not found");
                return false;
            }
            if (node.IsArray())
            {
                SizeType index = 0;
                if (!ParseIndex(token, index))
                {
                    error = String("invalid array index");
                    return false;
                }
                if (index >= node.Count())
                {
                    error = String("path not found");
                    return false;
                }
                JsonValue child = node.Items()[index];
                if (!DescendToParent(child, tokens, depth + 1, stopDepth, leaf, error))
                {
                    return false;
                }
                node[index] = std::move(child);
                return true;
            }
            error = String("path not found");
            return false;
        }

        /// <summary>在文档的指定位置执行 add。</summary>
        /// <param name="document">文档（就地修改）。</param>
        /// <param name="tokens">目标指针分词。</param>
        /// <param name="value">待插入值。</param>
        /// <param name="error">失败原因输出。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] inline bool AddAt(JsonValue& document, const PointerTokens& tokens,
                                        const JsonValue& value, String& error)
        {
            if (tokens.IsEmpty())
            {
                document = value;   // 根路径 add：替换整个文档
                return true;
            }
            const String& last = tokens.Back();
            auto leaf = [&value, &last, &error](JsonValue& parent)
            {
                return AddMember(parent, last, value, error);
            };
            return DescendToParent(document, tokens, 0, tokens.Count() - 1, leaf, error);
        }

        /// <summary>在文档的指定位置执行 remove。</summary>
        /// <param name="document">文档（就地修改）。</param>
        /// <param name="tokens">目标指针分词。</param>
        /// <param name="error">失败原因输出。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] inline bool RemoveAt(JsonValue& document, const PointerTokens& tokens,
                                           String& error)
        {
            if (tokens.IsEmpty())
            {
                error = String("cannot remove document root");
                return false;
            }
            const String& last = tokens.Back();
            auto leaf = [&last, &error](JsonValue& parent)
            {
                return RemoveMember(parent, last, error);
            };
            return DescendToParent(document, tokens, 0, tokens.Count() - 1, leaf, error);
        }

        /// <summary>在文档的指定位置执行 replace。</summary>
        /// <param name="document">文档（就地修改）。</param>
        /// <param name="tokens">目标指针分词。</param>
        /// <param name="value">新值。</param>
        /// <param name="error">失败原因输出。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] inline bool ReplaceAt(JsonValue& document, const PointerTokens& tokens,
                                            const JsonValue& value, String& error)
        {
            if (tokens.IsEmpty())
            {
                document = value;   // 根路径 replace：替换整个文档
                return true;
            }
            const String& last = tokens.Back();
            auto leaf = [&value, &last, &error](JsonValue& parent)
            {
                return ReplaceMember(parent, last, value, error);
            };
            return DescendToParent(document, tokens, 0, tokens.Count() - 1, leaf, error);
        }

        /// <summary>两个分词序列是否完全相同。</summary>
        /// <param name="left">序列 A。</param>
        /// <param name="right">序列 B。</param>
        /// <returns>相同（含都为空）时 true。</returns>
        [[nodiscard]] inline bool TokensEqual(const PointerTokens& left,
                                              const PointerTokens& right)
        {
            if (left.Count() != right.Count())
            {
                return false;
            }
            for (SizeType i = 0; i < left.Count(); ++i)
            {
                if (!(left[i] == right[i]))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>prefix 是否为 path 的真前缀（按段比较，不受转义写法影响）。</summary>
        /// <param name="prefix">候选前缀。</param>
        /// <param name="path">完整路径。</param>
        /// <returns>是严格前缀时 true。</returns>
        [[nodiscard]] inline bool IsProperPrefix(const PointerTokens& prefix,
                                                 const PointerTokens& path)
        {
            if (prefix.Count() >= path.Count())
            {
                return false;
            }
            for (SizeType i = 0; i < prefix.Count(); ++i)
            {
                if (!(prefix[i] == path[i]))
                {
                    return false;
                }
            }
            return true;
        }
    }  // namespace JsonPatchApplierDetail

    /// <summary>RFC 6902 JSON Patch：解析与原子应用。</summary>
    class JsonPatchApplier final
    {
    private:
        /// <summary>把一个构造好的失败原因加上操作下标与位置。</summary>
        /// <param name="index">操作下标。</param>
        /// <param name="operation">操作。</param>
        /// <param name="reason">底层原因。</param>
        /// <returns>形如 "op 2 (remove /a/0): path not found" 的文本。</returns>
        [[nodiscard]] static String FormatError(SizeType index,
                                                const JsonPatchOperation& operation,
                                                const String& reason)
        {
            StringBuilder builder;
            builder.Append("op ");
            builder.Append(static_cast<UInt64>(index));
            builder.Append(" (");
            builder.Append(operation.Op);
            builder.Append(' ');
            builder.Append(operation.Path.IsEmpty() ? String("\"\"") : operation.Path);
            builder.Append("): ");
            builder.Append(reason);
            return builder.ToString();
        }

        /// <summary>操作名是否是 RFC 6902 定义的六种之一。</summary>
        /// <param name="op">操作名。</param>
        /// <returns>已知时 true。</returns>
        [[nodiscard]] static bool IsKnownOperation(const String& op) noexcept
        {
            return op == "add" || op == "remove" || op == "replace" ||
                   op == "move" || op == "copy" || op == "test";
        }

        /// <summary>解析单个 operation object。</summary>
        /// <param name="node">操作节点。</param>
        /// <param name="operation">解析结果输出。</param>
        /// <param name="error">失败原因输出。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool ParseOperation(const JsonValue& node,
                                                 JsonPatchOperation& operation,
                                                 String& error)
        {
            if (!node.IsObject())
            {
                error = String("operation must be an object");
                return false;
            }

            const JsonValue* opNode = node.Find("op");
            if (opNode == nullptr || !opNode->IsString())
            {
                error = String("missing string member 'op'");
                return false;
            }
            const String opText = opNode->StringValue();
            if (!IsKnownOperation(opText))
            {
                error = String("unknown operation '") + opText + String("'");
                return false;
            }

            const JsonValue* pathNode = node.Find("path");
            if (pathNode == nullptr || !pathNode->IsString())
            {
                error = String("missing string member 'path'");
                return false;
            }

            JsonPatchApplierDetail::PointerTokens tokens;
            String pointerError;
            if (!JsonPatchApplierDetail::Tokenize(pathNode->StringValue(), tokens, pointerError))
            {
                error = String("invalid 'path': ") + pointerError;
                return false;
            }

            operation.Op = opText;
            operation.Path = pathNode->StringValue();

            if (opText == "add" || opText == "replace" || opText == "test")
            {
                const JsonValue* valueNode = node.Find("value");
                if (valueNode == nullptr)
                {
                    error = String("operation '") + opText + String("' requires 'value'");
                    return false;
                }
                operation.Value = *valueNode;
            }
            else if (opText == "move" || opText == "copy")
            {
                const JsonValue* fromNode = node.Find("from");
                if (fromNode == nullptr || !fromNode->IsString())
                {
                    error = String("operation '") + opText + String("' requires string 'from'");
                    return false;
                }
                JsonPatchApplierDetail::PointerTokens fromTokens;
                if (!JsonPatchApplierDetail::Tokenize(fromNode->StringValue(), fromTokens, pointerError))
                {
                    error = String("invalid 'from': ") + pointerError;
                    return false;
                }
                operation.From = fromNode->StringValue();
            }
            return true;
        }

        /// <summary>执行单条操作（只改工作副本，失败时副本内容不保证）。</summary>
        /// <param name="document">工作文档。</param>
        /// <param name="operation">操作。</param>
        /// <param name="error">失败原因输出。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool ApplyOne(JsonValue& document,
                                           const JsonPatchOperation& operation,
                                           String& error)
        {
            if (!IsKnownOperation(operation.Op))
            {
                error = String("unknown operation");
                return false;
            }

            JsonPatchApplierDetail::PointerTokens path;
            if (!JsonPatchApplierDetail::Tokenize(operation.Path, path, error))
            {
                return false;
            }

            if (operation.Op == "add")
            {
                return JsonPatchApplierDetail::AddAt(document, path, operation.Value, error);
            }
            if (operation.Op == "remove")
            {
                return JsonPatchApplierDetail::RemoveAt(document, path, error);
            }
            if (operation.Op == "replace")
            {
                return JsonPatchApplierDetail::ReplaceAt(document, path, operation.Value, error);
            }
            if (operation.Op == "test")
            {
                const JsonValue* target = JsonPatchApplierDetail::Resolve(document, path);
                if (target == nullptr)
                {
                    error = String("path not found");
                    return false;
                }
                if (!JsonPatchApplierDetail::DeepEqual(*target, operation.Value))
                {
                    error = String("test failed: values differ");
                    return false;
                }
                return true;
            }

            // 剩下 move / copy：都需要先定位 from
            JsonPatchApplierDetail::PointerTokens from;
            if (!JsonPatchApplierDetail::Tokenize(operation.From, from, error))
            {
                return false;
            }

            if (operation.Op == "copy")
            {
                const JsonValue* source = JsonPatchApplierDetail::Resolve(document, from);
                if (source == nullptr)
                {
                    error = String("from path not found");
                    return false;
                }
                // 必须先取副本：path 可能是 from 的祖先（含根 ""），此时 AddAt
                // 写入的第一步就会释放包含 source 的容器，直接传引用会读到
                // 已释放内存（heap-use-after-free）。move 分支同样靠副本规避。
                const JsonValue copied = *source;
                return JsonPatchApplierDetail::AddAt(document, path, copied, error);
            }

            // move
            if (JsonPatchApplierDetail::TokensEqual(from, path))
            {
                return true;   // 移到原位：空操作
            }
            if (JsonPatchApplierDetail::IsProperPrefix(from, path))
            {
                error = String("cannot move a value into its own child");
                return false;
            }
            const JsonValue* source = JsonPatchApplierDetail::Resolve(document, from);
            if (source == nullptr)
            {
                error = String("from path not found");
                return false;
            }
            const JsonValue moved = *source;   // 先留副本：接下来的 remove 会让指针失效
            if (!JsonPatchApplierDetail::RemoveAt(document, from, error))
            {
                return false;
            }
            // RFC 6902：move 等价于"先从 from 取出，再 add 到 path"，
            // 所以 path 里的数组下标按**删除之后**的文档计算。
            return JsonPatchApplierDetail::AddAt(document, path, moved, error);
        }

    public:
        /// <summary>解析 patch 数组（必须是 JSON 数组），逐条校验并填充 operations。</summary>
        /// <param name="patchArray">已解析的 patch 文档。</param>
        /// <param name="operations">操作输出；失败时清空。</param>
        /// <param name="error">失败原因输出（成功时为空）。</param>
        /// <returns>全部合法时 true。</returns>
        [[nodiscard]] static bool TryParse(const JsonValue& patchArray,
                                           Collections::List<JsonPatchOperation>& operations,
                                           String& error)
        {
            operations.Clear();
            error = String();

            if (!patchArray.IsArray())
            {
                error = String("patch document must be an array");
                return false;
            }

            for (SizeType index = 0; index < patchArray.Count(); ++index)
            {
                JsonPatchOperation operation;
                String reason;
                if (!ParseOperation(patchArray.Items()[index], operation, reason))
                {
                    operations.Clear();
                    StringBuilder builder;
                    builder.Append("op ");
                    builder.Append(static_cast<UInt64>(index));
                    builder.Append(": ");
                    builder.Append(reason);
                    error = builder.ToString();
                    return false;
                }
                operations.PushBack(std::move(operation));
            }
            return true;
        }

        /// <summary>应用补丁；任一操作失败时 document 保持调用前状态（全部或全不）。</summary>
        /// <param name="document">目标文档（就地修改）。</param>
        /// <param name="operations">已解析的操作序列。</param>
        /// <param name="error">失败原因输出（含失败下标，成功时为空）。</param>
        /// <returns>全部成功时 true。</returns>
        /// <remarks>
        /// 实现上先把整篇文档深拷贝到 working，在 working 上逐条执行，全部
        /// 成功后才 document = working。代价是一次 O(document) 的深拷贝；
        /// 换来的好处是失败路径无需回滚逻辑，也不会留下半改状态。
        /// </remarks>
        [[nodiscard]] static bool Apply(JsonValue& document,
                                        const Collections::List<JsonPatchOperation>& operations,
                                        String& error)
        {
            error = String();
            if (operations.IsEmpty())
            {
                return true;
            }

            JsonValue working = document;
            for (SizeType index = 0; index < operations.Count(); ++index)
            {
                String reason;
                if (!ApplyOne(working, operations[index], reason))
                {
                    error = FormatError(index, operations[index], reason);
                    return false;
                }
            }
            document = std::move(working);
            return true;
        }

        /// <summary>便捷入口：解析 patch 数组并应用到 document，结果写入 result。</summary>
        /// <param name="document">原始文档（不修改）。</param>
        /// <param name="patchArray">已解析的 patch 文档。</param>
        /// <param name="result">结果输出；失败时与 document 相同。</param>
        /// <param name="error">失败原因输出（成功时为空）。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool Apply(const JsonValue& document, const JsonValue& patchArray,
                                        JsonValue& result, String& error)
        {
            result = document;
            Collections::List<JsonPatchOperation> operations;
            if (!TryParse(patchArray, operations, error))
            {
                return false;
            }
            return Apply(result, operations, error);
        }
    };
}  // namespace ASL::Serialization
