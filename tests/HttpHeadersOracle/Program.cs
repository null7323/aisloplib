// ============================================================================
//  tests/HttpHeadersOracle/Program.cs
//  ASL 的 System.Net.Http.Headers 强类型头部值外部预言机（需要 .NET 10 SDK）
//
//  用法（项目根目录）::
//      dotnet run --project tests/HttpHeadersOracle
//
//  自举式工作流
//  --------------------------------------------------------------------------
//  1. 读取 tests/HttpHeadersVectors.h 里已固化的每条向量的 (kind, input)；
//  2. 用**真实 .NET 10** 的 System.Net.Http.Headers 重新 Parse，得到
//     valid（是否抛 FormatException）与逐字段 summary；
//  3. 把结果写回 tests/HttpHeadersVectors.h。
//
//  这样做的好处：快照本身就是输入清单，无需另存一份；在有 .NET SDK 的
//  机器上可以随时重生成并反向校验快照，没有 .NET SDK 的机器仍可用
//  tests/NetworkApiOracle.py + 固化快照做完整比对。
//
//  summary 字段顺序（用 '|' 分隔，列表内部用 '~' 分隔）见
//  tests/NetworkApiOracle.py 中的 Describe* 函数，两边必须严格一致。
// ============================================================================

using System.Globalization;
using System.Net.Http.Headers;
using System.Text;
using System.Text.RegularExpressions;

internal static class Program
{
    private static readonly string Root = Path.GetFullPath(
        Path.Combine(AppContext.BaseDirectory, "..", "..", "..", "..", ".."));
    private static readonly string Snapshot = Path.Combine(Root, "tests", "HttpHeadersVectors.h");

    private static string S(string? s) => s ?? "";
    private static string B(bool b) => b ? "1" : "0";
    private static string N(long? n) => n.HasValue ? n.Value.ToString(CultureInfo.InvariantCulture) : "";
    private static string TS(TimeSpan? t) => t.HasValue
        ? ((long)t.Value.TotalSeconds).ToString(CultureInfo.InvariantCulture) : "";

    private static string Params(IEnumerable<NameValueHeaderValue> ps) =>
        string.Join("~", ps.Select(p => p.Name + "=" + S(p.Value)));
    private static string Ticks(IEnumerable<string> xs) => string.Join("~", xs);

    private static string QText(MediaTypeWithQualityHeaderValue v)
    {
        if (!v.Quality.HasValue) return "";
        foreach (var p in v.Parameters) if (p.Name == "q") return S(p.Value);
        return "";
    }

    /// <summary>把 C++ 字符串字面量解码回 .NET string（含 \NNN 八进制字节）</summary>
    private static string DecodeCppLiteral(string literal)
    {
        var bytes = new List<byte>();
        for (int i = 0; i < literal.Length; ++i)
        {
            char c = literal[i];
            if (c != '\\') { bytes.AddRange(Encoding.UTF8.GetBytes(literal[i].ToString())); continue; }
            ++i;
            if (i >= literal.Length) break;
            char e = literal[i];
            if (e >= '0' && e <= '7')
            {
                int value = 0, digits = 0;
                while (i < literal.Length && literal[i] >= '0' && literal[i] <= '7' && digits < 3)
                {
                    value = value * 8 + (literal[i] - '0');
                    ++i; ++digits;
                }
                --i;
                bytes.Add((byte)value);
            }
            else
            {
                switch (e)
                {
                    case 'r': bytes.Add((byte)'\r'); break;
                    case 'n': bytes.Add((byte)'\n'); break;
                    case 't': bytes.Add((byte)'\t'); break;
                    default: bytes.Add((byte)e); break;   // \" \\ 等
                }
            }
        }
        return Encoding.UTF8.GetString(bytes.ToArray());
    }

    /// <summary>UTF-8 字节 -> C++ 字符串字面量（非 ASCII 用固定 3 位八进制）</summary>
    private static string Esc(string s)
    {
        var b = new StringBuilder();
        foreach (byte c in Encoding.UTF8.GetBytes(s))
        {
            if (c == (byte)'\\') b.Append("\\\\");
            else if (c == (byte)'"') b.Append("\\\"");
            else if (c == (byte)'\r') b.Append("\\r");
            else if (c == (byte)'\n') b.Append("\\n");
            else if (c == (byte)'\t') b.Append("\\t");
            else if (c < 32 || c > 126) b.Append('\\').Append(Convert.ToString(c, 8).PadLeft(3, '0'));
            else b.Append((char)c);
        }
        return b.ToString();
    }

    private static (bool valid, string summary) Evaluate(int kind, string input)
    {
        try
        {
            switch (kind)
            {
                case 0:
                {
                    var v = NameValueHeaderValue.Parse(input);
                    return (true, $"{S(v.Name)}|{S(v.Value)}|{v}");
                }
                case 1:
                {
                    var v = MediaTypeHeaderValue.Parse(input);
                    return (true, $"{S(v.MediaType)}|{S(v.CharSet)}|{Params(v.Parameters)}|{v}");
                }
                case 2:
                {
                    var v = MediaTypeWithQualityHeaderValue.Parse(input);
                    return (true, $"{S(v.MediaType)}|{QText(v)}|{v}");
                }
                case 3:
                {
                    var v = ContentRangeHeaderValue.Parse(input);
                    return (true, $"{S(v.Unit)}|{N(v.From)}|{N(v.To)}|{N(v.Length)}|{B(v.HasRange)}|{B(v.HasLength)}|{v}");
                }
                case 4:
                {
                    var v = RangeHeaderValue.Parse(input);
                    return (true, $"{S(v.Unit)}|{Ticks(v.Ranges.Select(r => r.ToString()))}|{v}");
                }
                case 5:
                {
                    var v = AuthenticationHeaderValue.Parse(input);
                    return (true, $"{S(v.Scheme)}|{S(v.Parameter)}|{v}");
                }
                case 6:
                {
                    var v = ContentDispositionHeaderValue.Parse(input);
                    return (true, $"{S(v.DispositionType)}|{S(v.Name)}|{S(v.FileName)}|{S(v.FileNameStar)}|{N(v.Size)}|{Params(v.Parameters)}|{v}");
                }
                case 7:
                {
                    var v = EntityTagHeaderValue.Parse(input);
                    return (true, $"{S(v.Tag)}|{B(v.IsWeak)}|{v}");
                }
                default:
                {
                    var v = CacheControlHeaderValue.Parse(input);
                    return (true, $"{B(v.NoStore)}|{B(v.NoTransform)}|{B(v.OnlyIfCached)}|{B(v.Public)}|{B(v.MustRevalidate)}|{B(v.ProxyRevalidate)}|{B(v.NoCache)}|{B(v.MaxStale)}|{B(v.Private)}|{TS(v.MaxAge)}|{TS(v.SharedMaxAge)}|{TS(v.MaxStaleLimit)}|{TS(v.MinFresh)}|{Ticks(v.NoCacheHeaders)}|{Ticks(v.PrivateHeaders)}|{Params(v.Extensions)}|{v}");
                }
            }
        }
        catch (FormatException) { return (false, ""); }
        catch (ArgumentException) { return (false, ""); }
    }

    private static int Main()
    {
        if (!File.Exists(Snapshot))
        {
            Console.Error.WriteLine($"snapshot not found: {Snapshot}");
            return 2;
        }

        string[] lines = File.ReadAllLines(Snapshot);
        var rowRegex = new Regex(@"^\s*\{ (\d+), ""((?:[^""\\]|\\.)*)"", \d+, ""(?:[^""\\]|\\.)*"" \},");
        var inputs = new List<(int kind, string input)>();
        foreach (string line in lines)
        {
            Match m = rowRegex.Match(line);
            if (m.Success) inputs.Add((int.Parse(m.Groups[1].Value), DecodeCppLiteral(m.Groups[2].Value)));
        }
        if (inputs.Count == 0)
        {
            Console.Error.WriteLine("no vectors found in snapshot");
            return 2;
        }

        var output = new StringBuilder();
        output.AppendLine("#pragma once");
        output.AppendLine();
        output.AppendLine("// ============================================================================");
        output.AppendLine("//  tests/HttpHeadersVectors.h");
        output.AppendLine("//  .NET 10 System.Net.Http.Headers 生成的权威行为向量（固化快照）");
        output.AppendLine("//");
        output.AppendLine("//  由 tests/HttpHeadersOracle 重新生成：dotnet run --project tests/HttpHeadersOracle");
        output.AppendLine("//  固化在此是为了让 NetworkApiOracle.py 在没有 .NET SDK 的机器上也能复现。");
        output.AppendLine("//");
        output.AppendLine("//  每条向量 = (类型编号, 输入, .NET 是否解析成功, 逐字段摘要串)。");
        output.AppendLine("//  摘要串字段含义见 tests/NetworkApiOracle.py 的 Describe* 函数。");
        output.AppendLine($"//  共 {inputs.Count} 条。");
        output.AppendLine("// ============================================================================");
        output.AppendLine();
        output.AppendLine("#include \"../ASL/Net/Http/Headers.h\"");
        output.AppendLine();
        output.AppendLine("struct Vector { int kind; const char* input; int valid; const char* summary; };");
        output.AppendLine("static const Vector kVectors[] = {");
        int invalid = 0;
        foreach (var (kind, input) in inputs)
        {
            var (valid, summary) = Evaluate(kind, input);
            if (!valid) ++invalid;
            output.AppendLine($"    {{ {kind}, \"{Esc(input)}\", {(valid ? 1 : 0)}, \"{Esc(summary)}\" }},");
        }
        output.AppendLine("};");
        File.WriteAllText(Snapshot, output.ToString());

        Console.WriteLine($"regenerated {inputs.Count} vectors ({invalid} invalid) -> {Snapshot}");
        return 0;
    }
}
