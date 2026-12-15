// 生成 tests/SetOperationVectors.h —— HashSet<T> / SortedSet<T> 集合运算的 .NET 真值。
//
// 运行：dotnet run tests/SetOperationOracle.cs
//
// 覆盖 .NET 的 10 个集合运算，重点在边界：空集、自运算（a 对 a）、
// 相等集、真子集、不相交。变异类运算输出"运算后的元素列表（升序）"，
// 判定类运算输出 "1" / "0"。

using System;
using System.Collections.Generic;
using System.Globalization;
using System.Linq;
using System.Text;

CultureInfo.CurrentCulture = CultureInfo.InvariantCulture;

var cases = new List<(string Op, string Left, string Right, string Expected)>();

string Join(IEnumerable<int> values) => string.Join(",", values.OrderBy(v => v));

void AddPair(int[] left, int[] right)
{
    var a = new HashSet<int>(left);
    var b = new HashSet<int>(right);
    string leftText = Join(a);
    string rightText = Join(b);

    foreach (string op in new[] { "UnionWith", "IntersectWith", "ExceptWith", "SymmetricExceptWith" })
    {
        var copy = new HashSet<int>(a);
        switch (op)
        {
            case "UnionWith": copy.UnionWith(b); break;
            case "IntersectWith": copy.IntersectWith(b); break;
            case "ExceptWith": copy.ExceptWith(b); break;
            default: copy.SymmetricExceptWith(b); break;
        }
        cases.Add((op, leftText, rightText, Join(copy)));
    }

    foreach (string op in new[] { "IsSubsetOf", "IsProperSubsetOf", "IsSupersetOf",
                                  "IsProperSupersetOf", "Overlaps", "SetEquals" })
    {
        bool value;
        switch (op)
        {
            case "IsSubsetOf": value = a.IsSubsetOf(b); break;
            case "IsProperSubsetOf": value = a.IsProperSubsetOf(b); break;
            case "IsSupersetOf": value = a.IsSupersetOf(b); break;
            case "IsProperSupersetOf": value = a.IsProperSupersetOf(b); break;
            case "Overlaps": value = a.Overlaps(b); break;
            default: value = a.SetEquals(b); break;
        }
        cases.Add((op, leftText, rightText, value ? "1" : "0"));
    }
}

// --- 手工边界 ---
var edges = new (int[] Left, int[] Right)[]
{
    (Array.Empty<int>(), Array.Empty<int>()),
    (Array.Empty<int>(), new[] { 1 }),
    (new[] { 1 }, Array.Empty<int>()),
    (new[] { 1, 2, 3 }, new[] { 1, 2, 3 }),          // 相等
    (new[] { 1, 2 }, new[] { 1, 2, 3 }),             // 真子集
    (new[] { 1, 2, 3 }, new[] { 1, 2 }),             // 真超集
    (new[] { 1, 2 }, new[] { 3, 4 }),                // 不相交
    (new[] { 5 }, new[] { 5 }),                      // 单元素相等
    (new[] { 1, 1, 2, 2, 3 }, new[] { 2, 3, 3, 4 }), // 含重复（构造时去重）
    (new[] { 7, 8, 9 }, new[] { 8 }),
};
foreach (var item in edges)
{
    AddPair(item.Left, item.Right);
}

// --- 自运算（a 对 a） ---
foreach (var set in new[] { Array.Empty<int>(), new[] { 1 }, new[] { 1, 2, 3 } })
{
    var copy = (int[])set.Clone();
    AddPair(copy, copy);
}

// --- 随机 ---
var rng = new Random(20261107);
for (int index = 0; index < 60; ++index)
{
    int[] MakeSet()
    {
        int size = rng.Next(0, 9);
        var values = new List<int>();
        for (int i = 0; i < size; ++i) { values.Add(rng.Next(0, 13)); }
        return values.ToArray();
    }
    AddPair(MakeSet(), MakeSet());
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
output.AppendLine("// 由 tests/SetOperationOracle.cs 生成，请勿手改。");
output.AppendLine("// 真值来源：.NET 10 HashSet<int> 的集合运算。");
output.AppendLine("// 重新生成：dotnet run tests/SetOperationOracle.cs");
output.AppendLine("#pragma once");
output.AppendLine();
output.AppendLine("namespace ASL::Test");
output.AppendLine("{");
output.AppendLine("    struct SetOperationCase");
output.AppendLine("    {");
output.AppendLine("        const char* op;       // 10 个运算之一");
output.AppendLine("        const char* left;     // 逗号分隔的升序元素，空串表示空集");
output.AppendLine("        const char* right;");
output.AppendLine("        const char* expected; // 判定类为 \"1\"/\"0\"；变异类为结果的升序元素列表");
output.AppendLine("    };");
output.AppendLine();
output.AppendLine("    inline constexpr SetOperationCase SetOperationCases[] = {");
foreach (var item in cases)
{
    output.Append("    { ").Append(CLiteral(item.Op)).Append(", ")
          .Append(CLiteral(item.Left)).Append(", ")
          .Append(CLiteral(item.Right)).Append(", ")
          .Append(CLiteral(item.Expected)).AppendLine(" },");
}
output.AppendLine("    };");
output.AppendLine();
output.AppendLine("}  // namespace ASL::Test");

string path = args.Length > 0 ? args[0] : Path.Combine("tests", "SetOperationVectors.h");
path = Path.GetFullPath(path);
File.WriteAllText(path, output.ToString());
Console.WriteLine($"set operation vectors: {cases.Count} cases -> {path}");
