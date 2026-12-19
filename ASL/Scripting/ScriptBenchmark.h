#pragma once

// ============================================================================
//  ASL/Scripting/ScriptBenchmark.h
//  脚本微基准测试 —— 多次迭代计时并统计 min / mean / median / max
//
//  行为
//  --------------------------------------------------------------------------
//  * 每条用例先执行 Warmup 次预热（不计入统计），再执行 Iterations 次并逐次
//    计时（steady_clock，单位毫秒）；
//  * 每次迭代前重置执行步数预算（MaxSteps），防止死循环脚本拖垮宿主；
//  * 任一迭代失败即停止该用例，保留错误信息与已完成的迭代计数；
//  * 本类只做计时与汇总，不负责输出到终端，格式化由 Format/FormatSuite 完成。
// ============================================================================

#include "ScriptEngine.h"

#include <algorithm>
#include <chrono>
#include <vector>

namespace ASL::Scripting
{
    /// <summary>脚本微基准运行器。</summary>
    class ScriptBenchmark final
    {
    public:
        /// <summary>基准运行选项。</summary>
        struct Options final
        {
            /// <summary>预热迭代次数（不计入统计）。</summary>
            SizeType Warmup = 1;
            /// <summary>计时迭代次数。</summary>
            SizeType Iterations = 5;
            /// <summary>每次迭代的最大 VM 步数。</summary>
            SizeType MaxSteps = 1000000;
        };

        /// <summary>单条用例的计时结果。</summary>
        struct RunResult final
        {
            /// <summary>用例名称。</summary>
            String Name;
            /// <summary>全部迭代是否成功。</summary>
            bool Success = false;
            /// <summary>失败原因（编译 / 运行错误）。</summary>
            String Error;
            /// <summary>实际完成的计时迭代次数。</summary>
            SizeType Iterations = 0;
            /// <summary>计时迭代总耗时（毫秒）。</summary>
            Float64 TotalMs = 0.0;
            /// <summary>单次最短耗时（毫秒）。</summary>
            Float64 MinMs = 0.0;
            /// <summary>单次平均耗时（毫秒）。</summary>
            Float64 MeanMs = 0.0;
            /// <summary>单次中位耗时（毫秒）。</summary>
            Float64 MedianMs = 0.0;
            /// <summary>单次最长耗时（毫秒）。</summary>
            Float64 MaxMs = 0.0;
            /// <summary>最后一次迭代的脚本 print 输出。</summary>
            String Output;
        };

        /// <summary>一条基准用例定义。</summary>
        struct Case final
        {
            /// <summary>用例名称。</summary>
            String Name;
            /// <summary>脚本源码。</summary>
            String Source;
            /// <summary>语言前端。</summary>
            ScriptLanguage Language = ScriptLanguage::JavaScript;
        };

        /// <summary>一组用例的执行结果。</summary>
        struct SuiteResult final
        {
            /// <summary>是否全部用例成功。</summary>
            bool AllSuccess = true;
            /// <summary>各用例结果（与输入顺序一致）。</summary>
            Collections::List<RunResult> Results;
            /// <summary>全部用例累计计时耗时（毫秒）。</summary>
            Float64 TotalMs = 0.0;
        };

        /// <summary>取内部脚本引擎（用于预设全局变量或宿主函数）。</summary>
        /// <returns>脚本引擎引用。</returns>
        [[nodiscard]] ScriptEngine& Engine() noexcept { return engine_; }

        /// <summary>取内部脚本引擎（只读）。</summary>
        /// <returns>脚本引擎常量引用。</returns>
        [[nodiscard]] const ScriptEngine& Engine() const noexcept { return engine_; }

        /// <summary>运行单条基准用例。</summary>
        /// <param name="name">用例名称。</param>
        /// <param name="source">脚本源码。</param>
        /// <param name="options">运行选项。</param>
        /// <param name="language">语言前端。</param>
        /// <returns>计时结果。</returns>
        [[nodiscard]] RunResult Run(const String& name, StringView source,
                                    const Options& options,
                                    ScriptLanguage language = ScriptLanguage::JavaScript)
        {
            RunResult result;
            result.Name = name;
            engine_.SetMaxSteps(options.MaxSteps);
            for (SizeType i = 0; i < options.Warmup; ++i)
            {
                ScriptResult warm;
                if (!engine_.Run(language, source, warm))
                {
                    result.Error = warm.Error.IsEmpty() ? String("warmup failed") : warm.Error;
                    result.Success = false;
                    return result;
                }
            }
            std::vector<Float64> samples;
            samples.reserve(options.Iterations);
            for (SizeType i = 0; i < options.Iterations; ++i)
            {
                engine_.ClearOutput();
                const auto begin = std::chrono::steady_clock::now();
                ScriptResult run;
                const bool ok = engine_.Run(language, source, run);
                const auto end = std::chrono::steady_clock::now();
                if (!ok)
                {
                    result.Error = run.Error.IsEmpty() ? String("benchmark failed") : run.Error;
                    result.Success = false;
                    return result;
                }
                const Float64 elapsed =
                    std::chrono::duration<Float64, std::milli>(end - begin).count();
                samples.push_back(elapsed);
                result.Output = run.Output;
            }
            result.Iterations = samples.size();
            if (samples.empty())
            {
                result.Success = true;
                return result;
            }
            std::sort(samples.begin(), samples.end());
            Float64 total = 0.0;
            for (Float64 sample : samples) { total += sample; }
            result.TotalMs = total;
            result.MinMs = samples.front();
            result.MaxMs = samples.back();
            result.MeanMs = total / static_cast<Float64>(samples.size());
            const SizeType middle = samples.size() / 2;
            result.MedianMs = samples.size() % 2 == 0
                ? (samples[middle - 1] + samples[middle]) * 0.5
                : samples[middle];
            result.Success = true;
            return result;
        }

        /// <summary>按顺序运行一组用例。</summary>
        /// <param name="cases">用例列表。</param>
        /// <param name="options">运行选项。</param>
        /// <returns>汇总结果。</returns>
        [[nodiscard]] SuiteResult RunAll(const Collections::List<Case>& cases,
                                         const Options& options)
        {
            SuiteResult suite;
            for (SizeType i = 0; i < cases.Count(); ++i)
            {
                const RunResult one = Run(cases[i].Name, StringView(cases[i].Source),
                                          options, cases[i].Language);
                suite.TotalMs += one.TotalMs;
                if (!one.Success) { suite.AllSuccess = false; }
                suite.Results.PushBack(one);
            }
            return suite;
        }

        /// <summary>格式化单条结果（一行）。</summary>
        /// <param name="result">计时结果。</param>
        /// <returns>描述文本。</returns>
        [[nodiscard]] static String Format(const RunResult& result)
        {
            String text = result.Name;
            if (!result.Success)
            {
                text.Append(String("  FAILED: "));
                text.Append(result.Error);
                return text;
            }
            text.Append(String("  mean="));
            AppendFixed(text, result.MeanMs);
            text.Append(String("ms min="));
            AppendFixed(text, result.MinMs);
            text.Append(String("ms median="));
            AppendFixed(text, result.MedianMs);
            text.Append(String("ms max="));
            AppendFixed(text, result.MaxMs);
            text.Append(String("ms n="));
            AppendNumber(text, static_cast<UInt64>(result.Iterations));
            return text;
        }

        /// <summary>格式化整组结果（逐行）。</summary>
        /// <param name="suite">汇总结果。</param>
        /// <returns>多行描述文本。</returns>
        [[nodiscard]] static String FormatSuite(const SuiteResult& suite)
        {
            String text;
            for (SizeType i = 0; i < suite.Results.Count(); ++i)
            {
                if (i > 0) { text.PushBack('\n'); }
                text.Append(Format(suite.Results[i]));
            }
            if (!text.IsEmpty()) { text.PushBack('\n'); }
            text.Append(String("total="));
            AppendFixed(text, suite.TotalMs);
            text.Append(String("ms cases="));
            AppendNumber(text, static_cast<UInt64>(suite.Results.Count()));
            text.Append(suite.AllSuccess ? String(" all-ok") : String(" has-failures"));
            return text;
        }

    private:
        /// <summary>内部脚本引擎。</summary>
        ScriptEngine engine_;

        /// <summary>追加固定三位小数的实数。</summary>
        /// <param name="output">目标文本。</param>
        /// <param name="value">非负实数。</param>
        static void AppendFixed(String& output, Float64 value)
        {
            if (value < 0.0) { value = 0.0; }
            const UInt64 scaled = static_cast<UInt64>(value * 1000.0 + 0.5);
            AppendNumber(output, scaled / 1000);
            output.PushBack('.');
            const UInt64 fraction = scaled % 1000;
            output.PushBack(static_cast<char>('0' + (fraction / 100) % 10));
            output.PushBack(static_cast<char>('0' + (fraction / 10) % 10));
            output.PushBack(static_cast<char>('0' + fraction % 10));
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
