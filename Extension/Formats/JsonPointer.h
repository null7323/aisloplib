#pragma once

// ============================================================================
//  Extension/JsonPointer.h
//  JSON Pointer（RFC 6901）与 JSON Patch（RFC 6902）
//
//  内容
//  --------------------------------------------------------------------------
//    JsonPointer      —— 指针分词 / 转义 / 解析（对象键、数组下标、"-"）
//    JsonPatchResult  —— 应用结果（新文档 / 成功标志 / 错误描述）
//    JsonPatch        —— add / remove / replace / move / copy / test
//
//  语义
//  --------------------------------------------------------------------------
//    * 指针以 '/' 分段，段内 `~1` 表示 '/'、`~0` 表示 '~'；
//      空指针 "" 表示整个文档；数组下标不允许前导零（"0" 除外）；
//    * Patch 在文档的深拷贝上执行，任何一步失败都返回**原文档**，
//      满足 RFC 6902 的原子性要求；
//    * add 到数组时下标可以等于长度（追加），也可以用 "-" 表示追加；
//    * test 使用语义深比较（对象成员顺序无关、数字按数值比较）。
// ============================================================================

#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/Runtime/Exceptions.h"
#include "../../ASL/Serialization/Json/JsonNode.h"
#include "../../ASL/String.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Serialization
{
    /// <summary>JSON Patch 应用结果。</summary>
    struct JsonPatchResult
    {
        /// <summary>成功时为新文档，失败时为原文档。</summary>
        JsonNodePtr Document;
        /// <summary>是否全部操作成功。</summary>
        bool Success = false;
        /// <summary>失败原因（成功时为空）。</summary>
        String Error;
    };

    namespace JsonPointerDetail
    {
        /// <summary>std::string 转 ASL::String。</summary>
        /// <param name="text">输入。</param>
        /// <returns>String。</returns>
        [[nodiscard]] inline String ToXclString(const std::string& text)
        {
            return String(text.data(), text.size());
        }

        /// <summary>指针分词并做 ~0/~1 反转义。</summary>
        /// <param name="pointer">指针文本。</param>
        /// <param name="tokens">分词输出。</param>
        /// <returns>格式合法时 true。</returns>
        [[nodiscard]] inline bool Tokenize(const String& pointer,
                                           std::vector<std::string>& tokens)
        {
            tokens.clear();
            if (pointer.IsEmpty()) { return true; }
            if (pointer.Data()[0] != '/') { return false; }
            std::string current;
            for (SizeType i = 1; i <= pointer.Length(); ++i)
            {
                if (i == pointer.Length() || pointer.Data()[i] == '/')
                {
                    tokens.push_back(current);
                    current.clear();
                    continue;
                }
                const char character = pointer.Data()[i];
                if (character == '~')
                {
                    if (i + 1 >= pointer.Length()) { return false; }
                    const char next = pointer.Data()[i + 1];
                    if (next == '0') { current.push_back('~'); }
                    else if (next == '1') { current.push_back('/'); }
                    else { return false; }
                    ++i;
                    continue;
                }
                current.push_back(character);
            }
            return true;
        }

        /// <summary>数组下标解析（禁止前导零）。</summary>
        /// <param name="token">段文本。</param>
        /// <param name="index">下标输出。</param>
        /// <returns>合法时 true。</returns>
        [[nodiscard]] inline bool ParseIndex(const std::string& token, SizeType& index)
        {
            if (token.empty()) { return false; }
            if (token.size() > 1 && token[0] == '0') { return false; }
            SizeType value = 0;
            for (char character : token)
            {
                if (character < '0' || character > '9') { return false; }
                value = value * 10 + static_cast<SizeType>(character - '0');
            }
            index = value;
            return true;
        }

        /// <summary>解析到某个节点。</summary>
        /// <param name="root">根节点。</param>
        /// <param name="tokens">分词。</param>
        /// <param name="node">结果输出。</param>
        /// <returns>路径存在时 true。</returns>
        [[nodiscard]] inline bool Resolve(const JsonNode& root,
                                          const std::vector<std::string>& tokens,
                                          const JsonNode*& node)
        {
            const JsonNode* current = &root;
            for (const std::string& token : tokens)
            {
                if (current->IsObject())
                {
                    const JsonNode* next = current->AsObject().TryGetProperty(
                        ToXclString(token));
                    if (next == nullptr) { return false; }
                    current = next;
                }
                else if (current->IsArray())
                {
                    SizeType index = 0;
                    if (!ParseIndex(token, index)) { return false; }
                    const JsonArray& array = current->AsArray();
                    if (index >= array.Count()) { return false; }
                    current = array.Items()[index].Get();
                }
                else
                {
                    return false;
                }
            }
            node = current;
            return true;
        }

        /// <summary>解析父节点（最后一段之外全部解析）。</summary>
        /// <param name="root">根节点。</param>
        /// <param name="tokens">分词。</param>
        /// <param name="parent">父节点输出。</param>
        /// <returns>父路径存在时 true。</returns>
        [[nodiscard]] inline bool ResolveParent(JsonNode& root,
                                                const std::vector<std::string>& tokens,
                                                JsonNode*& parent)
        {
            const std::vector<std::string> parentTokens(tokens.begin(), tokens.end() - 1);
            const JsonNode* resolved = nullptr;
            if (!Resolve(root, parentTokens, resolved)) { return false; }
            parent = const_cast<JsonNode*>(resolved);
            return true;
        }

        /// <summary>语义深比较。</summary>
        /// <param name="left">节点 A。</param>
        /// <param name="right">节点 B。</param>
        /// <returns>相等时 true。</returns>
        [[nodiscard]] inline bool DeepEqual(const JsonNode& left, const JsonNode& right)
        {
            if (left.Type() != right.Type()) { return false; }
            switch (left.Type())
            {
                case JsonType::Null:
                    return true;
                case JsonType::Boolean:
                    return left.ToValue().AsBoolean() == right.ToValue().AsBoolean();
                case JsonType::Number:
                    return left.ToValue().AsNumber() == right.ToValue().AsNumber();
                case JsonType::String:
                    return left.ToValue().AsString() == right.ToValue().AsString();
                case JsonType::Array:
                {
                    const JsonArray& a = left.AsArray();
                    const JsonArray& b = right.AsArray();
                    if (a.Count() != b.Count()) { return false; }
                    for (SizeType i = 0; i < a.Count(); ++i)
                    {
                        if (!DeepEqual(*a.Items()[i].Get(), *b.Items()[i].Get()))
                        {
                            return false;
                        }
                    }
                    return true;
                }
                case JsonType::Object:
                {
                    const JsonObject& a = left.AsObject();
                    const JsonObject& b = right.AsObject();
                    if (a.Count() != b.Count()) { return false; }
                    for (SizeType i = 0; i < a.Members().Count(); ++i)
                    {
                        const JsonNode* other = b.TryGetProperty(a.Members()[i].First);
                        if (other == nullptr ||
                            !DeepEqual(*a.Members()[i].Second.Get(), *other))
                        {
                            return false;
                        }
                    }
                    return true;
                }
                default:
                    return false;
            }
        }
    }

    /// <summary>RFC 6901 JSON Pointer。</summary>
    class JsonPointer final
    {
    public:
        /// <summary>把一段文本转义为指针段（~ → ~0，/ → ~1）。</summary>
        /// <param name="token">原始段。</param>
        /// <returns>转义结果。</returns>
        [[nodiscard]] static String Escape(const String& token)
        {
            std::string result;
            for (SizeType i = 0; i < token.Length(); ++i)
            {
                const char character = token.Data()[i];
                if (character == '~') { result += "~0"; }
                else if (character == '/') { result += "~1"; }
                else { result.push_back(character); }
            }
            return JsonPointerDetail::ToXclString(result);
        }

        /// <summary>由段序列构造指针。</summary>
        /// <param name="tokens">段序列。</param>
        /// <returns>指针文本。</returns>
        [[nodiscard]] static String Build(const Collections::List<String>& tokens)
        {
            std::string result;
            for (SizeType i = 0; i < tokens.Count(); ++i)
            {
                result.push_back('/');
                const String escaped = Escape(tokens[i]);
                result.append(escaped.Data(), escaped.Length());
            }
            return JsonPointerDetail::ToXclString(result);
        }

        /// <summary>解析指针并返回节点。</summary>
        /// <param name="root">根节点。</param>
        /// <param name="pointer">指针文本。</param>
        /// <param name="node">结果输出。</param>
        /// <returns>路径存在时 true。</returns>
        [[nodiscard]] static bool TryResolve(const JsonNode& root, const String& pointer,
                                             const JsonNode*& node)
        {
            std::vector<std::string> tokens;
            if (!JsonPointerDetail::Tokenize(pointer, tokens)) { return false; }
            return JsonPointerDetail::Resolve(root, tokens, node);
        }

        /// <summary>解析指针并返回可修改节点。</summary>
        /// <param name="root">根节点。</param>
        /// <param name="pointer">指针文本。</param>
        /// <param name="node">结果输出。</param>
        /// <returns>路径存在时 true。</returns>
        [[nodiscard]] static bool TryResolve(JsonNode& root, const String& pointer,
                                             JsonNode*& node)
        {
            const JsonNode* resolved = nullptr;
            if (!TryResolve(static_cast<const JsonNode&>(root), pointer, resolved))
            {
                return false;
            }
            node = const_cast<JsonNode*>(resolved);
            return true;
        }
    };

    /// <summary>RFC 6902 JSON Patch。</summary>
    class JsonPatch final
    {
    private:
        /// <summary>一条已解析的操作。</summary>
        struct Operation
        {
            /// <summary>操作名。</summary>
            std::string Op;
            /// <summary>路径分词。</summary>
            std::vector<std::string> Path;
            /// <summary>来源分词（move/copy）。</summary>
            std::vector<std::string> From;
            /// <summary>值（add/replace/test）。</summary>
            JsonNodePtr Value;
            /// <summary>是否有值。</summary>
            bool HasValue = false;
            /// <summary>是否有来源。</summary>
            bool HasFrom = false;
        };

        /// <summary>取字符串成员。</summary>
        /// <param name="object">对象。</param>
        /// <param name="name">成员名。</param>
        /// <param name="value">值输出。</param>
        /// <returns>存在且为字符串时 true。</returns>
        [[nodiscard]] static bool GetString(const JsonObject& object, const char* name,
                                            String& value)
        {
            const JsonNode* node = object.TryGetProperty(String(name));
            if (node == nullptr || !node->IsString()) { return false; }
            value = node->ToValue().AsString();
            return true;
        }

        /// <summary>在父节点上执行 add。</summary>
        /// <param name="root">根节点。</param>
        /// <param name="tokens">路径分词。</param>
        /// <param name="value">待插入值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功时 true。</returns>
        static bool AddAt(JsonNode& root, const std::vector<std::string>& tokens,
                          JsonNodePtr value, String& error)
        {
            if (tokens.empty())
            {
                error = String("cannot add at document root");
                return false;
            }
            JsonNode* parent = nullptr;
            if (!JsonPointerDetail::ResolveParent(root, tokens, parent))
            {
                error = String("parent path does not exist");
                return false;
            }
            const std::string& last = tokens.back();
            if (parent->IsObject())
            {
                parent->AsObject().Set(JsonPointerDetail::ToXclString(last),
                                       std::move(value));
                return true;
            }
            if (parent->IsArray())
            {
                JsonArray& array = parent->AsArray();
                if (last == "-")
                {
                    array.Add(std::move(value));
                    return true;
                }
                SizeType index = 0;
                if (!JsonPointerDetail::ParseIndex(last, index) || index > array.Count())
                {
                    error = String("array index out of range");
                    return false;
                }
                array.Insert(index, std::move(value));
                return true;
            }
            error = String("parent is neither object nor array");
            return false;
        }

        /// <summary>从父节点上执行 remove。</summary>
        /// <param name="root">根节点。</param>
        /// <param name="tokens">路径分词。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功时 true。</returns>
        static bool RemoveAt(JsonNode& root, const std::vector<std::string>& tokens,
                             String& error)
        {
            if (tokens.empty())
            {
                error = String("cannot remove document root");
                return false;
            }
            JsonNode* parent = nullptr;
            if (!JsonPointerDetail::ResolveParent(root, tokens, parent))
            {
                error = String("parent path does not exist");
                return false;
            }
            const std::string& last = tokens.back();
            if (parent->IsObject())
            {
                if (!parent->AsObject().Remove(JsonPointerDetail::ToXclString(last)))
                {
                    error = String("member does not exist");
                    return false;
                }
                return true;
            }
            if (parent->IsArray())
            {
                SizeType index = 0;
                if (!JsonPointerDetail::ParseIndex(last, index) ||
                    index >= parent->AsArray().Count())
                {
                    error = String("array index out of range");
                    return false;
                }
                parent->AsArray().RemoveAt(index);
                return true;
            }
            error = String("parent is neither object nor array");
            return false;
        }

        /// <summary>执行单条操作。</summary>
        /// <param name="working">工作文档。</param>
        /// <param name="operation">操作。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功时 true。</returns>
        static bool ApplyOne(JsonNodePtr& working, const Operation& operation, String& error)
        {
            if (operation.Op == "add")
            {
                if (operation.Path.empty())
                {
                    working.Reset(operation.Value.Get()->DeepClone().Release());
                    return true;
                }
                return AddAt(*working.Get(), operation.Path,
                             operation.Value->DeepClone(), error);
            }
            if (operation.Op == "remove")
            {
                return RemoveAt(*working.Get(), operation.Path, error);
            }
            if (operation.Op == "replace")
            {
                if (operation.Path.empty())
                {
                    working.Reset(operation.Value.Get()->DeepClone().Release());
                    return true;
                }
                const JsonNode* target = nullptr;
                if (!JsonPointerDetail::Resolve(*working.Get(), operation.Path, target))
                {
                    error = String("replace target does not exist");
                    return false;
                }
                if (!RemoveAt(*working.Get(), operation.Path, error)) { return false; }
                return AddAt(*working.Get(), operation.Path,
                             operation.Value.Get()->DeepClone(), error);
            }
            if (operation.Op == "copy" || operation.Op == "move")
            {
                const JsonNode* source = nullptr;
                if (!JsonPointerDetail::Resolve(*working.Get(), operation.From, source))
                {
                    error = String("source path does not exist");
                    return false;
                }
                JsonNodePtr clone = source->DeepClone();
                if (operation.Op == "move")
                {
                    if (operation.From == operation.Path) { return true; }
                    if (operation.From.size() < operation.Path.size() &&
                        std::equal(operation.From.begin(), operation.From.end(),
                                   operation.Path.begin()))
                    {
                        error = String("cannot move a value into its own child");
                        return false;
                    }
                    if (!RemoveAt(*working.Get(), operation.From, error)) { return false; }
                }
                if (operation.Path.empty())
                {
                    working.Reset(clone.Release());
                    return true;
                }
                return AddAt(*working.Get(), operation.Path, std::move(clone), error);
            }
            if (operation.Op == "test")
            {
                const JsonNode* target = nullptr;
                if (!JsonPointerDetail::Resolve(*working.Get(), operation.Path, target))
                {
                    error = String("test target does not exist");
                    return false;
                }
                if (!JsonPointerDetail::DeepEqual(*target, *operation.Value.Get()))
                {
                    error = String("test failed: values differ");
                    return false;
                }
                return true;
            }
            error = String("unknown patch operation");
            return false;
        }

        /// <summary>解析一条操作。</summary>
        /// <param name="node">操作节点。</param>
        /// <param name="operation">操作输出。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>成功时 true。</returns>
        static bool ParseOperation(const JsonNode& node, Operation& operation,
                                   String& error)
        {
            if (!node.IsObject())
            {
                error = String("patch operation must be an object");
                return false;
            }
            const JsonObject& object = node.AsObject();
            String op;
            String path;
            if (!GetString(object, "op", op) || !GetString(object, "path", path))
            {
                error = String("operation needs string 'op' and 'path'");
                return false;
            }
            const String opText = op;
            if (opText != String("add") && opText != String("remove") &&
                opText != String("replace") && opText != String("move") &&
                opText != String("copy") && opText != String("test"))
            {
                error = String("unknown patch operation");
                return false;
            }
            operation.Op.assign(opText.Data(), opText.Length());
            if (!JsonPointerDetail::Tokenize(path, operation.Path))
            {
                error = String("invalid JSON pointer");
                return false;
            }
            if (opText == String("add") || opText == String("replace") ||
                opText == String("test"))
            {
                const JsonNode* value = object.TryGetProperty(String("value"));
                if (value == nullptr)
                {
                    error = String("operation requires 'value'");
                    return false;
                }
                operation.Value = value->DeepClone();
                operation.HasValue = true;
            }
            if (opText == String("move") || opText == String("copy"))
            {
                String from;
                if (!GetString(object, "from", from))
                {
                    error = String("operation requires string 'from'");
                    return false;
                }
                if (!JsonPointerDetail::Tokenize(from, operation.From))
                {
                    error = String("invalid 'from' pointer");
                    return false;
                }
                operation.HasFrom = true;
            }
            return true;
        }

    public:
        /// <summary>把 JSON Patch 应用到文档（原子操作）。</summary>
        /// <param name="document">原文档（移入）；失败时原样返回。</param>
        /// <param name="patch">Patch 文档（必须是数组）。</param>
        /// <returns>应用结果。</returns>
        [[nodiscard]] static JsonPatchResult Apply(JsonNodePtr document,
                                                   const JsonNode& patch)
        {
            JsonPatchResult result;
            if (!document)
            {
                result.Error = String("document is null");
                return result;
            }
            if (!patch.IsArray())
            {
                result.Document = std::move(document);
                result.Error = String("patch document must be an array");
                return result;
            }
            JsonNodePtr working = document->DeepClone();
            const JsonArray& operations = patch.AsArray();
            for (SizeType i = 0; i < operations.Count(); ++i)
            {
                Operation operation;
                String error;
                if (!ParseOperation(*operations.Items()[i].Get(), operation, error))
                {
                    result.Document = std::move(document);
                    result.Error = error;
                    return result;
                }
                if (!ApplyOne(working, operation, error))
                {
                    result.Document = std::move(document);
                    result.Error = error;
                    return result;
                }
            }
            result.Document = std::move(working);
            result.Success = true;
            return result;
        }
    };
}
