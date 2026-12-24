#pragma once

// ============================================================================
//  ASL/Agent/StreamingToolCalls.h
//  OpenAI SSE 流式 tool_calls 片段累积器（header-only）
//
//  背景
//  --------------------------------------------------------------------------
//  OpenAI 流式中，工具调用不是一次性给出的，而是按
//  choices[0].delta.tool_calls[] 分片下发：
//    * 首帧带 index / id / type / function.name / function.arguments 起始片段；
//    * 后续帧通常只带 index 与 function.arguments 的文本片段（id/name 可能为空）。
//  本模块把这些片段按 index 聚合成完整文本，再组装成与**非流式响应同形**的
//  JSON（choices[0].message.tool_calls[]），从而直接复用
//  ToolRegistry::ParseToolCalls，无需为流式响应另写一套解析逻辑。
//
//  用法
//  --------------------------------------------------------------------------
//      StreamingToolCalls streamed;
//      while (有 SSE 事件) {
//          Serialization::JsonValue delta;
//          if (Serialization::JsonValue::TryParse(event.Data, delta)) {
//              streamed.Feed(delta);   // 普通文本 delta 会被安全忽略
//          }
//      }
//      if (streamed.HasCalls()) {
//          auto calls = ToolRegistry::ParseToolCalls(streamed.ToRawResponse());
//      }
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Serialization/Json.h"
#include "ToolRegistry.h"

namespace ASL::Agent
{
    /// <summary>流式累积得到的一次工具调用（arguments 仍是未解析的完整文本）。</summary>
    struct StreamedToolCall final
    {
        /// <summary>分片索引（tool_calls[].index），用于把同一次调用的分片归组。</summary>
        UInt32 Index = 0;

        /// <summary>调用标识（首帧 tool_call.id，后续帧可能缺省）。</summary>
        String Id;

        /// <summary>工具名（首帧 function.name，后续帧可能缺省）。</summary>
        String Name;

        /// <summary>完整拼接的 arguments 文本（未做 TryParse，交由 ParseToolCalls 处理）。</summary>
        String ArgumentsText;
    };

    /// <summary>
    /// 流式 tool_calls 片段累积器：把 OpenAI SSE delta 里的分片按 index 聚合，
    /// 产出与非流式响应同形的 JSON。所有操作不抛异常；畸形输入安全忽略。
    /// </summary>
    /// <remarks>
    /// 类本身不做 SSE 分帧与 JSON 解析（由 SseEventStream 与 JsonValue::TryParse
    /// 负责）；Feed 接收的已经是解析好的完整 SSE data 对象。线程安全由调用方保证。
    /// </remarks>
    class StreamingToolCalls final
    {
    public:
        /// <summary>
        /// 喂入一帧 delta 的 JSON（完整 SSE data 对象：
        /// {"choices":[{"delta":{"tool_calls":[...]}}]}）。无工具分片时安全忽略；
        /// 同时兼容省略 choices 包裹、直接给 {"delta":{...}} 的实现。
        /// </summary>
        /// <param name="delta">已解析的 SSE data JSON 对象。</param>
        void Feed(const Serialization::JsonValue& delta)
        {
            // 空 JsonValue / 数组当根 / 非对象 → 安全忽略，不改变状态
            if (delta.IsObject() == false)
            {
                return;
            }

            // 定位 delta 对象：choices[0].delta（兼容直接的 {"delta":{...}}）
            Serialization::JsonValue deltaObject;
            const Serialization::JsonValue choices = delta.Get("choices");
            if (choices.IsArray() && choices.Count() != 0)
            {
                deltaObject = choices[0].Get("delta");
            }
            else
            {
                deltaObject = delta.Get("delta");
            }
            if (deltaObject.IsObject() == false)
            {
                return;
            }

            // 普通文本 delta 无 tool_calls 数组 → 安全忽略
            const Serialization::JsonValue toolCalls = deltaObject.Get("tool_calls");
            if (toolCalls.IsArray() == false)
            {
                return;
            }

            for (SizeType position = 0; position < toolCalls.Count(); ++position)
            {
                const Serialization::JsonValue& item = toolCalls[position];
                if (item.IsObject() == false)
                {
                    continue;
                }

                // type 显式存在且不是 "function" → 跳过；缺省时按续帧处理
                const Serialization::JsonValue type = item.Get("type");
                if (type.IsNull() == false &&
                    (type.IsString() == false || type.AsString() != String("function")))
                {
                    continue;
                }

                // index 作为归组键；缺失或非整数时退回 0（续帧可能不带 index 的实现）
                UInt32 index = 0;
                const Serialization::JsonValue indexValue = item.Get("index");
                if (indexValue.IsNumber())
                {
                    const Int64 rawIndex = indexValue.AsInteger();
                    if (rawIndex >= 0)
                    {
                        index = static_cast<UInt32>(rawIndex);
                    }
                }

                bool found = false;
                const SizeType slot = FindInsertionPoint(index, found);
                if (found == false)
                {
                    StreamedToolCall created;
                    created.Index = index;
                    // 按 Index 升序插入，维持 Calls()/ToRawResponse() 的排序不变量
                    calls_.Insert(calls_.Begin() + slot, created);
                }

                StreamedToolCall& target = calls_[slot];
                const Serialization::JsonValue function = item.Get("function");

                // 只首次写 id/name：后续片段可能为空，且已有值不得被覆盖
                const String id = item.Get("id").AsString();
                if (target.Id.IsEmpty() && id.IsEmpty() == false)
                {
                    target.Id = id;
                }
                const String name = function.Get("name").AsString();
                if (target.Name.IsEmpty() && name.IsEmpty() == false)
                {
                    target.Name = name;
                }

                // arguments 是文本片段，必须原样拼接，不在中途 TryParse
                target.ArgumentsText.Append(function.Get("arguments").AsString());
            }
        }

        /// <summary>已经累积的调用（按 Index 升序）。</summary>
        /// <returns>调用的副本，按 Index 升序排列。</returns>
        [[nodiscard]] Collections::List<StreamedToolCall> Calls() const noexcept
        {
            return calls_;
        }

        /// <summary>组装成非流式同形响应（choices[0].message.tool_calls[]），交给 ToolRegistry::ParseToolCalls。</summary>
        /// <returns>与 OpenAI 非流式响应同形的 JSON 对象。</returns>
        [[nodiscard]] Serialization::JsonValue ToRawResponse() const
        {
            Serialization::JsonValue toolCalls = Serialization::JsonValue::MakeArray();
            const SizeType calls_Count = calls_.Count();
            for (SizeType position = 0; position < calls_Count; ++position)
            {
                const StreamedToolCall& call = calls_[position];

                Serialization::JsonValue function = Serialization::JsonValue::MakeObject();
                function.Set("name", Serialization::JsonValue(call.Name));
                function.Set("arguments", Serialization::JsonValue(call.ArgumentsText));

                Serialization::JsonValue item = Serialization::JsonValue::MakeObject();
                item.Set("id", Serialization::JsonValue(call.Id));
                item.Set("type", Serialization::JsonValue("function"));
                item.Set("function", function);

                toolCalls.Add(item);
            }

            Serialization::JsonValue message = Serialization::JsonValue::MakeObject();
            message.Set("tool_calls", toolCalls);

            Serialization::JsonValue choice = Serialization::JsonValue::MakeObject();
            choice.Set("message", message);

            Serialization::JsonValue choices = Serialization::JsonValue::MakeArray();
            choices.Add(choice);

            Serialization::JsonValue response = Serialization::JsonValue::MakeObject();
            response.Set("choices", choices);
            return response;
        }

        /// <summary>是否至少收到过一个有效的 function 工具分片。</summary>
        /// <returns>有返回 true。</returns>
        [[nodiscard]] bool HasCalls() const noexcept
        {
            return calls_.IsEmpty() == false;
        }

        /// <summary>清空累积状态，便于同一实例复用。</summary>
        void Reset() noexcept
        {
            calls_.Clear();
        }

    private:
        /// <summary>
        /// 线性查找 index 所在的槽位；未找到时返回它应插入的位置（维持升序）。
        /// </summary>
        /// <param name="index">分片索引。</param>
        /// <param name="found">是否找到既有槽位。</param>
        /// <returns>既有槽位下标，或应插入的位置。</returns>
        [[nodiscard]] SizeType FindInsertionPoint(UInt32 index, bool& found) const noexcept
        {
            for (SizeType position = 0; position < calls_.Count(); ++position)
            {
                if (calls_[position].Index == index)
                {
                    found = true;
                    return position;
                }
                if (calls_[position].Index > index)
                {
                    found = false;
                    return position;
                }
            }
            found = false;
            return calls_.Count();
        }

        /// <summary>字段 <c>calls_</c>（按 Index 升序保存的累积调用）。</summary>
        Collections::List<StreamedToolCall> calls_;
    };
}  // namespace ASL::Agent
