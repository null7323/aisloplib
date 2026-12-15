// 生成 tests/NumberFormatVectors.h —— 数值格式串的 .NET 真值。
//
// 运行：dotnet run tests/NumberFormatOracle.cs
//
// 真值来源：.NET 10 的 Object.ToString(format)（InvariantCulture）。
// 覆盖 D/X/N/F/E/G/P/R 与默认格式，整数与浮点两条路径。
//
// 注意：String::Format("{0:...}", v) 的数值分流与 ToString("...") 必须一致，
// 所以这里直接拿 ToString 当唯一真值来源。

using System;
using System.Globalization;
using System.Text;

CultureInfo.CurrentCulture = CultureInfo.InvariantCulture;

// 每个用例：(类型标签, 值字面量, 格式串, 期望输出)
var cases = new List<(string Kind, string Value, string Format, string Expected)>();

void AddInt(string kind, IFormattable value, string format)
{
    cases.Add((kind, value.ToString(null, CultureInfo.InvariantCulture), format,
               value.ToString(format, CultureInfo.InvariantCulture)));
}

void AddDouble(double value, string format)
{
    // "R" 是能往返的最短字面量；-0.0 会得到 "-0"，strtod 能正确解析出负零。
    string literal = value.ToString("R", CultureInfo.InvariantCulture);
    cases.Add(("double", literal, format, value.ToString(format, CultureInfo.InvariantCulture)));
}

void AddFloat(float value, string format)
{
    string literal = value.ToString("R", CultureInfo.InvariantCulture) + "f";
    cases.Add(("float", value.ToString("R", CultureInfo.InvariantCulture), format,
               value.ToString(format, CultureInfo.InvariantCulture)));
}

string[] intFormats =
{
    "", "D", "D1", "D4", "D8", "D0",
    "X", "x", "X2", "X8", "x4",
    "N", "N0", "N2", "N5",
    "F", "F0", "F2", "F5",
    "E", "E2", "E5", "e3",
    "G", "G3", "G8",
    "P", "P0", "P2", "P5"
};

int[] intValues =
{
    0, 1, -1, 7, -7, 12, 123, -123, 1234, -1234, 255, -255,
    1234567, -1234567, 999999999, int.MaxValue, int.MinValue
};

foreach (int value in intValues)
{
    foreach (string format in intFormats)
    {
        AddInt("int32", value, format);
    }
}

long[] longValues =
{
    0L, -1L, 9223372036854775807L, -9223372036854775808L, 123456789012345L
};

foreach (long value in longValues)
{
    foreach (string format in new[] { "", "D", "X", "x", "N2", "F2", "E3", "P1", "G5" })
    {
        AddInt("int64", value, format);
    }
}

double[] doubleValues =
{
    0.0, -0.0, 1.0, -1.0, 0.5, -0.5, 0.1, 0.125, 0.135, 2.5, 3.5, 1.5,
    12.0, 123.456, -123.456, 1234.5678, -1234.5678, 1234567.891,
    1e14, 1e15, 1e16, 1e17, 1e18, 1e20, 1.5e19, 1.2345678901234567e19,
    12345678901234567.0, 123456789012345678.0,
    1e-4, 1e-5, 1.5e-5, 0.00012345, 0.000123456,
    1e-10, 1.2345e-10, 1e300, -1e300,
    1.7976931348623157e308, 5e-324,
    123456.789, 0.000001, 100.0, 1000.0,
    Math.PI, Math.E
};

string[] doubleFormats =
{
    "", "R", "F", "F0", "F2", "F4", "F15",
    "N", "N0", "N2", "N4",
    "E", "E0", "E2", "E5", "e3",
    "G", "G1", "G3", "G8", "G15", "G17", "g4",
    "P", "P0", "P2", "P5"
};

foreach (double value in doubleValues)
{
    foreach (string format in doubleFormats)
    {
        AddDouble(value, format);
    }
}

double[] specialValues = { double.NaN, double.PositiveInfinity, double.NegativeInfinity };
foreach (double value in specialValues)
{
    foreach (string format in new[] { "", "R", "F2", "N2", "E2", "G3", "P1" })
    {
        AddDouble(value, format);
    }
}

float[] floatValues = { 0.0f, -0.0f, 1.0f, 0.1f, 0.125f, 1.5f, 123.456f, 1e10f, 1e-10f, 3.4028235e38f };
foreach (float value in floatValues)
{
    foreach (string format in new[] { "", "R", "F2", "N2", "E2", "G3", "P1" })
    {
        AddFloat(value, format);
    }
}

// ---- 输出 C++ 头文件 ----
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
output.AppendLine("// 由 tests/NumberFormatOracle.cs 生成，请勿手改。");
output.AppendLine("// 真值来源：.NET 10 Object.ToString(format)（InvariantCulture）。");
output.AppendLine("// 重新生成：dotnet run tests/NumberFormatOracle.cs");
output.AppendLine("#pragma once");
output.AppendLine();
output.AppendLine("namespace ASL::Test");
output.AppendLine("{");
output.AppendLine("    struct NumberFormatCase");
output.AppendLine("    {");
output.AppendLine("        const char* kind;      // \"int32\" / \"int64\" / \"double\" / \"float\"");
output.AppendLine("        const char* value;     // C++ 侧可解析的字面量");
output.AppendLine("        const char* format;    // 空串表示默认格式");
output.AppendLine("        const char* expected;  // 期望输出（UTF-8）");
output.AppendLine("    };");
output.AppendLine();
output.AppendLine("    inline constexpr NumberFormatCase NumberFormatCases[] = {");
foreach (var item in cases)
{
    output.Append("    { ").Append(CLiteral(item.Kind)).Append(", ")
          .Append(CLiteral(item.Value)).Append(", ")
          .Append(CLiteral(item.Format)).Append(", ")
          .Append(CLiteral(item.Expected)).AppendLine(" },");
}
output.AppendLine("    };");
output.AppendLine();
output.AppendLine("}  // namespace ASL::Test");

// 输出到仓库根目录下的 tests/（从仓库根运行本脚本）。
string path = args.Length > 0 ? args[0] : Path.Combine("tests", "NumberFormatVectors.h");
path = Path.GetFullPath(path);
File.WriteAllText(path, output.ToString());
Console.WriteLine($"number format vectors: {cases.Count} cases -> {path}");
