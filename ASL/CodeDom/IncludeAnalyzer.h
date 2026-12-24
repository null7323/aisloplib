#pragma once

// ============================================================================
//  ASL/CodeDom/IncludeAnalyzer.h
//  包含依赖分析：解析 #include / 计数 / 查环 / 拓扑排序 / 传递闭包
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  代码生成器与构建工具需要知道"头文件之间的依赖顺序"，例如生成合并头、
//  计算最小重编译集合、检测循环包含。本模块只做文本级分析，不需要完整预处理，
//  因此对任意源码都能给出确定结果。
//
//  规则
//  * 只识别行首（可含前导空白）的 #include，取 "..." 或 <...> 内的路径；
//  * 尖括号包含一律视为外部依赖，不进入图；引号包含只有目标已登记为源
//    文件时才形成边；
//  * 拓扑序为"被包含者先于包含者"，按路径字符串升序打破平局；
//  * 查环与闭包都基于同一张图，结果一致。
//
//  边界
//  --------------------------------------------------------------------------
//  同名源文件重复添加返回 false；未登记的源/目标查询返回 0 / false；
//  有环时拓扑排序返回 false 且不改写输出。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <algorithm>
#include <map>
#include <set>
#include <vector>

namespace ASL::CodeDom
{
    /// <summary>一条 include 记录。</summary>
    struct IncludeRecord final
    {
        /// <summary>包含方路径。</summary>
        String Source;
        /// <summary>被包含路径（原文）。</summary>
        String Target;
        /// <summary>true 表示引号形式（本地依赖）。</summary>
        bool Quoted = false;
    };

    /// <summary>头文件包含依赖图。</summary>
    class IncludeAnalyzer final
    {
    private:
        /// <summary>已登记源文件（保持添加顺序）。</summary>
        std::vector<String> sources_;
        /// <summary>全部 include 记录。</summary>
        std::vector<IncludeRecord> includes_;

        /// <summary>构造图：源 -> 本地依赖集合。</summary>
        [[nodiscard]] std::map<String, std::set<String>> BuildGraph() const
        {
            std::map<String, std::set<String>> graph;
            for (const String& source : sources_) { graph.emplace(source, std::set<String>()); }
            for (const IncludeRecord& record : includes_)
            {
                if (!record.Quoted) { continue; }
                const auto found = graph.find(record.Target);
                if (found != graph.end()) { graph[record.Source].insert(record.Target); }
            }
            return graph;
        }

        /// <summary>判断 path 是否已登记。</summary>
        [[nodiscard]] bool Known(StringView path) const noexcept
        {
            for (const String& source : sources_)
            {
                if (source == path) { return true; }
            }
            return false;
        }

    public:
        /// <summary>构造 <c>IncludeAnalyzer</c>：按参数初始化实例。</summary>
        IncludeAnalyzer() = default;

        /// <summary>登记一个源文件并解析其 include。</summary>
        /// <param name="path">源文件路径。</param>
        /// <param name="content">源码文本。</param>
        /// <returns>路径未登记过时返回 true。</returns>
        bool AddSource(StringView path, StringView content)
        {
            if (path.Length() == 0 || Known(path)) { return false; }
            const String key(path.Data(), path.Length());
            sources_.push_back(key);
            SizeType cursor = 0;
            const SizeType contentLength = content.Length();
            while (cursor < contentLength)
            {
                SizeType end = cursor;
                while (end < content.Length() && content[end] != '\n') { ++end; }
                SizeType begin = cursor;
                while (begin < end && (content[begin] == ' ' || content[begin] == '\t'))
                {
                    ++begin;
                }
                const StringView line = content.SubView(begin, end - begin);
                if (line.Length() >= 8)
                {
                    bool isInclude = true;
                    for (SizeType i = 0; i < 8; ++i)
                    {
                        if (line[i] != "#include"[i]) { isInclude = false; break; }
                    }
                    if (isInclude)
                    {
                        SizeType position = 8;
                        while (position < line.Length()
                               && (line[position] == ' ' || line[position] == '\t'))
                        {
                            ++position;
                        }
                        if (position < line.Length()
                            && (line[position] == '"' || line[position] == '<'))
                        {
                            const char opening = line[position];
                            const char closing = (opening == '"') ? '"' : '>';
                            ++position;
                            const SizeType valueStart = position;
                            while (position < line.Length() && line[position] != closing)
                            {
                                ++position;
                            }
                            if (position < line.Length())
                            {
                                IncludeRecord record;
                                record.Source = key;
                                record.Target = String(line.Data() + valueStart,
                                                       position - valueStart);
                                record.Quoted = (opening == '"');
                                includes_.push_back(std::move(record));
                            }
                        }
                    }
                }
                cursor = (end < content.Length()) ? (end + 1) : end;
            }
            return true;
        }

        /// <summary>源文件数。</summary>
        [[nodiscard]] SizeType SourceCount() const noexcept { return sources_.size(); }

        /// <summary>解析到的 include 总数（含外部）。</summary>
        [[nodiscard]] SizeType IncludeCount() const noexcept { return includes_.size(); }

        /// <summary>source 是否直接包含 target（原文匹配）。</summary>
        [[nodiscard]] bool HasInclude(StringView source, StringView target) const noexcept
        {
            for (const IncludeRecord& record : includes_)
            {
                if (record.Source == source && record.Target == target) { return true; }
            }
            return false;
        }

        /// <summary>依赖图中是否存在环。</summary>
        [[nodiscard]] bool HasCycle() const
        {
            const auto graph = BuildGraph();
            std::map<String, int> color;
            for (const auto& pair : graph) { color.emplace(pair.first, 0); }
            bool found = false;
            for (const auto& pair : graph)
            {
                if (color[pair.first] != 0) { continue; }
                // 迭代式 DFS，避免深链递归
                std::vector<std::pair<String, SizeType>> stack;
                stack.push_back(std::make_pair(pair.first, static_cast<SizeType>(0)));
                color[pair.first] = 1;
                while (!stack.empty() && !found)
                {
                    String& current = stack.back().first;
                    const auto adjacency = graph.find(current);
                    const std::set<String>& next = adjacency->second;
                    SizeType& index = stack.back().second;
                    if (index >= next.size())
                    {
                        color[current] = 2;
                        stack.pop_back();
                        continue;
                    }
                    const String target = *std::next(next.begin(), static_cast<Int64>(index));
                    ++index;
                    if (color[target] == 1) { found = true; break; }
                    if (color[target] == 0)
                    {
                        color[target] = 1;
                        stack.push_back(std::make_pair(target, static_cast<SizeType>(0)));
                    }
                }
                if (found) { break; }
            }
            return found;
        }

        /// <summary>依赖优先的拓扑序；有环返回 false。</summary>
        [[nodiscard]] bool BuildTopologicalOrder(std::vector<String>& output) const
        {
            const auto graph = BuildGraph();
            // 图中边为"包含者 -> 被包含者"，拓扑序要求依赖先输出，
            // 因此这里使用反向图做 Kahn：被包含者排在包含者之前。
            std::map<String, std::set<String>> reversed;
            for (const auto& pair : graph) { reversed.emplace(pair.first, std::set<String>()); }
            for (const auto& pair : graph)
            {
                for (const String& target : pair.second) { reversed[target].insert(pair.first); }
            }
            std::map<String, SizeType> indegree;
            for (const auto& pair : reversed) { indegree.emplace(pair.first, 0); }
            for (const auto& pair : reversed)
            {
                for (const String& dependent : pair.second) { ++indegree[dependent]; }
            }
            std::set<String> ready;
            for (const auto& pair : indegree)
            {
                if (pair.second == 0) { ready.insert(pair.first); }
            }
            std::vector<String> ordered;
            ordered.reserve(graph.size());
            while (!ready.empty())
            {
                const String current = *ready.begin();
                ready.erase(ready.begin());
                ordered.push_back(current);
                for (const String& dependent : reversed.at(current))
                {
                    --indegree[dependent];
                    if (indegree[dependent] == 0) { ready.insert(dependent); }
                }
            }
            if (ordered.size() != graph.size()) { return false; }
            output = std::move(ordered);
            return true;
        }

        /// <summary>从 source 出发可达的本地依赖数（不含自身）。</summary>
        [[nodiscard]] SizeType TransitiveClosureCount(StringView source) const
        {
            if (!Known(source)) { return 0; }
            const auto graph = BuildGraph();
            std::set<String> visited;
            std::vector<String> stack;
            const auto first = graph.find(String(source.Data(), source.Length()));
            if (first == graph.end()) { return 0; }
            for (const String& target : first->second) { stack.push_back(target); }
            while (!stack.empty())
            {
                const String current = stack.back();
                stack.pop_back();
                if (visited.find(current) != visited.end()) { continue; }
                visited.insert(current);
                for (const String& next : graph.at(current)) { stack.push_back(next); }
            }
            visited.erase(String(source.Data(), source.Length()));
            return visited.size();
        }
    };
}  // namespace ASL::CodeDom
