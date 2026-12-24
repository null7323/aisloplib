#pragma once

// ============================================================================
//  ASL/Serialization/JsonPathLite.h
//  JSONPath 子集：$.a.b[0].c 形式路径求值，返回整数
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Serialization/ 下有完整 JSON DOM 与 JsonPatch/Schema，但没有路径查询，
//  且完整 DOM 的 API 层级较深。本文件自带极简 DOM（对象/数组/整数），
//  专注路径求值这一件事，可用 Python json 字典遍历独立对拍。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 自写递归下降解析 JSON 最小子集：对象、数组、整数、字符串（跳过）；
//  * 路径以 '$' 开头，'.' 为属性，'[n]' 为数组下标；
//  * 任一步类型不符、路径非法或解析失败均返回 false。
//
//  边界
//  --------------------------------------------------------------------------
//  不支持浮点/布尔/null 作为结果；下标越界返回 false。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <memory>
#include <utility>
#include <vector>

namespace ASL::Serialization
{
    /// <summary>JSONPath 子集求值器。</summary>
    class JsonPathLite final
    {
    private:
        /// <summary>极简 JSON 节点。</summary>
        struct Node
        {
            /// <summary>类型：0=整数 1=对象 2=数组 3=其他。</summary>
            UInt8 Type = 3;
            /// <summary>整数值。</summary>
            Int64 Number = 0;
            /// <summary>对象成员。</summary>
            std::vector<std::pair<String, std::shared_ptr<Node>>> Members;
            /// <summary>数组元素。</summary>
            std::vector<std::shared_ptr<Node>> Items;
        };

        /// <summary>极简 JSON 解析器状态。</summary>
        struct Parser
        {
            /// <summary>输入。</summary>
            StringView Text;
            /// <summary>位置。</summary>
            SizeType Position = 0;

            /// <summary>跳过空白。</summary>
            void Skip()
            {
                while (Position < Text.Length()
                    && (Text[Position] == ' ' || Text[Position] == '\t'
                        || Text[Position] == '\n' || Text[Position] == '\r'))
                {
                    ++Position;
                }
            }

            /// <summary>解析一个节点。</summary>
            /// <returns>节点；失败返回 nullptr。</returns>
            std::shared_ptr<Node> ParseNode()
            {
                Skip();
                if (Position >= Text.Length()) { return nullptr; }
                auto node = std::make_shared<Node>();
                const char c = Text[Position];
                if (c == '{')
                {
                    ++Position;
                    node->Type = 1;
                    Skip();
                    if (Position < Text.Length() && Text[Position] == '}') { ++Position; return node; }
                    while (Position < Text.Length())
                    {
                        Skip();
                        if (Position >= Text.Length() || Text[Position] != '"') { return nullptr; }
                        const String key = ParseString();
                        if (key.IsEmpty()) { return nullptr; }
                        Skip();
                        if (Position >= Text.Length() || Text[Position] != ':') { return nullptr; }
                        ++Position;
                        auto value = ParseNode();
                        if (value == nullptr) { return nullptr; }
                        node->Members.push_back(std::make_pair(key, value));
                        Skip();
                        if (Position < Text.Length() && Text[Position] == ',') { ++Position; continue; }
                        if (Position < Text.Length() && Text[Position] == '}') { ++Position; break; }
                        return nullptr;
                    }
                    return node;
                }
                if (c == '[')
                {
                    ++Position;
                    node->Type = 2;
                    Skip();
                    if (Position < Text.Length() && Text[Position] == ']') { ++Position; return node; }
                    while (Position < Text.Length())
                    {
                        auto value = ParseNode();
                        if (value == nullptr) { return nullptr; }
                        node->Items.push_back(value);
                        Skip();
                        if (Position < Text.Length() && Text[Position] == ',') { ++Position; continue; }
                        if (Position < Text.Length() && Text[Position] == ']') { ++Position; break; }
                        return nullptr;
                    }
                    return node;
                }
                if (c == '-' || (c >= '0' && c <= '9'))
                {
                    node->Type = 0;
                    Int64 value = 0;
                    const bool negative = (c == '-');
                    if (negative) { ++Position; }
                    while (Position < Text.Length() && Text[Position] >= '0' && Text[Position] <= '9')
                    {
                        value = value * 10 + (Text[Position] - '0');
                        ++Position;
                    }
                    node->Number = negative ? -value : value;
                    return node;
                }
                if (c == '"')
                {
                    (void)ParseString();
                    return node;   // Type=3（字符串不作为路径结果）
                }
                while (Position < Text.Length()
                    && Text[Position] >= 'a' && Text[Position] <= 'z')
                {
                    ++Position;
                }
                return node;
            }

            /// <summary>解析字符串（不处理转义）。</summary>
            /// <returns>字符串。</returns>
            String ParseString()
            {
                if (Position >= Text.Length() || Text[Position] != '"') { return String(); }
                ++Position;
                const SizeType begin = Position;
                while (Position < Text.Length() && Text[Position] != '"') { ++Position; }
                const String result(Text.SubView(begin, Position - begin));
                if (Position < Text.Length()) { ++Position; }
                return result;
            }
        };

        /// <summary>在对象中查找属性。</summary>
        /// <param name="node">对象节点。</param>
        /// <param name="key">键。</param>
        /// <returns>子节点；不存在返回 nullptr。</returns>
        [[nodiscard]] static std::shared_ptr<Node> FindMember(
            const std::shared_ptr<Node>& node, StringView key)
        {
            if (node == nullptr || node->Type != 1) { return nullptr; }
            for (const auto& pair : node->Members)
            {
                if (StringView(pair.first) == key) { return pair.second; }
            }
            return nullptr;
        }

    public:
        /// <summary>构造 <c>JsonPathLite</c>：按参数初始化实例。</summary>
        JsonPathLite() = delete;

        /// <summary>按路径取整数。</summary>
        /// <param name="document">JSON 文本。</param>
        /// <param name="path">路径（如 $.a.b[0]）。</param>
        /// <param name="output">输出整数。</param>
        /// <returns>路径存在且为整数返回 true。</returns>
        [[nodiscard]] static bool TryGetInteger(StringView document, StringView path, Int64& output)
        {
            Parser parser;
            parser.Text = document;
            const auto root = parser.ParseNode();
            if (root == nullptr || path.Length() == 0 || path[0] != '$') { return false; }
            std::shared_ptr<Node> current = root;
            SizeType cursor = 1;
            const SizeType pathLength = path.Length();
            while (cursor < pathLength)
            {
                if (path[cursor] == '.')
                {
                    ++cursor;
                    const SizeType begin = cursor;
                    while (cursor < path.Length() && path[cursor] != '.' && path[cursor] != '[')
                    {
                        ++cursor;
                    }
                    if (cursor == begin) { return false; }
                    current = FindMember(current, path.SubView(begin, cursor - begin));
                }
                else if (path[cursor] == '[')
                {
                    const SizeType close = path.IndexOf(']');
                    if (close == StringView::NPos || current == nullptr || current->Type != 2)
                    {
                        return false;
                    }
                    Int64 index = 0;
                    for (SizeType i = cursor + 1; i < close; ++i)
                    {
                        if (path[i] < '0' || path[i] > '9') { return false; }
                        index = index * 10 + (path[i] - '0');
                    }
                    if (index < 0 || static_cast<SizeType>(index) >= current->Items.size())
                    {
                        return false;
                    }
                    current = current->Items[static_cast<SizeType>(index)];
                    cursor = close + 1;
                }
                else
                {
                    return false;
                }
                if (current == nullptr) { return false; }
            }
            if (current->Type != 0) { return false; }
            output = current->Number;
            return true;
        }
    };
}  // namespace ASL::Serialization
