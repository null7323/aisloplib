// 由 tests/MetadataAssemblyOracle.cs 生成，请勿手改。
// 真值来源：System.Reflection 读取 tests/assets/MetadataRichSample.dll。
// 样本字节数：5632
#pragma once

namespace ASL::Test
{
    struct MetadataAssemblyFact
    {
        const char* key;    ///< 事实名
        const char* value;  ///< 期望值
    };

    /// <summary>富样本程序集的字节数（用来确认读到的文件没被换掉）。</summary>
    inline constexpr long MetadataRichSampleSize = 5632L;

    inline constexpr MetadataAssemblyFact MetadataAssemblyFacts[] = {
    { "assembly.name", "MetadataRichSample" },
    { "assembly.version", "1.0.0.0" },
    { "type.Sample.Core.Circle.flags", "00100101" },
    { "type.Sample.Core.Circle.base", "Sample.Core.Shape" },
    { "type.Sample.Core.Circle.interfaces", "" },
    { "type.Sample.Core.Circle.methods", ".ctor,Area" },
    { "type.Sample.Core.Circle.fields", "Radius" },
    { "type.Sample.Core.Circle.properties", "" },
    { "type.Sample.Core.Circle.events", "" },
    { "type.Sample.Core.Circle.nested", "" },
    { "type.Sample.Core.Color.flags", "00000101" },
    { "type.Sample.Core.Color.base", "System.Enum" },
    { "type.Sample.Core.Color.interfaces", "" },
    { "type.Sample.Core.Color.methods", "" },
    { "type.Sample.Core.Color.fields", "Blue,Green,Red,value__" },
    { "type.Sample.Core.Color.properties", "" },
    { "type.Sample.Core.Color.events", "" },
    { "type.Sample.Core.Color.nested", "" },
    { "type.Sample.Core.Container`1.flags", "00100001" },
    { "type.Sample.Core.Container`1.base", "System.Object" },
    { "type.Sample.Core.Container`1.interfaces", "" },
    { "type.Sample.Core.Container`1.methods", ".ctor,Map,get_Items" },
    { "type.Sample.Core.Container`1.fields", "<Items>k__BackingField" },
    { "type.Sample.Core.Container`1.properties", "Items" },
    { "type.Sample.Core.Container`1.events", "" },
    { "type.Sample.Core.Container`1.nested", "Nested" },
    { "type.Sample.Core.Container`1+Nested.flags", "0010010a" },
    { "type.Sample.Core.Container`1+Nested.base", "System.ValueType" },
    { "type.Sample.Core.Container`1+Nested.interfaces", "" },
    { "type.Sample.Core.Container`1+Nested.methods", "" },
    { "type.Sample.Core.Container`1+Nested.fields", "Value" },
    { "type.Sample.Core.Container`1+Nested.properties", "" },
    { "type.Sample.Core.Container`1+Nested.events", "" },
    { "type.Sample.Core.Container`1+Nested.nested", "" },
    { "type.Sample.Core.IShape.flags", "001000a1" },
    { "type.Sample.Core.IShape.base", "" },
    { "type.Sample.Core.IShape.interfaces", "" },
    { "type.Sample.Core.IShape.methods", "Area,get_Name" },
    { "type.Sample.Core.IShape.fields", "" },
    { "type.Sample.Core.IShape.properties", "Name" },
    { "type.Sample.Core.IShape.events", "" },
    { "type.Sample.Core.IShape.nested", "" },
    { "type.Sample.Core.Native.flags", "00100181" },
    { "type.Sample.Core.Native.base", "System.Object" },
    { "type.Sample.Core.Native.interfaces", "" },
    { "type.Sample.Core.Native.methods", ".cctor,GetTickCount" },
    { "type.Sample.Core.Native.fields", "BufferSize,Label" },
    { "type.Sample.Core.Native.properties", "" },
    { "type.Sample.Core.Native.events", "" },
    { "type.Sample.Core.Native.nested", "" },
    { "pinvoke.GetTickCount", "kernel32.dll!GetTickCount" },
    { "type.Sample.Core.Shape.flags", "00100081" },
    { "type.Sample.Core.Shape.base", "System.Object" },
    { "type.Sample.Core.Shape.interfaces", "Sample.Core.IShape" },
    { "type.Sample.Core.Shape.methods", ".ctor,Area,CompareTo,Raise,add_Changed,get_Name,remove_Changed,set_Name" },
    { "type.Sample.Core.Shape.fields", "<Name>k__BackingField,Changed" },
    { "type.Sample.Core.Shape.properties", "Name" },
    { "type.Sample.Core.Shape.events", "Changed" },
    { "type.Sample.Core.Shape.nested", "" },
    { "assembly.typecount", "7" },
    };

}  // namespace ASL::Test

