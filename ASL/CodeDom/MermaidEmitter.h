#pragma once

// ============================================================================
//  ASL/CodeDom/MermaidEmitter.h
//  Mermaid 文本图生成 —— 流程图（flowchart）与类图（classDiagram）
//
//  生成规则
//  --------------------------------------------------------------------------
//  * 可选标题输出为 <c>%% 标题</c> 注释行；
//  * 流程图：节点输出 <c>id["label"]</c>（无标签仅 id），标签中双引号转义为
//    <c>#quot;</c>；实线边 <c>from --&gt; to</c>、虚线边 <c>from -.-&gt; to</c>，
//    带标签时写作 <c>--&gt;|label|</c> / <c>-.->|label|</c>；
//  * 类图：成员每行缩进 3 层输出，空成员类写作 <c>class Name</c>；
//    关系 kind 支持 association(&gt;--&gt;)、inherits(To &lt;|-- From)、
//    composition(From *-- To)、aggregation(From o-- To)。
//
//  失败语义
//  --------------------------------------------------------------------------
//  标识符非法、节点/类重名、边或关系引用了未定义节点、关系 kind 未知时返回
//  false，输出保持不变。
// ============================================================================

#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>流程图节点描述。</summary>
    struct MermaidNode final
    {
        /// <summary>节点标识（合法标识符，全图唯一）。</summary>
        String Id;
        /// <summary>节点显示标签；为空时仅输出标识。</summary>
        String Label;
    };

    /// <summary>流程图边描述。</summary>
    struct MermaidEdge final
    {
        /// <summary>起点节点标识。</summary>
        String From;
        /// <summary>终点节点标识。</summary>
        String To;
        /// <summary>边标签；为空则不带标签。</summary>
        String Label;
        /// <summary>是否为虚线边。</summary>
        bool Dashed = false;
    };

    /// <summary>类图成员/类描述。</summary>
    struct MermaidClass final
    {
        /// <summary>类名（合法标识符，全图唯一）。</summary>
        String Name;
        /// <summary>成员行文本（如 "+int id"）。</summary>
        Collections::List<String> Members;
    };

    /// <summary>类图关系描述。</summary>
    struct MermaidRelation final
    {
        /// <summary>起点类名。</summary>
        String From;
        /// <summary>终点类名。</summary>
        String To;
        /// <summary>关系标签；为空则不带标签。</summary>
        String Label;
        /// <summary>关系类型：association / inherits / composition / aggregation。</summary>
        String Kind = String("association");
    };

    /// <summary>Mermaid 文本图生成器。</summary>
    class MermaidEmitter final
    {
    public:
        /// <summary>生成 Mermaid 流程图。</summary>
        /// <param name="title">图标题；为空不输出注释行。</param>
        /// <param name="nodes">节点列表。</param>
        /// <param name="edges">边列表。</param>
        /// <param name="output">输出：Mermaid 文本；失败时保持不变。</param>
        /// <param name="error">可选错误消息输出。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Flowchart(const String& title,
                                            const Collections::List<MermaidNode>& nodes,
                                            const Collections::List<MermaidEdge>& edges,
                                            String& output, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            for (SizeType i = 0; i < nodes.Count(); ++i)
            {
                if (!IsValidIdentifier(StringView(nodes[i].Id)))
                {
                    return Fail(error, "invalid node id: ", nodes[i].Id);
                }
                for (SizeType j = 0; j < i; ++j)
                {
                    if (nodes[j].Id == nodes[i].Id)
                    {
                        return Fail(error, "duplicate node: ", nodes[i].Id);
                    }
                }
            }
            for (SizeType i = 0; i < edges.Count(); ++i)
            {
                if (IndexOfNode(nodes, edges[i].From) == InvalidIndex)
                {
                    return Fail(error, "unknown edge source: ", edges[i].From);
                }
                if (IndexOfNode(nodes, edges[i].To) == InvalidIndex)
                {
                    return Fail(error, "unknown edge target: ", edges[i].To);
                }
            }
            String text;
            if (!title.IsEmpty())
            {
                text.Append(String("%% "));
                text.Append(title);
                text.PushBack('\n');
            }
            text.Append(String("flowchart TD\n"));
            for (SizeType i = 0; i < nodes.Count(); ++i)
            {
                text.Append(String("  "));
                text.Append(nodes[i].Id);
                if (!nodes[i].Label.IsEmpty())
                {
                    text.Append(String("[\""));
                    text.Append(EscapeLabel(nodes[i].Label));
                    text.Append(String("\"]"));
                }
                text.PushBack('\n');
            }
            for (SizeType i = 0; i < edges.Count(); ++i)
            {
                const MermaidEdge& edge = edges[i];
                text.Append(String("  "));
                text.Append(edge.From);
                text.Append(edge.Dashed ? String(" -.->") : String(" -->"));
                if (!edge.Label.IsEmpty())
                {
                    text.PushBack('|');
                    text.Append(EscapeLabel(edge.Label));
                    text.PushBack('|');
                }
                text.PushBack(' ');
                text.Append(edge.To);
                text.PushBack('\n');
            }
            output = std::move(text);
            return true;
        }

        /// <summary>生成 Mermaid 类图。</summary>
        /// <param name="title">图标题；为空不输出注释行。</param>
        /// <param name="classes">类列表。</param>
        /// <param name="relations">关系列表。</param>
        /// <param name="output">输出：Mermaid 文本；失败时保持不变。</param>
        /// <param name="error">可选错误消息输出。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool ClassDiagram(const String& title,
                                               const Collections::List<MermaidClass>& classes,
                                               const Collections::List<MermaidRelation>& relations,
                                               String& output, String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            for (SizeType i = 0; i < classes.Count(); ++i)
            {
                if (!IsValidIdentifier(StringView(classes[i].Name)))
                {
                    return Fail(error, "invalid class name: ", classes[i].Name);
                }
                for (SizeType j = 0; j < i; ++j)
                {
                    if (classes[j].Name == classes[i].Name)
                    {
                        return Fail(error, "duplicate class: ", classes[i].Name);
                    }
                }
            }
            for (SizeType i = 0; i < relations.Count(); ++i)
            {
                const MermaidRelation& relation = relations[i];
                if (IndexOfClass(classes, relation.From) == InvalidIndex)
                {
                    return Fail(error, "unknown relation source: ", relation.From);
                }
                if (IndexOfClass(classes, relation.To) == InvalidIndex)
                {
                    return Fail(error, "unknown relation target: ", relation.To);
                }
                if (relation.Kind != String("association") &&
                    relation.Kind != String("inherits") &&
                    relation.Kind != String("composition") &&
                    relation.Kind != String("aggregation"))
                {
                    return Fail(error, "invalid relation kind: ", relation.Kind);
                }
            }
            String text;
            if (!title.IsEmpty())
            {
                text.Append(String("%% "));
                text.Append(title);
                text.PushBack('\n');
            }
            text.Append(String("classDiagram\n"));
            for (SizeType i = 0; i < classes.Count(); ++i)
            {
                const MermaidClass& item = classes[i];
                if (item.Members.IsEmpty())
                {
                    text.Append(String("  class "));
                    text.Append(item.Name);
                    text.PushBack('\n');
                    continue;
                }
                text.Append(String("  class "));
                text.Append(item.Name);
                text.Append(String(" {\n"));
                for (SizeType k = 0; k < item.Members.Count(); ++k)
                {
                    text.Append(String("    "));
                    text.Append(item.Members[k]);
                    text.PushBack('\n');
                }
                text.Append(String("  }\n"));
            }
            for (SizeType i = 0; i < relations.Count(); ++i)
            {
                const MermaidRelation& relation = relations[i];
                text.Append(String("  "));
                const bool inherits = relation.Kind == String("inherits");
                text.Append(inherits ? relation.To : relation.From);
                if (relation.Kind == String("inherits")) { text.Append(String(" <|-- ")); }
                else if (relation.Kind == String("composition")) { text.Append(String(" *-- ")); }
                else if (relation.Kind == String("aggregation")) { text.Append(String(" o-- ")); }
                else { text.Append(String(" --> ")); }
                text.Append(inherits ? relation.From : relation.To);
                if (!relation.Label.IsEmpty())
                {
                    text.Append(String(" : "));
                    text.Append(relation.Label);
                }
                text.PushBack('\n');
            }
            output = std::move(text);
            return true;
        }

        /// <summary>判断是否为合法 Mermaid 标识符。</summary>
        /// <param name="name">标识符文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValidIdentifier(StringView name) noexcept
        {
            if (name.IsEmpty()) { return false; }
            const SizeType nameLength = name.Length();
            for (SizeType i = 0; i < nameLength; ++i)
            {
                const char ch = name[i];
                const bool alpha = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_';
                const bool digit = ch >= '0' && ch <= '9';
                if (i == 0 ? !alpha : !(alpha || digit)) { return false; }
            }
            return true;
        }

    private:
        /// <summary>转义节点/边标签中的双引号与换行。</summary>
        /// <param name="label">原始标签。</param>
        /// <returns>转义后标签。</returns>
        [[nodiscard]] static String EscapeLabel(const String& label)
        {
            String output;
            const SizeType labelLength = label.Length();
            for (SizeType i = 0; i < labelLength; ++i)
            {
                const char ch = label[i];
                if (ch == '"') { output.Append(String("#quot;")); }
                else if (ch == '\n' || ch == '\r') { output.PushBack(' '); }
                else { output.PushBack(ch); }
            }
            return output;
        }

        /// <summary>查找节点下标。</summary>
        /// <param name="nodes">节点列表。</param>
        /// <param name="id">节点标识。</param>
        /// <returns>命中的下标；未找到返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType IndexOfNode(const Collections::List<MermaidNode>& nodes,
                                                  const String& id) noexcept
        {
            for (SizeType i = 0; i < nodes.Count(); ++i)
            {
                if (nodes[i].Id == id) { return i; }
            }
            return InvalidIndex;
        }

        /// <summary>查找类下标。</summary>
        /// <param name="classes">类列表。</param>
        /// <param name="name">类名。</param>
        /// <returns>命中的下标；未找到返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType IndexOfClass(const Collections::List<MermaidClass>& classes,
                                                   const String& name) noexcept
        {
            for (SizeType i = 0; i < classes.Count(); ++i)
            {
                if (classes[i].Name == name) { return i; }
            }
            return InvalidIndex;
        }

        /// <summary>写入错误消息并返回 false。</summary>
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
