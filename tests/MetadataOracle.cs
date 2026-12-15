// 生成 tests/MetadataVectors.h —— PE / ECMA-335 元数据真值。
//
// 运行：dotnet run tests/MetadataOracle.cs
//
// 输入：tests/assets/MetadataSample.dll（一份真实的 .NET 程序集）。
// 真值来源：System.Reflection.Metadata（.NET 自带的官方实现）。
//
// 输出是 (key, value) 扁平表，C++ 侧生成同构的 key 集合后逐条比对：
//   pe.*       PE 头字段
//   md.*       元数据根与流
//   table.*    各表行数
//   typedef.* / method.* / field.* / typeref.* / assemblyref.*  行内容

using System;
using System.Collections.Generic;
using System.IO;
using System.Reflection.Metadata;
using System.Reflection.Metadata.Ecma335;
using System.Reflection.PortableExecutable;
using System.Text;

var rows = new List<(string Key, string Value)>();

static string Hex(byte[] bytes)
{
    var builder = new StringBuilder(bytes.Length * 2);
    foreach (byte value in bytes)
    {
        builder.Append(value.ToString("x2"));
    }
    return builder.ToString();
}

string path = Path.Combine(Directory.GetCurrentDirectory(), "tests", "assets", "MetadataSample.dll");
byte[] image = File.ReadAllBytes(path);

using var stream = new MemoryStream(image, writable: false);
using var pe = new PEReader(stream);
MetadataReader reader = pe.GetMetadataReader();

// ------------------------------------------------------------------ PE 层
rows.Add(("pe.machine", pe.PEHeaders.CoffHeader.Machine.ToString()));
rows.Add(("pe.sections", pe.PEHeaders.CoffHeader.NumberOfSections.ToString()));
rows.Add(("pe.ispe32plus", pe.PEHeaders.PEHeader?.Magic.ToString() ?? "none"));
rows.Add(("pe.characteristics", ((int)pe.PEHeaders.CoffHeader.Characteristics).ToString()));
rows.Add(("pe.cli", pe.HasMetadata ? "1" : "0"));

// ------------------------------------------------------------------ 元数据根
rows.Add(("md.version", reader.MetadataVersion));

// 手工解析 BSJB，拿到流名与大小（PEReader 不暴露这层）
int metaStart = pe.PEHeaders.MetadataStartOffset;
int versionLength = BitConverter.ToInt32(image, metaStart + 12);
// 版本串之后是 Flags(2) + Streams(2)
int flagsPosition = metaStart + 16 + versionLength;
int streamCount = image[flagsPosition + 2] | (image[flagsPosition + 3] << 8);
int position = flagsPosition + 4;
var streamText = new StringBuilder();
for (int index = 0; index < streamCount; ++index)
{
    int offset = BitConverter.ToInt32(image, position);
    int size = BitConverter.ToInt32(image, position + 4);
    position += 8;
    var name = new StringBuilder();
    while (image[position] != 0)
    {
        name.Append((char)image[position]);
        ++position;
    }
    ++position;
    position = (position + 3) & ~3;
    if (streamText.Length != 0) { streamText.Append(','); }
    streamText.Append(name).Append(':').Append(size);
}
rows.Add(("md.streams", streamText.ToString()));

// ------------------------------------------------------------------ 表行数
string[] tableNames =
{
    "Module", "TypeRef", "TypeDef", "FieldPtr", "Field", "MethodPtr", "MethodDef",
    "ParamPtr", "Param", "InterfaceImpl", "MemberRef", "Constant", "CustomAttribute",
    "FieldMarshal", "DeclSecurity", "ClassLayout", "FieldLayout", "StandAloneSig",
    "EventMap", "EventPtr", "Event", "PropertyMap", "PropertyPtr", "Property",
    "MethodSemantics", "MethodImpl", "ModuleRef", "TypeSpec", "ImplMap", "FieldRVA",
    "EncLog", "EncMap", "Assembly", "AssemblyProcessor", "AssemblyOS", "AssemblyRef",
    "AssemblyRefProcessor", "AssemblyRefOS", "File", "ExportedType", "ManifestResource",
    "NestedClass", "GenericParam", "MethodSpec", "GenericParamConstraint"
};

for (int index = 0; index < tableNames.Length; ++index)
{
    int count = reader.GetTableRowCount((TableIndex)index);
    rows.Add(("table." + tableNames[index], count.ToString()));
}

// ------------------------------------------------------------------ 模块与程序集
ModuleDefinition module = reader.GetModuleDefinition();
rows.Add(("module.name", reader.GetString(module.Name)));
rows.Add(("module.mvid", reader.GetGuid(module.Mvid).ToString("D")));

rows.Add(("assembly.count", reader.GetTableRowCount(TableIndex.Assembly).ToString()));
if (reader.IsAssembly)
{
    AssemblyDefinition assembly = reader.GetAssemblyDefinition();
    rows.Add(("assembly.name", reader.GetString(assembly.Name)));
    rows.Add(("assembly.version", assembly.Version.ToString()));
    rows.Add(("assembly.culture", assembly.Culture.IsNil ? "" : reader.GetString(assembly.Culture)));
}

// ------------------------------------------------------------------ TypeDef
foreach (TypeDefinitionHandle handle in reader.TypeDefinitions)
{
    TypeDefinition type = reader.GetTypeDefinition(handle);
    string ns = reader.GetString(type.Namespace);
    string name = reader.GetString(type.Name);
    int row = MetadataTokens.GetRowNumber(handle);
    rows.Add(("typedef." + row + ".name", ns.Length == 0 ? name : ns + "." + name));
    rows.Add(("typedef." + row + ".flags", ((int)type.Attributes).ToString("x8")));
}

// ------------------------------------------------------------------ MethodDef
foreach (MethodDefinitionHandle handle in reader.MethodDefinitions)
{
    MethodDefinition method = reader.GetMethodDefinition(handle);
    int row = MetadataTokens.GetRowNumber(handle);
    rows.Add(("method." + row + ".name", reader.GetString(method.Name)));
    rows.Add(("method." + row + ".rva", method.RelativeVirtualAddress.ToString()));
    rows.Add(("method." + row + ".flags", ((int)method.Attributes).ToString("x4")));
    rows.Add(("method." + row + ".sig", Hex(reader.GetBlobBytes(method.Signature))));
}

// ------------------------------------------------------------------ Field
foreach (FieldDefinitionHandle handle in reader.FieldDefinitions)
{
    FieldDefinition field = reader.GetFieldDefinition(handle);
    int row = MetadataTokens.GetRowNumber(handle);
    rows.Add(("field." + row + ".name", reader.GetString(field.Name)));
    rows.Add(("field." + row + ".sig", Hex(reader.GetBlobBytes(field.Signature))));
}

// ------------------------------------------------------------------ TypeRef
foreach (TypeReferenceHandle handle in reader.TypeReferences)
{
    TypeReference type = reader.GetTypeReference(handle);
    int row = MetadataTokens.GetRowNumber(handle);
    string ns = reader.GetString(type.Namespace);
    string name = reader.GetString(type.Name);
    rows.Add(("typeref." + row + ".name", ns.Length == 0 ? name : ns + "." + name));
}

// ------------------------------------------------------------------ AssemblyRef
foreach (AssemblyReferenceHandle handle in reader.AssemblyReferences)
{
    AssemblyReference reference = reader.GetAssemblyReference(handle);
    int row = MetadataTokens.GetRowNumber(handle);
    rows.Add(("assemblyref." + row + ".name", reader.GetString(reference.Name)));
    rows.Add(("assemblyref." + row + ".version", reference.Version.ToString()));
}

// ------------------------------------------------------------------ 输出
var output = new StringBuilder();
output.AppendLine("// 由 tests/MetadataOracle.cs 生成，请勿手改。");
output.AppendLine("// 真值来源：System.Reflection.Metadata 读取 tests/assets/MetadataSample.dll。");
output.AppendLine("// 样本文件字节数：" + image.Length);
output.AppendLine("#pragma once");
output.AppendLine();
output.AppendLine("namespace ASL::Test");
output.AppendLine("{");
output.AppendLine("    struct MetadataFact");
output.AppendLine("    {");
output.AppendLine("        const char* key;    ///< 事实名（分组.下标.字段）");
output.AppendLine("        const char* value;  ///< 期望值");
output.AppendLine("    };");
output.AppendLine();
output.AppendLine("    /// <summary>样本程序集的字节数（用于校验读到的文件没被换掉）。</summary>");
output.AppendLine("    inline constexpr long MetadataSampleSize = " + image.Length + "L;");
output.AppendLine();
output.AppendLine("    inline constexpr MetadataFact MetadataFacts[] = {");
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

string target = Path.Combine(Directory.GetCurrentDirectory(), "tests", "MetadataVectors.h");
File.WriteAllText(target, output.ToString());
Console.WriteLine($"metadata facts: {rows.Count} -> {target}");
