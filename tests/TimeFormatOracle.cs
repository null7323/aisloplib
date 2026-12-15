// 生成 tests/TimeFormatVectors.h —— DateTime / DateTimeOffset 格式串的 .NET 真值。
//
// 运行：dotnet run tests/TimeFormatOracle.cs
//
// 真值来源：.NET 10 的 DateTime.ToString(format) / DateTimeOffset.ToString(format)
// （InvariantCulture）。只使用 Unspecified / Utc 两种 Kind，避免依赖本机时区；
// DateTimeOffset 用显式偏移，同样与时区无关。

using System;
using System.Globalization;
using System.Text;

CultureInfo.CurrentCulture = CultureInfo.InvariantCulture;

// (类型, 时钟 tick（相对 Unix epoch）, kind 或 offsetMinutes, 格式串, 期望)
var cases = new List<(string Kind, long Ticks, int Modifier, string Format, string Expected)>();

string[] standardFormats =
{
    "", "d", "D", "f", "F", "g", "G", "M", "m", "O", "o", "R", "r", "s", "t", "T", "u", "Y", "y"
};

string[] customFormats =
{
    "yyyy-MM-dd",
    "yyyy-MM-dd HH:mm:ss",
    "yyyy-MM-ddTHH:mm:ss.fffffff",
    "yyyy/MM/dd",
    "dd MMM yyyy",
    "ddd, dd MMM yyyy",
    "dddd",
    "MMMM d, yyyy",
    "yy/M/d",
    "h:mm tt",
    "hh:mm:ss.FFF",
    "HH:mm",
    "mm:ss",
    "ss.fffffff",
    "yyyyMMddHHmmss",
    "yyyy'-'MM'-'dd'T'HH':'mm':'ss",
    "\"year\" yyyy",
    "%d",
    "%K",
    "%z",
    "zz",
    "zzz",
    "yyyy-MM-ddTHH:mm:ss%K",
    "dddd, dd MMMM yyyy HH:mm:ss",
    "HHHH",
    "mmm",
    "MMMMM",
    "tttt",
    "fff",
    "FFFFFFF"
};

// 时间点：epoch、闰日、世纪初、世纪末、午夜、正午、负 tick、亚秒
var instants = new (string Label, DateTime Value)[]
{
    ("epoch",        new DateTime(1970, 1, 1, 0, 0, 0, DateTimeKind.Unspecified)),
    ("leapday",      new DateTime(2024, 2, 29, 13, 45, 7, DateTimeKind.Unspecified)),
    ("noon",         new DateTime(2026, 11, 7, 12, 0, 0, DateTimeKind.Unspecified)),
    ("midnight",     new DateTime(2000, 1, 1, 0, 0, 0, DateTimeKind.Unspecified)),
    ("fraction",     new DateTime(2020, 1, 1, 12, 0, 0, DateTimeKind.Unspecified).AddTicks(1234567)),
    ("preEpoch",     new DateTime(1969, 12, 31, 23, 59, 59, DateTimeKind.Unspecified)),
    ("minValue",     new DateTime(1, 1, 1, 0, 0, 0, DateTimeKind.Unspecified)),
    ("maxValue",     new DateTime(9999, 12, 31, 23, 59, 59, DateTimeKind.Unspecified).AddTicks(9999999)),
    ("am",           new DateTime(2026, 3, 1, 9, 5, 3, DateTimeKind.Unspecified)),
    ("utcNoon",      new DateTime(2026, 11, 7, 12, 0, 0, DateTimeKind.Utc))
};

foreach (var item in instants)
{
    long ticks = (item.Value - DateTime.UnixEpoch).Ticks;
    int kindCode = item.Value.Kind == DateTimeKind.Utc ? 1 : 0;

    foreach (string format in standardFormats)
    {
        string expected;
        try { expected = item.Value.ToString(format, CultureInfo.InvariantCulture); }
        catch (FormatException) { continue; }
        cases.Add(("datetime", ticks, kindCode, format, expected));
    }
    foreach (string format in customFormats)
    {
        string expected;
        try { expected = item.Value.ToString(format, CultureInfo.InvariantCulture); }
        catch (FormatException) { continue; }
        cases.Add(("datetime", ticks, kindCode, format, expected));
    }
}

// DateTimeOffset：时钟读数与偏移的组合
var offsets = new[] { 0, 480, -330, 345, -720, 840, -60 };
var offsetInstants = new (string Label, DateTime Clock)[]
{
    ("epoch",    new DateTime(1970, 1, 1, 0, 0, 0, DateTimeKind.Unspecified)),
    ("noon",     new DateTime(2026, 11, 7, 12, 0, 0, DateTimeKind.Unspecified)),
    ("fraction", new DateTime(2020, 1, 1, 12, 0, 0, DateTimeKind.Unspecified).AddTicks(9876543)),
    ("late",     new DateTime(2026, 11, 7, 23, 59, 59, DateTimeKind.Unspecified))
};

foreach (var item in offsetInstants)
{
    long ticks = (item.Clock - DateTime.UnixEpoch).Ticks;
    foreach (int minutes in offsets)
    {
        // 时钟读数就是这个偏移下的本地时间（构造时用 Unspecified 的时钟值 + 显式偏移）
        var value = new DateTimeOffset(item.Clock.Ticks, TimeSpan.Zero).ToOffset(TimeSpan.FromMinutes(minutes));
        long clockTicks = (value.DateTime - DateTime.UnixEpoch).Ticks;

        foreach (string format in standardFormats)
        {
            string expected;
            try { expected = value.ToString(format, CultureInfo.InvariantCulture); }
            catch (FormatException) { continue; }
            cases.Add(("offset", clockTicks, minutes, format, expected));
        }
        foreach (string format in customFormats)
        {
            string expected;
            try { expected = value.ToString(format, CultureInfo.InvariantCulture); }
            catch (FormatException) { continue; }
            cases.Add(("offset", clockTicks, minutes, format, expected));
        }
    }
}

// ---- TimeSpan ----
// .NET 对 TimeSpan 的自定义格式极其严格：未转义的字面量、过长 run、单字符非标准
// 格式都会抛 FormatException。这些也用 "<throw>" 记进真值，锁住"必须抛"的行为。
string[] spanStandard = { "", "c", "t", "T", "g", "G" };
string[] spanCustom =
{
    "dd", "ddd", "dddd", "dddddddd", "ddddddddd",
    "hh", "hhh", "mm", "ss",
    "hh\\:mm", "hh\\:mm\\:ss", "d\\.hh\\:mm\\:ss",
    "d\\.hh\\:mm\\:ss\\.fffffff", "mm\\:ss", "h\\:m\\:s",
    "fff", "ff", "fffffff", "FFFFFFF", "ss\\.fff", "ss\\.FFF",
    "%d", "%h", "%m", "%s", "%f",
    "hh\\:mm\\:ss\\.FFF",
    // 非法：未转义的字面量 / 过长 run / 单字符非标准 / 未闭合引号 / 裸 %
    "hh:mm", "abc", "hhh", "d", "h", "x", "hhx", "'abc", "%", "ddddddddd"
};

var spanValues = new (string Label, long Ticks)[]
{
    ("zero",      TimeSpan.Zero.Ticks),
    ("tick1",     1L),
    ("oneSec",    TimeSpan.FromSeconds(1).Ticks),
    ("neg90",     TimeSpan.FromSeconds(-90).Ticks),
    ("negFrac",   (TimeSpan.FromSeconds(-90) - TimeSpan.FromTicks(5000000)).Ticks),
    ("mixed",     new TimeSpan(5, 4, 3, 2, 456).Ticks),
    ("hours",     TimeSpan.FromHours(25.5).Ticks),
    ("milli",     TimeSpan.FromMilliseconds(1).Ticks),
    ("maxValue",  TimeSpan.MaxValue.Ticks),
    ("minValue",  TimeSpan.MinValue.Ticks)
};

foreach (var item in spanValues)
{
    var value = TimeSpan.FromTicks(item.Ticks);
    foreach (string format in spanStandard.Concat(spanCustom))
    {
        string expected;
        try { expected = value.ToString(format, CultureInfo.InvariantCulture); }
        catch (FormatException) { expected = "<throw>"; }
        cases.Add(("timespan", item.Ticks, 0, format, expected));
    }
}

// ---- 输出 ----
static string CLiteral(string text)
{
    var builder = new StringBuilder();
    builder.Append('"');
    foreach (byte value in Encoding.UTF8.GetBytes(text))
    {
        switch (value)
        {
            case (byte)'"': builder.Append("\\\""); break;
            case (byte)'\\': builder.Append("\\\\"); break;
            default:
                if (value >= 0x20 && value < 0x7F) { builder.Append((char)value); }
                else { builder.Append("\\x").Append(value.ToString("x2")); }
                break;
        }
    }
    builder.Append('"');
    return builder.ToString();
}

var output = new StringBuilder();
output.AppendLine("// 由 tests/TimeFormatOracle.cs 生成，请勿手改。");
output.AppendLine("// 真值来源：.NET 10 DateTime.ToString / DateTimeOffset.ToString（InvariantCulture）。");
output.AppendLine("// 重新生成：dotnet run tests/TimeFormatOracle.cs");
output.AppendLine("#pragma once");
output.AppendLine();
output.AppendLine("namespace ASL::Test");
output.AppendLine("{");
output.AppendLine("    struct TimeFormatCase");
output.AppendLine("    {");
output.AppendLine("        const char* target;   // \"datetime\" / \"offset\"");
output.AppendLine("        long long ticks;     // 相对 Unix epoch 的 tick（offset 用本地时钟读数）");
output.AppendLine("        int modifier;        // datetime: 0=Unspecified 1=Utc；offset: 偏移分钟");
output.AppendLine("        const char* format;");
output.AppendLine("        const char* expected;");
output.AppendLine("    };");
output.AppendLine();
output.AppendLine("    inline constexpr TimeFormatCase TimeFormatCases[] = {");
foreach (var item in cases)
{
    // long.MinValue 不能写成 -9223372036854775808LL（正部超出 long long 范围）
    string tickText = item.Ticks == long.MinValue
        ? "(-9223372036854775807LL - 1)"
        : item.Ticks.ToString(CultureInfo.InvariantCulture) + "LL";
    output.Append("    { ").Append(CLiteral(item.Kind)).Append(", ")
          .Append(tickText).Append(", ")
          .Append(item.Modifier).Append(", ")
          .Append(CLiteral(item.Format)).Append(", ")
          .Append(CLiteral(item.Expected)).AppendLine(" },");
}
output.AppendLine("    };");
output.AppendLine();
output.AppendLine("}  // namespace ASL::Test");

string path = args.Length > 0 ? args[0] : Path.Combine("tests", "TimeFormatVectors.h");
path = Path.GetFullPath(path);
File.WriteAllText(path, output.ToString());
Console.WriteLine($"time format vectors: {cases.Count} cases -> {path}");
