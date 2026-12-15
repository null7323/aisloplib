// 生成 tests/MetadataAssemblyVectors.h —— 元数据便利层的真值。
//
// 运行：dotnet run tests/MetadataAssemblyOracle.cs
//
// 输入：tests/assets/MetadataRichSample.dll（由 tests/MetadataSample 项目生成）
//   dotnet build tests/MetadataSample -c Release
//
// 真值来源：System.Reflection 的反射（与 C++ 侧读 ECMA-335 表是两条独立路径）。
//
// 只比较**集合**，不比较顺序（反射与元数据的枚举顺序不保证一致）：
//   type.<全名>.flags / .base / .interfaces / .methods / .fields / .properties / .events / .nested
//   pinvoke.<方法名>

using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Text;

// 反射读取在裁剪分析下会报 IL2075；本文件只在开发机上跑，不参与发布
#pragma warning disable IL2026
#pragma warning disable IL2075

var rows = new List<(string Key, string Value)>();

void Add(string key, string value) => rows.Add((key, value));

string Join(IEnumerable<string> items) =>
    string.Join(",", items.OrderBy(text => text, StringComparer.Ordinal));

string path = Path.Combine(Directory.GetCurrentDirectory(), "tests", "assets", "MetadataRichSample.dll");
Assembly assembly = Assembly.LoadFrom(path);
AssemblyName name = assembly.GetName();
Add("assembly.name", name.Name ?? "");
Add("assembly.version", name.Version?.ToString() ?? "");

const BindingFlags Declared = BindingFlags.DeclaredOnly | BindingFlags.Public |
                             BindingFlags.NonPublic | BindingFlags.Instance | BindingFlags.Static;

int typeCount = 0;
foreach (Type type in assembly.GetTypes().OrderBy(t => t.FullName, StringComparer.Ordinal))
{
    ++typeCount;
    string full = type.FullName ?? type.Name;
    string prefix = "type." + full + ".";

    Add(prefix + "flags", ((int)type.Attributes).ToString("x8"));
    Add(prefix + "base", type.BaseType?.FullName ?? "");

    // 只留"直接声明"的接口：GetInterfaces 会把基类已实现的也带出来，
    // 而元数据的 InterfaceImpl 只记当前类型自己的那一份
    IEnumerable<Type> directInterfaces = type.GetInterfaces();
    if (type.BaseType != null)
    {
        directInterfaces = directInterfaces.Except(type.BaseType.GetInterfaces());
    }
    // 泛型接口实例（IComparable<Shape>）在元数据里是 TypeSpec + 签名 blob，
    // C++ 侧这一层不解签名，所以只对账非泛型接口
    directInterfaces = directInterfaces.Where(i => !i.IsGenericType);
    Add(prefix + "interfaces", Join(directInterfaces.Select(i => i.FullName ?? i.Name)));

    // GetMethods 不含构造函数，但元数据的 MethodDef 把 .ctor / .cctor 也算在内
    Add(prefix + "methods", Join(type.GetMethods(Declared).Select(m => m.Name)
                                     .Concat(type.GetConstructors(Declared).Select(c => c.Name))));
    Add(prefix + "fields", Join(type.GetFields(Declared).Select(f => f.Name)));
    Add(prefix + "properties", Join(type.GetProperties(Declared).Select(p => p.Name)));
    Add(prefix + "events", Join(type.GetEvents(Declared).Select(e => e.Name)));
    Add(prefix + "nested", Join(type.GetNestedTypes(BindingFlags.Public | BindingFlags.NonPublic)
                                    .Select(n => n.Name)));

    foreach (MethodInfo method in type.GetMethods(Declared))
    {
        var import = method.GetCustomAttribute<DllImportAttribute>();
        if (import == null) { continue; }
        string entry = string.IsNullOrEmpty(import.EntryPoint) ? method.Name : import.EntryPoint;
        Add("pinvoke." + method.Name, import.Value + "!" + entry);
    }
}

Add("assembly.typecount", typeCount.ToString());

// ------------------------------------------------------------------ 输出
var output = new StringBuilder();
output.AppendLine("// 由 tests/MetadataAssemblyOracle.cs 生成，请勿手改。");
output.AppendLine("// 真值来源：System.Reflection 读取 tests/assets/MetadataRichSample.dll。");
output.AppendLine("// 样本字节数：" + new FileInfo(path).Length);
output.AppendLine("#pragma once");
output.AppendLine();
output.AppendLine("namespace ASL::Test");
output.AppendLine("{");
output.AppendLine("    struct MetadataAssemblyFact");
output.AppendLine("    {");
output.AppendLine("        const char* key;    ///< 事实名");
output.AppendLine("        const char* value;  ///< 期望值");
output.AppendLine("    };");
output.AppendLine();
output.AppendLine("    /// <summary>富样本程序集的字节数（用来确认读到的文件没被换掉）。</summary>");
output.AppendLine("    inline constexpr long MetadataRichSampleSize = " + new FileInfo(path).Length + "L;");
output.AppendLine();
output.AppendLine("    inline constexpr MetadataAssemblyFact MetadataAssemblyFacts[] = {");
foreach (var item in rows)
{
    string key = item.Key.Replace("\\", "\\\\").Replace("\"", "\\\"");
    string value = item.Value.Replace("\\", "\\\\").Replace("\"", "\\\"");
    output.Append("    { \"").Append(key).Append("\", \"").Append(value).AppendLine("\" },");
}
output.AppendLine("    };");
output.AppendLine();
output.AppendLine("}  // namespace ASL::Test");
output.AppendLine();

string target = Path.Combine(Directory.GetCurrentDirectory(), "tests", "MetadataAssemblyVectors.h");
File.WriteAllText(target, output.ToString());
Console.WriteLine($"assembly facts: {rows.Count} ({typeCount} types) -> {target}");
