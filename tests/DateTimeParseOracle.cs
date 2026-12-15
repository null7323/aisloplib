// 生成 tests/DateTimeParseVectors.h —— DateTime.TryParseExact 的 .NET 真值。
//
// 运行：dotnet run tests/DateTimeParseOracle.cs
//
// 做法：先用同一个格式串 ToString 出文本，再回灌 TryParseExact —— 这样每条
// "正例"天然是一次往返；再对文本做变异（改数字、截断、加尾巴）生成反例。
//
// 只使用不含时区偏移的格式（除了 K 的 "Z"），否则 .NET 会把结果换算成本地
// 时间，真值就随机器时区变了。

using System;
using System.Globalization;
using System.Text;

CultureInfo.CurrentCulture = CultureInfo.InvariantCulture;

var cases = new List<(string Format, string Text, string Expected)>();

string[] patterns =
{
    "yyyy-MM-dd",
    "yyyy-MM-dd HH:mm:ss",
    "yyyy-MM-ddTHH:mm:ss.fffffff",
    "yyyy-MM-dd HH:mm:ss.FFFFFFF",
    "yyyyMMdd",
    "dd/MM/yyyy",
    "MM/dd/yyyy HH:mm",
    "yyyy-MM-dd hh:mm:ss tt",
    "yyyy-MM-dd ddd",
    "yyyy-MM-dd dddd",
    "dd MMM yyyy",
    "MMMM d, yyyy",
    "yy-MM-dd",
    "yyyy-MM-dd HH:mm:ss 'UTC'",
    "s",
    "u",
    "d",
    "G",
    "g",
    "D",
    "F",
    "f",
    "O"
};

var values = new (string Label, DateTime Value)[]
{
    ("plain",     new DateTime(2026, 1, 5, 9, 5, 3, DateTimeKind.Unspecified)),
    ("fraction",  new DateTime(2020, 2, 29, 23, 59, 59, DateTimeKind.Unspecified).AddTicks(1234567)),
    ("leapday",   new DateTime(2024, 2, 29, 12, 0, 0, DateTimeKind.Unspecified)),
    ("minValue",  new DateTime(1, 1, 1, 0, 0, 0, DateTimeKind.Unspecified)),
    ("maxValue",  new DateTime(9999, 12, 31, 23, 59, 59, DateTimeKind.Unspecified).AddTicks(9999999)),
    ("utc",       new DateTime(2026, 11, 7, 12, 30, 45, DateTimeKind.Utc)),
    ("afternoon", new DateTime(1999, 12, 31, 18, 7, 8, DateTimeKind.Unspecified))
};

// 判定成功时统一的呈现：字段 + Kind（U = Utc，- = 其它）
string Describe(DateTime value)
{
    return value.ToString("yyyy-MM-dd HH:mm:ss.fffffff", CultureInfo.InvariantCulture) +
           (value.Kind == DateTimeKind.Utc ? "|U" : "|-");
}

void AddCase(string format, string text)
{
    string expected;
    // AdjustToUniversal：遇到 'Z' 时保持 UTC（不换算成本地时间），
            // 这样真值与机器时区无关，也与本库"偏移只解析不应用"的取向一致
            if (DateTime.TryParseExact(text, format, CultureInfo.InvariantCulture,
                               DateTimeStyles.AdjustToUniversal, out DateTime parsed))
    {
        expected = Describe(parsed);
    }
    else
    {
        expected = "<fail>";
    }
    cases.Add((format, text, expected));
}

foreach (var item in values)
{
    foreach (string format in patterns)
    {
        string text;
        try { text = item.Value.ToString(format, CultureInfo.InvariantCulture); }
        catch (FormatException) { continue; }

        AddCase(format, text);

        // 变异：用来产生"必须失败"的样本
        AddCase(format, text + "x");
        if (text.Length > 1)
        {
            AddCase(format, text.Substring(0, text.Length - 1));
        }
        // 把一个数字改掉/移位
        var buffer = text.ToCharArray();
        for (int i = 0; i < buffer.Length; ++i)
        {
            if (buffer[i] >= '0' && buffer[i] <= '9')
            {
                buffer[i] = buffer[i] == '9' ? '0' : (char)(buffer[i] + 1);
                break;
            }
        }
        AddCase(format, new string(buffer));
    }
}

// 手工补充：宽度与边界（这些是 ToString 造不出来的输入形态）
var manual = new (string Format, string Text)[]
{
    ("yyyy-M-d", "2026-1-5"),
    ("yyyy-M-d", "2026-01-05"),
    ("yyyy-MM-dd", "2026-1-5"),
    ("yyyy-M-d H:m:s", "2026-1-5 9:5:3"),
    ("yyyy-MM-dd HH:mm:ss", "2026-01-05 9:05:03"),
    ("yyyy-MM-dd hh:mm:ss tt", "2026-01-05 09:05:03 PM"),
    ("yyyy-MM-dd hh:mm:ss tt", "2026-01-05 09:05:03 pm"),
    ("yyyy-MM-dd hh:mm:ss tt", "2026-01-05 09:05:03 xm"),
    ("yyyy-MM-dd dddd", "2026-01-05 monday"),
    ("yyyy-MM-dd dddd", "2026-01-05 Monday"),
    ("yyyy-MM-dd dddd", "2026-01-05 Tuesday"),
    ("yyyy-MM-dd ddd", "2026-01-05 Mond"),
    ("dd MMM yyyy", "05 jan 2026"),
    ("dd MMM yyyy", "05 JAN 2026"),
    ("dd MMM yyyy", "05 January 2026"),
    ("yyyy-MM-dd", "2026-02-29"),
    ("yyyy-MM-dd", "2024-02-29"),
    ("yyyy-MM-dd", "2026-13-01"),
    ("yyyy-MM-dd", "2026-00-10"),
    ("yyyy-MM-dd", "0000-01-05"),
    ("yyyy-MM-dd", "0001-01-05"),
    ("yyyy-MM-dd", " 2026-01-05"),
    ("yyyy-MM-dd", "2026-01-05 "),
    ("yyyy-MM-ddK", "2026-01-05Z"),
    ("yyyy-MM-ddK", "2026-01-05"),
    ("yyyy-MM-ddK", "2026-01-05z"),
    ("yy-MM-dd", "00-01-05"),
    ("yy-MM-dd", "49-01-05"),
    ("yy-MM-dd", "50-01-05"),
    ("yy-MM-dd", "99-01-05"),
    ("yyyy-MM-dd HH:mm:ss.FFFFFFFF", "2026-01-05 09:05:03"),
    ("yyyy-MM-dd HH:mm:ss.FFFFFFFF", "2026-01-05 09:05:03.123"),
    ("yyyy-MM-dd HH:mm:ss.ffffffff", "2026-01-05 09:05:03.123"),
    ("yyyy-MM-dd HH:mm:ss.fffffff", "2026-01-05 09:05:03.1234567")
};

foreach (var item in manual)
{
    AddCase(item.Format, item.Text);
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
output.AppendLine("// 由 tests/DateTimeParseOracle.cs 生成，请勿手改。");
output.AppendLine("// 真值来源：.NET 10 DateTime.TryParseExact（InvariantCulture, DateTimeStyles.None）。");
output.AppendLine("// 重新生成：dotnet run tests/DateTimeParseOracle.cs");
output.AppendLine("#pragma once");
output.AppendLine();
output.AppendLine("namespace ASL::Test");
output.AppendLine("{");
output.AppendLine("    struct DateTimeParseCase");
output.AppendLine("    {");
output.AppendLine("        const char* format;");
output.AppendLine("        const char* text;");
output.AppendLine("        const char* expected;   // \"<fail>\" 或 \"yyyy-MM-dd HH:mm:ss.fffffff|U|-\\\"");
output.AppendLine("    };");
output.AppendLine();
output.AppendLine("    inline constexpr DateTimeParseCase DateTimeParseCases[] = {");
foreach (var item in cases)
{
    output.Append("    { ").Append(CLiteral(item.Format)).Append(", ")
          .Append(CLiteral(item.Text)).Append(", ")
          .Append(CLiteral(item.Expected)).AppendLine(" },");
}
output.AppendLine("    };");
output.AppendLine();
output.AppendLine("}  // namespace ASL::Test");

string path = args.Length > 0 ? args[0] : Path.Combine("tests", "DateTimeParseVectors.h");
path = Path.GetFullPath(path);
File.WriteAllText(path, output.ToString());
Console.WriteLine($"datetime parse vectors: {cases.Count} cases -> {path}");
