#pragma once

// ============================================================================
//  ASL/Diagnostics/PrometheusExporter.h
//  Prometheus / OpenMetrics 文本导出（与 ASL/Diagnostics/Metrics.h 配套）
//
//  为什么需要
//  --------------------------------------------------------------------------
//    Metrics.h 有 Meter / Instrument / MeterListener，但只负责「产生测量值」。
//    真正被 /metrics 端点抓取还需要一段文本：# HELP / # TYPE 头、标签转义、
//    指标名规范化、counter 的 _total 后缀、histogram 的 le 桶单调性、
//    NaN / ±Inf 表示。这些细节分散在业务代码里很容易写出抓取端解析失败的
//    格式，本头把它们一次性收拢。
//
//  两种用法
//  --------------------------------------------------------------------------
//    1) 手工导出：PrometheusExporter::AddSample(...) 逐条登记，Render() 输出；
//    2) 自动桥接：PrometheusCollector::Install(listener) 接管 MeasurementCallback，
//       按 InstrumentKind 累积（Counter/UpDownCounter 的回调值是增量，
//       ObservableGauge 是当前值，Histogram 是单次观测值），Render() 输出。
//
//  语义约定
//  --------------------------------------------------------------------------
//    * 指标名 / 标签名非法字符统一替换为 '_'，数字开头补 '_'；
//    * 标签值转义 \ → \\、引号 → \"、换行 → \n；HELP 里另需转义反斜杠；
//    * 输出按 (族名, 样本名, Order, 标签) 字典序排序，结果可复现；
//    * Order 只为 histogram 的 le 桶服务：桶必须按数值升序输出；
//    * 时间戳按毫秒整数，默认不输出。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"
#include "Metrics.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <map>
#include <mutex>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace ASL::Diagnostics::Metrics
{
    /// <summary>Prometheus 指标类型（决定 # TYPE 行）。</summary>
    enum class PrometheusMetricKind : UInt8
    {
        /// <summary>单调递增计数器（样本名带 _total）。</summary>
        Counter,
        /// <summary>可增可减的瞬时值。</summary>
        Gauge,
        /// <summary>直方图（_bucket / _sum / _count 三件套）。</summary>
        Histogram,
        /// <summary>摘要（分位数）。</summary>
        Summary,
        /// <summary>未声明类型。</summary>
        Untyped
    };

    /// <summary>一条标签（键 / 值）。</summary>
    struct PrometheusLabel
    {
        /// <summary>标签名（导出时规范化）。</summary>
        String Key;
        /// <summary>标签值（导出时转义）。</summary>
        String Value;

        /// <summary>构造空标签。</summary>
        PrometheusLabel() = default;

        /// <summary>按键值构造。</summary>
        /// <param name="key">标签名。</param>
        /// <param name="value">标签值。</param>
        PrometheusLabel(const String& key, const String& value)
            : Key(key)
            , Value(value)
        {}
    };

    /// <summary>标签列表。</summary>
    using PrometheusLabels = Collections::List<PrometheusLabel>;

    /// <summary>一条待导出的样本。</summary>
    struct PrometheusSeries
    {
        /// <summary>族名（用于 # HELP / # TYPE；为空时取样本名）。</summary>
        String Family;
        /// <summary>样本名（可带 _bucket / _sum / _count / _total 后缀）。</summary>
        String Name;
        /// <summary>指标类型。</summary>
        PrometheusMetricKind Kind = PrometheusMetricKind::Untyped;
        /// <summary>帮助文本（为空则不输出 # HELP 行）。</summary>
        String Help;
        /// <summary>标签。</summary>
        PrometheusLabels Labels;
        /// <summary>样本值。</summary>
        double Value = 0.0;
        /// <summary>同一样本名下的顺序键（histogram 桶按数值升序）。</summary>
        SizeType Order = 0;
        /// <summary>族内分组顺序键（histogram：bucket → sum → count）。</summary>
        SizeType FamilyOrder = 0;
        /// <summary>可选的毫秒时间戳。</summary>
        Int64 TimestampMs = 0;
        /// <summary>是否输出时间戳。</summary>
        bool HasTimestamp = false;
    };

    /// <summary>Prometheus 文本格式导出器（线程安全）。</summary>
    class PrometheusExporter final
    {
    private:
        /// <summary>已登记的样本。</summary>
        Collections::List<PrometheusSeries> series_;
        /// <summary>保护样本列表。</summary>
        mutable std::mutex mutex_;

        /// <summary>字符是否为 ASCII 字母。</summary>
        /// <param name="c">字符。</param>
        /// <returns>是字母时 true。</returns>
        [[nodiscard]] static bool IsLetter(char c) noexcept
        {
            return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
        }

        /// <summary>字符是否为 ASCII 数字。</summary>
        /// <param name="c">字符。</param>
        /// <returns>是数字时 true。</returns>
        [[nodiscard]] static bool IsDigit(char c) noexcept
        {
            return c >= '0' && c <= '9';
        }

        /// <summary>把字符串视图转成 std::string。</summary>
        /// <param name="text">字符串视图。</param>
        /// <returns>字节串。</returns>
        [[nodiscard]] static std::string ToStd(StringView text)
        {
            return text.Data() == nullptr
                 ? std::string()
                 : std::string(text.Data(), text.Length());
        }

        /// <summary>把 String 安全地转成 std::string（空串不触碰空指针）。</summary>
        /// <param name="text">字符串。</param>
        /// <returns>字节串。</returns>
        [[nodiscard]] static std::string ToStdString(const String& text)
        {
            return text.Length() == 0
                 ? std::string()
                 : std::string(text.Data(), text.Length());
        }

        /// <summary>在字节串层面做 Prometheus 转义。</summary>
        /// <param name="value">原始字节串。</param>
        /// <param name="escapeQuote">是否转义双引号（标签值需要，HELP 不需要）。</param>
        /// <returns>转义后的字节串。</returns>
        [[nodiscard]] static std::string EscapeStd(const std::string& value, bool escapeQuote)
        {
            std::string result;
            result.reserve(value.size());
            for (const char c : value)
            {
                if (c == '\\') { result += "\\\\"; }
                else if (c == '"' && escapeQuote) { result += "\\\""; }
                else if (c == '\n') { result += "\\n"; }
                else { result.push_back(c); }
            }
            return result;
        }

        /// <summary>标签列表转成「已规范化 + 已排序」的键值数组。</summary>
        /// <param name="labels">原始标签。</param>
        /// <returns>规范化后的标签。</returns>
        [[nodiscard]] static std::vector<std::pair<std::string, std::string>> NormalizeLabels(
            const PrometheusLabels& labels)
        {
            std::vector<std::pair<std::string, std::string>> result;
            for (SizeType i = 0; i < labels.Count(); ++i)
            {
                const std::string key = ToStd(NormalizeLabelName(StringView(labels[i].Key)));
                if (key.empty()) { continue; }
                result.emplace_back(key, ToStd(StringView(labels[i].Value)));
            }
            std::sort(result.begin(), result.end());
            return result;
        }

        /// <summary>渲染单个标签集合。</summary>
        /// <param name="labels">已规范化标签。</param>
        /// <returns>形如 {k="v",k2="v2"} 或空串。</returns>
        [[nodiscard]] static std::string RenderLabels(
            const std::vector<std::pair<std::string, std::string>>& labels)
        {
            if (labels.empty()) { return std::string(); }
            std::string result = "{";
            for (SizeType i = 0; i < labels.size(); ++i)
            {
                if (i != 0) { result += ","; }
                result += labels[i].first;
                result += "=\"";
                result += EscapeStd(labels[i].second, true);
                result += "\"";
            }
            result += "}";
            return result;
        }

        /// <summary>一条样本在族内的排序键。</summary>
        struct OrderedSample
        {
            /// <summary>样本名。</summary>
            std::string Name;
            /// <summary>族内分组顺序键。</summary>
            SizeType FamilyOrder;
            /// <summary>顺序键。</summary>
            SizeType Order;
            /// <summary>渲染后的标签。</summary>
            std::string Labels;
            /// <summary>值文本。</summary>
            std::string Value;
            /// <summary>时间戳文本（无时间戳时为空）。</summary>
            std::string Timestamp;
        };

    public:
        /// <summary>构造空导出器。</summary>
        PrometheusExporter() = default;

        /// <summary>禁止拷贝。</summary>
        PrometheusExporter(const PrometheusExporter&) = delete;
        /// <summary>禁止拷贝赋值。</summary>
        PrometheusExporter& operator=(const PrometheusExporter&) = delete;

        /// <summary>清空所有样本。</summary>
        void Clear()
        {
            std::lock_guard<std::mutex> lock(mutex_);
            series_ = Collections::List<PrometheusSeries>();
        }

        /// <summary>已登记样本数。</summary>
        /// <returns>样本数。</returns>
        [[nodiscard]] SizeType SeriesCount() const
        {
            std::lock_guard<std::mutex> lock(mutex_);
            return series_.Count();
        }

        /// <summary>登记一条样本（名称与标签自动规范化）。</summary>
        /// <param name="family">族名；为空时取样本名。</param>
        /// <param name="kind">指标类型。</param>
        /// <param name="name">样本名。</param>
        /// <param name="labels">标签。</param>
        /// <param name="value">样本值。</param>
        /// <param name="help">帮助文本。</param>
        /// <param name="timestampMs">毫秒时间戳。</param>
        /// <param name="hasTimestamp">是否输出时间戳。</param>
        /// <param name="order">同一样本名内的顺序键。</param>
        /// <param name="familyOrder">族内分组顺序键。</param>
        void AddSample(const String& family, PrometheusMetricKind kind, const String& name,
                       const PrometheusLabels& labels, double value,
                       const String& help = String(), Int64 timestampMs = 0,
                       bool hasTimestamp = false, SizeType order = 0,
                       SizeType familyOrder = 0)
        {
            const String normalizedName = NormalizeMetricName(StringView(name));
            String normalizedFamily = family.IsEmpty()
                                    ? normalizedName
                                    : NormalizeMetricName(StringView(family));
            // counter 的族名与样本名都要带 _total（Prometheus 的常见约定）
            if (kind == PrometheusMetricKind::Counter)
            {
                normalizedFamily = EnsureTotal(normalizedFamily);
            }
            PrometheusSeries entry;
            entry.Family = normalizedFamily;
            entry.Name = kind == PrometheusMetricKind::Counter
                       ? EnsureTotal(normalizedName) : normalizedName;
            entry.Kind = kind;
            entry.Help = help;
            entry.Labels = labels;
            entry.Value = value;
            entry.Order = order;
            entry.FamilyOrder = familyOrder;
            entry.TimestampMs = timestampMs;
            entry.HasTimestamp = hasTimestamp;
            std::lock_guard<std::mutex> lock(mutex_);
            series_.Add(std::move(entry));
        }

        /// <summary>渲染为 Prometheus 文本（末尾带换行）。</summary>
        /// <returns>文本；没有样本时返回空串。</returns>
        [[nodiscard]] String Render() const
        {
            Collections::List<PrometheusSeries> snapshot;
            {
                std::lock_guard<std::mutex> lock(mutex_);
                snapshot = series_;
            }
            if (snapshot.IsEmpty()) { return String(); }

            struct FamilyGroup
            {
                /// <summary>指标类型。</summary>
                PrometheusMetricKind Kind = PrometheusMetricKind::Untyped;
                /// <summary>帮助文本。</summary>
                std::string Help;
                /// <summary>族内样本。</summary>
                std::vector<OrderedSample> Samples;
            };

            std::map<std::string, FamilyGroup> groups;
            for (SizeType i = 0; i < snapshot.Count(); ++i)
            {
                const PrometheusSeries& entry = snapshot[i];
                const std::string family = ToStd(StringView(entry.Family));
                if (family.empty()) { continue; }
                FamilyGroup& group = groups[family];
                if (group.Samples.empty() && group.Help.empty())
                {
                    group.Kind = entry.Kind;
                }
                if (group.Help.empty() && !entry.Help.IsEmpty())
                {
                    group.Help = ToStdString(entry.Help);
                }
                const auto normalized = NormalizeLabels(entry.Labels);
                OrderedSample sample;
                sample.Name = ToStd(StringView(entry.Name));
                sample.FamilyOrder = entry.FamilyOrder;
                sample.Order = entry.Order;
                sample.Labels = RenderLabels(normalized);
                sample.Value = ToStd(FormatValue(entry.Value));
                if (entry.HasTimestamp)
                {
                    sample.Timestamp = std::to_string(static_cast<long long>(entry.TimestampMs));
                }
                group.Samples.push_back(std::move(sample));
            }

            std::string output;
            for (auto& groupEntry : groups)
            {
                FamilyGroup& group = groupEntry.second;
                std::sort(group.Samples.begin(), group.Samples.end(),
                          [](const OrderedSample& left, const OrderedSample& right)
                          {
                              if (left.FamilyOrder != right.FamilyOrder)
                              {
                                  return left.FamilyOrder < right.FamilyOrder;
                              }
                              if (left.Name != right.Name) { return left.Name < right.Name; }
                              if (left.Order != right.Order) { return left.Order < right.Order; }
                              return left.Labels < right.Labels;
                          });
                if (!group.Help.empty())
                {
                    output += "# HELP " + groupEntry.first + " " +
                              EscapeStd(group.Help, false) + "\n";
                }
                output += "# TYPE " + groupEntry.first + " " + KindName(group.Kind) + "\n";
                for (const OrderedSample& sample : group.Samples)
                {
                    output += sample.Name + sample.Labels + " " + sample.Value;
                    if (!sample.Timestamp.empty()) { output += " " + sample.Timestamp; }
                    output += "\n";
                }
            }
            return String(output.data(), static_cast<SizeType>(output.size()));
        }

        /// <summary>规范化指标名（保留冒号，其余非法字符转 '_'）。</summary>
        /// <param name="text">原始名字。</param>
        /// <returns>合法名字；空输入返回 "_"。</returns>
        [[nodiscard]] static String NormalizeMetricName(StringView text)
        {
            std::string result;
            if (text.Data() != nullptr)
            {
                const SizeType textLength = text.Length();
                for (SizeType i = 0; i < textLength; ++i)
                {
                    const char c = text.Data()[i];
                    if (IsLetter(c) || c == '_' || c == ':' || (IsDigit(c) && i != 0))
                    {
                        result.push_back(c);
                    }
                    else
                    {
                        result.push_back('_');
                    }
                }
            }
            if (result.empty()) { return String("_"); }
            if (IsDigit(result[0])) { result.insert(result.begin(), '_'); }
            return String(result.data(), static_cast<SizeType>(result.size()));
        }

        /// <summary>规范化标签名（不允许冒号）。</summary>
        /// <param name="text">原始名字。</param>
        /// <returns>合法名字；空输入返回空串。</returns>
        [[nodiscard]] static String NormalizeLabelName(StringView text)
        {
            std::string result;
            if (text.Data() != nullptr)
            {
                const SizeType textLength = text.Length();
                for (SizeType i = 0; i < textLength; ++i)
                {
                    const char c = text.Data()[i];
                    if (IsLetter(c) || c == '_' || (IsDigit(c) && i != 0))
                    {
                        result.push_back(c);
                    }
                    else
                    {
                        result.push_back('_');
                    }
                }
            }
            if (!result.empty() && IsDigit(result[0])) { result.insert(result.begin(), '_'); }
            return String(result.data(), static_cast<SizeType>(result.size()));
        }

        /// <summary>转义标签值。</summary>
        /// <param name="text">原始值。</param>
        /// <returns>转义后的值。</returns>
        [[nodiscard]] static String EscapeLabelValue(StringView text)
        {
            const std::string result = EscapeStd(ToStd(text), true);
            return String(result.data(), static_cast<SizeType>(result.size()));
        }

        /// <summary>转义 HELP 文本（反斜杠与换行）。</summary>
        /// <param name="text">原始文本。</param>
        /// <returns>转义后的文本。</returns>
        [[nodiscard]] static String EscapeHelp(StringView text)
        {
            const std::string result = EscapeStd(ToStd(text), false);
            return String(result.data(), static_cast<SizeType>(result.size()));
        }

        /// <summary>按 Prometheus 规则格式化浮点值。</summary>
        /// <param name="value">值。</param>
        /// <returns>NaN / +Inf / -Inf 或十进制文本。</returns>
        [[nodiscard]] static String FormatValue(double value)
        {
            if (std::isnan(value)) { return String("NaN"); }
            if (std::isinf(value)) { return value > 0.0 ? String("+Inf") : String("-Inf"); }
            char buffer[64] = {0};
            // to_chars 给「最短往返」表示：0.005 就是 0.005，
            // 而 %.17g 会写成 0.0050000000000000001
            const auto converted = std::to_chars(buffer, buffer + sizeof(buffer), value);
            if (converted.ec == std::errc())
            {
                return String(buffer, static_cast<SizeType>(converted.ptr - buffer));
            }
            std::snprintf(buffer, sizeof(buffer), "%.17g", value);
            return String(buffer);
        }

        /// <summary>指标类型名。</summary>
        /// <param name="kind">类型。</param>
        /// <returns># TYPE 行使用的名字。</returns>
        [[nodiscard]] static const char* KindName(PrometheusMetricKind kind) noexcept
        {
            switch (kind)
            {
            case PrometheusMetricKind::Counter: return "counter";
            case PrometheusMetricKind::Gauge: return "gauge";
            case PrometheusMetricKind::Histogram: return "histogram";
            case PrometheusMetricKind::Summary: return "summary";
            default: return "untyped";
            }
        }

    private:
        /// <summary>名字是否已带 _total 后缀。</summary>
        /// <param name="name">名字。</param>
        /// <returns>带后缀时 true。</returns>
        [[nodiscard]] static bool EndsWithTotal(const String& name) noexcept
        {
            return name.Length() >= 6 &&
                   name.Data()[name.Length() - 6] == '_' &&
                   name.Data()[name.Length() - 5] == 't' &&
                   name.Data()[name.Length() - 4] == 'o' &&
                   name.Data()[name.Length() - 3] == 't' &&
                   name.Data()[name.Length() - 2] == 'a' &&
                   name.Data()[name.Length() - 1] == 'l';
        }

        /// <summary>必要时补 _total 后缀。</summary>
        /// <param name="name">名字。</param>
        /// <returns>带后缀的名字。</returns>
        [[nodiscard]] static String EnsureTotal(const String& name)
        {
            return EndsWithTotal(name) ? name : name + String("_total");
        }
    };

    /// <summary>把 MeterListener 的测量值累积成可导出的 Prometheus 时序。</summary>
    class PrometheusCollector final
    {
    private:
        /// <summary>单条时序的累积状态。</summary>
        struct Entry
        {
            /// <summary>族名。</summary>
            std::string Family;
            /// <summary>帮助文本。</summary>
            std::string Help;
            /// <summary>指标类型。</summary>
            PrometheusMetricKind Kind = PrometheusMetricKind::Untyped;
            /// <summary>规范化后的标签。</summary>
            std::vector<std::pair<std::string, std::string>> Labels;
            /// <summary>计数器累加值 / gauge 当前值 / histogram 之和。</summary>
            double Value = 0.0;
            /// <summary>histogram 观测数。</summary>
            double Count = 0.0;
            /// <summary>histogram 各桶累积计数。</summary>
            std::vector<double> Buckets;
        };

        /// <summary>时序表（键 = 族名 + 标签）。</summary>
        std::map<std::string, Entry> entries_;
        /// <summary>直方图桶上界（升序）。</summary>
        std::vector<double> buckets_;
        /// <summary>保护时序表。</summary>
        mutable std::mutex mutex_;

        /// <summary>String 转字节串（不触碰空串的空指针）。</summary>
        /// <param name="text">字符串。</param>
        /// <returns>字节串。</returns>
        [[nodiscard]] static std::string SafeStd(const String& text)
        {
            return text.IsEmpty()
                 ? std::string()
                 : std::string(text.Data(), text.Length());
        }

        /// <summary>生成时序键。</summary>
        /// <param name="family">族名。</param>
        /// <param name="labels">已排序标签。</param>
        /// <returns>唯一键。</returns>
        [[nodiscard]] static std::string MakeKey(
            const std::string& family,
            const std::vector<std::pair<std::string, std::string>>& labels)
        {
            std::string key = family;
            for (const auto& label : labels)
            {
                key += '\x1f';
                key += std::to_string(label.first.size());
                key += ':';
                key += label.first;
                key += '=';
                key += std::to_string(label.second.size());
                key += ':';
                key += label.second;
            }
            return key;
        }

        /// <summary>标签列表转 ASL 标签列表。</summary>
        /// <param name="labels">规范化标签。</param>
        /// <returns>ASL 标签列表。</returns>
        [[nodiscard]] static PrometheusLabels ToXclLabels(
            const std::vector<std::pair<std::string, std::string>>& labels)
        {
            PrometheusLabels result;
            for (const auto& label : labels)
            {
                result.Add(PrometheusLabel(
                    String(label.first.data(), static_cast<SizeType>(label.first.size())),
                    String(label.second.data(), static_cast<SizeType>(label.second.size()))));
            }
            return result;
        }

    public:
        /// <summary>Prometheus 默认桶上界（秒）。</summary>
        /// <returns>升序桶列表。</returns>
        [[nodiscard]] static Collections::List<Float64> DefaultBuckets()
        {
            Collections::List<Float64> result;
            for (Float64 value : { 0.005, 0.01, 0.025, 0.05, 0.1, 0.25, 0.5, 1.0, 2.5, 5.0, 10.0 })
            {
                result.Add(value);
            }
            return result;
        }

        /// <summary>按桶上界构造收集器。</summary>
        /// <param name="buckets">桶上界；自动排序去重，负数与非有限值丢弃。</param>
        explicit PrometheusCollector(const Collections::List<Float64>& buckets = DefaultBuckets())
        {
            for (SizeType i = 0; i < buckets.Count(); ++i)
            {
                const double value = buckets[i];
                if (std::isfinite(value) && value >= 0.0) { buckets_.push_back(value); }
            }
            std::sort(buckets_.begin(), buckets_.end());
            buckets_.erase(std::unique(buckets_.begin(), buckets_.end()), buckets_.end());
        }

        /// <summary>禁止拷贝。</summary>
        PrometheusCollector(const PrometheusCollector&) = delete;
        /// <summary>禁止拷贝赋值。</summary>
        PrometheusCollector& operator=(const PrometheusCollector&) = delete;

        /// <summary>接管监听器的回调并启动监听（收集器须比监听器活得久）。</summary>
        /// <param name="listener">监听器。</param>
        void Install(MeterListener& listener)
        {
            listener.MeasurementCallback =
                [this](Instrument& instrument, double value, const MetricTags& tags)
                {
                    OnMeasurement(instrument, value, tags);
                };
            listener.Start();
        }

        /// <summary>处理一次测量（也可手动注入）。</summary>
        /// <param name="instrument">仪表。</param>
        /// <param name="value">测量值（增量 / 当前值 / 单次观测，依仪表类型而定）。</param>
        /// <param name="tags">标签。</param>
        void OnMeasurement(Instrument& instrument, double value, const MetricTags& tags)
        {
            PrometheusLabels rawLabels;
            for (SizeType i = 0; i < tags.Count(); ++i)
            {
                rawLabels.Add(PrometheusLabel(tags[i].Key, tags[i].Value));
            }
            std::vector<std::pair<std::string, std::string>> labels;
            for (SizeType i = 0; i < rawLabels.Count(); ++i)
            {
                const String key = PrometheusExporter::NormalizeLabelName(
                    StringView(rawLabels[i].Key));
                if (key.IsEmpty()) { continue; }
                labels.emplace_back(SafeStd(key), SafeStd(rawLabels[i].Value));
            }
            std::sort(labels.begin(), labels.end());

            String family = PrometheusExporter::NormalizeMetricName(
                StringView(instrument.Name()));
            PrometheusMetricKind kind = PrometheusMetricKind::Gauge;
            switch (instrument.Kind())
            {
            case InstrumentKind::Counter:
                kind = PrometheusMetricKind::Counter;
                if (family.Length() < 6 ||
                    family.SubString(family.Length() - 6) != String("_total"))
                {
                    family = family + String("_total");
                }
                break;
            case InstrumentKind::Histogram:
                kind = PrometheusMetricKind::Histogram;
                break;
            case InstrumentKind::UpDownCounter:
            case InstrumentKind::ObservableGauge:
            default:
                kind = PrometheusMetricKind::Gauge;
                break;
            }

            const std::string familyKey(family.Data(), family.Length());
            const std::string key = MakeKey(familyKey, labels);
            std::lock_guard<std::mutex> lock(mutex_);
            Entry& entry = entries_[key];
            if (entry.Family.empty())
            {
                entry.Family = familyKey;
                entry.Kind = kind;
                entry.Labels = labels;
                entry.Help = SafeStd(instrument.Description());
                entry.Buckets.assign(buckets_.size(), 0.0);
            }
            if (kind == PrometheusMetricKind::Histogram)
            {
                entry.Value += value;
                entry.Count += 1.0;
                for (SizeType i = 0; i < buckets_.size(); ++i)
                {
                    if (value <= buckets_[i]) { entry.Buckets[i] += 1.0; }
                }
            }
            else if (kind == PrometheusMetricKind::Gauge &&
                     instrument.Kind() == InstrumentKind::ObservableGauge)
            {
                entry.Value = value;      // 异步仪表报的是当前值，覆盖
            }
            else
            {
                entry.Value += value;     // counter / updown 报的是增量
            }
        }

        /// <summary>清空所有累积值。</summary>
        void Clear()
        {
            std::lock_guard<std::mutex> lock(mutex_);
            entries_.clear();
        }

        /// <summary>累积的时序数（不含直方图拆分出的桶 / sum / count）。</summary>
        /// <returns>时序数。</returns>
        [[nodiscard]] SizeType SeriesCount() const
        {
            std::lock_guard<std::mutex> lock(mutex_);
            return static_cast<SizeType>(entries_.size());
        }

        /// <summary>渲染当前快照（不清除累积值）。</summary>
        /// <returns>Prometheus 文本。</returns>
        [[nodiscard]] String Render() const
        {
            std::map<std::string, Entry> snapshot;
            std::vector<double> buckets;
            {
                std::lock_guard<std::mutex> lock(mutex_);
                snapshot = entries_;
                buckets = buckets_;
            }
            PrometheusExporter exporter;
            for (const auto& item : snapshot)
            {
                const Entry& entry = item.second;
                const String family(entry.Family.data(),
                                    static_cast<SizeType>(entry.Family.size()));
                const String help(entry.Help.data(),
                                  static_cast<SizeType>(entry.Help.size()));
                const PrometheusLabels base = ToXclLabels(entry.Labels);
                if (entry.Kind == PrometheusMetricKind::Histogram)
                {
                    for (SizeType i = 0; i < buckets.size(); ++i)
                    {
                        PrometheusLabels labels = base;
                        labels.Add(PrometheusLabel(String("le"),
                            PrometheusExporter::FormatValue(buckets[i])));
                        exporter.AddSample(family, entry.Kind, family + String("_bucket"),
                                           labels, entry.Buckets[i], help, 0, false, i, 0);
                    }
                    PrometheusLabels infiniteLabels = base;
                    infiniteLabels.Add(PrometheusLabel(String("le"), String("+Inf")));
                    exporter.AddSample(family, entry.Kind, family + String("_bucket"),
                                       infiniteLabels, entry.Count, help, 0, false,
                                       buckets.size(), 0);
                    exporter.AddSample(family, entry.Kind, family + String("_sum"),
                                       base, entry.Value, help, 0, false, 0, 1);
                    exporter.AddSample(family, entry.Kind, family + String("_count"),
                                       base, entry.Count, help, 0, false, 0, 2);
                }
                else
                {
                    exporter.AddSample(family, entry.Kind, family, base, entry.Value, help);
                }
            }
            return exporter.Render();
        }
    };
}
