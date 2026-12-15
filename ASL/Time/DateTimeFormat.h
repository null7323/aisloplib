#pragma once

// ============================================================================
//  ASL/Time/DateTimeFormat.h
//  DateOnly / TimeOnly 的标准与自定义格式串引擎（对应 .NET 6+ 的
//  DateOnly.ToString(format) / TimeOnly.ToString(format) / TryFormat）
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 固定 InvariantCulture：月名/星期名/AM-PM 一律是英文，分隔符用格式串里
//     写死的字面量，不查询本机区域设置；这与 ASL 其他数值/日期门面一致。
//  2. 格式化写入栈上的定长 FormatBuffer，最后只构造一次 String；TryFormat
//     再把同一个缓冲区拷进调用方的 Span<char>，全程零堆分配（除了返回串）。
//  3. 四类目标共用一套引擎（Target 只决定"哪些说明符合法 + 标准格式怎么展开"）：
//       DateOnly        d / D / M / m / Y / y / O / o
//       TimeOnly        t / T / O / o
//       DateTime        d D f F g G M m O o R r s t T u U Y y
//       DateTimeOffset  d D f F g G M m O o R r s t T u Y y（**没有 U**）
//     自定义说明符：yyyy yy | MMMM MMM MM M | dddd ddd dd d | HH H | hh h |
//     mm m | ss s | f.. F.. | t tt | z zz zzz | K | 引号字面量、反斜杠转义、
//     任意位置的 % 前缀，以及原样输出的其它字符。
//  4. 三条容易踩的 .NET 口径（都由 tests/TimeFormatVectors.h 的真值锁定）：
//     * 单字符格式串若不属于该类型的标准格式，**抛 FormatException** ——
//       "K" / "z" / "H" 都得写成 "%K" / "%z" / "%H"，不会退化成自定义模式；
//     * 过长的 run 是**截断**而不是报错（"HHHH" 等价 "HH"、"zzzz" 等价 "zzz"、
//       "yyyyyy" 仍是 6 位数字），只有 f / F 超过 7 位才抛异常；
//     * "u" 不转换、只是把值原样打上 'Z'；"U" 才真正转 UTC（DateTimeOffset
//       不支持 "U"）；DateTimeOffset 的 "u" / "R" / "r" 则都会先转 UTC。
//  5. 自定义格式里出现不属于该类型的说明符（例如 DateOnly 里写 HH）返回
//     false，由调用方抛 FormatException —— 与 .NET 的校验口径一致。
//
//  TimeSpan 走独立的 FormatTimeSpan
//  --------------------------------------------------------------------------
//  语义差得太远，没法共用那一套：d 是"天数"、h/m/s 是时间分量；自定义格式里
//  **任何未转义的字面量都非法**（"hh:mm" 直接抛，必须写 "hh\\:mm"，而 DateTime 里
//  ':' '.' 是占位符）；过长 run 判非法而不是截断；负号只在标准格式里输出。
//  标准格式："" / c / t / T（同一形态）、g、G。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/Span.h"

namespace ASL::Time::DateTimeFormatDetail
{
    /// <summary>InvariantCulture 的完整月名（下标 0 对应一月）。</summary>
    inline constexpr const char* MonthNames[12] = {
        "January", "February", "March", "April", "May", "June",
        "July", "August", "September", "October", "November", "December"
    };

    /// <summary>InvariantCulture 的缩写月名。</summary>
    inline constexpr const char* MonthAbbreviations[12] = {
        "Jan", "Feb", "Mar", "Apr", "May", "Jun",
        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
    };

    /// <summary>InvariantCulture 的完整星期名（下标 0 对应星期日）。</summary>
    inline constexpr const char* DayNames[7] = {
        "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"
    };

    /// <summary>InvariantCulture 的缩写星期名。</summary>
    inline constexpr const char* DayAbbreviations[7] = {
        "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"
    };

    /// <summary>格式化用的栈上字符缓冲区，避免逐段追加触发多次堆分配。</summary>
    class FormatBuffer
    {
    private:
        /// <summary>保存 <c>storage</c> 的状态；类型与取值范围见声明。</summary>
        char storage[256];
        /// <summary>保存 <c>lengthValue</c> 的状态；类型与取值范围见声明。</summary>
        SizeType lengthValue = 0;
        /// <summary>保存 <c>overflowed</c> 的状态；类型与取值范围见声明。</summary>
        bool overflowed = false;

    public:
        /// <summary>构造一个空缓冲区。</summary>
        FormatBuffer() noexcept = default;

        /// <summary>追加单个字符。</summary>
        /// <param name="value">待追加字符。</param>
        void Append(char value) noexcept
        {
            if (lengthValue >= sizeof(storage))
            {
                overflowed = true;
                return;
            }
            storage[lengthValue++] = value;
        }

        /// <summary>追加以 '\0' 结尾的 ASCII 文本。</summary>
        /// <param name="text">待追加文本。</param>
        void Append(const char* text) noexcept
        {
            if (text == nullptr)
            {
                return;
            }
            for (SizeType i = 0; text[i] != '\0'; ++i)
            {
                Append(text[i]);
            }
        }

        /// <summary>追加指定长度的字符序列。</summary>
        /// <param name="text">字符序列起始位置。</param>
        /// <param name="count">字符数。</param>
        void Append(const char* text, SizeType count) noexcept
        {
            for (SizeType i = 0; i < count; ++i)
            {
                Append(text[i]);
            }
        }

        /// <summary>按最小位数补零追加非负整数。</summary>
        /// <param name="value">非负整数。</param>
        /// <param name="minDigits">最少输出位数。</param>
        void AppendNumber(Int64 value, Int32 minDigits) noexcept
        {
            char digits[24];
            Int32 count = 0;
            if (value < 0)
            {
                value = 0;
            }
            do
            {
                digits[count++] = static_cast<char>('0' + (value % 10));
                value /= 10;
            } while (value > 0 && count < static_cast<Int32>(sizeof(digits)));
            for (Int32 padding = count; padding < minDigits; ++padding)
            {
                Append('0');
            }
            while (count > 0)
            {
                Append(digits[--count]);
            }
        }

        /// <summary>删除最后一个字符（用于 F 说明符全零时收回紧邻的小数点）。</summary>
        void RemoveLast() noexcept
        {
            if (lengthValue > 0)
            {
                --lengthValue;
            }
        }

        /// <summary>最后一个字符；缓冲区为空时返回 '\0'。</summary>
        /// <returns>末尾字符。</returns>
        [[nodiscard]] char Last() const noexcept
        {
            return lengthValue == 0 ? '\0' : storage[lengthValue - 1];
        }

        /// <summary>已写入的字符数。</summary>
        /// <returns>字符数。</returns>
        [[nodiscard]] SizeType Length() const noexcept
        {
            return lengthValue;
        }

        /// <summary>缓冲区起始位置（不以 '\0' 结尾，取用时必须配合 Length）。</summary>
        /// <returns>字符序列起始位置。</returns>
        [[nodiscard]] const char* Data() const noexcept
        {
            return storage;
        }

        /// <summary>是否发生过缓冲区溢出。</summary>
        /// <returns>溢出时为 true。</returns>
        [[nodiscard]] bool Overflowed() const noexcept
        {
            return overflowed;
        }
    };

    /// <summary>把格式串中从 position 起连续相同说明符的个数返回，并推进 position。</summary>
    /// <param name="format">格式串。</param>
    /// <param name="position">输入输出：扫描位置。</param>
    /// <returns>连续相同字符的个数。</returns>
    [[nodiscard]] inline SizeType CountRun(StringView format, SizeType& position) noexcept
    {
        const char token = format[position];
        SizeType count = 0;
        while (position < format.Length() && format[position] == token)
        {
            ++position;
            ++count;
        }
        return count;
    }

    /// <summary>把 7 位 tick 小数按 f/F 说明符写入缓冲区。</summary>
    /// <param name="output">输出缓冲区。</param>
    /// <param name="fractionTicks">一秒内的 tick 数（0..9,999,999）。</param>
    /// <param name="width">说明符重复次数（1..7）。</param>
    /// <param name="trimZeros">为 true 时按 F 语义去掉尾部零。</param>
    inline void AppendFraction(FormatBuffer& output, Int64 fractionTicks,
                               SizeType width, bool trimZeros) noexcept
    {
        char digits[8];
        Int64 value = fractionTicks;
        for (Int32 i = 6; i >= 0; --i)
        {
            digits[i] = static_cast<char>('0' + (value % 10));
            value /= 10;
        }
        const SizeType count = width < 7 ? width : 7;
        if (!trimZeros)
        {
            output.Append(digits, count);
            return;
        }
        SizeType end = count;
        while (end > 0 && digits[end - 1] == '0')
        {
            --end;
        }
        if (end == 0)
        {
            if (output.Last() == '.')
            {
                output.RemoveLast();
            }
            return;
        }
        output.Append(digits, end);
    }

    // ------------------------------------------------------------------------
    //  统一的格式串引擎
    //    DateOnly / TimeOnly / DateTime / DateTimeOffset 共用同一套"run 解析 +
    //    说明符展开"，差异只体现在两处：哪些说明符合法、标准格式串怎么展开。
    //    这样时区相关的 K / z 只写一份，四种类型不会各错一处。
    // ------------------------------------------------------------------------

    /// <summary>格式化目标：决定合法说明符集合与标准格式的展开结果。</summary>
    enum class Target : UInt8
    {
        /// <summary>枚举值 <c>DateOnly</c>。</summary>
        DateOnly = 0,
        /// <summary>枚举值 <c>TimeOnly</c>。</summary>
        TimeOnly = 1,
        /// <summary>枚举值 <c>DateTime</c>。</summary>
        DateTime = 2,
        /// <summary>枚举值 <c>DateTimeOffset</c>。</summary>
        DateTimeOffset = 3
    };

    /// <summary>
    /// 一次格式化所需的全部字段。
    /// 刻意不用 DateTime / TimeSpan 类型做参数——DateTimeFormat.h 被 DateTime.h 包含，
    /// 传对象会形成头文件环。
    /// </summary>
    struct Components
    {
        /// <summary>字段 <c>year</c>：保存所属类型的状态。</summary>
        Int64 year = 1;            ///< 年（1..9999）
        /// <summary>字段 <c>month</c>：保存所属类型的状态。</summary>
        Int32 month = 1;           ///< 月（1..12）
        /// <summary>字段 <c>day</c>：保存所属类型的状态。</summary>
        Int32 day = 1;             ///< 日（1..31）
        /// <summary>字段 <c>weekday</c>：保存所属类型的状态。</summary>
        Int32 weekday = 0;         ///< 0 = 星期日（与 .NET DayOfWeek 一致）
        /// <summary>字段 <c>hour</c>：保存所属类型的状态。</summary>
        Int32 hour = 0;            ///< 时（0..23，24 小时制）
        /// <summary>字段 <c>minute</c>：保存所属类型的状态。</summary>
        Int32 minute = 0;          ///< 分（0..59）
        /// <summary>字段 <c>second</c>：保存所属类型的状态。</summary>
        Int32 second = 0;          ///< 秒（0..59）
        /// <summary>字段 <c>fractionTicks</c>：保存所属类型的状态。</summary>
        Int64 fractionTicks = 0;   ///< 一秒内的 tick（0..9,999,999）
        /// <summary>字段 <c>kind</c>：保存所属类型的状态。</summary>
        Int32 kind = 0;            ///< 0 Unspecified / 1 Utc / 2 Local / 3 显式偏移
        /// <summary>字段 <c>offsetMinutes</c>：保存所属类型的状态。</summary>
        Int32 offsetMinutes = 0;   ///< 与 UTC 的差（Local 与显式偏移有效）
    };

    /// <summary>
    /// 该标准格式串是否要求以 UTC 呈现。
    /// .NET 的口径并不统一：DateTime 只有 "U" 会转 UTC（"u" 只是把值原样当作 UTC 再追加 'Z'，
    /// "R" 也不转换）；DateTimeOffset 的 "u" / "R" / "r" 都会先转 UTC。
    /// </summary>
    /// <param name="target">格式化目标。</param>
    /// <param name="format">格式串。</param>
    /// <returns>需要 UTC 时为 true。</returns>
    [[nodiscard]] inline bool StandardNeedsUtc(Target target, StringView format) noexcept
    {
        if (format.Length() != 1)
        {
            return false;
        }
        const char token = format[0];
        if (target == Target::DateTimeOffset)
        {
            return token == 'u' || token == 'R' || token == 'r';
        }
        return token == 'U';
    }

    /// <summary>
    /// 把单字符标准格式串展开为自定义模式；不是标准格式时原样返回。
    /// 空格式串等价于 .NET 的默认格式（DateOnly → "d"，其余 → "G"）。
    /// </summary>
    /// <param name="target">格式化目标。</param>
    /// <param name="format">原始格式串。</param>
    /// <param name="pattern">输出：展开后的模式（指向静态字面量或原格式串）。</param>
    /// <param name="patternLength">输出：模式长度。</param>
    /// <param name="supported">输出：是否为该目标支持的标准格式。</param>
    inline void ExpandStandard(Target target, StringView format, const char*& pattern,
                               SizeType& patternLength, bool& supported) noexcept
    {
        supported = true;
        auto select = [&pattern, &patternLength](const char* text)
        {
            pattern = text;
            for (patternLength = 0; text[patternLength] != '\0'; ++patternLength)
            {
                // 只计算长度
            }
        };

        if (format.Length() == 0)
        {
            switch (target)
            {
                case Target::DateOnly: select("MM/dd/yyyy"); return;
                case Target::TimeOnly: select("HH:mm"); return;
                case Target::DateTimeOffset: select("MM/dd/yyyy HH:mm:ss zzz"); return;
                default: select("MM/dd/yyyy HH:mm:ss"); return;
            }
        }
        if (format.Length() != 1)
        {
            pattern = format.Data();
            patternLength = format.Length();
            return;
        }

        // .NET：长度为 1 且不是该类型的标准格式字符时**抛 FormatException**，
        // 不会退化成自定义模式（"K" / "z" / "H" 都得写成 "%K" / "%z" / "%H"）。
        const char token = format[0];
        switch (target)
        {
            case Target::DateOnly:
                switch (token)
                {
                    case 'd': select("MM/dd/yyyy"); return;
                    case 'D': select("dddd, dd MMMM yyyy"); return;
                    case 'M': case 'm': select("MMMM dd"); return;
                    case 'Y': case 'y': select("yyyy MMMM"); return;
                    case 'O': case 'o': select("yyyy-MM-dd"); return;
                    default: break;
                }
                break;
            case Target::TimeOnly:
                switch (token)
                {
                    case 't': select("HH:mm"); return;
                    case 'T': select("HH:mm:ss"); return;
                    case 'O': case 'o': select("HH:mm:ss.fffffff"); return;
                    default: break;
                }
                break;
            default:
                switch (token)
                {
                    case 'd': select("MM/dd/yyyy"); return;
                    case 'D': select("dddd, dd MMMM yyyy"); return;
                    case 'f': select("dddd, dd MMMM yyyy HH:mm"); return;
                    case 'F': select("dddd, dd MMMM yyyy HH:mm:ss"); return;
                    case 'g': select("MM/dd/yyyy HH:mm"); return;
                    case 'G': select("MM/dd/yyyy HH:mm:ss"); return;
                    case 'M': case 'm': select("MMMM dd"); return;
                    case 'Y': case 'y': select("yyyy MMMM"); return;
                    case 's': select("yyyy-MM-ddTHH:mm:ss"); return;
                    case 't': select("HH:mm"); return;
                    case 'T': select("HH:mm:ss"); return;
                    case 'u': select("yyyy-MM-dd HH:mm:ss'Z'"); return;
                    case 'R': case 'r': select("ddd, dd MMM yyyy HH:mm:ss 'GMT'"); return;
                    case 'O': case 'o':
                        if (target == Target::DateTimeOffset)
                        {
                            select("yyyy-MM-ddTHH:mm:ss.fffffffzzz");
                        }
                        else
                        {
                            select("yyyy-MM-ddTHH:mm:ss.fffffffK");
                        }
                        return;
                    case 'U':
                        // DateTime 的 "U"：转 UTC 后按 "F" 输出；DateTimeOffset 不支持
                        if (target == Target::DateTime)
                        {
                            select("dddd, dd MMMM yyyy HH:mm:ss");
                        }
                        else
                        {
                            supported = false;
                        }
                        return;
                    default: break;
                }
                break;
        }
        supported = false;
        pattern = format.Data();
        patternLength = format.Length();
    }

    /// <summary>
    /// 按自定义模式输出。<paramref name="target"/> 决定说明符的合法性与标准格式展开。
    /// </summary>
    /// <param name="output">输出缓冲区。</param>
    /// <param name="target">格式化目标。</param>
    /// <param name="format">格式串。</param>
    /// <param name="parts">字段。</param>
    /// <returns>格式串合法且未溢出时为 true。</returns>
    [[nodiscard]] inline bool FormatPattern(FormatBuffer& output, Target target, StringView format,
                                            const Components& parts) noexcept
    {
        const char* pattern = nullptr;
        SizeType length = 0;
        bool supported = true;
        ExpandStandard(target, format, pattern, length, supported);
        if (!supported || pattern == nullptr)
        {
            return false;
        }

        const bool isDateOnly = (target == Target::DateOnly);
        const bool isTimeOnly = (target == Target::TimeOnly);
        const int monthIndex = (parts.month >= 1 && parts.month <= 12) ? parts.month - 1 : 0;
        const int dayIndex = (parts.weekday >= 0 && parts.weekday <= 6) ? parts.weekday : 0;
        Int32 hour12 = parts.hour % 12;
        if (hour12 == 0)
        {
            hour12 = 12;
        }

        SizeType position = 0;
        // .NET 的 % 只把紧随其后的「一个」说明符强制按单字符解释，
        // 且出现位置不限（"ss%K" 与 "%Kss" 都合法）。
        bool forceSingle = false;
        auto takeRun = [&]() -> SizeType
        {
            if (forceSingle)
            {
                forceSingle = false;
                ++position;
                return 1;
            }
            return CountRun(StringView(pattern, length), position);
        };
        auto appendOffset = [&output, &parts]()
        {
            const Int32 total = parts.offsetMinutes;
            output.Append(total < 0 ? '-' : '+');
            const Int32 absolute = total < 0 ? -total : total;
            output.AppendNumber(absolute / 60, 2);
            output.Append(':');
            output.AppendNumber(absolute % 60, 2);
        };

        while (position < length)
        {
            const char token = pattern[position];
            // 引号 / 转义字面量
            if (token == '"' || token == '\'')
            {
                ++position;
                while (position < length && pattern[position] != token)
                {
                    output.Append(pattern[position++]);
                }
                if (position < length) { ++position; }
                continue;
            }
            if (token == '\\')
            {
                ++position;
                if (position < length) { output.Append(pattern[position++]); }
                continue;
            }
            if (token == '%')
            {
                ++position;
                if (position >= length) { return false; }
                forceSingle = true;
                continue;
            }

            switch (token)
            {
                case 'y':
                {
                    if (isTimeOnly) { return false; }
                    const SizeType run = takeRun();
                    if (run == 1)
                    {
                        // .NET 的 "y"：年份低两位，不补前导零（2000 → "0"）
                        output.AppendNumber(parts.year % 100, 1);
                    }
                    else if (run == 2)
                    {
                        output.AppendNumber(parts.year % 100, 2);
                    }
                    else
                    {
                        output.AppendNumber(parts.year, static_cast<Int32>(run));
                    }
                    continue;
                }
                case 'M':
                {
                    if (isTimeOnly) { return false; }
                    const SizeType run = takeRun();
                    if (run >= 4) { output.Append(MonthNames[monthIndex]); }
                    else if (run == 3) { output.Append(MonthAbbreviations[monthIndex]); }
                    else { output.AppendNumber(parts.month, static_cast<Int32>(run)); }
                    continue;
                }
                case 'd':
                {
                    if (isTimeOnly) { return false; }
                    const SizeType run = takeRun();
                    if (run >= 4) { output.Append(DayNames[dayIndex]); }
                    else if (run == 3) { output.Append(DayAbbreviations[dayIndex]); }
                    else { output.AppendNumber(parts.day, static_cast<Int32>(run)); }
                    continue;
                }
                case 'H':
                case 'h':
                {
                    if (isDateOnly) { return false; }
                    SizeType run = takeRun();
                    // .NET 把过长 run 截到该说明符的最大长度（"HHHH" 等价于 "HH"）
                    if (run > 2) { run = 2; }
                    output.AppendNumber(token == 'H' ? parts.hour : hour12,
                                        static_cast<Int32>(run));
                    continue;
                }
                case 'm':
                {
                    if (isDateOnly) { return false; }
                    SizeType run = takeRun();
                    if (run > 2) { run = 2; }
                    output.AppendNumber(parts.minute, static_cast<Int32>(run));
                    continue;
                }
                case 's':
                {
                    if (isDateOnly) { return false; }
                    SizeType run = takeRun();
                    if (run > 2) { run = 2; }
                    output.AppendNumber(parts.second, static_cast<Int32>(run));
                    continue;
                }
                case 'f':
                case 'F':
                {
                    if (isDateOnly) { return false; }
                    const SizeType run = takeRun();
                    if (run > 7) { return false; }
                    AppendFraction(output, parts.fractionTicks, run, token == 'F');
                    continue;
                }
                case 't':
                {
                    if (isDateOnly) { return false; }
                    SizeType run = takeRun();
                    if (run > 2) { run = 2; }
                    output.Append(parts.hour < 12 ? "AM" : "PM", run >= 2 ? 2 : 1);
                    continue;
                }
                case 'z':
                {
                    if (isDateOnly || isTimeOnly) { return false; }
                    SizeType run = takeRun();
                    if (run > 3) { run = 3; }
                    if (run == 3)
                    {
                        // "+08:00"：符号由 appendOffset 一并输出，避免加两次
                        appendOffset();
                    }
                    else
                    {
                        const Int32 total = parts.offsetMinutes;
                        const Int32 absolute = total < 0 ? -total : total;
                        output.Append(total < 0 ? '-' : '+');
                        output.AppendNumber(absolute / 60, static_cast<Int32>(run));
                    }
                    continue;
                }
                case 'K':
                {
                    if (isDateOnly || isTimeOnly) { return false; }
                    forceSingle = false;
                    ++position;
                    if (parts.kind == 1) { output.Append('Z'); }
                    else if (parts.kind >= 2) { appendOffset(); }
                    continue;
                }
                default:
                    break;
            }
            output.Append(token);
            ++position;
        }
        return !output.Overflowed();
    }

    /// <summary>DateOnly 的格式化入口（保持既有签名不变）。</summary>
    /// <param name="output">输出缓冲区。</param>
    /// <param name="format">格式串。</param>
    /// <param name="year">年。</param>
    /// <param name="month">月（1..12）。</param>
    /// <param name="day">日（1..31）。</param>
    /// <param name="weekday">星期（0 = 星期日）。</param>
    /// <returns>格式串合法且未溢出时为 true。</returns>
    [[nodiscard]] inline bool FormatDate(FormatBuffer& output, StringView format,
                                         Int64 year, Int32 month, Int32 day,
                                         Int32 weekday) noexcept
    {
        Components parts;
        parts.year = year;
        parts.month = month;
        parts.day = day;
        parts.weekday = weekday;
        return FormatPattern(output, Target::DateOnly, format, parts);
    }

    /// <summary>TimeOnly 的格式化入口（保持既有签名不变）。</summary>
    /// <param name="output">输出缓冲区。</param>
    /// <param name="format">格式串。</param>
    /// <param name="hour">小时（0..23）。</param>
    /// <param name="minute">分钟（0..59）。</param>
    /// <param name="second">秒（0..59）。</param>
    /// <param name="fractionTicks">一秒内的 tick 数（0..9,999,999）。</param>
    /// <returns>格式串合法且未溢出时为 true。</returns>
    [[nodiscard]] inline bool FormatTime(FormatBuffer& output, StringView format,
                                         Int32 hour, Int32 minute, Int32 second,
                                         Int64 fractionTicks) noexcept
    {
        Components parts;
        parts.hour = hour;
        parts.minute = minute;
        parts.second = second;
        parts.fractionTicks = fractionTicks;
        return FormatPattern(output, Target::TimeOnly, format, parts);
    }

    /// <summary>DateTime 的格式化入口。</summary>
    /// <param name="output">输出缓冲区。</param>
    /// <param name="format">格式串。</param>
    /// <param name="parts">字段（<c>kind</c> 决定 K 的输出）。</param>
    /// <returns>格式串合法且未溢出时为 true。</returns>
    [[nodiscard]] inline bool FormatDateTime(FormatBuffer& output, StringView format,
                                             const Components& parts) noexcept
    {
        return FormatPattern(output, Target::DateTime, format, parts);
    }

    /// <summary>DateTimeOffset 的格式化入口（K / zzz 一律输出显式偏移）。</summary>
    /// <param name="output">输出缓冲区。</param>
    /// <param name="format">格式串。</param>
    /// <param name="parts">字段（<c>kind</c> 应为 3，<c>offsetMinutes</c> 为实际偏移）。</param>
    /// <returns>格式串合法且未溢出时为 true。</returns>
    [[nodiscard]] inline bool FormatDateTimeOffset(FormatBuffer& output, StringView format,
                                                   const Components& parts) noexcept
    {
        return FormatPattern(output, Target::DateTimeOffset, format, parts);
    }

    // ------------------------------------------------------------------------
    //  TimeSpan 的格式串
    //    与日期那一套差异太大，单独实现：
    //      * d 是"天数"、h/m/s 是时间分量（不是年月日）；
    //      * 自定义格式里**任何未转义的字面量都非法**（"hh:mm" 直接抛异常，
    //        必须写 "hh\\:mm"），这与 DateTime 里 ':' '.' 是占位符正好相反；
    //      * 过长 run 直接判非法（DateTime 是截断）；
    //      * 负值只在标准格式里带 '-'，自定义格式不输出符号。
    // ------------------------------------------------------------------------

    /// <summary>TimeSpan 的 tick 常量（不引用 TimeSpan 本身，避免头文件环）。</summary>
    inline constexpr Int64 SpanTicksPerSecond = 10000000;
    /// <summary>每分钟的 tick 数。</summary>
    inline constexpr Int64 SpanTicksPerMinute = 60 * SpanTicksPerSecond;
    /// <summary>每小时的 tick 数。</summary>
    inline constexpr Int64 SpanTicksPerHour = 60 * SpanTicksPerMinute;
    /// <summary>每天的 tick 数。</summary>
    inline constexpr Int64 SpanTicksPerDay = 24 * SpanTicksPerHour;

    /// <summary>
    /// 追加"一秒内的 tick"的 7 位小数中的前 <paramref name="width"/> 位。
    /// <paramref name="trimZeros"/> 为 true 时去掉尾随 0（全 0 则什么都不输出）——
    /// 与 DateTime 的 AppendFraction 不同，这里**不会**回收紧邻的小数点，
    /// 因为那个点是用户自己写的转义字面量（`ss\.FFF` 全零时要输出 "00."）。
    /// </summary>
    /// <param name="output">输出缓冲区。</param>
    /// <param name="fractionTicks">一秒内的 tick 数（0..9,999,999）。</param>
    /// <param name="width">说明符重复次数（1..7）。</param>
    /// <param name="trimZeros">是否按 F 语义去掉尾部零。</param>
    inline void AppendSpanFraction(FormatBuffer& output, Int64 fractionTicks, SizeType width,
                                   bool trimZeros) noexcept
    {
        char digits[7];
        Int64 value = fractionTicks;
        for (Int32 i = 6; i >= 0; --i)
        {
            digits[i] = static_cast<char>('0' + static_cast<Int32>(value % 10));
            value /= 10;
        }
        SizeType count = width < 7 ? width : 7;
        if (trimZeros)
        {
            while (count > 0 && digits[count - 1] == '0')
            {
                --count;
            }
        }
        if (count > 0)
        {
            output.Append(digits, count);
        }
    }

    /// <summary>TimeSpan 的格式化入口。</summary>
    /// <param name="output">输出缓冲区。</param>
    /// <param name="format">格式串（空串等价于 "c"）。</param>
    /// <param name="ticks">总 tick 数。</param>
    /// <returns>格式串合法且未溢出时为 true。</returns>
    [[nodiscard]] inline bool FormatTimeSpan(FormatBuffer& output, StringView format,
                                             Int64 ticks) noexcept
    {
        const bool negative = (ticks < 0);
        // 用无符号幅度算：TimeSpan::MinValue 的 -ticks 会溢出
        const UInt64 magnitude = negative
            ? static_cast<UInt64>(-(ticks + 1)) + 1ull
            : static_cast<UInt64>(ticks);
        const UInt64 days = magnitude / static_cast<UInt64>(SpanTicksPerDay);
        const Int64 withinDay = static_cast<Int64>(magnitude % static_cast<UInt64>(SpanTicksPerDay));
        const Int32 hours = static_cast<Int32>(withinDay / SpanTicksPerHour);
        const Int32 minutes = static_cast<Int32>((withinDay % SpanTicksPerHour) / SpanTicksPerMinute);
        const Int32 seconds = static_cast<Int32>((withinDay % SpanTicksPerMinute) / SpanTicksPerSecond);
        const Int64 fraction = withinDay % SpanTicksPerSecond;

        // 标准格式："" / c / t / T / g / G；其余单字符一律非法
        char standard = '\0';
        if (format.Length() == 0)
        {
            standard = 'c';
        }
        else if (format.Length() == 1)
        {
            const char token = format[0];
            if (token == 'c' || token == 't' || token == 'T') { standard = 'c'; }
            else if (token == 'g') { standard = 'g'; }
            else if (token == 'G') { standard = 'G'; }
            else { return false; }
        }

        // 负号只在标准格式里出现；自定义格式不带符号（.NET 的 TimeSpan 语义）
        if (standard != '\0' && negative)
        {
            output.Append('-');
        }

        if (standard == 'c')
        {
            // [-][d.]hh:mm:ss[.fffffff]：天数为 0 时整段省略
            if (days != 0)
            {
                output.AppendNumber(static_cast<Int64>(days), 1);
                output.Append('.');
            }
            output.AppendNumber(hours, 2);
            output.Append(':');
            output.AppendNumber(minutes, 2);
            output.Append(':');
            output.AppendNumber(seconds, 2);
            if (fraction != 0)
            {
                output.Append('.');
                AppendSpanFraction(output, fraction, 7, false);
            }
            return !output.Overflowed();
        }
        if (standard == 'g')
        {
            // [-][d:]h:mm:ss[.FFFFFFF]：天段**非零才出现**，时也不补零
            if (days != 0)
            {
                output.AppendNumber(static_cast<Int64>(days), 1);
                output.Append(':');
            }
            output.AppendNumber(hours, 1);
            output.Append(':');
            output.AppendNumber(minutes, 2);
            output.Append(':');
            output.AppendNumber(seconds, 2);
            if (fraction != 0)
            {
                output.Append('.');
                AppendSpanFraction(output, fraction, 7, true);
            }
            return !output.Overflowed();
        }
        if (standard == 'G')
        {
            // [-][d:]hh:mm:ss.fffffff：小数部分恒为 7 位
            output.AppendNumber(static_cast<Int64>(days), 1);
            output.Append(':');
            output.AppendNumber(hours, 2);
            output.Append(':');
            output.AppendNumber(minutes, 2);
            output.Append(':');
            output.AppendNumber(seconds, 2);
            output.Append('.');
            AppendSpanFraction(output, fraction, 7, false);
            return !output.Overflowed();
        }

        // 自定义格式
        SizeType position = 0;
        bool forceSingle = false;
        while (position < format.Length())
        {
            const char token = format[position];
            if (token == '\\')
            {
                ++position;
                if (position >= format.Length()) { return false; }
                output.Append(format[position++]);
                continue;
            }
            if (token == '"' || token == '\'')
            {
                ++position;
                while (position < format.Length() && format[position] != token)
                {
                    output.Append(format[position++]);
                }
                if (position >= format.Length()) { return false; }   // 引号未闭合
                ++position;
                continue;
            }
            if (token == '%')
            {
                ++position;
                if (position >= format.Length()) { return false; }
                forceSingle = true;
                continue;
            }

            SizeType run = 1;
            if (forceSingle)
            {
                forceSingle = false;
                ++position;
            }
            else
            {
                run = CountRun(format, position);
            }

            switch (token)
            {
                case 'd':
                    if (run > 8) { return false; }
                    output.AppendNumber(static_cast<Int64>(days), static_cast<Int32>(run));
                    break;
                case 'h':
                    if (run > 2) { return false; }
                    output.AppendNumber(hours, static_cast<Int32>(run));
                    break;
                case 'm':
                    if (run > 2) { return false; }
                    output.AppendNumber(minutes, static_cast<Int32>(run));
                    break;
                case 's':
                    if (run > 2) { return false; }
                    output.AppendNumber(seconds, static_cast<Int32>(run));
                    break;
                case 'f':
                    if (run > 7) { return false; }
                    AppendSpanFraction(output, fraction, run, false);
                    break;
                case 'F':
                    if (run > 7) { return false; }
                    AppendSpanFraction(output, fraction, run, true);
                    break;
                default:
                    // .NET 对 TimeSpan 的自定义格式极其严格：未转义的字面量（包括
                    // ':' '.' ' ' 和普通字母）一律抛 FormatException。
                    return false;
            }
        }
        return !output.Overflowed();
    }

    /// <summary>把已格式化的缓冲区写入调用方 Span；空间不足时返回 false 且不写入。</summary>
    /// <param name="buffer">已格式化的缓冲区。</param>
    /// <param name="destination">目标字符视图。</param>
    /// <param name="written">输出：实际写入字符数。</param>
    /// <returns>成功时为 true。</returns>
    [[nodiscard]] inline bool TryCopyTo(const FormatBuffer& buffer,
                                        Collections::Span<char> destination,
                                        SizeType& written) noexcept
    {
        written = 0;
        if (destination.Data() == nullptr || destination.Count() < buffer.Length())
        {
            return false;
        }
        for (SizeType i = 0; i < buffer.Length(); ++i)
        {
            destination[i] = buffer.Data()[i];
            ++written;
        }
        return true;
    }
}  // namespace ASL::Time::DateTimeFormatDetail
