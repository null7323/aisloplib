#pragma once

/// <summary>
/// ASL/Data/PropertyGraph.h —— 带属性的有向图（header-only）。
///
/// 用节点表 + 边表描述一张图：节点与边各自持有 UInt64 标识和一个任意
/// JsonValue 属性包；边还记录两端节点标识与一个字符串类别（Kind）。
/// 节点 Id 在节点表内唯一，边 Id 在边表内唯一；AddEdge 要求两端节点均已存在。
///
/// 设计约定：
///   1. Neighbors 把边视为无向邻接来查询——既看 from→to，也看 to→from；
///      kind 非空时只保留类别匹配的边。自环只计入一次。
///   2. ToJson 输出 {"nodes":[...],"edges":[...]}，UInt64 走无符号整数路径，
///      不会经过 double 而丢精度。
///   3. TryFromJson 严格校验结构，并先把结果解析到临时对象；任何一步失败
///      都返回 false 且完全不触碰自身，保证"坏 JSON 不脏写"。
///
/// 仅依赖 Core/Types.h、String.h、Collections/List.h 与 Serialization/Json.h。
/// </summary>

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Serialization/Json.h"

#include <utility>

namespace ASL::Data
{
    /// <summary>
    /// 属性图：节点表、边表及其增删、邻接查询与 JSON 往返。
    /// 不持有任何外部资源，拷贝即得到独立的图副本。
    /// </summary>
    struct PropertyGraph final
    {
        /// <summary>图节点：唯一 Id 与任意属性包。</summary>
        struct Node final
        {
            /// <summary>节点标识。</summary>
            UInt64 Id = 0;
            /// <summary>节点属性包（可为任意 JsonValue）。</summary>
            Serialization::JsonValue Properties;
        };

        /// <summary>图边：唯一 Id、两端节点标识、类别与任意属性包。</summary>
        struct Edge final
        {
            /// <summary>边标识。</summary>
            UInt64 Id = 0;
            /// <summary>起点节点标识。</summary>
            UInt64 From = 0;
            /// <summary>终点节点标识。</summary>
            UInt64 To = 0;
            /// <summary>边类别（可用于邻接过滤）。</summary>
            String Kind;
            /// <summary>边属性包（可为任意 JsonValue）。</summary>
            Serialization::JsonValue Properties;
        };

        /// <summary>节点表（节点 Id 唯一）。</summary>
        Collections::List<Node> Nodes;
        /// <summary>边表（边 Id 唯一）。</summary>
        Collections::List<Edge> Edges;

        /// <summary>
        /// 新增节点。若节点表中已存在相同 Id 则返回 false，不改动图。
        /// </summary>
        /// <param name="id">节点标识。</param>
        /// <param name="properties">节点属性包。</param>
        /// <returns>成功为 true；Id 重复为 false。</returns>
        [[nodiscard]] bool AddNode(UInt64 id, const Serialization::JsonValue& properties)
        {
            for (SizeType index = 0; index < Nodes.Count(); ++index)
            {
                if (Nodes[index].Id == id)
                {
                    return false;
                }
            }

            Node node;
            node.Id = id;
            node.Properties = properties;
            Nodes.PushBack(std::move(node));
            return true;
        }

        /// <summary>
        /// 新增边。边 Id 必须唯一，且起点、终点两个节点都必须已存在；
        /// 任一条件不满足则返回 false，不改动图。
        /// </summary>
        /// <param name="id">边标识。</param>
        /// <param name="from">起点节点标识。</param>
        /// <param name="to">终点节点标识。</param>
        /// <param name="kind">边类别。</param>
        /// <param name="properties">边属性包。</param>
        /// <returns>成功为 true；Id 重复或端点不存在为 false。</returns>
        [[nodiscard]] bool AddEdge(UInt64 id, UInt64 from, UInt64 to, StringView kind,
                                   const Serialization::JsonValue& properties)
        {
            for (SizeType index = 0; index < Edges.Count(); ++index)
            {
                if (Edges[index].Id == id)
                {
                    return false;
                }
            }
            if (!HasNode(from) || !HasNode(to))
            {
                return false;
            }

            Edge edge;
            edge.Id = id;
            edge.From = from;
            edge.To = to;
            edge.Kind = String(kind);
            edge.Properties = properties;
            Edges.PushBack(std::move(edge));
            return true;
        }

        /// <summary>
        /// 查询节点的邻居：同时考虑 from→to 与 to→from 两个方向。
        /// kind 非空时仅保留类别匹配的边；自环只计入一次。
        /// 不存在的节点返回空列表。
        /// </summary>
        /// <param name="id">中心节点标识。</param>
        /// <param name="kind">要过滤的类别；空串表示不过滤。</param>
        /// <returns>邻居标识列表。</returns>
        [[nodiscard]] Collections::List<UInt64> Neighbors(UInt64 id,
                                                           StringView kind = StringView()) const
        {
            Collections::List<UInt64> result;
            const bool filterByKind = !kind.IsEmpty();
            const SizeType EdgesCount = Edges.Count();
            for (SizeType index = 0; index < EdgesCount; ++index)
            {
                const Edge& edge = Edges[index];
                if (filterByKind && !(edge.Kind.View() == kind))
                {
                    continue;
                }
                if (edge.From == id)
                {
                    result.PushBack(edge.To);
                }
                else if (edge.To == id)
                {
                    result.PushBack(edge.From);
                }
            }
            return result;
        }

        /// <summary>
        /// 导出为 {"nodes":[...],"edges":[...]}。每个节点形如
        /// {"id":...,"properties":...}，每条边形如
        /// {"id":...,"from":...,"to":...,"kind":...,"properties":...}。
        /// </summary>
        /// <returns>快照 JSON（对象）。</returns>
        [[nodiscard]] Serialization::JsonValue ToJson() const
        {
            Serialization::JsonValue root = Serialization::JsonValue::MakeObject();

            Serialization::JsonValue nodesJson = Serialization::JsonValue::MakeArray();
            const SizeType NodesCount = Nodes.Count();
            for (SizeType index = 0; index < NodesCount; ++index)
            {
                const Node& node = Nodes[index];
                Serialization::JsonValue entry = Serialization::JsonValue::MakeObject();
                entry.Set("id", Serialization::JsonValue(node.Id));
                entry.Set("properties", node.Properties);
                nodesJson.Add(entry);
            }
            root.Set("nodes", nodesJson);

            Serialization::JsonValue edgesJson = Serialization::JsonValue::MakeArray();
            const SizeType EdgesCount = Edges.Count();
            for (SizeType index = 0; index < EdgesCount; ++index)
            {
                const Edge& edge = Edges[index];
                Serialization::JsonValue entry = Serialization::JsonValue::MakeObject();
                entry.Set("id", Serialization::JsonValue(edge.Id));
                entry.Set("from", Serialization::JsonValue(edge.From));
                entry.Set("to", Serialization::JsonValue(edge.To));
                entry.Set("kind", Serialization::JsonValue(edge.Kind));
                entry.Set("properties", edge.Properties);
                edgesJson.Add(entry);
            }
            root.Set("edges", edgesJson);

            return root;
        }

        /// <summary>
        /// 从 ToJson 生成的快照恢复。严格校验：根必须是对象，nodes/edges 必须是
        /// 数组；节点须含无符号整数 id 与 properties；边须含无符号整数 id/from/to、
        /// 字符串 kind 与 properties；Id 唯一性与端点存在性同样校验。
        /// 先全部解析到临时对象，成功后才写回自身；任何失败都不改动自身。
        /// </summary>
        /// <param name="json">快照 JSON。</param>
        /// <returns>成功为 true，否则为 false。</returns>
        [[nodiscard]] bool TryFromJson(const Serialization::JsonValue& json)
        {
            if (!json.IsObject())
            {
                return false;
            }

            const Serialization::JsonValue* nodesJson = json.Find("nodes");
            const Serialization::JsonValue* edgesJson = json.Find("edges");
            if (nodesJson == nullptr || !nodesJson->IsArray() ||
                edgesJson == nullptr || !edgesJson->IsArray())
            {
                return false;
            }

            /// <summary>严格读取一个非负整数（UInt64）。</summary>
            const auto readId = [](const Serialization::JsonValue& value, UInt64& output) -> bool
            {
                if (!value.IsNumber() || !value.IsIntegerValue())
                {
                    return false;
                }
                if (!value.IsUnsignedValue() && value.AsInteger() < 0)
                {
                    return false;
                }
                output = value.AsUnsignedInteger();
                return true;
            };

            PropertyGraph parsed;

            for (SizeType index = 0; index < nodesJson->Count(); ++index)
            {
                const Serialization::JsonValue& entry = (*nodesJson)[index];
                if (!entry.IsObject())
                {
                    return false;
                }
                const Serialization::JsonValue* idJson = entry.Find("id");
                const Serialization::JsonValue* propertiesJson = entry.Find("properties");
                UInt64 id = 0;
                if (idJson == nullptr || propertiesJson == nullptr || !readId(*idJson, id))
                {
                    return false;
                }

                Node node;
                node.Id = id;
                node.Properties = *propertiesJson;
                if (!parsed.AddNode(node.Id, node.Properties))
                {
                    return false;
                }
            }

            for (SizeType index = 0; index < edgesJson->Count(); ++index)
            {
                const Serialization::JsonValue& entry = (*edgesJson)[index];
                if (!entry.IsObject())
                {
                    return false;
                }
                const Serialization::JsonValue* idJson = entry.Find("id");
                const Serialization::JsonValue* fromJson = entry.Find("from");
                const Serialization::JsonValue* toJson = entry.Find("to");
                const Serialization::JsonValue* kindJson = entry.Find("kind");
                const Serialization::JsonValue* propertiesJson = entry.Find("properties");
                UInt64 id = 0;
                UInt64 from = 0;
                UInt64 to = 0;
                if (idJson == nullptr || fromJson == nullptr || toJson == nullptr ||
                    kindJson == nullptr || propertiesJson == nullptr ||
                    !readId(*idJson, id) || !readId(*fromJson, from) || !readId(*toJson, to) ||
                    !kindJson->IsString())
                {
                    return false;
                }

                if (!parsed.AddEdge(id, from, to, kindJson->StringValue().View(), *propertiesJson))
                {
                    return false;
                }
            }

            Nodes.Swap(parsed.Nodes);
            Edges.Swap(parsed.Edges);
            return true;
        }

    private:
        /// <summary>判断节点标识是否已存在。</summary>
        /// <param name="id">节点标识。</param>
        /// <returns>存在为 true。</returns>
        [[nodiscard]] bool HasNode(UInt64 id) const noexcept
        {
            const SizeType NodesCount = Nodes.Count();
            for (SizeType index = 0; index < NodesCount; ++index)
            {
                if (Nodes[index].Id == id)
                {
                    return true;
                }
            }
            return false;
        }
    };
}
