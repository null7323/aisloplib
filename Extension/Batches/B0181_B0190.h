#pragma once
// Extension/Batches/B0181_B0190.h
// 批次 181..190，每批 7 个扩展类型，合计 70 个类型。
// 由 Bridge/Tools/gen_expansion.py 生成；命名空间按批次隔离。

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <cstddef>
#include <utility>
#include <vector>

// ---------------------------------------------------------------------------
// 批次 181：Path · 路径段归一化与扫描
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0181
{
    /// <summary>路径段归一化与扫描 域的 PathWindowMetric：定长滑动窗口统计器。</summary>
    class PathWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit PathWindowMetric(SizeType capacity = 449u) noexcept
            : capacity_(capacity < 449u ? capacity : 449u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "path"; }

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
    /// <summary>路径段归一化与扫描 域的 PathKeyIndex：有界键索引与最近使用淘汰。</summary>
    class PathKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit PathKeyIndex(SizeType capacity = 449u) noexcept
            : capacity_(capacity < 449u ? capacity : 449u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "path"; }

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
    /// <summary>路径段归一化与扫描 域的 PathRuleValidator：域标识符规则校验与归一化。</summary>
    class PathRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit PathRuleValidator(SizeType minLength = 1, SizeType maxLength = 449u) noexcept
            : min_(minLength), max_(maxLength < 449u ? maxLength : 449u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "path"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>路径段归一化与扫描 域的 PathTokenLexer：键值行词法分析器。</summary>
    class PathTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit PathTokenLexer(char separator = '=') noexcept : separator_(separator) {}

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
            while (i < line.Length() && tokens.size() < 449u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "path"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>路径段归一化与扫描 域的 PathScheduleQueue：按截止时间排序的任务队列。</summary>
    class PathScheduleQueue final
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
        PathScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 449u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 449u) { return false; }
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
    /// <summary>路径段归一化与扫描 域的 PathGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class PathGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        PathGridScan() noexcept = default;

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
            if (window == 0 || window > values.size() || window > 449u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "path"; }
    };
    /// <summary>路径段归一化与扫描 域的 PathStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class PathStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit PathStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 449u) { return false; }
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
        [[nodiscard]] const char* Domain() const noexcept { return "path"; }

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
// 批次 182：Glob · 通配符模式匹配
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0182
{
    /// <summary>通配符模式匹配 域的 GlobWindowMetric：定长滑动窗口统计器。</summary>
    class GlobWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit GlobWindowMetric(SizeType capacity = 466u) noexcept
            : capacity_(capacity < 466u ? capacity : 466u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "glob"; }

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
    /// <summary>通配符模式匹配 域的 GlobKeyIndex：有界键索引与最近使用淘汰。</summary>
    class GlobKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit GlobKeyIndex(SizeType capacity = 466u) noexcept
            : capacity_(capacity < 466u ? capacity : 466u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "glob"; }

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
    /// <summary>通配符模式匹配 域的 GlobRuleValidator：域标识符规则校验与归一化。</summary>
    class GlobRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit GlobRuleValidator(SizeType minLength = 1, SizeType maxLength = 466u) noexcept
            : min_(minLength), max_(maxLength < 466u ? maxLength : 466u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "glob"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>通配符模式匹配 域的 GlobTokenLexer：键值行词法分析器。</summary>
    class GlobTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit GlobTokenLexer(char separator = '=') noexcept : separator_(separator) {}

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
            while (i < line.Length() && tokens.size() < 466u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "glob"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>通配符模式匹配 域的 GlobScheduleQueue：按截止时间排序的任务队列。</summary>
    class GlobScheduleQueue final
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
        GlobScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 466u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 466u) { return false; }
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
    /// <summary>通配符模式匹配 域的 GlobGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class GlobGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        GlobGridScan() noexcept = default;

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
            if (window == 0 || window > values.size() || window > 466u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "glob"; }
    };
    /// <summary>通配符模式匹配 域的 GlobStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class GlobStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit GlobStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 466u) { return false; }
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
        [[nodiscard]] const char* Domain() const noexcept { return "glob"; }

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
// 批次 183：File · 文件清单与分块
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0183
{
    /// <summary>文件清单与分块 域的 FileWindowMetric：定长滑动窗口统计器。</summary>
    class FileWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit FileWindowMetric(SizeType capacity = 35u) noexcept
            : capacity_(capacity < 35u ? capacity : 35u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "file"; }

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
    /// <summary>文件清单与分块 域的 FileKeyIndex：有界键索引与最近使用淘汰。</summary>
    class FileKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit FileKeyIndex(SizeType capacity = 35u) noexcept
            : capacity_(capacity < 35u ? capacity : 35u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "file"; }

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
    /// <summary>文件清单与分块 域的 FileRuleValidator：域标识符规则校验与归一化。</summary>
    class FileRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit FileRuleValidator(SizeType minLength = 1, SizeType maxLength = 35u) noexcept
            : min_(minLength), max_(maxLength < 35u ? maxLength : 35u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "file"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>文件清单与分块 域的 FileTokenLexer：键值行词法分析器。</summary>
    class FileTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit FileTokenLexer(char separator = '=') noexcept : separator_(separator) {}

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
            while (i < line.Length() && tokens.size() < 35u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "file"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>文件清单与分块 域的 FileScheduleQueue：按截止时间排序的任务队列。</summary>
    class FileScheduleQueue final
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
        FileScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 35u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 35u) { return false; }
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
    /// <summary>文件清单与分块 域的 FileGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class FileGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        FileGridScan() noexcept = default;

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
            if (window == 0 || window > values.size() || window > 35u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "file"; }
    };
    /// <summary>文件清单与分块 域的 FileStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class FileStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit FileStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 35u) { return false; }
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
        [[nodiscard]] const char* Domain() const noexcept { return "file"; }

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
// 批次 184：Line · 行号与段落扫描
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0184
{
    /// <summary>行号与段落扫描 域的 LineWindowMetric：定长滑动窗口统计器。</summary>
    class LineWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit LineWindowMetric(SizeType capacity = 52u) noexcept
            : capacity_(capacity < 52u ? capacity : 52u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "line"; }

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
    /// <summary>行号与段落扫描 域的 LineKeyIndex：有界键索引与最近使用淘汰。</summary>
    class LineKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit LineKeyIndex(SizeType capacity = 52u) noexcept
            : capacity_(capacity < 52u ? capacity : 52u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "line"; }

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
    /// <summary>行号与段落扫描 域的 LineRuleValidator：域标识符规则校验与归一化。</summary>
    class LineRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit LineRuleValidator(SizeType minLength = 1, SizeType maxLength = 52u) noexcept
            : min_(minLength), max_(maxLength < 52u ? maxLength : 52u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "line"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>行号与段落扫描 域的 LineTokenLexer：键值行词法分析器。</summary>
    class LineTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit LineTokenLexer(char separator = '=') noexcept : separator_(separator) {}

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
            while (i < line.Length() && tokens.size() < 52u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "line"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>行号与段落扫描 域的 LineScheduleQueue：按截止时间排序的任务队列。</summary>
    class LineScheduleQueue final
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
        LineScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 52u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 52u) { return false; }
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
    /// <summary>行号与段落扫描 域的 LineGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class LineGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        LineGridScan() noexcept = default;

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
            if (window == 0 || window > values.size() || window > 52u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "line"; }
    };
    /// <summary>行号与段落扫描 域的 LineStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class LineStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit LineStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 52u) { return false; }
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
        [[nodiscard]] const char* Domain() const noexcept { return "line"; }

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
// 批次 185：Diff · 行级差异与窗口统计
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0185
{
    /// <summary>行级差异与窗口统计 域的 DiffWindowMetric：定长滑动窗口统计器。</summary>
    class DiffWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit DiffWindowMetric(SizeType capacity = 69u) noexcept
            : capacity_(capacity < 69u ? capacity : 69u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "diff"; }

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
    /// <summary>行级差异与窗口统计 域的 DiffKeyIndex：有界键索引与最近使用淘汰。</summary>
    class DiffKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit DiffKeyIndex(SizeType capacity = 69u) noexcept
            : capacity_(capacity < 69u ? capacity : 69u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "diff"; }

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
    /// <summary>行级差异与窗口统计 域的 DiffRuleValidator：域标识符规则校验与归一化。</summary>
    class DiffRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit DiffRuleValidator(SizeType minLength = 1, SizeType maxLength = 69u) noexcept
            : min_(minLength), max_(maxLength < 69u ? maxLength : 69u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "diff"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>行级差异与窗口统计 域的 DiffTokenLexer：键值行词法分析器。</summary>
    class DiffTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit DiffTokenLexer(char separator = '=') noexcept : separator_(separator) {}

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
            while (i < line.Length() && tokens.size() < 69u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "diff"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>行级差异与窗口统计 域的 DiffScheduleQueue：按截止时间排序的任务队列。</summary>
    class DiffScheduleQueue final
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
        DiffScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 69u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 69u) { return false; }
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
    /// <summary>行级差异与窗口统计 域的 DiffGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class DiffGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        DiffGridScan() noexcept = default;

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
            if (window == 0 || window > values.size() || window > 69u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "diff"; }
    };
    /// <summary>行级差异与窗口统计 域的 DiffStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class DiffStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit DiffStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 69u) { return false; }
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
        [[nodiscard]] const char* Domain() const noexcept { return "diff"; }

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
// 批次 186：Patch · 补丁块头解析
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0186
{
    /// <summary>补丁块头解析 域的 PatchWindowMetric：定长滑动窗口统计器。</summary>
    class PatchWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit PatchWindowMetric(SizeType capacity = 93u) noexcept
            : capacity_(capacity < 93u ? capacity : 93u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "patch"; }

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
    /// <summary>补丁块头解析 域的 PatchKeyIndex：有界键索引与最近使用淘汰。</summary>
    class PatchKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit PatchKeyIndex(SizeType capacity = 93u) noexcept
            : capacity_(capacity < 93u ? capacity : 93u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "patch"; }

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
    /// <summary>补丁块头解析 域的 PatchRuleValidator：域标识符规则校验与归一化。</summary>
    class PatchRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit PatchRuleValidator(SizeType minLength = 1, SizeType maxLength = 93u) noexcept
            : min_(minLength), max_(maxLength < 93u ? maxLength : 93u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "patch"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>补丁块头解析 域的 PatchTokenLexer：键值行词法分析器。</summary>
    class PatchTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit PatchTokenLexer(char separator = '=') noexcept : separator_(separator) {}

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
            while (i < line.Length() && tokens.size() < 93u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "patch"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>补丁块头解析 域的 PatchScheduleQueue：按截止时间排序的任务队列。</summary>
    class PatchScheduleQueue final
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
        PatchScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 93u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 93u) { return false; }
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
    /// <summary>补丁块头解析 域的 PatchGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class PatchGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        PatchGridScan() noexcept = default;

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
            if (window == 0 || window > values.size() || window > 93u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "patch"; }
    };
    /// <summary>补丁块头解析 域的 PatchStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class PatchStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit PatchStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 93u) { return false; }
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
        [[nodiscard]] const char* Domain() const noexcept { return "patch"; }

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
// 批次 187：Template · 模板变量与片段
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0187
{
    /// <summary>模板变量与片段 域的 TemplateWindowMetric：定长滑动窗口统计器。</summary>
    class TemplateWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit TemplateWindowMetric(SizeType capacity = 131u) noexcept
            : capacity_(capacity < 131u ? capacity : 131u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "template"; }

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
    /// <summary>模板变量与片段 域的 TemplateKeyIndex：有界键索引与最近使用淘汰。</summary>
    class TemplateKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit TemplateKeyIndex(SizeType capacity = 131u) noexcept
            : capacity_(capacity < 131u ? capacity : 131u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "template"; }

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
    /// <summary>模板变量与片段 域的 TemplateRuleValidator：域标识符规则校验与归一化。</summary>
    class TemplateRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit TemplateRuleValidator(SizeType minLength = 1, SizeType maxLength = 131u) noexcept
            : min_(minLength), max_(maxLength < 131u ? maxLength : 131u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "template"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>模板变量与片段 域的 TemplateTokenLexer：键值行词法分析器。</summary>
    class TemplateTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit TemplateTokenLexer(char separator = '=') noexcept : separator_(separator) {}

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
            while (i < line.Length() && tokens.size() < 131u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "template"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>模板变量与片段 域的 TemplateScheduleQueue：按截止时间排序的任务队列。</summary>
    class TemplateScheduleQueue final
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
        TemplateScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 131u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 131u) { return false; }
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
    /// <summary>模板变量与片段 域的 TemplateGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class TemplateGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        TemplateGridScan() noexcept = default;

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
            if (window == 0 || window > values.size() || window > 131u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "template"; }
    };
    /// <summary>模板变量与片段 域的 TemplateStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class TemplateStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit TemplateStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 131u) { return false; }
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
        [[nodiscard]] const char* Domain() const noexcept { return "template"; }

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
// 批次 188：Markdown · Markdown 段落与表格
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0188
{
    /// <summary>Markdown 段落与表格 域的 MarkdownWindowMetric：定长滑动窗口统计器。</summary>
    class MarkdownWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit MarkdownWindowMetric(SizeType capacity = 148u) noexcept
            : capacity_(capacity < 148u ? capacity : 148u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "markdown"; }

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
    /// <summary>Markdown 段落与表格 域的 MarkdownKeyIndex：有界键索引与最近使用淘汰。</summary>
    class MarkdownKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit MarkdownKeyIndex(SizeType capacity = 148u) noexcept
            : capacity_(capacity < 148u ? capacity : 148u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "markdown"; }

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
    /// <summary>Markdown 段落与表格 域的 MarkdownRuleValidator：域标识符规则校验与归一化。</summary>
    class MarkdownRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit MarkdownRuleValidator(SizeType minLength = 1, SizeType maxLength = 148u) noexcept
            : min_(minLength), max_(maxLength < 148u ? maxLength : 148u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "markdown"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>Markdown 段落与表格 域的 MarkdownTokenLexer：键值行词法分析器。</summary>
    class MarkdownTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit MarkdownTokenLexer(char separator = '=') noexcept : separator_(separator) {}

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
            while (i < line.Length() && tokens.size() < 148u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "markdown"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>Markdown 段落与表格 域的 MarkdownScheduleQueue：按截止时间排序的任务队列。</summary>
    class MarkdownScheduleQueue final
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
        MarkdownScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 148u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 148u) { return false; }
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
    /// <summary>Markdown 段落与表格 域的 MarkdownGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class MarkdownGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        MarkdownGridScan() noexcept = default;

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
            if (window == 0 || window > values.size() || window > 148u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "markdown"; }
    };
    /// <summary>Markdown 段落与表格 域的 MarkdownStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class MarkdownStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit MarkdownStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 148u) { return false; }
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
        [[nodiscard]] const char* Domain() const noexcept { return "markdown"; }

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
// 批次 189：Token · 词法分析与词元统计
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0189
{
    /// <summary>词法分析与词元统计 域的 TokenWindowMetric：定长滑动窗口统计器。</summary>
    class TokenWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit TokenWindowMetric(SizeType capacity = 144u) noexcept
            : capacity_(capacity < 144u ? capacity : 144u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "token"; }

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
    /// <summary>词法分析与词元统计 域的 TokenKeyIndex：有界键索引与最近使用淘汰。</summary>
    class TokenKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit TokenKeyIndex(SizeType capacity = 144u) noexcept
            : capacity_(capacity < 144u ? capacity : 144u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "token"; }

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
    /// <summary>词法分析与词元统计 域的 TokenRuleValidator：域标识符规则校验与归一化。</summary>
    class TokenRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit TokenRuleValidator(SizeType minLength = 1, SizeType maxLength = 144u) noexcept
            : min_(minLength), max_(maxLength < 144u ? maxLength : 144u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "token"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>词法分析与词元统计 域的 TokenTokenLexer：键值行词法分析器。</summary>
    class TokenTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit TokenTokenLexer(char separator = '=') noexcept : separator_(separator) {}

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
            while (i < line.Length() && tokens.size() < 144u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "token"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>词法分析与词元统计 域的 TokenScheduleQueue：按截止时间排序的任务队列。</summary>
    class TokenScheduleQueue final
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
        TokenScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 144u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 144u) { return false; }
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
    /// <summary>词法分析与词元统计 域的 TokenGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class TokenGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        TokenGridScan() noexcept = default;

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
            if (window == 0 || window > values.size() || window > 144u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "token"; }
    };
    /// <summary>词法分析与词元统计 域的 TokenStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class TokenStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit TokenStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 144u) { return false; }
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
        [[nodiscard]] const char* Domain() const noexcept { return "token"; }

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
// 批次 190：Search · 检索词与命中统计
// ---------------------------------------------------------------------------
namespace ASL::Extension::B0190
{
    /// <summary>检索词与命中统计 域的 SearchWindowMetric：定长滑动窗口统计器。</summary>
    class SearchWindowMetric final
    {
    public:
        /// <summary>构造统计器并指定窗口容量。</summary>
        /// <param name="capacity">窗口容量（不超过类型上限）。</param>
        explicit SearchWindowMetric(SizeType capacity = 168u) noexcept
            : capacity_(capacity < 168u ? capacity : 168u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "search"; }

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
    /// <summary>检索词与命中统计 域的 SearchKeyIndex：有界键索引与最近使用淘汰。</summary>
    class SearchKeyIndex final
    {
    public:
        /// <summary>构造键索引并指定容量。</summary>
        /// <param name="capacity">最大条目数。</param>
        explicit SearchKeyIndex(SizeType capacity = 168u) noexcept
            : capacity_(capacity < 168u ? capacity : 168u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "search"; }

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
    /// <summary>检索词与命中统计 域的 SearchRuleValidator：域标识符规则校验与归一化。</summary>
    class SearchRuleValidator final
    {
    public:
        /// <summary>构造校验器。</summary>
        /// <param name="minLength">最小长度。</param>
        /// <param name="maxLength">最大长度。</param>
        explicit SearchRuleValidator(SizeType minLength = 1, SizeType maxLength = 168u) noexcept
            : min_(minLength), max_(maxLength < 168u ? maxLength : 168u) {}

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
        [[nodiscard]] const char* Domain() const noexcept { return "search"; }

    private:
        /// <summary>最小长度。</summary>
        SizeType min_;
        /// <summary>最大长度。</summary>
        SizeType max_;
    };
    /// <summary>检索词与命中统计 域的 SearchTokenLexer：键值行词法分析器。</summary>
    class SearchTokenLexer final
    {
    public:
        /// <summary>构造词法分析器。</summary>
        /// <param name="separator">键值分隔符（默认 '='）。</param>
        explicit SearchTokenLexer(char separator = '=') noexcept : separator_(separator) {}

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
            while (i < line.Length() && tokens.size() < 168u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "search"; }

    private:
        /// <summary>分隔符。</summary>
        char separator_;
    };
    /// <summary>检索词与命中统计 域的 SearchScheduleQueue：按截止时间排序的任务队列。</summary>
    class SearchScheduleQueue final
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
        SearchScheduleQueue() noexcept = default;

        /// <summary>取得队列长度。</summary>
        /// <returns>待处理任务数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return tasks_.size(); }

        /// <summary>取得容量上限。</summary>
        /// <returns>最大任务数。</returns>
        [[nodiscard]] static constexpr SizeType Capacity() noexcept { return 168u; }

        /// <summary>入队一个任务；满容量返回 false。</summary>
        /// <param name="deadline">截止时间。</param>
        /// <param name="payload">负载值。</param>
        /// <returns>入队成功返回 true。</returns>
        bool Push(Int64 deadline, Int64 payload)
        {
            if (tasks_.size() >= 168u) { return false; }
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
    /// <summary>检索词与命中统计 域的 SearchGridScan：序列前缀与滑动窗口扫描内核。</summary>
    class SearchGridScan final
    {
    public:
        /// <summary>构造扫描内核。</summary>
        SearchGridScan() noexcept = default;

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
            if (window == 0 || window > values.size() || window > 168u)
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
        [[nodiscard]] const char* Domain() const noexcept { return "search"; }
    };
    /// <summary>检索词与命中统计 域的 SearchStateTracker：带转移表与历史记录的有限状态跟踪器。</summary>
    class SearchStateTracker final
    {
    public:
        /// <summary>构造状态跟踪器。</summary>
        /// <param name="initial">初始状态编号。</param>
        explicit SearchStateTracker(Int32 initial = 0) noexcept : current_(initial) {}

        /// <summary>登记一条状态转移；超过上限返回 false。</summary>
        /// <param name="from">起始状态。</param>
        /// <param name="event">事件编号。</param>
        /// <param name="to">目标状态。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddTransition(Int32 from, Int32 event, Int32 to)
        {
            if (transitions_.size() >= 168u) { return false; }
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
        [[nodiscard]] const char* Domain() const noexcept { return "search"; }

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

