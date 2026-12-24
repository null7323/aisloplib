#pragma once

// ============================================================================
//  ASL/Reflection/Metadata/MetadataAssembly.h
//  元数据之上的"程序集视图"（对应 System.Reflection.Metadata 之上的读法便利层）
//
//  分层位置
//  --------------------------------------------------------------------------
//  PeImage         → PE 结构
//  MetadataReader  → 表 + 堆的原始访问（按行列取值）
//  MetadataAssembly→ **本层**：把表之间的关系理清（类型区间、基类名、接口、
//                    属性/事件归属、嵌套类型全名、P/Invoke 目标），
//                    对外只需要"给我类型，给我它的成员"
//
//  典型用法
//  --------------------------------------------------------------------------
//      MetadataAssembly assembly;
//      String error;
//      if (!MetadataAssembly::TryOpen(pe, assembly, error)) { ... }
//      for (SizeType i = 0; i < assembly.TypeCount(); ++i)
//      {
//          const TypeLayout& type = assembly.TypeAt(i);
//          if (assembly.MethodNames(i).Count() > 0) { ... }
//      }
//      SizeType index = 0;
//      if (assembly.TryFindType(StringView("Sample.Core.Circle"), index)) { ... }
//
//  与 .NET 的差异
//  --------------------------------------------------------------------------
//  * 不解签名 blob：方法只给名字与 RID，参数类型/返回类型要调用方自己按
//    ECMA-335 II.23.2 解（MetadataReader::GetBlob 给原始字节）；
//  * 不构造 Type 对象，也不做类型加载——纯读文件，不触发任何 CLR 行为；
//  * <c>&lt;Module&gt;</c> 伪类型不进入类型列表（反射同样不返回它）。
// ============================================================================

#include "../../Core/Types.h"
#include "../../String.h"
#include "../../Collections/List.h"
#include "MetadataReader.h"
#include "PeImage.h"

namespace ASL::Reflection::Metadata
{
    /// <summary>
    /// 接受的 TypeDef 行数上限。真实程序集远小于此（CoreLib 约 3000 个类型），
    /// 设上限是为了让畸形元数据在被展开成 TypeLayout 之前就被挡下。
    /// </summary>
    inline constexpr UInt32 MaxTypeCount = 65535;

    /// <summary>嵌套/TypeRef 引用的最大回溯深度（防止畸形数据里的循环引用）。</summary>
    inline constexpr SizeType MaxNestingDepth = 32;

    /// <summary>一个类型定义（TypeDef 行）的解析结果。</summary>
    struct TypeLayout
    {
        /// <summary>字段 <c>Row</c>：保存所属类型的状态。</summary>
        UInt32 Row = 0;           ///< TypeDef 行号（1 基）
        String Namespace;         ///< 命名空间（嵌套类型为空）
        String Name;              ///< 类型名（泛型带 `n 后缀）
        String FullName;          ///< 全名（嵌套用 '+' 连接，与反射一致）
        /// <summary>字段 <c>Flags</c>：保存所属类型的状态。</summary>
        UInt32 Flags = 0;         ///< TypeAttributes 原始值
        String BaseName;          ///< 基类全名；接口或 &lt;Module&gt; 为空
        /// <summary>字段 <c>FirstMethod</c>：保存所属类型的状态。</summary>
        UInt32 FirstMethod = 0;   ///< 本类型第一个方法 RID
        /// <summary>字段 <c>LastMethod</c>：保存所属类型的状态。</summary>
        UInt32 LastMethod = 0;    ///< 本类型最后一个方法 RID（含）
        /// <summary>字段 <c>FirstField</c>：保存所属类型的状态。</summary>
        UInt32 FirstField = 0;    ///< 本类型第一个字段 RID
        /// <summary>字段 <c>LastField</c>：保存所属类型的状态。</summary>
        UInt32 LastField = 0;     ///< 本类型最后一个字段 RID（含）
        /// <summary>字段 <c>IsNested</c>：保存所属类型的状态。</summary>
        bool IsNested = false;    ///< 是否为嵌套类型
        /// <summary>字段 <c>EnclosingRow</c>：保存所属类型的状态。</summary>
        UInt32 EnclosingRow = 0;  ///< 外层类型行号（非嵌套为 0）
    };

    /// <summary>
    /// 程序集视图：把元数据表之间的关系展开成"类型 → 成员"。
    /// </summary>
    /// <remarks>
    /// 不拥有字节缓冲，寿命受传入的 <c>PeImage</c> 约束。
    /// </remarks>
    class MetadataAssembly
    {
    public:
        /// <summary>提供 <c>MetadataAssembly</c> 相关的功能；具体语义见实现。</summary>
        MetadataAssembly() = default;

        /// <summary>
        /// 打开程序集。
        /// </summary>
        /// <param name="pe">已解析的 PE 映像。</param>
        /// <param name="out">输出：程序集视图（失败时不修改）。</param>
        /// <param name="error">输出：失败原因。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryOpen(const PeImage& pe, MetadataAssembly& out, String& error) noexcept
        {
            MetadataReader reader;
            if (!MetadataReader::TryCreate(pe, reader, error))
            {
                return false;
            }

            // 畸形元数据里 TypeDef 行数可能是个天文数字，先挡住再分配
            if (reader.RowCount(TableKind::TypeDef) > MaxTypeCount)
            {
                error = String("MetadataAssembly: TypeDef table is implausibly large.");
                return false;
            }

            MetadataAssembly result;
            result.reader = reader;
            result.ReadAssemblyIdentity();
            result.BuildTypes();
            out = result;
            return true;
        }

        /// <summary>底层读取器（需要签名 blob 等原始数据时用）。</summary>
        /// <returns>元数据读取器。</returns>
        [[nodiscard]] const MetadataReader& Reader() const noexcept { return reader; }

        /// <summary>程序集名（无 Assembly 表时为空）。</summary>
        /// <returns>名字。</returns>
        [[nodiscard]] const String& Name() const noexcept { return assemblyName; }

        /// <summary>程序集版本（形如 "1.0.0.0"）。</summary>
        /// <returns>版本串。</returns>
        [[nodiscard]] const String& Version() const noexcept { return assemblyVersion; }

        /// <summary>类型个数。</summary>
        /// <returns>不含 &lt;Module&gt; 的类型数。</returns>
        [[nodiscard]] SizeType TypeCount() const noexcept { return types.Count(); }

        /// <summary>按下标取类型。</summary>
        /// <param name="index">下标。</param>
        /// <returns>类型布局。</returns>
        [[nodiscard]] const TypeLayout& TypeAt(SizeType index) const noexcept { return types[index]; }

        /// <summary>
        /// 按全名查找类型。
        /// </summary>
        /// <param name="fullName">"命名空间.类型" 或 "外层+内层"。</param>
        /// <param name="index">输出：类型下标。</param>
        /// <returns>找到时为 true。</returns>
        /// <remarks>
        /// 也接受只给简单名（例如 <c>"Circle"</c>）：此时返回第一个匹配的类型，
        /// 仅在确定没有重名时使用。
        /// </remarks>
        [[nodiscard]] bool TryFindType(StringView fullName, SizeType& index) const
        {
            const SizeType typesCount = types.Count();
            for (SizeType position = 0; position < typesCount; ++position)
            {
                if (types[position].FullName.Equals(fullName))
                {
                    index = position;
                    return true;
                }
            }
            for (SizeType position = 0; position < types.Count(); ++position)
            {
                if (types[position].Name.Equals(fullName))
                {
                    index = position;
                    return true;
                }
            }
            return false;
        }

        /// <summary>类型的方法名（含 .ctor / .cctor）。</summary>
        /// <param name="typeIndex">类型下标。</param>
        /// <returns>方法名列表（按元数据顺序）。</returns>
        [[nodiscard]] Collections::List<String> MethodNames(SizeType typeIndex) const
        {
            Collections::List<String> names;
            if (typeIndex >= types.Count())
            {
                return names;
            }
            const TypeLayout& type = types[typeIndex];
            for (UInt32 row = type.FirstMethod; row <= type.LastMethod; ++row)
            {
                if (row == 0 || row > reader.RowCount(TableKind::MethodDef))
                {
                    continue;
                }
                names.PushBack(reader.GetString(reader.Cell(TableKind::MethodDef, row, 3)));
            }
            return names;
        }

        /// <summary>类型的字段名。</summary>
        /// <param name="typeIndex">类型下标。</param>
        /// <returns>字段名列表。</returns>
        [[nodiscard]] Collections::List<String> FieldNames(SizeType typeIndex) const
        {
            Collections::List<String> names;
            if (typeIndex >= types.Count())
            {
                return names;
            }
            const TypeLayout& type = types[typeIndex];
            for (UInt32 row = type.FirstField; row <= type.LastField; ++row)
            {
                if (row == 0 || row > reader.RowCount(TableKind::Field))
                {
                    continue;
                }
                names.PushBack(reader.GetString(reader.Cell(TableKind::Field, row, 1)));
            }
            return names;
        }

        /// <summary>类型的属性名。</summary>
        /// <param name="typeIndex">类型下标。</param>
        /// <returns>属性名列表。</returns>
        [[nodiscard]] Collections::List<String> PropertyNames(SizeType typeIndex) const
        {
            return CollectMappedNames(typeIndex, TableKind::PropertyMap, 1, TableKind::Property);
        }

        /// <summary>类型的事件名。</summary>
        /// <param name="typeIndex">类型下标。</param>
        /// <returns>事件名列表。</returns>
        [[nodiscard]] Collections::List<String> EventNames(SizeType typeIndex) const
        {
            return CollectMappedNames(typeIndex, TableKind::EventMap, 1, TableKind::Event);
        }

        /// <summary>
        /// 类型**直接声明**的接口全名。
        /// </summary>
        /// <param name="typeIndex">类型下标。</param>
        /// <returns>接口全名列表。</returns>
        /// <remarks>
        /// 只取 InterfaceImpl 里 Class 指向本类型的行——不含基类已实现的接口，
        /// 与 <c>Type.GetInterfaces()</c> 的"含继承"语义不同（那边要做差集）。
        /// </remarks>
        [[nodiscard]] Collections::List<String> InterfaceNames(SizeType typeIndex) const
        {
            Collections::List<String> names;
            if (typeIndex >= types.Count())
            {
                return names;
            }
            const UInt32 typeRow = types[typeIndex].Row;
            const UInt32 rows = reader.RowCount(TableKind::InterfaceImpl);
            for (UInt32 row = 1; row <= rows; ++row)
            {
                if (reader.Cell(TableKind::InterfaceImpl, row, 0) != typeRow)
                {
                    continue;
                }
                TableKind kind = TableKind::Count;
                const UInt32 interfaceRow =
                    reader.DecodeCodedIndex(CodedIndex::TypeDefOrRef,
                                            reader.Cell(TableKind::InterfaceImpl, row, 1), kind);
                String name = BuildTypeName(kind, interfaceRow);
                // TypeSpec（泛型实例化）解不出名字，跳过而不是塞一个空串进去
                if (!name.IsEmpty())
                {
                    names.PushBack(name);
                }
            }
            return names;
        }

        /// <summary>嵌套类型名（简单名，不含外层）。</summary>
        /// <param name="typeIndex">类型下标。</param>
        /// <returns>嵌套类型名列表。</returns>
        [[nodiscard]] Collections::List<String> NestedTypeNames(SizeType typeIndex) const
        {
            Collections::List<String> names;
            if (typeIndex >= types.Count())
            {
                return names;
            }
            const UInt32 typeRow = types[typeIndex].Row;
            const UInt32 rows = reader.RowCount(TableKind::NestedClass);
            for (UInt32 row = 1; row <= rows; ++row)
            {
                if (reader.Cell(TableKind::NestedClass, row, 1) != typeRow)
                {
                    continue;
                }
                const UInt32 nestedRow = reader.Cell(TableKind::NestedClass, row, 0);
                names.PushBack(reader.GetString(reader.Cell(TableKind::TypeDef, nestedRow, 1)));
            }
            return names;
        }

        /// <summary>
        /// 方法是否为 P/Invoke，并给出 "dll!entry" 形式的目标。
        /// </summary>
        /// <param name="methodRow">MethodDef 行号。</param>
        /// <param name="target">输出：目标串。</param>
        /// <returns>是 P/Invoke 时为 true。</returns>
        [[nodiscard]] bool TryGetPInvoke(UInt32 methodRow, String& target) const
        {
            const UInt32 rows = reader.RowCount(TableKind::ImplMap);
            for (UInt32 row = 1; row <= rows; ++row)
            {
                TableKind kind = TableKind::Count;
                const UInt32 forwarded =
                    reader.DecodeCodedIndex(CodedIndex::MemberForwarded,
                                            reader.Cell(TableKind::ImplMap, row, 1), kind);
                if (kind != TableKind::MethodDef || forwarded != methodRow)
                {
                    continue;
                }
                const UInt32 moduleRow = reader.Cell(TableKind::ImplMap, row, 3);
                target = reader.GetString(reader.Cell(TableKind::ModuleRef, moduleRow, 0));
                target.PushBack('!');
                target.Append(reader.GetString(reader.Cell(TableKind::ImplMap, row, 2)));
                return true;
            }
            return false;
        }

        /// <summary>
        /// 把 TypeDefOrRef 编码索引指向的类型渲染成全名。
        /// </summary>
        /// <param name="kind">解码得到的表。</param>
        /// <param name="row">行号。</param>
        /// <returns>全名；TypeSpec 或无效引用返回空串。</returns>
        [[nodiscard]] String BuildTypeName(TableKind kind, UInt32 row) const
        {
            if (row == 0)
            {
                return String();
            }
            if (kind == TableKind::TypeDef)
            {
                return BuildTypeDefFullName(row);
            }
            if (kind == TableKind::TypeRef)
            {
                return BuildTypeRefFullName(row);
            }
            // TypeSpec：泛型实例化之类，签名 blob 里才有真实信息，这里不猜
            return String();
        }

    private:
        /// <summary>读 Assembly 表的标识信息。</summary>
        void ReadAssemblyIdentity()
        {
            if (reader.RowCount(TableKind::Assembly) == 0)
            {
                return;
            }
            assemblyName = reader.GetString(reader.Cell(TableKind::Assembly, 1, 7));
            assemblyVersion = FormatVersion(1);
        }

        /// <summary>把 Assembly / AssemblyRef 的一行渲染成 "a.b.c.d"。</summary>
        /// <param name="row">行号。</param>
        /// <returns>版本串。</returns>
        String FormatVersion(UInt32 row) const
        {
            String text;
            for (UInt8 column = 1; column <= 4; ++column)
            {
                if (column != 1)
                {
                    text.PushBack('.');
                }
                text.Append(String::Format(StringView("{0}"),
                                           reader.Cell(TableKind::Assembly, row, column)));
            }
            return text;
        }

        /// <summary>构建类型列表（跳过 &lt;Module&gt;）。</summary>
        void BuildTypes()
        {
            const UInt32 rows = reader.RowCount(TableKind::TypeDef);
            const UInt32 methodRows = reader.RowCount(TableKind::MethodDef);
            const UInt32 fieldRows = reader.RowCount(TableKind::Field);

            // 一次扫完 NestedClass：enclosingOf[内层行] = 外层行（0 表示不是嵌套类型）。
            // 原来的写法是"每个类型都扫一遍 NestedClass"，在畸形数据上会退化成
            // O(TypeDef × NestedClass)，ASAN 压测直接跑了十几分钟没结束。
            enclosingOf.Resize(rows + 1);
            for (SizeType index = 0; index < enclosingOf.Count(); ++index)
            {
                enclosingOf[index] = 0;
            }
            {
                const UInt32 nestedRows = reader.RowCount(TableKind::NestedClass);
                for (UInt32 nestedRow = 1; nestedRow <= nestedRows; ++nestedRow)
                {
                    const UInt32 inner = reader.Cell(TableKind::NestedClass, nestedRow, 0);
                    if (inner == 0 || inner > rows)
                    {
                        continue;
                    }
                    enclosingOf[inner] = reader.Cell(TableKind::NestedClass, nestedRow, 1);
                }
            }

            types.Reserve(rows);
            for (UInt32 row = 1; row <= rows; ++row)
            {
                const String name = reader.GetString(reader.Cell(TableKind::TypeDef, row, 1));
                if (name.Equals(StringView("<Module>")))
                {
                    continue;
                }

                TypeLayout type;
                type.Row = row;
                type.Name = name;
                type.Namespace = reader.GetString(reader.Cell(TableKind::TypeDef, row, 2));
                type.FullName = BuildTypeDefFullName(row);
                type.Flags = reader.Cell(TableKind::TypeDef, row, 0);

                TableKind baseKind = TableKind::Count;
                const UInt32 baseRow =
                    reader.DecodeCodedIndex(CodedIndex::TypeDefOrRef,
                                            reader.Cell(TableKind::TypeDef, row, 3), baseKind);
                type.BaseName = BuildTypeName(baseKind, baseRow);

                // MethodList / FieldList 是"下一个类型"的起始，最后一个用总数 + 1 收口
                type.FirstMethod = reader.Cell(TableKind::TypeDef, row, 5);
                type.FirstField = reader.Cell(TableKind::TypeDef, row, 4);

                const UInt32 nextMethodFirst =
                    (row < rows) ? reader.Cell(TableKind::TypeDef, row + 1, 5) : methodRows + 1;
                const UInt32 nextFieldFirst =
                    (row < rows) ? reader.Cell(TableKind::TypeDef, row + 1, 4) : fieldRows + 1;

                type.LastMethod = (nextMethodFirst > type.FirstMethod) ? nextMethodFirst - 1
                                                                       : type.FirstMethod - 1;
                type.LastField = (nextFieldFirst > type.FirstField) ? nextFieldFirst - 1
                                                                   : type.FirstField - 1;

                if (row < enclosingOf.Count() && enclosingOf[row] != 0)
                {
                    type.IsNested = true;
                    type.EnclosingRow = enclosingOf[row];
                }

                types.PushBack(type);
            }
        }

        /// <summary>TypeDef 全名（嵌套用 '+' 连接）。</summary>
        /// <param name="row">行号。</param>
        /// <returns>全名。</returns>
        String BuildTypeDefFullName(UInt32 row) const
        {
            const UInt32 total = reader.RowCount(TableKind::TypeDef);
            if (row == 0 || row > total)
            {
                return String();
            }

            // 顺着 enclosingOf 往上走到根，最多 MaxNestingDepth 层（畸形数据可能成环）
            UInt32 chain[MaxNestingDepth];
            SizeType depth = 0;
            UInt32 current = row;
            while (depth < MaxNestingDepth)
            {
                const UInt32 enclosing =
                    (current < enclosingOf.Count()) ? enclosingOf[current] : 0;
                if (enclosing == 0 || enclosing > total || enclosing == current)
                {
                    break;
                }
                chain[depth] = current;
                ++depth;
                current = enclosing;
            }

            String full = BuildSimpleTypeName(current);
            for (SizeType index = depth; index > 0; --index)
            {
                full.PushBack('+');
                full.Append(reader.GetString(reader.Cell(TableKind::TypeDef, chain[index - 1], 1)));
            }
            return full;
        }

        /// <summary>TypeDef 的"命名空间.名字"（不含嵌套外层）。</summary>
        /// <param name="row">行号。</param>
        /// <returns>简单全名。</returns>
        String BuildSimpleTypeName(UInt32 row) const
        {
            const String name = reader.GetString(reader.Cell(TableKind::TypeDef, row, 1));
            const String ns = reader.GetString(reader.Cell(TableKind::TypeDef, row, 2));
            if (ns.IsEmpty())
            {
                return name;
            }
            String full = ns;
            full.PushBack('.');
            full.Append(name);
            return full;
        }

        /// <summary>TypeRef 全名（可带外层 TypeRef）。</summary>
        /// <param name="row">行号。</param>
        /// <returns>全名。</returns>
        String BuildTypeRefFullName(UInt32 row) const
        {
            const UInt32 total = reader.RowCount(TableKind::TypeRef);
            if (row == 0 || row > total)
            {
                return String();
            }

            // 收集外层链（同样有深度上限，畸形数据可能自引用）
            UInt32 chain[MaxNestingDepth];
            SizeType depth = 0;
            UInt32 current = row;
            while (depth < MaxNestingDepth)
            {
                TableKind scopeKind = TableKind::Count;
                const UInt32 scopeRow =
                    reader.DecodeCodedIndex(CodedIndex::ResolutionScope,
                                            reader.Cell(TableKind::TypeRef, current, 0), scopeKind);
                if (scopeKind != TableKind::TypeRef || scopeRow == 0 || scopeRow > total ||
                    scopeRow == current)
                {
                    break;
                }
                chain[depth] = current;
                ++depth;
                current = scopeRow;
            }

            const String rootName = reader.GetString(reader.Cell(TableKind::TypeRef, current, 1));
            const String rootNamespace = reader.GetString(reader.Cell(TableKind::TypeRef, current, 2));
            String full;
            if (!rootNamespace.IsEmpty())
            {
                full = rootNamespace;
                full.PushBack('.');
            }
            full.Append(rootName);
            for (SizeType index = depth; index > 0; --index)
            {
                full.PushBack('+');
                full.Append(reader.GetString(reader.Cell(TableKind::TypeRef, chain[index - 1], 1)));
            }
            return full;
        }

        /// <summary>
        /// 从 PropertyMap / EventMap 取某类型名下的名称列表。
        /// </summary>
        /// <param name="typeIndex">类型下标。</param>
        /// <param name="mapTable">映射表（PropertyMap / EventMap）。</param>
        /// <param name="nameColumn">目标表的名称列。</param>
        /// <param name="targetTable">目标表。</param>
        /// <returns>名称列表。</returns>
        Collections::List<String> CollectMappedNames(SizeType typeIndex, TableKind mapTable,
                                                     UInt8 nameColumn,
                                                     TableKind targetTable) const
        {
            Collections::List<String> names;
            if (typeIndex >= types.Count())
            {
                return names;
            }
            const UInt32 typeRow = types[typeIndex].Row;
            const UInt32 mapRows = reader.RowCount(mapTable);
            const UInt32 targetRows = reader.RowCount(targetTable);

            for (UInt32 row = 1; row <= mapRows; ++row)
            {
                if (reader.Cell(mapTable, row, 0) != typeRow)
                {
                    continue;
                }
                const UInt32 first = reader.Cell(mapTable, row, 1);
                UInt32 last = targetRows;
                if (row < mapRows)
                {
                    const UInt32 next = reader.Cell(mapTable, row + 1, 1);
                    if (next > 0)
                    {
                        last = next - 1;
                    }
                }
                for (UInt32 target = first; target <= last && target <= targetRows; ++target)
                {
                    names.PushBack(reader.GetString(reader.Cell(targetTable, target, nameColumn)));
                }
                break;   // 一个类型最多一个映射行
            }
            return names;
        }

        MetadataReader reader;            ///< 底层表读取器
        Collections::List<TypeLayout> types;  ///< 类型列表（不含 <Module>）
        Collections::List<UInt32> enclosingOf; ///< 下标 = TypeDef 行，值 = 外层行（0 为非嵌套）
        String assemblyName;              ///< 程序集名
        String assemblyVersion;           ///< 程序集版本
    };
}  // namespace ASL::Reflection::Metadata
