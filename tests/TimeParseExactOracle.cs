// 生成 tests/TimeParseExactVectors.h —— DateOnly / TimeOnly / DateTimeOffset /
// TimeSpan 的 TryParseExact 真值。
//
// 运行：dotnet run tests/TimeParseExactOracle.cs
//
// 做法：先用同一个格式串 ToString 出文本，再把这个文本回灌 TryParseExact ——
// 每条正例天然是一次往返。再从**往返成功的**正例出发做三种变异（截断 / 加尾巴 /
// 改一位数字），变异结果**仍由 .NET 自己判定**（很多变异后依然合法，硬标成失败
// 会造出成片的假差异）。
//
// 规范化输出（C++ 侧按同样规则重算后比较）：
//   dateonly  yyyy-MM-dd
//   timeonly  HH:mm:ss.fffffff
//   offset    yyyy-MM-dd HH:mm:ss.fffffff|<偏移分钟>
//   timespan  c

using System;
using System.Globalization;
using System.Text;

CultureInfo.CurrentCulture = CultureInfo.InvariantCulture;

var rows = new List<(string Target, string Text, string Format, string Expected)>();
var seen = new HashSet<string>();

static string CLiteral(string text)
{
    if (text.Length == 0)
    {
        return "\"\"";
    }
    var builder = new StringBuilder(text.Length * 4);
    foreach (byte value in Encoding.UTF8.GetBytes(text))
    {
        builder.Append("\\x").Append(value.ToString("x2"));
    }
    return "\"" + builder + "\"";
}

// 统一的落表入口：真实调用 .NET，用它的结果作为真值。
void AddCase(string target, string text, string format)
{
    if (rows.Count > 4000) { return; }
    string expected = "<fail>";
    try
    {
        switch (target)
        {
            case "dateonly":
                if (DateOnly.TryParseExact(text, format, CultureInfo.InvariantCulture,
                                           DateTimeStyles.None, out var date))
                {
                    expected = date.ToString("yyyy-MM-dd", CultureInfo.InvariantCulture);
                }
                break;
            case "timeonly":
                if (TimeOnly.TryParseExact(text, format, CultureInfo.InvariantCulture,
                                           DateTimeStyles.None, out var time))
                {
                    expected = time.ToString("HH:mm:ss.fffffff", CultureInfo.InvariantCulture);
                }
                break;
            case "offset":
                if (DateTimeOffset.TryParseExact(text, format, CultureInfo.InvariantCulture,
                                                 DateTimeStyles.None, out var offsetValue))
                {
                    expected = offsetValue.ToString("yyyy-MM-dd HH:mm:ss.fffffff", CultureInfo.InvariantCulture)
                             + "|" + ((int)offsetValue.Offset.TotalMinutes).ToString(CultureInfo.InvariantCulture);
                }
                break;
            default:
                if (TimeSpan.TryParseExact(text, format, CultureInfo.InvariantCulture, out var span))
                {
                    expected = span.ToString("c", CultureInfo.InvariantCulture);
                }
                break;
        }
    }
    catch (Exception)
    {
        expected = "<fail>";
    }

    string key = target + "\u0001" + text + "\u0001" + format;
    if (!seen.Add(key)) { return; }
    rows.Add((target, text, format, expected));
}

void AddFromValue<T>(string target, T value, string format, Func<T, string, string> formatValue)
{
    string text;
    try { text = formatValue(value, format); }
    catch (Exception) { return; }
    if (text.Length > 56) { return; }
    AddCase(target, text, format);
}

// ---------------------------------------------------------------- DateOnly
// 只列**日期完整**的格式：M / m / Y / y 只含月日或年月，.NET 会用"今天"补全缺项，
// 那样真值随运行日期变，也被本库"不回退到今天"的取向所拒绝。
string[] dateOnlyFormats =
{
    "", "d", "D", "O", "o",
    "yyyy-MM-dd", "MM/dd/yyyy", "dd MMM yyyy", "ddd dd MMM yyyy",
    "MMMM d, yyyy", "yyyyMMdd", "yy-M-d", "dddd, dd MMMM yyyy",
    "yyyy'-'MM'-'dd"
};

var dateValues = new[]
{
    new DateOnly(2026, 11, 7),
    new DateOnly(2000, 2, 29),
    new DateOnly(1999, 12, 31),
    new DateOnly(1, 1, 1),
    new DateOnly(9999, 12, 31),
    new DateOnly(2024, 6, 15)
};

foreach (var value in dateValues)
{
    foreach (var format in dateOnlyFormats)
    {
        AddFromValue("dateonly", value, format,
                     (v, f) => v.ToString(f, CultureInfo.InvariantCulture));
    }
}

// ---------------------------------------------------------------- TimeOnly
string[] timeOnlyFormats =
{
    "", "t", "T", "O", "o",
    "HH:mm", "HH:mm:ss", "hh:mm tt", "h:mm tt", "HH:mm:ss.fff",
    "HHmmss", "mm\\:ss", "HH\\:mm\\:ss\\.FFFFFFF"
};

var timeValues = new[]
{
    new TimeOnly(0, 0, 0),
    new TimeOnly(9, 5, 3),
    new TimeOnly(23, 59, 59, 999),
    new TimeOnly(12, 0, 0),
    new TimeOnly(13, 30, 45),
    new TimeOnly(1, 2, 3).Add(TimeSpan.FromTicks(1234567))
};

foreach (var value in timeValues)
{
    foreach (var format in timeOnlyFormats)
    {
        AddFromValue("timeonly", value, format,
                     (v, f) => v.ToString(f, CultureInfo.InvariantCulture));
    }
}

// ---------------------------------------------------------------- DateTimeOffset
// 只列**带偏移**的格式（空串除外）：没有偏移说明符时 .NET 会套用本机时区。
string[] offsetFormats =
{
    "", "O", "o",
    "yyyy-MM-ddTHH:mm:sszzz", "yyyy-MM-dd HH:mm:ss zzz",
    "yyyy-MM-ddTHH:mm:ss.fffffff%K", "MM/dd/yyyy HH:mm:ss zz"
};

var offsetValues = new[]
{
    new DateTimeOffset(2026, 11, 7, 14, 8, 40, TimeSpan.FromHours(8)),
    new DateTimeOffset(2026, 11, 7, 14, 8, 40, TimeSpan.Zero),
    new DateTimeOffset(2000, 2, 29, 23, 59, 59, TimeSpan.FromMinutes(-330)),
    new DateTimeOffset(2, 1, 1, 0, 0, 0, TimeSpan.FromMinutes(345)),
    new DateTimeOffset(9998, 12, 31, 23, 59, 59, TimeSpan.FromHours(-12))
};

foreach (var value in offsetValues)
{
    foreach (var format in offsetFormats)
    {
        AddFromValue("offset", value, format,
                     (v, f) => v.ToString(f, CultureInfo.InvariantCulture));
    }
}

// ---------------------------------------------------------------- TimeSpan
string[] spanFormats =
{
    "", "c", "t", "T", "g", "G",
    "hh\\:mm\\:ss", "d\\.hh\\:mm\\:ss", "hh\\:mm", "%d", "dd",
    "dddddddd", "fffffff", "hh\\:mm\\:ss\\.fffffff", "d\\.hh",
    "hh\\:mm\\:ss\\.FFF", "%h", "mm\\:ss"
};

var spanValues = new[]
{
    TimeSpan.Zero,
    TimeSpan.FromTicks(1),
    TimeSpan.FromSeconds(90),
    TimeSpan.FromSeconds(-90),
    new TimeSpan(5, 4, 3, 2, 456),
    new TimeSpan(0, 23, 59, 59, 999).Add(TimeSpan.FromTicks(9999)),
    TimeSpan.FromHours(25.5),
    TimeSpan.MaxValue,
    TimeSpan.MinValue
};

foreach (var value in spanValues)
{
    foreach (var format in spanFormats)
    {
        AddFromValue("timespan", value, format,
                     (v, f) => v.ToString(f, CultureInfo.InvariantCulture));
    }
}

// ---------------------------------------------------------------- 变异
// 只从"往返成功"的用例出发；变异后的真值仍由 .NET 判定。
var positives = rows.Where(r => r.Expected != "<fail>").ToList();
int index = 0;
foreach (var item in positives)
{
    if ((index++ % 3) != 0) { continue; }

    string text = item.Text;
    if (text.Length >= 2)
    {
        AddCase(item.Target, text.Substring(0, text.Length - 1), item.Format);
    }
    AddCase(item.Target, text + "x", item.Format);

    // 换掉中间的一位数字：数字位改动比尾部截断更容易产生"仍然合法"的用例
    char[] chars = text.ToCharArray();
    int position = chars.Length / 2;
    if (chars[position] >= '0' && chars[position] <= '9')
    {
        chars[position] = chars[position] == '7' ? '3' : '7';
        AddCase(item.Target, new string(chars), item.Format);
    }
}

// ---------------------------------------------------------------- 输出
var output = new StringBuilder();
output.AppendLine("// 由 tests/TimeParseExactOracle.cs 生成，请勿手改。");
output.AppendLine("// 真值来源：.NET 10 的 DateOnly / TimeOnly / DateTimeOffset / TimeSpan.TryParseExact。");
output.AppendLine("#pragma once");
output.AppendLine();
output.AppendLine("namespace ASL::Test");
output.AppendLine("{");
output.AppendLine("    struct TimeParseExactCase");
output.AppendLine("    {");
output.AppendLine("        const char* target;   ///< dateonly / timeonly / offset / timespan");
output.AppendLine("        const char* text;     ///< 待解析文本");
output.AppendLine("        const char* format;   ///< 格式串");
output.AppendLine("        const char* expected; ///< 规范化结果，或 \"<fail>\" 表示应当失败");
output.AppendLine("    };");
output.AppendLine();
output.AppendLine("    inline constexpr TimeParseExactCase TimeParseExactCases[] = {");
foreach (var item in rows)
{
    output.Append("    { ").Append(CLiteral(item.Target)).Append(", ")
          .Append(CLiteral(item.Text)).Append(", ")
          .Append(CLiteral(item.Format)).Append(", ")
          .Append(CLiteral(item.Expected)).AppendLine(" },");
}
output.AppendLine("    };");
output.AppendLine();
output.AppendLine("}  // namespace ASL::Test");
output.AppendLine();

string path = Path.Combine(Directory.GetCurrentDirectory(), "tests", "TimeParseExactVectors.h");
File.WriteAllText(path, output.ToString());

int failCount = rows.Count(r => r.Expected == "<fail>");
Console.WriteLine($"time parse exact vectors: {rows.Count} cases ({failCount} expected failures) -> {path}");
