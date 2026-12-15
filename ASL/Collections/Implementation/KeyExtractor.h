#pragma once

// ============================================================================
//  ASL/Collections/Implementation/KeyExtractor.h
//  键提取器 —— 让同一套容器内核同时服务 “键值容器” 与 “纯键容器”
//
//    FirstKeyExtractor<Key, Value> ：从 Pair 中取出键（SortedDictionary / Dictionary）
//    IdentityKeyExtractor          ：值即键（Set / HashSet）
// ============================================================================

namespace ASL::Collections::Implementation
{
    /// <summary>SortedDictionary / Dictionary 用：从 Pair 中取键</summary>
    template <typename Key, typename Value>
    struct FirstKeyExtractor
    {
        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Key& operator()(const Value& value) const noexcept
        {
            return value.First;
        }
    };

    /// <summary>Set / HashSet 用：值即键</summary>
    struct IdentityKeyExtractor
    {
        template <typename Value>
        /// <summary>提供 <c>operator</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Value& operator()(const Value& value) const noexcept
        {
            return value;
        }
    };

}  // namespace ASL::Collections::Implementation
