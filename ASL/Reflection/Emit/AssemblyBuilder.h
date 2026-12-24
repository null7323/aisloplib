#pragma once

// ============================================================================
//  ASL/Reflection/Emit/AssemblyBuilder.h
//  程序集构造 —— 对应 System.Reflection.Emit 的
//  AssemblyBuilder / ModuleBuilder / TypeBuilder / MethodBuilder / FieldBuilder
//
//  这个实现做什么
//  --------------------------------------------------------------------------
//  * 用对象模型描述程序集：程序集名/版本、模块、类型（基类、字段、方法、
//    构造函数的可见性与修饰符）、方法体（ILGenerator 产出的 IL 字节）
//  * 输出 ECMA-335 的 **ILAsm 文本**（.assembly / .class / .method /
//    .maxstack / IL_xxxx 指令），可以直接交给 ilasm 汇编成 PE
//
//  这个实现不做什么（以及为什么）
//  --------------------------------------------------------------------------
//  * 不直接写 PE 二进制。ECMA-335 的 PE 需要 DOS/PE 头、节表、CLI 头、
//    #~ 元数据流（约 20 张表 + 4 个堆）、方法体的 tiny/fat 头与重定位，
//    任何一处偏移错误都只会得到"加载时才报错"的坏文件；而本库运行在
//    C++ 进程里，没有 CLR 可加载它，无法端到端验证。把 IL 交给 ilasm
//    才是可靠路径——这也是 Roslyn 之前 Mono/Unity 生态的常见做法。
//  * 没有泛型、特性（CustomAttribute）、嵌套类型、属性/事件表。
//  * 没有异常处理块（见 ILGenerator 的说明）。
//
//  用法
//  --------------------------------------------------------------------------
//      AssemblyBuilder assembly("Demo", 1, 0, 0, 0);
//      ModuleBuilder& module = assembly.DefineDynamicModule("Demo.dll");
//      TypeBuilder& type = module.DefineType("Demo.Calculator", "System.Object");
//      MethodBuilder& method = type.DefineMethod("Add", "int32", false);
//      method.DefineParameter("a", "int32");
//      method.DefineParameter("b", "int32");
//      method.GetILGenerator().Emit(...);
//      String il = assembly.ToIlAsm();
// ============================================================================

#include "../../Core/Types.h"
#include "../../Runtime/Exceptions.h"
#include "../../String.h"
#include "../../Collections/List.h"
#include "ILGenerator.h"
#include "../../Runtime/Convert.h"
#include "../../IO/File.h"

namespace ASL::Reflection::Emit
{
    // ========================================================================
    //  FieldBuilder
    // ========================================================================
    /// <summary>类型 <c>FieldBuilder</c>：职责与用法见下列公开成员。</summary>
    class FieldBuilder
    {
    public:
        /// <summary>
        /// 描述一个待生成的字段：字段名、字段类型的 ILAsm 文本、static / initonly 修饰。
        /// 只保存描述，不接触任何 IL 字节；真正输出发生在 <c>AssemblyBuilder::ToIlAsm</c> 遍历类型成员时。
        /// </summary>
        /// <param name="name">字段名，原样写入 <c>.field &lt;类型&gt; &lt;名字&gt;</c>，本类不校验其合法性。</param>
        /// <param name="typeName">字段类型的 ILAsm 文本，如 <c>int32</c>、<c>string</c>、<c>class Demo.Person</c>；不做类型解析或补全。</param>
        /// <param name="isStatic">true 生成静态字段（<c>static</c>），false 生成实例字段。</param>
        /// <param name="isInitOnly">true 追加 <c>initonly</c> 修饰，语义近似 C# 的 readonly 字段。</param>
        FieldBuilder(String name, String typeName, bool isStatic, bool isInitOnly)
            : fieldName(std::move(name))
            , fieldType(std::move(typeName))
            , staticField(isStatic)
            , initOnly(isInitOnly)
        {}

        /// <summary>字段名。</summary>
        /// <returns>构造时传入名字的常量引用，不复制、不做规范化。</returns>
        [[nodiscard]] const String& Name() const noexcept { return fieldName; }
        /// <summary>字段类型的 ILAsm 文本。</summary>
        /// <returns>与构造参数 <c>typeName</c> 完全一致的字符串引用，可能是空串（本类不校验）。</returns>
        [[nodiscard]] const String& FieldType() const noexcept { return fieldType; }
        /// <summary>是否为静态字段。</summary>
        /// <returns>构造时 <c>isStatic</c> 的原值；未指定时为 false（实例字段）。</returns>
        [[nodiscard]] bool IsStatic() const noexcept { return staticField; }
        /// <summary>是否为只读字段。</summary>
        /// <returns>构造时 <c>isInitOnly</c> 的原值；未指定时为 false（可写）。</returns>
        [[nodiscard]] bool IsInitOnly() const noexcept { return initOnly; }

        /// <summary>字段可见性。</summary>
        /// <returns>true 输出 <c>public</c>，false 输出 <c>private</c>；默认 true。</returns>
        [[nodiscard]] bool IsPublic() const noexcept { return isPublic; }
        /// <summary>设置字段可见性；只影响之后调用 <c>ToIlAsm()</c> 的结果，已生成的文本不会回改。</summary>
        /// <param name="value">true 为 public，false 为 private（IL 只有这两种字段可见性）。</param>
        void SetPublic(bool value) noexcept { isPublic = value; }

    private:
        /// <summary>字段名，由构造函数写入，之后不再变化。</summary>
        String fieldName;
        /// <summary>字段类型的 ILAsm 文本，由构造函数写入。</summary>
        String fieldType;
        /// <summary>static 修饰；false 表示实例字段。</summary>
        bool staticField = false;
        /// <summary>initonly 修饰；false 表示可写字段。</summary>
        bool initOnly = false;
        /// <summary>可见性缓存；true（默认）时输出 <c>public</c>。</summary>
        bool isPublic = true;
    };

    // ========================================================================
    //  ParameterBuilder
    // ========================================================================
    /// <summary>类型 <c>ParameterBuilder</c>：职责与用法见下列公开成员。</summary>
    class ParameterBuilder
    {
    public:
        /// <summary>
        /// 登记方法的一个参数：参数名与参数类型的 ILAsm 文本。
        /// 类型只用于拼方法签名，参数名只用于 <c>.param</c> 声明；两者都不做语义校验。
        /// </summary>
        /// <param name="name">参数名，写入方法签名对应的 <c>.param</c> 声明；空串表示匿名参数。</param>
        /// <param name="typeName">参数类型的 ILAsm 文本（如 <c>int32</c>、<c>string[]</c>），原样拼进签名。</param>
        ParameterBuilder(String name, String typeName)
            : parameterName(std::move(name))
            , parameterType(std::move(typeName))
        {}

        /// <summary>参数名。</summary>
        /// <returns>构造时传入名字的常量引用，可能为空串。</returns>
        [[nodiscard]] const String& Name() const noexcept { return parameterName; }
        /// <summary>参数类型的 ILAsm 文本。</summary>
        /// <returns>构造时传入类型文本的常量引用，未做规范化。</returns>
        [[nodiscard]] const String& ParameterType() const noexcept { return parameterType; }

    private:
        /// <summary>参数名。</summary>
        String parameterName;
        /// <summary>参数类型的 ILAsm 文本。</summary>
        String parameterType;
    };

    // ========================================================================
    //  MethodBuilder
    // ========================================================================
    /// <summary>类型 <c>MethodBuilder</c>：职责与用法见下列公开成员。</summary>
    class MethodBuilder
    {
    public:
        /// <summary>
        /// 创建一个方法描述：方法名、返回类型的 ILAsm 文本、是否 static。
        /// 构造时立即按默认策略生成修饰符串（public + hidebysig + instance/static），
        /// 之后每次 SetXxx 都会整体重建该串，顺序由 RebuildAttributes 固定，调用方无需关心。
        /// </summary>
        /// <param name="name">方法名，作为 <c>.method</c> 后的标识符输出；构造器也通过此参数传 <c>.ctor</c> / <c>.cctor</c>。</param>
        /// <param name="returnType">返回类型的 ILAsm 文本，无返回值写 <c>void</c>；不做类型校验。</param>
        /// <param name="isStatic">true 生成 <c>static</c> 方法，false 生成 <c>instance</c> 方法。</param>
        MethodBuilder(String name, String returnType, bool isStatic)
            : methodName(std::move(name))
            , returnTypeName(std::move(returnType))
            , staticMethod(isStatic)
        {
            RebuildAttributes();
        }

        /// <summary>方法名。</summary>
        /// <returns>构造时传入名字的常量引用，构造器名为 <c>.ctor</c> / <c>.cctor</c>。</returns>
        [[nodiscard]] const String& Name() const noexcept { return methodName; }
        /// <summary>返回类型的 ILAsm 文本。</summary>
        /// <returns>构造时传入的返回类型文本；无返回值时为 <c>void</c>。</returns>
        [[nodiscard]] const String& ReturnType() const noexcept { return returnTypeName; }
        /// <summary>是否为静态方法。</summary>
        /// <returns>构造时 <c>isStatic</c> 的原值；false 表示实例方法（输出 <c>instance</c>）。</returns>
        [[nodiscard]] bool IsStatic() const noexcept { return staticMethod; }

        /// <summary>设置可见性（public / private）并立即重建修饰符串。</summary>
        /// <param name="value">true 输出 <c>public</c>，false 输出 <c>private</c>；默认 true。</param>
        void SetPublic(bool value) noexcept
        {
            isPublic = value;
            RebuildAttributes();
        }
        /// <summary>设置 virtual 修饰，用于可被子类重写的方法。</summary>
        /// <param name="value">true 追加 <c>virtual</c>；false 时实例方法回到 <c>instance</c>。对静态方法无效——静态方法恒输出 <c>static</c>。</param>
        void SetVirtual(bool value) noexcept
        {
            isVirtual = value;
            RebuildAttributes();
        }
        /// <summary>设置 hidebysig：按签名（而非仅按名字）隐藏基类同名方法，C# 编译器默认开启。</summary>
        /// <param name="value">true（默认）输出 <c>hidebysig</c>；false 表示按名字隐藏，仅用于兼容旧编译器产物。</param>
        void SetHideBySig(bool value) noexcept
        {
            hideBySig = value;
            RebuildAttributes();
        }
        /// <summary>设置 specialname：标记编译器生成、源码里不可直接书写的成员（构造器、属性访问器、运算符重载）。</summary>
        /// <param name="value">true 追加 <c>specialname</c>；默认 false。DefineConstructor 会自动置 true。</param>
        void SetSpecialName(bool value) noexcept
        {
            specialName = value;
            RebuildAttributes();
        }

        /// <summary>当前修饰符串，形如 <c>public hidebysig instance </c>（注意末尾保留一个空格）。</summary>
        /// <returns>内部缓存字符串的常量引用；每次 SetXxx 都会重写内容，引用本身仍有效。</returns>
        /// <remarks>写出端会先裁掉尾部空格再拼 <c>.method</c> 与签名，因此这里不需要为格式额外处理。</remarks>
        [[nodiscard]] const String& Attributes() const noexcept { return attributes; }

        /// <summary>追加一个参数并返回其引用；调用顺序即 IL 的参数槽位顺序（0 号是实例方法的 this）。</summary>
        /// <param name="name">参数名，写入 <c>.param</c> 声明；可为空串表示匿名参数。</param>
        /// <param name="typeName">参数类型的 ILAsm 文本，拼进方法签名；不做校验。</param>
        /// <returns>容器内新元素的引用。容器扩容会重新分配，因此只能即取即用，不要长期保存。</returns>
        /// <remarks>均摊 O(1)；不做重名检查，同名参数会被原样输出，交给 ilasm 报错。</remarks>
        [[nodiscard]] ParameterBuilder& DefineParameter(const String& name, const String& typeName)
        {
            parameters.PushBack(ParameterBuilder(name, typeName));
            return parameters[parameters.Count() - 1];
        }

        /// <summary>已登记的参数列表（按声明顺序）。</summary>
        /// <returns>内部列表的常量引用；长度等于签名中的参数个数，空方法返回空列表。</returns>
        [[nodiscard]] const Collections::List<ParameterBuilder>& Parameters() const noexcept
        {
            return parameters;
        }

        /// <summary>取本方法的 IL 生成器，用于继续 Emit 指令、声明局部变量。</summary>
        /// <returns>内部 ILGenerator 的可变引用，生命周期与 MethodBuilder 相同。</returns>
        /// <remarks>每个方法各有一个独立生成器；重复调用返回同一个对象，不会重置已发出的指令。</remarks>
        [[nodiscard]] ILGenerator& GetILGenerator() noexcept { return il; }
        /// <summary>只读访问本方法的 IL 生成器，供反汇编与 <c>.maxstack</c> 估算使用。</summary>
        /// <returns>内部 ILGenerator 的常量引用。</returns>
        [[nodiscard]] const ILGenerator& GetILGenerator() const noexcept { return il; }

        /// <summary>方法签名文本：int32 Add(int32 a, int32 b)</summary>
        /// <returns>形如 <c>返回类型 方法名(参数类型, ...)</c> 的 ILAsm 签名；参数只写类型，不写参数名。</returns>
        /// <remarks>每次调用都重新拼接字符串，复杂度 O(参数个数)。参数名通过 <c>.param</c> 单独声明，不体现在此处。</remarks>
        [[nodiscard]] String Signature() const
        {
            StringBuilder builder;
            builder.Append(returnTypeName.CStr());
            builder.Append(' ');
            builder.Append(methodName.CStr());
            builder.Append('(');
            const SizeType parametersCount = parameters.Count();
            for (SizeType i = 0; i < parametersCount; ++i)
            {
                if (i > 0)
                {
                    builder.Append(", ");
                }
                // ILAsm 的签名里只写类型；参数名要用 .param 指令单独声明
                builder.Append(parameters[i].ParameterType().CStr());
            }
            builder.Append(')');
            return builder.ToStringMove();
        }

    private:
        /// <summary>按 ILAsm 要求的固定顺序重拼修饰符串：可见性 → hidebysig → static/virtual/instance → specialname。</summary>
        /// <remarks>由构造函数与各 SetXxx 调用；幂等，重复调用结果相同。注意 static 与 virtual 互斥，静态方法优先。</remarks>
        void RebuildAttributes()
        {
            // ILAsm 的顺序：可见性 → hidebysig → static/instance → specialname；
            // "cil managed" 必须放在签名之后（由写出端追加）
            StringBuilder builder;
            builder.Append(isPublic ? "public " : "private ");
            if (hideBySig)
            {
                builder.Append("hidebysig ");
            }
            if (staticMethod)
            {
                builder.Append("static ");
            }
            else if (isVirtual)
            {
                builder.Append("virtual ");
            }
            else
            {
                builder.Append("instance ");
            }
            if (specialName)
            {
                builder.Append("specialname ");
            }
            attributes = builder.ToString();
        }

        /// <summary>方法名。</summary>
        String methodName;
        /// <summary>返回类型的 ILAsm 文本。</summary>
        String returnTypeName;
        /// <summary>参数表，顺序即 IL 参数槽位顺序。</summary>
        Collections::List<ParameterBuilder> parameters;
        /// <summary>本方法的 IL 生成器，持有指令字节、局部变量、字符串表与成员引用表。</summary>
        ILGenerator il;
        /// <summary>是否 static；true 时修饰符输出 static，并忽略 virtual 标记。</summary>
        bool staticMethod = false;
        /// <summary>可见性；true（默认）输出 public。</summary>
        bool isPublic = true;
        /// <summary>virtual 标记，仅在实例方法时生效。</summary>
        bool isVirtual = false;
        /// <summary>hidebysig 标记，默认开启（与 C# 编译器一致）。</summary>
        bool hideBySig = true;
        /// <summary>specialname 标记；构造器与属性访问器需要置 true。</summary>
        bool specialName = false;
        /// <summary>由 RebuildAttributes 生成的修饰符串缓存，末尾可能带一个空格。</summary>
        String attributes;
    };

    // ========================================================================
    //  TypeBuilder
    // ========================================================================
    /// <summary>类型 <c>TypeBuilder</c>：职责与用法见下列公开成员。</summary>
    class TypeBuilder
    {
    public:
        /// <summary>
        /// 描述一个待生成的类型：全名、基类、可见性。字段与方法通过 DefineField / DefineMethod 追加。
        /// 只登记不分配元数据，类型真正成文在 <c>AssemblyBuilder::ToIlAsm</c> 阶段。
        /// </summary>
        /// <param name="name">类型全名，含命名空间（如 <c>Demo.Person</c>）；原样写入 <c>.class</c>，本类不拆分命名空间。</param>
        /// <param name="baseType">基类的 ILAsm 文本；接口或无需基类时可传空串，输出端会省略 <c>extends</c>。</param>
        /// <param name="isPublic">true 生成 <c>public</c> 类型，false 生成 <c>private</c>（仅模块内可见）。</param>
        TypeBuilder(String name, String baseType, bool isPublic)
            : typeName(std::move(name))
            , baseTypeName(std::move(baseType))
            , publicType(isPublic)
        {}

        /// <summary>类型全名（已含命名空间）。</summary>
        /// <returns>构造时传入名字的常量引用。</returns>
        [[nodiscard]] const String& Name() const noexcept { return typeName; }
        /// <summary>基类的 ILAsm 文本。</summary>
        /// <returns>构造时传入的基类文本；可能为空串（接口或显式声明无基类）。</returns>
        [[nodiscard]] const String& BaseType() const noexcept { return baseTypeName; }
        /// <summary>类型可见性。</summary>
        /// <returns>true 为 public，false 为 private；默认 true。</returns>
        [[nodiscard]] bool IsPublic() const noexcept { return publicType; }
        /// <summary>是否为接口。</summary>
        /// <returns>true 时输出 <c>interface</c>，并省略 <c>extends</c> 与 <c>beforefieldinit</c>；默认 false。</returns>
        [[nodiscard]] bool IsInterface() const noexcept { return interfaceType; }

        /// <summary>是否为抽象类型。</summary>
        /// <returns>true 时在类型头输出 <c>abstract</c>；默认 false。</returns>
        [[nodiscard]] bool IsAbstract() const noexcept { return abstractType; }
        /// <summary>是否为密封类型。</summary>
        /// <returns>true 时在类型头输出 <c>sealed</c>；默认 false。</returns>
        [[nodiscard]] bool IsSealed() const noexcept { return sealedType; }

        /// <summary>标记为接口类型；影响 <c>.class</c> 头修饰符（输出 interface）以及是否输出基类。</summary>
        /// <param name="value">true 表示接口；默认 false。与 SetAbstract 无关，接口的 abstract 需另行设置。</param>
        void SetInterface(bool value) noexcept { interfaceType = value; }
        /// <summary>标记为密封类型（不可被继承）。</summary>
        /// <param name="value">true 追加 <c>sealed</c>；默认 false。</param>
        void SetSealed(bool value) noexcept { sealedType = value; }
        /// <summary>标记为抽象类型（不可实例化）。</summary>
        /// <param name="value">true 追加 <c>abstract</c>；默认 false。</param>
        void SetAbstract(bool value) noexcept { abstractType = value; }

        // 参数不能叫 typeName：外层有同名成员，MSVC /W4 会报 C4458（声明隐藏类成员）
        /// <summary>追加一个字段并返回其引用；字段顺序即 <c>.class</c> 块中的输出顺序。</summary>
        /// <param name="name">字段名，原样输出，不校验合法性。</param>
        /// <param name="fieldTypeName">字段类型的 ILAsm 文本，如 <c>int32</c>；不做解析。</param>
        /// <param name="isStatic">true 生成静态字段；默认 false。</param>
        /// <param name="isInitOnly">true 追加 <c>initonly</c>；默认 false。</param>
        /// <returns>容器内新字段的引用；容器扩容会使它失效，应即取即用。</returns>
        [[nodiscard]] FieldBuilder& DefineField(const String& name, const String& fieldTypeName,
                                                bool isStatic = false, bool isInitOnly = false)
        {
            fields.PushBack(FieldBuilder(name, fieldTypeName, isStatic, isInitOnly));
            return fields[fields.Count() - 1];
        }

        /// <summary>追加一个方法并返回其引用，随后可链式设置修饰符、参数并写入 IL。</summary>
        /// <param name="name">方法名，原样写入 <c>.method</c> 行；不检查同类中是否重名。</param>
        /// <param name="returnType">返回类型的 ILAsm 文本，无返回值写 <c>void</c>。</param>
        /// <param name="isStatic">true 生成静态方法；默认 false（实例方法）。</param>
        /// <returns>容器内新方法的引用；容器扩容后失效，应即取即用。</returns>
        [[nodiscard]] MethodBuilder& DefineMethod(const String& name, const String& returnType,
                                                  bool isStatic = false)
        {
            methods.PushBack(MethodBuilder(name, returnType, isStatic));
            return methods[methods.Count() - 1];
        }

        /// <summary>
        /// 追加一个构造器并返回其引用：isStatic 为 true 生成类型初始化器 <c>.cctor</c>，
        /// 否则生成实例构造器 <c>.ctor</c>；两者都自动置 <c>specialname</c>，返回类型固定 <c>void</c>。
        /// </summary>
        /// <param name="declaringTypeName">声明类型名。当前实现只做保留（不写入输出），为贴近 .NET 的 DefineConstructor 形状。</param>
        /// <param name="isStatic">true 生成静态构造器（<c>.cctor</c>）；false 生成实例构造器（<c>.ctor</c>）。</param>
        /// <returns>容器内新构造器的引用；容器扩容后失效，应即取即用。</returns>
        /// <remarks>不检查是否重复定义构造器；参数需自行 DefineParameter 追加（this 不计入参数表）。</remarks>
        [[nodiscard]] MethodBuilder& DefineConstructor(const String& declaringTypeName,
                                                       bool isStatic = false)
        {
            MethodBuilder builder(isStatic ? String(".cctor") : String(".ctor"),
                                  String("void"), isStatic);
            builder.SetSpecialName(true);
            builder.SetHideBySig(true);
            (void)declaringTypeName;
            methods.PushBack(builder);
            return methods[methods.Count() - 1];
        }

        /// <summary>字段表（声明顺序）。</summary>
        /// <returns>内部列表的可变引用；可直接增删（例如清空后重新定义字段）。</returns>
        [[nodiscard]] Collections::List<FieldBuilder>& Fields() noexcept { return fields; }
        /// <summary>方法表（声明顺序，构造器与类型初始化器也在其中）。</summary>
        /// <returns>内部列表的可变引用。</returns>
        [[nodiscard]] Collections::List<MethodBuilder>& Methods() noexcept { return methods; }
        /// <summary>字段表的只读视图，供 <c>ToIlAsm()</c> 等 const 路径遍历。</summary>
        /// <returns>内部列表的常量引用。</returns>
        [[nodiscard]] const Collections::List<FieldBuilder>& Fields() const noexcept
        {
            return fields;
        }
        /// <summary>方法表的只读视图。</summary>
        /// <returns>内部列表的常量引用。</returns>
        [[nodiscard]] const Collections::List<MethodBuilder>& Methods() const noexcept
        {
            return methods;
        }

        /// <summary>类型全名：命名空间已包含在 typeName 里（如 "Demo.Person"）</summary>
        /// <returns>与 <c>Name()</c> 内容相同的字符串，但按值返回（每次调用都会复制一份）。</returns>
        [[nodiscard]] String FullName() const { return typeName; }

    private:
        /// <summary>类型全名（含命名空间），输出到 <c>.class</c> 行。</summary>
        String typeName;
        /// <summary>基类的 ILAsm 文本，可为空串；接口不使用它。</summary>
        String baseTypeName;
        /// <summary>字段表，顺序即输出顺序。</summary>
        Collections::List<FieldBuilder> fields;
        /// <summary>方法表（含构造器），顺序即输出顺序。</summary>
        Collections::List<MethodBuilder> methods;
        /// <summary>可见性；true（默认）输出 public。</summary>
        bool publicType = true;
        /// <summary>接口标记；true 时输出 interface 且不写 extends / beforefieldinit。</summary>
        bool interfaceType = false;
        /// <summary>密封标记；true 输出 sealed。</summary>
        bool sealedType = false;
        /// <summary>抽象标记；true 输出 abstract。</summary>
        bool abstractType = false;
    };

    // ========================================================================
    //  ModuleBuilder
    // ========================================================================
    /// <summary>类型 <c>ModuleBuilder</c>：职责与用法见下列公开成员。</summary>
    class ModuleBuilder
    {
    public:
        /// <summary>创建模块描述；模块名通常带扩展名（如 <c>Demo.dll</c>），会原样写入 <c>.module</c> 行。</summary>
        /// <param name="name">模块名；不做路径、扩展名或合法性校验。</param>
        explicit ModuleBuilder(String name) : moduleName(std::move(name)) {}

        /// <summary>模块名。</summary>
        /// <returns>构造时传入名字的常量引用。</returns>
        [[nodiscard]] const String& Name() const noexcept { return moduleName; }

        /// <summary>在模块内追加一个类型并返回其引用；不做同名去重，重复定义会输出两个 <c>.class</c>。</summary>
        /// <param name="fullName">类型全名，含命名空间（如 <c>Demo.Person</c>），原样输出。</param>
        /// <param name="baseType">基类的 ILAsm 文本；默认 <c>System.Object</c>，接口可传空串。</param>
        /// <param name="isPublic">true 生成 public 类型；默认 true。</param>
        /// <returns>容器内新类型的引用；容器扩容后失效，应即取即用。</returns>
        [[nodiscard]] TypeBuilder& DefineType(const String& fullName,
                                              const String& baseType = String("System.Object"),
                                              bool isPublic = true)
        {
            types.PushBack(TypeBuilder(fullName, baseType, isPublic));
            return types[types.Count() - 1];
        }

        /// <summary>类型表（定义顺序）。</summary>
        /// <returns>内部列表的可变引用。</returns>
        [[nodiscard]] Collections::List<TypeBuilder>& Types() noexcept { return types; }
        /// <summary>类型表的只读视图。</summary>
        /// <returns>内部列表的常量引用。</returns>
        [[nodiscard]] const Collections::List<TypeBuilder>& Types() const noexcept { return types; }

        /// <summary>按全名线性查找已定义的类型。</summary>
        /// <param name="fullName">要查找的类型全名，需与 DefineType 传入的字符串逐字符一致（区分大小写）。</param>
        /// <returns>找到时返回指向内部元素的指针（容器扩容后失效）；未找到返回 nullptr。</returns>
        /// <remarks>复杂度 O(n)，且只做精确匹配——不支持命名空间缩写、别名或忽略大小写。</remarks>
        [[nodiscard]] TypeBuilder* FindType(const String& fullName)
        {
            for (SizeType i = 0; i < types.Count(); ++i)
            {
                if (types[i].Name().CompareTo(fullName) == 0)
                {
                    return &types[i];
                }
            }
            return nullptr;
        }

    private:
        /// <summary>模块名，输出到 <c>.module</c> 行。</summary>
        String moduleName;
        /// <summary>本模块的类型表。</summary>
        Collections::List<TypeBuilder> types;
    };

    // ========================================================================
    //  AssemblyBuilder
    // ========================================================================
    /// <summary>类型 <c>AssemblyBuilder</c>：职责与用法见下列公开成员。</summary>
    class AssemblyBuilder
    {
    public:
        /// <summary>
        /// 创建程序集描述，并立即把版本号格式化为 <c>主:次:构建:修订</c> 文本（供 <c>.ver</c> 指令使用）。
        /// 只登记名称与版本；模块通过 DefineDynamicModule 追加，类型与方法在模块/类型上继续定义。
        /// </summary>
        /// <param name="name">程序集名，原样写入 <c>.assembly</c> 行；不校验标识符合法性。</param>
        /// <param name="major">主版本号，默认 1；负数会原样输出（ilasm 会拒绝）。</param>
        /// <param name="minor">次版本号，默认 0。</param>
        /// <param name="build">内部版本号，默认 0。</param>
        /// <param name="revision">修订号，默认 0。</param>
        /// <remarks>与 .NET 不同，这里没有强名称、公钥令牌、Culture 信息，因此输出的是最简 <c>.assembly</c> 头。</remarks>
        AssemblyBuilder(String name, Int32 major = 1, Int32 minor = 0, Int32 build = 0,
                        Int32 revision = 0)
            : assemblyName(std::move(name))
            , versionMajor(major)
            , versionMinor(minor)
            , versionBuild(build)
            , versionRevision(revision)
        {
            StringBuilder versionBuilder;
            versionBuilder.Append(Runtime::Convert::ToString(static_cast<Int64>(versionMajor)));
            versionBuilder.Append(':');
            versionBuilder.Append(Runtime::Convert::ToString(static_cast<Int64>(versionMinor)));
            versionBuilder.Append(':');
            versionBuilder.Append(Runtime::Convert::ToString(static_cast<Int64>(versionBuild)));
            versionBuilder.Append(':');
            versionBuilder.Append(Runtime::Convert::ToString(static_cast<Int64>(versionRevision)));
            versionText = versionBuilder.ToString();
        }

        /// <summary>程序集名。</summary>
        /// <returns>构造时传入名字的常量引用。</returns>
        [[nodiscard]] const String& Name() const noexcept { return assemblyName; }
        /// <summary>版本号文本。</summary>
        /// <returns>形如 <c>1:0:0:0</c> 的字符串引用；构造时生成一次，之后不再变化。</returns>
        [[nodiscard]] const String& Version() const noexcept { return versionText; }

        /// <summary>追加一个动态模块并返回其引用；一个程序集可含多个模块，输出时按追加顺序排列。</summary>
        /// <param name="moduleName">模块名，原样写入 <c>.module</c> 行，通常为文件名（如 <c>Demo.dll</c>）。</param>
        /// <returns>容器内新模块的引用；容器扩容后失效，应即取即用。</returns>
        [[nodiscard]] ModuleBuilder& DefineDynamicModule(const String& moduleName)
        {
            modules.PushBack(ModuleBuilder(moduleName));
            return modules[modules.Count() - 1];
        }

        /// <summary>模块表（追加顺序）。</summary>
        /// <returns>内部列表的可变引用。</returns>
        [[nodiscard]] Collections::List<ModuleBuilder>& Modules() noexcept { return modules; }
        /// <summary>模块表的只读视图。</summary>
        /// <returns>内部列表的常量引用。</returns>
        [[nodiscard]] const Collections::List<ModuleBuilder>& Modules() const noexcept
        {
            return modules;
        }

        // ---- ILAsm 输出 ----------------------------------------------------
        /// <summary>
        /// 把整个对象模型序列化成 ILAsm 源文本：先输出 <c>.assembly</c> 与 <c>.ver</c>，
        /// 再逐模块输出 <c>.module</c>，逐类型输出 <c>.class</c> 块（字段、方法、<c>.locals init</c>、<c>.maxstack</c>、指令体）。
        /// </summary>
        /// <returns>完整的 ILAsm 文本，行尾用 <c>\n</c>，可直接保存为 .il 交给 ilasm 汇编成 PE。</returns>
        /// <remarks>
        /// 纯字符串拼接：不加锁、不抛异常，也不校验模型自洽性（重复类型名、悬空的成员引用都会原样输出，由 ilasm 报错）。
        /// 复杂度与"类型数 × 成员数 + 指令字节数"成正比；每次调用都重新生成全文。
        /// </remarks>
        [[nodiscard]] String ToIlAsm() const
        {
            StringBuilder builder;
            builder.Append("// Generated by ASL Reflection.Emit\n");
            builder.Append(".assembly ");
            builder.Append(assemblyName.CStr());
            builder.Append("\n{\n  .ver ");
            builder.Append(versionText.CStr());
            builder.Append("\n}\n\n");

            const SizeType modulesCount = modules.Count();
            for (SizeType m = 0; m < modulesCount; ++m)
            {
                const ModuleBuilder& module = modules[m];
                builder.Append(".module ");
                builder.Append(module.Name().CStr());
                builder.Append("\n\n");
                for (SizeType t = 0; t < module.Types().Count(); ++t)
                {
                    WriteType(builder, module.Types()[t]);
                    builder.Append("\n");
                }
            }
            return builder.ToStringMove();
        }

        /// <summary>把 ToIlAsm() 的结果写入文本文件（覆盖写，不追加）。</summary>
        /// <param name="path">目标文件路径；父目录必须已存在，本函数不会创建目录。</param>
        /// <returns>true 表示写入成功；目录缺失、无权限或磁盘错误时返回 false（不抛异常）。</returns>
        /// <remarks>等价于 <c>IO::File::WriteAllText(path, ToIlAsm())</c>，因此每次调用都会重新生成全文。</remarks>
        [[nodiscard]] bool SaveIlAsm(const String& path) const
        {
            return IO::File::WriteAllText(path, ToIlAsm());
        }

    private:
        /// <summary>输出类型头的修饰符：可见性 → abstract → sealed → interface/auto ansi，非接口再补 beforefieldinit。</summary>
        /// <param name="builder">接收输出的字符串构建器，追加写入。</param>
        /// <param name="type">要输出的类型描述。</param>
        /// <remarks>顺序固定，符合 ILAsm 对 <c>.class</c> 头的语法要求；先写 abstract/sealed 再写 interface，与 ilasm 反汇编结果一致。</remarks>
        static void WriteAttributes(StringBuilder& builder, const TypeBuilder& type)
        {
            builder.Append(type.IsPublic() ? "public " : "private ");
            if (type.IsAbstract())
            {
                builder.Append("abstract ");
            }
            if (type.IsSealed())
            {
                builder.Append("sealed ");
            }
            builder.Append(type.IsInterface() ? "interface " : "auto ansi ");
            if (!type.IsInterface())
            {
                builder.Append("beforefieldinit ");
            }
        }

        /// <summary>输出一个完整的 <c>.class</c> 块：类型头、字段行、各方法块，最后闭合花括号。</summary>
        /// <param name="builder">接收输出的字符串构建器。</param>
        /// <param name="type">要输出的类型描述；接口会跳过 <c>extends</c>，空基类名同样跳过。</param>
        /// <remarks>字段与方法各遍历一次，顺序即定义顺序；不做可见性排序（ilasm 不要求）。</remarks>
        static void WriteType(StringBuilder& builder, const TypeBuilder& type)
        {
            builder.Append(".class ");
            WriteAttributes(builder, type);
            builder.Append(type.Name().CStr());
            if (!type.BaseType().IsEmpty() && !type.IsInterface())
            {
                builder.Append(" extends ");
                builder.Append(type.BaseType().CStr());
            }
            builder.Append("\n{\n");

            for (SizeType f = 0; f < type.Fields().Count(); ++f)
            {
                const FieldBuilder& field = type.Fields()[f];
                builder.Append("  .field ");
                builder.Append(field.IsPublic() ? "public " : "private ");
                if (field.IsStatic())
                {
                    builder.Append("static ");
                }
                if (field.IsInitOnly())
                {
                    builder.Append("initonly ");
                }
                builder.Append(field.FieldType().CStr());
                builder.Append(' ');
                builder.Append(field.Name().CStr());
                builder.Append("\n");
            }

            for (SizeType methodIndex = 0; methodIndex < type.Methods().Count(); ++methodIndex)
            {
                WriteMethod(builder, type.Methods()[methodIndex]);
            }

            builder.Append("}\n");
        }

        /// <summary>输出一个 <c>.method</c> 块：修饰符与签名、可选 <c>.locals init</c>、<c>.maxstack</c>、反汇编后的指令体。</summary>
        /// <param name="builder">接收输出的字符串构建器。</param>
        /// <param name="method">要输出的方法描述，其 IL 由 Disassemble 逐条翻译。</param>
        /// <remarks>
        /// 输出前会去掉修饰符串的尾部空格，<c>cil managed</c> 固定跟在签名之后；
        /// <c>.maxstack</c> 取 EstimateMaxStack 的估算值，可能比真实峰值大（保守即可，ilasm 只要求不小于实际）。
        /// </remarks>
        static void WriteMethod(StringBuilder& builder, const MethodBuilder& method)
        {
            String attributes = method.Attributes();
            while (attributes.EndsWith(String(" ")))
            {
                attributes = attributes.SubString(0, attributes.Length() - 1);
            }
            builder.Append("  .method ");
            builder.Append(attributes.CStr());
            builder.Append(' ');
            builder.Append(method.Signature().CStr());
            builder.Append(" cil managed\n  {\n");

            const ILGenerator& il = method.GetILGenerator();
            if (!il.Locals().IsEmpty())
            {
                builder.Append("    .locals init (");
                for (SizeType i = 0; i < il.Locals().Count(); ++i)
                {
                    if (i > 0)
                    {
                        builder.Append(", ");
                    }
                    builder.Append('[');
                    builder.Append(Runtime::Convert::ToString(
                        static_cast<Int64>(il.Locals()[i].index)));
                    builder.Append("] ");
                    builder.Append(il.Locals()[i].typeName.CStr());
                    if (!il.Locals()[i].name.IsEmpty())
                    {
                        builder.Append(' ');
                        builder.Append(il.Locals()[i].name.CStr());
                    }
                }
                builder.Append(")\n");
            }

            builder.Append("    .maxstack ");
            builder.Append(Runtime::Convert::ToString(
                static_cast<Int64>(il.EstimateMaxStack())));
            builder.Append("\n\n");

            const String body = Disassemble(il);
            builder.Append(body.CStr());
            builder.Append("  }\n");
        }

        /// <summary>把 IL 字节流反汇编成 ILAsm 指令行（偏移标签 + 操作数）</summary>
        /// <param name="il">要反汇编的 IL 生成器，读取其指令字节、字符串表与成员引用表（均按 1 基索引引用）。</param>
        /// <returns>每条指令一行的文本，含 <c>IL_xxxx:</c> 标签（4 位十六进制偏移）；遇到截断的字节流会提前结束而不报错。</returns>
        /// <remarks>
        /// 操作数按 ECMA-335 的 OperandType 解码：1/2/4/8 字节整数、float32/float64（按位重解释）、
        /// 字符串与成员引用（取低 24 位做 1 基索引）、分支目标（相对偏移换算成绝对标签）以及 switch 跳转表。
        /// 遇到未登记的 opcode 只输出一行 <c>// unknown 0x..</c> 注释并继续，因此单条坏指令不会毁掉整个方法体。
        /// </remarks>
        [[nodiscard]] static String Disassemble(const ILGenerator& il)
        {
            StringBuilder builder;
            const Collections::List<Byte>& code = il.Code();
            const Collections::List<String>& strings = il.Strings();
            const Collections::List<String>& references = il.MemberReferences();

            SizeType position = 0;
            while (position < code.Count())
            {
                const SizeType instructionStart = position;
                const Byte first = code[position++];
                const OpCode* opcode = nullptr;
                if (first == 0xFE)
                {
                    if (position >= code.Count())
                    {
                        break;
                    }
                    const Byte second = code[position++];
                    opcode = OpCodes::FindByValue(
                        static_cast<UInt16>(0xFE00 | second));
                }
                else
                {
                    opcode = OpCodes::FindByValue(first);
                }

                builder.Append("    IL_");
                builder.Append(PadOffset(instructionStart));
                builder.Append(": ");
                if (opcode == nullptr)
                {
                    builder.Append("// unknown 0x");
                    builder.Append(HexByte(first));
                    builder.Append("\n");
                    continue;
                }
                builder.Append(opcode->name);

                String operand;
                switch (opcode->operand)
                {
                case OperandType::None:
                    break;
                case OperandType::Int8:
                    if (position < code.Count())
                    {
                        operand = Runtime::Convert::ToString(
                            static_cast<Int64>(static_cast<Int8>(code[position])));
                        ++position;
                    }
                    break;
                case OperandType::Int16:
                    if (position + 2 <= code.Count())
                    {
                        const Int16 value = static_cast<Int16>(
                            static_cast<UInt16>(code[position]) |
                            (static_cast<UInt16>(code[position + 1]) << 8));
                        operand = Runtime::Convert::ToString(static_cast<Int64>(value));
                        position += 2;
                    }
                    break;
                case OperandType::Int32:
                case OperandType::String:
                case OperandType::Method:
                case OperandType::Field:
                case OperandType::Type:
                case OperandType::Signature:
                case OperandType::Label:
                {
                    if (position + 4 > code.Count())
                    {
                        position = code.Count();
                        break;
                    }
                    const Int32 raw = static_cast<Int32>(
                        static_cast<UInt32>(code[position]) |
                        (static_cast<UInt32>(code[position + 1]) << 8) |
                        (static_cast<UInt32>(code[position + 2]) << 16) |
                        (static_cast<UInt32>(code[position + 3]) << 24));
                    position += 4;
                    if (opcode->operand == OperandType::String)
                    {
                        const SizeType index = static_cast<SizeType>(raw & 0x00FFFFFF) - 1;
                        if (index < strings.Count())
                        {
                            operand = String("\"") + strings[index] + String("\"");
                        }
                        else
                        {
                            operand = Runtime::Convert::ToString(static_cast<Int64>(raw));
                        }
                    }
                    else if (opcode->operand == OperandType::Label)
                    {
                        const SizeType target = static_cast<SizeType>(
                            static_cast<Int64>(position) + raw);
                        operand = String("IL_") + PadOffset(target);
                    }
                    else if (opcode->operand == OperandType::Int32)
                    {
                        operand = Runtime::Convert::ToString(static_cast<Int64>(raw));
                    }
                    else
                    {
                        const SizeType index = static_cast<SizeType>(raw & 0x00FFFFFF) - 1;
                        if (index < references.Count())
                        {
                            operand = references[index];
                        }
                        else
                        {
                            operand = Runtime::Convert::ToString(static_cast<Int64>(raw));
                        }
                    }
                    break;
                }
                case OperandType::Int64:
                case OperandType::Float64:
                {
                    if (position + 8 <= code.Count())
                    {
                        UInt64 raw = 0;
                        for (int i = 7; i >= 0; --i)
                        {
                            raw = (raw << 8) | code[position + static_cast<SizeType>(i)];
                        }
                        position += 8;
                        if (opcode->operand == OperandType::Int64)
                        {
                            operand = Runtime::Convert::ToString(static_cast<Int64>(raw));
                        }
                        else
                        {
                            double value = 0.0;
                            std::memcpy(&value, &raw, sizeof(value));
                            operand = Runtime::Convert::ToString(value);
                        }
                    }
                    break;
                }
                case OperandType::Float32:
                {
                    if (position + 4 <= code.Count())
                    {
                        const UInt32 raw = static_cast<UInt32>(code[position]) |
                                           (static_cast<UInt32>(code[position + 1]) << 8) |
                                           (static_cast<UInt32>(code[position + 2]) << 16) |
                                           (static_cast<UInt32>(code[position + 3]) << 24);
                        float value = 0.0f;
                        std::memcpy(&value, &raw, sizeof(value));
                        position += 4;
                        operand = Runtime::Convert::ToString(static_cast<double>(value));
                    }
                    break;
                }
                case OperandType::Switch:
                {
                    if (position + 4 <= code.Count())
                    {
                        const Int32 count = static_cast<Int32>(
                            static_cast<UInt32>(code[position]) |
                            (static_cast<UInt32>(code[position + 1]) << 8) |
                            (static_cast<UInt32>(code[position + 2]) << 16) |
                            (static_cast<UInt32>(code[position + 3]) << 24));
                        position += 4;
                        StringBuilder targets;
                        for (Int32 i = 0; i < count && position + 4 <= code.Count(); ++i)
                        {
                            const Int32 raw = static_cast<Int32>(
                                static_cast<UInt32>(code[position]) |
                                (static_cast<UInt32>(code[position + 1]) << 8) |
                                (static_cast<UInt32>(code[position + 2]) << 16) |
                                (static_cast<UInt32>(code[position + 3]) << 24));
                            position += 4;
                            const SizeType target = static_cast<SizeType>(
                                static_cast<Int64>(position) + raw);
                            if (i > 0)
                            {
                                targets.Append(", ");
                            }
                            targets.Append("IL_");
                            targets.Append(PadOffset(target).CStr());
                        }
                        operand = targets.ToString();
                    }
                    break;
                }
                default:
                    break;
                }

                if (!operand.IsEmpty())
                {
                    builder.Append(' ');
                    builder.Append(operand.CStr());
                }
                builder.Append("\n");
            }
            return builder.ToStringMove();
        }

        /// <summary>ILAsm 的 IL_xxxx 是十六进制偏移</summary>
        /// <param name="offset">IL 字节流内的偏移，从方法体第一条指令起算。</param>
        /// <returns>恰好 4 位的大写十六进制文本（高位补 0）；超过 0xFFFF 的偏移高位会被截断。</returns>
        [[nodiscard]] static String PadOffset(SizeType offset)
        {
            const char* digits = "0123456789ABCDEF";
            StringBuilder builder;
            for (int shift = 12; shift >= 0; shift -= 4)
            {
                builder.Append(digits[(static_cast<UInt32>(offset) >> shift) & 0xF]);
            }
            return builder.ToStringMove();
        }

        /// <summary>把单字节格式化为两位大写十六进制，用于 <c>unknown</c> 指令的注释。</summary>
        /// <param name="value">任意字节值，0x00~0xFF。</param>
        /// <returns>恰好两位的十六进制文本，高位补 0（如 <c>0F</c>、<c>FE</c>）。</returns>
        [[nodiscard]] static String HexByte(Byte value)
        {
            const char* digits = "0123456789ABCDEF";
            StringBuilder builder;
            builder.Append(digits[(value >> 4) & 0xF]);
            builder.Append(digits[value & 0xF]);
            return builder.ToStringMove();
        }

        /// <summary>程序集名，输出到 <c>.assembly</c> 行。</summary>
        String assemblyName;
        /// <summary>版本号文本（<c>主:次:构建:修订</c>），构造时由下面四个字段拼出，默认 <c>1:0:0:0</c>。</summary>
        String versionText = String("1:0:0:0");
        /// <summary>主版本号；仅在构造时参与拼接 versionText，之后保留原值。</summary>
        Int32 versionMajor = 1;
        /// <summary>次版本号；仅在构造时参与拼接 versionText。</summary>
        Int32 versionMinor = 0;
        /// <summary>内部版本号；仅在构造时参与拼接 versionText。</summary>
        Int32 versionBuild = 0;
        /// <summary>修订号；仅在构造时参与拼接 versionText。</summary>
        Int32 versionRevision = 0;
        /// <summary>模块表，输出顺序即追加顺序。</summary>
        Collections::List<ModuleBuilder> modules;
    };

}  // namespace ASL::Reflection::Emit
