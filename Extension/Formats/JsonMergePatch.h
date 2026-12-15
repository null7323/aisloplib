#pragma once

// ============================================================================
//  Extension/Formats/JsonMergePatch.h
//  RFC 7386 JSON Merge Patch —— 应用与生成
//
//  与现有模块的分工
//  --------------------------------------------------------------------------
//    JsonPointer.h / JsonDiff.h 处理 RFC 6902 的**操作数组**（add/remove/
//    replace/move/copy/test），能表达数组移动与「删除后再添加」这类精细语义；
//    Merge Patch 是另一套更简单的格式：补丁本身就是目标文档的形状，
//    null 表示删除键，其余值表示替换/递归合并，数组**整体替换**。
//    适合 PATCH /api/resource 这种「客户端传一部分字段」的场景。
//
//  规则（RFC 7386 §2）
//  --------------------------------------------------------------------------
//      MergePatch(Target, Patch):
//        if Patch 不是对象            -> 返回 Patch 的副本
//        if Target 不是对象          -> 视作空对象
//        对 Patch 的每个 (Name, Value):
//          if Value 是 null          -> 从 Target 删除 Name
//          else                     -> Target[Name] = MergePatch(Target[Name], Value)
//        返回 Target
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 全程使用 JsonValue 的值语义，不接触指针所有权；
//  * 成员查找按键名精确匹配（String 比较），不经过 JsonValue::Find(const char*)，
//    因此键里含嵌入 NUL 也不会被 C 字符串截断；
//  * 结果对象保持 target 原有键顺序，patch 新增键追加在后面；
//  * CreatePatch 生成的差异对象顺序无关：AreEqual 对对象按键集合递归比较，
//    数组按下标比较，其余用紧凑文本比较；
//  * RFC 7386 的固有限制（文档里也说明）：无法表达「添加 null 值」，
//    也无法把已有对象清空成 {} —— 因为 null 被解释为删除、{} 被解释为
//    「不修改任何键」。需要这些语义请用 RFC 6902 Patch。
//
//  命名空间按功能命名为 ASL::Serialization，不带 Extension 层。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/Serialization/Json.h"
#include "../../ASL/String.h"

namespace ASL::Serialization
{
    /// <summary>RFC 7386 JSON Merge Patch。</summary>
    class JsonMergePatch final
    {
    public:
        /// <summary>JSON 值的别名。</summary>
        using Value = JsonValue;
        /// <summary>对象成员存储的别名。</summary>
        using Members = JsonValue::ObjectStorage;

        /// <summary>把补丁应用到目标文档，返回新文档（不修改入参）。</summary>
        /// <param name="target">目标文档。</param>
        /// <param name="patch">补丁文档。</param>
        /// <returns>合并结果。</returns>
        [[nodiscard]] static Value Apply(const Value& target, const Value& patch)
        {
            if (!patch.IsObject())
            {
                return Value(patch);
            }

            const Members& patchMembers = patch.Members();
            const Members& targetMembers = target.Members();
            Value result = Value::MakeObject();

            // 先按 target 的顺序保留 / 递归合并 / 删除
            if (target.IsObject())
            {
                for (const auto& member : targetMembers)
                {
                    const Value* changed = FindMember(patchMembers, member.First);
                    if (changed == nullptr)
                    {
                        result.Set(member.First, member.Second);
                    }
                    else if (!changed->IsNull())
                    {
                        result.Set(member.First, Apply(member.Second, *changed));
                    }
                    // patch 值为 null：删除该键（不写入结果）
                }
            }

            // 再追加 patch 中 target 没有的键
            for (const auto& member : patchMembers)
            {
                if (member.Second.IsNull())
                {
                    continue;
                }
                if (FindMember(targetMembers, member.First) != nullptr)
                {
                    continue;
                }
                result.Set(member.First, Apply(Value(), member.Second));
            }
            return result;
        }

        /// <summary>从两份文档生成 Merge Patch（删除的键写成 null）。</summary>
        /// <param name="original">原文档。</param>
        /// <param name="revised">目标文档。</param>
        /// <returns>可传给 Apply 的补丁；任一文档不是对象时返回整个 revised。</returns>
        [[nodiscard]] static Value CreatePatch(const Value& original, const Value& revised)
        {
            if (!original.IsObject() || !revised.IsObject())
            {
                return Value(revised);
            }
            Value patch = Value::MakeObject();
            BuildPatch(original.Members(), revised.Members(), patch);
            return patch;
        }

        /// <summary>两份 JSON 是否语义相等（对象键顺序无关）。</summary>
        [[nodiscard]] static bool AreEqual(const Value& left, const Value& right)
        {
            if (left.Type() != right.Type())
            {
                return false;
            }
            if (left.IsObject())
            {
                const Members& leftMembers = left.Members();
                const Members& rightMembers = right.Members();
                if (leftMembers.Count() != rightMembers.Count())
                {
                    return false;
                }
                for (const auto& member : leftMembers)
                {
                    const Value* counterpart = FindMember(rightMembers, member.First);
                    if (counterpart == nullptr || !AreEqual(member.Second, *counterpart))
                    {
                        return false;
                    }
                }
                return true;
            }
            if (left.IsArray())
            {
                const JsonValue::ArrayStorage& leftItems = left.Items();
                const JsonValue::ArrayStorage& rightItems = right.Items();
                if (leftItems.Count() != rightItems.Count())
                {
                    return false;
                }
                for (SizeType i = 0; i < leftItems.Count(); ++i)
                {
                    if (!AreEqual(leftItems[i], rightItems[i]))
                    {
                        return false;
                    }
                }
                return true;
            }
            return left.ToText(false) == right.ToText(false);
        }

        /// <summary>文本层应用：解析两份 JSON 并输出紧凑结果文本。</summary>
        /// <param name="targetText">目标文档文本。</param>
        /// <param name="patchText">补丁文档文本。</param>
        /// <param name="output">结果文本（失败时清空）。</param>
        /// <param name="error">解析失败原因。</param>
        /// <returns>成功时 true。</returns>
        [[nodiscard]] static bool TryApply(StringView targetText, StringView patchText,
                                           String& output, String& error)
        {
            output.Clear();
            error.Clear();

            const String targetSource(targetText.Data(), targetText.Length());
            const String patchSource(patchText.Data(), patchText.Length());
            Value target;
            Value patch;
            if (!Value::TryParse(targetSource, target, &error))
            {
                return false;
            }
            if (!Value::TryParse(patchSource, patch, &error))
            {
                return false;
            }
            output = Apply(target, patch).ToText(false);
            return true;
        }

    private:
        /// <summary>按键名精确查找（不经过 C 字符串截断）。</summary>
        [[nodiscard]] static const Value* FindMember(const Members& members,
                                                     const String& key) noexcept
        {
            for (const auto& member : members)
            {
                if (member.First == key)
                {
                    return &member.Second;
                }
            }
            return nullptr;
        }

        static void BuildPatch(const Members& original, const Members& revised, Value& patch)
        {
            for (const auto& member : original)
            {
                const Value* changed = FindMember(revised, member.First);
                if (changed == nullptr)
                {
                    patch.Set(member.First, Value());       // null = 删除
                    continue;
                }
                if (member.Second.IsObject() && changed->IsObject())
                {
                    Value child = Value::MakeObject();
                    BuildPatch(member.Second.Members(), changed->Members(), child);
                    if (child.Members().Count() != 0)
                    {
                        patch.Set(member.First, child);
                    }
                }
                else if (!AreEqual(member.Second, *changed))
                {
                    patch.Set(member.First, *changed);
                }
            }
            for (const auto& member : revised)
            {
                if (FindMember(original, member.First) == nullptr)
                {
                    patch.Set(member.First, member.Second); // 新增（RFC 无法表达 null 新增）
                }
            }
        }
    };
}
