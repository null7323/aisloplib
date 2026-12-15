#pragma once

// ============================================================================
//  Extension/HttpRouteTable.h
//  按 HTTP 方法分表的路由组合层
//
//  为什么放在 Extension
//  --------------------------------------------------------------------------
//    本模块把「本体 HttpMethod」与「Extension/PathRouteTable.h」组合起来；
//    本体不能反向依赖 Extension，所以只能放 Extension。命名空间按功能走
//    ASL::Net::Http，不带 Extension。
//
//  解决什么
//  --------------------------------------------------------------------------
//    PathRouteTable 解决「同一组路径模式的优先级」，但真实 HTTP 路由还要按
//    方法分表，并区分 404 与 405：/users 只注册了 GET 时，POST /users 应该
//    回 405 且带 Allow: GET，而不是 404。本模块把 method → 路由表、通配
//    方法 "*"、Allow 收集这三件事收拢。
//
//  语义约定
//  --------------------------------------------------------------------------
//    * 方法名按 ASCII 大写规范化；"*" 表示匹配任意方法；
//    * 先查请求方法对应的表，再查 "*" 表；都未命中才判定 405 / 404；
//    * 路径在其它方法表（或 "*" 表）能命中 → MethodNotAllowed + Allow 列表；
//    * 参数字典只在模板路由命中时填充；失败时不清空；
//    * 每个方法表内部仍按 PathRouteTable 的 specificity 排序与索引。
// ============================================================================

#include "../../ASL/Collections/Dictionary.h"
#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/Net/Http/HttpClient.h"
#include "../../ASL/String.h"
#include "PathRouteTable.h"

#include <map>
#include <string>

namespace ASL::Net::Http
{
    /// <summary>HTTP 路由匹配状态。</summary>
    enum class HttpRouteStatus : UInt8
    {
        /// <summary>命中路由。</summary>
        Ok,
        /// <summary>路径没有任何方法注册。</summary>
        NotFound,
        /// <summary>路径存在但请求方法不允许（应回 405 并带 Allow 头）。</summary>
        MethodNotAllowed
    };

    /// <summary>按方法分表的 HTTP 路由表。</summary>
    /// <typeparam name="TValue">路由绑定的值类型（需可默认构造与拷贝）。</typeparam>
    template <typename TValue>
    class HttpRouteTable final
    {
    private:
        /// <summary>方法名 → 该方法的路径路由表。</summary>
        std::map<std::string, IO::PathRouteTable<TValue>> tables_;

        /// <summary>方法名大写化。</summary>
        /// <param name="method">HTTP 方法。</param>
        /// <returns>大写方法名。</returns>
        [[nodiscard]] static std::string NormalizeMethod(const HttpMethod& method)
        {
            std::string result;
            if (!method.Name.IsEmpty())
            {
                result.assign(method.Name.Data(), method.Name.Length());
            }
            for (char& c : result)
            {
                if (c >= 'a' && c <= 'z') { c = static_cast<char>(c - 'a' + 'A'); }
            }
            return result.empty() ? std::string("GET") : result;
        }

        /// <summary>方法名大写化（字符串版本）。</summary>
        /// <param name="method">方法名。</param>
        /// <returns>大写方法名。</returns>
        [[nodiscard]] static std::string NormalizeMethod(const String& method)
        {
            return NormalizeMethod(HttpMethod(method));
        }

        /// <summary>把 std::string 转成 String。</summary>
        /// <param name="text">字节串。</param>
        /// <returns>字符串。</returns>
        [[nodiscard]] static String MakeString(const std::string& text)
        {
            return text.empty()
                 ? String()
                 : String(text.data(), static_cast<SizeType>(text.size()));
        }

        /// <summary>取（或创建）某个方法的路由表。</summary>
        /// <param name="key">已规范化的方法名。</param>
        /// <returns>路由表引用。</returns>
        IO::PathRouteTable<TValue>& TableFor(const std::string& key)
        {
            const auto found = tables_.find(key);
            if (found != tables_.end()) { return found->second; }
            return tables_.emplace(key, IO::PathRouteTable<TValue>()).first->second;
        }

    public:
        /// <summary>构造空路由表。</summary>
        HttpRouteTable() = default;

        /// <summary>注册一条指定方法的路由。</summary>
        /// <param name="method">HTTP 方法。</param>
        /// <param name="pattern">glob 模式或路径模板。</param>
        /// <param name="value">绑定的值。</param>
        /// <returns>成功时 true；重复模式或非法模板返回 false。</returns>
        bool Add(const HttpMethod& method, const String& pattern, const TValue& value)
        {
            return TableFor(NormalizeMethod(method)).Add(pattern, value);
        }

        /// <summary>注册一条匹配任意方法的路由。</summary>
        /// <param name="pattern">glob 模式或路径模板。</param>
        /// <param name="value">绑定的值。</param>
        /// <returns>成功时 true。</returns>
        bool AddAny(const String& pattern, const TValue& value)
        {
            return TableFor("*").Add(pattern, value);
        }

        /// <summary>删除一条路由。</summary>
        /// <param name="method">HTTP 方法。</param>
        /// <param name="pattern">模式串。</param>
        /// <returns>存在并删除时 true。</returns>
        bool Remove(const HttpMethod& method, const String& pattern)
        {
            const auto found = tables_.find(NormalizeMethod(method));
            return found != tables_.end() && found->second.Remove(pattern);
        }

        /// <summary>清空全部路由。</summary>
        void Clear() { tables_.clear(); }

        /// <summary>所有方法表的路由总数。</summary>
        /// <returns>路由数。</returns>
        [[nodiscard]] SizeType Count() const
        {
            SizeType total = 0;
            for (const auto& item : tables_) { total += item.second.Count(); }
            return total;
        }

        /// <summary>已注册的方法表数量（含 "*"）。</summary>
        /// <returns>方法数。</returns>
        [[nodiscard]] SizeType MethodCount() const noexcept
        {
            return static_cast<SizeType>(tables_.size());
        }

        /// <summary>按方法与路径匹配路由。</summary>
        /// <param name="method">请求方法。</param>
        /// <param name="path">请求路径（可带 query）。</param>
        /// <param name="value">输出：命中路由绑定的值。</param>
        /// <param name="matchedPattern">输出：命中的模式串。</param>
        /// <param name="allowedMethods">输出：405 时该路径允许的方法名。</param>
        /// <param name="status">输出：匹配状态。</param>
        /// <param name="parameters">可选输出：模板路由抽出的参数。</param>
        /// <returns>命中时 true。</returns>
        [[nodiscard]] bool TryMatch(
            const HttpMethod& method, const String& path, TValue& value,
            String& matchedPattern, Collections::List<String>& allowedMethods,
            HttpRouteStatus& status,
            Collections::Dictionary<String, String>* parameters = nullptr) const
        {
            allowedMethods = Collections::List<String>();
            const std::string key = NormalizeMethod(method);
            const auto exact = tables_.find(key);
            if (exact != tables_.end() &&
                exact->second.TryMatch(path, value, matchedPattern, parameters))
            {
                status = HttpRouteStatus::Ok;
                return true;
            }
            const auto any = tables_.find("*");
            if (any != tables_.end() &&
                any->second.TryMatch(path, value, matchedPattern, parameters))
            {
                status = HttpRouteStatus::Ok;
                return true;
            }
            for (const auto& item : tables_)
            {
                if (item.first == key || item.first == "*") { continue; }
                if (!item.second.MatchAll(path).IsEmpty())
                {
                    allowedMethods.Add(MakeString(item.first));
                }
            }
            status = allowedMethods.IsEmpty() ? HttpRouteStatus::NotFound
                                              : HttpRouteStatus::MethodNotAllowed;
            return false;
        }

        /// <summary>简化版匹配（不取参数与 Allow 列表）。</summary>
        /// <param name="method">请求方法。</param>
        /// <param name="path">请求路径。</param>
        /// <param name="value">输出：命中路由绑定的值。</param>
        /// <param name="status">输出：匹配状态。</param>
        /// <returns>命中时 true。</returns>
        [[nodiscard]] bool TryMatch(const HttpMethod& method, const String& path,
                                    TValue& value, HttpRouteStatus& status) const
        {
            String ignoredPattern;
            Collections::List<String> ignoredAllow;
            return TryMatch(method, path, value, ignoredPattern, ignoredAllow, status);
        }
    };
}
