#pragma once
// Extension/Batches/B0171_B0180.h
// 批次 171..180，每批 7 个扩展类型，合计 70 个类型。
// 由 Bridge/Tools/gen_expansion.py 生成；命名空间按批次隔离。

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <cstddef>
#include <utility>
#include <vector>

// ---------------------------------------------------------------------------
// 批次 171：Health · 健康探针与窗口统计
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0171
{
    /// <summary>健康探针与窗口统计 域的 HealthWindowMetric：定长滑动窗口统计器。</summary>
    class HealthWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit HealthWindowMetric(SizeType capacity = 293u) noexcept
            : capacity_(capacity < 293u ? capacity : 293u) {}

        /// <summary>取得窗口容量。</summary>
        /// <returns>容量值。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>取得当前窗口内样本数。</summary>
        /// <returns>样本数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return samples_.size(); }

        /// <summary>压入一个样本，超出容量时淘汰最旧样本。</summary>
        /// <param name="value">样本值。</param>
        void Push(Float64 value)
        {
            if (samples_.size() == capacity_)
            {
                sum_ -= samples_[head_];
                samples_[head_] = value;
                head_ = (head_ + 1u) % capacity_;
            }
            else
            {
                samples_.push_back(value);
            }
            sum_ += value;
            ++pushed_;
        }

        /// <summary>取得窗口内样本和。</summary>
        /// <returns>和；空窗口为 0。</returns>
        [[nodiscard]] Float64 Sum() const noexcept { return sum_; }

        /// <summary>取得窗口内平均值。</summary>
        /// <returns>平均值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Average() const noexcept
        {
            return samples_.empty() ? 0.0 : sum_ / static_cast<Float64>(samples_.size());
        }

        /// <summary>取得窗口内最小值。</summary>
        /// <returns>最小值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Min() const noexcept
        {
            if (samples_.empty()) { return 0.0; }
            Float64 best = SampleAt(0);
            for (SizeType i = 1; i < samples_.size(); ++i)
            {
                const Float64 value = SampleAt(i);
                if (value < best) { best = value; }
            }
            return best;
        }

        /// <summary>取得窗口内最大值。</summary>
        /// <returns>最大值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Max() const noexcept
        {
            if (samples_.empty()) { return 0.0; }
            Float64 best = SampleAt(0);
            for (SizeType i = 1; i < samples_.size(); ++i)
            {
                const Float64 value = SampleAt(i);
                if (value > best) { best = value; }
            }
            return best;
        }

        /// <summary>取得累计压入样本总数。</summary>
        /// <returns>总数。</returns>
        [[nodiscard]] SizeType TotalPushed() const noexcept { return pushed_; }

        /// <summary>清空窗口与累计计数。</summary>
        void Reset() noexcept
        {
            samples_.clear();
            head_ = 0;
            sum_ = 0.0;
            pushed_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "health"; }

    private:
        /// <summary>按逻辑顺序读取第 index 个样本。</summary>
        /// <param name="index">逻辑下标。</param>
        /// <returns>样本值。</returns>
        [[nodiscard]] Float64 SampleAt(SizeType index) const noexcept
        {
            return samples_[(head_ + index) % capacity_];
        }

        /// <summary>窗口容量。</summary>
        SizeType capacity_;
        /// <summary>环形缓冲。</summary>
        std::vector<Float64> samples_;
        /// <summary>最旧样本所在下标。</summary>
        SizeType head_ = 0;
        /// <summary>当前样本和。</summary>
        Float64 sum_ = 0.0;
        /// <summary>累计压入数。</summary>
        SizeType pushed_ = 0;
    };
    /// <summary>健康探针与窗口统计 域的 HealthKeyIndex：有界键索引与最近使用淘汰。</summary>
    class HealthKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit HealthKeyIndex(SizeType capacity = 293u) noexcept
            : capacity_(capacity < 293u ? capacity : 293u) {}

        /// <summary>取得容量。</summary>
        /// <returns>最大条目数。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>取得当前条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>取得命中次数。</summary>
        /// <returns>命中计数。</returns>
        [[nodiscard]] SizeType Hits() const noexcept { return hits_; }

        /// <summary>取得未命中次数。</summary>
        /// <returns>未命中计数。</returns>
        [[nodiscard]] SizeType Misses() const noexcept { return misses_; }

        /// <summary>插入或覆盖键值；满容量时淘汰最久未触碰条目。</summary>
        /// <param name="key">键名。</param>
        /// <param name="value">整数值。</param>
        void Put(const String& key, Int64 value)
        {
            for (Entry& entry : entries_)
            {
                if (entry.Key == key)
                {
                    entry.Value = value;
                    entry.Tick = ++clock_;
                    return;
                }
            }
            if (entries_.size() >= capacity_)
            {
                SizeType victim = 0;
                for (SizeType i = 1; i < entries_.size(); ++i)
                {
                    if (entries_[i].Tick < entries_[victim].Tick) { victim = i; }
                }
                entries_[victim] = Entry{ key, value, ++clock_ };
            }
            else
            {
                entries_.push_back(Entry{ key, value, ++clock_ });
            }
        }

        /// <summary>按键读取值并更新最近使用时间戳。</summary>
        /// <param name="key">键名。</param>
        /// <param name="output">输出值。</param>
        /// <returns>命中返回 true。</returns>
        bool Get(const String& key, Int64& output)
        {
            for (Entry& entry : entries_)
            {
                if (entry.Key == key)
                {
                    output = entry.Value;
                    entry.Tick = ++clock_;
                    ++hits_;
                    return true;
                }
            }
            ++misses_;
            return false;
        }

        /// <summary>删除指定键。</summary>
        /// <param name="key">键名。</param>
        /// <returns>删除成功返回 true。</returns>
        bool Remove(const String& key)
        {
            for (SizeType i = 0; i < entries_.size(); ++i)
            {
                if (entries_[i].Key == key)
                {
                    entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(i));
                    return true;
                }
            }
            return false;
        }

        /// <summary>清空全部条目与计数。</summary>
        void Clear() noexcept
        {
            entries_.clear();
            clock_ = 0;
            hits_ = 0;
            misses_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "health"; }

    private:
        /// <summary>索引条目。</summary>
        struct Entry final
        {
            /// <summary>键名。</summary>
            String Key;
            /// <summary>关联值。</summary>
            Int64 Value = 0;
            /// <summary>最近触碰时钟。</summary>
            UInt64 Tick = 0;
        };
        /// <summary>容量。</summary>
        SizeType capacity_;
        /// <summary>条目表。</summary>
        std::vector<Entry> entries_;
        /// <summary>逻辑时钟。</summary>
        UInt64 clock_ = 0;
        /// <summary>命中计数。</summary>
        SizeType hits_ = 0;
        /// <summary>未命中计数。</summary>
        SizeType misses_ = 0;
    };
    /// <summary>健康探针与窗口统计 域的 HealthRuleValidator：域标识符规则校验与归一化。</summary>
    class HealthRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit HealthRuleValidator(SizeType minLength = 1, SizeType maxLength = 293u) noexcept
            : min_(minLength), max_(maxLength < 293u ? maxLength : 293u) {}

        /// <summary>校验文本是否满足长度、字符集与首字符规则。</summary>
        /// <param name="text">待校验文本。</param>
        /// <returns>符合规则返回 true。</returns>
        [[nodiscard]] bool Validate(const String& text) const noexcept
        {
            if (text.Length() < min_ || text.Length() > max_) { return false; }
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                const bool alnum = (c >= 'a' && c <= 'z') ||
                                   (c >= 'A' && c <= 'Z') ||
                                   (c >= '0' && c <= '9');
                const bool extra = c == '_' || c == '-' || c == '.';
                if (!alnum && !extra) { return false; }
                if (i == 0 && c >= '0' && c <= '9') { return false; }
            }
            return true;
        }

        /// <summary>把文本归一化为小写并折叠连续分隔符。</summary>
        /// <param name="text">源文本。</param>
        /// <returns>归一化文本。</returns>
        [[nodiscard]] String Normalize(const String& text) const
        {
            StringBuilder b;
            bool lastSep = false;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                char c = text[i];
                if (c >= 'A' && c <= 'Z') { c = static_cast<char>(c - 'A' + 'a'); }
                const bool sep = c == '_' || c == '-' || c == '.';
                if (sep)
                {
                    if (!lastSep && !b.IsEmpty()) { b.Append('-'); }
                    lastSep = true;
                }
                else
                {
                    b.Append(c);
                    lastSep = false;
                }
            }
            return b.ToStringMove();
        }

        /// <summary>计算文本的简单 32 位校验值（供去重分桶）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>32 位无符号校验值。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

        /// <summary>取得长度区间文本。</summary>
        /// <returns>形如 "[min,max]" 的描述。</returns>
        [[nodiscard]] String RangeText() const
        {
            StringBuilder b;
            b.Append('[');
            b.Append(static_cast<UInt64>(min_));
            b.Append(',');
            b.Append(static_cast<UInt64>(max_));
            b.Append(']');
            return b.ToStringMove();
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "health"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>健康探针与窗口统计 域的 HealthTokenLexer：键值行词法分析器。</summary>
    class HealthTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit HealthTokenLexer(char separator = '=') noexcept : separator_(separator) {}

        /// <summary>取得分隔符。</summary>
        /// <returns>分隔符字符。</returns>
        [[nodiscard]] char Separator() const noexcept { return separator_; }

        /// <summary>把单行文本切分为最多 limit 个空白分隔的词元。</summary>
        /// <param name="line">输入行。</param>
        /// <returns>词元列表。</returns>
        [[nodiscard]] std::vector<String> Tokenize(const String& line) const
        {
            std::vector<String> tokens;
            SizeType i = 0;
            while (i < line.Length() && tokens.size() < 293u)
            {
                while (i < line.Length() && (line[i] == ' ' || line[i] == '\t')) { ++i; }
                const SizeType start = i;
                while (i < line.Length() && line[i] != ' ' && line[i] != '\t') { ++i; }
                if (i > start)
                {
                    tokens.push_back(line.SubString(start, i - start));
                }
            }
            return tokens;
        }

        /// <summary>解析一行 key=value 配置（跳过以 '#' 开头的注释行）。</summary>
        /// <param name="line">单行文本。</param>
        /// <param name="keyOut">输出键。</param>
        /// <param name="valueOut">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] bool ParsePair(const String& line, String& keyOut,
                                     String& valueOut) const
        {
            const String trimmed = Trim(line);
            if (trimmed.IsEmpty() || trimmed[0] == '#') { return false; }
            for (SizeType i = 0; i < trimmed.Length(); ++i)
            {
                if (trimmed[i] == separator_)
                {
                    keyOut = Trim(trimmed.SubString(0, i));
                    valueOut = Trim(trimmed.SubString(i + 1));
                    return !keyOut.IsEmpty();
                }
            }
            return false;
        }

        /// <summary>去除首尾空白字符。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>去空白后的文本。</returns>
        [[nodiscard]] static String Trim(const String& text)
        {
            SizeType start = 0;
            SizeType end = text.Length();
            while (start < end && (text[start] == ' ' || text[start] == '\t' ||
                                   text[start] == '\r' || text[start] == '\n'))
            {
                ++start;
            }
            while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t' ||
                                   text[end - 1] == '\r' || text[end - 1] == '\n'))
            {
                --end;
            }
            return text.SubString(start, end - start);
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "health"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>健康探针与窗口统计 域的 HealthScheduleQueue：按截止时间排序的任务队列。</summary>
    class HealthScheduleQueue final
    {
    public:
        /// <summary>任务项：截止时间、序号与负载。</summary>
        struct Task final
        {
            /// <summary>截止时间戳。</summary>
            Int64 Deadline = 0;
            /// <summary>入队序号（稳定排序）。</summary>
            UInt64 Sequence = 0;
            /// <summary>任务负载整数。</summary>
            Int64 Payload = 0;
        };

        /// <summary>构造空队列。</summary>
        HealthScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 293u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 293u) { return false; }
            tasks_.push_back(Task{ deadline, ++sequence_, payload });
            return true;
        }

        /// <summary>按截止时间弹出最早任务。</summary>
        /// <param name="output">输出任务。</param>
        /// <returns>队列非空返回 true。</returns>
        bool Pop(Task& output)
        {
            if (tasks_.empty()) { return false; }
            SizeType best = 0;
            for (SizeType i = 1; i < tasks_.size(); ++i)
            {
                const Task& candidate = tasks_[i];
                const Task& current = tasks_[best];
                if (candidate.Deadline < current.Deadline ||
                    (candidate.Deadline == current.Deadline &&
                     candidate.Sequence < current.Sequence))
                {
                    best = i;
                }
            }
            output = tasks_[best];
            tasks_.erase(tasks_.begin() + static_cast<std::ptrdiff_t>(best));
            return true;
        }

        /// <summary>弹出所有截止时间不晚于 now 的任务。</summary>
        /// <param name="now">当前时间。</param>
        /// <returns>弹出的任务列表。</returns>
        [[nodiscard]] std::vector<Task> Due(Int64 now)
        {
            std::vector<Task> result;
            Task item;
            while (Pop(item))
            {
                if (item.Deadline > now)
                {
                    Push(item.Deadline, item.Payload);
                    break;
                }
                result.push_back(item);
            }
            return result;
        }

        /// <summary>清空队列但保留序号计数器。</summary>
        void Clear() noexcept { tasks_.clear(); }

    private:
        /// <summary>任务容器。</summary>
        std::vector<Task> tasks_;
        /// <summary>入队序号。</summary>
        UInt64 sequence_ = 0;
    };
    /// <summary>健康探针与窗口统计 域的 HealthGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class HealthGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        HealthGridScan() noexcept = default;

        /// <summary>计算前缀和（原地放大 1 位：out[0]=0, out[i+1]=sum(0..i)）。</summary>
        /// <param name="values">输入序列。</param>
        /// <returns>长度为 values.size()+1 的前缀和。</returns>
        [[nodiscard]] static std::vector<Int64> PrefixSum(
            const std::vector<Int64>& values)
        {
            std::vector<Int64> result;
            result.reserve(values.size() + 1u);
            Int64 running = 0;
            result.push_back(0);
            for (Int64 value : values)
            {
                running += value;
                result.push_back(running);
            }
            return result;
        }

        /// <summary>滑动窗口最大值（单调队列 O(n)）。</summary>
        /// <param name="values">输入序列。</param>
        /// <param name="window">窗口大小。</param>
        /// <returns>长度为 max(0, n-window+1) 的窗口最大值。</returns>
        [[nodiscard]] static std::vector<Int64> SlidingMax(
            const std::vector<Int64>& values, SizeType window)
        {
            std::vector<Int64> result;
            if (window == 0 || window > values.size() || window > 293u)
            {
                return result;
            }
            // 双端队列用 [head, tail) 区间表示，避免 erase(begin()) 的搬移开销。
            std::vector<SizeType> deque;
            deque.reserve(values.size());
            SizeType head = 0;
            SizeType tail = 0;
            for (SizeType i = 0; i < values.size(); ++i)
            {
                while (tail > head && values[deque[tail - 1u]] <= values[i])
                {
                    --tail;
                }
                if (tail == deque.size()) { deque.push_back(i); }
                else { deque[tail] = i; }
                ++tail;
                if (deque[head] + window <= i) { ++head; }
                if (i + 1u >= window) { result.push_back(values[deque[head]]); }
            }
            return result;
        }

        /// <summary>统计区间内非负连续段数量。</summary>
        /// <param name="values">输入序列。</param>
        /// <returns>连续非负段个数。</returns>
        [[nodiscard]] static SizeType PositiveRuns(const std::vector<Int64>& values)
        {
            SizeType runs = 0;
            bool inRun = false;
            for (Int64 value : values)
            {
                if (value >= 0 && !inRun) { ++runs; inRun = true; }
                else if (value < 0) { inRun = false; }
            }
            return runs;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "health"; }
    };
    /// <summary>健康探针与窗口统计 域的 HealthStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class HealthStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit HealthStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 293u) { return false; }
            transitions_.push_back(Transition{ from, event, to });
            return true;
        }

        /// <summary>按事件触发状态转移并记录历史。</summary>
        /// <param name="event">事件编号。</param>
        /// <returns>存在合法转移返回 true。</returns>
        bool Trigger(Int32 event)
        {
            for (const Transition& transition : transitions_)
            {
                if (transition.From == current_ && transition.Event == event)
                {
                    history_.push_back(current_);
                    current_ = transition.To;
                    ++applied_;
                    return true;
                }
            }
            return false;
        }

        /// <summary>取得当前状态。</summary>
        /// <returns>状态编号。</returns>
        [[nodiscard]] Int32 State() const noexcept { return current_; }

        /// <summary>取得历史长度。</summary>
        /// <returns>历史记录条数。</returns>
        [[nodiscard]] SizeType HistoryCount() const noexcept { return history_.size(); }

        /// <summary>取得累计成功转移次数。</summary>
        /// <returns>转移次数。</returns>
        [[nodiscard]] SizeType Applied() const noexcept { return applied_; }

        /// <summary>读取指定步之前的状态。</summary>
        /// <param name="index">历史下标。</param>
        /// <returns>状态编号；越界返回 -1。</returns>
        [[nodiscard]] Int32 HistoryAt(SizeType index) const noexcept
        {
            return index < history_.size() ? history_[index] : -1;
        }

        /// <summary>重置状态并清空历史。</summary>
        /// <param name="state">新初始状态。</param>
        void Reset(Int32 state = 0) noexcept
        {
            current_ = state;
            history_.clear();
            applied_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "health"; }

    private:
        /// <summary>一条状态转移。</summary>
        struct Transition final
        {
            /// <summary>起始状态。</summary>
            Int32 From;
            /// <summary>触发事件。</summary>
            Int32 Event;
            /// <summary>目标状态。</summary>
            Int32 To;
        };
        /// <summary>转移表。</summary>
        std::vector<Transition> transitions_;
        /// <summary>当前状态。</summary>
        Int32 current_;
        /// <summary>状态历史。</summary>
        std::vector<Int32> history_;
        /// <summary>成功转移计数。</summary>
        SizeType applied_ = 0;
    };
}

// ---------------------------------------------------------------------------
// 批次 172：Config · 分层配置键与默认值
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0172
{
    /// <summary>分层配置键与默认值 域的 ConfigWindowMetric：定长滑动窗口统计器。</summary>
    class ConfigWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit ConfigWindowMetric(SizeType capacity = 310u) noexcept
            : capacity_(capacity < 310u ? capacity : 310u) {}

        /// <summary>取得窗口容量。</summary>
        /// <returns>容量值。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>取得当前窗口内样本数。</summary>
        /// <returns>样本数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return samples_.size(); }

        /// <summary>压入一个样本，超出容量时淘汰最旧样本。</summary>
        /// <param name="value">样本值。</param>
        void Push(Float64 value)
        {
            if (samples_.size() == capacity_)
            {
                sum_ -= samples_[head_];
                samples_[head_] = value;
                head_ = (head_ + 1u) % capacity_;
            }
            else
            {
                samples_.push_back(value);
            }
            sum_ += value;
            ++pushed_;
        }

        /// <summary>取得窗口内样本和。</summary>
        /// <returns>和；空窗口为 0。</returns>
        [[nodiscard]] Float64 Sum() const noexcept { return sum_; }

        /// <summary>取得窗口内平均值。</summary>
        /// <returns>平均值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Average() const noexcept
        {
            return samples_.empty() ? 0.0 : sum_ / static_cast<Float64>(samples_.size());
        }

        /// <summary>取得窗口内最小值。</summary>
        /// <returns>最小值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Min() const noexcept
        {
            if (samples_.empty()) { return 0.0; }
            Float64 best = SampleAt(0);
            for (SizeType i = 1; i < samples_.size(); ++i)
            {
                const Float64 value = SampleAt(i);
                if (value < best) { best = value; }
            }
            return best;
        }

        /// <summary>取得窗口内最大值。</summary>
        /// <returns>最大值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Max() const noexcept
        {
            if (samples_.empty()) { return 0.0; }
            Float64 best = SampleAt(0);
            for (SizeType i = 1; i < samples_.size(); ++i)
            {
                const Float64 value = SampleAt(i);
                if (value > best) { best = value; }
            }
            return best;
        }

        /// <summary>取得累计压入样本总数。</summary>
        /// <returns>总数。</returns>
        [[nodiscard]] SizeType TotalPushed() const noexcept { return pushed_; }

        /// <summary>清空窗口与累计计数。</summary>
        void Reset() noexcept
        {
            samples_.clear();
            head_ = 0;
            sum_ = 0.0;
            pushed_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "config"; }

    private:
        /// <summary>按逻辑顺序读取第 index 个样本。</summary>
        /// <param name="index">逻辑下标。</param>
        /// <returns>样本值。</returns>
        [[nodiscard]] Float64 SampleAt(SizeType index) const noexcept
        {
            return samples_[(head_ + index) % capacity_];
        }

        /// <summary>窗口容量。</summary>
        SizeType capacity_;
        /// <summary>环形缓冲。</summary>
        std::vector<Float64> samples_;
        /// <summary>最旧样本所在下标。</summary>
        SizeType head_ = 0;
        /// <summary>当前样本和。</summary>
        Float64 sum_ = 0.0;
        /// <summary>累计压入数。</summary>
        SizeType pushed_ = 0;
    };
    /// <summary>分层配置键与默认值 域的 ConfigKeyIndex：有界键索引与最近使用淘汰。</summary>
    class ConfigKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit ConfigKeyIndex(SizeType capacity = 310u) noexcept
            : capacity_(capacity < 310u ? capacity : 310u) {}

        /// <summary>取得容量。</summary>
        /// <returns>最大条目数。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>取得当前条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>取得命中次数。</summary>
        /// <returns>命中计数。</returns>
        [[nodiscard]] SizeType Hits() const noexcept { return hits_; }

        /// <summary>取得未命中次数。</summary>
        /// <returns>未命中计数。</returns>
        [[nodiscard]] SizeType Misses() const noexcept { return misses_; }

        /// <summary>插入或覆盖键值；满容量时淘汰最久未触碰条目。</summary>
        /// <param name="key">键名。</param>
        /// <param name="value">整数值。</param>
        void Put(const String& key, Int64 value)
        {
            for (Entry& entry : entries_)
            {
                if (entry.Key == key)
                {
                    entry.Value = value;
                    entry.Tick = ++clock_;
                    return;
                }
            }
            if (entries_.size() >= capacity_)
            {
                SizeType victim = 0;
                for (SizeType i = 1; i < entries_.size(); ++i)
                {
                    if (entries_[i].Tick < entries_[victim].Tick) { victim = i; }
                }
                entries_[victim] = Entry{ key, value, ++clock_ };
            }
            else
            {
                entries_.push_back(Entry{ key, value, ++clock_ });
            }
        }

        /// <summary>按键读取值并更新最近使用时间戳。</summary>
        /// <param name="key">键名。</param>
        /// <param name="output">输出值。</param>
        /// <returns>命中返回 true。</returns>
        bool Get(const String& key, Int64& output)
        {
            for (Entry& entry : entries_)
            {
                if (entry.Key == key)
                {
                    output = entry.Value;
                    entry.Tick = ++clock_;
                    ++hits_;
                    return true;
                }
            }
            ++misses_;
            return false;
        }

        /// <summary>删除指定键。</summary>
        /// <param name="key">键名。</param>
        /// <returns>删除成功返回 true。</returns>
        bool Remove(const String& key)
        {
            for (SizeType i = 0; i < entries_.size(); ++i)
            {
                if (entries_[i].Key == key)
                {
                    entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(i));
                    return true;
                }
            }
            return false;
        }

        /// <summary>清空全部条目与计数。</summary>
        void Clear() noexcept
        {
            entries_.clear();
            clock_ = 0;
            hits_ = 0;
            misses_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "config"; }

    private:
        /// <summary>索引条目。</summary>
        struct Entry final
        {
            /// <summary>键名。</summary>
            String Key;
            /// <summary>关联值。</summary>
            Int64 Value = 0;
            /// <summary>最近触碰时钟。</summary>
            UInt64 Tick = 0;
        };
        /// <summary>容量。</summary>
        SizeType capacity_;
        /// <summary>条目表。</summary>
        std::vector<Entry> entries_;
        /// <summary>逻辑时钟。</summary>
        UInt64 clock_ = 0;
        /// <summary>命中计数。</summary>
        SizeType hits_ = 0;
        /// <summary>未命中计数。</summary>
        SizeType misses_ = 0;
    };
    /// <summary>分层配置键与默认值 域的 ConfigRuleValidator：域标识符规则校验与归一化。</summary>
    class ConfigRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit ConfigRuleValidator(SizeType minLength = 1, SizeType maxLength = 310u) noexcept
            : min_(minLength), max_(maxLength < 310u ? maxLength : 310u) {}

        /// <summary>校验文本是否满足长度、字符集与首字符规则。</summary>
        /// <param name="text">待校验文本。</param>
        /// <returns>符合规则返回 true。</returns>
        [[nodiscard]] bool Validate(const String& text) const noexcept
        {
            if (text.Length() < min_ || text.Length() > max_) { return false; }
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                const bool alnum = (c >= 'a' && c <= 'z') ||
                                   (c >= 'A' && c <= 'Z') ||
                                   (c >= '0' && c <= '9');
                const bool extra = c == '_' || c == '-' || c == '.';
                if (!alnum && !extra) { return false; }
                if (i == 0 && c >= '0' && c <= '9') { return false; }
            }
            return true;
        }

        /// <summary>把文本归一化为小写并折叠连续分隔符。</summary>
        /// <param name="text">源文本。</param>
        /// <returns>归一化文本。</returns>
        [[nodiscard]] String Normalize(const String& text) const
        {
            StringBuilder b;
            bool lastSep = false;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                char c = text[i];
                if (c >= 'A' && c <= 'Z') { c = static_cast<char>(c - 'A' + 'a'); }
                const bool sep = c == '_' || c == '-' || c == '.';
                if (sep)
                {
                    if (!lastSep && !b.IsEmpty()) { b.Append('-'); }
                    lastSep = true;
                }
                else
                {
                    b.Append(c);
                    lastSep = false;
                }
            }
            return b.ToStringMove();
        }

        /// <summary>计算文本的简单 32 位校验值（供去重分桶）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>32 位无符号校验值。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

        /// <summary>取得长度区间文本。</summary>
        /// <returns>形如 "[min,max]" 的描述。</returns>
        [[nodiscard]] String RangeText() const
        {
            StringBuilder b;
            b.Append('[');
            b.Append(static_cast<UInt64>(min_));
            b.Append(',');
            b.Append(static_cast<UInt64>(max_));
            b.Append(']');
            return b.ToStringMove();
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "config"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>分层配置键与默认值 域的 ConfigTokenLexer：键值行词法分析器。</summary>
    class ConfigTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit ConfigTokenLexer(char separator = '=') noexcept : separator_(separator) {}

        /// <summary>取得分隔符。</summary>
        /// <returns>分隔符字符。</returns>
        [[nodiscard]] char Separator() const noexcept { return separator_; }

        /// <summary>把单行文本切分为最多 limit 个空白分隔的词元。</summary>
        /// <param name="line">输入行。</param>
        /// <returns>词元列表。</returns>
        [[nodiscard]] std::vector<String> Tokenize(const String& line) const
        {
            std::vector<String> tokens;
            SizeType i = 0;
            while (i < line.Length() && tokens.size() < 310u)
            {
                while (i < line.Length() && (line[i] == ' ' || line[i] == '\t')) { ++i; }
                const SizeType start = i;
                while (i < line.Length() && line[i] != ' ' && line[i] != '\t') { ++i; }
                if (i > start)
                {
                    tokens.push_back(line.SubString(start, i - start));
                }
            }
            return tokens;
        }

        /// <summary>解析一行 key=value 配置（跳过以 '#' 开头的注释行）。</summary>
        /// <param name="line">单行文本。</param>
        /// <param name="keyOut">输出键。</param>
        /// <param name="valueOut">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] bool ParsePair(const String& line, String& keyOut,
                                     String& valueOut) const
        {
            const String trimmed = Trim(line);
            if (trimmed.IsEmpty() || trimmed[0] == '#') { return false; }
            for (SizeType i = 0; i < trimmed.Length(); ++i)
            {
                if (trimmed[i] == separator_)
                {
                    keyOut = Trim(trimmed.SubString(0, i));
                    valueOut = Trim(trimmed.SubString(i + 1));
                    return !keyOut.IsEmpty();
                }
            }
            return false;
        }

        /// <summary>去除首尾空白字符。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>去空白后的文本。</returns>
        [[nodiscard]] static String Trim(const String& text)
        {
            SizeType start = 0;
            SizeType end = text.Length();
            while (start < end && (text[start] == ' ' || text[start] == '\t' ||
                                   text[start] == '\r' || text[start] == '\n'))
            {
                ++start;
            }
            while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t' ||
                                   text[end - 1] == '\r' || text[end - 1] == '\n'))
            {
                --end;
            }
            return text.SubString(start, end - start);
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "config"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>分层配置键与默认值 域的 ConfigScheduleQueue：按截止时间排序的任务队列。</summary>
    class ConfigScheduleQueue final
    {
    public:
        /// <summary>任务项：截止时间、序号与负载。</summary>
        struct Task final
        {
            /// <summary>截止时间戳。</summary>
            Int64 Deadline = 0;
            /// <summary>入队序号（稳定排序）。</summary>
            UInt64 Sequence = 0;
            /// <summary>任务负载整数。</summary>
            Int64 Payload = 0;
        };

        /// <summary>构造空队列。</summary>
        ConfigScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 310u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 310u) { return false; }
            tasks_.push_back(Task{ deadline, ++sequence_, payload });
            return true;
        }

        /// <summary>按截止时间弹出最早任务。</summary>
        /// <param name="output">输出任务。</param>
        /// <returns>队列非空返回 true。</returns>
        bool Pop(Task& output)
        {
            if (tasks_.empty()) { return false; }
            SizeType best = 0;
            for (SizeType i = 1; i < tasks_.size(); ++i)
            {
                const Task& candidate = tasks_[i];
                const Task& current = tasks_[best];
                if (candidate.Deadline < current.Deadline ||
                    (candidate.Deadline == current.Deadline &&
                     candidate.Sequence < current.Sequence))
                {
                    best = i;
                }
            }
            output = tasks_[best];
            tasks_.erase(tasks_.begin() + static_cast<std::ptrdiff_t>(best));
            return true;
        }

        /// <summary>弹出所有截止时间不晚于 now 的任务。</summary>
        /// <param name="now">当前时间。</param>
        /// <returns>弹出的任务列表。</returns>
        [[nodiscard]] std::vector<Task> Due(Int64 now)
        {
            std::vector<Task> result;
            Task item;
            while (Pop(item))
            {
                if (item.Deadline > now)
                {
                    Push(item.Deadline, item.Payload);
                    break;
                }
                result.push_back(item);
            }
            return result;
        }

        /// <summary>清空队列但保留序号计数器。</summary>
        void Clear() noexcept { tasks_.clear(); }

    private:
        /// <summary>任务容器。</summary>
        std::vector<Task> tasks_;
        /// <summary>入队序号。</summary>
        UInt64 sequence_ = 0;
    };
    /// <summary>分层配置键与默认值 域的 ConfigGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class ConfigGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        ConfigGridScan() noexcept = default;

        /// <summary>计算前缀和（原地放大 1 位：out[0]=0, out[i+1]=sum(0..i)）。</summary>
        /// <param name="values">输入序列。</param>
        /// <returns>长度为 values.size()+1 的前缀和。</returns>
        [[nodiscard]] static std::vector<Int64> PrefixSum(
            const std::vector<Int64>& values)
        {
            std::vector<Int64> result;
            result.reserve(values.size() + 1u);
            Int64 running = 0;
            result.push_back(0);
            for (Int64 value : values)
            {
                running += value;
                result.push_back(running);
            }
            return result;
        }

        /// <summary>滑动窗口最大值（单调队列 O(n)）。</summary>
        /// <param name="values">输入序列。</param>
        /// <param name="window">窗口大小。</param>
        /// <returns>长度为 max(0, n-window+1) 的窗口最大值。</returns>
        [[nodiscard]] static std::vector<Int64> SlidingMax(
            const std::vector<Int64>& values, SizeType window)
        {
            std::vector<Int64> result;
            if (window == 0 || window > values.size() || window > 310u)
            {
                return result;
            }
            // 双端队列用 [head, tail) 区间表示，避免 erase(begin()) 的搬移开销。
            std::vector<SizeType> deque;
            deque.reserve(values.size());
            SizeType head = 0;
            SizeType tail = 0;
            for (SizeType i = 0; i < values.size(); ++i)
            {
                while (tail > head && values[deque[tail - 1u]] <= values[i])
                {
                    --tail;
                }
                if (tail == deque.size()) { deque.push_back(i); }
                else { deque[tail] = i; }
                ++tail;
                if (deque[head] + window <= i) { ++head; }
                if (i + 1u >= window) { result.push_back(values[deque[head]]); }
            }
            return result;
        }

        /// <summary>统计区间内非负连续段数量。</summary>
        /// <param name="values">输入序列。</param>
        /// <returns>连续非负段个数。</returns>
        [[nodiscard]] static SizeType PositiveRuns(const std::vector<Int64>& values)
        {
            SizeType runs = 0;
            bool inRun = false;
            for (Int64 value : values)
            {
                if (value >= 0 && !inRun) { ++runs; inRun = true; }
                else if (value < 0) { inRun = false; }
            }
            return runs;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "config"; }
    };
    /// <summary>分层配置键与默认值 域的 ConfigStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class ConfigStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit ConfigStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 310u) { return false; }
            transitions_.push_back(Transition{ from, event, to });
            return true;
        }

        /// <summary>按事件触发状态转移并记录历史。</summary>
        /// <param name="event">事件编号。</param>
        /// <returns>存在合法转移返回 true。</returns>
        bool Trigger(Int32 event)
        {
            for (const Transition& transition : transitions_)
            {
                if (transition.From == current_ && transition.Event == event)
                {
                    history_.push_back(current_);
                    current_ = transition.To;
                    ++applied_;
                    return true;
                }
            }
            return false;
        }

        /// <summary>取得当前状态。</summary>
        /// <returns>状态编号。</returns>
        [[nodiscard]] Int32 State() const noexcept { return current_; }

        /// <summary>取得历史长度。</summary>
        /// <returns>历史记录条数。</returns>
        [[nodiscard]] SizeType HistoryCount() const noexcept { return history_.size(); }

        /// <summary>取得累计成功转移次数。</summary>
        /// <returns>转移次数。</returns>
        [[nodiscard]] SizeType Applied() const noexcept { return applied_; }

        /// <summary>读取指定步之前的状态。</summary>
        /// <param name="index">历史下标。</param>
        /// <returns>状态编号；越界返回 -1。</returns>
        [[nodiscard]] Int32 HistoryAt(SizeType index) const noexcept
        {
            return index < history_.size() ? history_[index] : -1;
        }

        /// <summary>重置状态并清空历史。</summary>
        /// <param name="state">新初始状态。</param>
        void Reset(Int32 state = 0) noexcept
        {
            current_ = state;
            history_.clear();
            applied_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "config"; }

    private:
        /// <summary>一条状态转移。</summary>
        struct Transition final
        {
            /// <summary>起始状态。</summary>
            Int32 From;
            /// <summary>触发事件。</summary>
            Int32 Event;
            /// <summary>目标状态。</summary>
            Int32 To;
        };
        /// <summary>转移表。</summary>
        std::vector<Transition> transitions_;
        /// <summary>当前状态。</summary>
        Int32 current_;
        /// <summary>状态历史。</summary>
        std::vector<Int32> history_;
        /// <summary>成功转移计数。</summary>
        SizeType applied_ = 0;
    };
}

// ---------------------------------------------------------------------------
// 批次 173：Env · 环境变量行解析
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0173
{
    /// <summary>环境变量行解析 域的 EnvWindowMetric：定长滑动窗口统计器。</summary>
    class EnvWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit EnvWindowMetric(SizeType capacity = 306u) noexcept
            : capacity_(capacity < 306u ? capacity : 306u) {}

        /// <summary>取得窗口容量。</summary>
        /// <returns>容量值。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>取得当前窗口内样本数。</summary>
        /// <returns>样本数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return samples_.size(); }

        /// <summary>压入一个样本，超出容量时淘汰最旧样本。</summary>
        /// <param name="value">样本值。</param>
        void Push(Float64 value)
        {
            if (samples_.size() == capacity_)
            {
                sum_ -= samples_[head_];
                samples_[head_] = value;
                head_ = (head_ + 1u) % capacity_;
            }
            else
            {
                samples_.push_back(value);
            }
            sum_ += value;
            ++pushed_;
        }

        /// <summary>取得窗口内样本和。</summary>
        /// <returns>和；空窗口为 0。</returns>
        [[nodiscard]] Float64 Sum() const noexcept { return sum_; }

        /// <summary>取得窗口内平均值。</summary>
        /// <returns>平均值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Average() const noexcept
        {
            return samples_.empty() ? 0.0 : sum_ / static_cast<Float64>(samples_.size());
        }

        /// <summary>取得窗口内最小值。</summary>
        /// <returns>最小值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Min() const noexcept
        {
            if (samples_.empty()) { return 0.0; }
            Float64 best = SampleAt(0);
            for (SizeType i = 1; i < samples_.size(); ++i)
            {
                const Float64 value = SampleAt(i);
                if (value < best) { best = value; }
            }
            return best;
        }

        /// <summary>取得窗口内最大值。</summary>
        /// <returns>最大值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Max() const noexcept
        {
            if (samples_.empty()) { return 0.0; }
            Float64 best = SampleAt(0);
            for (SizeType i = 1; i < samples_.size(); ++i)
            {
                const Float64 value = SampleAt(i);
                if (value > best) { best = value; }
            }
            return best;
        }

        /// <summary>取得累计压入样本总数。</summary>
        /// <returns>总数。</returns>
        [[nodiscard]] SizeType TotalPushed() const noexcept { return pushed_; }

        /// <summary>清空窗口与累计计数。</summary>
        void Reset() noexcept
        {
            samples_.clear();
            head_ = 0;
            sum_ = 0.0;
            pushed_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "env"; }

    private:
        /// <summary>按逻辑顺序读取第 index 个样本。</summary>
        /// <param name="index">逻辑下标。</param>
        /// <returns>样本值。</returns>
        [[nodiscard]] Float64 SampleAt(SizeType index) const noexcept
        {
            return samples_[(head_ + index) % capacity_];
        }

        /// <summary>窗口容量。</summary>
        SizeType capacity_;
        /// <summary>环形缓冲。</summary>
        std::vector<Float64> samples_;
        /// <summary>最旧样本所在下标。</summary>
        SizeType head_ = 0;
        /// <summary>当前样本和。</summary>
        Float64 sum_ = 0.0;
        /// <summary>累计压入数。</summary>
        SizeType pushed_ = 0;
    };
    /// <summary>环境变量行解析 域的 EnvKeyIndex：有界键索引与最近使用淘汰。</summary>
    class EnvKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit EnvKeyIndex(SizeType capacity = 306u) noexcept
            : capacity_(capacity < 306u ? capacity : 306u) {}

        /// <summary>取得容量。</summary>
        /// <returns>最大条目数。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>取得当前条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>取得命中次数。</summary>
        /// <returns>命中计数。</returns>
        [[nodiscard]] SizeType Hits() const noexcept { return hits_; }

        /// <summary>取得未命中次数。</summary>
        /// <returns>未命中计数。</returns>
        [[nodiscard]] SizeType Misses() const noexcept { return misses_; }

        /// <summary>插入或覆盖键值；满容量时淘汰最久未触碰条目。</summary>
        /// <param name="key">键名。</param>
        /// <param name="value">整数值。</param>
        void Put(const String& key, Int64 value)
        {
            for (Entry& entry : entries_)
            {
                if (entry.Key == key)
                {
                    entry.Value = value;
                    entry.Tick = ++clock_;
                    return;
                }
            }
            if (entries_.size() >= capacity_)
            {
                SizeType victim = 0;
                for (SizeType i = 1; i < entries_.size(); ++i)
                {
                    if (entries_[i].Tick < entries_[victim].Tick) { victim = i; }
                }
                entries_[victim] = Entry{ key, value, ++clock_ };
            }
            else
            {
                entries_.push_back(Entry{ key, value, ++clock_ });
            }
        }

        /// <summary>按键读取值并更新最近使用时间戳。</summary>
        /// <param name="key">键名。</param>
        /// <param name="output">输出值。</param>
        /// <returns>命中返回 true。</returns>
        bool Get(const String& key, Int64& output)
        {
            for (Entry& entry : entries_)
            {
                if (entry.Key == key)
                {
                    output = entry.Value;
                    entry.Tick = ++clock_;
                    ++hits_;
                    return true;
                }
            }
            ++misses_;
            return false;
        }

        /// <summary>删除指定键。</summary>
        /// <param name="key">键名。</param>
        /// <returns>删除成功返回 true。</returns>
        bool Remove(const String& key)
        {
            for (SizeType i = 0; i < entries_.size(); ++i)
            {
                if (entries_[i].Key == key)
                {
                    entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(i));
                    return true;
                }
            }
            return false;
        }

        /// <summary>清空全部条目与计数。</summary>
        void Clear() noexcept
        {
            entries_.clear();
            clock_ = 0;
            hits_ = 0;
            misses_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "env"; }

    private:
        /// <summary>索引条目。</summary>
        struct Entry final
        {
            /// <summary>键名。</summary>
            String Key;
            /// <summary>关联值。</summary>
            Int64 Value = 0;
            /// <summary>最近触碰时钟。</summary>
            UInt64 Tick = 0;
        };
        /// <summary>容量。</summary>
        SizeType capacity_;
        /// <summary>条目表。</summary>
        std::vector<Entry> entries_;
        /// <summary>逻辑时钟。</summary>
        UInt64 clock_ = 0;
        /// <summary>命中计数。</summary>
        SizeType hits_ = 0;
        /// <summary>未命中计数。</summary>
        SizeType misses_ = 0;
    };
    /// <summary>环境变量行解析 域的 EnvRuleValidator：域标识符规则校验与归一化。</summary>
    class EnvRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit EnvRuleValidator(SizeType minLength = 1, SizeType maxLength = 306u) noexcept
            : min_(minLength), max_(maxLength < 306u ? maxLength : 306u) {}

        /// <summary>校验文本是否满足长度、字符集与首字符规则。</summary>
        /// <param name="text">待校验文本。</param>
        /// <returns>符合规则返回 true。</returns>
        [[nodiscard]] bool Validate(const String& text) const noexcept
        {
            if (text.Length() < min_ || text.Length() > max_) { return false; }
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                const bool alnum = (c >= 'a' && c <= 'z') ||
                                   (c >= 'A' && c <= 'Z') ||
                                   (c >= '0' && c <= '9');
                const bool extra = c == '_' || c == '-' || c == '.';
                if (!alnum && !extra) { return false; }
                if (i == 0 && c >= '0' && c <= '9') { return false; }
            }
            return true;
        }

        /// <summary>把文本归一化为小写并折叠连续分隔符。</summary>
        /// <param name="text">源文本。</param>
        /// <returns>归一化文本。</returns>
        [[nodiscard]] String Normalize(const String& text) const
        {
            StringBuilder b;
            bool lastSep = false;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                char c = text[i];
                if (c >= 'A' && c <= 'Z') { c = static_cast<char>(c - 'A' + 'a'); }
                const bool sep = c == '_' || c == '-' || c == '.';
                if (sep)
                {
                    if (!lastSep && !b.IsEmpty()) { b.Append('-'); }
                    lastSep = true;
                }
                else
                {
                    b.Append(c);
                    lastSep = false;
                }
            }
            return b.ToStringMove();
        }

        /// <summary>计算文本的简单 32 位校验值（供去重分桶）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>32 位无符号校验值。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

        /// <summary>取得长度区间文本。</summary>
        /// <returns>形如 "[min,max]" 的描述。</returns>
        [[nodiscard]] String RangeText() const
        {
            StringBuilder b;
            b.Append('[');
            b.Append(static_cast<UInt64>(min_));
            b.Append(',');
            b.Append(static_cast<UInt64>(max_));
            b.Append(']');
            return b.ToStringMove();
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "env"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>环境变量行解析 域的 EnvTokenLexer：键值行词法分析器。</summary>
    class EnvTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit EnvTokenLexer(char separator = '=') noexcept : separator_(separator) {}

        /// <summary>取得分隔符。</summary>
        /// <returns>分隔符字符。</returns>
        [[nodiscard]] char Separator() const noexcept { return separator_; }

        /// <summary>把单行文本切分为最多 limit 个空白分隔的词元。</summary>
        /// <param name="line">输入行。</param>
        /// <returns>词元列表。</returns>
        [[nodiscard]] std::vector<String> Tokenize(const String& line) const
        {
            std::vector<String> tokens;
            SizeType i = 0;
            while (i < line.Length() && tokens.size() < 306u)
            {
                while (i < line.Length() && (line[i] == ' ' || line[i] == '\t')) { ++i; }
                const SizeType start = i;
                while (i < line.Length() && line[i] != ' ' && line[i] != '\t') { ++i; }
                if (i > start)
                {
                    tokens.push_back(line.SubString(start, i - start));
                }
            }
            return tokens;
        }

        /// <summary>解析一行 key=value 配置（跳过以 '#' 开头的注释行）。</summary>
        /// <param name="line">单行文本。</param>
        /// <param name="keyOut">输出键。</param>
        /// <param name="valueOut">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] bool ParsePair(const String& line, String& keyOut,
                                     String& valueOut) const
        {
            const String trimmed = Trim(line);
            if (trimmed.IsEmpty() || trimmed[0] == '#') { return false; }
            for (SizeType i = 0; i < trimmed.Length(); ++i)
            {
                if (trimmed[i] == separator_)
                {
                    keyOut = Trim(trimmed.SubString(0, i));
                    valueOut = Trim(trimmed.SubString(i + 1));
                    return !keyOut.IsEmpty();
                }
            }
            return false;
        }

        /// <summary>去除首尾空白字符。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>去空白后的文本。</returns>
        [[nodiscard]] static String Trim(const String& text)
        {
            SizeType start = 0;
            SizeType end = text.Length();
            while (start < end && (text[start] == ' ' || text[start] == '\t' ||
                                   text[start] == '\r' || text[start] == '\n'))
            {
                ++start;
            }
            while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t' ||
                                   text[end - 1] == '\r' || text[end - 1] == '\n'))
            {
                --end;
            }
            return text.SubString(start, end - start);
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "env"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>环境变量行解析 域的 EnvScheduleQueue：按截止时间排序的任务队列。</summary>
    class EnvScheduleQueue final
    {
    public:
        /// <summary>任务项：截止时间、序号与负载。</summary>
        struct Task final
        {
            /// <summary>截止时间戳。</summary>
            Int64 Deadline = 0;
            /// <summary>入队序号（稳定排序）。</summary>
            UInt64 Sequence = 0;
            /// <summary>任务负载整数。</summary>
            Int64 Payload = 0;
        };

        /// <summary>构造空队列。</summary>
        EnvScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 306u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 306u) { return false; }
            tasks_.push_back(Task{ deadline, ++sequence_, payload });
            return true;
        }

        /// <summary>按截止时间弹出最早任务。</summary>
        /// <param name="output">输出任务。</param>
        /// <returns>队列非空返回 true。</returns>
        bool Pop(Task& output)
        {
            if (tasks_.empty()) { return false; }
            SizeType best = 0;
            for (SizeType i = 1; i < tasks_.size(); ++i)
            {
                const Task& candidate = tasks_[i];
                const Task& current = tasks_[best];
                if (candidate.Deadline < current.Deadline ||
                    (candidate.Deadline == current.Deadline &&
                     candidate.Sequence < current.Sequence))
                {
                    best = i;
                }
            }
            output = tasks_[best];
            tasks_.erase(tasks_.begin() + static_cast<std::ptrdiff_t>(best));
            return true;
        }

        /// <summary>弹出所有截止时间不晚于 now 的任务。</summary>
        /// <param name="now">当前时间。</param>
        /// <returns>弹出的任务列表。</returns>
        [[nodiscard]] std::vector<Task> Due(Int64 now)
        {
            std::vector<Task> result;
            Task item;
            while (Pop(item))
            {
                if (item.Deadline > now)
                {
                    Push(item.Deadline, item.Payload);
                    break;
                }
                result.push_back(item);
            }
            return result;
        }

        /// <summary>清空队列但保留序号计数器。</summary>
        void Clear() noexcept { tasks_.clear(); }

    private:
        /// <summary>任务容器。</summary>
        std::vector<Task> tasks_;
        /// <summary>入队序号。</summary>
        UInt64 sequence_ = 0;
    };
    /// <summary>环境变量行解析 域的 EnvGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class EnvGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        EnvGridScan() noexcept = default;

        /// <summary>计算前缀和（原地放大 1 位：out[0]=0, out[i+1]=sum(0..i)）。</summary>
        /// <param name="values">输入序列。</param>
        /// <returns>长度为 values.size()+1 的前缀和。</returns>
        [[nodiscard]] static std::vector<Int64> PrefixSum(
            const std::vector<Int64>& values)
        {
            std::vector<Int64> result;
            result.reserve(values.size() + 1u);
            Int64 running = 0;
            result.push_back(0);
            for (Int64 value : values)
            {
                running += value;
                result.push_back(running);
            }
            return result;
        }

        /// <summary>滑动窗口最大值（单调队列 O(n)）。</summary>
        /// <param name="values">输入序列。</param>
        /// <param name="window">窗口大小。</param>
        /// <returns>长度为 max(0, n-window+1) 的窗口最大值。</returns>
        [[nodiscard]] static std::vector<Int64> SlidingMax(
            const std::vector<Int64>& values, SizeType window)
        {
            std::vector<Int64> result;
            if (window == 0 || window > values.size() || window > 306u)
            {
                return result;
            }
            // 双端队列用 [head, tail) 区间表示，避免 erase(begin()) 的搬移开销。
            std::vector<SizeType> deque;
            deque.reserve(values.size());
            SizeType head = 0;
            SizeType tail = 0;
            for (SizeType i = 0; i < values.size(); ++i)
            {
                while (tail > head && values[deque[tail - 1u]] <= values[i])
                {
                    --tail;
                }
                if (tail == deque.size()) { deque.push_back(i); }
                else { deque[tail] = i; }
                ++tail;
                if (deque[head] + window <= i) { ++head; }
                if (i + 1u >= window) { result.push_back(values[deque[head]]); }
            }
            return result;
        }

        /// <summary>统计区间内非负连续段数量。</summary>
        /// <param name="values">输入序列。</param>
        /// <returns>连续非负段个数。</returns>
        [[nodiscard]] static SizeType PositiveRuns(const std::vector<Int64>& values)
        {
            SizeType runs = 0;
            bool inRun = false;
            for (Int64 value : values)
            {
                if (value >= 0 && !inRun) { ++runs; inRun = true; }
                else if (value < 0) { inRun = false; }
            }
            return runs;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "env"; }
    };
    /// <summary>环境变量行解析 域的 EnvStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class EnvStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit EnvStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 306u) { return false; }
            transitions_.push_back(Transition{ from, event, to });
            return true;
        }

        /// <summary>按事件触发状态转移并记录历史。</summary>
        /// <param name="event">事件编号。</param>
        /// <returns>存在合法转移返回 true。</returns>
        bool Trigger(Int32 event)
        {
            for (const Transition& transition : transitions_)
            {
                if (transition.From == current_ && transition.Event == event)
                {
                    history_.push_back(current_);
                    current_ = transition.To;
                    ++applied_;
                    return true;
                }
            }
            return false;
        }

        /// <summary>取得当前状态。</summary>
        /// <returns>状态编号。</returns>
        [[nodiscard]] Int32 State() const noexcept { return current_; }

        /// <summary>取得历史长度。</summary>
        /// <returns>历史记录条数。</returns>
        [[nodiscard]] SizeType HistoryCount() const noexcept { return history_.size(); }

        /// <summary>取得累计成功转移次数。</summary>
        /// <returns>转移次数。</returns>
        [[nodiscard]] SizeType Applied() const noexcept { return applied_; }

        /// <summary>读取指定步之前的状态。</summary>
        /// <param name="index">历史下标。</param>
        /// <returns>状态编号；越界返回 -1。</returns>
        [[nodiscard]] Int32 HistoryAt(SizeType index) const noexcept
        {
            return index < history_.size() ? history_[index] : -1;
        }

        /// <summary>重置状态并清空历史。</summary>
        /// <param name="state">新初始状态。</param>
        void Reset(Int32 state = 0) noexcept
        {
            current_ = state;
            history_.clear();
            applied_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "env"; }

    private:
        /// <summary>一条状态转移。</summary>
        struct Transition final
        {
            /// <summary>起始状态。</summary>
            Int32 From;
            /// <summary>触发事件。</summary>
            Int32 Event;
            /// <summary>目标状态。</summary>
            Int32 To;
        };
        /// <summary>转移表。</summary>
        std::vector<Transition> transitions_;
        /// <summary>当前状态。</summary>
        Int32 current_;
        /// <summary>状态历史。</summary>
        std::vector<Int32> history_;
        /// <summary>成功转移计数。</summary>
        SizeType applied_ = 0;
    };
}

// ---------------------------------------------------------------------------
// 批次 174：Flag · 特性开关分桶与校验
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0174
{
    /// <summary>特性开关分桶与校验 域的 FlagWindowMetric：定长滑动窗口统计器。</summary>
    class FlagWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit FlagWindowMetric(SizeType capacity = 330u) noexcept
            : capacity_(capacity < 330u ? capacity : 330u) {}

        /// <summary>取得窗口容量。</summary>
        /// <returns>容量值。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>取得当前窗口内样本数。</summary>
        /// <returns>样本数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return samples_.size(); }

        /// <summary>压入一个样本，超出容量时淘汰最旧样本。</summary>
        /// <param name="value">样本值。</param>
        void Push(Float64 value)
        {
            if (samples_.size() == capacity_)
            {
                sum_ -= samples_[head_];
                samples_[head_] = value;
                head_ = (head_ + 1u) % capacity_;
            }
            else
            {
                samples_.push_back(value);
            }
            sum_ += value;
            ++pushed_;
        }

        /// <summary>取得窗口内样本和。</summary>
        /// <returns>和；空窗口为 0。</returns>
        [[nodiscard]] Float64 Sum() const noexcept { return sum_; }

        /// <summary>取得窗口内平均值。</summary>
        /// <returns>平均值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Average() const noexcept
        {
            return samples_.empty() ? 0.0 : sum_ / static_cast<Float64>(samples_.size());
        }

        /// <summary>取得窗口内最小值。</summary>
        /// <returns>最小值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Min() const noexcept
        {
            if (samples_.empty()) { return 0.0; }
            Float64 best = SampleAt(0);
            for (SizeType i = 1; i < samples_.size(); ++i)
            {
                const Float64 value = SampleAt(i);
                if (value < best) { best = value; }
            }
            return best;
        }

        /// <summary>取得窗口内最大值。</summary>
        /// <returns>最大值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Max() const noexcept
        {
            if (samples_.empty()) { return 0.0; }
            Float64 best = SampleAt(0);
            for (SizeType i = 1; i < samples_.size(); ++i)
            {
                const Float64 value = SampleAt(i);
                if (value > best) { best = value; }
            }
            return best;
        }

        /// <summary>取得累计压入样本总数。</summary>
        /// <returns>总数。</returns>
        [[nodiscard]] SizeType TotalPushed() const noexcept { return pushed_; }

        /// <summary>清空窗口与累计计数。</summary>
        void Reset() noexcept
        {
            samples_.clear();
            head_ = 0;
            sum_ = 0.0;
            pushed_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "flag"; }

    private:
        /// <summary>按逻辑顺序读取第 index 个样本。</summary>
        /// <param name="index">逻辑下标。</param>
        /// <returns>样本值。</returns>
        [[nodiscard]] Float64 SampleAt(SizeType index) const noexcept
        {
            return samples_[(head_ + index) % capacity_];
        }

        /// <summary>窗口容量。</summary>
        SizeType capacity_;
        /// <summary>环形缓冲。</summary>
        std::vector<Float64> samples_;
        /// <summary>最旧样本所在下标。</summary>
        SizeType head_ = 0;
        /// <summary>当前样本和。</summary>
        Float64 sum_ = 0.0;
        /// <summary>累计压入数。</summary>
        SizeType pushed_ = 0;
    };
    /// <summary>特性开关分桶与校验 域的 FlagKeyIndex：有界键索引与最近使用淘汰。</summary>
    class FlagKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit FlagKeyIndex(SizeType capacity = 330u) noexcept
            : capacity_(capacity < 330u ? capacity : 330u) {}

        /// <summary>取得容量。</summary>
        /// <returns>最大条目数。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>取得当前条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>取得命中次数。</summary>
        /// <returns>命中计数。</returns>
        [[nodiscard]] SizeType Hits() const noexcept { return hits_; }

        /// <summary>取得未命中次数。</summary>
        /// <returns>未命中计数。</returns>
        [[nodiscard]] SizeType Misses() const noexcept { return misses_; }

        /// <summary>插入或覆盖键值；满容量时淘汰最久未触碰条目。</summary>
        /// <param name="key">键名。</param>
        /// <param name="value">整数值。</param>
        void Put(const String& key, Int64 value)
        {
            for (Entry& entry : entries_)
            {
                if (entry.Key == key)
                {
                    entry.Value = value;
                    entry.Tick = ++clock_;
                    return;
                }
            }
            if (entries_.size() >= capacity_)
            {
                SizeType victim = 0;
                for (SizeType i = 1; i < entries_.size(); ++i)
                {
                    if (entries_[i].Tick < entries_[victim].Tick) { victim = i; }
                }
                entries_[victim] = Entry{ key, value, ++clock_ };
            }
            else
            {
                entries_.push_back(Entry{ key, value, ++clock_ });
            }
        }

        /// <summary>按键读取值并更新最近使用时间戳。</summary>
        /// <param name="key">键名。</param>
        /// <param name="output">输出值。</param>
        /// <returns>命中返回 true。</returns>
        bool Get(const String& key, Int64& output)
        {
            for (Entry& entry : entries_)
            {
                if (entry.Key == key)
                {
                    output = entry.Value;
                    entry.Tick = ++clock_;
                    ++hits_;
                    return true;
                }
            }
            ++misses_;
            return false;
        }

        /// <summary>删除指定键。</summary>
        /// <param name="key">键名。</param>
        /// <returns>删除成功返回 true。</returns>
        bool Remove(const String& key)
        {
            for (SizeType i = 0; i < entries_.size(); ++i)
            {
                if (entries_[i].Key == key)
                {
                    entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(i));
                    return true;
                }
            }
            return false;
        }

        /// <summary>清空全部条目与计数。</summary>
        void Clear() noexcept
        {
            entries_.clear();
            clock_ = 0;
            hits_ = 0;
            misses_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "flag"; }

    private:
        /// <summary>索引条目。</summary>
        struct Entry final
        {
            /// <summary>键名。</summary>
            String Key;
            /// <summary>关联值。</summary>
            Int64 Value = 0;
            /// <summary>最近触碰时钟。</summary>
            UInt64 Tick = 0;
        };
        /// <summary>容量。</summary>
        SizeType capacity_;
        /// <summary>条目表。</summary>
        std::vector<Entry> entries_;
        /// <summary>逻辑时钟。</summary>
        UInt64 clock_ = 0;
        /// <summary>命中计数。</summary>
        SizeType hits_ = 0;
        /// <summary>未命中计数。</summary>
        SizeType misses_ = 0;
    };
    /// <summary>特性开关分桶与校验 域的 FlagRuleValidator：域标识符规则校验与归一化。</summary>
    class FlagRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit FlagRuleValidator(SizeType minLength = 1, SizeType maxLength = 330u) noexcept
            : min_(minLength), max_(maxLength < 330u ? maxLength : 330u) {}

        /// <summary>校验文本是否满足长度、字符集与首字符规则。</summary>
        /// <param name="text">待校验文本。</param>
        /// <returns>符合规则返回 true。</returns>
        [[nodiscard]] bool Validate(const String& text) const noexcept
        {
            if (text.Length() < min_ || text.Length() > max_) { return false; }
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                const bool alnum = (c >= 'a' && c <= 'z') ||
                                   (c >= 'A' && c <= 'Z') ||
                                   (c >= '0' && c <= '9');
                const bool extra = c == '_' || c == '-' || c == '.';
                if (!alnum && !extra) { return false; }
                if (i == 0 && c >= '0' && c <= '9') { return false; }
            }
            return true;
        }

        /// <summary>把文本归一化为小写并折叠连续分隔符。</summary>
        /// <param name="text">源文本。</param>
        /// <returns>归一化文本。</returns>
        [[nodiscard]] String Normalize(const String& text) const
        {
            StringBuilder b;
            bool lastSep = false;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                char c = text[i];
                if (c >= 'A' && c <= 'Z') { c = static_cast<char>(c - 'A' + 'a'); }
                const bool sep = c == '_' || c == '-' || c == '.';
                if (sep)
                {
                    if (!lastSep && !b.IsEmpty()) { b.Append('-'); }
                    lastSep = true;
                }
                else
                {
                    b.Append(c);
                    lastSep = false;
                }
            }
            return b.ToStringMove();
        }

        /// <summary>计算文本的简单 32 位校验值（供去重分桶）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>32 位无符号校验值。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

        /// <summary>取得长度区间文本。</summary>
        /// <returns>形如 "[min,max]" 的描述。</returns>
        [[nodiscard]] String RangeText() const
        {
            StringBuilder b;
            b.Append('[');
            b.Append(static_cast<UInt64>(min_));
            b.Append(',');
            b.Append(static_cast<UInt64>(max_));
            b.Append(']');
            return b.ToStringMove();
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "flag"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>特性开关分桶与校验 域的 FlagTokenLexer：键值行词法分析器。</summary>
    class FlagTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit FlagTokenLexer(char separator = '=') noexcept : separator_(separator) {}

        /// <summary>取得分隔符。</summary>
        /// <returns>分隔符字符。</returns>
        [[nodiscard]] char Separator() const noexcept { return separator_; }

        /// <summary>把单行文本切分为最多 limit 个空白分隔的词元。</summary>
        /// <param name="line">输入行。</param>
        /// <returns>词元列表。</returns>
        [[nodiscard]] std::vector<String> Tokenize(const String& line) const
        {
            std::vector<String> tokens;
            SizeType i = 0;
            while (i < line.Length() && tokens.size() < 330u)
            {
                while (i < line.Length() && (line[i] == ' ' || line[i] == '\t')) { ++i; }
                const SizeType start = i;
                while (i < line.Length() && line[i] != ' ' && line[i] != '\t') { ++i; }
                if (i > start)
                {
                    tokens.push_back(line.SubString(start, i - start));
                }
            }
            return tokens;
        }

        /// <summary>解析一行 key=value 配置（跳过以 '#' 开头的注释行）。</summary>
        /// <param name="line">单行文本。</param>
        /// <param name="keyOut">输出键。</param>
        /// <param name="valueOut">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] bool ParsePair(const String& line, String& keyOut,
                                     String& valueOut) const
        {
            const String trimmed = Trim(line);
            if (trimmed.IsEmpty() || trimmed[0] == '#') { return false; }
            for (SizeType i = 0; i < trimmed.Length(); ++i)
            {
                if (trimmed[i] == separator_)
                {
                    keyOut = Trim(trimmed.SubString(0, i));
                    valueOut = Trim(trimmed.SubString(i + 1));
                    return !keyOut.IsEmpty();
                }
            }
            return false;
        }

        /// <summary>去除首尾空白字符。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>去空白后的文本。</returns>
        [[nodiscard]] static String Trim(const String& text)
        {
            SizeType start = 0;
            SizeType end = text.Length();
            while (start < end && (text[start] == ' ' || text[start] == '\t' ||
                                   text[start] == '\r' || text[start] == '\n'))
            {
                ++start;
            }
            while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t' ||
                                   text[end - 1] == '\r' || text[end - 1] == '\n'))
            {
                --end;
            }
            return text.SubString(start, end - start);
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "flag"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>特性开关分桶与校验 域的 FlagScheduleQueue：按截止时间排序的任务队列。</summary>
    class FlagScheduleQueue final
    {
    public:
        /// <summary>任务项：截止时间、序号与负载。</summary>
        struct Task final
        {
            /// <summary>截止时间戳。</summary>
            Int64 Deadline = 0;
            /// <summary>入队序号（稳定排序）。</summary>
            UInt64 Sequence = 0;
            /// <summary>任务负载整数。</summary>
            Int64 Payload = 0;
        };

        /// <summary>构造空队列。</summary>
        FlagScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 330u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 330u) { return false; }
            tasks_.push_back(Task{ deadline, ++sequence_, payload });
            return true;
        }

        /// <summary>按截止时间弹出最早任务。</summary>
        /// <param name="output">输出任务。</param>
        /// <returns>队列非空返回 true。</returns>
        bool Pop(Task& output)
        {
            if (tasks_.empty()) { return false; }
            SizeType best = 0;
            for (SizeType i = 1; i < tasks_.size(); ++i)
            {
                const Task& candidate = tasks_[i];
                const Task& current = tasks_[best];
                if (candidate.Deadline < current.Deadline ||
                    (candidate.Deadline == current.Deadline &&
                     candidate.Sequence < current.Sequence))
                {
                    best = i;
                }
            }
            output = tasks_[best];
            tasks_.erase(tasks_.begin() + static_cast<std::ptrdiff_t>(best));
            return true;
        }

        /// <summary>弹出所有截止时间不晚于 now 的任务。</summary>
        /// <param name="now">当前时间。</param>
        /// <returns>弹出的任务列表。</returns>
        [[nodiscard]] std::vector<Task> Due(Int64 now)
        {
            std::vector<Task> result;
            Task item;
            while (Pop(item))
            {
                if (item.Deadline > now)
                {
                    Push(item.Deadline, item.Payload);
                    break;
                }
                result.push_back(item);
            }
            return result;
        }

        /// <summary>清空队列但保留序号计数器。</summary>
        void Clear() noexcept { tasks_.clear(); }

    private:
        /// <summary>任务容器。</summary>
        std::vector<Task> tasks_;
        /// <summary>入队序号。</summary>
        UInt64 sequence_ = 0;
    };
    /// <summary>特性开关分桶与校验 域的 FlagGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class FlagGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        FlagGridScan() noexcept = default;

        /// <summary>计算前缀和（原地放大 1 位：out[0]=0, out[i+1]=sum(0..i)）。</summary>
        /// <param name="values">输入序列。</param>
        /// <returns>长度为 values.size()+1 的前缀和。</returns>
        [[nodiscard]] static std::vector<Int64> PrefixSum(
            const std::vector<Int64>& values)
        {
            std::vector<Int64> result;
            result.reserve(values.size() + 1u);
            Int64 running = 0;
            result.push_back(0);
            for (Int64 value : values)
            {
                running += value;
                result.push_back(running);
            }
            return result;
        }

        /// <summary>滑动窗口最大值（单调队列 O(n)）。</summary>
        /// <param name="values">输入序列。</param>
        /// <param name="window">窗口大小。</param>
        /// <returns>长度为 max(0, n-window+1) 的窗口最大值。</returns>
        [[nodiscard]] static std::vector<Int64> SlidingMax(
            const std::vector<Int64>& values, SizeType window)
        {
            std::vector<Int64> result;
            if (window == 0 || window > values.size() || window > 330u)
            {
                return result;
            }
            // 双端队列用 [head, tail) 区间表示，避免 erase(begin()) 的搬移开销。
            std::vector<SizeType> deque;
            deque.reserve(values.size());
            SizeType head = 0;
            SizeType tail = 0;
            for (SizeType i = 0; i < values.size(); ++i)
            {
                while (tail > head && values[deque[tail - 1u]] <= values[i])
                {
                    --tail;
                }
                if (tail == deque.size()) { deque.push_back(i); }
                else { deque[tail] = i; }
                ++tail;
                if (deque[head] + window <= i) { ++head; }
                if (i + 1u >= window) { result.push_back(values[deque[head]]); }
            }
            return result;
        }

        /// <summary>统计区间内非负连续段数量。</summary>
        /// <param name="values">输入序列。</param>
        /// <returns>连续非负段个数。</returns>
        [[nodiscard]] static SizeType PositiveRuns(const std::vector<Int64>& values)
        {
            SizeType runs = 0;
            bool inRun = false;
            for (Int64 value : values)
            {
                if (value >= 0 && !inRun) { ++runs; inRun = true; }
                else if (value < 0) { inRun = false; }
            }
            return runs;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "flag"; }
    };
    /// <summary>特性开关分桶与校验 域的 FlagStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class FlagStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit FlagStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 330u) { return false; }
            transitions_.push_back(Transition{ from, event, to });
            return true;
        }

        /// <summary>按事件触发状态转移并记录历史。</summary>
        /// <param name="event">事件编号。</param>
        /// <returns>存在合法转移返回 true。</returns>
        bool Trigger(Int32 event)
        {
            for (const Transition& transition : transitions_)
            {
                if (transition.From == current_ && transition.Event == event)
                {
                    history_.push_back(current_);
                    current_ = transition.To;
                    ++applied_;
                    return true;
                }
            }
            return false;
        }

        /// <summary>取得当前状态。</summary>
        /// <returns>状态编号。</returns>
        [[nodiscard]] Int32 State() const noexcept { return current_; }

        /// <summary>取得历史长度。</summary>
        /// <returns>历史记录条数。</returns>
        [[nodiscard]] SizeType HistoryCount() const noexcept { return history_.size(); }

        /// <summary>取得累计成功转移次数。</summary>
        /// <returns>转移次数。</returns>
        [[nodiscard]] SizeType Applied() const noexcept { return applied_; }

        /// <summary>读取指定步之前的状态。</summary>
        /// <param name="index">历史下标。</param>
        /// <returns>状态编号；越界返回 -1。</returns>
        [[nodiscard]] Int32 HistoryAt(SizeType index) const noexcept
        {
            return index < history_.size() ? history_[index] : -1;
        }

        /// <summary>重置状态并清空历史。</summary>
        /// <param name="state">新初始状态。</param>
        void Reset(Int32 state = 0) noexcept
        {
            current_ = state;
            history_.clear();
            applied_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "flag"; }

    private:
        /// <summary>一条状态转移。</summary>
        struct Transition final
        {
            /// <summary>起始状态。</summary>
            Int32 From;
            /// <summary>触发事件。</summary>
            Int32 Event;
            /// <summary>目标状态。</summary>
            Int32 To;
        };
        /// <summary>转移表。</summary>
        std::vector<Transition> transitions_;
        /// <summary>当前状态。</summary>
        Int32 current_;
        /// <summary>状态历史。</summary>
        std::vector<Int32> history_;
        /// <summary>成功转移计数。</summary>
        SizeType applied_ = 0;
    };
}

// ---------------------------------------------------------------------------
// 批次 175：Cli · 命令行参数词法
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0175
{
    /// <summary>命令行参数词法 域的 CliWindowMetric：定长滑动窗口统计器。</summary>
    class CliWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit CliWindowMetric(SizeType capacity = 340u) noexcept
            : capacity_(capacity < 340u ? capacity : 340u) {}

        /// <summary>取得窗口容量。</summary>
        /// <returns>容量值。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>取得当前窗口内样本数。</summary>
        /// <returns>样本数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return samples_.size(); }

        /// <summary>压入一个样本，超出容量时淘汰最旧样本。</summary>
        /// <param name="value">样本值。</param>
        void Push(Float64 value)
        {
            if (samples_.size() == capacity_)
            {
                sum_ -= samples_[head_];
                samples_[head_] = value;
                head_ = (head_ + 1u) % capacity_;
            }
            else
            {
                samples_.push_back(value);
            }
            sum_ += value;
            ++pushed_;
        }

        /// <summary>取得窗口内样本和。</summary>
        /// <returns>和；空窗口为 0。</returns>
        [[nodiscard]] Float64 Sum() const noexcept { return sum_; }

        /// <summary>取得窗口内平均值。</summary>
        /// <returns>平均值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Average() const noexcept
        {
            return samples_.empty() ? 0.0 : sum_ / static_cast<Float64>(samples_.size());
        }

        /// <summary>取得窗口内最小值。</summary>
        /// <returns>最小值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Min() const noexcept
        {
            if (samples_.empty()) { return 0.0; }
            Float64 best = SampleAt(0);
            for (SizeType i = 1; i < samples_.size(); ++i)
            {
                const Float64 value = SampleAt(i);
                if (value < best) { best = value; }
            }
            return best;
        }

        /// <summary>取得窗口内最大值。</summary>
        /// <returns>最大值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Max() const noexcept
        {
            if (samples_.empty()) { return 0.0; }
            Float64 best = SampleAt(0);
            for (SizeType i = 1; i < samples_.size(); ++i)
            {
                const Float64 value = SampleAt(i);
                if (value > best) { best = value; }
            }
            return best;
        }

        /// <summary>取得累计压入样本总数。</summary>
        /// <returns>总数。</returns>
        [[nodiscard]] SizeType TotalPushed() const noexcept { return pushed_; }

        /// <summary>清空窗口与累计计数。</summary>
        void Reset() noexcept
        {
            samples_.clear();
            head_ = 0;
            sum_ = 0.0;
            pushed_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "cli"; }

    private:
        /// <summary>按逻辑顺序读取第 index 个样本。</summary>
        /// <param name="index">逻辑下标。</param>
        /// <returns>样本值。</returns>
        [[nodiscard]] Float64 SampleAt(SizeType index) const noexcept
        {
            return samples_[(head_ + index) % capacity_];
        }

        /// <summary>窗口容量。</summary>
        SizeType capacity_;
        /// <summary>环形缓冲。</summary>
        std::vector<Float64> samples_;
        /// <summary>最旧样本所在下标。</summary>
        SizeType head_ = 0;
        /// <summary>当前样本和。</summary>
        Float64 sum_ = 0.0;
        /// <summary>累计压入数。</summary>
        SizeType pushed_ = 0;
    };
    /// <summary>命令行参数词法 域的 CliKeyIndex：有界键索引与最近使用淘汰。</summary>
    class CliKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit CliKeyIndex(SizeType capacity = 340u) noexcept
            : capacity_(capacity < 340u ? capacity : 340u) {}

        /// <summary>取得容量。</summary>
        /// <returns>最大条目数。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>取得当前条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>取得命中次数。</summary>
        /// <returns>命中计数。</returns>
        [[nodiscard]] SizeType Hits() const noexcept { return hits_; }

        /// <summary>取得未命中次数。</summary>
        /// <returns>未命中计数。</returns>
        [[nodiscard]] SizeType Misses() const noexcept { return misses_; }

        /// <summary>插入或覆盖键值；满容量时淘汰最久未触碰条目。</summary>
        /// <param name="key">键名。</param>
        /// <param name="value">整数值。</param>
        void Put(const String& key, Int64 value)
        {
            for (Entry& entry : entries_)
            {
                if (entry.Key == key)
                {
                    entry.Value = value;
                    entry.Tick = ++clock_;
                    return;
                }
            }
            if (entries_.size() >= capacity_)
            {
                SizeType victim = 0;
                for (SizeType i = 1; i < entries_.size(); ++i)
                {
                    if (entries_[i].Tick < entries_[victim].Tick) { victim = i; }
                }
                entries_[victim] = Entry{ key, value, ++clock_ };
            }
            else
            {
                entries_.push_back(Entry{ key, value, ++clock_ });
            }
        }

        /// <summary>按键读取值并更新最近使用时间戳。</summary>
        /// <param name="key">键名。</param>
        /// <param name="output">输出值。</param>
        /// <returns>命中返回 true。</returns>
        bool Get(const String& key, Int64& output)
        {
            for (Entry& entry : entries_)
            {
                if (entry.Key == key)
                {
                    output = entry.Value;
                    entry.Tick = ++clock_;
                    ++hits_;
                    return true;
                }
            }
            ++misses_;
            return false;
        }

        /// <summary>删除指定键。</summary>
        /// <param name="key">键名。</param>
        /// <returns>删除成功返回 true。</returns>
        bool Remove(const String& key)
        {
            for (SizeType i = 0; i < entries_.size(); ++i)
            {
                if (entries_[i].Key == key)
                {
                    entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(i));
                    return true;
                }
            }
            return false;
        }

        /// <summary>清空全部条目与计数。</summary>
        void Clear() noexcept
        {
            entries_.clear();
            clock_ = 0;
            hits_ = 0;
            misses_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "cli"; }

    private:
        /// <summary>索引条目。</summary>
        struct Entry final
        {
            /// <summary>键名。</summary>
            String Key;
            /// <summary>关联值。</summary>
            Int64 Value = 0;
            /// <summary>最近触碰时钟。</summary>
            UInt64 Tick = 0;
        };
        /// <summary>容量。</summary>
        SizeType capacity_;
        /// <summary>条目表。</summary>
        std::vector<Entry> entries_;
        /// <summary>逻辑时钟。</summary>
        UInt64 clock_ = 0;
        /// <summary>命中计数。</summary>
        SizeType hits_ = 0;
        /// <summary>未命中计数。</summary>
        SizeType misses_ = 0;
    };
    /// <summary>命令行参数词法 域的 CliRuleValidator：域标识符规则校验与归一化。</summary>
    class CliRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit CliRuleValidator(SizeType minLength = 1, SizeType maxLength = 340u) noexcept
            : min_(minLength), max_(maxLength < 340u ? maxLength : 340u) {}

        /// <summary>校验文本是否满足长度、字符集与首字符规则。</summary>
        /// <param name="text">待校验文本。</param>
        /// <returns>符合规则返回 true。</returns>
        [[nodiscard]] bool Validate(const String& text) const noexcept
        {
            if (text.Length() < min_ || text.Length() > max_) { return false; }
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                const bool alnum = (c >= 'a' && c <= 'z') ||
                                   (c >= 'A' && c <= 'Z') ||
                                   (c >= '0' && c <= '9');
                const bool extra = c == '_' || c == '-' || c == '.';
                if (!alnum && !extra) { return false; }
                if (i == 0 && c >= '0' && c <= '9') { return false; }
            }
            return true;
        }

        /// <summary>把文本归一化为小写并折叠连续分隔符。</summary>
        /// <param name="text">源文本。</param>
        /// <returns>归一化文本。</returns>
        [[nodiscard]] String Normalize(const String& text) const
        {
            StringBuilder b;
            bool lastSep = false;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                char c = text[i];
                if (c >= 'A' && c <= 'Z') { c = static_cast<char>(c - 'A' + 'a'); }
                const bool sep = c == '_' || c == '-' || c == '.';
                if (sep)
                {
                    if (!lastSep && !b.IsEmpty()) { b.Append('-'); }
                    lastSep = true;
                }
                else
                {
                    b.Append(c);
                    lastSep = false;
                }
            }
            return b.ToStringMove();
        }

        /// <summary>计算文本的简单 32 位校验值（供去重分桶）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>32 位无符号校验值。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

        /// <summary>取得长度区间文本。</summary>
        /// <returns>形如 "[min,max]" 的描述。</returns>
        [[nodiscard]] String RangeText() const
        {
            StringBuilder b;
            b.Append('[');
            b.Append(static_cast<UInt64>(min_));
            b.Append(',');
            b.Append(static_cast<UInt64>(max_));
            b.Append(']');
            return b.ToStringMove();
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "cli"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>命令行参数词法 域的 CliTokenLexer：键值行词法分析器。</summary>
    class CliTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit CliTokenLexer(char separator = '=') noexcept : separator_(separator) {}

        /// <summary>取得分隔符。</summary>
        /// <returns>分隔符字符。</returns>
        [[nodiscard]] char Separator() const noexcept { return separator_; }

        /// <summary>把单行文本切分为最多 limit 个空白分隔的词元。</summary>
        /// <param name="line">输入行。</param>
        /// <returns>词元列表。</returns>
        [[nodiscard]] std::vector<String> Tokenize(const String& line) const
        {
            std::vector<String> tokens;
            SizeType i = 0;
            while (i < line.Length() && tokens.size() < 340u)
            {
                while (i < line.Length() && (line[i] == ' ' || line[i] == '\t')) { ++i; }
                const SizeType start = i;
                while (i < line.Length() && line[i] != ' ' && line[i] != '\t') { ++i; }
                if (i > start)
                {
                    tokens.push_back(line.SubString(start, i - start));
                }
            }
            return tokens;
        }

        /// <summary>解析一行 key=value 配置（跳过以 '#' 开头的注释行）。</summary>
        /// <param name="line">单行文本。</param>
        /// <param name="keyOut">输出键。</param>
        /// <param name="valueOut">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] bool ParsePair(const String& line, String& keyOut,
                                     String& valueOut) const
        {
            const String trimmed = Trim(line);
            if (trimmed.IsEmpty() || trimmed[0] == '#') { return false; }
            for (SizeType i = 0; i < trimmed.Length(); ++i)
            {
                if (trimmed[i] == separator_)
                {
                    keyOut = Trim(trimmed.SubString(0, i));
                    valueOut = Trim(trimmed.SubString(i + 1));
                    return !keyOut.IsEmpty();
                }
            }
            return false;
        }

        /// <summary>去除首尾空白字符。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>去空白后的文本。</returns>
        [[nodiscard]] static String Trim(const String& text)
        {
            SizeType start = 0;
            SizeType end = text.Length();
            while (start < end && (text[start] == ' ' || text[start] == '\t' ||
                                   text[start] == '\r' || text[start] == '\n'))
            {
                ++start;
            }
            while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t' ||
                                   text[end - 1] == '\r' || text[end - 1] == '\n'))
            {
                --end;
            }
            return text.SubString(start, end - start);
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "cli"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>命令行参数词法 域的 CliScheduleQueue：按截止时间排序的任务队列。</summary>
    class CliScheduleQueue final
    {
    public:
        /// <summary>任务项：截止时间、序号与负载。</summary>
        struct Task final
        {
            /// <summary>截止时间戳。</summary>
            Int64 Deadline = 0;
            /// <summary>入队序号（稳定排序）。</summary>
            UInt64 Sequence = 0;
            /// <summary>任务负载整数。</summary>
            Int64 Payload = 0;
        };

        /// <summary>构造空队列。</summary>
        CliScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 340u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 340u) { return false; }
            tasks_.push_back(Task{ deadline, ++sequence_, payload });
            return true;
        }

        /// <summary>按截止时间弹出最早任务。</summary>
        /// <param name="output">输出任务。</param>
        /// <returns>队列非空返回 true。</returns>
        bool Pop(Task& output)
        {
            if (tasks_.empty()) { return false; }
            SizeType best = 0;
            for (SizeType i = 1; i < tasks_.size(); ++i)
            {
                const Task& candidate = tasks_[i];
                const Task& current = tasks_[best];
                if (candidate.Deadline < current.Deadline ||
                    (candidate.Deadline == current.Deadline &&
                     candidate.Sequence < current.Sequence))
                {
                    best = i;
                }
            }
            output = tasks_[best];
            tasks_.erase(tasks_.begin() + static_cast<std::ptrdiff_t>(best));
            return true;
        }

        /// <summary>弹出所有截止时间不晚于 now 的任务。</summary>
        /// <param name="now">当前时间。</param>
        /// <returns>弹出的任务列表。</returns>
        [[nodiscard]] std::vector<Task> Due(Int64 now)
        {
            std::vector<Task> result;
            Task item;
            while (Pop(item))
            {
                if (item.Deadline > now)
                {
                    Push(item.Deadline, item.Payload);
                    break;
                }
                result.push_back(item);
            }
            return result;
        }

        /// <summary>清空队列但保留序号计数器。</summary>
        void Clear() noexcept { tasks_.clear(); }

    private:
        /// <summary>任务容器。</summary>
        std::vector<Task> tasks_;
        /// <summary>入队序号。</summary>
        UInt64 sequence_ = 0;
    };
    /// <summary>命令行参数词法 域的 CliGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class CliGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        CliGridScan() noexcept = default;

        /// <summary>计算前缀和（原地放大 1 位：out[0]=0, out[i+1]=sum(0..i)）。</summary>
        /// <param name="values">输入序列。</param>
        /// <returns>长度为 values.size()+1 的前缀和。</returns>
        [[nodiscard]] static std::vector<Int64> PrefixSum(
            const std::vector<Int64>& values)
        {
            std::vector<Int64> result;
            result.reserve(values.size() + 1u);
            Int64 running = 0;
            result.push_back(0);
            for (Int64 value : values)
            {
                running += value;
                result.push_back(running);
            }
            return result;
        }

        /// <summary>滑动窗口最大值（单调队列 O(n)）。</summary>
        /// <param name="values">输入序列。</param>
        /// <param name="window">窗口大小。</param>
        /// <returns>长度为 max(0, n-window+1) 的窗口最大值。</returns>
        [[nodiscard]] static std::vector<Int64> SlidingMax(
            const std::vector<Int64>& values, SizeType window)
        {
            std::vector<Int64> result;
            if (window == 0 || window > values.size() || window > 340u)
            {
                return result;
            }
            // 双端队列用 [head, tail) 区间表示，避免 erase(begin()) 的搬移开销。
            std::vector<SizeType> deque;
            deque.reserve(values.size());
            SizeType head = 0;
            SizeType tail = 0;
            for (SizeType i = 0; i < values.size(); ++i)
            {
                while (tail > head && values[deque[tail - 1u]] <= values[i])
                {
                    --tail;
                }
                if (tail == deque.size()) { deque.push_back(i); }
                else { deque[tail] = i; }
                ++tail;
                if (deque[head] + window <= i) { ++head; }
                if (i + 1u >= window) { result.push_back(values[deque[head]]); }
            }
            return result;
        }

        /// <summary>统计区间内非负连续段数量。</summary>
        /// <param name="values">输入序列。</param>
        /// <returns>连续非负段个数。</returns>
        [[nodiscard]] static SizeType PositiveRuns(const std::vector<Int64>& values)
        {
            SizeType runs = 0;
            bool inRun = false;
            for (Int64 value : values)
            {
                if (value >= 0 && !inRun) { ++runs; inRun = true; }
                else if (value < 0) { inRun = false; }
            }
            return runs;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "cli"; }
    };
    /// <summary>命令行参数词法 域的 CliStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class CliStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit CliStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 340u) { return false; }
            transitions_.push_back(Transition{ from, event, to });
            return true;
        }

        /// <summary>按事件触发状态转移并记录历史。</summary>
        /// <param name="event">事件编号。</param>
        /// <returns>存在合法转移返回 true。</returns>
        bool Trigger(Int32 event)
        {
            for (const Transition& transition : transitions_)
            {
                if (transition.From == current_ && transition.Event == event)
                {
                    history_.push_back(current_);
                    current_ = transition.To;
                    ++applied_;
                    return true;
                }
            }
            return false;
        }

        /// <summary>取得当前状态。</summary>
        /// <returns>状态编号。</returns>
        [[nodiscard]] Int32 State() const noexcept { return current_; }

        /// <summary>取得历史长度。</summary>
        /// <returns>历史记录条数。</returns>
        [[nodiscard]] SizeType HistoryCount() const noexcept { return history_.size(); }

        /// <summary>取得累计成功转移次数。</summary>
        /// <returns>转移次数。</returns>
        [[nodiscard]] SizeType Applied() const noexcept { return applied_; }

        /// <summary>读取指定步之前的状态。</summary>
        /// <param name="index">历史下标。</param>
        /// <returns>状态编号；越界返回 -1。</returns>
        [[nodiscard]] Int32 HistoryAt(SizeType index) const noexcept
        {
            return index < history_.size() ? history_[index] : -1;
        }

        /// <summary>重置状态并清空历史。</summary>
        /// <param name="state">新初始状态。</param>
        void Reset(Int32 state = 0) noexcept
        {
            current_ = state;
            history_.clear();
            applied_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "cli"; }

    private:
        /// <summary>一条状态转移。</summary>
        struct Transition final
        {
            /// <summary>起始状态。</summary>
            Int32 From;
            /// <summary>触发事件。</summary>
            Int32 Event;
            /// <summary>目标状态。</summary>
            Int32 To;
        };
        /// <summary>转移表。</summary>
        std::vector<Transition> transitions_;
        /// <summary>当前状态。</summary>
        Int32 current_;
        /// <summary>状态历史。</summary>
        std::vector<Int32> history_;
        /// <summary>成功转移计数。</summary>
        SizeType applied_ = 0;
    };
}

// ---------------------------------------------------------------------------
// 批次 176：Route · 路由前缀与优先级
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0176
{
    /// <summary>路由前缀与优先级 域的 RouteWindowMetric：定长滑动窗口统计器。</summary>
    class RouteWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit RouteWindowMetric(SizeType capacity = 371u) noexcept
            : capacity_(capacity < 371u ? capacity : 371u) {}

        /// <summary>取得窗口容量。</summary>
        /// <returns>容量值。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>取得当前窗口内样本数。</summary>
        /// <returns>样本数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return samples_.size(); }

        /// <summary>压入一个样本，超出容量时淘汰最旧样本。</summary>
        /// <param name="value">样本值。</param>
        void Push(Float64 value)
        {
            if (samples_.size() == capacity_)
            {
                sum_ -= samples_[head_];
                samples_[head_] = value;
                head_ = (head_ + 1u) % capacity_;
            }
            else
            {
                samples_.push_back(value);
            }
            sum_ += value;
            ++pushed_;
        }

        /// <summary>取得窗口内样本和。</summary>
        /// <returns>和；空窗口为 0。</returns>
        [[nodiscard]] Float64 Sum() const noexcept { return sum_; }

        /// <summary>取得窗口内平均值。</summary>
        /// <returns>平均值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Average() const noexcept
        {
            return samples_.empty() ? 0.0 : sum_ / static_cast<Float64>(samples_.size());
        }

        /// <summary>取得窗口内最小值。</summary>
        /// <returns>最小值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Min() const noexcept
        {
            if (samples_.empty()) { return 0.0; }
            Float64 best = SampleAt(0);
            for (SizeType i = 1; i < samples_.size(); ++i)
            {
                const Float64 value = SampleAt(i);
                if (value < best) { best = value; }
            }
            return best;
        }

        /// <summary>取得窗口内最大值。</summary>
        /// <returns>最大值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Max() const noexcept
        {
            if (samples_.empty()) { return 0.0; }
            Float64 best = SampleAt(0);
            for (SizeType i = 1; i < samples_.size(); ++i)
            {
                const Float64 value = SampleAt(i);
                if (value > best) { best = value; }
            }
            return best;
        }

        /// <summary>取得累计压入样本总数。</summary>
        /// <returns>总数。</returns>
        [[nodiscard]] SizeType TotalPushed() const noexcept { return pushed_; }

        /// <summary>清空窗口与累计计数。</summary>
        void Reset() noexcept
        {
            samples_.clear();
            head_ = 0;
            sum_ = 0.0;
            pushed_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "route"; }

    private:
        /// <summary>按逻辑顺序读取第 index 个样本。</summary>
        /// <param name="index">逻辑下标。</param>
        /// <returns>样本值。</returns>
        [[nodiscard]] Float64 SampleAt(SizeType index) const noexcept
        {
            return samples_[(head_ + index) % capacity_];
        }

        /// <summary>窗口容量。</summary>
        SizeType capacity_;
        /// <summary>环形缓冲。</summary>
        std::vector<Float64> samples_;
        /// <summary>最旧样本所在下标。</summary>
        SizeType head_ = 0;
        /// <summary>当前样本和。</summary>
        Float64 sum_ = 0.0;
        /// <summary>累计压入数。</summary>
        SizeType pushed_ = 0;
    };
    /// <summary>路由前缀与优先级 域的 RouteKeyIndex：有界键索引与最近使用淘汰。</summary>
    class RouteKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit RouteKeyIndex(SizeType capacity = 371u) noexcept
            : capacity_(capacity < 371u ? capacity : 371u) {}

        /// <summary>取得容量。</summary>
        /// <returns>最大条目数。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>取得当前条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>取得命中次数。</summary>
        /// <returns>命中计数。</returns>
        [[nodiscard]] SizeType Hits() const noexcept { return hits_; }

        /// <summary>取得未命中次数。</summary>
        /// <returns>未命中计数。</returns>
        [[nodiscard]] SizeType Misses() const noexcept { return misses_; }

        /// <summary>插入或覆盖键值；满容量时淘汰最久未触碰条目。</summary>
        /// <param name="key">键名。</param>
        /// <param name="value">整数值。</param>
        void Put(const String& key, Int64 value)
        {
            for (Entry& entry : entries_)
            {
                if (entry.Key == key)
                {
                    entry.Value = value;
                    entry.Tick = ++clock_;
                    return;
                }
            }
            if (entries_.size() >= capacity_)
            {
                SizeType victim = 0;
                for (SizeType i = 1; i < entries_.size(); ++i)
                {
                    if (entries_[i].Tick < entries_[victim].Tick) { victim = i; }
                }
                entries_[victim] = Entry{ key, value, ++clock_ };
            }
            else
            {
                entries_.push_back(Entry{ key, value, ++clock_ });
            }
        }

        /// <summary>按键读取值并更新最近使用时间戳。</summary>
        /// <param name="key">键名。</param>
        /// <param name="output">输出值。</param>
        /// <returns>命中返回 true。</returns>
        bool Get(const String& key, Int64& output)
        {
            for (Entry& entry : entries_)
            {
                if (entry.Key == key)
                {
                    output = entry.Value;
                    entry.Tick = ++clock_;
                    ++hits_;
                    return true;
                }
            }
            ++misses_;
            return false;
        }

        /// <summary>删除指定键。</summary>
        /// <param name="key">键名。</param>
        /// <returns>删除成功返回 true。</returns>
        bool Remove(const String& key)
        {
            for (SizeType i = 0; i < entries_.size(); ++i)
            {
                if (entries_[i].Key == key)
                {
                    entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(i));
                    return true;
                }
            }
            return false;
        }

        /// <summary>清空全部条目与计数。</summary>
        void Clear() noexcept
        {
            entries_.clear();
            clock_ = 0;
            hits_ = 0;
            misses_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "route"; }

    private:
        /// <summary>索引条目。</summary>
        struct Entry final
        {
            /// <summary>键名。</summary>
            String Key;
            /// <summary>关联值。</summary>
            Int64 Value = 0;
            /// <summary>最近触碰时钟。</summary>
            UInt64 Tick = 0;
        };
        /// <summary>容量。</summary>
        SizeType capacity_;
        /// <summary>条目表。</summary>
        std::vector<Entry> entries_;
        /// <summary>逻辑时钟。</summary>
        UInt64 clock_ = 0;
        /// <summary>命中计数。</summary>
        SizeType hits_ = 0;
        /// <summary>未命中计数。</summary>
        SizeType misses_ = 0;
    };
    /// <summary>路由前缀与优先级 域的 RouteRuleValidator：域标识符规则校验与归一化。</summary>
    class RouteRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit RouteRuleValidator(SizeType minLength = 1, SizeType maxLength = 371u) noexcept
            : min_(minLength), max_(maxLength < 371u ? maxLength : 371u) {}

        /// <summary>校验文本是否满足长度、字符集与首字符规则。</summary>
        /// <param name="text">待校验文本。</param>
        /// <returns>符合规则返回 true。</returns>
        [[nodiscard]] bool Validate(const String& text) const noexcept
        {
            if (text.Length() < min_ || text.Length() > max_) { return false; }
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                const bool alnum = (c >= 'a' && c <= 'z') ||
                                   (c >= 'A' && c <= 'Z') ||
                                   (c >= '0' && c <= '9');
                const bool extra = c == '_' || c == '-' || c == '.';
                if (!alnum && !extra) { return false; }
                if (i == 0 && c >= '0' && c <= '9') { return false; }
            }
            return true;
        }

        /// <summary>把文本归一化为小写并折叠连续分隔符。</summary>
        /// <param name="text">源文本。</param>
        /// <returns>归一化文本。</returns>
        [[nodiscard]] String Normalize(const String& text) const
        {
            StringBuilder b;
            bool lastSep = false;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                char c = text[i];
                if (c >= 'A' && c <= 'Z') { c = static_cast<char>(c - 'A' + 'a'); }
                const bool sep = c == '_' || c == '-' || c == '.';
                if (sep)
                {
                    if (!lastSep && !b.IsEmpty()) { b.Append('-'); }
                    lastSep = true;
                }
                else
                {
                    b.Append(c);
                    lastSep = false;
                }
            }
            return b.ToStringMove();
        }

        /// <summary>计算文本的简单 32 位校验值（供去重分桶）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>32 位无符号校验值。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

        /// <summary>取得长度区间文本。</summary>
        /// <returns>形如 "[min,max]" 的描述。</returns>
        [[nodiscard]] String RangeText() const
        {
            StringBuilder b;
            b.Append('[');
            b.Append(static_cast<UInt64>(min_));
            b.Append(',');
            b.Append(static_cast<UInt64>(max_));
            b.Append(']');
            return b.ToStringMove();
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "route"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>路由前缀与优先级 域的 RouteTokenLexer：键值行词法分析器。</summary>
    class RouteTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit RouteTokenLexer(char separator = '=') noexcept : separator_(separator) {}

        /// <summary>取得分隔符。</summary>
        /// <returns>分隔符字符。</returns>
        [[nodiscard]] char Separator() const noexcept { return separator_; }

        /// <summary>把单行文本切分为最多 limit 个空白分隔的词元。</summary>
        /// <param name="line">输入行。</param>
        /// <returns>词元列表。</returns>
        [[nodiscard]] std::vector<String> Tokenize(const String& line) const
        {
            std::vector<String> tokens;
            SizeType i = 0;
            while (i < line.Length() && tokens.size() < 371u)
            {
                while (i < line.Length() && (line[i] == ' ' || line[i] == '\t')) { ++i; }
                const SizeType start = i;
                while (i < line.Length() && line[i] != ' ' && line[i] != '\t') { ++i; }
                if (i > start)
                {
                    tokens.push_back(line.SubString(start, i - start));
                }
            }
            return tokens;
        }

        /// <summary>解析一行 key=value 配置（跳过以 '#' 开头的注释行）。</summary>
        /// <param name="line">单行文本。</param>
        /// <param name="keyOut">输出键。</param>
        /// <param name="valueOut">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] bool ParsePair(const String& line, String& keyOut,
                                     String& valueOut) const
        {
            const String trimmed = Trim(line);
            if (trimmed.IsEmpty() || trimmed[0] == '#') { return false; }
            for (SizeType i = 0; i < trimmed.Length(); ++i)
            {
                if (trimmed[i] == separator_)
                {
                    keyOut = Trim(trimmed.SubString(0, i));
                    valueOut = Trim(trimmed.SubString(i + 1));
                    return !keyOut.IsEmpty();
                }
            }
            return false;
        }

        /// <summary>去除首尾空白字符。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>去空白后的文本。</returns>
        [[nodiscard]] static String Trim(const String& text)
        {
            SizeType start = 0;
            SizeType end = text.Length();
            while (start < end && (text[start] == ' ' || text[start] == '\t' ||
                                   text[start] == '\r' || text[start] == '\n'))
            {
                ++start;
            }
            while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t' ||
                                   text[end - 1] == '\r' || text[end - 1] == '\n'))
            {
                --end;
            }
            return text.SubString(start, end - start);
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "route"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>路由前缀与优先级 域的 RouteScheduleQueue：按截止时间排序的任务队列。</summary>
    class RouteScheduleQueue final
    {
    public:
        /// <summary>任务项：截止时间、序号与负载。</summary>
        struct Task final
        {
            /// <summary>截止时间戳。</summary>
            Int64 Deadline = 0;
            /// <summary>入队序号（稳定排序）。</summary>
            UInt64 Sequence = 0;
            /// <summary>任务负载整数。</summary>
            Int64 Payload = 0;
        };

        /// <summary>构造空队列。</summary>
        RouteScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 371u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 371u) { return false; }
            tasks_.push_back(Task{ deadline, ++sequence_, payload });
            return true;
        }

        /// <summary>按截止时间弹出最早任务。</summary>
        /// <param name="output">输出任务。</param>
        /// <returns>队列非空返回 true。</returns>
        bool Pop(Task& output)
        {
            if (tasks_.empty()) { return false; }
            SizeType best = 0;
            for (SizeType i = 1; i < tasks_.size(); ++i)
            {
                const Task& candidate = tasks_[i];
                const Task& current = tasks_[best];
                if (candidate.Deadline < current.Deadline ||
                    (candidate.Deadline == current.Deadline &&
                     candidate.Sequence < current.Sequence))
                {
                    best = i;
                }
            }
            output = tasks_[best];
            tasks_.erase(tasks_.begin() + static_cast<std::ptrdiff_t>(best));
            return true;
        }

        /// <summary>弹出所有截止时间不晚于 now 的任务。</summary>
        /// <param name="now">当前时间。</param>
        /// <returns>弹出的任务列表。</returns>
        [[nodiscard]] std::vector<Task> Due(Int64 now)
        {
            std::vector<Task> result;
            Task item;
            while (Pop(item))
            {
                if (item.Deadline > now)
                {
                    Push(item.Deadline, item.Payload);
                    break;
                }
                result.push_back(item);
            }
            return result;
        }

        /// <summary>清空队列但保留序号计数器。</summary>
        void Clear() noexcept { tasks_.clear(); }

    private:
        /// <summary>任务容器。</summary>
        std::vector<Task> tasks_;
        /// <summary>入队序号。</summary>
        UInt64 sequence_ = 0;
    };
    /// <summary>路由前缀与优先级 域的 RouteGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class RouteGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        RouteGridScan() noexcept = default;

        /// <summary>计算前缀和（原地放大 1 位：out[0]=0, out[i+1]=sum(0..i)）。</summary>
        /// <param name="values">输入序列。</param>
        /// <returns>长度为 values.size()+1 的前缀和。</returns>
        [[nodiscard]] static std::vector<Int64> PrefixSum(
            const std::vector<Int64>& values)
        {
            std::vector<Int64> result;
            result.reserve(values.size() + 1u);
            Int64 running = 0;
            result.push_back(0);
            for (Int64 value : values)
            {
                running += value;
                result.push_back(running);
            }
            return result;
        }

        /// <summary>滑动窗口最大值（单调队列 O(n)）。</summary>
        /// <param name="values">输入序列。</param>
        /// <param name="window">窗口大小。</param>
        /// <returns>长度为 max(0, n-window+1) 的窗口最大值。</returns>
        [[nodiscard]] static std::vector<Int64> SlidingMax(
            const std::vector<Int64>& values, SizeType window)
        {
            std::vector<Int64> result;
            if (window == 0 || window > values.size() || window > 371u)
            {
                return result;
            }
            // 双端队列用 [head, tail) 区间表示，避免 erase(begin()) 的搬移开销。
            std::vector<SizeType> deque;
            deque.reserve(values.size());
            SizeType head = 0;
            SizeType tail = 0;
            for (SizeType i = 0; i < values.size(); ++i)
            {
                while (tail > head && values[deque[tail - 1u]] <= values[i])
                {
                    --tail;
                }
                if (tail == deque.size()) { deque.push_back(i); }
                else { deque[tail] = i; }
                ++tail;
                if (deque[head] + window <= i) { ++head; }
                if (i + 1u >= window) { result.push_back(values[deque[head]]); }
            }
            return result;
        }

        /// <summary>统计区间内非负连续段数量。</summary>
        /// <param name="values">输入序列。</param>
        /// <returns>连续非负段个数。</returns>
        [[nodiscard]] static SizeType PositiveRuns(const std::vector<Int64>& values)
        {
            SizeType runs = 0;
            bool inRun = false;
            for (Int64 value : values)
            {
                if (value >= 0 && !inRun) { ++runs; inRun = true; }
                else if (value < 0) { inRun = false; }
            }
            return runs;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "route"; }
    };
    /// <summary>路由前缀与优先级 域的 RouteStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class RouteStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit RouteStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 371u) { return false; }
            transitions_.push_back(Transition{ from, event, to });
            return true;
        }

        /// <summary>按事件触发状态转移并记录历史。</summary>
        /// <param name="event">事件编号。</param>
        /// <returns>存在合法转移返回 true。</returns>
        bool Trigger(Int32 event)
        {
            for (const Transition& transition : transitions_)
            {
                if (transition.From == current_ && transition.Event == event)
                {
                    history_.push_back(current_);
                    current_ = transition.To;
                    ++applied_;
                    return true;
                }
            }
            return false;
        }

        /// <summary>取得当前状态。</summary>
        /// <returns>状态编号。</returns>
        [[nodiscard]] Int32 State() const noexcept { return current_; }

        /// <summary>取得历史长度。</summary>
        /// <returns>历史记录条数。</returns>
        [[nodiscard]] SizeType HistoryCount() const noexcept { return history_.size(); }

        /// <summary>取得累计成功转移次数。</summary>
        /// <returns>转移次数。</returns>
        [[nodiscard]] SizeType Applied() const noexcept { return applied_; }

        /// <summary>读取指定步之前的状态。</summary>
        /// <param name="index">历史下标。</param>
        /// <returns>状态编号；越界返回 -1。</returns>
        [[nodiscard]] Int32 HistoryAt(SizeType index) const noexcept
        {
            return index < history_.size() ? history_[index] : -1;
        }

        /// <summary>重置状态并清空历史。</summary>
        /// <param name="state">新初始状态。</param>
        void Reset(Int32 state = 0) noexcept
        {
            current_ = state;
            history_.clear();
            applied_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "route"; }

    private:
        /// <summary>一条状态转移。</summary>
        struct Transition final
        {
            /// <summary>起始状态。</summary>
            Int32 From;
            /// <summary>触发事件。</summary>
            Int32 Event;
            /// <summary>目标状态。</summary>
            Int32 To;
        };
        /// <summary>转移表。</summary>
        std::vector<Transition> transitions_;
        /// <summary>当前状态。</summary>
        Int32 current_;
        /// <summary>状态历史。</summary>
        std::vector<Int32> history_;
        /// <summary>成功转移计数。</summary>
        SizeType applied_ = 0;
    };
}

// ---------------------------------------------------------------------------
// 批次 177：Query · 查询串键值解析
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0177
{
    /// <summary>查询串键值解析 域的 QueryWindowMetric：定长滑动窗口统计器。</summary>
    class QueryWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit QueryWindowMetric(SizeType capacity = 388u) noexcept
            : capacity_(capacity < 388u ? capacity : 388u) {}

        /// <summary>取得窗口容量。</summary>
        /// <returns>容量值。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>取得当前窗口内样本数。</summary>
        /// <returns>样本数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return samples_.size(); }

        /// <summary>压入一个样本，超出容量时淘汰最旧样本。</summary>
        /// <param name="value">样本值。</param>
        void Push(Float64 value)
        {
            if (samples_.size() == capacity_)
            {
                sum_ -= samples_[head_];
                samples_[head_] = value;
                head_ = (head_ + 1u) % capacity_;
            }
            else
            {
                samples_.push_back(value);
            }
            sum_ += value;
            ++pushed_;
        }

        /// <summary>取得窗口内样本和。</summary>
        /// <returns>和；空窗口为 0。</returns>
        [[nodiscard]] Float64 Sum() const noexcept { return sum_; }

        /// <summary>取得窗口内平均值。</summary>
        /// <returns>平均值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Average() const noexcept
        {
            return samples_.empty() ? 0.0 : sum_ / static_cast<Float64>(samples_.size());
        }

        /// <summary>取得窗口内最小值。</summary>
        /// <returns>最小值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Min() const noexcept
        {
            if (samples_.empty()) { return 0.0; }
            Float64 best = SampleAt(0);
            for (SizeType i = 1; i < samples_.size(); ++i)
            {
                const Float64 value = SampleAt(i);
                if (value < best) { best = value; }
            }
            return best;
        }

        /// <summary>取得窗口内最大值。</summary>
        /// <returns>最大值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Max() const noexcept
        {
            if (samples_.empty()) { return 0.0; }
            Float64 best = SampleAt(0);
            for (SizeType i = 1; i < samples_.size(); ++i)
            {
                const Float64 value = SampleAt(i);
                if (value > best) { best = value; }
            }
            return best;
        }

        /// <summary>取得累计压入样本总数。</summary>
        /// <returns>总数。</returns>
        [[nodiscard]] SizeType TotalPushed() const noexcept { return pushed_; }

        /// <summary>清空窗口与累计计数。</summary>
        void Reset() noexcept
        {
            samples_.clear();
            head_ = 0;
            sum_ = 0.0;
            pushed_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "query"; }

    private:
        /// <summary>按逻辑顺序读取第 index 个样本。</summary>
        /// <param name="index">逻辑下标。</param>
        /// <returns>样本值。</returns>
        [[nodiscard]] Float64 SampleAt(SizeType index) const noexcept
        {
            return samples_[(head_ + index) % capacity_];
        }

        /// <summary>窗口容量。</summary>
        SizeType capacity_;
        /// <summary>环形缓冲。</summary>
        std::vector<Float64> samples_;
        /// <summary>最旧样本所在下标。</summary>
        SizeType head_ = 0;
        /// <summary>当前样本和。</summary>
        Float64 sum_ = 0.0;
        /// <summary>累计压入数。</summary>
        SizeType pushed_ = 0;
    };
    /// <summary>查询串键值解析 域的 QueryKeyIndex：有界键索引与最近使用淘汰。</summary>
    class QueryKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit QueryKeyIndex(SizeType capacity = 388u) noexcept
            : capacity_(capacity < 388u ? capacity : 388u) {}

        /// <summary>取得容量。</summary>
        /// <returns>最大条目数。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>取得当前条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>取得命中次数。</summary>
        /// <returns>命中计数。</returns>
        [[nodiscard]] SizeType Hits() const noexcept { return hits_; }

        /// <summary>取得未命中次数。</summary>
        /// <returns>未命中计数。</returns>
        [[nodiscard]] SizeType Misses() const noexcept { return misses_; }

        /// <summary>插入或覆盖键值；满容量时淘汰最久未触碰条目。</summary>
        /// <param name="key">键名。</param>
        /// <param name="value">整数值。</param>
        void Put(const String& key, Int64 value)
        {
            for (Entry& entry : entries_)
            {
                if (entry.Key == key)
                {
                    entry.Value = value;
                    entry.Tick = ++clock_;
                    return;
                }
            }
            if (entries_.size() >= capacity_)
            {
                SizeType victim = 0;
                for (SizeType i = 1; i < entries_.size(); ++i)
                {
                    if (entries_[i].Tick < entries_[victim].Tick) { victim = i; }
                }
                entries_[victim] = Entry{ key, value, ++clock_ };
            }
            else
            {
                entries_.push_back(Entry{ key, value, ++clock_ });
            }
        }

        /// <summary>按键读取值并更新最近使用时间戳。</summary>
        /// <param name="key">键名。</param>
        /// <param name="output">输出值。</param>
        /// <returns>命中返回 true。</returns>
        bool Get(const String& key, Int64& output)
        {
            for (Entry& entry : entries_)
            {
                if (entry.Key == key)
                {
                    output = entry.Value;
                    entry.Tick = ++clock_;
                    ++hits_;
                    return true;
                }
            }
            ++misses_;
            return false;
        }

        /// <summary>删除指定键。</summary>
        /// <param name="key">键名。</param>
        /// <returns>删除成功返回 true。</returns>
        bool Remove(const String& key)
        {
            for (SizeType i = 0; i < entries_.size(); ++i)
            {
                if (entries_[i].Key == key)
                {
                    entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(i));
                    return true;
                }
            }
            return false;
        }

        /// <summary>清空全部条目与计数。</summary>
        void Clear() noexcept
        {
            entries_.clear();
            clock_ = 0;
            hits_ = 0;
            misses_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "query"; }

    private:
        /// <summary>索引条目。</summary>
        struct Entry final
        {
            /// <summary>键名。</summary>
            String Key;
            /// <summary>关联值。</summary>
            Int64 Value = 0;
            /// <summary>最近触碰时钟。</summary>
            UInt64 Tick = 0;
        };
        /// <summary>容量。</summary>
        SizeType capacity_;
        /// <summary>条目表。</summary>
        std::vector<Entry> entries_;
        /// <summary>逻辑时钟。</summary>
        UInt64 clock_ = 0;
        /// <summary>命中计数。</summary>
        SizeType hits_ = 0;
        /// <summary>未命中计数。</summary>
        SizeType misses_ = 0;
    };
    /// <summary>查询串键值解析 域的 QueryRuleValidator：域标识符规则校验与归一化。</summary>
    class QueryRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit QueryRuleValidator(SizeType minLength = 1, SizeType maxLength = 388u) noexcept
            : min_(minLength), max_(maxLength < 388u ? maxLength : 388u) {}

        /// <summary>校验文本是否满足长度、字符集与首字符规则。</summary>
        /// <param name="text">待校验文本。</param>
        /// <returns>符合规则返回 true。</returns>
        [[nodiscard]] bool Validate(const String& text) const noexcept
        {
            if (text.Length() < min_ || text.Length() > max_) { return false; }
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                const bool alnum = (c >= 'a' && c <= 'z') ||
                                   (c >= 'A' && c <= 'Z') ||
                                   (c >= '0' && c <= '9');
                const bool extra = c == '_' || c == '-' || c == '.';
                if (!alnum && !extra) { return false; }
                if (i == 0 && c >= '0' && c <= '9') { return false; }
            }
            return true;
        }

        /// <summary>把文本归一化为小写并折叠连续分隔符。</summary>
        /// <param name="text">源文本。</param>
        /// <returns>归一化文本。</returns>
        [[nodiscard]] String Normalize(const String& text) const
        {
            StringBuilder b;
            bool lastSep = false;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                char c = text[i];
                if (c >= 'A' && c <= 'Z') { c = static_cast<char>(c - 'A' + 'a'); }
                const bool sep = c == '_' || c == '-' || c == '.';
                if (sep)
                {
                    if (!lastSep && !b.IsEmpty()) { b.Append('-'); }
                    lastSep = true;
                }
                else
                {
                    b.Append(c);
                    lastSep = false;
                }
            }
            return b.ToStringMove();
        }

        /// <summary>计算文本的简单 32 位校验值（供去重分桶）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>32 位无符号校验值。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

        /// <summary>取得长度区间文本。</summary>
        /// <returns>形如 "[min,max]" 的描述。</returns>
        [[nodiscard]] String RangeText() const
        {
            StringBuilder b;
            b.Append('[');
            b.Append(static_cast<UInt64>(min_));
            b.Append(',');
            b.Append(static_cast<UInt64>(max_));
            b.Append(']');
            return b.ToStringMove();
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "query"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>查询串键值解析 域的 QueryTokenLexer：键值行词法分析器。</summary>
    class QueryTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit QueryTokenLexer(char separator = '=') noexcept : separator_(separator) {}

        /// <summary>取得分隔符。</summary>
        /// <returns>分隔符字符。</returns>
        [[nodiscard]] char Separator() const noexcept { return separator_; }

        /// <summary>把单行文本切分为最多 limit 个空白分隔的词元。</summary>
        /// <param name="line">输入行。</param>
        /// <returns>词元列表。</returns>
        [[nodiscard]] std::vector<String> Tokenize(const String& line) const
        {
            std::vector<String> tokens;
            SizeType i = 0;
            while (i < line.Length() && tokens.size() < 388u)
            {
                while (i < line.Length() && (line[i] == ' ' || line[i] == '\t')) { ++i; }
                const SizeType start = i;
                while (i < line.Length() && line[i] != ' ' && line[i] != '\t') { ++i; }
                if (i > start)
                {
                    tokens.push_back(line.SubString(start, i - start));
                }
            }
            return tokens;
        }

        /// <summary>解析一行 key=value 配置（跳过以 '#' 开头的注释行）。</summary>
        /// <param name="line">单行文本。</param>
        /// <param name="keyOut">输出键。</param>
        /// <param name="valueOut">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] bool ParsePair(const String& line, String& keyOut,
                                     String& valueOut) const
        {
            const String trimmed = Trim(line);
            if (trimmed.IsEmpty() || trimmed[0] == '#') { return false; }
            for (SizeType i = 0; i < trimmed.Length(); ++i)
            {
                if (trimmed[i] == separator_)
                {
                    keyOut = Trim(trimmed.SubString(0, i));
                    valueOut = Trim(trimmed.SubString(i + 1));
                    return !keyOut.IsEmpty();
                }
            }
            return false;
        }

        /// <summary>去除首尾空白字符。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>去空白后的文本。</returns>
        [[nodiscard]] static String Trim(const String& text)
        {
            SizeType start = 0;
            SizeType end = text.Length();
            while (start < end && (text[start] == ' ' || text[start] == '\t' ||
                                   text[start] == '\r' || text[start] == '\n'))
            {
                ++start;
            }
            while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t' ||
                                   text[end - 1] == '\r' || text[end - 1] == '\n'))
            {
                --end;
            }
            return text.SubString(start, end - start);
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "query"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>查询串键值解析 域的 QueryScheduleQueue：按截止时间排序的任务队列。</summary>
    class QueryScheduleQueue final
    {
    public:
        /// <summary>任务项：截止时间、序号与负载。</summary>
        struct Task final
        {
            /// <summary>截止时间戳。</summary>
            Int64 Deadline = 0;
            /// <summary>入队序号（稳定排序）。</summary>
            UInt64 Sequence = 0;
            /// <summary>任务负载整数。</summary>
            Int64 Payload = 0;
        };

        /// <summary>构造空队列。</summary>
        QueryScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 388u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 388u) { return false; }
            tasks_.push_back(Task{ deadline, ++sequence_, payload });
            return true;
        }

        /// <summary>按截止时间弹出最早任务。</summary>
        /// <param name="output">输出任务。</param>
        /// <returns>队列非空返回 true。</returns>
        bool Pop(Task& output)
        {
            if (tasks_.empty()) { return false; }
            SizeType best = 0;
            for (SizeType i = 1; i < tasks_.size(); ++i)
            {
                const Task& candidate = tasks_[i];
                const Task& current = tasks_[best];
                if (candidate.Deadline < current.Deadline ||
                    (candidate.Deadline == current.Deadline &&
                     candidate.Sequence < current.Sequence))
                {
                    best = i;
                }
            }
            output = tasks_[best];
            tasks_.erase(tasks_.begin() + static_cast<std::ptrdiff_t>(best));
            return true;
        }

        /// <summary>弹出所有截止时间不晚于 now 的任务。</summary>
        /// <param name="now">当前时间。</param>
        /// <returns>弹出的任务列表。</returns>
        [[nodiscard]] std::vector<Task> Due(Int64 now)
        {
            std::vector<Task> result;
            Task item;
            while (Pop(item))
            {
                if (item.Deadline > now)
                {
                    Push(item.Deadline, item.Payload);
                    break;
                }
                result.push_back(item);
            }
            return result;
        }

        /// <summary>清空队列但保留序号计数器。</summary>
        void Clear() noexcept { tasks_.clear(); }

    private:
        /// <summary>任务容器。</summary>
        std::vector<Task> tasks_;
        /// <summary>入队序号。</summary>
        UInt64 sequence_ = 0;
    };
    /// <summary>查询串键值解析 域的 QueryGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class QueryGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        QueryGridScan() noexcept = default;

        /// <summary>计算前缀和（原地放大 1 位：out[0]=0, out[i+1]=sum(0..i)）。</summary>
        /// <param name="values">输入序列。</param>
        /// <returns>长度为 values.size()+1 的前缀和。</returns>
        [[nodiscard]] static std::vector<Int64> PrefixSum(
            const std::vector<Int64>& values)
        {
            std::vector<Int64> result;
            result.reserve(values.size() + 1u);
            Int64 running = 0;
            result.push_back(0);
            for (Int64 value : values)
            {
                running += value;
                result.push_back(running);
            }
            return result;
        }

        /// <summary>滑动窗口最大值（单调队列 O(n)）。</summary>
        /// <param name="values">输入序列。</param>
        /// <param name="window">窗口大小。</param>
        /// <returns>长度为 max(0, n-window+1) 的窗口最大值。</returns>
        [[nodiscard]] static std::vector<Int64> SlidingMax(
            const std::vector<Int64>& values, SizeType window)
        {
            std::vector<Int64> result;
            if (window == 0 || window > values.size() || window > 388u)
            {
                return result;
            }
            // 双端队列用 [head, tail) 区间表示，避免 erase(begin()) 的搬移开销。
            std::vector<SizeType> deque;
            deque.reserve(values.size());
            SizeType head = 0;
            SizeType tail = 0;
            for (SizeType i = 0; i < values.size(); ++i)
            {
                while (tail > head && values[deque[tail - 1u]] <= values[i])
                {
                    --tail;
                }
                if (tail == deque.size()) { deque.push_back(i); }
                else { deque[tail] = i; }
                ++tail;
                if (deque[head] + window <= i) { ++head; }
                if (i + 1u >= window) { result.push_back(values[deque[head]]); }
            }
            return result;
        }

        /// <summary>统计区间内非负连续段数量。</summary>
        /// <param name="values">输入序列。</param>
        /// <returns>连续非负段个数。</returns>
        [[nodiscard]] static SizeType PositiveRuns(const std::vector<Int64>& values)
        {
            SizeType runs = 0;
            bool inRun = false;
            for (Int64 value : values)
            {
                if (value >= 0 && !inRun) { ++runs; inRun = true; }
                else if (value < 0) { inRun = false; }
            }
            return runs;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "query"; }
    };
    /// <summary>查询串键值解析 域的 QueryStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class QueryStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit QueryStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 388u) { return false; }
            transitions_.push_back(Transition{ from, event, to });
            return true;
        }

        /// <summary>按事件触发状态转移并记录历史。</summary>
        /// <param name="event">事件编号。</param>
        /// <returns>存在合法转移返回 true。</returns>
        bool Trigger(Int32 event)
        {
            for (const Transition& transition : transitions_)
            {
                if (transition.From == current_ && transition.Event == event)
                {
                    history_.push_back(current_);
                    current_ = transition.To;
                    ++applied_;
                    return true;
                }
            }
            return false;
        }

        /// <summary>取得当前状态。</summary>
        /// <returns>状态编号。</returns>
        [[nodiscard]] Int32 State() const noexcept { return current_; }

        /// <summary>取得历史长度。</summary>
        /// <returns>历史记录条数。</returns>
        [[nodiscard]] SizeType HistoryCount() const noexcept { return history_.size(); }

        /// <summary>取得累计成功转移次数。</summary>
        /// <returns>转移次数。</returns>
        [[nodiscard]] SizeType Applied() const noexcept { return applied_; }

        /// <summary>读取指定步之前的状态。</summary>
        /// <param name="index">历史下标。</param>
        /// <returns>状态编号；越界返回 -1。</returns>
        [[nodiscard]] Int32 HistoryAt(SizeType index) const noexcept
        {
            return index < history_.size() ? history_[index] : -1;
        }

        /// <summary>重置状态并清空历史。</summary>
        /// <param name="state">新初始状态。</param>
        void Reset(Int32 state = 0) noexcept
        {
            current_ = state;
            history_.clear();
            applied_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "query"; }

    private:
        /// <summary>一条状态转移。</summary>
        struct Transition final
        {
            /// <summary>起始状态。</summary>
            Int32 From;
            /// <summary>触发事件。</summary>
            Int32 Event;
            /// <summary>目标状态。</summary>
            Int32 To;
        };
        /// <summary>转移表。</summary>
        std::vector<Transition> transitions_;
        /// <summary>当前状态。</summary>
        Int32 current_;
        /// <summary>状态历史。</summary>
        std::vector<Int32> history_;
        /// <summary>成功转移计数。</summary>
        SizeType applied_ = 0;
    };
}

// ---------------------------------------------------------------------------
// 批次 178：Header · HTTP 头字段校验
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0178
{
    /// <summary>HTTP 头字段校验 域的 HeaderWindowMetric：定长滑动窗口统计器。</summary>
    class HeaderWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit HeaderWindowMetric(SizeType capacity = 412u) noexcept
            : capacity_(capacity < 412u ? capacity : 412u) {}

        /// <summary>取得窗口容量。</summary>
        /// <returns>容量值。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>取得当前窗口内样本数。</summary>
        /// <returns>样本数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return samples_.size(); }

        /// <summary>压入一个样本，超出容量时淘汰最旧样本。</summary>
        /// <param name="value">样本值。</param>
        void Push(Float64 value)
        {
            if (samples_.size() == capacity_)
            {
                sum_ -= samples_[head_];
                samples_[head_] = value;
                head_ = (head_ + 1u) % capacity_;
            }
            else
            {
                samples_.push_back(value);
            }
            sum_ += value;
            ++pushed_;
        }

        /// <summary>取得窗口内样本和。</summary>
        /// <returns>和；空窗口为 0。</returns>
        [[nodiscard]] Float64 Sum() const noexcept { return sum_; }

        /// <summary>取得窗口内平均值。</summary>
        /// <returns>平均值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Average() const noexcept
        {
            return samples_.empty() ? 0.0 : sum_ / static_cast<Float64>(samples_.size());
        }

        /// <summary>取得窗口内最小值。</summary>
        /// <returns>最小值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Min() const noexcept
        {
            if (samples_.empty()) { return 0.0; }
            Float64 best = SampleAt(0);
            for (SizeType i = 1; i < samples_.size(); ++i)
            {
                const Float64 value = SampleAt(i);
                if (value < best) { best = value; }
            }
            return best;
        }

        /// <summary>取得窗口内最大值。</summary>
        /// <returns>最大值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Max() const noexcept
        {
            if (samples_.empty()) { return 0.0; }
            Float64 best = SampleAt(0);
            for (SizeType i = 1; i < samples_.size(); ++i)
            {
                const Float64 value = SampleAt(i);
                if (value > best) { best = value; }
            }
            return best;
        }

        /// <summary>取得累计压入样本总数。</summary>
        /// <returns>总数。</returns>
        [[nodiscard]] SizeType TotalPushed() const noexcept { return pushed_; }

        /// <summary>清空窗口与累计计数。</summary>
        void Reset() noexcept
        {
            samples_.clear();
            head_ = 0;
            sum_ = 0.0;
            pushed_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "header"; }

    private:
        /// <summary>按逻辑顺序读取第 index 个样本。</summary>
        /// <param name="index">逻辑下标。</param>
        /// <returns>样本值。</returns>
        [[nodiscard]] Float64 SampleAt(SizeType index) const noexcept
        {
            return samples_[(head_ + index) % capacity_];
        }

        /// <summary>窗口容量。</summary>
        SizeType capacity_;
        /// <summary>环形缓冲。</summary>
        std::vector<Float64> samples_;
        /// <summary>最旧样本所在下标。</summary>
        SizeType head_ = 0;
        /// <summary>当前样本和。</summary>
        Float64 sum_ = 0.0;
        /// <summary>累计压入数。</summary>
        SizeType pushed_ = 0;
    };
    /// <summary>HTTP 头字段校验 域的 HeaderKeyIndex：有界键索引与最近使用淘汰。</summary>
    class HeaderKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit HeaderKeyIndex(SizeType capacity = 412u) noexcept
            : capacity_(capacity < 412u ? capacity : 412u) {}

        /// <summary>取得容量。</summary>
        /// <returns>最大条目数。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>取得当前条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>取得命中次数。</summary>
        /// <returns>命中计数。</returns>
        [[nodiscard]] SizeType Hits() const noexcept { return hits_; }

        /// <summary>取得未命中次数。</summary>
        /// <returns>未命中计数。</returns>
        [[nodiscard]] SizeType Misses() const noexcept { return misses_; }

        /// <summary>插入或覆盖键值；满容量时淘汰最久未触碰条目。</summary>
        /// <param name="key">键名。</param>
        /// <param name="value">整数值。</param>
        void Put(const String& key, Int64 value)
        {
            for (Entry& entry : entries_)
            {
                if (entry.Key == key)
                {
                    entry.Value = value;
                    entry.Tick = ++clock_;
                    return;
                }
            }
            if (entries_.size() >= capacity_)
            {
                SizeType victim = 0;
                for (SizeType i = 1; i < entries_.size(); ++i)
                {
                    if (entries_[i].Tick < entries_[victim].Tick) { victim = i; }
                }
                entries_[victim] = Entry{ key, value, ++clock_ };
            }
            else
            {
                entries_.push_back(Entry{ key, value, ++clock_ });
            }
        }

        /// <summary>按键读取值并更新最近使用时间戳。</summary>
        /// <param name="key">键名。</param>
        /// <param name="output">输出值。</param>
        /// <returns>命中返回 true。</returns>
        bool Get(const String& key, Int64& output)
        {
            for (Entry& entry : entries_)
            {
                if (entry.Key == key)
                {
                    output = entry.Value;
                    entry.Tick = ++clock_;
                    ++hits_;
                    return true;
                }
            }
            ++misses_;
            return false;
        }

        /// <summary>删除指定键。</summary>
        /// <param name="key">键名。</param>
        /// <returns>删除成功返回 true。</returns>
        bool Remove(const String& key)
        {
            for (SizeType i = 0; i < entries_.size(); ++i)
            {
                if (entries_[i].Key == key)
                {
                    entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(i));
                    return true;
                }
            }
            return false;
        }

        /// <summary>清空全部条目与计数。</summary>
        void Clear() noexcept
        {
            entries_.clear();
            clock_ = 0;
            hits_ = 0;
            misses_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "header"; }

    private:
        /// <summary>索引条目。</summary>
        struct Entry final
        {
            /// <summary>键名。</summary>
            String Key;
            /// <summary>关联值。</summary>
            Int64 Value = 0;
            /// <summary>最近触碰时钟。</summary>
            UInt64 Tick = 0;
        };
        /// <summary>容量。</summary>
        SizeType capacity_;
        /// <summary>条目表。</summary>
        std::vector<Entry> entries_;
        /// <summary>逻辑时钟。</summary>
        UInt64 clock_ = 0;
        /// <summary>命中计数。</summary>
        SizeType hits_ = 0;
        /// <summary>未命中计数。</summary>
        SizeType misses_ = 0;
    };
    /// <summary>HTTP 头字段校验 域的 HeaderRuleValidator：域标识符规则校验与归一化。</summary>
    class HeaderRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit HeaderRuleValidator(SizeType minLength = 1, SizeType maxLength = 412u) noexcept
            : min_(minLength), max_(maxLength < 412u ? maxLength : 412u) {}

        /// <summary>校验文本是否满足长度、字符集与首字符规则。</summary>
        /// <param name="text">待校验文本。</param>
        /// <returns>符合规则返回 true。</returns>
        [[nodiscard]] bool Validate(const String& text) const noexcept
        {
            if (text.Length() < min_ || text.Length() > max_) { return false; }
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                const bool alnum = (c >= 'a' && c <= 'z') ||
                                   (c >= 'A' && c <= 'Z') ||
                                   (c >= '0' && c <= '9');
                const bool extra = c == '_' || c == '-' || c == '.';
                if (!alnum && !extra) { return false; }
                if (i == 0 && c >= '0' && c <= '9') { return false; }
            }
            return true;
        }

        /// <summary>把文本归一化为小写并折叠连续分隔符。</summary>
        /// <param name="text">源文本。</param>
        /// <returns>归一化文本。</returns>
        [[nodiscard]] String Normalize(const String& text) const
        {
            StringBuilder b;
            bool lastSep = false;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                char c = text[i];
                if (c >= 'A' && c <= 'Z') { c = static_cast<char>(c - 'A' + 'a'); }
                const bool sep = c == '_' || c == '-' || c == '.';
                if (sep)
                {
                    if (!lastSep && !b.IsEmpty()) { b.Append('-'); }
                    lastSep = true;
                }
                else
                {
                    b.Append(c);
                    lastSep = false;
                }
            }
            return b.ToStringMove();
        }

        /// <summary>计算文本的简单 32 位校验值（供去重分桶）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>32 位无符号校验值。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

        /// <summary>取得长度区间文本。</summary>
        /// <returns>形如 "[min,max]" 的描述。</returns>
        [[nodiscard]] String RangeText() const
        {
            StringBuilder b;
            b.Append('[');
            b.Append(static_cast<UInt64>(min_));
            b.Append(',');
            b.Append(static_cast<UInt64>(max_));
            b.Append(']');
            return b.ToStringMove();
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "header"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>HTTP 头字段校验 域的 HeaderTokenLexer：键值行词法分析器。</summary>
    class HeaderTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit HeaderTokenLexer(char separator = '=') noexcept : separator_(separator) {}

        /// <summary>取得分隔符。</summary>
        /// <returns>分隔符字符。</returns>
        [[nodiscard]] char Separator() const noexcept { return separator_; }

        /// <summary>把单行文本切分为最多 limit 个空白分隔的词元。</summary>
        /// <param name="line">输入行。</param>
        /// <returns>词元列表。</returns>
        [[nodiscard]] std::vector<String> Tokenize(const String& line) const
        {
            std::vector<String> tokens;
            SizeType i = 0;
            while (i < line.Length() && tokens.size() < 412u)
            {
                while (i < line.Length() && (line[i] == ' ' || line[i] == '\t')) { ++i; }
                const SizeType start = i;
                while (i < line.Length() && line[i] != ' ' && line[i] != '\t') { ++i; }
                if (i > start)
                {
                    tokens.push_back(line.SubString(start, i - start));
                }
            }
            return tokens;
        }

        /// <summary>解析一行 key=value 配置（跳过以 '#' 开头的注释行）。</summary>
        /// <param name="line">单行文本。</param>
        /// <param name="keyOut">输出键。</param>
        /// <param name="valueOut">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] bool ParsePair(const String& line, String& keyOut,
                                     String& valueOut) const
        {
            const String trimmed = Trim(line);
            if (trimmed.IsEmpty() || trimmed[0] == '#') { return false; }
            for (SizeType i = 0; i < trimmed.Length(); ++i)
            {
                if (trimmed[i] == separator_)
                {
                    keyOut = Trim(trimmed.SubString(0, i));
                    valueOut = Trim(trimmed.SubString(i + 1));
                    return !keyOut.IsEmpty();
                }
            }
            return false;
        }

        /// <summary>去除首尾空白字符。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>去空白后的文本。</returns>
        [[nodiscard]] static String Trim(const String& text)
        {
            SizeType start = 0;
            SizeType end = text.Length();
            while (start < end && (text[start] == ' ' || text[start] == '\t' ||
                                   text[start] == '\r' || text[start] == '\n'))
            {
                ++start;
            }
            while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t' ||
                                   text[end - 1] == '\r' || text[end - 1] == '\n'))
            {
                --end;
            }
            return text.SubString(start, end - start);
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "header"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>HTTP 头字段校验 域的 HeaderScheduleQueue：按截止时间排序的任务队列。</summary>
    class HeaderScheduleQueue final
    {
    public:
        /// <summary>任务项：截止时间、序号与负载。</summary>
        struct Task final
        {
            /// <summary>截止时间戳。</summary>
            Int64 Deadline = 0;
            /// <summary>入队序号（稳定排序）。</summary>
            UInt64 Sequence = 0;
            /// <summary>任务负载整数。</summary>
            Int64 Payload = 0;
        };

        /// <summary>构造空队列。</summary>
        HeaderScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 412u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 412u) { return false; }
            tasks_.push_back(Task{ deadline, ++sequence_, payload });
            return true;
        }

        /// <summary>按截止时间弹出最早任务。</summary>
        /// <param name="output">输出任务。</param>
        /// <returns>队列非空返回 true。</returns>
        bool Pop(Task& output)
        {
            if (tasks_.empty()) { return false; }
            SizeType best = 0;
            for (SizeType i = 1; i < tasks_.size(); ++i)
            {
                const Task& candidate = tasks_[i];
                const Task& current = tasks_[best];
                if (candidate.Deadline < current.Deadline ||
                    (candidate.Deadline == current.Deadline &&
                     candidate.Sequence < current.Sequence))
                {
                    best = i;
                }
            }
            output = tasks_[best];
            tasks_.erase(tasks_.begin() + static_cast<std::ptrdiff_t>(best));
            return true;
        }

        /// <summary>弹出所有截止时间不晚于 now 的任务。</summary>
        /// <param name="now">当前时间。</param>
        /// <returns>弹出的任务列表。</returns>
        [[nodiscard]] std::vector<Task> Due(Int64 now)
        {
            std::vector<Task> result;
            Task item;
            while (Pop(item))
            {
                if (item.Deadline > now)
                {
                    Push(item.Deadline, item.Payload);
                    break;
                }
                result.push_back(item);
            }
            return result;
        }

        /// <summary>清空队列但保留序号计数器。</summary>
        void Clear() noexcept { tasks_.clear(); }

    private:
        /// <summary>任务容器。</summary>
        std::vector<Task> tasks_;
        /// <summary>入队序号。</summary>
        UInt64 sequence_ = 0;
    };
    /// <summary>HTTP 头字段校验 域的 HeaderGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class HeaderGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        HeaderGridScan() noexcept = default;

        /// <summary>计算前缀和（原地放大 1 位：out[0]=0, out[i+1]=sum(0..i)）。</summary>
        /// <param name="values">输入序列。</param>
        /// <returns>长度为 values.size()+1 的前缀和。</returns>
        [[nodiscard]] static std::vector<Int64> PrefixSum(
            const std::vector<Int64>& values)
        {
            std::vector<Int64> result;
            result.reserve(values.size() + 1u);
            Int64 running = 0;
            result.push_back(0);
            for (Int64 value : values)
            {
                running += value;
                result.push_back(running);
            }
            return result;
        }

        /// <summary>滑动窗口最大值（单调队列 O(n)）。</summary>
        /// <param name="values">输入序列。</param>
        /// <param name="window">窗口大小。</param>
        /// <returns>长度为 max(0, n-window+1) 的窗口最大值。</returns>
        [[nodiscard]] static std::vector<Int64> SlidingMax(
            const std::vector<Int64>& values, SizeType window)
        {
            std::vector<Int64> result;
            if (window == 0 || window > values.size() || window > 412u)
            {
                return result;
            }
            // 双端队列用 [head, tail) 区间表示，避免 erase(begin()) 的搬移开销。
            std::vector<SizeType> deque;
            deque.reserve(values.size());
            SizeType head = 0;
            SizeType tail = 0;
            for (SizeType i = 0; i < values.size(); ++i)
            {
                while (tail > head && values[deque[tail - 1u]] <= values[i])
                {
                    --tail;
                }
                if (tail == deque.size()) { deque.push_back(i); }
                else { deque[tail] = i; }
                ++tail;
                if (deque[head] + window <= i) { ++head; }
                if (i + 1u >= window) { result.push_back(values[deque[head]]); }
            }
            return result;
        }

        /// <summary>统计区间内非负连续段数量。</summary>
        /// <param name="values">输入序列。</param>
        /// <returns>连续非负段个数。</returns>
        [[nodiscard]] static SizeType PositiveRuns(const std::vector<Int64>& values)
        {
            SizeType runs = 0;
            bool inRun = false;
            for (Int64 value : values)
            {
                if (value >= 0 && !inRun) { ++runs; inRun = true; }
                else if (value < 0) { inRun = false; }
            }
            return runs;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "header"; }
    };
    /// <summary>HTTP 头字段校验 域的 HeaderStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class HeaderStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit HeaderStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 412u) { return false; }
            transitions_.push_back(Transition{ from, event, to });
            return true;
        }

        /// <summary>按事件触发状态转移并记录历史。</summary>
        /// <param name="event">事件编号。</param>
        /// <returns>存在合法转移返回 true。</returns>
        bool Trigger(Int32 event)
        {
            for (const Transition& transition : transitions_)
            {
                if (transition.From == current_ && transition.Event == event)
                {
                    history_.push_back(current_);
                    current_ = transition.To;
                    ++applied_;
                    return true;
                }
            }
            return false;
        }

        /// <summary>取得当前状态。</summary>
        /// <returns>状态编号。</returns>
        [[nodiscard]] Int32 State() const noexcept { return current_; }

        /// <summary>取得历史长度。</summary>
        /// <returns>历史记录条数。</returns>
        [[nodiscard]] SizeType HistoryCount() const noexcept { return history_.size(); }

        /// <summary>取得累计成功转移次数。</summary>
        /// <returns>转移次数。</returns>
        [[nodiscard]] SizeType Applied() const noexcept { return applied_; }

        /// <summary>读取指定步之前的状态。</summary>
        /// <param name="index">历史下标。</param>
        /// <returns>状态编号；越界返回 -1。</returns>
        [[nodiscard]] Int32 HistoryAt(SizeType index) const noexcept
        {
            return index < history_.size() ? history_[index] : -1;
        }

        /// <summary>重置状态并清空历史。</summary>
        /// <param name="state">新初始状态。</param>
        void Reset(Int32 state = 0) noexcept
        {
            current_ = state;
            history_.clear();
            applied_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "header"; }

    private:
        /// <summary>一条状态转移。</summary>
        struct Transition final
        {
            /// <summary>起始状态。</summary>
            Int32 From;
            /// <summary>触发事件。</summary>
            Int32 Event;
            /// <summary>目标状态。</summary>
            Int32 To;
        };
        /// <summary>转移表。</summary>
        std::vector<Transition> transitions_;
        /// <summary>当前状态。</summary>
        Int32 current_;
        /// <summary>状态历史。</summary>
        std::vector<Int32> history_;
        /// <summary>成功转移计数。</summary>
        SizeType applied_ = 0;
    };
}

// ---------------------------------------------------------------------------
// 批次 179：Cookie · Cookie 属性词法
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0179
{
    /// <summary>Cookie 属性词法 域的 CookieWindowMetric：定长滑动窗口统计器。</summary>
    class CookieWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit CookieWindowMetric(SizeType capacity = 429u) noexcept
            : capacity_(capacity < 429u ? capacity : 429u) {}

        /// <summary>取得窗口容量。</summary>
        /// <returns>容量值。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>取得当前窗口内样本数。</summary>
        /// <returns>样本数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return samples_.size(); }

        /// <summary>压入一个样本，超出容量时淘汰最旧样本。</summary>
        /// <param name="value">样本值。</param>
        void Push(Float64 value)
        {
            if (samples_.size() == capacity_)
            {
                sum_ -= samples_[head_];
                samples_[head_] = value;
                head_ = (head_ + 1u) % capacity_;
            }
            else
            {
                samples_.push_back(value);
            }
            sum_ += value;
            ++pushed_;
        }

        /// <summary>取得窗口内样本和。</summary>
        /// <returns>和；空窗口为 0。</returns>
        [[nodiscard]] Float64 Sum() const noexcept { return sum_; }

        /// <summary>取得窗口内平均值。</summary>
        /// <returns>平均值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Average() const noexcept
        {
            return samples_.empty() ? 0.0 : sum_ / static_cast<Float64>(samples_.size());
        }

        /// <summary>取得窗口内最小值。</summary>
        /// <returns>最小值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Min() const noexcept
        {
            if (samples_.empty()) { return 0.0; }
            Float64 best = SampleAt(0);
            for (SizeType i = 1; i < samples_.size(); ++i)
            {
                const Float64 value = SampleAt(i);
                if (value < best) { best = value; }
            }
            return best;
        }

        /// <summary>取得窗口内最大值。</summary>
        /// <returns>最大值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Max() const noexcept
        {
            if (samples_.empty()) { return 0.0; }
            Float64 best = SampleAt(0);
            for (SizeType i = 1; i < samples_.size(); ++i)
            {
                const Float64 value = SampleAt(i);
                if (value > best) { best = value; }
            }
            return best;
        }

        /// <summary>取得累计压入样本总数。</summary>
        /// <returns>总数。</returns>
        [[nodiscard]] SizeType TotalPushed() const noexcept { return pushed_; }

        /// <summary>清空窗口与累计计数。</summary>
        void Reset() noexcept
        {
            samples_.clear();
            head_ = 0;
            sum_ = 0.0;
            pushed_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "cookie"; }

    private:
        /// <summary>按逻辑顺序读取第 index 个样本。</summary>
        /// <param name="index">逻辑下标。</param>
        /// <returns>样本值。</returns>
        [[nodiscard]] Float64 SampleAt(SizeType index) const noexcept
        {
            return samples_[(head_ + index) % capacity_];
        }

        /// <summary>窗口容量。</summary>
        SizeType capacity_;
        /// <summary>环形缓冲。</summary>
        std::vector<Float64> samples_;
        /// <summary>最旧样本所在下标。</summary>
        SizeType head_ = 0;
        /// <summary>当前样本和。</summary>
        Float64 sum_ = 0.0;
        /// <summary>累计压入数。</summary>
        SizeType pushed_ = 0;
    };
    /// <summary>Cookie 属性词法 域的 CookieKeyIndex：有界键索引与最近使用淘汰。</summary>
    class CookieKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit CookieKeyIndex(SizeType capacity = 429u) noexcept
            : capacity_(capacity < 429u ? capacity : 429u) {}

        /// <summary>取得容量。</summary>
        /// <returns>最大条目数。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>取得当前条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>取得命中次数。</summary>
        /// <returns>命中计数。</returns>
        [[nodiscard]] SizeType Hits() const noexcept { return hits_; }

        /// <summary>取得未命中次数。</summary>
        /// <returns>未命中计数。</returns>
        [[nodiscard]] SizeType Misses() const noexcept { return misses_; }

        /// <summary>插入或覆盖键值；满容量时淘汰最久未触碰条目。</summary>
        /// <param name="key">键名。</param>
        /// <param name="value">整数值。</param>
        void Put(const String& key, Int64 value)
        {
            for (Entry& entry : entries_)
            {
                if (entry.Key == key)
                {
                    entry.Value = value;
                    entry.Tick = ++clock_;
                    return;
                }
            }
            if (entries_.size() >= capacity_)
            {
                SizeType victim = 0;
                for (SizeType i = 1; i < entries_.size(); ++i)
                {
                    if (entries_[i].Tick < entries_[victim].Tick) { victim = i; }
                }
                entries_[victim] = Entry{ key, value, ++clock_ };
            }
            else
            {
                entries_.push_back(Entry{ key, value, ++clock_ });
            }
        }

        /// <summary>按键读取值并更新最近使用时间戳。</summary>
        /// <param name="key">键名。</param>
        /// <param name="output">输出值。</param>
        /// <returns>命中返回 true。</returns>
        bool Get(const String& key, Int64& output)
        {
            for (Entry& entry : entries_)
            {
                if (entry.Key == key)
                {
                    output = entry.Value;
                    entry.Tick = ++clock_;
                    ++hits_;
                    return true;
                }
            }
            ++misses_;
            return false;
        }

        /// <summary>删除指定键。</summary>
        /// <param name="key">键名。</param>
        /// <returns>删除成功返回 true。</returns>
        bool Remove(const String& key)
        {
            for (SizeType i = 0; i < entries_.size(); ++i)
            {
                if (entries_[i].Key == key)
                {
                    entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(i));
                    return true;
                }
            }
            return false;
        }

        /// <summary>清空全部条目与计数。</summary>
        void Clear() noexcept
        {
            entries_.clear();
            clock_ = 0;
            hits_ = 0;
            misses_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "cookie"; }

    private:
        /// <summary>索引条目。</summary>
        struct Entry final
        {
            /// <summary>键名。</summary>
            String Key;
            /// <summary>关联值。</summary>
            Int64 Value = 0;
            /// <summary>最近触碰时钟。</summary>
            UInt64 Tick = 0;
        };
        /// <summary>容量。</summary>
        SizeType capacity_;
        /// <summary>条目表。</summary>
        std::vector<Entry> entries_;
        /// <summary>逻辑时钟。</summary>
        UInt64 clock_ = 0;
        /// <summary>命中计数。</summary>
        SizeType hits_ = 0;
        /// <summary>未命中计数。</summary>
        SizeType misses_ = 0;
    };
    /// <summary>Cookie 属性词法 域的 CookieRuleValidator：域标识符规则校验与归一化。</summary>
    class CookieRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit CookieRuleValidator(SizeType minLength = 1, SizeType maxLength = 429u) noexcept
            : min_(minLength), max_(maxLength < 429u ? maxLength : 429u) {}

        /// <summary>校验文本是否满足长度、字符集与首字符规则。</summary>
        /// <param name="text">待校验文本。</param>
        /// <returns>符合规则返回 true。</returns>
        [[nodiscard]] bool Validate(const String& text) const noexcept
        {
            if (text.Length() < min_ || text.Length() > max_) { return false; }
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                const bool alnum = (c >= 'a' && c <= 'z') ||
                                   (c >= 'A' && c <= 'Z') ||
                                   (c >= '0' && c <= '9');
                const bool extra = c == '_' || c == '-' || c == '.';
                if (!alnum && !extra) { return false; }
                if (i == 0 && c >= '0' && c <= '9') { return false; }
            }
            return true;
        }

        /// <summary>把文本归一化为小写并折叠连续分隔符。</summary>
        /// <param name="text">源文本。</param>
        /// <returns>归一化文本。</returns>
        [[nodiscard]] String Normalize(const String& text) const
        {
            StringBuilder b;
            bool lastSep = false;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                char c = text[i];
                if (c >= 'A' && c <= 'Z') { c = static_cast<char>(c - 'A' + 'a'); }
                const bool sep = c == '_' || c == '-' || c == '.';
                if (sep)
                {
                    if (!lastSep && !b.IsEmpty()) { b.Append('-'); }
                    lastSep = true;
                }
                else
                {
                    b.Append(c);
                    lastSep = false;
                }
            }
            return b.ToStringMove();
        }

        /// <summary>计算文本的简单 32 位校验值（供去重分桶）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>32 位无符号校验值。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

        /// <summary>取得长度区间文本。</summary>
        /// <returns>形如 "[min,max]" 的描述。</returns>
        [[nodiscard]] String RangeText() const
        {
            StringBuilder b;
            b.Append('[');
            b.Append(static_cast<UInt64>(min_));
            b.Append(',');
            b.Append(static_cast<UInt64>(max_));
            b.Append(']');
            return b.ToStringMove();
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "cookie"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>Cookie 属性词法 域的 CookieTokenLexer：键值行词法分析器。</summary>
    class CookieTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit CookieTokenLexer(char separator = '=') noexcept : separator_(separator) {}

        /// <summary>取得分隔符。</summary>
        /// <returns>分隔符字符。</returns>
        [[nodiscard]] char Separator() const noexcept { return separator_; }

        /// <summary>把单行文本切分为最多 limit 个空白分隔的词元。</summary>
        /// <param name="line">输入行。</param>
        /// <returns>词元列表。</returns>
        [[nodiscard]] std::vector<String> Tokenize(const String& line) const
        {
            std::vector<String> tokens;
            SizeType i = 0;
            while (i < line.Length() && tokens.size() < 429u)
            {
                while (i < line.Length() && (line[i] == ' ' || line[i] == '\t')) { ++i; }
                const SizeType start = i;
                while (i < line.Length() && line[i] != ' ' && line[i] != '\t') { ++i; }
                if (i > start)
                {
                    tokens.push_back(line.SubString(start, i - start));
                }
            }
            return tokens;
        }

        /// <summary>解析一行 key=value 配置（跳过以 '#' 开头的注释行）。</summary>
        /// <param name="line">单行文本。</param>
        /// <param name="keyOut">输出键。</param>
        /// <param name="valueOut">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] bool ParsePair(const String& line, String& keyOut,
                                     String& valueOut) const
        {
            const String trimmed = Trim(line);
            if (trimmed.IsEmpty() || trimmed[0] == '#') { return false; }
            for (SizeType i = 0; i < trimmed.Length(); ++i)
            {
                if (trimmed[i] == separator_)
                {
                    keyOut = Trim(trimmed.SubString(0, i));
                    valueOut = Trim(trimmed.SubString(i + 1));
                    return !keyOut.IsEmpty();
                }
            }
            return false;
        }

        /// <summary>去除首尾空白字符。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>去空白后的文本。</returns>
        [[nodiscard]] static String Trim(const String& text)
        {
            SizeType start = 0;
            SizeType end = text.Length();
            while (start < end && (text[start] == ' ' || text[start] == '\t' ||
                                   text[start] == '\r' || text[start] == '\n'))
            {
                ++start;
            }
            while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t' ||
                                   text[end - 1] == '\r' || text[end - 1] == '\n'))
            {
                --end;
            }
            return text.SubString(start, end - start);
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "cookie"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>Cookie 属性词法 域的 CookieScheduleQueue：按截止时间排序的任务队列。</summary>
    class CookieScheduleQueue final
    {
    public:
        /// <summary>任务项：截止时间、序号与负载。</summary>
        struct Task final
        {
            /// <summary>截止时间戳。</summary>
            Int64 Deadline = 0;
            /// <summary>入队序号（稳定排序）。</summary>
            UInt64 Sequence = 0;
            /// <summary>任务负载整数。</summary>
            Int64 Payload = 0;
        };

        /// <summary>构造空队列。</summary>
        CookieScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 429u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 429u) { return false; }
            tasks_.push_back(Task{ deadline, ++sequence_, payload });
            return true;
        }

        /// <summary>按截止时间弹出最早任务。</summary>
        /// <param name="output">输出任务。</param>
        /// <returns>队列非空返回 true。</returns>
        bool Pop(Task& output)
        {
            if (tasks_.empty()) { return false; }
            SizeType best = 0;
            for (SizeType i = 1; i < tasks_.size(); ++i)
            {
                const Task& candidate = tasks_[i];
                const Task& current = tasks_[best];
                if (candidate.Deadline < current.Deadline ||
                    (candidate.Deadline == current.Deadline &&
                     candidate.Sequence < current.Sequence))
                {
                    best = i;
                }
            }
            output = tasks_[best];
            tasks_.erase(tasks_.begin() + static_cast<std::ptrdiff_t>(best));
            return true;
        }

        /// <summary>弹出所有截止时间不晚于 now 的任务。</summary>
        /// <param name="now">当前时间。</param>
        /// <returns>弹出的任务列表。</returns>
        [[nodiscard]] std::vector<Task> Due(Int64 now)
        {
            std::vector<Task> result;
            Task item;
            while (Pop(item))
            {
                if (item.Deadline > now)
                {
                    Push(item.Deadline, item.Payload);
                    break;
                }
                result.push_back(item);
            }
            return result;
        }

        /// <summary>清空队列但保留序号计数器。</summary>
        void Clear() noexcept { tasks_.clear(); }

    private:
        /// <summary>任务容器。</summary>
        std::vector<Task> tasks_;
        /// <summary>入队序号。</summary>
        UInt64 sequence_ = 0;
    };
    /// <summary>Cookie 属性词法 域的 CookieGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class CookieGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        CookieGridScan() noexcept = default;

        /// <summary>计算前缀和（原地放大 1 位：out[0]=0, out[i+1]=sum(0..i)）。</summary>
        /// <param name="values">输入序列。</param>
        /// <returns>长度为 values.size()+1 的前缀和。</returns>
        [[nodiscard]] static std::vector<Int64> PrefixSum(
            const std::vector<Int64>& values)
        {
            std::vector<Int64> result;
            result.reserve(values.size() + 1u);
            Int64 running = 0;
            result.push_back(0);
            for (Int64 value : values)
            {
                running += value;
                result.push_back(running);
            }
            return result;
        }

        /// <summary>滑动窗口最大值（单调队列 O(n)）。</summary>
        /// <param name="values">输入序列。</param>
        /// <param name="window">窗口大小。</param>
        /// <returns>长度为 max(0, n-window+1) 的窗口最大值。</returns>
        [[nodiscard]] static std::vector<Int64> SlidingMax(
            const std::vector<Int64>& values, SizeType window)
        {
            std::vector<Int64> result;
            if (window == 0 || window > values.size() || window > 429u)
            {
                return result;
            }
            // 双端队列用 [head, tail) 区间表示，避免 erase(begin()) 的搬移开销。
            std::vector<SizeType> deque;
            deque.reserve(values.size());
            SizeType head = 0;
            SizeType tail = 0;
            for (SizeType i = 0; i < values.size(); ++i)
            {
                while (tail > head && values[deque[tail - 1u]] <= values[i])
                {
                    --tail;
                }
                if (tail == deque.size()) { deque.push_back(i); }
                else { deque[tail] = i; }
                ++tail;
                if (deque[head] + window <= i) { ++head; }
                if (i + 1u >= window) { result.push_back(values[deque[head]]); }
            }
            return result;
        }

        /// <summary>统计区间内非负连续段数量。</summary>
        /// <param name="values">输入序列。</param>
        /// <returns>连续非负段个数。</returns>
        [[nodiscard]] static SizeType PositiveRuns(const std::vector<Int64>& values)
        {
            SizeType runs = 0;
            bool inRun = false;
            for (Int64 value : values)
            {
                if (value >= 0 && !inRun) { ++runs; inRun = true; }
                else if (value < 0) { inRun = false; }
            }
            return runs;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "cookie"; }
    };
    /// <summary>Cookie 属性词法 域的 CookieStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class CookieStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit CookieStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 429u) { return false; }
            transitions_.push_back(Transition{ from, event, to });
            return true;
        }

        /// <summary>按事件触发状态转移并记录历史。</summary>
        /// <param name="event">事件编号。</param>
        /// <returns>存在合法转移返回 true。</returns>
        bool Trigger(Int32 event)
        {
            for (const Transition& transition : transitions_)
            {
                if (transition.From == current_ && transition.Event == event)
                {
                    history_.push_back(current_);
                    current_ = transition.To;
                    ++applied_;
                    return true;
                }
            }
            return false;
        }

        /// <summary>取得当前状态。</summary>
        /// <returns>状态编号。</returns>
        [[nodiscard]] Int32 State() const noexcept { return current_; }

        /// <summary>取得历史长度。</summary>
        /// <returns>历史记录条数。</returns>
        [[nodiscard]] SizeType HistoryCount() const noexcept { return history_.size(); }

        /// <summary>取得累计成功转移次数。</summary>
        /// <returns>转移次数。</returns>
        [[nodiscard]] SizeType Applied() const noexcept { return applied_; }

        /// <summary>读取指定步之前的状态。</summary>
        /// <param name="index">历史下标。</param>
        /// <returns>状态编号；越界返回 -1。</returns>
        [[nodiscard]] Int32 HistoryAt(SizeType index) const noexcept
        {
            return index < history_.size() ? history_[index] : -1;
        }

        /// <summary>重置状态并清空历史。</summary>
        /// <param name="state">新初始状态。</param>
        void Reset(Int32 state = 0) noexcept
        {
            current_ = state;
            history_.clear();
            applied_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "cookie"; }

    private:
        /// <summary>一条状态转移。</summary>
        struct Transition final
        {
            /// <summary>起始状态。</summary>
            Int32 From;
            /// <summary>触发事件。</summary>
            Int32 Event;
            /// <summary>目标状态。</summary>
            Int32 To;
        };
        /// <summary>转移表。</summary>
        std::vector<Transition> transitions_;
        /// <summary>当前状态。</summary>
        Int32 current_;
        /// <summary>状态历史。</summary>
        std::vector<Int32> history_;
        /// <summary>成功转移计数。</summary>
        SizeType applied_ = 0;
    };
}

// ---------------------------------------------------------------------------
// 批次 180：Uri · URI 片段与参数
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0180
{
    /// <summary>URI 片段与参数 域的 UriWindowMetric：定长滑动窗口统计器。</summary>
    class UriWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit UriWindowMetric(SizeType capacity = 425u) noexcept
            : capacity_(capacity < 425u ? capacity : 425u) {}

        /// <summary>取得窗口容量。</summary>
        /// <returns>容量值。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>取得当前窗口内样本数。</summary>
        /// <returns>样本数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return samples_.size(); }

        /// <summary>压入一个样本，超出容量时淘汰最旧样本。</summary>
        /// <param name="value">样本值。</param>
        void Push(Float64 value)
        {
            if (samples_.size() == capacity_)
            {
                sum_ -= samples_[head_];
                samples_[head_] = value;
                head_ = (head_ + 1u) % capacity_;
            }
            else
            {
                samples_.push_back(value);
            }
            sum_ += value;
            ++pushed_;
        }

        /// <summary>取得窗口内样本和。</summary>
        /// <returns>和；空窗口为 0。</returns>
        [[nodiscard]] Float64 Sum() const noexcept { return sum_; }

        /// <summary>取得窗口内平均值。</summary>
        /// <returns>平均值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Average() const noexcept
        {
            return samples_.empty() ? 0.0 : sum_ / static_cast<Float64>(samples_.size());
        }

        /// <summary>取得窗口内最小值。</summary>
        /// <returns>最小值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Min() const noexcept
        {
            if (samples_.empty()) { return 0.0; }
            Float64 best = SampleAt(0);
            for (SizeType i = 1; i < samples_.size(); ++i)
            {
                const Float64 value = SampleAt(i);
                if (value < best) { best = value; }
            }
            return best;
        }

        /// <summary>取得窗口内最大值。</summary>
        /// <returns>最大值；空窗口为 0。</returns>
        [[nodiscard]] Float64 Max() const noexcept
        {
            if (samples_.empty()) { return 0.0; }
            Float64 best = SampleAt(0);
            for (SizeType i = 1; i < samples_.size(); ++i)
            {
                const Float64 value = SampleAt(i);
                if (value > best) { best = value; }
            }
            return best;
        }

        /// <summary>取得累计压入样本总数。</summary>
        /// <returns>总数。</returns>
        [[nodiscard]] SizeType TotalPushed() const noexcept { return pushed_; }

        /// <summary>清空窗口与累计计数。</summary>
        void Reset() noexcept
        {
            samples_.clear();
            head_ = 0;
            sum_ = 0.0;
            pushed_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "uri"; }

    private:
        /// <summary>按逻辑顺序读取第 index 个样本。</summary>
        /// <param name="index">逻辑下标。</param>
        /// <returns>样本值。</returns>
        [[nodiscard]] Float64 SampleAt(SizeType index) const noexcept
        {
            return samples_[(head_ + index) % capacity_];
        }

        /// <summary>窗口容量。</summary>
        SizeType capacity_;
        /// <summary>环形缓冲。</summary>
        std::vector<Float64> samples_;
        /// <summary>最旧样本所在下标。</summary>
        SizeType head_ = 0;
        /// <summary>当前样本和。</summary>
        Float64 sum_ = 0.0;
        /// <summary>累计压入数。</summary>
        SizeType pushed_ = 0;
    };
    /// <summary>URI 片段与参数 域的 UriKeyIndex：有界键索引与最近使用淘汰。</summary>
    class UriKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit UriKeyIndex(SizeType capacity = 425u) noexcept
            : capacity_(capacity < 425u ? capacity : 425u) {}

        /// <summary>取得容量。</summary>
        /// <returns>最大条目数。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>取得当前条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>取得命中次数。</summary>
        /// <returns>命中计数。</returns>
        [[nodiscard]] SizeType Hits() const noexcept { return hits_; }

        /// <summary>取得未命中次数。</summary>
        /// <returns>未命中计数。</returns>
        [[nodiscard]] SizeType Misses() const noexcept { return misses_; }

        /// <summary>插入或覆盖键值；满容量时淘汰最久未触碰条目。</summary>
        /// <param name="key">键名。</param>
        /// <param name="value">整数值。</param>
        void Put(const String& key, Int64 value)
        {
            for (Entry& entry : entries_)
            {
                if (entry.Key == key)
                {
                    entry.Value = value;
                    entry.Tick = ++clock_;
                    return;
                }
            }
            if (entries_.size() >= capacity_)
            {
                SizeType victim = 0;
                for (SizeType i = 1; i < entries_.size(); ++i)
                {
                    if (entries_[i].Tick < entries_[victim].Tick) { victim = i; }
                }
                entries_[victim] = Entry{ key, value, ++clock_ };
            }
            else
            {
                entries_.push_back(Entry{ key, value, ++clock_ });
            }
        }

        /// <summary>按键读取值并更新最近使用时间戳。</summary>
        /// <param name="key">键名。</param>
        /// <param name="output">输出值。</param>
        /// <returns>命中返回 true。</returns>
        bool Get(const String& key, Int64& output)
        {
            for (Entry& entry : entries_)
            {
                if (entry.Key == key)
                {
                    output = entry.Value;
                    entry.Tick = ++clock_;
                    ++hits_;
                    return true;
                }
            }
            ++misses_;
            return false;
        }

        /// <summary>删除指定键。</summary>
        /// <param name="key">键名。</param>
        /// <returns>删除成功返回 true。</returns>
        bool Remove(const String& key)
        {
            for (SizeType i = 0; i < entries_.size(); ++i)
            {
                if (entries_[i].Key == key)
                {
                    entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(i));
                    return true;
                }
            }
            return false;
        }

        /// <summary>清空全部条目与计数。</summary>
        void Clear() noexcept
        {
            entries_.clear();
            clock_ = 0;
            hits_ = 0;
            misses_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "uri"; }

    private:
        /// <summary>索引条目。</summary>
        struct Entry final
        {
            /// <summary>键名。</summary>
            String Key;
            /// <summary>关联值。</summary>
            Int64 Value = 0;
            /// <summary>最近触碰时钟。</summary>
            UInt64 Tick = 0;
        };
        /// <summary>容量。</summary>
        SizeType capacity_;
        /// <summary>条目表。</summary>
        std::vector<Entry> entries_;
        /// <summary>逻辑时钟。</summary>
        UInt64 clock_ = 0;
        /// <summary>命中计数。</summary>
        SizeType hits_ = 0;
        /// <summary>未命中计数。</summary>
        SizeType misses_ = 0;
    };
    /// <summary>URI 片段与参数 域的 UriRuleValidator：域标识符规则校验与归一化。</summary>
    class UriRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit UriRuleValidator(SizeType minLength = 1, SizeType maxLength = 425u) noexcept
            : min_(minLength), max_(maxLength < 425u ? maxLength : 425u) {}

        /// <summary>校验文本是否满足长度、字符集与首字符规则。</summary>
        /// <param name="text">待校验文本。</param>
        /// <returns>符合规则返回 true。</returns>
        [[nodiscard]] bool Validate(const String& text) const noexcept
        {
            if (text.Length() < min_ || text.Length() > max_) { return false; }
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                const bool alnum = (c >= 'a' && c <= 'z') ||
                                   (c >= 'A' && c <= 'Z') ||
                                   (c >= '0' && c <= '9');
                const bool extra = c == '_' || c == '-' || c == '.';
                if (!alnum && !extra) { return false; }
                if (i == 0 && c >= '0' && c <= '9') { return false; }
            }
            return true;
        }

        /// <summary>把文本归一化为小写并折叠连续分隔符。</summary>
        /// <param name="text">源文本。</param>
        /// <returns>归一化文本。</returns>
        [[nodiscard]] String Normalize(const String& text) const
        {
            StringBuilder b;
            bool lastSep = false;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                char c = text[i];
                if (c >= 'A' && c <= 'Z') { c = static_cast<char>(c - 'A' + 'a'); }
                const bool sep = c == '_' || c == '-' || c == '.';
                if (sep)
                {
                    if (!lastSep && !b.IsEmpty()) { b.Append('-'); }
                    lastSep = true;
                }
                else
                {
                    b.Append(c);
                    lastSep = false;
                }
            }
            return b.ToStringMove();
        }

        /// <summary>计算文本的简单 32 位校验值（供去重分桶）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>32 位无符号校验值。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

        /// <summary>取得长度区间文本。</summary>
        /// <returns>形如 "[min,max]" 的描述。</returns>
        [[nodiscard]] String RangeText() const
        {
            StringBuilder b;
            b.Append('[');
            b.Append(static_cast<UInt64>(min_));
            b.Append(',');
            b.Append(static_cast<UInt64>(max_));
            b.Append(']');
            return b.ToStringMove();
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "uri"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>URI 片段与参数 域的 UriTokenLexer：键值行词法分析器。</summary>
    class UriTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit UriTokenLexer(char separator = '=') noexcept : separator_(separator) {}

        /// <summary>取得分隔符。</summary>
        /// <returns>分隔符字符。</returns>
        [[nodiscard]] char Separator() const noexcept { return separator_; }

        /// <summary>把单行文本切分为最多 limit 个空白分隔的词元。</summary>
        /// <param name="line">输入行。</param>
        /// <returns>词元列表。</returns>
        [[nodiscard]] std::vector<String> Tokenize(const String& line) const
        {
            std::vector<String> tokens;
            SizeType i = 0;
            while (i < line.Length() && tokens.size() < 425u)
            {
                while (i < line.Length() && (line[i] == ' ' || line[i] == '\t')) { ++i; }
                const SizeType start = i;
                while (i < line.Length() && line[i] != ' ' && line[i] != '\t') { ++i; }
                if (i > start)
                {
                    tokens.push_back(line.SubString(start, i - start));
                }
            }
            return tokens;
        }

        /// <summary>解析一行 key=value 配置（跳过以 '#' 开头的注释行）。</summary>
        /// <param name="line">单行文本。</param>
        /// <param name="keyOut">输出键。</param>
        /// <param name="valueOut">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] bool ParsePair(const String& line, String& keyOut,
                                     String& valueOut) const
        {
            const String trimmed = Trim(line);
            if (trimmed.IsEmpty() || trimmed[0] == '#') { return false; }
            for (SizeType i = 0; i < trimmed.Length(); ++i)
            {
                if (trimmed[i] == separator_)
                {
                    keyOut = Trim(trimmed.SubString(0, i));
                    valueOut = Trim(trimmed.SubString(i + 1));
                    return !keyOut.IsEmpty();
                }
            }
            return false;
        }

        /// <summary>去除首尾空白字符。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>去空白后的文本。</returns>
        [[nodiscard]] static String Trim(const String& text)
        {
            SizeType start = 0;
            SizeType end = text.Length();
            while (start < end && (text[start] == ' ' || text[start] == '\t' ||
                                   text[start] == '\r' || text[start] == '\n'))
            {
                ++start;
            }
            while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t' ||
                                   text[end - 1] == '\r' || text[end - 1] == '\n'))
            {
                --end;
            }
            return text.SubString(start, end - start);
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "uri"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>URI 片段与参数 域的 UriScheduleQueue：按截止时间排序的任务队列。</summary>
    class UriScheduleQueue final
    {
    public:
        /// <summary>任务项：截止时间、序号与负载。</summary>
        struct Task final
        {
            /// <summary>截止时间戳。</summary>
            Int64 Deadline = 0;
            /// <summary>入队序号（稳定排序）。</summary>
            UInt64 Sequence = 0;
            /// <summary>任务负载整数。</summary>
            Int64 Payload = 0;
        };

        /// <summary>构造空队列。</summary>
        UriScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 425u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 425u) { return false; }
            tasks_.push_back(Task{ deadline, ++sequence_, payload });
            return true;
        }

        /// <summary>按截止时间弹出最早任务。</summary>
        /// <param name="output">输出任务。</param>
        /// <returns>队列非空返回 true。</returns>
        bool Pop(Task& output)
        {
            if (tasks_.empty()) { return false; }
            SizeType best = 0;
            for (SizeType i = 1; i < tasks_.size(); ++i)
            {
                const Task& candidate = tasks_[i];
                const Task& current = tasks_[best];
                if (candidate.Deadline < current.Deadline ||
                    (candidate.Deadline == current.Deadline &&
                     candidate.Sequence < current.Sequence))
                {
                    best = i;
                }
            }
            output = tasks_[best];
            tasks_.erase(tasks_.begin() + static_cast<std::ptrdiff_t>(best));
            return true;
        }

        /// <summary>弹出所有截止时间不晚于 now 的任务。</summary>
        /// <param name="now">当前时间。</param>
        /// <returns>弹出的任务列表。</returns>
        [[nodiscard]] std::vector<Task> Due(Int64 now)
        {
            std::vector<Task> result;
            Task item;
            while (Pop(item))
            {
                if (item.Deadline > now)
                {
                    Push(item.Deadline, item.Payload);
                    break;
                }
                result.push_back(item);
            }
            return result;
        }

        /// <summary>清空队列但保留序号计数器。</summary>
        void Clear() noexcept { tasks_.clear(); }

    private:
        /// <summary>任务容器。</summary>
        std::vector<Task> tasks_;
        /// <summary>入队序号。</summary>
        UInt64 sequence_ = 0;
    };
    /// <summary>URI 片段与参数 域的 UriGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class UriGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        UriGridScan() noexcept = default;

        /// <summary>计算前缀和（原地放大 1 位：out[0]=0, out[i+1]=sum(0..i)）。</summary>
        /// <param name="values">输入序列。</param>
        /// <returns>长度为 values.size()+1 的前缀和。</returns>
        [[nodiscard]] static std::vector<Int64> PrefixSum(
            const std::vector<Int64>& values)
        {
            std::vector<Int64> result;
            result.reserve(values.size() + 1u);
            Int64 running = 0;
            result.push_back(0);
            for (Int64 value : values)
            {
                running += value;
                result.push_back(running);
            }
            return result;
        }

        /// <summary>滑动窗口最大值（单调队列 O(n)）。</summary>
        /// <param name="values">输入序列。</param>
        /// <param name="window">窗口大小。</param>
        /// <returns>长度为 max(0, n-window+1) 的窗口最大值。</returns>
        [[nodiscard]] static std::vector<Int64> SlidingMax(
            const std::vector<Int64>& values, SizeType window)
        {
            std::vector<Int64> result;
            if (window == 0 || window > values.size() || window > 425u)
            {
                return result;
            }
            // 双端队列用 [head, tail) 区间表示，避免 erase(begin()) 的搬移开销。
            std::vector<SizeType> deque;
            deque.reserve(values.size());
            SizeType head = 0;
            SizeType tail = 0;
            for (SizeType i = 0; i < values.size(); ++i)
            {
                while (tail > head && values[deque[tail - 1u]] <= values[i])
                {
                    --tail;
                }
                if (tail == deque.size()) { deque.push_back(i); }
                else { deque[tail] = i; }
                ++tail;
                if (deque[head] + window <= i) { ++head; }
                if (i + 1u >= window) { result.push_back(values[deque[head]]); }
            }
            return result;
        }

        /// <summary>统计区间内非负连续段数量。</summary>
        /// <param name="values">输入序列。</param>
        /// <returns>连续非负段个数。</returns>
        [[nodiscard]] static SizeType PositiveRuns(const std::vector<Int64>& values)
        {
            SizeType runs = 0;
            bool inRun = false;
            for (Int64 value : values)
            {
                if (value >= 0 && !inRun) { ++runs; inRun = true; }
                else if (value < 0) { inRun = false; }
            }
            return runs;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "uri"; }
    };
    /// <summary>URI 片段与参数 域的 UriStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class UriStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit UriStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 425u) { return false; }
            transitions_.push_back(Transition{ from, event, to });
            return true;
        }

        /// <summary>按事件触发状态转移并记录历史。</summary>
        /// <param name="event">事件编号。</param>
        /// <returns>存在合法转移返回 true。</returns>
        bool Trigger(Int32 event)
        {
            for (const Transition& transition : transitions_)
            {
                if (transition.From == current_ && transition.Event == event)
                {
                    history_.push_back(current_);
                    current_ = transition.To;
                    ++applied_;
                    return true;
                }
            }
            return false;
        }

        /// <summary>取得当前状态。</summary>
        /// <returns>状态编号。</returns>
        [[nodiscard]] Int32 State() const noexcept { return current_; }

        /// <summary>取得历史长度。</summary>
        /// <returns>历史记录条数。</returns>
        [[nodiscard]] SizeType HistoryCount() const noexcept { return history_.size(); }

        /// <summary>取得累计成功转移次数。</summary>
        /// <returns>转移次数。</returns>
        [[nodiscard]] SizeType Applied() const noexcept { return applied_; }

        /// <summary>读取指定步之前的状态。</summary>
        /// <param name="index">历史下标。</param>
        /// <returns>状态编号；越界返回 -1。</returns>
        [[nodiscard]] Int32 HistoryAt(SizeType index) const noexcept
        {
            return index < history_.size() ? history_[index] : -1;
        }

        /// <summary>重置状态并清空历史。</summary>
        /// <param name="state">新初始状态。</param>
        void Reset(Int32 state = 0) noexcept
        {
            current_ = state;
            history_.clear();
            applied_ = 0;
        }

        /// <summary>取得域标识。</summary>
        /// <returns>域名文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "uri"; }

    private:
        /// <summary>一条状态转移。</summary>
        struct Transition final
        {
            /// <summary>起始状态。</summary>
            Int32 From;
            /// <summary>触发事件。</summary>
            Int32 Event;
            /// <summary>目标状态。</summary>
            Int32 To;
        };
        /// <summary>转移表。</summary>
        std::vector<Transition> transitions_;
        /// <summary>当前状态。</summary>
        Int32 current_;
        /// <summary>状态历史。</summary>
        std::vector<Int32> history_;
        /// <summary>成功转移计数。</summary>
        SizeType applied_ = 0;
    };
}

