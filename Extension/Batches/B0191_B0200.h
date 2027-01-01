#pragma once
// Extension/Batches/B0191_B0200.h
// 批次 191..200，每批 7 个扩展类型，合计 70 个类型。
// 由 Bridge/Tools/gen_expansion.py 生成；命名空间按批次隔离。

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <cstddef>
#include <utility>
#include <vector>

// ---------------------------------------------------------------------------
// 批次 191：Sort · 排序键与窗口扫描
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0191
{
    /// <summary>排序键与窗口扫描 域的 SortWindowMetric：定长滑动窗口统计器。</summary>
    class SortWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit SortWindowMetric(SizeType capacity = 171u) noexcept
            : capacity_(capacity < 171u ? capacity : 171u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "sort"; }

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
    /// <summary>排序键与窗口扫描 域的 SortKeyIndex：有界键索引与最近使用淘汰。</summary>
    class SortKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit SortKeyIndex(SizeType capacity = 171u) noexcept
            : capacity_(capacity < 171u ? capacity : 171u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "sort"; }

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
    /// <summary>排序键与窗口扫描 域的 SortRuleValidator：域标识符规则校验与归一化。</summary>
    class SortRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit SortRuleValidator(SizeType minLength = 1, SizeType maxLength = 171u) noexcept
            : min_(minLength), max_(maxLength < 171u ? maxLength : 171u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "sort"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>排序键与窗口扫描 域的 SortTokenLexer：键值行词法分析器。</summary>
    class SortTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit SortTokenLexer(char separator = '=') noexcept : separator_(separator) {}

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
            while (i < line.Length() && tokens.size() < 171u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "sort"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>排序键与窗口扫描 域的 SortScheduleQueue：按截止时间排序的任务队列。</summary>
    class SortScheduleQueue final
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
        SortScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 171u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 171u) { return false; }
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
    /// <summary>排序键与窗口扫描 域的 SortGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class SortGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        SortGridScan() noexcept = default;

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
            if (window == 0 || window > values.size() || window > 171u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "sort"; }
    };
    /// <summary>排序键与窗口扫描 域的 SortStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class SortStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit SortStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 171u) { return false; }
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
        [[nodiscard]] const char* Domain() const noexcept { return "sort"; }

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
// 批次 192：Grid · 网格序列扫描
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0192
{
    /// <summary>网格序列扫描 域的 GridWindowMetric：定长滑动窗口统计器。</summary>
    class GridWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit GridWindowMetric(SizeType capacity = 188u) noexcept
            : capacity_(capacity < 188u ? capacity : 188u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "grid"; }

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
    /// <summary>网格序列扫描 域的 GridKeyIndex：有界键索引与最近使用淘汰。</summary>
    class GridKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit GridKeyIndex(SizeType capacity = 188u) noexcept
            : capacity_(capacity < 188u ? capacity : 188u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "grid"; }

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
    /// <summary>网格序列扫描 域的 GridRuleValidator：域标识符规则校验与归一化。</summary>
    class GridRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit GridRuleValidator(SizeType minLength = 1, SizeType maxLength = 188u) noexcept
            : min_(minLength), max_(maxLength < 188u ? maxLength : 188u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "grid"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>网格序列扫描 域的 GridTokenLexer：键值行词法分析器。</summary>
    class GridTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit GridTokenLexer(char separator = '=') noexcept : separator_(separator) {}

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
            while (i < line.Length() && tokens.size() < 188u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "grid"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>网格序列扫描 域的 GridScheduleQueue：按截止时间排序的任务队列。</summary>
    class GridScheduleQueue final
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
        GridScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 188u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 188u) { return false; }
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
    /// <summary>网格序列扫描 域的 GridGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class GridGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        GridGridScan() noexcept = default;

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
            if (window == 0 || window > values.size() || window > 188u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "grid"; }
    };
    /// <summary>网格序列扫描 域的 GridStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class GridStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit GridStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 188u) { return false; }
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
        [[nodiscard]] const char* Domain() const noexcept { return "grid"; }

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
// 批次 193：Graph · 图节点序列与邻接
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0193
{
    /// <summary>图节点序列与邻接 域的 GraphWindowMetric：定长滑动窗口统计器。</summary>
    class GraphWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit GraphWindowMetric(SizeType capacity = 212u) noexcept
            : capacity_(capacity < 212u ? capacity : 212u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "graph"; }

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
    /// <summary>图节点序列与邻接 域的 GraphKeyIndex：有界键索引与最近使用淘汰。</summary>
    class GraphKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit GraphKeyIndex(SizeType capacity = 212u) noexcept
            : capacity_(capacity < 212u ? capacity : 212u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "graph"; }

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
    /// <summary>图节点序列与邻接 域的 GraphRuleValidator：域标识符规则校验与归一化。</summary>
    class GraphRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit GraphRuleValidator(SizeType minLength = 1, SizeType maxLength = 212u) noexcept
            : min_(minLength), max_(maxLength < 212u ? maxLength : 212u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "graph"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>图节点序列与邻接 域的 GraphTokenLexer：键值行词法分析器。</summary>
    class GraphTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit GraphTokenLexer(char separator = '=') noexcept : separator_(separator) {}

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
            while (i < line.Length() && tokens.size() < 212u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "graph"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>图节点序列与邻接 域的 GraphScheduleQueue：按截止时间排序的任务队列。</summary>
    class GraphScheduleQueue final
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
        GraphScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 212u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 212u) { return false; }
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
    /// <summary>图节点序列与邻接 域的 GraphGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class GraphGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        GraphGridScan() noexcept = default;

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
            if (window == 0 || window > values.size() || window > 212u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "graph"; }
    };
    /// <summary>图节点序列与邻接 域的 GraphStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class GraphStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit GraphStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 212u) { return false; }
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
        [[nodiscard]] const char* Domain() const noexcept { return "graph"; }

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
// 批次 194：Tree · 树路径与层级
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0194
{
    /// <summary>树路径与层级 域的 TreeWindowMetric：定长滑动窗口统计器。</summary>
    class TreeWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit TreeWindowMetric(SizeType capacity = 222u) noexcept
            : capacity_(capacity < 222u ? capacity : 222u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "tree"; }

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
    /// <summary>树路径与层级 域的 TreeKeyIndex：有界键索引与最近使用淘汰。</summary>
    class TreeKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit TreeKeyIndex(SizeType capacity = 222u) noexcept
            : capacity_(capacity < 222u ? capacity : 222u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "tree"; }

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
    /// <summary>树路径与层级 域的 TreeRuleValidator：域标识符规则校验与归一化。</summary>
    class TreeRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit TreeRuleValidator(SizeType minLength = 1, SizeType maxLength = 222u) noexcept
            : min_(minLength), max_(maxLength < 222u ? maxLength : 222u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "tree"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>树路径与层级 域的 TreeTokenLexer：键值行词法分析器。</summary>
    class TreeTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit TreeTokenLexer(char separator = '=') noexcept : separator_(separator) {}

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
            while (i < line.Length() && tokens.size() < 222u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "tree"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>树路径与层级 域的 TreeScheduleQueue：按截止时间排序的任务队列。</summary>
    class TreeScheduleQueue final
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
        TreeScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 222u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 222u) { return false; }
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
    /// <summary>树路径与层级 域的 TreeGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class TreeGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        TreeGridScan() noexcept = default;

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
            if (window == 0 || window > values.size() || window > 222u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "tree"; }
    };
    /// <summary>树路径与层级 域的 TreeStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class TreeStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit TreeStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 222u) { return false; }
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
        [[nodiscard]] const char* Domain() const noexcept { return "tree"; }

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
// 批次 195：Crypto · 校验和与标识符
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0195
{
    /// <summary>校验和与标识符 域的 CryptoWindowMetric：定长滑动窗口统计器。</summary>
    class CryptoWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit CryptoWindowMetric(SizeType capacity = 253u) noexcept
            : capacity_(capacity < 253u ? capacity : 253u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "crypto"; }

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
    /// <summary>校验和与标识符 域的 CryptoKeyIndex：有界键索引与最近使用淘汰。</summary>
    class CryptoKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit CryptoKeyIndex(SizeType capacity = 253u) noexcept
            : capacity_(capacity < 253u ? capacity : 253u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "crypto"; }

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
    /// <summary>校验和与标识符 域的 CryptoRuleValidator：域标识符规则校验与归一化。</summary>
    class CryptoRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit CryptoRuleValidator(SizeType minLength = 1, SizeType maxLength = 253u) noexcept
            : min_(minLength), max_(maxLength < 253u ? maxLength : 253u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "crypto"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>校验和与标识符 域的 CryptoTokenLexer：键值行词法分析器。</summary>
    class CryptoTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit CryptoTokenLexer(char separator = '=') noexcept : separator_(separator) {}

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
            while (i < line.Length() && tokens.size() < 253u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "crypto"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>校验和与标识符 域的 CryptoScheduleQueue：按截止时间排序的任务队列。</summary>
    class CryptoScheduleQueue final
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
        CryptoScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 253u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 253u) { return false; }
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
    /// <summary>校验和与标识符 域的 CryptoGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class CryptoGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        CryptoGridScan() noexcept = default;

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
            if (window == 0 || window > values.size() || window > 253u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "crypto"; }
    };
    /// <summary>校验和与标识符 域的 CryptoStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class CryptoStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit CryptoStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 253u) { return false; }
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
        [[nodiscard]] const char* Domain() const noexcept { return "crypto"; }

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
// 批次 196：Hash · 哈希桶与冲突统计
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0196
{
    /// <summary>哈希桶与冲突统计 域的 HashWindowMetric：定长滑动窗口统计器。</summary>
    class HashWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit HashWindowMetric(SizeType capacity = 256u) noexcept
            : capacity_(capacity < 256u ? capacity : 256u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "hash"; }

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
    /// <summary>哈希桶与冲突统计 域的 HashKeyIndex：有界键索引与最近使用淘汰。</summary>
    class HashKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit HashKeyIndex(SizeType capacity = 256u) noexcept
            : capacity_(capacity < 256u ? capacity : 256u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "hash"; }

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
    /// <summary>哈希桶与冲突统计 域的 HashRuleValidator：域标识符规则校验与归一化。</summary>
    class HashRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit HashRuleValidator(SizeType minLength = 1, SizeType maxLength = 256u) noexcept
            : min_(minLength), max_(maxLength < 256u ? maxLength : 256u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "hash"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>哈希桶与冲突统计 域的 HashTokenLexer：键值行词法分析器。</summary>
    class HashTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit HashTokenLexer(char separator = '=') noexcept : separator_(separator) {}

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
            while (i < line.Length() && tokens.size() < 256u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "hash"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>哈希桶与冲突统计 域的 HashScheduleQueue：按截止时间排序的任务队列。</summary>
    class HashScheduleQueue final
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
        HashScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 256u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 256u) { return false; }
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
    /// <summary>哈希桶与冲突统计 域的 HashGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class HashGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        HashGridScan() noexcept = default;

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
            if (window == 0 || window > values.size() || window > 256u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "hash"; }
    };
    /// <summary>哈希桶与冲突统计 域的 HashStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class HashStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit HashStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 256u) { return false; }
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
        [[nodiscard]] const char* Domain() const noexcept { return "hash"; }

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
// 批次 197：Encode · 编码帧与校验
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0197
{
    /// <summary>编码帧与校验 域的 EncodeWindowMetric：定长滑动窗口统计器。</summary>
    class EncodeWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit EncodeWindowMetric(SizeType capacity = 287u) noexcept
            : capacity_(capacity < 287u ? capacity : 287u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "encode"; }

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
    /// <summary>编码帧与校验 域的 EncodeKeyIndex：有界键索引与最近使用淘汰。</summary>
    class EncodeKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit EncodeKeyIndex(SizeType capacity = 287u) noexcept
            : capacity_(capacity < 287u ? capacity : 287u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "encode"; }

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
    /// <summary>编码帧与校验 域的 EncodeRuleValidator：域标识符规则校验与归一化。</summary>
    class EncodeRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit EncodeRuleValidator(SizeType minLength = 1, SizeType maxLength = 287u) noexcept
            : min_(minLength), max_(maxLength < 287u ? maxLength : 287u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "encode"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>编码帧与校验 域的 EncodeTokenLexer：键值行词法分析器。</summary>
    class EncodeTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit EncodeTokenLexer(char separator = '=') noexcept : separator_(separator) {}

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
            while (i < line.Length() && tokens.size() < 287u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "encode"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>编码帧与校验 域的 EncodeScheduleQueue：按截止时间排序的任务队列。</summary>
    class EncodeScheduleQueue final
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
        EncodeScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 287u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 287u) { return false; }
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
    /// <summary>编码帧与校验 域的 EncodeGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class EncodeGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        EncodeGridScan() noexcept = default;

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
            if (window == 0 || window > values.size() || window > 287u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "encode"; }
    };
    /// <summary>编码帧与校验 域的 EncodeStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class EncodeStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit EncodeStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 287u) { return false; }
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
        [[nodiscard]] const char* Domain() const noexcept { return "encode"; }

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
// 批次 198：Compress · 压缩窗口与前缀
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0198
{
    /// <summary>压缩窗口与前缀 域的 CompressWindowMetric：定长滑动窗口统计器。</summary>
    class CompressWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit CompressWindowMetric(SizeType capacity = 318u) noexcept
            : capacity_(capacity < 318u ? capacity : 318u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "compress"; }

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
    /// <summary>压缩窗口与前缀 域的 CompressKeyIndex：有界键索引与最近使用淘汰。</summary>
    class CompressKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit CompressKeyIndex(SizeType capacity = 318u) noexcept
            : capacity_(capacity < 318u ? capacity : 318u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "compress"; }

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
    /// <summary>压缩窗口与前缀 域的 CompressRuleValidator：域标识符规则校验与归一化。</summary>
    class CompressRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit CompressRuleValidator(SizeType minLength = 1, SizeType maxLength = 318u) noexcept
            : min_(minLength), max_(maxLength < 318u ? maxLength : 318u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "compress"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>压缩窗口与前缀 域的 CompressTokenLexer：键值行词法分析器。</summary>
    class CompressTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit CompressTokenLexer(char separator = '=') noexcept : separator_(separator) {}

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
            while (i < line.Length() && tokens.size() < 318u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "compress"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>压缩窗口与前缀 域的 CompressScheduleQueue：按截止时间排序的任务队列。</summary>
    class CompressScheduleQueue final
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
        CompressScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 318u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 318u) { return false; }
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
    /// <summary>压缩窗口与前缀 域的 CompressGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class CompressGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        CompressGridScan() noexcept = default;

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
            if (window == 0 || window > values.size() || window > 318u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "compress"; }
    };
    /// <summary>压缩窗口与前缀 域的 CompressStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class CompressStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit CompressStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 318u) { return false; }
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
        [[nodiscard]] const char* Domain() const noexcept { return "compress"; }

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
// 批次 199：Time · 时间段与调度
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0199
{
    /// <summary>时间段与调度 域的 TimeWindowMetric：定长滑动窗口统计器。</summary>
    class TimeWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit TimeWindowMetric(SizeType capacity = 307u) noexcept
            : capacity_(capacity < 307u ? capacity : 307u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "time"; }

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
    /// <summary>时间段与调度 域的 TimeKeyIndex：有界键索引与最近使用淘汰。</summary>
    class TimeKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit TimeKeyIndex(SizeType capacity = 307u) noexcept
            : capacity_(capacity < 307u ? capacity : 307u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "time"; }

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
    /// <summary>时间段与调度 域的 TimeRuleValidator：域标识符规则校验与归一化。</summary>
    class TimeRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit TimeRuleValidator(SizeType minLength = 1, SizeType maxLength = 307u) noexcept
            : min_(minLength), max_(maxLength < 307u ? maxLength : 307u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "time"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>时间段与调度 域的 TimeTokenLexer：键值行词法分析器。</summary>
    class TimeTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit TimeTokenLexer(char separator = '=') noexcept : separator_(separator) {}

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
            while (i < line.Length() && tokens.size() < 307u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "time"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>时间段与调度 域的 TimeScheduleQueue：按截止时间排序的任务队列。</summary>
    class TimeScheduleQueue final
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
        TimeScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 307u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 307u) { return false; }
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
    /// <summary>时间段与调度 域的 TimeGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class TimeGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        TimeGridScan() noexcept = default;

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
            if (window == 0 || window > values.size() || window > 307u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "time"; }
    };
    /// <summary>时间段与调度 域的 TimeStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class TimeStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit TimeStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 307u) { return false; }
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
        [[nodiscard]] const char* Domain() const noexcept { return "time"; }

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
// 批次 200：Cron · 周期字段解析
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0200
{
    /// <summary>周期字段解析 域的 CronWindowMetric：定长滑动窗口统计器。</summary>
    class CronWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit CronWindowMetric(SizeType capacity = 324u) noexcept
            : capacity_(capacity < 324u ? capacity : 324u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "cron"; }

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
    /// <summary>周期字段解析 域的 CronKeyIndex：有界键索引与最近使用淘汰。</summary>
    class CronKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit CronKeyIndex(SizeType capacity = 324u) noexcept
            : capacity_(capacity < 324u ? capacity : 324u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "cron"; }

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
    /// <summary>周期字段解析 域的 CronRuleValidator：域标识符规则校验与归一化。</summary>
    class CronRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit CronRuleValidator(SizeType minLength = 1, SizeType maxLength = 324u) noexcept
            : min_(minLength), max_(maxLength < 324u ? maxLength : 324u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "cron"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>周期字段解析 域的 CronTokenLexer：键值行词法分析器。</summary>
    class CronTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit CronTokenLexer(char separator = '=') noexcept : separator_(separator) {}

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
            while (i < line.Length() && tokens.size() < 324u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "cron"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>周期字段解析 域的 CronScheduleQueue：按截止时间排序的任务队列。</summary>
    class CronScheduleQueue final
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
        CronScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 324u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 324u) { return false; }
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
    /// <summary>周期字段解析 域的 CronGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class CronGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        CronGridScan() noexcept = default;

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
            if (window == 0 || window > values.size() || window > 324u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "cron"; }
    };
    /// <summary>周期字段解析 域的 CronStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class CronStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit CronStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 324u) { return false; }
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
        [[nodiscard]] const char* Domain() const noexcept { return "cron"; }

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

