#pragma once

// ============================================================================
//  ASL/Scripting/ScriptBatchRunner.h
//  脚本批处理运行器 —— 顺序执行多条具名脚本并汇总通过/失败统计
//
//  语义
//  --------------------------------------------------------------------------
//  * 默认共享同一个 ScriptEngine（脚本可复用前一条定义的全局），可开启
//    Isolated 让每条脚本在全新引擎中运行；
//  * 每条脚本执行前清空 print 输出缓冲，保证 Output 只含本条脚本的输出；
//  * StopOnError 开启时遇失败即停止，未执行条目计入 Skipped；
//  * 执行结果只保存文本摘要，不保留编译产物。
// ============================================================================

#include "ScriptEngine.h"

#include <memory>

namespace ASL::Scripting
{
    /// <summary>脚本批处理运行器。</summary>
    class ScriptBatchRunner final
    {
    public:
        /// <summary>一条待执行脚本。</summary>
        struct Item final
        {
            /// <summary>条目名称（用于结果标识）。</summary>
            String Name;
            /// <summary>脚本源码。</summary>
            String Source;
            /// <summary>语言前端。</summary>
            ScriptLanguage Language = ScriptLanguage::JavaScript;
        };

        /// <summary>单条脚本的执行结果。</summary>
        struct ItemResult final
        {
            /// <summary>条目名称。</summary>
            String Name;
            /// <summary>是否成功。</summary>
            bool Success = false;
            /// <summary>脚本 print 输出。</summary>
            String Output;
            /// <summary>返回值文本；undefined 或失败时为空。</summary>
            String Value;
            /// <summary>编译或运行错误消息。</summary>
            String Error;
        };

        /// <summary>批处理运行选项。</summary>
        struct Options final
        {
            /// <summary>遇失败是否立即停止后续条目。</summary>
            bool StopOnError = false;
            /// <summary>每条脚本是否在独立的新引擎中运行。</summary>
            bool Isolated = false;
        };

        /// <summary>批处理汇总统计。</summary>
        struct Summary final
        {
            /// <summary>实际尝试执行的条目数（含失败条目）。</summary>
            SizeType Total = 0;
            /// <summary>成功条目数。</summary>
            SizeType Passed = 0;
            /// <summary>失败条目数。</summary>
            SizeType Failed = 0;
            /// <summary>因 StopOnError 未执行的条目数。</summary>
            SizeType Skipped = 0;

            /// <summary>是否全部尝试条目均成功。</summary>
            /// <returns>Failed == 0 返回 true。</returns>
            [[nodiscard]] bool AllPassed() const noexcept { return Failed == 0; }
        };

        /// <summary>取可用的脚本引擎（非隔离模式下用于预设全局或宿主函数）。</summary>
        /// <returns>脚本引擎引用。</returns>
        [[nodiscard]] ScriptEngine& Engine() noexcept { return *engine_; }

        /// <summary>取脚本引擎（只读）。</summary>
        /// <returns>脚本引擎常量引用。</returns>
        [[nodiscard]] const ScriptEngine& Engine() const noexcept { return *engine_; }

        /// <summary>执行单条脚本。</summary>
        /// <param name="item">脚本条目。</param>
        /// <param name="isolated">是否在全新引擎中执行且不保留其状态。</param>
        /// <returns>执行结果。</returns>
        [[nodiscard]] ItemResult RunItem(const Item& item, bool isolated)
        {
            ItemResult result;
            result.Name = item.Name;
            ScriptEngine* runner = engine_.get();
            std::unique_ptr<ScriptEngine> temporary;
            if (isolated)
            {
                temporary = std::make_unique<ScriptEngine>();
                runner = temporary.get();
            }
            runner->ClearOutput();
            ScriptResult run;
            const bool ok = runner->Run(item.Language, StringView(item.Source), run);
            result.Output = run.Output;
            if (!ok)
            {
                result.Success = false;
                result.Error = run.Error.IsEmpty() ? String("execution failed") : run.Error;
                return result;
            }
            result.Success = true;
            result.Value = FormatValue(*runner, run.Value);
            return result;
        }

        /// <summary>顺序执行一组脚本。</summary>
        /// <param name="items">脚本列表。</param>
        /// <param name="options">运行选项。</param>
        /// <param name="results">输出：按执行顺序写入各条目结果。</param>
        /// <returns>汇总统计。</returns>
        Summary RunAll(const Collections::List<Item>& items, const Options& options,
                       Collections::List<ItemResult>& results)
        {
            results.Clear();
            Summary summary;
            for (SizeType i = 0; i < items.Count(); ++i)
            {
                if (options.StopOnError && summary.Failed > 0)
                {
                    summary.Skipped += items.Count() - i;
                    break;
                }
                const ItemResult one = RunItem(items[i], options.Isolated);
                ++summary.Total;
                if (one.Success) { ++summary.Passed; }
                else { ++summary.Failed; }
                results.PushBack(one);
            }
            return summary;
        }

        /// <summary>格式化批处理报告为多行文本。</summary>
        /// <param name="summary">汇总统计。</param>
        /// <param name="results">各条目结果。</param>
        /// <returns>逐条结论 + 汇总行。</returns>
        [[nodiscard]] static String Format(const Summary& summary,
                                           const Collections::List<ItemResult>& results)
        {
            String text;
            for (SizeType i = 0; i < results.Count(); ++i)
            {
                const ItemResult& item = results[i];
                if (i > 0) { text.PushBack('\n'); }
                if (item.Success)
                {
                    text.Append(String("[PASS] "));
                    text.Append(item.Name);
                    if (!item.Value.IsEmpty())
                    {
                        text.Append(String(" => "));
                        text.Append(item.Value);
                    }
                }
                else
                {
                    text.Append(String("[FAIL] "));
                    text.Append(item.Name);
                    text.Append(String(": "));
                    text.Append(item.Error);
                }
            }
            if (!text.IsEmpty()) { text.PushBack('\n'); }
            text.Append(String("summary: total="));
            AppendNumber(text, static_cast<UInt64>(summary.Total));
            text.Append(String(" passed="));
            AppendNumber(text, static_cast<UInt64>(summary.Passed));
            text.Append(String(" failed="));
            AppendNumber(text, static_cast<UInt64>(summary.Failed));
            text.Append(String(" skipped="));
            AppendNumber(text, static_cast<UInt64>(summary.Skipped));
            return text;
        }

    private:
        /// <summary>共享脚本引擎。</summary>
        std::unique_ptr<ScriptEngine> engine_{new ScriptEngine()};

        /// <summary>把脚本值转成结果文本。</summary>
        /// <param name="engine">执行所用引擎。</param>
        /// <param name="value">脚本值。</param>
        /// <returns>文本表示；undefined 为空串。</returns>
        [[nodiscard]] static String FormatValue(ScriptEngine& engine, const ScriptValue& value)
        {
            switch (value.Type())
            {
            case ScriptType::Undefined: return String();
            case ScriptType::Null: return String("null");
            case ScriptType::String: return value.AsString();
            case ScriptType::Boolean: return value.AsBoolean() ? String("true") : String("false");
            case ScriptType::Number:
                return ScriptValueToJson(engine.Runtime(), value).ToText(false);
            case ScriptType::Function: return String("[function]");
            case ScriptType::Native: return String("[native function]");
            default: return String();
            }
        }

        /// <summary>追加无符号十进制整数。</summary>
        /// <param name="output">目标文本。</param>
        /// <param name="value">整数。</param>
        static void AppendNumber(String& output, UInt64 value)
        {
            char buffer[24];
            int count = 0;
            do
            {
                buffer[count++] = static_cast<char>('0' + value % 10);
                value /= 10;
            } while (value > 0);
            while (count > 0) { output.PushBack(buffer[--count]); }
        }
    };
}  // namespace ASL::Scripting
