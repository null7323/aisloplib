#pragma once

// ============================================================================
//  ASL/Dynamic/DynamicDiff.h
//  动态值结构差异与补丁应用 —— 对象按键、数组按索引递归比较与回放
//
//  路径语法
//  --------------------------------------------------------------------------
//  * 根路径为空串；
//  * 对象成员追加 <c>.key</c>（键名不能包含 '.'、'['、']'）；
//  * 数组元素追加 <c>[index]</c>，例如 <c>items[2].name</c>。
//
//  应用语义
//  --------------------------------------------------------------------------
//  * Changed：目标位置必须已存在，替换为新值；
//  * Added：对象键不存在或已存在均可写入；数组索引允许等于当前长度（追加）
//    或小于长度（插入）；
//  * Removed：目标成员/元素必须存在，删除后数组保持原顺序；
//  * 任一步失败返回 false 并写 error，输出保持调用前内容（基于工作副本）。
// ============================================================================

#include "DynamicDispatch.h"

#include <vector>

namespace ASL::Dynamic
{
    /// <summary>DynamicValue 树的结构差异计算与补丁应用工具。</summary>
    class DynamicDiff final
    {
    public:
        /// <summary>单条差异的类型。</summary>
        enum class ChangeKind : UInt8
        {
            /// <summary>右侧新增（左侧不存在）。</summary>
            Added = 0,
            /// <summary>右侧删除（左侧存在）。</summary>
            Removed = 1,
            /// <summary>两侧均存在但值不同。</summary>
            Changed = 2
        };

        /// <summary>一条结构差异记录。</summary>
        struct Change final
        {
            /// <summary>目标路径（根为空串）。</summary>
            String Path;
            /// <summary>差异类型。</summary>
            ChangeKind Kind = ChangeKind::Changed;
            /// <summary>左侧旧值（Added 时为 null）。</summary>
            DynamicValue Left;
            /// <summary>右侧新值（Removed 时为 null）。</summary>
            DynamicValue Right;
        };

        /// <summary>递归比较两棵 DynamicValue 树。</summary>
        /// <param name="left">左侧（旧）值。</param>
        /// <param name="right">右侧（新）值。</param>
        /// <param name="changes">输出：差异列表（先清空）。</param>
        /// <param name="error">可选错误输出（当前保留参数以统一接口）。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Diff(const DynamicValue& left, const DynamicValue& right,
                                       Collections::List<Change>& changes,
                                       String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            changes.Clear();
            CompareNode(left, right, String(), changes);
            return true;
        }

        /// <summary>把差异列表应用到目标值上。</summary>
        /// <param name="target">原始值。</param>
        /// <param name="changes">差异列表。</param>
        /// <param name="output">输出：应用后的新值；失败时保持不变。</param>
        /// <param name="error">可选错误消息输出。</param>
        /// <returns>全部差异成功应用返回 true。</returns>
        [[nodiscard]] static bool Apply(const DynamicValue& target,
                                        const Collections::List<Change>& changes,
                                        DynamicValue& output, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            DynamicValue working = target;
            for (SizeType i = 0; i < changes.Count(); ++i)
            {
                const Change& change = changes[i];
                std::vector<PathToken> tokens;
                if (!ParsePath(change.Path, tokens))
                {
                    return Fail(error, "invalid change path");
                }
                bool ok = false;
                switch (change.Kind)
                {
                case ChangeKind::Added:
                    ok = ApplySet(working, tokens, 0, change.Right, false, error);
                    break;
                case ChangeKind::Removed:
                    ok = ApplyRemove(working, tokens, 0, error);
                    break;
                case ChangeKind::Changed:
                default:
                    ok = ApplySet(working, tokens, 0, change.Right, true, error);
                    break;
                }
                if (!ok) { return false; }
            }
            output = std::move(working);
            return true;
        }

        /// <summary>把差异列表格式化为文本行。</summary>
        /// <param name="changes">差异列表。</param>
        /// <returns>每行一条：changed 用 "~ path: old => new"，added 用 "+ path: value"，
        /// removed 用 "- path: value"。</returns>
        [[nodiscard]] static String Format(const Collections::List<Change>& changes)
        {
            String text;
            for (SizeType i = 0; i < changes.Count(); ++i)
            {
                if (i > 0) { text.PushBack('\n'); }
                const Change& change = changes[i];
                if (change.Kind == ChangeKind::Added)
                {
                    text.Append(String("+ "));
                    AppendPath(text, change.Path);
                    text.Append(String(": "));
                    text.Append(change.Right.ToText(false));
                }
                else if (change.Kind == ChangeKind::Removed)
                {
                    text.Append(String("- "));
                    AppendPath(text, change.Path);
                    text.Append(String(": "));
                    text.Append(change.Left.ToText(false));
                }
                else
                {
                    text.Append(String("~ "));
                    AppendPath(text, change.Path);
                    text.Append(String(": "));
                    text.Append(change.Left.ToText(false));
                    text.Append(String(" => "));
                    text.Append(change.Right.ToText(false));
                }
            }
            return text;
        }

    private:
        /// <summary>路径元素：对象键或数组下标。</summary>
        struct PathToken final
        {
            /// <summary>是否为数组下标。</summary>
            bool IsIndex = false;
            /// <summary>对象键名（IsIndex=false 时有效）。</summary>
            String Key;
            /// <summary>数组下标（IsIndex=true 时有效）。</summary>
            SizeType Index = 0;
        };

        /// <summary>写入错误消息并返回 false。</summary>
        /// <param name="error">可选错误输出。</param>
        /// <param name="message">错误文本。</param>
        /// <returns>恒为 false。</returns>
        [[nodiscard]] static bool Fail(String* error, StringView message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        /// <summary>追加路径（空路径显示为 "$"）。</summary>
        /// <param name="text">目标文本。</param>
        /// <param name="path">路径。</param>
        static void AppendPath(String& text, const String& path)
        {
            text.Append(path.IsEmpty() ? String("$") : path);
        }

        /// <summary>递归比较节点并记录差异。</summary>
        /// <param name="left">左侧值。</param>
        /// <param name="right">右侧值。</param>
        /// <param name="path">当前路径。</param>
        /// <param name="changes">输出差异列表。</param>
        static void CompareNode(const DynamicValue& left, const DynamicValue& right,
                                const String& path, Collections::List<Change>& changes)
        {
            if (left.IsObject() && right.IsObject())
            {
                const auto& leftMembers = left.Members();
                const auto& rightMembers = right.Members();
                for (SizeType i = 0; i < leftMembers.Count(); ++i)
                {
                    const String key = leftMembers[i].First;
                    const DynamicValue* counterpart = FindMember(right, StringView(key));
                    if (counterpart == nullptr)
                    {
                        Change change;
                        change.Path = JoinKey(path, key);
                        change.Kind = ChangeKind::Removed;
                        change.Left = leftMembers[i].Second;
                        changes.PushBack(std::move(change));
                    }
                    else
                    {
                        CompareNode(leftMembers[i].Second, *counterpart,
                                    JoinKey(path, key), changes);
                    }
                }
                for (SizeType i = 0; i < rightMembers.Count(); ++i)
                {
                    if (FindMember(left, StringView(rightMembers[i].First)) != nullptr)
                    {
                        continue;
                    }
                    Change change;
                    change.Path = JoinKey(path, rightMembers[i].First);
                    change.Kind = ChangeKind::Added;
                    change.Right = rightMembers[i].Second;
                    changes.PushBack(std::move(change));
                }
                return;
            }
            if (left.IsArray() && right.IsArray())
            {
                const auto& leftItems = left.Items();
                const auto& rightItems = right.Items();
                const SizeType common = leftItems.Count() < rightItems.Count()
                                            ? leftItems.Count() : rightItems.Count();
                for (SizeType i = 0; i < common; ++i)
                {
                    CompareNode(leftItems[i], rightItems[i], JoinIndex(path, i), changes);
                }
                for (SizeType i = common; i < leftItems.Count(); ++i)
                {
                    Change change;
                    change.Path = JoinIndex(path, i);
                    change.Kind = ChangeKind::Removed;
                    change.Left = leftItems[i];
                    changes.PushBack(std::move(change));
                }
                for (SizeType i = common; i < rightItems.Count(); ++i)
                {
                    Change change;
                    change.Path = JoinIndex(path, i);
                    change.Kind = ChangeKind::Added;
                    change.Right = rightItems[i];
                    changes.PushBack(std::move(change));
                }
                return;
            }
            if (!DynamicValueOps::Equals(left, right))
            {
                Change change;
                change.Path = path;
                change.Kind = ChangeKind::Changed;
                change.Left = left;
                change.Right = right;
                changes.PushBack(std::move(change));
            }
        }

        /// <summary>在对象成员中查找指定键。</summary>
        /// <param name="object">对象值。</param>
        /// <param name="key">键名。</param>
        /// <returns>命中成员指针，否则 nullptr。</returns>
        [[nodiscard]] static const DynamicValue* FindMember(const DynamicValue& object,
                                                            StringView key)
        {
            const auto& members = object.Members();
            for (SizeType i = 0; i < members.Count(); ++i)
            {
                if (StringView(members[i].First) == key) { return &members[i].Second; }
            }
            return nullptr;
        }

        /// <summary>拼接对象键到路径。</summary>
        /// <param name="path">父路径。</param>
        /// <param name="key">键名。</param>
        /// <returns>新路径。</returns>
        [[nodiscard]] static String JoinKey(const String& path, const String& key)
        {
            if (path.IsEmpty()) { return String(key); }
            return String(path) + String(".") + String(key);
        }

        /// <summary>拼接数组下标到路径。</summary>
        /// <param name="path">父路径。</param>
        /// <param name="index">下标。</param>
        /// <returns>新路径。</returns>
        [[nodiscard]] static String JoinIndex(const String& path, SizeType index)
        {
            String result(path);
            result.PushBack('[');
            AppendSize(result, index);
            result.PushBack(']');
            return result;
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

        /// <summary>解析路径字符串为元素序列。</summary>
        /// <param name="path">路径文本。</param>
        /// <param name="tokens">输出：路径元素。</param>
        /// <returns>语法正确返回 true；空路径返回空序列并成功。</returns>
        [[nodiscard]] static bool ParsePath(const String& path,
                                            std::vector<PathToken>& tokens)
        {
            tokens.clear();
            const SizeType length = path.Length();
            SizeType position = 0;
            if (length == 0) { return true; }
            if (path[0] == '[')
            {
                // 允许根数组：[0]...
            }
            else
            {
                SizeType end = 0;
                while (end < length && path[end] != '.' && path[end] != '[') { ++end; }
                if (end == 0) { return false; }
                PathToken token;
                token.Key = String(path.SubView(0, end));
                tokens.push_back(std::move(token));
                position = end;
            }
            while (position < length)
            {
                const char ch = path[position];
                if (ch == '.')
                {
                    ++position;
                    SizeType end = position;
                    while (end < length && path[end] != '.' && path[end] != '[') { ++end; }
                    if (end == position) { return false; }
                    PathToken token;
                    token.Key = String(path.SubView(position, end - position));
                    tokens.push_back(std::move(token));
                    position = end;
                }
                else if (ch == '[')
                {
                    ++position;
                    const SizeType start = position;
                    SizeType value = 0;
                    while (position < length && path[position] >= '0' && path[position] <= '9')
                    {
                        value = value * 10 + static_cast<SizeType>(path[position] - '0');
                        ++position;
                    }
                    if (position == start || position >= length || path[position] != ']')
                    {
                        return false;
                    }
                    ++position;
                    PathToken token;
                    token.IsIndex = true;
                    token.Index = value;
                    tokens.push_back(std::move(token));
                }
                else
                {
                    return false;
                }
            }
            return !tokens.empty();
        }

        /// <summary>把值写入指定路径。</summary>
        /// <param name="node">当前节点（可修改）。</param>
        /// <param name="tokens">路径元素。</param>
        /// <param name="position">当前处理到的元素下标。</param>
        /// <param name="value">待写入值。</param>
        /// <param name="requireExisting">true 表示目标必须已存在。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool ApplySet(DynamicValue& node,
                                           const std::vector<PathToken>& tokens,
                                           SizeType position, const DynamicValue& value,
                                           bool requireExisting, String* error)
        {
            if (position >= tokens.size())
            {
                node = value;
                return true;
            }
            const PathToken& token = tokens[position];
            const bool last = position + 1 == tokens.size();
            if (!token.IsIndex)
            {
                if (!node.IsObject())
                {
                    return Fail(error, "parent is not object");
                }
                const DynamicValue* existing = FindMember(node, StringView(token.Key));
                if (last)
                {
                    if (requireExisting && existing == nullptr)
                    {
                        return Fail(error, "changed path does not exist");
                    }
                    node.Set(token.Key, value);
                    return true;
                }
                DynamicValue child;
                if (existing != nullptr) { child = *existing; }
                else if (requireExisting)
                {
                    return Fail(error, "changed path does not exist");
                }
                if (!ApplySet(child, tokens, position + 1, value, requireExisting, error))
                {
                    return false;
                }
                node.Set(token.Key, std::move(child));
                return true;
            }
            if (!node.IsArray())
            {
                return Fail(error, "parent is not array");
            }
            const SizeType count = node.Count();
            if (last)
            {
                if (token.Index < count)
                {
                    node[token.Index] = value;
                    return true;
                }
                if (requireExisting || token.Index > count)
                {
                    return Fail(error, "array index out of range");
                }
                node.Add(value);
                return true;
            }
            if (token.Index >= count)
            {
                return Fail(error, "array index out of range");
            }
            DynamicValue child = node[token.Index];
            if (!ApplySet(child, tokens, position + 1, value, requireExisting, error))
            {
                return false;
            }
            node[token.Index] = std::move(child);
            return true;
        }

        /// <summary>删除指定路径的值。</summary>
        /// <param name="node">当前节点（可修改）。</param>
        /// <param name="tokens">路径元素。</param>
        /// <param name="position">当前处理到的元素下标。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool ApplyRemove(DynamicValue& node,
                                              const std::vector<PathToken>& tokens,
                                              SizeType position, String* error)
        {
            if (position >= tokens.size())
            {
                return Fail(error, "cannot remove root");
            }
            const PathToken& token = tokens[position];
            const bool last = position + 1 == tokens.size();
            if (!token.IsIndex)
            {
                if (!node.IsObject())
                {
                    return Fail(error, "parent is not object");
                }
                const DynamicValue* existing = FindMember(node, StringView(token.Key));
                if (existing == nullptr)
                {
                    return Fail(error, "removed path does not exist");
                }
                if (last)
                {
                    const std::string key(token.Key.Data(), token.Key.Length());
                    node.Remove(key.c_str());
                    return true;
                }
                DynamicValue child = *existing;
                if (!ApplyRemove(child, tokens, position + 1, error)) { return false; }
                node.Set(token.Key, std::move(child));
                return true;
            }
            if (!node.IsArray())
            {
                return Fail(error, "parent is not array");
            }
            const SizeType count = node.Count();
            if (token.Index >= count)
            {
                return Fail(error, "removed index out of range");
            }
            if (last)
            {
                DynamicValue rebuilt = DynamicValue::MakeArray();
                for (SizeType i = 0; i < count; ++i)
                {
                    if (i != token.Index) { rebuilt.Add(node[i]); }
                }
                node = std::move(rebuilt);
                return true;
            }
            DynamicValue child = node[token.Index];
            if (!ApplyRemove(child, tokens, position + 1, error)) { return false; }
            node[token.Index] = std::move(child);
            return true;
        }
    };
}  // namespace ASL::Dynamic
