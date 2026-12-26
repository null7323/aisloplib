# ASL API 参考 · CodeDom

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 52 |
| 类型 / 别名 | 179 |
| 方法 / 函数 | 537 |
| 字段 | 243 |
| 枚举值 | 52 |
| 符号总数 | 1011 |
| 已文档化 | 1011 |

## 头文件

- `ASL/CodeDom/BraceBalanceCheck.h`
- `ASL/CodeDom/CHeaderEmitter.h`
- `ASL/CodeDom/CSharpAttributeParse.h`
- `ASL/CodeDom/CSharpEmitter.h`
- `ASL/CodeDom/CamelToSnake.h`
- `ASL/CodeDom/CodeBuilder.h`
- `ASL/CodeDom/CodeDom.h`
- `ASL/CodeDom/CodeFormatter.h`
- `ASL/CodeDom/CodeTextPerfKernels.h`
- `ASL/CodeDom/CommentHeaderFormat.h`
- `ASL/CodeDom/Compiler.h`
- `ASL/CodeDom/CompilerParameters.h`
- `ASL/CodeDom/ComputeShaderGenerator.h`
- `ASL/CodeDom/CppIncludeGraph.h`
- `ASL/CodeDom/DiagnosticParser.h`
- `ASL/CodeDom/DocCommentWrap.h`
- `ASL/CodeDom/DocTagExtract.h`
- `ASL/CodeDom/ExpressionCompiler.h`
- `ASL/CodeDom/GoEmitter.h`
- `ASL/CodeDom/GraphQlEmitter.h`
- `ASL/CodeDom/IdentifierScanKernels.h`
- `ASL/CodeDom/IdentifierValidate.h`
- `ASL/CodeDom/IncludeAnalyzer.h`
- `ASL/CodeDom/IncrementalGenerator.h`
- `ASL/CodeDom/IrBuilder.h`
- `ASL/CodeDom/IrVerifier.h`
- `ASL/CodeDom/JavaEmitter.h`
- `ASL/CodeDom/JsonSchemaEmitter.h`
- `ASL/CodeDom/Lexer.h`
- `ASL/CodeDom/LineNumberDirective.h`
- `ASL/CodeDom/MacroArgSplit.h`
- `ASL/CodeDom/MarkdownDocEmitter.h`
- `ASL/CodeDom/MermaidEmitter.h`
- `ASL/CodeDom/NamespaceDepth.h`
- `ASL/CodeDom/OpenApiEmitter.h`
- `ASL/CodeDom/ParameterStructGenerator.h`
- `ASL/CodeDom/Preprocessor.h`
- `ASL/CodeDom/PreprocessorDirective.h`
- `ASL/CodeDom/ProtoSchemaGenerator.h`
- `ASL/CodeDom/PythonEmitter.h`
- `ASL/CodeDom/RustEmitter.h`
- `ASL/CodeDom/ShaderDiagnostic.h`
- `ASL/CodeDom/SourceGenerator.h`
- `ASL/CodeDom/SqlDdlGenerator.h`
- `ASL/CodeDom/StringLiteral.h`
- `ASL/CodeDom/StripLineComment.h`
- `ASL/CodeDom/StructuredBufferGenerator.h`
- `ASL/CodeDom/TokenScanKernels.h`
- `ASL/CodeDom/TypeScriptEmitter.h`
- `ASL/CodeDom/UiMarkup.h`
- `ASL/CodeDom/UsingDirectiveSort.h`
- `ASL/CodeDom/VerbatimStringEscape.h`

## ASL/CodeDom/BraceBalanceCheck.h

#### `BraceBalanceCheck`（类型）

```cpp
class BraceBalanceCheck final {
```

源码花括号平衡校验工具。

#### `BraceBalanceCheck::BraceBalanceCheck`（方法）

```cpp
BraceBalanceCheck()
```

静态类，禁止实例化。

#### `BraceBalanceCheck::Check`（方法）

```cpp
static bool Check(StringView source, SizeType& depth)
```

校验源码花括号是否配对，跳过字符串与注释。

- 参数 `source`：源码文本。
- 参数 `depth`：输出结束时剩余深度。
- 返回：花括号平衡返回 true。
## ASL/CodeDom/CHeaderEmitter.h

#### `CField`（类型）

```cpp
struct CField final {
```

C 结构体字段描述。

#### `CField::Type`（字段）

```cpp
String Type
```

字段类型（常用语言类型名或 C 类型名）。

#### `CField::Name`（字段）

```cpp
String Name
```

字段名。

#### `CField::Comment`（字段）

```cpp
String Comment
```

字段行尾注释（/* ... */）。

#### `CStruct`（类型）

```cpp
struct CStruct final {
```

C 结构体描述。

#### `CStruct::Name`（字段）

```cpp
String Name
```

结构体名（同时作为 typedef 名）。

#### `CStruct::Comment`（字段）

```cpp
String Comment
```

结构体注释。

#### `CStruct::Packed`（字段）

```cpp
bool Packed = false
```

是否按 1 字节对齐包装。

#### `CStruct::Fields`（字段）

```cpp
Collections::List<CField> Fields
```

字段列表。

#### `CEnumValue`（类型）

```cpp
struct CEnumValue final {
```

C 枚举成员描述。

#### `CEnumValue::Name`（字段）

```cpp
String Name
```

枚举常量名。

#### `CEnumValue::Value`（字段）

```cpp
Int64 Value
```

显式枚举值。

#### `CEnumValue::Comment`（字段）

```cpp
String Comment
```

成员注释。

#### `CEnum`（类型）

```cpp
struct CEnum final {
```

C 枚举描述。

#### `CEnum::Name`（字段）

```cpp
String Name
```

枚举类型名。

#### `CEnum::Comment`（字段）

```cpp
String Comment
```

枚举注释。

#### `CEnum::Values`（字段）

```cpp
Collections::List<CEnumValue> Values
```

枚举成员列表（至少一项）。

#### `CHeaderModel`（类型）

```cpp
struct CHeaderModel final {
```

C 头文件模型。

#### `CHeaderModel::Guard`（字段）

```cpp
String Guard
```

include guard 宏名。

#### `CHeaderModel::Structs`（字段）

```cpp
Collections::List<CStruct> Structs
```

结构体列表。

#### `CHeaderModel::Enums`（字段）

```cpp
Collections::List<CEnum> Enums
```

枚举列表。

#### `CHeaderEmitter`（类型）

```cpp
class CHeaderEmitter final {
```

C 头文件代码生成器。

#### `CHeaderEmitter::Emit`（方法）

```cpp
static bool Emit(const CHeaderModel& model, String& output, String* error = nullptr)
```

生成 C 头文件片段。

- 参数 `model`：头文件模型。
- 参数 `output`：输出：生成的源码；失败时保持不变。
- 参数 `error`：可选错误消息输出。
- 返回：成功返回 true。
#### `CHeaderEmitter::MapType`（方法）

```cpp
static String MapType(StringView type)
```

把常用类型名映射为 C 类型。

- 参数 `type`：类型名。
- 返回：C 类型名。
#### `CHeaderEmitter::IsValidIdentifier`（方法）

```cpp
static bool IsValidIdentifier(StringView name) noexcept
```

判断是否为合法 C 标识符。

- 参数 `name`：标识符文本。
- 返回：合法返回 true。
## ASL/CodeDom/CSharpAttributeParse.h

#### `CSharpAttributeParse`（类型）

```cpp
class CSharpAttributeParse final {
```

C# 特性行解析工具。

#### `CSharpAttributeParse::CSharpAttributeParse`（方法）

```cpp
CSharpAttributeParse()
```

静态类，禁止实例化。

#### `CSharpAttributeParse::ParseAttributeLine`（方法）

```cpp
static bool ParseAttributeLine(StringView line, StringView& name, SizeType& argCount)
```

解析 [Attr(1, "x")] 形式的单行特性。

- 参数 `line`：输入行。
- 参数 `name`：输出特性名。
- 参数 `argCount`：输出参数个数。
- 返回：格式合法返回 true。
#### `CSharpAttributeParse::IsAttributeLine`（方法）

```cpp
static bool IsAttributeLine(StringView line) noexcept
```

是否以方括号开头。

- 参数 `line`：输入行。
- 返回：是则 true。
#### `CSharpAttributeParse::StripAll`（方法）

```cpp
static SizeType StripAll(StringView text, String& output)
```

移除所有方括号特性片段（忽略引号内方括号）。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/CodeDom/CSharpEmitter.h

#### `CSharpProperty`（类型）

```cpp
struct CSharpProperty {
```

C# 自动属性描述。

#### `CSharpProperty::Type`（字段）

```cpp
String Type
```

类型（可用 ASL 类型名，发射前会映射为 C# 类型）。

#### `CSharpProperty::Name`（字段）

```cpp
String Name
```

属性名。

#### `CSharpProperty::DefaultValue`（字段）

```cpp
String DefaultValue
```

可选的初始化表达式；为空表示不写初始化。

#### `CSharpProperty::Nullable`（字段）

```cpp
bool Nullable = false
```

是否按值类型加可空后缀（类型本身已带 ? 时忽略）。

#### `CSharpClassDescriptor`（类型）

```cpp
struct CSharpClassDescriptor {
```

C# 类描述。

#### `CSharpClassDescriptor::Namespace`（字段）

```cpp
String Namespace
```

命名空间（可空；多级用点分隔）。

#### `CSharpClassDescriptor::Name`（字段）

```cpp
String Name
```

类名。

#### `CSharpClassDescriptor::Summary`（字段）

```cpp
String Summary
```

XML 文档摘要（可空）。

#### `CSharpClassDescriptor::Properties`（字段）

```cpp
Collections::List<CSharpProperty> Properties
```

属性列表。

#### `CSharpClassDescriptor::Sealed`（字段）

```cpp
bool Sealed = true
```

是否生成 sealed。

#### `CSharpClassDescriptor::EmitUsings`（字段）

```cpp
bool EmitUsings = true
```

是否生成 using 段。

#### `CSharpClassDescriptor::EmitToString`（字段）

```cpp
bool EmitToString = true
```

是否生成 ToString() 重写。

#### `CSharpEmitter`（类型）

```cpp
class CSharpEmitter final {
```

C# 模型类发射器。

#### `CSharpEmitter::CSharpEmitter`（方法）

```cpp
CSharpEmitter()
```

静态类，禁止实例化。

#### `CSharpEmitter::Emit`（方法）

```cpp
static bool Emit(const CSharpClassDescriptor& descriptor, String& output, String* error = nullptr)
```

把类型描述渲染为 C# 源码。

- 参数 `descriptor`：类描述。
- 参数 `output`：输出源码；失败时保持不变。
- 参数 `error`：可选错误说明。
- 返回：成功返回 true。
#### `CSharpEmitter::MapType`（方法）

```cpp
static String MapType(StringView type)
```

ASL 概念类型名映射为 C# 类型名。

- 参数 `type`：类型名（可带 ? 或 [] 后缀）。
- 返回：映射后的类型名；未知类型原样返回。
#### `CSharpEmitter::IsValueType`（方法）

```cpp
static bool IsValueType(StringView type)
```

是否为 C# 值类型（决定可空后缀是否合法）。

- 参数 `type`：映射后的类型名（可带 ?）。
- 返回：值类型返回 true。
#### `CSharpEmitter::IsValidIdentifier`（方法）

```cpp
static bool IsValidIdentifier(StringView name)
```

是否为合法 C# 标识符。

- 参数 `name`：名字。
- 返回：合法返回 true。
#### `CSharpEmitter::IsValidNamespace`（方法）

```cpp
static bool IsValidNamespace(StringView name)
```

是否为合法命名空间（点分隔标识符）。

- 参数 `name`：命名空间。
- 返回：合法返回 true。
## ASL/CodeDom/CamelToSnake.h

#### `CamelToSnake`（类型）

```cpp
class CamelToSnake final {
```

驼峰转 snake_case工具。

#### `CamelToSnake::CamelToSnake`（方法）

```cpp
CamelToSnake()
```

静态类，禁止实例化。

#### `CamelToSnake::Apply`（方法）

```cpp
static SizeType Apply(StringView text, String& output)
```

把驼峰、空格或连字符命名转换为小写下划线命名。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/CodeDom/CodeBuilder.h

#### `CodeLanguage`（类型）

```cpp
enum class CodeLanguage : UInt8 {
```

目标语言；只影响关键字拼写与访问修饰符的写法，不影响缩进。

#### `CSharp`（枚举值）

```cpp
CSharp = 0
```

C#：`using N;`、`public class C : B`、`public T P { get; set; }`。

#### `Cpp`（枚举值）

```cpp
Cpp
```

C++：`using namespace N;`、`class C : public B`、`public:` 标签。

#### `CodeWriter`（类型）

```cpp
class CodeWriter final {
```

带缩进状态的逐行文本写入器。

- 说明：只负责"缩进 + 一行文本 + 换行"这一件事，不认识任何语言语法； 需要语法感知时用 `CodeBuilder`。 缩进层级从 0 起，`Unindent` 在 0 处保持不变， 因此多减几次不会出现负缩进，也不会写出负数量的空格。
#### `CodeWriter::CodeWriter`（方法）

```cpp
explicit CodeWriter(String newLine = String("\n"), Int32 indentWidth = 4) : lineEnding(std::move(newLine)) , level(0) , width(indentWidth > 0 ? indentWidth : 0) , lineCount(0)
```

构造写入器。

- 参数 `newLine`：行尾序列，默认 `"\n"`；Windows 目标可传 `"\r\n"`。
- 参数 `indentWidth`：每一级缩进的空格数，默认 4；小于 0 时按 0 处理。
#### `CodeWriter::Line`（方法）

```cpp
CodeWriter& Line(const String& text = String())
```

写入一行（按当前层级缩进）。

- 参数 `text`：行内容；为空时写出一个完全空白的行（不写缩进空格）。
- 返回：自身引用，便于链式调用。
- 说明：文本内部的换行符不会被改写，`LineCount` 会把它们一并计数； 需要严格一行一条时请自行拆分文本。
#### `CodeWriter::Indent`（方法）

```cpp
CodeWriter& Indent()
```

缩进层级加一。

- 返回：自身引用。
#### `CodeWriter::Unindent`（方法）

```cpp
CodeWriter& Unindent()
```

缩进层级减一；已经是 0 时保持不变。

- 返回：自身引用。
#### `CodeWriter::OpenBlock`（方法）

```cpp
CodeWriter& OpenBlock(const String& header)
```

写 `header + " {"`（K&R 风格）并缩进一层。

- 参数 `header`：块头，例如 `if (ready)`；为空时只写 `{`。
- 返回：自身引用。
#### `CodeWriter::CloseBlock`（方法）

```cpp
CodeWriter& CloseBlock(const String& suffix = String("}"))
```

先减一层缩进，再写出收尾行。

- 参数 `suffix`：收尾文本，默认 `}`；传空串则写一个空行。
- 返回：自身引用。
- 说明：缩进已在 0 时不会减到负数，只会在第 0 层写出收尾行。
#### `CodeWriter::BlankLine`（方法）

```cpp
CodeWriter& BlankLine()
```

写出一个空行（不写缩进空格）。

- 返回：自身引用。
#### `CodeWriter::Text`（方法）

```cpp
const String& Text() const noexcept
```

已累积的全文。

- 返回：常量引用；写入器销毁前一直有效。
#### `CodeWriter::IndentLevel`（方法）

```cpp
Int32 IndentLevel() const noexcept
```

当前缩进层级（0 表示顶格）。

- 返回：层级数。
#### `CodeWriter::LineCount`（方法）

```cpp
SizeType LineCount() const noexcept
```

已写出的逻辑行数，含空行与文本内部的换行。

- 返回：行数。
#### `CodeWriter::Clear`（方法）

```cpp
void Clear()
```

清空文本与缩进状态，保留行尾序列与缩进宽度。

#### `CodeBuilder`（类型）

```cpp
class CodeBuilder final {
```

C# / C++ 双风格的类骨架构建器：按调用顺序把 using、命名空间、类、 字段、属性、方法、构造函数写成文本。

- 说明：状态是"当前文本 + 缩进 + 已打开的块层数"。打开命名空间后没有对应的 关闭接口，`Build` 会在副本上补齐仍处于打开状态的 `class` / `namespace` 的右花括号，因此产出的文本总是配平的； 副本操作保证 `Build` 可重复调用且不改变写入器状态。 语言差异：C# 用 `using N;` 与 `public class`，成员自带 访问修饰符；C++ 用 `using namespace N;` 与 `class C : public B`， 类体第一行自动写 `public:`，成员不再重复访问修饰符。
#### `CodeBuilder::CodeBuilder`（方法）

```cpp
explicit CodeBuilder(CodeLanguage language = CodeLanguage::CSharp) : languageValue(language) , namespaceDepth(0) , classDepth(0) , hasHeaderLines(false)
```

构造构建器。

- 参数 `language`：目标语言，默认 C#。
#### `CodeBuilder::Using`（方法）

```cpp
CodeBuilder& Using(const String& ns)
```

写一条 using 指令。

- 参数 `ns`：命名空间名；为空时忽略本次调用。
- 返回：自身引用。
- 说明：C# 写 `using N;`，C++ 写 `using namespace N;`。
#### `CodeBuilder::Namespace`（方法）

```cpp
CodeBuilder& Namespace(const String& name)
```

打开一个命名空间块并缩进。

- 参数 `name`：命名空间名；为空时忽略本次调用。
- 返回：自身引用。
- 说明：若之前写过 using，会在命名空间前补一个空行（只补一次）。 命名空间块由 `Build` 补齐右花括号。
#### `CodeBuilder::BeginClass`（方法）

```cpp
CodeBuilder& BeginClass(const String& name, const String& base = String())
```

打开一个类声明块并缩进。

- 参数 `name`：类名；为空时按 `Unnamed` 写出。
- 参数 `base`：基类名；为空表示无基类。多个基类请改用 `Raw`。
- 返回：自身引用。
- 说明：输出形如 `public class Person : Entity`（C#）或 `class Person : public Entity`（C++）；C++ 还会在类体首行写出 `public:`。若此前没有打开命名空间，类直接写在顶层，不做补全。 允许嵌套类：每层各占一个缩进层级，各自拥有独立的成员排版状态。
#### `CodeBuilder::EndClass`（方法）

```cpp
CodeBuilder& EndClass()
```

关闭最近一次打开的类块。

- 返回：自身引用。
- 说明：没有已打开的类时什么也不做（不抛异常），便于在分支里成对书写。
#### `CodeBuilder::Field`（方法）

```cpp
CodeBuilder& Field(const String& type, const String& name, const String& modifiers = String("private"))
```

写一个字段。

- 参数 `type`：字段类型，如 `string`。
- 参数 `name`：字段名。
- 参数 `modifiers`：访问修饰符，默认 `private`；C# 下原样前置，C++ 下忽略。
- 返回：自身引用。
- 说明：C++ 的访问级别由类体的 `public:` 标签统一控制，C++ 没有 行内 `private T x;` 语法，因此这里忽略 ； 需要切换访问级别时用 `Raw` 写访问标签。
#### `CodeBuilder::Property`（方法）

```cpp
CodeBuilder& Property(const String& type, const String& name)
```

写一个属性及其 get/set 访问器。

- 参数 `type`：属性类型。
- 参数 `name`：属性名。
- 返回：自身引用。
- 说明：C# 生成自动属性单行：`public T Name { get; set; }`。 C++ 没有属性语法，改为生成一对内联访问器：`T GetName() const` 与 `void SetName(const T& value)`，两者读写同名的成员 `name`； 该成员需由调用方另行用 `Field` 声明（或本来就在类里）。 访问器名由属性名首字母大写得到。
#### `CodeBuilder::Method`（方法）

```cpp
CodeBuilder& Method(const String& returnType, const String& name, const Collections::List<String>& parameters, const Collections::List<String>& bodyLines)
```

写一个方法定义。

- 参数 `returnType`：返回类型。
- 参数 `name`：方法名。
- 参数 `parameters`：参数列表，每项写成 `类型 名字`（C++ 的默认值、引用符由调用方写进字符串）。
- 参数 `bodyLines`：方法体，每项一行，按方法体缩进写出；为空则生成空方法体。
- 返回：自身引用。
- 说明：C# 前置 `public`；C++ 依赖类体的 `public:`，不再重复。
#### `CodeBuilder::Constructor`（方法）

```cpp
CodeBuilder& Constructor(const String& className, const Collections::List<String>& parameters, const Collections::List<String>& bodyLines)
```

写一个构造函数。

- 参数 `className`：类名，同时作为构造函数名。
- 参数 `parameters`：参数列表，写法同 `Method`。
- 参数 `bodyLines`：构造函数体，每项一行。
- 返回：自身引用。
- 说明：C# 写 `public Name(...)`；C++ 写 `Name(...)`。 不支持 C++ 的成员初始化列表，需要时把 `: a(1)` 拼进 的第一行之前，或用 `Raw` 手写整个构造函数。
#### `CodeBuilder::Comment`（方法）

```cpp
CodeBuilder& Comment(const String& text)
```

写单行注释。

- 参数 `text`：注释正文；含换行时逐行加前缀，为空时写一个 `//`。
- 返回：自身引用。
- 说明：C# 与 C++ 的行注释都是 `//`，因此两种语言下输出一致。 类内调用时：若上方已有成员，会先补一个空行把注释与上一成员隔开； 连续多次调用不会在注释之间插空行，紧跟其后的成员也不再补空行， 从而让注释紧贴它所描述的成员。
#### `CodeBuilder::Raw`（方法）

```cpp
CodeBuilder& Raw(const String& text)
```

原样追加一行文本（仅套用当前缩进）。

- 参数 `text`：行内容，不做任何改写。
- 返回：自身引用。
- 说明：不参与成员空行管理，适合写特性、访问标签、预处理指令等。
#### `CodeBuilder::Build`（方法）

```cpp
String Build()
```

取当前文本。

- 返回：完整源码；仍处于打开状态的类与命名空间会在副本上补齐右花括号， 因此结果始终是配平的。不重置状态，可重复调用且结果相同。
#### `CodeBuilder::Language`（方法）

```cpp
CodeLanguage Language() const noexcept
```

目标语言。

- 返回：构造时传入的语言。
#### `CodeBuilder::TotalLength`（方法）

```cpp
static SizeType TotalLength(const StringView* parts, SizeType count, StringView separator) noexcept
```

计算片段与分隔符拼接后的总字节数。

- 参数 `parts`：片段数组。
- 参数 `count`：片段个数。
- 参数 `separator`：片段间分隔符。
- 返回：总字节数；空指针或零片段返回 0。
#### `CodeBuilder::AppendParts`（方法）

```cpp
static SizeType AppendParts(const StringView* parts, SizeType count, StringView separator, String& output)
```

把片段按分隔符追加到已有 String（一次预留）。

- 参数 `parts`：片段数组。
- 参数 `count`：片段个数。
- 参数 `separator`：分隔符。
- 参数 `output`：目标字符串，保留原有内容。
- 返回：本次追加字节数。
#### `CodeBuilder::AppendQuoted`（方法）

```cpp
static SizeType AppendQuoted(StringView text, char quote, String& output)
```

追加带引号并双写内部引号的字面量。

- 参数 `text`：原始文本。
- 参数 `quote`：引用字符。
- 参数 `output`：目标字符串，保留原有内容。
- 返回：本次追加字节数。
#### `CodeBuilder::AppendLine`（方法）

```cpp
static SizeType AppendLine(StringView text, StringView eol, String& output)
```

追加一行文本与行尾符。

- 参数 `text`：行内容。
- 参数 `eol`：行尾符（如 "\\n" 或 "\\r\\n"）。
- 参数 `output`：目标字符串，保留原有内容。
- 返回：本次追加字节数。
#### `CodeBuilder::VarintSize`（方法）

```cpp
static SizeType VarintSize(UInt64 value) noexcept
```

LEB128 变长编码所需字节数。

- 参数 `value`：待编码无符号整数。
- 返回：字节数（1 到 10）。
#### `CodeBuilder::VarintEncode`（方法）

```cpp
static SizeType VarintEncode(UInt64 value, UInt8* output, SizeType capacity) noexcept
```

把无符号整数写入 LEB128 变长字节流。

- 参数 `value`：待编码整数。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：缓冲容量。
- 返回：写入字节数；容量不足返回 0。
#### `CodeBuilder::VarintDecode`（方法）

```cpp
static SizeType VarintDecode(const UInt8* data, SizeType length, UInt64& value) noexcept
```

解码 LEB128 变长无符号整数。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `value`：输出数值。
- 返回：消费字节数；数据不完整返回 0。
#### `CodeBuilder::SignedVarintEncode`（方法）

```cpp
static SizeType SignedVarintEncode(Int64 value, UInt8* output, SizeType capacity) noexcept
```

ZigZag + LEB128 编码有符号整数。

- 参数 `value`：待编码整数。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：缓冲容量。
- 返回：写入字节数；容量不足返回 0。
#### `CodeBuilder::SignedVarintDecode`（方法）

```cpp
static SizeType SignedVarintDecode(const UInt8* data, SizeType length, Int64& value) noexcept
```

解码 ZigZag + LEB128 有符号整数。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `value`：输出数值。
- 返回：消费字节数；数据不完整返回 0。
#### `IdentifierSanitizer`（类型）

```cpp
class IdentifierSanitizer final {
```

标识符处理：把任意文本清洗成合法标识符、判断关键字、生成不冲突的名字。

- 说明：只按 ASCII 判定：UTF-8 多字节序列的每个字节都会变成下划线并被折叠， 所以中文标识符最终会退化成一个 `_`。这是有意的取舍—— 生成的代码要能同时在 C# 与 MSVC/clang 的 C++ 下解析。
#### `IdentifierSanitizer::Sanitize`（方法）

```cpp
static String Sanitize(const String& text)
```

把任意文本转成合法标识符。

- 参数 `text`：源文本。
- 返回：非空标识符。
- 说明：规则： ASCII 字母、数字、下划线保留，其余字节一律替换为 `_`； 连续的 `_` 折叠成一个； 结果以数字开头时在前面补 `_`； 结果为空时返回 `_`。 例：`"9lives!"` → `"_9lives_"`，`"a b"` → `"a_b"`， `"名前"` → `"_"`。
#### `IdentifierSanitizer::IsKeyword`（方法）

```cpp
static bool IsKeyword(const String& text)
```

判断是否为 C# 或 C++ 关键字。

- 参数 `text`：待检查的文本，区分大小写。
- 返回：命中内置关键字表时 true。
- 说明：表里合并了两种语言的关键字（含 C++20 的 `concept`/`requires`/`co_await`、 C# 的 `string`/`var` 等）；对目标语言多余的项只会让清洗更保守， 不影响正确性。上下文关键字（如 C# 的 `async`）不在表内。
#### `IdentifierSanitizer::Unique`（方法）

```cpp
static String Unique(const String& base, const Collections::List<String>& existing)
```

在已有名字集合中生成不冲突的名字。

- 参数 `base`：基础名；为空时按 `_` 处理。
- 参数 `existing`：已占用的名字集合。
- 返回：未被占用时原样返回，否则依次尝试 `base_2`、`base_3`……直到不冲突；极端情况下（候选耗尽）返回基础名。
- 说明：例：`Unique("a", { "a", "a_2" })` 得到 `"a_3"`。 只做字面比较，不区分大小写、不做清洗，需要时先调用 `Sanitize`。
#### `IdentifierSanitizer::SwrBroadcastByte`（方法）

```cpp
static UInt64 SwrBroadcastByte(UInt8 value) noexcept
```

把单字节广播到 64 位字（SWAR 乘法，无循环）。

- 参数 `value`：源字节。
- 返回：8 个相同字节组成的 64 位字。
#### `IdentifierSanitizer::SwrPopCount`（方法）

```cpp
static SizeType SwrPopCount(UInt64 value) noexcept
```

SWAR 并行位计数（无 popcnt 指令依赖，可移植）。

- 参数 `value`：输入 64 位字。
- 返回：置位个数（0 到 64）。
#### `IdentifierSanitizer::SwrTrailingZeros`（方法）

```cpp
static SizeType SwrTrailingZeros(UInt64 value) noexcept
```

统计最低位连续零的个数；输入为 0 时返回 64。

- 参数 `value`：输入 64 位字。
- 返回：尾部零位个数。
#### `IdentifierSanitizer::SwrSwapBytes`（方法）

```cpp
static UInt64 SwrSwapBytes(UInt64 value) noexcept
```

SWAR 三阶段字节序反转（无内置 bswap 依赖）。

- 参数 `value`：输入 64 位字。
- 返回：字节序反转后的字。
#### `IdentifierSanitizer::SwrMaskLowBits`（方法）

```cpp
static UInt64 SwrMaskLowBits(UInt32 bits) noexcept
```

无分支生成低 bits 位全 1 掩码（bits 不小于 64 时返回全 1）。

- 参数 `bits`：掩码位数。
- 返回：低位连续置位掩码。
#### `CodeSnippet`（类型）

```cpp
struct CodeSnippet {
```

一段带语言标签的源码文本，可直接转成 Markdown 围栏代码块。

#### `CodeSnippet::Language`（字段）

```cpp
String Language
```

语言标签，如 `csharp`、`cpp`、`json`；可为空。

#### `CodeSnippet::Text`（字段）

```cpp
String Text
```

片段正文，按原样保留（含缩进与换行）。

#### `CodeSnippet::ToMarkdown`（方法）

```cpp
String ToMarkdown() const
```

转成 Markdown 围栏代码块。

- 返回：````Language`、正文、````` 三段；正文末尾没有换行时补一个， 正文为空时得到 ````Language` 与紧接的 ````` 两行。
- 说明：不校验语言标签是否合法，也不转义正文中的反引号。
## ASL/CodeDom/CodeDom.h

#### `BlankLine`（类型）

```cpp
class BlankLine final {
```

代码文本行尾空白与空行折叠工具。

#### `BlankLine::BlankLine`（方法）

```cpp
BlankLine()
```

静态类，禁止实例化。

#### `BlankLine::TrimTrailingWhitespace`（方法）

```cpp
static SizeType TrimTrailingWhitespace(StringView source, String& output)
```

移除每行行尾的空格与制表并统一换行为 LF。

- 参数 `source`：源码视图。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：输出字节数。
#### `BlankLine::CollapseBlankLines`（方法）

```cpp
static SizeType CollapseBlankLines(StringView source, SizeType maxBlank, String& output)
```

折叠连续空行到最多 maxBlank 行（统一输出 LF）。

- 参数 `source`：输入文本。
- 参数 `maxBlank`：允许连续空行数，0 表示不留空行。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：输出字节数。
#### `BlankLine::Clean`（方法）

```cpp
static SizeType Clean(StringView source, SizeType maxBlank, String& output)
```

先裁剪行尾空白再折叠连续空行。

- 参数 `source`：输入文本。
- 参数 `maxBlank`：允许连续空行数。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：输出字节数。
#### `BlankLine::CountBlankLines`（方法）

```cpp
static SizeType CountBlankLines(StringView source) noexcept
```

统计仅含空格或制表的行数。

- 参数 `source`：输入文本。
- 返回：空行数；空文本返回 0。
#### `CodeIdentifier`（类型）

```cpp
class CodeIdentifier final {
```

ASCII 标识符分类、转换与净化工具。

#### `CodeIdentifier::CodeIdentifier`（方法）

```cpp
CodeIdentifier()
```

静态类，禁止实例化。

#### `CodeIdentifier::IsStart`（方法）

```cpp
static bool IsStart(char ch) noexcept
```

判断字节能否作为标识符首字符（字母或下划线）。

- 参数 `ch`：字节。
- 返回：ASCII 字母或 '_' 返回 true。
#### `CodeIdentifier::IsPart`（方法）

```cpp
static bool IsPart(char ch) noexcept
```

判断字节能否作为标识符后续字符（字母、数字或下划线）。

- 参数 `ch`：字节。
- 返回：首字符集合或数字返回 true。
#### `CodeIdentifier::IsIdentifier`（方法）

```cpp
static bool IsIdentifier(StringView text) noexcept
```

判断文本是否为合法 ASCII 标识符。

- 参数 `text`：候选文本。
- 返回：非空、首字节合法且其余字节均为后续字符返回 true。
#### `CodeIdentifier::ToSnakeCase`（方法）

```cpp
static void ToSnakeCase(StringView text, String& output)
```

转换为 snake_case（小写加下划线）。

- 参数 `text`：输入标识符，可含驼峰与分隔符。
- 参数 `output`：输出（调用前清空）。
#### `CodeIdentifier::ToPascalCase`（方法）

```cpp
static void ToPascalCase(StringView text, String& output)
```

按分隔符分词并转为首字母大写的 PascalCase。

- 参数 `text`：输入文本（分隔符可为 _ - 空格 . /）。
- 参数 `output`：输出（调用前清空）。
#### `CodeIdentifier::Sanitize`（方法）

```cpp
static void Sanitize(StringView text, String& output, char replacement = '_')
```

把任意文本净化为合法标识符（非法字符替换为指定字符）。

- 参数 `text`：输入文本。
- 参数 `output`：输出（调用前清空）。
- 参数 `replacement`：非法字符替换字符，默认下划线。
#### `CodeIdentifier::WelfordUpdate`（方法）

```cpp
static void WelfordUpdate(double& mean, double& m2, SizeType& count, double sample) noexcept
```

Welford 单遍在线方差状态更新（数值稳定）。

- 参数 `mean`：当前均值（原地更新）。
- 参数 `m2`：平方差累加（原地更新）。
- 参数 `count`：样本数（原地更新）。
- 参数 `sample`：新样本。
- 返回：无返回值。
#### `CodeIdentifier::WelfordVariance`（方法）

```cpp
static double WelfordVariance(double m2, SizeType count) noexcept
```

由 Welford 状态得到样本方差。

- 参数 `m2`：平方差累加。
- 参数 `count`：样本数。
- 返回：样本方差；样本不足两个返回 0。
#### `CodeIdentifier::ApproxQuantile`（方法）

```cpp
static double ApproxQuantile(const double* data, SizeType length, double quantile) noexcept
```

最近秩分位数近似（要求输入已排序，不做插值）。

- 参数 `data`：已排序数组。
- 参数 `length`：元素个数。
- 参数 `quantile`：分位比例，0 到 1。
- 返回：近似分位数；空数组返回 0。
#### `CodeIdentifier::StreamingEma`（方法）

```cpp
static double StreamingEma(double& ema, double sample, double alpha) noexcept
```

单遍指数移动平均更新（alpha 在 0 到 1 之间）。

- 参数 `ema`：当前 EMA（原地更新）。
- 参数 `sample`：新样本。
- 参数 `alpha`：平滑系数。
- 返回：更新后的 EMA。
#### `CodeIdentifier::MinMaxScan`（方法）

```cpp
static void MinMaxScan(const double* data, SizeType length, double& low, double& high) noexcept
```

单遍扫描同时给出最小值和最大值。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `low`：输出最小值。
- 参数 `high`：输出最大值。
- 返回：无返回值；空数组输出 0。
#### `CodeNamespaceOps`（类型）

```cpp
class CodeNamespaceOps final {
```

点分命名空间校验与分段工具。

#### `CodeNamespaceOps::CodeNamespaceOps`（方法）

```cpp
CodeNamespaceOps()
```

静态类，禁止实例化。

#### `CodeNamespaceOps::IsValidSegment`（方法）

```cpp
static bool IsValidSegment(StringView segment) noexcept
```

判断段是否为合法标识符（字母或下划线开头）。

- 参数 `segment`：段视图。
- 返回：合法返回 true。
#### `CodeNamespaceOps::IsValid`（方法）

```cpp
static bool IsValid(StringView ns) noexcept
```

判断点分命名空间是否合法。

- 参数 `ns`：命名空间视图；空串视为全局命名空间。
- 返回：所有段均合法返回 true；含空段或非法字符返回 false。
#### `CodeNamespaceOps::CountSegments`（方法）

```cpp
static SizeType CountSegments(StringView ns) noexcept
```

统计命名空间段数。

- 参数 `ns`：命名空间视图。
- 返回：段数；空串返回 0。
#### `CodeNamespaceOps::SegmentAt`（方法）

```cpp
static bool SegmentAt(StringView ns, SizeType index, StringView& segment) noexcept
```

提取指定序号的命名空间段视图。

- 参数 `ns`：命名空间视图。
- 参数 `index`：0 基段序号。
- 参数 `segment`：成功时写入段视图。
- 返回：序号有效返回 true。
#### `CodeNamespaceOps::Join`（方法）

```cpp
static SizeType Join(const StringView* segments, SizeType count, String& output)
```

用点连接命名空间段数组。

- 参数 `segments`：段数组。
- 参数 `count`：段个数。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：输出字节数。
#### `CodeRegion`（类型）

```cpp
class CodeRegion final {
```

#region/#endregion 指令扫描工具。

#### `CodeRegion::CodeRegion`（方法）

```cpp
CodeRegion()
```

静态类，禁止实例化。

#### `CodeRegion::IsDirectiveLine`（方法）

```cpp
static bool IsDirectiveLine(StringView line, bool& isRegion) noexcept
```

识别单行是否为 #region 或 #endregion 指令。

- 参数 `line`：单行文本（不含行尾）。
- 参数 `isRegion`：成功时写入是否为 #region；#endregion 为 false。
- 返回：是区域指令返回 true；普通行返回 false。
#### `CodeRegion::Balance`（方法）

```cpp
static bool Balance(StringView text, SizeType& maxDepth, SizeType& unmatchedLine) noexcept
```

扫描区域嵌套深度并检查配对。

- 参数 `text`：源码文本。
- 参数 `maxDepth`：写入观察到的最大嵌套深度。
- 参数 `unmatchedLine`：失败时写入失配的 1 基行号；成功为 0。
- 返回：配对返回 true；多余 #endregion 或末尾未闭合返回 false。
#### `CodeRegion::CountRegions`（方法）

```cpp
static SizeType CountRegions(StringView text) noexcept
```

统计 #region 指令的总个数（含未闭合）。

- 参数 `text`：源码文本。
- 返回：#region 行数。
#### `CodeRegion::Quantize4`（方法）

```cpp
static UInt8 Quantize4(UInt8 value) noexcept
```

将 8 位通道量化到 16 级近似色阶（损失色深）。

- 参数 `value`：输入通道值。
- 返回：量化后的通道值。
#### `CodeRegion::Quantize5`（方法）

```cpp
static UInt8 Quantize5(UInt8 value) noexcept
```

将 8 位通道量化到 32 级近似色阶（损失色深）。

- 参数 `value`：输入通道值。
- 返回：量化后的通道值。
#### `CodeRegion::ApproxSrgbLuma`（方法）

```cpp
static UInt8 ApproxSrgbLuma(UInt8 red, UInt8 green, UInt8 blue) noexcept
```

定点近似感知亮度（77R + 150G + 29B 右移 8 位）。

- 参数 `red`：红通道。
- 参数 `green`：绿通道。
- 参数 `blue`：蓝通道。
- 返回：近似亮度（0 到 255）。
#### `CodeRegion::BlendHalf`（方法）

```cpp
static UInt16 BlendHalf(UInt16 left, UInt16 right) noexcept
```

无溢出取平均（适合 16 位通道或深度值）。

- 参数 `left`：左侧值。
- 参数 `right`：右侧值。
- 返回：平均值。
#### `CodeRegion::ApproxDecibel`（方法）

```cpp
static double ApproxDecibel(double ratio) noexcept
```

基于 2 的对数近似分贝值（20*log10(ratio)，约 1e-3 误差）。

- 参数 `ratio`：正幅值比。
- 返回：近似分贝值；非正数返回 -300。
#### `CommentStrip`（类型）

```cpp
class CommentStrip final {
```

C/C++ 风格注释剥离、检测与计数工具。

#### `CommentStrip::CommentStrip`（方法）

```cpp
CommentStrip()
```

静态类，禁止实例化。

#### `CommentStrip::Strip`（方法）

```cpp
static SizeType Strip(StringView source, String& output)
```

剥离源码中的 // 与 /* */ 注释，保留字符串字面量与换行。

- 参数 `source`：源码文本。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：输出字节数。
#### `CommentStrip::HasComments`（方法）

```cpp
static bool HasComments(StringView source) noexcept
```

判断源码中是否存在位于字面量之外的注释。

- 参数 `source`：源码文本。
- 返回：存在至少一个注释返回 true。
#### `CommentStrip::CountComments`（方法）

```cpp
static SizeType CountComments(StringView source) noexcept
```

统计源码中注释块的个数（连续 // 行算一个块）。

- 参数 `source`：源码文本。
- 返回：注释起始个数；字面量内的标记不计入。
#### `CommentStrip::Crc32Bitwise`（方法）

```cpp
static UInt32 Crc32Bitwise(const UInt8* data, SizeType length) noexcept
```

逐位 CRC-32（反射多项式 0xEDB88320，无查表内存）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：CRC-32 校验值。
#### `CommentStrip::Crc16Bitwise`（方法）

```cpp
static UInt16 Crc16Bitwise(const UInt8* data, SizeType length) noexcept
```

逐位 CRC-16/IBM（反射多项式 0xA001）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：CRC-16 校验值。
#### `CommentStrip::Adler32Lite`（方法）

```cpp
static UInt32 Adler32Lite(const UInt8* data, SizeType length) noexcept
```

Adler-32 滚动校验（模 65521）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：Adler-32 校验值。
#### `CommentStrip::Fletcher16Lite`（方法）

```cpp
static UInt16 Fletcher16Lite(const UInt8* data, SizeType length) noexcept
```

Fletcher-16 校验（模 255）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：Fletcher-16 校验值。
#### `CommentStrip::Xor8Lite`（方法）

```cpp
static UInt8 Xor8Lite(const UInt8* data, SizeType length) noexcept
```

8 位异或折叠校验（极简完整性检测）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：异或校验字节。
#### `DiagnosticFormat`（类型）

```cpp
class DiagnosticFormat final {
```

编译器诊断文本格式化与前缀解析工具。

#### `DiagnosticFormat::DiagnosticFormat`（方法）

```cpp
DiagnosticFormat()
```

静态类，禁止实例化。

#### `DiagnosticFormat::IsSeverity`（方法）

```cpp
static bool IsSeverity(StringView token, bool& isError) noexcept
```

识别 error/warning 级别词。

- 参数 `token`：级别词。
- 参数 `isError`：成功时写入是否为 error。
- 返回：识别成功返回 true。
#### `DiagnosticFormat::Format`（方法）

```cpp
static SizeType Format(UInt32 line, UInt32 column, bool isError, StringView code, StringView message, String& output)
```

格式化诊断前缀与消息。

- 参数 `line`：1 基行号。
- 参数 `column`：1 基列号。
- 参数 `isError`：true 写 error，false 写 warning。
- 参数 `code`：诊断编号，可为空。
- 参数 `message`：诊断消息。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：输出字节数。
#### `DiagnosticFormat::TryParsePrefix`（方法）

```cpp
static bool TryParsePrefix(StringView text, UInt32& line, UInt32& column, bool& isError, StringView& rest) noexcept
```

解析诊断行前缀 line:col: error/warning: 并提取剩余消息。

- 参数 `text`：诊断行。
- 参数 `line`：成功时写入行号。
- 参数 `column`：成功时写入列号。
- 参数 `isError`：成功时写入级别。
- 参数 `rest`：成功时写入级别后的剩余文本视图。
- 返回：前缀合法返回 true；否则返回 false 且不改输出。
#### `EmitterBuffer`（类型）

```cpp
class EmitterBuffer final {
```

绑定外部定长缓冲的代码输出器。

#### `EmitterBuffer::EmitterBuffer`（方法）

```cpp
EmitterBuffer() noexcept
```

构造未绑定的输出器。

#### `EmitterBuffer::Bind`（方法）

```cpp
bool Bind(char* buffer, SizeType capacity) noexcept
```

绑定可写字符数组并重置状态。

- 参数 `buffer`：目标字符数组。
- 参数 `capacity`：容量。
- 返回：参数合法返回 true。
#### `EmitterBuffer::Clear`（方法）

```cpp
void Clear() noexcept
```

清空输出长度与溢出标记。

#### `EmitterBuffer::Length`（方法）

```cpp
SizeType Length() const noexcept
```

已写入字符数（截断前的请求不计）。

- 返回：缓冲内字符数。
#### `EmitterBuffer::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

缓冲容量。

- 返回：绑定容量；未绑定为 0。
#### `EmitterBuffer::IsOverflow`（方法）

```cpp
bool IsOverflow() const noexcept
```

是否曾发生容量不足。

- 返回：发生截断或写入失败返回 true。
#### `EmitterBuffer::Write`（方法）

```cpp
SizeType Write(StringView text) noexcept
```

追加字符串视图。

- 参数 `text`：待写入文本。
- 返回：实际写入字符数；未绑定返回 0。
#### `EmitterBuffer::WriteChar`（方法）

```cpp
bool WriteChar(char ch) noexcept
```

追加单个字符。

- 参数 `ch`：字符。
- 返回：成功写入返回 true；容量不足或空指针返回 false。
#### `EmitterBuffer::WriteIndent`（方法）

```cpp
SizeType WriteIndent(SizeType level, SizeType width = 4, char fill = ' ') noexcept
```

写入 level×width 个缩进字符。

- 参数 `level`：缩进层数。
- 参数 `width`：每层字符数。
- 参数 `fill`：缩进字符。
- 返回：实际写入字符数。
#### `EmitterBuffer::ToString`（方法）

```cpp
String ToString() const
```

写出当前缓冲内容到 String。

- 返回：长度为 Length() 的字符串；未绑定返回空串。
#### `EscapeIdentifier`（类型）

```cpp
class EscapeIdentifier final {
```

多语言代码标识符转义与还原工具。

#### `EscapeIdentifier::EscapeIdentifier`（方法）

```cpp
EscapeIdentifier()
```

静态类，禁止实例化。

#### `EscapeIdentifier::IsCSharpKeyword`（方法）

```cpp
static bool IsCSharpKeyword(StringView name) noexcept
```

判断标识符是否为常见 C# 保留关键字。

- 参数 `name`：标识符。
- 返回：命中关键字返回 true。
#### `EscapeIdentifier::EscapeCSharp`（方法）

```cpp
static SizeType EscapeCSharp(StringView name, String& output)
```

按 C# 规则输出标识符（关键字或数字开头加 @）。

- 参数 `name`：原始标识符。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：输出字节数。
#### `EscapeIdentifier::EscapeSql`（方法）

```cpp
static SizeType EscapeSql(StringView name, String& output)
```

按 SQL Server 规则以 [ ] 包裹并双写 ]。

- 参数 `name`：原始标识符。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：输出字节数。
#### `EscapeIdentifier::EscapeBacktick`（方法）

```cpp
static SizeType EscapeBacktick(StringView name, String& output)
```

以反引号包裹并双写内部反引号（MySQL/TypeScript 风格）。

- 参数 `name`：原始标识符。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：输出字节数。
#### `EscapeIdentifier::Unquote`（方法）

```cpp
static bool Unquote(StringView quoted, char openQuote, char closeQuote, String& output)
```

还原成对引用并把双写引号合并为单个。

- 参数 `quoted`：已引用文本。
- 参数 `openQuote`：起始引用字符。
- 参数 `closeQuote`：结束引用字符；内部双写时同样使用该字符。
- 参数 `output`：输出字符串，先清空后写入；未配对时保持不变。
- 返回：配对合法返回 true；首尾引号不匹配返回 false。
#### `ExpressionDepth`（类型）

```cpp
class ExpressionDepth final {
```

表达式括号平衡、深度与配对定位工具。

#### `ExpressionDepth::ExpressionDepth`（方法）

```cpp
ExpressionDepth()
```

静态类，禁止实例化。

#### `ExpressionDepth::MaxDepth`（方法）

```cpp
static bool MaxDepth(StringView text, SizeType& maxDepth, SizeType& mismatchPos) noexcept
```

扫描括号最大深度并检查配对。

- 参数 `text`：表达式文本。
- 参数 `maxDepth`：成功或失败时写入已观察到的最大深度。
- 参数 `mismatchPos`：失败时写入失配下标；成功写入 text.Length()。
- 返回：全部配对返回 true；多余右括号或结束时仍有未闭合返回 false。
#### `ExpressionDepth::IsBalanced`（方法）

```cpp
static bool IsBalanced(StringView text) noexcept
```

判断表达式括号是否平衡。

- 参数 `text`：表达式文本。
- 返回：配对返回 true。
#### `ExpressionDepth::CountPairs`（方法）

```cpp
static SizeType CountPairs(StringView text, char open, char close) noexcept
```

统计某种括号的有效配对数量。

- 参数 `text`：表达式文本。
- 参数 `open`：左括号字符。
- 参数 `close`：右括号字符。
- 返回：配对数；字符串字面量内不计入。
#### `ExpressionDepth::FindMatching`（方法）

```cpp
static bool FindMatching(StringView text, SizeType openPos, SizeType& closePos) noexcept
```

查找与 openPos 处左括号配对的右括号下标。

- 参数 `text`：表达式文本。
- 参数 `openPos`：左括号下标。
- 参数 `closePos`：成功时写入右括号下标。
- 返回：找到匹配右括号返回 true；越界或不是左括号返回 false。
#### `GeneratedFileEntry`（类型）

```cpp
struct GeneratedFileEntry {
```

单个生成文件的路径与内容指纹。

#### `GeneratedFileEntry::Path`（字段）

```cpp
StringView Path
```

输出路径视图。

#### `GeneratedFileEntry::Hash`（字段）

```cpp
UInt64 Hash
```

内容指纹（如 FNV-1a 64 位）。

#### `GeneratedFileMap`（类型）

```cpp
class GeneratedFileMap final {
```

有序生成文件指纹表查询与更新工具。

#### `GeneratedFileMap::GeneratedFileMap`（方法）

```cpp
GeneratedFileMap()
```

静态类，禁止实例化。

#### `GeneratedFileMap::ComparePath`（方法）

```cpp
static Int32 ComparePath(StringView left, StringView right) noexcept
```

比较两个路径的无符号字节序。

- 参数 `left`：左路径。
- 参数 `right`：右路径。
- 返回：-1、0 或 1。
#### `GeneratedFileMap::IsSorted`（方法）

```cpp
static bool IsSorted(const GeneratedFileEntry* entries, SizeType count) noexcept
```

判断指纹表是否按路径升序。

- 参数 `entries`：指纹表。
- 参数 `count`：条目数。
- 返回：升序或空表返回 true。
#### `GeneratedFileMap::Find`（方法）

```cpp
static bool Find(const GeneratedFileEntry* entries, SizeType count, StringView path, UInt64& hash) noexcept
```

按路径二分查找指纹。

- 参数 `entries`：升序指纹表。
- 参数 `count`：条目数。
- 参数 `path`：目标路径。
- 参数 `hash`：成功时写入指纹。
- 返回：找到返回 true。
#### `GeneratedFileMap::Upsert`（方法）

```cpp
static SizeType Upsert(GeneratedFileEntry* entries, SizeType& count, SizeType capacity, StringView path, UInt64 hash) noexcept
```

更新已有路径指纹或按序插入新路径。

- 参数 `entries`：升序指纹表数组。
- 参数 `count`：当前条目数，插入成功时加 1。
- 参数 `capacity`：数组容量。
- 参数 `path`：文件路径。
- 参数 `hash`：新指纹。
- 返回：写入下标；表满或参数非法时返回当前 count 且不修改。
#### `GeneratedFileMap::ChangedCount`（方法）

```cpp
static SizeType ChangedCount( const GeneratedFileEntry* oldEntries, SizeType oldCount, const GeneratedFileEntry* newEntries, SizeType newCount) noexcept
```

统计新指纹表中新增或指纹变化的文件数。

- 参数 `oldEntries`：上一轮升序指纹表。
- 参数 `oldCount`：上一轮条目数。
- 参数 `newEntries`：本轮升序指纹表。
- 参数 `newCount`：本轮条目数。
- 返回：需要重新生成的文件数；空指针返回 0。
#### `IncludeGuard`（类型）

```cpp
class IncludeGuard final {
```

include guard 生成与识别工具。

#### `IncludeGuard::IncludeGuard`（方法）

```cpp
IncludeGuard()
```

静态类，禁止实例化。

#### `IncludeGuard::BuildGuard`（方法）

```cpp
static String BuildGuard(StringView path)
```

按路径生成保护宏名（大写、非字母数字折成单下划线并追加 _H）。

- 参数 `path`：文件路径（/ 或 \ 均可）。
- 返回：保护宏名；空路径返回 "HEADER_H"。
#### `IncludeGuard::Detect`（方法）

```cpp
static bool Detect(StringView source, String& guard)
```

从源码中检测配对的 #ifndef / #define 保护宏。

- 参数 `source`：源码文本。
- 参数 `guard`：输出保护宏名；未找到时为空。
- 返回：找到并配对成功返回 true。
#### `IndentStack`（类型）

```cpp
class IndentStack final {
```

绑定外部数组的缩进作用域栈。

#### `IndentStack::IndentStack`（方法）

```cpp
IndentStack() noexcept
```

构造未绑定的缩进栈。

#### `IndentStack::Bind`（方法）

```cpp
bool Bind(UInt32* steps, SizeType capacity) noexcept
```

绑定作用域数组并清空栈。

- 参数 `steps`：每层缩进增量数组。
- 参数 `capacity`：最大嵌套层数。
- 返回：参数合法返回 true。
#### `IndentStack::Clear`（方法）

```cpp
void Clear() noexcept
```

清空所有缩进层。

#### `IndentStack::Depth`（方法）

```cpp
SizeType Depth() const noexcept
```

当前嵌套层数。

- 返回：活动作用域数。
#### `IndentStack::TotalSteps`（方法）

```cpp
UInt32 TotalSteps() const noexcept
```

当前总缩进增量。

- 返回：各层增量之和。
#### `IndentStack::IndentColumns`（方法）

```cpp
SizeType IndentColumns(UInt32 width) const noexcept
```

按每层字符宽度计算当前缩进空格数。

- 参数 `width`：每层宽度。
- 返回：total_ × width。
#### `IndentStack::Push`（方法）

```cpp
bool Push(UInt32 step = 1) noexcept
```

压入一层缩进增量。

- 参数 `step`：该层增量，0 表示不增加缩进。
- 返回：未绑定或栈满返回 false。
#### `IndentStack::Pop`（方法）

```cpp
bool Pop(UInt32& step) noexcept
```

弹出栈顶缩进层。

- 参数 `step`：成功时写入弹出层的增量。
- 返回：栈非空返回 true。
#### `IndentStack::Peek`（方法）

```cpp
bool Peek(UInt32& step) const noexcept
```

读取栈顶缩进增量。

- 参数 `step`：成功时写入增量。
- 返回：栈非空返回 true。
#### `IndentWriter`（类型）

```cpp
class IndentWriter final {
```

带缩进层级的文本构建器。

#### `IndentWriter::IndentWriter`（方法）

```cpp
explicit IndentWriter(StringView indentUnit = StringView(" ")) : unit_(indentUnit)
```

构造写入器并设置每级缩进单元。

- 参数 `indentUnit`：每级缩进内容，默认 4 个空格。
#### `IndentWriter::Push`（方法）

```cpp
void Push() noexcept
```

进入更深的缩进层级。

#### `IndentWriter::Pop`（方法）

```cpp
void Pop() noexcept
```

退回上一级缩进（层级不会小于 0）。

#### `IndentWriter::Level`（方法）

```cpp
UInt32 Level() const noexcept
```

当前缩进层级。

- 返回：非负层级值。
#### `IndentWriter::SetLevel`（方法）

```cpp
void SetLevel(UInt32 level) noexcept
```

直接设置缩进层级。

- 参数 `level`：新的层级值。
#### `IndentWriter::Line`（方法）

```cpp
void Line(StringView text)
```

按当前层级写出一行（空文本仅输出换行）。

- 参数 `text`：行内容（不含换行）。
#### `IndentWriter::Raw`（方法）

```cpp
void Raw(StringView text)
```

不缩进地追加原始片段（用于已有排版的片段或多行文本）。

- 参数 `text`：原始文本。
#### `IndentWriter::Blank`（方法）

```cpp
void Blank()
```

追加空白行（一个换行）。

#### `IndentWriter::Clear`（方法）

```cpp
void Clear() noexcept
```

清空内容与缩进层级（保留缩进单元设置）。

#### `IndentWriter::Text`（方法）

```cpp
const String& Text() const noexcept
```

当前输出内容只读引用。

- 返回：已写文本。
#### `IndentWriter::Size`（方法）

```cpp
SizeType Size() const noexcept
```

当前输出字节长度。

- 返回：字节数。
#### `Keyword`（类型）

```cpp
class Keyword final {
```

C 与 C++ 关键字识别工具。

#### `Keyword::Keyword`（方法）

```cpp
Keyword()
```

静态类，禁止实例化。

#### `Keyword::IsCKeyword`（方法）

```cpp
static bool IsCKeyword(StringView word) noexcept
```

判断是否为 C11 关键字。

- 参数 `word`：候选标识符。
- 返回：是 C 关键字返回 true。
#### `Keyword::IsCPlusPlusKeyword`（方法）

```cpp
static bool IsCPlusPlusKeyword(StringView word) noexcept
```

判断是否为 C++20 关键字（含替代记号）。

- 参数 `word`：候选标识符。
- 返回：是 C++ 关键字返回 true。
#### `Keyword::IsReserved`（方法）

```cpp
static bool IsReserved(StringView word, bool cplusplus) noexcept
```

按语言判断是否为保留字。

- 参数 `word`：候选标识符。
- 参数 `cplusplus`：true 按 C++20，false 按 C11。
- 返回：是保留字返回 true。
#### `Keyword::IsIdentifier`（方法）

```cpp
static bool IsIdentifier(StringView word) noexcept
```

判断是否为合法 C/C++ 标识符（关键字不另行排除）。

- 参数 `word`：候选文本。
- 返回：首字符非数字且全部为字母数字下划线返回 true。
#### `SourceLineTable`（类型）

```cpp
class SourceLineTable final {
```

源码行起始表构建与偏移定位工具。

#### `SourceLineTable::SourceLineTable`（方法）

```cpp
SourceLineTable()
```

静态类，禁止实例化。

#### `SourceLineTable::LineCount`（方法）

```cpp
static SizeType LineCount(StringView source) noexcept
```

统计源码行数（以 \n 分段）。

- 参数 `source`：源码文本。
- 返回：行数；空文本返回 0。
#### `SourceLineTable::BuildLineStarts`（方法）

```cpp
static SizeType BuildLineStarts(StringView source, SizeType* starts, SizeType capacity) noexcept
```

构建每行起始字节偏移数组。

- 参数 `source`：源码文本。
- 参数 `starts`：输出数组，写入 min(总行数, capacity) 项。
- 参数 `capacity`：输出数组容量。
- 返回：源码总行数（可能大于已写入项数）；空文本返回 0。
#### `SourceLineTable::Locate`（方法）

```cpp
static bool Locate(const SizeType* starts, SizeType lineCount, StringView source, SizeType offset, SizeType& line, SizeType& column) noexcept
```

把字节偏移定位为 0 基行号与列号。

- 参数 `starts`：行起始偏移数组。
- 参数 `lineCount`：数组中有效行数。
- 参数 `source`：源码文本，用于钳制偏移。
- 参数 `offset`：字节偏移，超过源码长度时按末尾处理。
- 参数 `line`：输出 0 基行号。
- 参数 `column`：输出 0 基列号（字节偏移减行首）。
- 返回：定位成功返回 true；starts 为空或 lineCount 为 0 返回 false。
#### `SourceLineTable::LineLength`（方法）

```cpp
static SizeType LineLength(StringView source, SizeType lineStart) noexcept
```

返回从指定行首到行界（不含 \r 与 \n）的字节数。

- 参数 `source`：源码文本。
- 参数 `lineStart`：行起始字节偏移。
- 返回：行内容字节数；越界或空行返回 0。
#### `TypeRefFormat`（类型）

```cpp
class TypeRefFormat final {
```

泛型类型名拆解与格式化工具。

#### `TypeRefFormat::TypeRefFormat`（方法）

```cpp
TypeRefFormat()
```

静态类，禁止实例化。

#### `TypeRefFormat::SplitArity`（方法）

```cpp
static bool SplitArity(StringView name, StringView& baseName, SizeType& arity) noexcept
```

拆解 CLR 风格反引号元数（如 List`1 → List、1）。

- 参数 `name`：类型名。
- 参数 `baseName`：成功时写入去元数的名称。
- 参数 `arity`：成功时写入元数；无反引号为 0。
- 返回：合法返回 true；空输入或非法数字返回 false。
#### `TypeRefFormat::CountTopLevelCommas`（方法）

```cpp
static SizeType CountTopLevelCommas(StringView text) noexcept
```

统计尖括号嵌套中的顶层逗号个数。

- 参数 `text`：类型参数列表文本。
- 返回：顶层逗号个数；括号未配对时仍按深度统计。
#### `TypeRefFormat::Format`（方法）

```cpp
static SizeType Format(StringView ns, StringView name, const StringView* arguments, SizeType argumentCount, String& output)
```

格式化命名空间、类型名与可选泛型实参列表。

- 参数 `ns`：命名空间，可为空。
- 参数 `name`：类型名。
- 参数 `arguments`：泛型实参视图数组，可为空。
- 参数 `argumentCount`：泛型实参个数。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：输出字节数。
#### `TypeRefFormat::JoinArguments`（方法）

```cpp
static SizeType JoinArguments(const StringView* names, SizeType count, String& output)
```

用 ", " 连接多个类型名。

- 参数 `names`：类型名数组。
- 参数 `count`：元素个数。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：输出字节数。
## ASL/CodeDom/CodeFormatter.h

#### `CodeBraceStyle`（类型）

```cpp
enum class CodeBraceStyle : UInt8 {
```

大括号风格。

#### `Allman`（枚举值）

```cpp
Allman = 0
```

左大括号另起一行。

#### `Knr`（枚举值）

```cpp
Knr = 1
```

左大括号跟在语句末尾。

#### `CodeFormatterOptions`（类型）

```cpp
struct CodeFormatterOptions final {
```

格式化选项。

#### `CodeFormatterOptions::IndentWidth`（字段）

```cpp
UInt32 IndentWidth = 4
```

每级缩进空格数。

#### `CodeFormatterOptions::BraceStyle`（字段）

```cpp
CodeBraceStyle BraceStyle = CodeBraceStyle::Allman
```

大括号风格。

#### `CodeFormatterOptions::MaxBlankLines`（字段）

```cpp
UInt32 MaxBlankLines = 1
```

连续空行最多保留几行（0 表示删除所有空行）。

#### `CodeFormatterOptions::SpaceAfterComma`（字段）

```cpp
bool SpaceAfterComma = true
```

逗号后是否补一个空格。

#### `CodeFormatter`（类型）

```cpp
class CodeFormatter final {
```

确定性代码格式化器。

#### `CodeFormatter::Format`（方法）

```cpp
static String Format(StringView source, const CodeFormatterOptions& options = CodeFormatterOptions{})
```

格式化一段 C 风格源码。

- 参数 `source`：源码文本。
- 参数 `options`：格式选项。
- 返回：格式化后的文本；空输入返回空串。
## ASL/CodeDom/CodeTextPerfKernels.h

#### `CodeTextPerfKernels`（类型）

```cpp
class CodeTextPerfKernels final {
```

代码文本扫描与标识符内核。

#### `CodeTextPerfKernels::CodeTextPerfKernels`（方法）

```cpp
CodeTextPerfKernels()
```

静态类，禁止实例化。

#### `CodeTextPerfKernels::CodeTextPerfKernelsCountAsciiClasses`（方法）

```cpp
static void CodeTextPerfKernelsCountAsciiClasses(const UInt8* data, SizeType length, SizeType* classes) noexcept
```

单遍统计 ASCII 数字/大写/小写/空白数量（AVX2 32 字节比较，对比多趟分支遍历）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `classes`：4 项输出计数。
- 返回：无。
#### `CodeTextPerfKernels::CodeTextPerfKernelsFindFirstInSet`（方法）

```cpp
static SizeType CodeTextPerfKernelsFindFirstInSet(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count) noexcept
```

在字节流中定位首个属于候选集合的位置（AVX2 双半字节查表 / SSE2 多候选 / 位图兜底）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `candidates`：候选字节集合。
- 参数 `count`：候选个数。
- 返回：首个命中下标；未命中返回 length。
#### `CodeTextPerfKernels::CodeTextPerfKernelsCountByte`（方法）

```cpp
static SizeType CodeTextPerfKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
```

统计缓冲区中目标字节出现次数（AVX2 32 字节比较 + SWAR 兜底，无分支）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `target`：目标字节。
- 返回：目标字节出现次数。
## ASL/CodeDom/CommentHeaderFormat.h

#### `CommentHeaderFormat`（类型）

```cpp
class CommentHeaderFormat final {
```

文件头注释格式化工具。

#### `CommentHeaderFormat::CommentHeaderFormat`（方法）

```cpp
CommentHeaderFormat()
```

静态类，禁止实例化。

#### `CommentHeaderFormat::Format`（方法）

```cpp
static SizeType Format(StringView title, StringView author, UInt32 year, String& output)
```

生成标准文件头注释。

- 参数 `title`：文件标题（非空且不含换行）。
- 参数 `author`：作者（不含换行）。
- 参数 `year`：版权年份。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数；参数非法返回 0。
## ASL/CodeDom/Compiler.h

#### `CodeDomException`（类型）

```cpp
class CodeDomException : public Runtime::SystemException {
```

类型 `CodeDomException`：职责与用法见下列公开成员。

#### `CodeDomException::CodeDomException`（方法）

```cpp
explicit CodeDomException(String text) noexcept : Runtime::SystemException(std::move(text))
```

提供 `CodeDomException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeExpression`（类型）

```cpp
class CodeExpression {
```

类型 `CodeExpression`：职责与用法见下列公开成员。

#### `CodeExpression::~CodeExpression`（方法）

```cpp
virtual ~CodeExpression()
```

提供 `~CodeExpression` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeExpression::Emit`（方法）

```cpp
virtual String Emit() const
```

提供 `Emit` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeExpression::Snippet`（方法）

```cpp
static Memory::SharedPointer<CodeExpression> Snippet(const String& text)
```

提供 `Snippet` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeExpression::Literal`（方法）

```cpp
static Memory::SharedPointer<CodeExpression> Literal(Int64 value)
```

提供 `Literal` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeExpression::Literal`（方法）

```cpp
static Memory::SharedPointer<CodeExpression> Literal(double value)
```

提供 `Literal` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeExpression::Literal`（方法）

```cpp
static Memory::SharedPointer<CodeExpression> Literal(bool value)
```

提供 `Literal` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeExpression::Literal`（方法）

```cpp
static Memory::SharedPointer<CodeExpression> Literal(const String& value)
```

提供 `Literal` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeExpression::Literal`（方法）

```cpp
static Memory::SharedPointer<CodeExpression> Literal(const char* value)
```

提供 `Literal` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeExpression::Null`（方法）

```cpp
static Memory::SharedPointer<CodeExpression> Null()
```

提供 `Null` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeExpression::Field`（方法）

```cpp
static Memory::SharedPointer<CodeExpression> Field(const String& target, const String& fieldName)
```

函数 `Field`：按参数完成对应操作。

- 参数 `target`：输入参数 `target`。
- 参数 `fieldName`：输入参数 `fieldName`。
- 返回：操作结果。
#### `CodeExpression::Property`（方法）

```cpp
static Memory::SharedPointer<CodeExpression> Property(const String& target, const String& name)
```

函数 `Property`：按参数完成对应操作。

- 参数 `target`：输入参数 `target`。
- 参数 `name`：输入参数 `name`。
- 返回：操作结果。
#### `CodeExpression::Invoke`（方法）

```cpp
static Memory::SharedPointer<CodeExpression> Invoke( const String& target, const String& methodName, const Collections::List<Memory::SharedPointer<CodeExpression>>& arguments)
```

函数 `Invoke`：按参数完成对应操作。

- 参数 `target`：输入参数 `target`。
- 参数 `methodName`：输入参数 `methodName`。
- 参数 `arguments`：输入参数 `arguments`。
- 返回：操作结果。
#### `CodeExpression::Binary`（方法）

```cpp
static Memory::SharedPointer<CodeExpression> Binary( const String& operation, const Memory::SharedPointer<CodeExpression>& left, const Memory::SharedPointer<CodeExpression>& right)
```

函数 `Binary`：按参数完成对应操作。

- 参数 `operation`：输入参数 `operation`。
- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `CodeExpression::New`（方法）

```cpp
static Memory::SharedPointer<CodeExpression> New( const String& typeName, const Collections::List<Memory::SharedPointer<CodeExpression>>& arguments)
```

函数 `New`：按参数完成对应操作。

- 参数 `typeName`：输入参数 `typeName`。
- 参数 `arguments`：输入参数 `arguments`。
- 返回：操作结果。
#### `SnippetExpression`（类型）

```cpp
class SnippetExpression : public CodeExpression {
```

类型 `SnippetExpression`：职责与用法见下列公开成员。

#### `SnippetExpression::SnippetExpression`（方法）

```cpp
explicit SnippetExpression(String text) : value(std::move(text))
```

提供 `SnippetExpression` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SnippetExpression::Emit`（方法）

```cpp
String Emit() const override
```

提供 `Emit` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LiteralExpression`（类型）

```cpp
class LiteralExpression : public CodeExpression {
```

类型 `LiteralExpression`：职责与用法见下列公开成员。

#### `LiteralExpression::LiteralExpression`（方法）

```cpp
explicit LiteralExpression(String text) : value(std::move(text))
```

提供 `LiteralExpression` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LiteralExpression::Emit`（方法）

```cpp
String Emit() const override
```

提供 `Emit` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReferenceExpression`（类型）

```cpp
class ReferenceExpression : public CodeExpression {
```

类型 `ReferenceExpression`：职责与用法见下列公开成员。

#### `ReferenceExpression::ReferenceExpression`（方法）

```cpp
ReferenceExpression(String targetValue, String memberValue, const char* separator) : target(std::move(targetValue)) , member(std::move(memberValue)) , join(separator)
```

提供 `ReferenceExpression` 相关的功能；具体语义见实现。

- 参数 `targetValue`：其类型与用途由方法签名决定。
- 参数 `memberValue`：其类型与用途由方法签名决定。
- 参数 `separator`：分隔符。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReferenceExpression::Emit`（方法）

```cpp
String Emit() const override
```

提供 `Emit` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `InvokeExpression`（类型）

```cpp
class InvokeExpression : public CodeExpression {
```

类型 `InvokeExpression`：职责与用法见下列公开成员。

#### `InvokeExpression::InvokeExpression`（方法）

```cpp
InvokeExpression(String targetValue, String methodValue, const Collections::List<Memory::SharedPointer<CodeExpression>>& args) : target(std::move(targetValue)) , method(std::move(methodValue)) , arguments(args)
```

函数 `InvokeExpression`：按参数完成对应操作。

- 参数 `targetValue`：输入参数 `targetValue`。
- 参数 `methodValue`：输入参数 `methodValue`。
- 参数 `args`：输入参数 `args`。
- 返回：操作结果。
#### `InvokeExpression::Emit`（方法）

```cpp
String Emit() const override
```

提供 `Emit` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryExpression`（类型）

```cpp
class BinaryExpression : public CodeExpression {
```

类型 `BinaryExpression`：职责与用法见下列公开成员。

#### `BinaryExpression::BinaryExpression`（方法）

```cpp
BinaryExpression(String operationValue, Memory::SharedPointer<CodeExpression> leftValue, Memory::SharedPointer<CodeExpression> rightValue) : operation(std::move(operationValue)) , left(std::move(leftValue)) , right(std::move(rightValue))
```

函数 `BinaryExpression`：按参数完成对应操作。

- 参数 `operationValue`：输入参数 `operationValue`。
- 参数 `leftValue`：输入参数 `leftValue`。
- 参数 `rightValue`：输入参数 `rightValue`。
- 返回：操作结果。
#### `BinaryExpression::Emit`（方法）

```cpp
String Emit() const override
```

提供 `Emit` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ObjectCreationExpression`（类型）

```cpp
class ObjectCreationExpression : public CodeExpression {
```

类型 `ObjectCreationExpression`：职责与用法见下列公开成员。

#### `ObjectCreationExpression::ObjectCreationExpression`（方法）

```cpp
ObjectCreationExpression(String typeValue, const Collections::List<Memory::SharedPointer<CodeExpression>>& args) : typeName(std::move(typeValue)) , arguments(args)
```

函数 `ObjectCreationExpression`：按参数完成对应操作。

- 参数 `typeValue`：输入参数 `typeValue`。
- 参数 `args`：输入参数 `args`。
- 返回：操作结果。
#### `ObjectCreationExpression::Emit`（方法）

```cpp
String Emit() const override
```

提供 `Emit` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Snippet`（方法）

```cpp
inline Memory::SharedPointer<CodeExpression> CodeExpression::Snippet(const String& text)
```

函数 `Snippet`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 返回：操作结果。
#### `Literal`（方法）

```cpp
inline Memory::SharedPointer<CodeExpression> CodeExpression::Literal(Int64 value)
```

函数 `Literal`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `Literal`（方法）

```cpp
inline Memory::SharedPointer<CodeExpression> CodeExpression::Literal(double value)
```

函数 `Literal`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `Literal`（方法）

```cpp
inline Memory::SharedPointer<CodeExpression> CodeExpression::Literal(bool value)
```

函数 `Literal`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `Literal`（方法）

```cpp
inline Memory::SharedPointer<CodeExpression> CodeExpression::Literal(const String& value)
```

函数 `Literal`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `Literal`（方法）

```cpp
inline Memory::SharedPointer<CodeExpression> CodeExpression::Literal(const char* value)
```

函数 `Literal`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `Null`（方法）

```cpp
inline Memory::SharedPointer<CodeExpression> CodeExpression::Null()
```

函数 `Null`：按参数完成对应操作。

- 返回：操作结果。
#### `Field`（方法）

```cpp
inline Memory::SharedPointer<CodeExpression> CodeExpression::Field(const String& target, const String& fieldName)
```

函数 `Field`：按参数完成对应操作。

- 参数 `target`：输入参数 `target`。
- 参数 `fieldName`：输入参数 `fieldName`。
- 返回：操作结果。
#### `Property`（方法）

```cpp
inline Memory::SharedPointer<CodeExpression> CodeExpression::Property(const String& target, const String& name)
```

函数 `Property`：按参数完成对应操作。

- 参数 `target`：输入参数 `target`。
- 参数 `name`：输入参数 `name`。
- 返回：操作结果。
#### `Invoke`（方法）

```cpp
inline Memory::SharedPointer<CodeExpression> CodeExpression::Invoke( const String& target, const String& methodName, const Collections::List<Memory::SharedPointer<CodeExpression>>& arguments)
```

函数 `Invoke`：按参数完成对应操作。

- 参数 `target`：输入参数 `target`。
- 参数 `methodName`：输入参数 `methodName`。
- 参数 `arguments`：输入参数 `arguments`。
- 返回：操作结果。
#### `Binary`（方法）

```cpp
inline Memory::SharedPointer<CodeExpression> CodeExpression::Binary( const String& operation, const Memory::SharedPointer<CodeExpression>& left, const Memory::SharedPointer<CodeExpression>& right)
```

函数 `Binary`：按参数完成对应操作。

- 参数 `operation`：输入参数 `operation`。
- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `New`（方法）

```cpp
inline Memory::SharedPointer<CodeExpression> CodeExpression::New( const String& typeName, const Collections::List<Memory::SharedPointer<CodeExpression>>& arguments)
```

函数 `New`：按参数完成对应操作。

- 参数 `typeName`：输入参数 `typeName`。
- 参数 `arguments`：输入参数 `arguments`。
- 返回：操作结果。
#### `CodeStatement`（类型）

```cpp
class CodeStatement {
```

类型 `CodeStatement`：职责与用法见下列公开成员。

#### `CodeStatement::~CodeStatement`（方法）

```cpp
virtual ~CodeStatement()
```

提供 `~CodeStatement` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeStatement::Emit`（方法）

```cpp
virtual void Emit(StringBuilder& builder, Int32 indent) const
```

生成一行或多行语句；indent 是当前缩进层级

- 参数 `builder`：其类型与用途由方法签名决定。
- 参数 `indent`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeStatement::Expression`（方法）

```cpp
static Memory::SharedPointer<CodeStatement> Expression( const Memory::SharedPointer<CodeExpression>& expression)
```

函数 `Expression`：按参数完成对应操作。

- 参数 `expression`：输入参数 `expression`。
- 返回：操作结果。
#### `CodeStatement::Assign`（方法）

```cpp
static Memory::SharedPointer<CodeStatement> Assign( const Memory::SharedPointer<CodeExpression>& left, const Memory::SharedPointer<CodeExpression>& right)
```

函数 `Assign`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `CodeStatement::Return`（方法）

```cpp
static Memory::SharedPointer<CodeStatement> Return( const Memory::SharedPointer<CodeExpression>& expression)
```

函数 `Return`：按参数完成对应操作。

- 参数 `expression`：输入参数 `expression`。
- 返回：操作结果。
#### `CodeStatement::Declare`（方法）

```cpp
static Memory::SharedPointer<CodeStatement> Declare( const String& typeName, const String& variableName, const Memory::SharedPointer<CodeExpression>& initializer = Memory::SharedPointer<CodeExpression>())
```

函数 `Declare`：按参数完成对应操作。

- 参数 `typeName`：输入参数 `typeName`。
- 参数 `variableName`：输入参数 `variableName`。
- 参数 `initializer`：输入参数 `initializer`。
- 返回：操作结果。
#### `CodeStatement::If`（方法）

```cpp
static Memory::SharedPointer<CodeStatement> If( const Memory::SharedPointer<CodeExpression>& condition, const Collections::List<Memory::SharedPointer<CodeStatement>>& trueStatements, const Collections::List<Memory::SharedPointer<CodeStatement>>& falseStatements = Collections::List<Memory::SharedP...
```

函数 `If`：按参数完成对应操作。

#### `CodeStatement::For`（方法）

```cpp
static Memory::SharedPointer<CodeStatement> For( const String& initializer, const Memory::SharedPointer<CodeExpression>& condition, const String& increment, const Collections::List<Memory::SharedPointer<CodeStatement>>& statements)
```

函数 `For`：按参数完成对应操作。

- 参数 `initializer`：输入参数 `initializer`。
- 参数 `condition`：输入参数 `condition`。
- 参数 `increment`：输入参数 `increment`。
- 参数 `statements`：输入参数 `statements`。
- 返回：操作结果。
#### `CodeStatement::ForEach`（方法）

```cpp
static Memory::SharedPointer<CodeStatement> ForEach( const String& typeName, const String& variableName, const String& collection, const Collections::List<Memory::SharedPointer<CodeStatement>>& statements)
```

函数 `ForEach`：按参数完成对应操作。

- 参数 `typeName`：输入参数 `typeName`。
- 参数 `variableName`：输入参数 `variableName`。
- 参数 `collection`：输入参数 `collection`。
- 参数 `statements`：输入参数 `statements`。
- 返回：操作结果。
#### `CodeStatement::While`（方法）

```cpp
static Memory::SharedPointer<CodeStatement> While( const Memory::SharedPointer<CodeExpression>& condition, const Collections::List<Memory::SharedPointer<CodeStatement>>& statements)
```

函数 `While`：按参数完成对应操作。

- 参数 `condition`：输入参数 `condition`。
- 参数 `statements`：输入参数 `statements`。
- 返回：操作结果。
#### `CodeStatement::Snippet`（方法）

```cpp
static Memory::SharedPointer<CodeStatement> Snippet(const String& text)
```

提供 `Snippet` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Indent`（方法）

```cpp
inline void Indent(StringBuilder& builder, Int32 level)
```

执行 `Indent` 定义的操作；具体语义见实现。

- 参数 `builder`：其类型与用途由方法签名决定。
- 参数 `level`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EmitBlock`（方法）

```cpp
inline void EmitBlock(StringBuilder& builder, Int32 indent, const Collections::List<Memory::SharedPointer<CodeStatement>>& statements)
```

函数 `EmitBlock`：按参数完成对应操作。

- 参数 `builder`：输入参数 `builder`。
- 参数 `indent`：输入参数 `indent`。
- 参数 `statements`：输入参数 `statements`。
- 返回：操作结果。
#### `ExpressionStatement`（类型）

```cpp
class ExpressionStatement : public CodeStatement {
```

类型 `ExpressionStatement`：职责与用法见下列公开成员。

#### `ExpressionStatement::ExpressionStatement`（方法）

```cpp
explicit ExpressionStatement(Memory::SharedPointer<CodeExpression> value) : expression(std::move(value))
```

提供 `ExpressionStatement` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ExpressionStatement::Emit`（方法）

```cpp
void Emit(StringBuilder& builder, Int32 indent) const override
```

提供 `Emit` 相关的功能；具体语义见实现。

- 参数 `builder`：其类型与用途由方法签名决定。
- 参数 `indent`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AssignStatement`（类型）

```cpp
class AssignStatement : public CodeStatement {
```

类型 `AssignStatement`：职责与用法见下列公开成员。

#### `AssignStatement::AssignStatement`（方法）

```cpp
AssignStatement(Memory::SharedPointer<CodeExpression> leftValue, Memory::SharedPointer<CodeExpression> rightValue) : left(std::move(leftValue)) , right(std::move(rightValue))
```

函数 `AssignStatement`：按参数完成对应操作。

- 参数 `leftValue`：输入参数 `leftValue`。
- 参数 `rightValue`：输入参数 `rightValue`。
- 返回：操作结果。
#### `AssignStatement::Emit`（方法）

```cpp
void Emit(StringBuilder& builder, Int32 indent) const override
```

提供 `Emit` 相关的功能；具体语义见实现。

- 参数 `builder`：其类型与用途由方法签名决定。
- 参数 `indent`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReturnStatement`（类型）

```cpp
class ReturnStatement : public CodeStatement {
```

类型 `ReturnStatement`：职责与用法见下列公开成员。

#### `ReturnStatement::ReturnStatement`（方法）

```cpp
explicit ReturnStatement(Memory::SharedPointer<CodeExpression> value) : expression(std::move(value))
```

提供 `ReturnStatement` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReturnStatement::Emit`（方法）

```cpp
void Emit(StringBuilder& builder, Int32 indent) const override
```

提供 `Emit` 相关的功能；具体语义见实现。

- 参数 `builder`：其类型与用途由方法签名决定。
- 参数 `indent`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DeclarationStatement`（类型）

```cpp
class DeclarationStatement : public CodeStatement {
```

类型 `DeclarationStatement`：职责与用法见下列公开成员。

#### `DeclarationStatement::DeclarationStatement`（方法）

```cpp
DeclarationStatement(String typeValue, String nameValue, Memory::SharedPointer<CodeExpression> initializerValue) : typeName(std::move(typeValue)) , variableName(std::move(nameValue)) , initializer(std::move(initializerValue))
```

函数 `DeclarationStatement`：按参数完成对应操作。

- 参数 `typeValue`：输入参数 `typeValue`。
- 参数 `nameValue`：输入参数 `nameValue`。
- 参数 `initializerValue`：输入参数 `initializerValue`。
- 返回：操作结果。
#### `DeclarationStatement::Emit`（方法）

```cpp
void Emit(StringBuilder& builder, Int32 indent) const override
```

提供 `Emit` 相关的功能；具体语义见实现。

- 参数 `builder`：其类型与用途由方法签名决定。
- 参数 `indent`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IfStatement`（类型）

```cpp
class IfStatement : public CodeStatement {
```

类型 `IfStatement`：职责与用法见下列公开成员。

#### `IfStatement::IfStatement`（方法）

```cpp
IfStatement(Memory::SharedPointer<CodeExpression> conditionValue, Collections::List<Memory::SharedPointer<CodeStatement>> trueValue, Collections::List<Memory::SharedPointer<CodeStatement>> falseValue) : condition(std::move(conditionValue)) , trueStatements(std::move(trueValue)) , falseStatements(...
```

函数 `IfStatement`：按参数完成对应操作。

- 参数 `conditionValue`：输入参数 `conditionValue`。
- 参数 `trueValue`：输入参数 `trueValue`。
- 参数 `falseValue`：输入参数 `falseValue`。
- 返回：操作结果。
#### `IfStatement::Emit`（方法）

```cpp
void Emit(StringBuilder& builder, Int32 indent) const override
```

提供 `Emit` 相关的功能；具体语义见实现。

- 参数 `builder`：其类型与用途由方法签名决定。
- 参数 `indent`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ForStatement`（类型）

```cpp
class ForStatement : public CodeStatement {
```

类型 `ForStatement`：职责与用法见下列公开成员。

#### `ForStatement::ForStatement`（方法）

```cpp
ForStatement(String initializerValue, Memory::SharedPointer<CodeExpression> conditionValue, String incrementValue, Collections::List<Memory::SharedPointer<CodeStatement>> body) : initializer(std::move(initializerValue)) , condition(std::move(conditionValue)) , increment(std::move(incrementValue))...
```

函数 `ForStatement`：按参数完成对应操作。

- 参数 `initializerValue`：输入参数 `initializerValue`。
- 参数 `conditionValue`：输入参数 `conditionValue`。
- 参数 `incrementValue`：输入参数 `incrementValue`。
- 参数 `body`：输入参数 `body`。
- 返回：操作结果。
#### `ForStatement::Emit`（方法）

```cpp
void Emit(StringBuilder& builder, Int32 indent) const override
```

提供 `Emit` 相关的功能；具体语义见实现。

- 参数 `builder`：其类型与用途由方法签名决定。
- 参数 `indent`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ForEachStatement`（类型）

```cpp
class ForEachStatement : public CodeStatement {
```

类型 `ForEachStatement`：职责与用法见下列公开成员。

#### `ForEachStatement::ForEachStatement`（方法）

```cpp
ForEachStatement(String typeValue, String nameValue, String collectionValue, Collections::List<Memory::SharedPointer<CodeStatement>> body) : typeName(std::move(typeValue)) , variableName(std::move(nameValue)) , collection(std::move(collectionValue)) , statements(std::move(body))
```

函数 `ForEachStatement`：按参数完成对应操作。

- 参数 `typeValue`：输入参数 `typeValue`。
- 参数 `nameValue`：输入参数 `nameValue`。
- 参数 `collectionValue`：输入参数 `collectionValue`。
- 参数 `body`：输入参数 `body`。
- 返回：操作结果。
#### `ForEachStatement::Emit`（方法）

```cpp
void Emit(StringBuilder& builder, Int32 indent) const override
```

提供 `Emit` 相关的功能；具体语义见实现。

- 参数 `builder`：其类型与用途由方法签名决定。
- 参数 `indent`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WhileStatement`（类型）

```cpp
class WhileStatement : public CodeStatement {
```

类型 `WhileStatement`：职责与用法见下列公开成员。

#### `WhileStatement::WhileStatement`（方法）

```cpp
WhileStatement(Memory::SharedPointer<CodeExpression> conditionValue, Collections::List<Memory::SharedPointer<CodeStatement>> body) : condition(std::move(conditionValue)) , statements(std::move(body))
```

函数 `WhileStatement`：按参数完成对应操作。

- 参数 `conditionValue`：输入参数 `conditionValue`。
- 参数 `body`：输入参数 `body`。
- 返回：操作结果。
#### `WhileStatement::Emit`（方法）

```cpp
void Emit(StringBuilder& builder, Int32 indent) const override
```

提供 `Emit` 相关的功能；具体语义见实现。

- 参数 `builder`：其类型与用途由方法签名决定。
- 参数 `indent`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SnippetStatement`（类型）

```cpp
class SnippetStatement : public CodeStatement {
```

类型 `SnippetStatement`：职责与用法见下列公开成员。

#### `SnippetStatement::SnippetStatement`（方法）

```cpp
explicit SnippetStatement(String text) : value(std::move(text))
```

提供 `SnippetStatement` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SnippetStatement::Emit`（方法）

```cpp
void Emit(StringBuilder& builder, Int32 indent) const override
```

提供 `Emit` 相关的功能；具体语义见实现。

- 参数 `builder`：其类型与用途由方法签名决定。
- 参数 `indent`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expression`（方法）

```cpp
inline Memory::SharedPointer<CodeStatement> CodeStatement::Expression( const Memory::SharedPointer<CodeExpression>& expression)
```

函数 `Expression`：按参数完成对应操作。

- 参数 `expression`：输入参数 `expression`。
- 返回：操作结果。
#### `Assign`（方法）

```cpp
inline Memory::SharedPointer<CodeStatement> CodeStatement::Assign( const Memory::SharedPointer<CodeExpression>& left, const Memory::SharedPointer<CodeExpression>& right)
```

函数 `Assign`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `Return`（方法）

```cpp
inline Memory::SharedPointer<CodeStatement> CodeStatement::Return( const Memory::SharedPointer<CodeExpression>& expression)
```

函数 `Return`：按参数完成对应操作。

- 参数 `expression`：输入参数 `expression`。
- 返回：操作结果。
#### `Declare`（方法）

```cpp
inline Memory::SharedPointer<CodeStatement> CodeStatement::Declare( const String& typeName, const String& variableName, const Memory::SharedPointer<CodeExpression>& initializer)
```

函数 `Declare`：按参数完成对应操作。

- 参数 `typeName`：输入参数 `typeName`。
- 参数 `variableName`：输入参数 `variableName`。
- 参数 `initializer`：输入参数 `initializer`。
- 返回：操作结果。
#### `If`（方法）

```cpp
inline Memory::SharedPointer<CodeStatement> CodeStatement::If( const Memory::SharedPointer<CodeExpression>& condition, const Collections::List<Memory::SharedPointer<CodeStatement>>& trueStatements, const Collections::List<Memory::SharedPointer<CodeStatement>>& falseStatements)
```

函数 `If`：按参数完成对应操作。

- 参数 `condition`：输入参数 `condition`。
- 参数 `trueStatements`：输入参数 `trueStatements`。
- 参数 `falseStatements`：输入参数 `falseStatements`。
- 返回：操作结果。
#### `For`（方法）

```cpp
inline Memory::SharedPointer<CodeStatement> CodeStatement::For( const String& initializer, const Memory::SharedPointer<CodeExpression>& condition, const String& increment, const Collections::List<Memory::SharedPointer<CodeStatement>>& statements)
```

函数 `For`：按参数完成对应操作。

- 参数 `initializer`：输入参数 `initializer`。
- 参数 `condition`：输入参数 `condition`。
- 参数 `increment`：输入参数 `increment`。
- 参数 `statements`：输入参数 `statements`。
- 返回：操作结果。
#### `ForEach`（方法）

```cpp
inline Memory::SharedPointer<CodeStatement> CodeStatement::ForEach( const String& typeName, const String& variableName, const String& collection, const Collections::List<Memory::SharedPointer<CodeStatement>>& statements)
```

函数 `ForEach`：按参数完成对应操作。

- 参数 `typeName`：输入参数 `typeName`。
- 参数 `variableName`：输入参数 `variableName`。
- 参数 `collection`：输入参数 `collection`。
- 参数 `statements`：输入参数 `statements`。
- 返回：操作结果。
#### `While`（方法）

```cpp
inline Memory::SharedPointer<CodeStatement> CodeStatement::While( const Memory::SharedPointer<CodeExpression>& condition, const Collections::List<Memory::SharedPointer<CodeStatement>>& statements)
```

函数 `While`：按参数完成对应操作。

- 参数 `condition`：输入参数 `condition`。
- 参数 `statements`：输入参数 `statements`。
- 返回：操作结果。
#### `Snippet`（方法）

```cpp
inline Memory::SharedPointer<CodeStatement> CodeStatement::Snippet(const String& text)
```

函数 `Snippet`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 返回：操作结果。
#### `CodeTypeMember`（类型）

```cpp
class CodeTypeMember {
```

类型 `CodeTypeMember`：职责与用法见下列公开成员。

#### `CodeTypeMember::~CodeTypeMember`（方法）

```cpp
virtual ~CodeTypeMember()
```

提供 `~CodeTypeMember` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeTypeMember::Name`（方法）

```cpp
const String& Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeTypeMember::Emit`（方法）

```cpp
virtual void Emit(StringBuilder& builder, Int32 indent) const
```

提供 `Emit` 相关的功能；具体语义见实现。

- 参数 `builder`：其类型与用途由方法签名决定。
- 参数 `indent`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeMemberField`（类型）

```cpp
class CodeMemberField : public CodeTypeMember {
```

类型 `CodeMemberField`：职责与用法见下列公开成员。

#### `CodeMemberField::CodeMemberField`（方法）

```cpp
CodeMemberField(String typeValue, String name, Memory::SharedPointer<CodeExpression> initializerValue = Memory::SharedPointer<CodeExpression>()) : CodeTypeMember(std::move(name)) , typeName(std::move(typeValue)) , initializer(std::move(initializerValue))
```

函数 `CodeMemberField`：按参数完成对应操作。

- 参数 `typeValue`：输入参数 `typeValue`。
- 参数 `name`：输入参数 `name`。
- 参数 `initializerValue`：输入参数 `initializerValue`。
- 返回：操作结果。
#### `CodeMemberField::Emit`（方法）

```cpp
void Emit(StringBuilder& builder, Int32 indent) const override
```

提供 `Emit` 相关的功能；具体语义见实现。

- 参数 `builder`：其类型与用途由方法签名决定。
- 参数 `indent`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeMemberProperty`（类型）

```cpp
class CodeMemberProperty : public CodeTypeMember {
```

类型 `CodeMemberProperty`：职责与用法见下列公开成员。

#### `CodeMemberProperty::CodeMemberProperty`（方法）

```cpp
CodeMemberProperty(String typeValue, String name) : CodeTypeMember(std::move(name)) , typeName(std::move(typeValue))
```

提供 `CodeMemberProperty` 相关的功能；具体语义见实现。

- 参数 `typeValue`：其类型与用途由方法签名决定。
- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeMemberProperty::HasGetter`（方法）

```cpp
bool HasGetter() const noexcept
```

判断当前对象是否具有 `HasGetter` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `CodeMemberProperty::HasSetter`（方法）

```cpp
bool HasSetter() const noexcept
```

判断当前对象是否具有 `HasSetter` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `CodeMemberProperty::SetAutoProperty`（方法）

```cpp
void SetAutoProperty(bool value) noexcept
```

设置 `SetAutoProperty` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeMemberProperty::AddGetStatement`（方法）

```cpp
void AddGetStatement(const Memory::SharedPointer<CodeStatement>& statement)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `statement`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeMemberProperty::AddSetStatement`（方法）

```cpp
void AddSetStatement(const Memory::SharedPointer<CodeStatement>& statement)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `statement`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeMemberProperty::Emit`（方法）

```cpp
void Emit(StringBuilder& builder, Int32 indent) const override
```

提供 `Emit` 相关的功能；具体语义见实现。

- 参数 `builder`：其类型与用途由方法签名决定。
- 参数 `indent`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeMemberMethod`（类型）

```cpp
class CodeMemberMethod : public CodeTypeMember {
```

类型 `CodeMemberMethod`：职责与用法见下列公开成员。

#### `CodeMemberMethod::Parameter`（类型）

```cpp
struct Parameter {
```

类型 `Parameter`：职责与用法见下列公开成员。

#### `CodeMemberMethod::Parameter::TypeName`（字段）

```cpp
String TypeName
```

保存 `TypeName` 的状态；类型与取值范围见声明。

#### `CodeMemberMethod::Parameter::Name`（字段）

```cpp
String Name
```

保存 `Name` 的状态；类型与取值范围见声明。

#### `CodeMemberMethod::Parameter::IsOut`（字段）

```cpp
bool IsOut = false
```

保存 `IsOut` 的状态；类型与取值范围见声明。

#### `CodeMemberMethod::CodeMemberMethod`（方法）

```cpp
CodeMemberMethod(String returnTypeValue, String name) : CodeTypeMember(std::move(name)) , returnType(std::move(returnTypeValue))
```

提供 `CodeMemberMethod` 相关的功能；具体语义见实现。

- 参数 `returnTypeValue`：其类型与用途由方法签名决定。
- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeMemberMethod::AddParameter`（方法）

```cpp
void AddParameter(const String& typeName, const String& name, bool isOut = false)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `typeName`：其类型与用途由方法签名决定。
- 参数 `name`：名称标识。
- 参数 `isOut`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeMemberMethod::AddStatement`（方法）

```cpp
void AddStatement(const Memory::SharedPointer<CodeStatement>& statement)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `statement`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeMemberMethod::SetComment`（方法）

```cpp
void SetComment(const String& value)
```

设置 `SetComment` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeMemberMethod::SetIsStatic`（方法）

```cpp
void SetIsStatic(bool value) noexcept
```

设置 `SetIsStatic` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeMemberMethod::Emit`（方法）

```cpp
void Emit(StringBuilder& builder, Int32 indent) const override
```

提供 `Emit` 相关的功能；具体语义见实现。

- 参数 `builder`：其类型与用途由方法签名决定。
- 参数 `indent`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeTypeKind`（类型）

```cpp
enum class CodeTypeKind : UInt8 {
```

类型 `CodeTypeKind`：职责与用法见下列公开成员。

#### `Class`（枚举值）

```cpp
Class = 0
```

枚举值 `Class`。

#### `Struct`（枚举值）

```cpp
Struct
```

枚举值 `Struct`。

#### `Interface`（枚举值）

```cpp
Interface
```

枚举值 `Interface`。

#### `CodeTypeDeclaration`（类型）

```cpp
class CodeTypeDeclaration {
```

类型 `CodeTypeDeclaration`：职责与用法见下列公开成员。

#### `CodeTypeDeclaration::CodeTypeDeclaration`（方法）

```cpp
explicit CodeTypeDeclaration(String name) : typeName(std::move(name))
```

提供 `CodeTypeDeclaration` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeTypeDeclaration::Name`（方法）

```cpp
const String& Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeTypeDeclaration::SetName`（方法）

```cpp
void SetName(const String& value)
```

设置 `SetName` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeTypeDeclaration::Kind`（方法）

```cpp
CodeTypeKind Kind() const noexcept
```

提供 `Kind` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeTypeDeclaration::SetKind`（方法）

```cpp
void SetKind(CodeTypeKind value) noexcept
```

设置 `SetKind` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeTypeDeclaration::AddBaseType`（方法）

```cpp
void AddBaseType(const String& baseType)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `baseType`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeTypeDeclaration::SetComment`（方法）

```cpp
void SetComment(const String& value)
```

设置 `SetComment` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeTypeDeclaration::AddField`（方法）

```cpp
CodeMemberField& AddField( const String& type, const String& name, const Memory::SharedPointer<CodeExpression>& initializer = Memory::SharedPointer<CodeExpression>())
```

函数 `AddField`：按参数完成对应操作。

- 参数 `type`：输入参数 `type`。
- 参数 `name`：输入参数 `name`。
- 参数 `initializer`：输入参数 `initializer`。
- 返回：操作结果。
#### `CodeTypeDeclaration::AddMethod`（方法）

```cpp
CodeMemberMethod& AddMethod(const String& returnType, const String& name)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `returnType`：其类型与用途由方法签名决定。
- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeTypeDeclaration::AddProperty`（方法）

```cpp
CodeMemberProperty& AddProperty(const String& type, const String& name)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `type`：类型标识。
- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeTypeDeclaration::Emit`（方法）

```cpp
void Emit(StringBuilder& builder, Int32 indent) const
```

提供 `Emit` 相关的功能；具体语义见实现。

- 参数 `builder`：其类型与用途由方法签名决定。
- 参数 `indent`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeNamespace`（类型）

```cpp
class CodeNamespace {
```

类型 `CodeNamespace`：职责与用法见下列公开成员。

#### `CodeNamespace::CodeNamespace`（方法）

```cpp
explicit CodeNamespace(String name) : namespaceName(std::move(name))
```

提供 `CodeNamespace` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeNamespace::Name`（方法）

```cpp
const String& Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeNamespace::AddType`（方法）

```cpp
CodeTypeDeclaration& AddType(const String& name)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeNamespace::Emit`（方法）

```cpp
void Emit(StringBuilder& builder) const
```

提供 `Emit` 相关的功能；具体语义见实现。

- 参数 `builder`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeCompileUnit`（类型）

```cpp
class CodeCompileUnit {
```

类型 `CodeCompileUnit`：职责与用法见下列公开成员。

#### `CodeCompileUnit::AddNamespace`（方法）

```cpp
CodeNamespace& AddNamespace(const String& name)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeCompileUnit::AddUsing`（方法）

```cpp
void AddUsing(const String& name)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeCompileUnit::SetComment`（方法）

```cpp
void SetComment(const String& value)
```

设置 `SetComment` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeCompileUnit::Namespaces`（方法）

```cpp
const Collections::List<CodeNamespace>& Namespaces() const noexcept
```

提供 `Namespaces` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeCompileUnit::Emit`（方法）

```cpp
void Emit(StringBuilder& builder) const
```

提供 `Emit` 相关的功能；具体语义见实现。

- 参数 `builder`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeDomProvider`（类型）

```cpp
class CodeDomProvider {
```

类型 `CodeDomProvider`：职责与用法见下列公开成员。

#### `CodeDomProvider::~CodeDomProvider`（方法）

```cpp
virtual ~CodeDomProvider()
```

提供 `~CodeDomProvider` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeDomProvider::FileExtension`（方法）

```cpp
virtual String FileExtension() const
```

提供 `FileExtension` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeDomProvider::LanguageName`（方法）

```cpp
virtual String LanguageName() const
```

提供 `LanguageName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CodeDomProvider::GenerateCodeFromCompileUnit`（方法）

```cpp
virtual String GenerateCodeFromCompileUnit(const CodeCompileUnit& unit) const
```

构造并返回 `GenerateCodeFromCompileUnit` 描述的新实例或结果。

- 参数 `unit`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CSharpCodeProvider`（类型）

```cpp
class CSharpCodeProvider : public CodeDomProvider {
```

类型 `CSharpCodeProvider`：职责与用法见下列公开成员。

#### `CSharpCodeProvider::FileExtension`（方法）

```cpp
String FileExtension() const override
```

提供 `FileExtension` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CSharpCodeProvider::LanguageName`（方法）

```cpp
String LanguageName() const override
```

提供 `LanguageName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CSharpCodeProvider::GenerateCodeFromCompileUnit`（方法）

```cpp
String GenerateCodeFromCompileUnit(const CodeCompileUnit& unit) const override
```

构造并返回 `GenerateCodeFromCompileUnit` 描述的新实例或结果。

- 参数 `unit`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/CodeDom/CompilerParameters.h

#### `CompilerError`（类型）

```cpp
class CompilerError {
```

类型 `CompilerError`：职责与用法见下列公开成员。

#### `CompilerError::CompilerError`（方法）

```cpp
CompilerError()
```

提供 `CompilerError` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerError::CompilerError`（方法）

```cpp
CompilerError(String file, Int32 line, Int32 column, String number, String text, bool warning = false) : fileName(std::move(file)) , lineNumber(line) , columnNumber(column) , errorNumber(std::move(number)) , errorText(std::move(text)) , isWarning(warning)
```

构造 `CompilerError`：按参数初始化实例。

- 参数 `file`：输入参数 `file`。
- 参数 `line`：输入参数 `line`。
- 参数 `column`：输入参数 `column`。
- 参数 `number`：输入参数 `number`。
- 参数 `text`：输入参数 `text`。
- 参数 `warning`：输入参数 `warning`。
#### `CompilerError::FileName`（方法）

```cpp
const String& FileName() const noexcept
```

提供 `FileName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerError::Line`（方法）

```cpp
Int32 Line() const noexcept
```

提供 `Line` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerError::Column`（方法）

```cpp
Int32 Column() const noexcept
```

提供 `Column` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerError::ErrorNumber`（方法）

```cpp
const String& ErrorNumber() const noexcept
```

输出 `ErrorNumber` 对应的日志级别消息。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerError::ErrorText`（方法）

```cpp
const String& ErrorText() const noexcept
```

输出 `ErrorText` 对应的日志级别消息。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerError::IsWarning`（方法）

```cpp
bool IsWarning() const noexcept
```

判断 `IsWarning` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `CompilerError::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `CompilerParameters`（类型）

```cpp
class CompilerParameters {
```

类型 `CompilerParameters`：职责与用法见下列公开成员。

#### `CompilerParameters::CompilerParameters`（方法）

```cpp
CompilerParameters()
```

提供 `CompilerParameters` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerParameters::CompilerParameters`（方法）

```cpp
explicit CompilerParameters(Collections::List<String> assemblies) : referencedAssemblies(std::move(assemblies))
```

提供 `CompilerParameters` 相关的功能；具体语义见实现。

- 参数 `assemblies`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerParameters::OutputAssembly`（方法）

```cpp
const String& OutputAssembly() const noexcept
```

提供 `OutputAssembly` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerParameters::SetOutputAssembly`（方法）

```cpp
void SetOutputAssembly(const String& value)
```

设置 `SetOutputAssembly` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerParameters::GenerateExecutable`（方法）

```cpp
bool GenerateExecutable() const noexcept
```

构造并返回 `GenerateExecutable` 描述的新实例或结果。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerParameters::SetGenerateExecutable`（方法）

```cpp
void SetGenerateExecutable(bool value) noexcept
```

设置 `SetGenerateExecutable` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerParameters::GenerateInMemory`（方法）

```cpp
bool GenerateInMemory() const noexcept
```

构造并返回 `GenerateInMemory` 描述的新实例或结果。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerParameters::SetGenerateInMemory`（方法）

```cpp
void SetGenerateInMemory(bool value) noexcept
```

设置 `SetGenerateInMemory` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerParameters::IncludeDebugInformation`（方法）

```cpp
bool IncludeDebugInformation() const noexcept
```

提供 `IncludeDebugInformation` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerParameters::SetIncludeDebugInformation`（方法）

```cpp
void SetIncludeDebugInformation(bool value) noexcept
```

设置 `SetIncludeDebugInformation` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerParameters::TreatWarningsAsErrors`（方法）

```cpp
bool TreatWarningsAsErrors() const noexcept
```

提供 `TreatWarningsAsErrors` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerParameters::SetTreatWarningsAsErrors`（方法）

```cpp
void SetTreatWarningsAsErrors(bool value) noexcept
```

设置 `SetTreatWarningsAsErrors` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerParameters::WarningLevel`（方法）

```cpp
Int32 WarningLevel() const noexcept
```

提供 `WarningLevel` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerParameters::SetWarningLevel`（方法）

```cpp
void SetWarningLevel(Int32 value) noexcept
```

设置 `SetWarningLevel` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerParameters::CompilerOptions`（方法）

```cpp
const String& CompilerOptions() const noexcept
```

提供 `CompilerOptions` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerParameters::SetCompilerOptions`（方法）

```cpp
void SetCompilerOptions(const String& value)
```

设置 `SetCompilerOptions` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerParameters::MainClass`（方法）

```cpp
const String& MainClass() const noexcept
```

提供 `MainClass` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerParameters::SetMainClass`（方法）

```cpp
void SetMainClass(const String& value)
```

设置 `SetMainClass` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerParameters::ReferencedAssemblies`（方法）

```cpp
const Collections::List<String>& ReferencedAssemblies() const noexcept
```

提供 `ReferencedAssemblies` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerParameters::AddReferencedAssembly`（方法）

```cpp
void AddReferencedAssembly(const String& assembly)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `assembly`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerResults`（类型）

```cpp
class CompilerResults {
```

类型 `CompilerResults`：职责与用法见下列公开成员。

#### `CompilerResults::CompilerResults`（方法）

```cpp
CompilerResults()
```

提供 `CompilerResults` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerResults::PathToAssembly`（方法）

```cpp
const String& PathToAssembly() const noexcept
```

提供 `PathToAssembly` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerResults::SetPathToAssembly`（方法）

```cpp
void SetPathToAssembly(const String& value)
```

设置 `SetPathToAssembly` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerResults::NativeCompilerReturnValue`（方法）

```cpp
Int32 NativeCompilerReturnValue() const noexcept
```

提供 `NativeCompilerReturnValue` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerResults::SetNativeCompilerReturnValue`（方法）

```cpp
void SetNativeCompilerReturnValue(Int32 value) noexcept
```

设置 `SetNativeCompilerReturnValue` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerResults::Errors`（方法）

```cpp
const Collections::List<CompilerError>& Errors() const noexcept
```

提供 `Errors` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerResults::AddError`（方法）

```cpp
void AddError(const CompilerError& error)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `error`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerResults::Output`（方法）

```cpp
const String& Output() const noexcept
```

提供 `Output` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerResults::SetOutput`（方法）

```cpp
void SetOutput(const String& value)
```

设置 `SetOutput` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CompilerResults::HasErrors`（方法）

```cpp
bool HasErrors() const
```

判断当前对象是否具有 `HasErrors` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ICodeCompiler`（类型）

```cpp
class ICodeCompiler {
```

编译契约：本库没有内置实现（见文件头说明）

#### `ICodeCompiler::~ICodeCompiler`（方法）

```cpp
virtual ~ICodeCompiler()
```

提供 `~ICodeCompiler` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ICodeCompiler::CompileAssemblyFromSource`（方法）

```cpp
virtual CompilerResults CompileAssemblyFromSource( const CompilerParameters& parameters, const Collections::List<String>& sources)
```

函数 `CompileAssemblyFromSource`：按参数完成对应操作。

- 参数 `parameters`：输入参数 `parameters`。
- 参数 `sources`：输入参数 `sources`。
- 返回：操作结果。
## ASL/CodeDom/ComputeShaderGenerator.h

#### `ComputeShaderLanguage`（类型）

```cpp
enum class ComputeShaderLanguage : UInt8 {
```

目标着色器语言。

#### `Hlsl`（枚举值）

```cpp
Hlsl = 0
```

HLSL（D3D11/12）。

#### `Glsl`（枚举值）

```cpp
Glsl = 1
```

GLSL（Vulkan/OpenGL）。

#### `Wgsl`（枚举值）

```cpp
Wgsl = 2
```

WGSL（WebGPU）。

#### `ComputeShaderDescriptor`（类型）

```cpp
struct ComputeShaderDescriptor final {
```

计算着色器生成描述。

#### `ComputeShaderDescriptor::Language`（字段）

```cpp
ComputeShaderLanguage Language = ComputeShaderLanguage::Hlsl
```

目标语言。

#### `ComputeShaderDescriptor::KernelName`（字段）

```cpp
String KernelName
```

内核函数名（HLSL/WGSL 使用）。

#### `ComputeShaderDescriptor::GlobalX`（字段）

```cpp
UInt32 GlobalX = 1
```

全局线程数 X/Y/Z。

#### `ComputeShaderDescriptor::GlobalY`（字段）

```cpp
UInt32 GlobalY = 1
```

字段 `GlobalY`：保存所属类型的状态。

#### `ComputeShaderDescriptor::GlobalZ`（字段）

```cpp
UInt32 GlobalZ = 1
```

字段 `GlobalZ`：保存所属类型的状态。

#### `ComputeShaderDescriptor::LocalX`（字段）

```cpp
UInt32 LocalX = 1
```

每组线程数 X/Y/Z。

#### `ComputeShaderDescriptor::LocalY`（字段）

```cpp
UInt32 LocalY = 1
```

字段 `LocalY`：保存所属类型的状态。

#### `ComputeShaderDescriptor::LocalZ`（字段）

```cpp
UInt32 LocalZ = 1
```

字段 `LocalZ`：保存所属类型的状态。

#### `ComputeShaderDescriptor::BindingCount`（字段）

```cpp
UInt32 BindingCount
```

绑定槽数量。

#### `ComputeShaderDescriptor::EmitBoundsCheck`（字段）

```cpp
bool EmitBoundsCheck = true
```

是否发出边界保护。

#### `ComputeShaderGenerator`（类型）

```cpp
class ComputeShaderGenerator final {
```

确定性计算着色器生成器。

#### `ComputeShaderGenerator::ComputeShaderGenerator`（方法）

```cpp
ComputeShaderGenerator()
```

构造 `ComputeShaderGenerator`：按参数初始化实例。

#### `ComputeShaderGenerator::GenerateWorkgroupDeclaration`（方法）

```cpp
static String GenerateWorkgroupDeclaration(ComputeShaderLanguage language, UInt32 localX, UInt32 localY, UInt32 localZ)
```

生成线程组声明（HLSL 的 numthreads / GLSL 的 layout / WGSL 的注解）。

#### `ComputeShaderGenerator::GenerateBoundsGuard`（方法）

```cpp
static String GenerateBoundsGuard(ComputeShaderLanguage language, UInt32 globalX, UInt32 globalY, UInt32 globalZ)
```

生成边界保护语句（不含前导缩进）。

#### `ComputeShaderGenerator::Generate`（方法）

```cpp
static String Generate(const ComputeShaderDescriptor& descriptor)
```

生成完整计算着色器源码。

## ASL/CodeDom/CppIncludeGraph.h

#### `CppIncludeGraph`（类型）

```cpp
class CppIncludeGraph final {
```

C++ 头文件引用关系提取工具内核。

#### `CppIncludeGraph::CppIncludeGraph`（方法）

```cpp
CppIncludeGraph()
```

静态类，禁止实例化。

#### `CppIncludeGraph::ParseInclude`（方法）

```cpp
static bool ParseInclude(StringView line, StringView& target, bool& system)
```

解析 #include 行目标与括号类型。

- 参数 `line`：输入行。
- 参数 `target`：输出包含路径。
- 参数 `system`：输出是否为尖括号形式。
- 返回：是合法 include 行返回 true。
#### `CppIncludeGraph::Scan`（方法）

```cpp
static SizeType Scan(StringView text, StringView* targets, bool* systemFlags, SizeType capacity)
```

提取文本中所有 include 目标。

- 参数 `text`：输入文本。
- 参数 `targets`：输出目标数组。
- 参数 `systemFlags`：输出系统头文件标记。
- 参数 `capacity`：输出容量。
- 返回：include 数，容量不足返回 0。
## ASL/CodeDom/DiagnosticParser.h

#### `DiagnosticSeverity`（类型）

```cpp
enum class DiagnosticSeverity : UInt8 {
```

诊断严重级。

#### `Note`（枚举值）

```cpp
Note = 0
```

提示（note / remark）。

#### `Warning`（枚举值）

```cpp
Warning
```

警告。

#### `Error`（枚举值）

```cpp
Error
```

错误。

#### `Fatal`（枚举值）

```cpp
Fatal
```

致命错误（编译立即中止）。

#### `CompilerDiagnostic`（类型）

```cpp
struct CompilerDiagnostic final {
```

一条结构化诊断。

#### `CompilerDiagnostic::File`（字段）

```cpp
String File
```

文件路径（可能为空，表示与具体位置无关）。

#### `CompilerDiagnostic::Line`（字段）

```cpp
Int32 Line
```

行号，1 起；未知为 0。

#### `CompilerDiagnostic::Column`（字段）

```cpp
Int32 Column
```

列号，1 起；未知为 0。

#### `CompilerDiagnostic::Severity`（字段）

```cpp
DiagnosticSeverity Severity = DiagnosticSeverity::Error
```

严重级。

#### `CompilerDiagnostic::Code`（字段）

```cpp
String Code
```

错误码（MSVC 的 `C2065`、GCC 的 `-Wunused`），可能为空。

#### `CompilerDiagnostic::Message`（字段）

```cpp
String Message
```

消息正文（已去掉位置前缀与严重级）。

#### `CompilerDiagnostic::Raw`（字段）

```cpp
String Raw
```

原始行，便于原样展示。

#### `CompilerDiagnostic::IsError`（方法）

```cpp
bool IsError() const noexcept
```

是否属于"必须让构建失败"的级别。

- 返回：Error 或 Fatal 时 true。
#### `CompilerDiagnostic::Location`（方法）

```cpp
String Location() const
```

形如 `file:line:col` 的位置描述。

- 返回：位置字符串；无文件时返回空串。
#### `DiagnosticParser`（类型）

```cpp
class DiagnosticParser final {
```

编译器输出解析器。

#### `DiagnosticParser::Name`（方法）

```cpp
static const char* Name(DiagnosticSeverity severity) noexcept
```

严重级的名字（小写，与编译器输出一致）。

- 参数 `severity`：严重级。
- 返回：字符串。
#### `DiagnosticParser::TryParse`（方法）

```cpp
static bool TryParse(const String& line, CompilerDiagnostic& diagnostic)
```

解析一行编译器输出。

- 参数 `line`：单行文本（不含换行符）。
- 参数 `diagnostic`：输出。
- 返回：是诊断行时 true。
#### `DiagnosticParser::ParseAll`（方法）

```cpp
static SizeType ParseAll(const String& text, Collections::List<CompilerDiagnostic>& diagnostics)
```

解析多行输出，把能识别的行追加到列表。

- 参数 `text`：完整输出。
- 参数 `diagnostics`：输出列表。
- 返回：识别出的诊断条数。
#### `DiagnosticParser::HasErrors`（方法）

```cpp
static bool HasErrors(const Collections::List<CompilerDiagnostic>& diagnostics)
```

诊断列表里是否含错误。

- 参数 `diagnostics`：诊断列表。
- 返回：存在 Error/Fatal 时 true。
#### `DiagnosticParser::SeverityFromKind`（方法）

```cpp
static DiagnosticSeverity SeverityFromKind(const String& kind)
```

把 `kind` 字段映射为严重级。

- 参数 `kind`：JSON 中的 kind 值，如 `error`。
- 返回：对应严重级；无法识别时按 Error 处理。
#### `DiagnosticParser::FindObjectEnd`（方法）

```cpp
static SizeType FindObjectEnd(const String& text, SizeType start)
```

找出一段文本里从 处开始的 JSON 对象的结束位置。

- 参数 `text`：文本。
- 参数 `start`：`{` 所在下标。
- 返回：匹配的 `}` 下标；不平衡时返回 `text.Length()`。
#### `DiagnosticParser::TryParseJsonObject`（方法）

```cpp
static bool TryParseJsonObject(const String& slice, CompilerDiagnostic& diagnostic)
```

解析单个 JSON 诊断对象（GCC / Clang 的 `-fdiagnostics-format=json`）。

- 参数 `slice`：完整的单个 JSON 对象文本。
- 参数 `diagnostic`：输出。
- 返回：结构可识别时 true。
#### `DiagnosticParser::ParseAllJson`（方法）

```cpp
static SizeType ParseAllJson(const String& text, Collections::List<CompilerDiagnostic>& diagnostics)
```

解析 JSON 格式的诊断流（多个对象可直接拼接，无需分隔符）。

- 参数 `text`：编译器输出。
- 参数 `diagnostics`：输出列表。
- 返回：成功解析的诊断条数；非 JSON 内容会被跳过。
## ASL/CodeDom/DocCommentWrap.h

#### `DocCommentWrap`（类型）

```cpp
class DocCommentWrap final {
```

文档注释折行工具。

#### `DocCommentWrap::DocCommentWrap`（方法）

```cpp
DocCommentWrap()
```

静态类，禁止实例化。

#### `DocCommentWrap::Wrap`（方法）

```cpp
static SizeType Wrap(StringView text, SizeType width, String& output)
```

把文本折行为 "/// " 前缀的多行注释。

- 参数 `text`：输入文本（空白分隔单词）。
- 参数 `width`：每行最大字符数（含前缀）。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/CodeDom/DocTagExtract.h

#### `DocTagExtract`（类型）

```cpp
class DocTagExtract final {
```

XML 文档标签值提取工具内核。

#### `DocTagExtract::DocTagExtract`（方法）

```cpp
DocTagExtract()
```

静态类，禁止实例化。

#### `DocTagExtract::ExtractTag`（方法）

```cpp
static bool ExtractTag(StringView line, StringView tag, StringView& value)
```

提取单行 content 内容。

- 参数 `line`：输入行。
- 参数 `tag`：标签名。
- 参数 `value`：输出内容视图。
- 返回：找到完整标签返回 true。
#### `DocTagExtract::StripXmlTags`（方法）

```cpp
static SizeType StripXmlTags(StringView text, String& output)
```

剥离文本中的 XML 标签并保留正文。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/CodeDom/ExpressionCompiler.h

#### `ExpressionOpCode`（类型）

```cpp
enum class ExpressionOpCode : UInt8 {
```

表达式指令操作码。

#### `PushConstant`（枚举值）

```cpp
PushConstant = 0
```

压入常量池第 Operand 项。

#### `LoadVariable`（枚举值）

```cpp
LoadVariable = 1
```

压入第 Operand 个变量的值。

#### `Negate`（枚举值）

```cpp
Negate = 2
```

一元取负。

#### `Add`（枚举值）

```cpp
Add = 3
```

二元加。

#### `Subtract`（枚举值）

```cpp
Subtract = 4
```

二元减。

#### `Multiply`（枚举值）

```cpp
Multiply = 5
```

二元乘。

#### `Divide`（枚举值）

```cpp
Divide = 6
```

二元除。

#### `Modulo`（枚举值）

```cpp
Modulo = 7
```

二元取模（fmod）。

#### `Power`（枚举值）

```cpp
Power = 8
```

二元幂（pow）。

#### `ExpressionInstruction`（类型）

```cpp
struct ExpressionInstruction final {
```

一条表达式指令。

#### `ExpressionInstruction::Op`（字段）

```cpp
ExpressionOpCode Op = ExpressionOpCode::PushConstant
```

操作码。

#### `ExpressionInstruction::Operand`（字段）

```cpp
UInt32 Operand
```

常量池下标或变量下标。

#### `ExpressionInstruction::Line`（字段）

```cpp
Int64 Line = 1
```

源码行（诊断用）。

#### `ExpressionInstruction::Column`（字段）

```cpp
Int64 Column = 1
```

源码列（诊断用）。

#### `ExpressionDiagnostic`（类型）

```cpp
struct ExpressionDiagnostic final {
```

表达式编译 / 求值诊断。

#### `ExpressionDiagnostic::Message`（字段）

```cpp
String Message
```

错误消息；空表示成功。

#### `ExpressionDiagnostic::Line`（字段）

```cpp
Int64 Line = 1
```

源码行（1 起）。

#### `ExpressionDiagnostic::Column`（字段）

```cpp
Int64 Column = 1
```

源码列（1 起）。

#### `CompiledExpression`（类型）

```cpp
class CompiledExpression final {
```

编译后的表达式（栈式指令 + 常量池）。

#### `CompiledExpression::Compile`（方法）

```cpp
static bool Compile(StringView source, const StringView* variableNames, SizeType variableCount, CompiledExpression& compiled, ExpressionDiagnostic& diagnostic)
```

编译表达式。

- 参数 `source`：表达式文本。
- 参数 `variableNames`：变量名表（可为空）。
- 参数 `variableCount`：变量个数。
- 参数 `compiled`：输出编译结果。
- 参数 `diagnostic`：输出诊断。
- 返回：成功返回 true。
#### `CompiledExpression::Evaluate`（方法）

```cpp
bool Evaluate(const Float64* variableValues, SizeType valueCount, Float64& result, ExpressionDiagnostic& diagnostic) const
```

求值。

- 参数 `variableValues`：变量值数组，长度不小于编译时的变量数。
- 参数 `valueCount`：提供的变量值个数。
- 参数 `result`：输出结果。
- 参数 `diagnostic`：输出诊断。
- 返回：成功返回 true；变量不足或运行时除零返回 false。
#### `CompiledExpression::Instructions`（方法）

```cpp
const std::vector<ExpressionInstruction>& Instructions() const noexcept
```

指令序列。

#### `CompiledExpression::Constants`（方法）

```cpp
const std::vector<Float64>& Constants() const noexcept
```

常量池。

#### `CompiledExpression::MaxStackDepth`（方法）

```cpp
SizeType MaxStackDepth() const noexcept
```

求值所需最大栈深度。

#### `CompiledExpression::VariableCount`（方法）

```cpp
SizeType VariableCount() const noexcept
```

变量个数。

#### `ParsePrimary`（方法）

```cpp
inline Int32 CompiledExpression::Parser::ParsePrimary(Int32 depth)
```

函数 `ParsePrimary`：按参数完成对应操作。

- 参数 `depth`：输入参数 `depth`。
- 返回：操作结果。
#### `ParsePower`（方法）

```cpp
inline Int32 CompiledExpression::Parser::ParsePower(Int32 depth)
```

函数 `ParsePower`：按参数完成对应操作。

- 参数 `depth`：输入参数 `depth`。
- 返回：操作结果。
#### `ParseUnary`（方法）

```cpp
inline Int32 CompiledExpression::Parser::ParseUnary(Int32 depth)
```

函数 `ParseUnary`：按参数完成对应操作。

- 参数 `depth`：输入参数 `depth`。
- 返回：操作结果。
#### `ParseMultiplicative`（方法）

```cpp
inline Int32 CompiledExpression::Parser::ParseMultiplicative(Int32 depth)
```

函数 `ParseMultiplicative`：按参数完成对应操作。

- 参数 `depth`：输入参数 `depth`。
- 返回：操作结果。
#### `ParseAdditive`（方法）

```cpp
inline Int32 CompiledExpression::Parser::ParseAdditive(Int32 depth)
```

函数 `ParseAdditive`：按参数完成对应操作。

- 参数 `depth`：输入参数 `depth`。
- 返回：操作结果。
## ASL/CodeDom/GoEmitter.h

#### `GoField`（类型）

```cpp
struct GoField final {
```

Go 结构体字段描述。

#### `GoField::Name`（字段）

```cpp
String Name
```

字段名（导出字段以大写字母开头）。

#### `GoField::Type`（字段）

```cpp
String Type
```

字段类型（ASL/常用语言类型名或 Go 类型名）。

#### `GoField::JsonTag`（字段）

```cpp
String JsonTag
```

json 标签名；为空时使用字段名并省略标签。

#### `GoField::OmitEmpty`（字段）

```cpp
bool OmitEmpty = false
```

是否在 json 标签中追加 omitempty。

#### `GoField::Comment`（字段）

```cpp
String Comment
```

字段注释。

#### `GoStruct`（类型）

```cpp
struct GoStruct final {
```

Go 结构体描述。

#### `GoStruct::Package`（字段）

```cpp
String Package
```

所在包名。

#### `GoStruct::Name`（字段）

```cpp
String Name
```

结构体名。

#### `GoStruct::Comment`（字段）

```cpp
String Comment
```

结构体注释。

#### `GoStruct::Fields`（字段）

```cpp
Collections::List<GoField> Fields
```

字段列表。

#### `GoEmitter`（类型）

```cpp
class GoEmitter final {
```

Go 代码生成器。

#### `GoEmitter::Emit`（方法）

```cpp
static bool Emit(const GoStruct& descriptor, String& output, String* error = nullptr)
```

生成 Go 结构体代码。

- 参数 `descriptor`：结构体描述。
- 参数 `output`：输出：生成的源码；失败时保持不变。
- 参数 `error`：可选错误消息输出。
- 返回：成功返回 true。
#### `GoEmitter::MapType`（方法）

```cpp
static String MapType(StringView type)
```

把常用类型名映射为 Go 类型。

- 参数 `type`：类型名（支持 "T[]" 切片后缀）。
- 返回：Go 类型名。
#### `GoEmitter::IsValidIdentifier`（方法）

```cpp
static bool IsValidIdentifier(StringView name) noexcept
```

判断是否为合法 Go 标识符（字母或下划线开头，后接字母/数字/下划线）。

- 参数 `name`：标识符文本。
- 返回：合法返回 true。
## ASL/CodeDom/GraphQlEmitter.h

#### `GraphQlArgument`（类型）

```cpp
struct GraphQlArgument final {
```

GraphQL 字段参数描述。

#### `GraphQlArgument::Name`（字段）

```cpp
String Name
```

参数名。

#### `GraphQlArgument::Type`（字段）

```cpp
String Type
```

参数类型（常用语言类型名或 GraphQL 类型名）。

#### `GraphQlArgument::NonNull`（字段）

```cpp
bool NonNull = false
```

是否非空（追加 !）。

#### `GraphQlArgument::DefaultValue`（字段）

```cpp
String DefaultValue
```

默认值源码文本；为空则不输出。

#### `GraphQlField`（类型）

```cpp
struct GraphQlField final {
```

GraphQL 字段描述。

#### `GraphQlField::Name`（字段）

```cpp
String Name
```

字段名。

#### `GraphQlField::Type`（字段）

```cpp
String Type
```

字段类型（支持 "T[]" 列表后缀）。

#### `GraphQlField::NonNull`（字段）

```cpp
bool NonNull = false
```

是否非空（追加 !）。

#### `GraphQlField::Description`（字段）

```cpp
String Description
```

字段描述。

#### `GraphQlField::Arguments`（字段）

```cpp
Collections::List<GraphQlArgument> Arguments
```

参数列表。

#### `GraphQlType`（类型）

```cpp
struct GraphQlType final {
```

GraphQL 对象或输入类型描述。

#### `GraphQlType::Name`（字段）

```cpp
String Name
```

类型名。

#### `GraphQlType::Description`（字段）

```cpp
String Description
```

类型描述。

#### `GraphQlType::Input`（字段）

```cpp
bool Input = false
```

为 true 时输出 input 定义，否则输出 type 定义。

#### `GraphQlType::Fields`（字段）

```cpp
Collections::List<GraphQlField> Fields
```

字段列表（至少一个）。

#### `GraphQlEnum`（类型）

```cpp
struct GraphQlEnum final {
```

GraphQL 枚举描述。

#### `GraphQlEnum::Name`（字段）

```cpp
String Name
```

枚举名。

#### `GraphQlEnum::Description`（字段）

```cpp
String Description
```

枚举描述。

#### `GraphQlEnum::Values`（字段）

```cpp
Collections::List<String> Values
```

枚举值列表（至少一个，均为合法标识符）。

#### `GraphQlEmitter`（类型）

```cpp
class GraphQlEmitter final {
```

GraphQL SDL 代码生成器。

#### `GraphQlEmitter::Emit`（方法）

```cpp
static bool Emit(const GraphQlType& descriptor, String& output, String* error = nullptr)
```

生成 GraphQL 对象 / 输入类型定义。

- 参数 `descriptor`：类型描述。
- 参数 `output`：输出：SDL 文本；失败时保持不变。
- 参数 `error`：可选错误消息输出。
- 返回：成功返回 true。
#### `GraphQlEmitter::EmitEnum`（方法）

```cpp
static bool EmitEnum(const GraphQlEnum& descriptor, String& output, String* error = nullptr)
```

生成 GraphQL 枚举定义。

- 参数 `descriptor`：枚举描述。
- 参数 `output`：输出：SDL 文本；失败时保持不变。
- 参数 `error`：可选错误消息输出。
- 返回：成功返回 true。
#### `GraphQlEmitter::MapType`（方法）

```cpp
static String MapType(StringView type)
```

把常用类型名映射为 GraphQL 类型（不含非空标记）。

- 参数 `type`：类型名（支持 "T[]" 列表后缀）。
- 返回：GraphQL 类型文本。
#### `GraphQlEmitter::IsValidIdentifier`（方法）

```cpp
static bool IsValidIdentifier(StringView name) noexcept
```

判断是否为合法 GraphQL 标识符（字母或下划线开头）。

- 参数 `name`：标识符文本。
- 返回：合法返回 true。
## ASL/CodeDom/IdentifierScanKernels.h

#### `IdentifierScanKernels`（类型）

```cpp
class IdentifierScanKernels final {
```

C++ 标识符与关键字扫描内核内核。

#### `IdentifierScanKernels::IdentifierScanKernels`（方法）

```cpp
IdentifierScanKernels()
```

静态类，禁止实例化。

#### `IdentifierScanKernels::IsStart`（方法）

```cpp
static bool IsStart(char ch) noexcept
```

判断标识符首字符。

- 参数 `ch`：输入字符。
- 返回：合法返回 true。
#### `IdentifierScanKernels::IsPart`（方法）

```cpp
static bool IsPart(char ch) noexcept
```

判断标识符后续字符。

- 参数 `ch`：输入字符。
- 返回：合法返回 true。
#### `IdentifierScanKernels::Scan`（方法）

```cpp
static SizeType Scan(StringView text, StringView* output, SizeType capacity)
```

提取文本中所有标识符视图。

- 参数 `text`：输入文本。
- 参数 `output`：输出视图数组。
- 参数 `capacity`：输出容量。
- 返回：标识符数量，容量不足返回 0。
#### `IdentifierScanKernels::CountKeywords`（方法）

```cpp
static SizeType CountKeywords(StringView text, const StringView* keywords, SizeType count)
```

统计文本中关键字出现次数（精确匹配标识符）。

- 参数 `text`：输入文本。
- 参数 `keywords`：关键字视图数组。
- 参数 `count`：关键字数量。
- 返回：命中次数。
## ASL/CodeDom/IdentifierValidate.h

#### `IdentifierValidate`（类型）

```cpp
class IdentifierValidate final {
```

C 标识符合法性校验工具。

#### `IdentifierValidate::IdentifierValidate`（方法）

```cpp
IdentifierValidate()
```

静态类，禁止实例化。

#### `IdentifierValidate::IsValid`（方法）

```cpp
static bool IsValid(StringView name)
```

判断文本是否为合法的 C/C++ 标识符。

- 参数 `name`：候选标识符。
- 返回：合法返回 true。
## ASL/CodeDom/IncludeAnalyzer.h

#### `IncludeRecord`（类型）

```cpp
struct IncludeRecord final {
```

一条 include 记录。

#### `IncludeRecord::Source`（字段）

```cpp
String Source
```

包含方路径。

#### `IncludeRecord::Target`（字段）

```cpp
String Target
```

被包含路径（原文）。

#### `IncludeRecord::Quoted`（字段）

```cpp
bool Quoted = false
```

true 表示引号形式（本地依赖）。

#### `IncludeAnalyzer`（类型）

```cpp
class IncludeAnalyzer final {
```

头文件包含依赖图。

#### `IncludeAnalyzer::IncludeAnalyzer`（方法）

```cpp
IncludeAnalyzer()
```

构造 `IncludeAnalyzer`：按参数初始化实例。

#### `IncludeAnalyzer::AddSource`（方法）

```cpp
bool AddSource(StringView path, StringView content)
```

登记一个源文件并解析其 include。

- 参数 `path`：源文件路径。
- 参数 `content`：源码文本。
- 返回：路径未登记过时返回 true。
#### `IncludeAnalyzer::SourceCount`（方法）

```cpp
SizeType SourceCount() const noexcept
```

源文件数。

#### `IncludeAnalyzer::IncludeCount`（方法）

```cpp
SizeType IncludeCount() const noexcept
```

解析到的 include 总数（含外部）。

#### `IncludeAnalyzer::HasInclude`（方法）

```cpp
bool HasInclude(StringView source, StringView target) const noexcept
```

source 是否直接包含 target（原文匹配）。

#### `IncludeAnalyzer::HasCycle`（方法）

```cpp
bool HasCycle() const
```

依赖图中是否存在环。

#### `IncludeAnalyzer::BuildTopologicalOrder`（方法）

```cpp
bool BuildTopologicalOrder(std::vector<String>& output) const
```

依赖优先的拓扑序；有环返回 false。

#### `IncludeAnalyzer::TransitiveClosureCount`（方法）

```cpp
SizeType TransitiveClosureCount(StringView source) const
```

从 source 出发可达的本地依赖数（不含自身）。

## ASL/CodeDom/IncrementalGenerator.h

#### `GenerationCache`（类型）

```cpp
class GenerationCache final {
```

代码生成结果缓存。

#### `GenerationCache::Fingerprint`（别名）

```cpp
using Fingerprint = UInt64
```

输入指纹（FNV-1a 64）。

#### `GenerationCache::GenerationCache`（方法）

```cpp
GenerationCache()
```

构造 `GenerationCache`：按参数初始化实例。

#### `GenerationCache::FingerprintOf`（方法）

```cpp
static Fingerprint FingerprintOf(StringView text) noexcept
```

计算文本指纹（FNV-1a 64，offset basis 与质数固定）。

#### `GenerationCache::ShouldGenerate`（方法）

```cpp
bool ShouldGenerate(StringView path, Fingerprint input) noexcept
```

是否需要生成；同时累计命中/未命中统计。

#### `GenerationCache::Record`（方法）

```cpp
void Record(StringView path, Fingerprint input, StringView output)
```

记录一次生成结果。

#### `GenerationCache::Get`（方法）

```cpp
StringView Get(StringView path) const noexcept
```

读取上次生成结果；未缓存返回空视图。

#### `GenerationCache::Invalidate`（方法）

```cpp
bool Invalidate(StringView path)
```

使某个路径失效。

#### `GenerationCache::Count`（方法）

```cpp
SizeType Count() const noexcept
```

缓存条目数。

#### `GenerationCache::Hits`（方法）

```cpp
SizeType Hits() const noexcept
```

ShouldGenerate 命中次数。

#### `GenerationCache::Misses`（方法）

```cpp
SizeType Misses() const noexcept
```

ShouldGenerate 未命中次数。

#### `GenerationCache::Clear`（方法）

```cpp
void Clear() noexcept
```

清空缓存、任务统计（任务列表由流水线管理）。

#### `GenerationTask`（类型）

```cpp
struct GenerationTask final {
```

一个待生成任务。

#### `GenerationTask::Path`（字段）

```cpp
String Path
```

输出路径（缓存键）。

#### `GenerationTask::Input`（字段）

```cpp
GenerationCache::Fingerprint Input
```

输入指纹。

#### `GenerationPipeline`（类型）

```cpp
class GenerationPipeline final {
```

增量生成流水线。

#### `GenerationPipeline::Generator`（别名）

```cpp
using Generator = Delegate<String(GenerationCache::Fingerprint)>
```

生成器：输入指纹，返回输出文本。

#### `GenerationPipeline::GenerationPipeline`（方法）

```cpp
GenerationPipeline()
```

构造 `GenerationPipeline`：按参数初始化实例。

#### `GenerationPipeline::AddTask`（方法）

```cpp
void AddTask(StringView path, GenerationCache::Fingerprint input)
```

添加任务。

#### `GenerationPipeline::TaskCount`（方法）

```cpp
SizeType TaskCount() const noexcept
```

任务数。

#### `GenerationPipeline::ClearTasks`（方法）

```cpp
void ClearTasks() noexcept
```

清空任务。

#### `GenerationPipeline::Run`（方法）

```cpp
bool Run(GenerationCache& cache, const Generator& generator, SizeType& generated, SizeType& skipped)
```

执行：仅生成输入变化的任务。

- 参数 `cache`：结果缓存。
- 参数 `generator`：生成器（小闭包内联存储）。
- 参数 `generated`：实际生成数（输出）
- 参数 `skipped`：跳过数（输出）
- 返回：没有生成器返回空串时返回 true。
## ASL/CodeDom/IrBuilder.h

#### `IrOpCode`（类型）

```cpp
enum class IrOpCode : UInt8 {
```

IR 操作码。

#### `Nop`（枚举值）

```cpp
Nop = 0
```

占位，不执行。

#### `Constant`（枚举值）

```cpp
Constant = 1
```

vDst = 立即数。

#### `Add`（枚举值）

```cpp
Add = 2
```

vDst = vLeft + vRight。

#### `Subtract`（枚举值）

```cpp
Subtract = 3
```

vDst = vLeft - vRight。

#### `Multiply`（枚举值）

```cpp
Multiply = 4
```

vDst = vLeft × vRight。

#### `Divide`（枚举值）

```cpp
Divide = 5
```

vDst = vLeft ÷ vRight。

#### `Negate`（枚举值）

```cpp
Negate = 6
```

vDst = -vLeft。

#### `Return`（枚举值）

```cpp
Return = 7
```

返回 vLeft。

#### `Jump`（枚举值）

```cpp
Jump = 8
```

无条件跳转到 Target。

#### `BranchIfTrue`（枚举值）

```cpp
BranchIfTrue = 9
```

vLeft 为真时跳转，否则顺序执行。

#### `BranchIfFalse`（枚举值）

```cpp
BranchIfFalse = 10
```

vLeft 为假时跳转，否则顺序执行。

#### `Halt`（枚举值）

```cpp
Halt = 11
```

停机。

#### `IrInstruction`（类型）

```cpp
struct IrInstruction final {
```

一条三地址指令。

#### `IrInstruction::Op`（字段）

```cpp
IrOpCode Op = IrOpCode::Nop
```

操作码。

#### `IrInstruction::Destination`（字段）

```cpp
UInt32 Destination
```

目标虚拟寄存器。

#### `IrInstruction::Left`（字段）

```cpp
UInt32 Left
```

左操作数。

#### `IrInstruction::Right`（字段）

```cpp
UInt32 Right
```

右操作数。

#### `IrInstruction::Immediate`（字段）

```cpp
Float64 Immediate = 0.0
```

立即数（Constant 使用）。

#### `IrInstruction::Target`（字段）

```cpp
Int32 Target = -1
```

跳转目标（-1 表示未回填）。

#### `IrBuilder`（类型）

```cpp
class IrBuilder final {
```

三地址 IR 构建器。

#### `IrBuilder::InvalidValue`（字段）

```cpp
static constexpr UInt32 InvalidValue = 0xFFFFFFFFu
```

无效虚拟寄存器。

#### `IrBuilder::EmitConstant`（方法）

```cpp
UInt32 EmitConstant(Float64 value)
```

发射常量定义。

#### `IrBuilder::EmitBinary`（方法）

```cpp
UInt32 EmitBinary(IrOpCode op, UInt32 left, UInt32 right)
```

发射二元运算（常量操作数在构建期折叠）。

#### `IrBuilder::EmitNegate`（方法）

```cpp
UInt32 EmitNegate(UInt32 value)
```

发射取负（常量折叠）。

#### `IrBuilder::EmitCopy`（方法）

```cpp
UInt32 EmitCopy(UInt32 value) noexcept
```

复制一个值（IR 中直接复用源寄存器）。

#### `IrBuilder::EmitReturn`（方法）

```cpp
void EmitReturn(UInt32 value)
```

发射返回。

#### `IrBuilder::EmitHalt`（方法）

```cpp
void EmitHalt()
```

发射停机。

#### `IrBuilder::EmitJump`（方法）

```cpp
SizeType EmitJump()
```

发射无条件跳转（目标待回填）。

#### `IrBuilder::EmitBranchIfTrue`（方法）

```cpp
SizeType EmitBranchIfTrue(UInt32 condition)
```

发射“为真跳转”（目标待回填）。

#### `IrBuilder::EmitBranchIfFalse`（方法）

```cpp
SizeType EmitBranchIfFalse(UInt32 condition)
```

发射“为假跳转”（目标待回填）。

#### `IrBuilder::PatchJump`（方法）

```cpp
bool PatchJump(SizeType index, SizeType target) noexcept
```

回填跳转目标。

- 返回：下标或目标非法返回 false。
#### `IrBuilder::EmitCount`（方法）

```cpp
SizeType EmitCount() const noexcept
```

指令数。

#### `IrBuilder::ValueCount`（方法）

```cpp
SizeType ValueCount() const noexcept
```

虚拟寄存器总数。

#### `IrBuilder::TryGetConstant`（方法）

```cpp
bool TryGetConstant(UInt32 value, Float64& result) const noexcept
```

查询某个虚拟寄存器是否为编译期常量。

#### `IrBuilder::Instructions`（方法）

```cpp
const std::vector<IrInstruction>& Instructions() const noexcept
```

只读指令序列。

#### `IrBuilder::EliminateDeadCode`（方法）

```cpp
SizeType EliminateDeadCode()
```

删除无人使用且无副作用的定义（改为 Nop）。

- 返回：删除的指令数。
#### `IrBuilder::Dump`（方法）

```cpp
String Dump() const
```

文本化 IR（每条指令一行）。

## ASL/CodeDom/IrVerifier.h

#### `IrVerificationReport`（类型）

```cpp
struct IrVerificationReport final {
```

IR 校验结果。

#### `IrVerificationReport::Ok`（字段）

```cpp
bool Ok = true
```

是否通过。

#### `IrVerificationReport::InvalidIndex`（字段）

```cpp
SizeType InvalidIndex
```

第一个非法指令下标（通过时为 0）。

#### `IrVerificationReport::Message`（字段）

```cpp
String Message
```

错误消息（通过时为空）。

#### `IrVerifier`（类型）

```cpp
class IrVerifier final {
```

IR 校验器与基本块统计。

#### `IrVerifier::IrVerifier`（方法）

```cpp
IrVerifier()
```

构造 `IrVerifier`：按参数初始化实例。

#### `IrVerifier::Verify`（方法）

```cpp
static bool Verify(const std::vector<IrInstruction>& instructions, SizeType valueCount, IrVerificationReport& report)
```

校验指令序列。

- 参数 `instructions`：指令序列。
- 参数 `valueCount`：虚拟寄存器总数。
- 参数 `report`：输出报告。
- 返回：合法返回 true。
#### `IrVerifier::CountBasicBlocks`（方法）

```cpp
static SizeType CountBasicBlocks( const std::vector<IrInstruction>& instructions) noexcept
```

基本块数（入口：0、跳转目标、终止指令的下一条）。

## ASL/CodeDom/JavaEmitter.h

#### `JavaField`（类型）

```cpp
struct JavaField final {
```

Java 字段描述。

#### `JavaField::Type`（字段）

```cpp
String Type
```

字段类型（常用语言类型名或 Java 类型名）。

#### `JavaField::Name`（字段）

```cpp
String Name
```

字段名。

#### `JavaField::Comment`（字段）

```cpp
String Comment
```

字段注释（// 行）。

#### `JavaClass`（类型）

```cpp
struct JavaClass final {
```

Java 类描述。

#### `JavaClass::Package`（字段）

```cpp
String Package
```

包名（可为空表示默认包，非空时用点分隔各段标识符）。

#### `JavaClass::Name`（字段）

```cpp
String Name
```

类名。

#### `JavaClass::Comment`（字段）

```cpp
String Comment
```

类注释。

#### `JavaClass::Fields`（字段）

```cpp
Collections::List<JavaField> Fields
```

字段列表。

#### `JavaEmitter`（类型）

```cpp
class JavaEmitter final {
```

Java POJO 代码生成器。

#### `JavaEmitter::Emit`（方法）

```cpp
static bool Emit(const JavaClass& descriptor, String& output, String* error = nullptr)
```

生成 Java 类源码。

- 参数 `descriptor`：类描述。
- 参数 `output`：输出：生成的源码；失败时保持不变。
- 参数 `error`：可选错误消息输出。
- 返回：成功返回 true。
#### `JavaEmitter::MapType`（方法）

```cpp
static String MapType(StringView type)
```

把常用类型名映射为 Java 类型。

- 参数 `type`：类型名（支持 "T[]" 列表后缀）。
- 返回：Java 类型名。
#### `JavaEmitter::IsValidIdentifier`（方法）

```cpp
static bool IsValidIdentifier(StringView name) noexcept
```

判断是否为合法 Java 标识符（字母/下划线/美元符开头，后接字母/数字/下划线/美元符）。

- 参数 `name`：标识符文本。
- 返回：合法返回 true。
## ASL/CodeDom/JsonSchemaEmitter.h

#### `JsonSchemaProperty`（类型）

```cpp
struct JsonSchemaProperty final {
```

JSON Schema 属性描述。

#### `JsonSchemaProperty::Name`（字段）

```cpp
String Name
```

属性名（对象键）。

#### `JsonSchemaProperty::Type`（字段）

```cpp
String Type
```

属性类型（常用语言类型名，支持 "T[]" 数组后缀）。

#### `JsonSchemaProperty::Required`（字段）

```cpp
bool Required = false
```

是否列入 required 数组。

#### `JsonSchemaProperty::Description`（字段）

```cpp
String Description
```

属性说明文本。

#### `JsonSchemaProperty::HasMinimum`（字段）

```cpp
bool HasMinimum = false
```

是否输出 minimum 约束。

#### `JsonSchemaProperty::Minimum`（字段）

```cpp
Int64 Minimum
```

minimum 约束值。

#### `JsonSchemaProperty::HasMaximum`（字段）

```cpp
bool HasMaximum = false
```

是否输出 maximum 约束。

#### `JsonSchemaProperty::Maximum`（字段）

```cpp
Int64 Maximum
```

maximum 约束值。

#### `JsonSchemaProperty::MaxLength`（字段）

```cpp
SizeType MaxLength
```

字符串最大长度；0 表示不限制。

#### `JsonSchemaProperty::Pattern`（字段）

```cpp
String Pattern
```

正则模式文本；为空则不输出。

#### `JsonSchemaObject`（类型）

```cpp
struct JsonSchemaObject final {
```

JSON Schema 对象描述。

#### `JsonSchemaObject::Title`（字段）

```cpp
String Title
```

schema 标题（非空）。

#### `JsonSchemaObject::Description`（字段）

```cpp
String Description
```

schema 说明。

#### `JsonSchemaObject::Properties`（字段）

```cpp
Collections::List<JsonSchemaProperty> Properties
```

属性列表。

#### `JsonSchemaEmitter`（类型）

```cpp
class JsonSchemaEmitter final {
```

JSON Schema 生成器。

#### `JsonSchemaEmitter::Emit`（方法）

```cpp
static bool Emit(const JsonSchemaObject& descriptor, String& output, String* error = nullptr)
```

生成 JSON Schema 文本。

- 参数 `descriptor`：对象描述。
- 参数 `output`：输出：生成的 JSON 文本；失败时保持不变。
- 参数 `error`：可选错误消息输出。
- 返回：成功返回 true。
#### `JsonSchemaEmitter::MapType`（方法）

```cpp
static String MapType(StringView type)
```

把常用类型名映射为 JSON Schema type 值。

- 参数 `type`：类型名（支持 "T[]" 数组后缀）。
- 返回："integer" / "number" / "boolean" / "string" / "array" / "object"。
## ASL/CodeDom/Lexer.h

#### `TokenKind`（类型）

```cpp
enum class TokenKind : UInt8 {
```

词法单元种类。

#### `Identifier`（枚举值）

```cpp
Identifier = 1
```

标识符。

#### `Number`（枚举值）

```cpp
Number = 2
```

数字字面量。

#### `String`（枚举值）

```cpp
String = 3
```

字符串字面量（含引号）。

#### `Punctuator`（枚举值）

```cpp
Punctuator = 4
```

单字符标点。

#### `Comment`（枚举值）

```cpp
Comment = 5
```

注释原文。

#### `Invalid`（枚举值）

```cpp
Invalid = 6
```

无法归类的字符或未闭合字符串。

#### `End`（枚举值）

```cpp
End = 7
```

输入结束。

#### `Token`（类型）

```cpp
struct Token {
```

带源码位置的词法单元。

#### `Token::Kind`（字段）

```cpp
TokenKind Kind = TokenKind::End
```

种类。

#### `Token::Text`（字段）

```cpp
String Text
```

原文。

#### `Token::Line`（字段）

```cpp
Int64 Line = 1
```

起始行（从 1 起）。

#### `Token::Column`（字段）

```cpp
Int64 Column = 1
```

起始列（从 1 起）。

#### `Lexer`（类型）

```cpp
class Lexer final {
```

增量词法分析器。

#### `Lexer::Lexer`（方法）

```cpp
explicit Lexer(StringView source) noexcept : source_(source)
```

构造。

#### `Lexer::Next`（方法）

```cpp
Token Next() noexcept
```

下一个 token（不含换行空白）。

#### `Lexer::Position`（方法）

```cpp
SizeType Position() const noexcept
```

当前字符下标。

#### `TokenStream`（类型）

```cpp
class TokenStream final {
```

一次性 token 序列，提供前瞻与期望匹配。

#### `TokenStream::TokenStream`（方法）

```cpp
explicit TokenStream(StringView source)
```

构造时完成整段词法分析。

#### `TokenStream::Peek`（方法）

```cpp
const Token& Peek(SizeType offset = 0) const noexcept
```

前瞻第 offset 个 token；越界返回 End。

#### `TokenStream::Consume`（方法）

```cpp
Token Consume() noexcept
```

消费一个 token；越过 End 后重复返回 End。

#### `TokenStream::Is`（方法）

```cpp
bool Is(TokenKind kind) const noexcept
```

当前 token 是否为指定种类。

#### `TokenStream::IsText`（方法）

```cpp
bool IsText(StringView text) const noexcept
```

当前 token 文本是否等于 text。

#### `TokenStream::Expect`（方法）

```cpp
bool Expect(TokenKind kind, Token& out) noexcept
```

匹配种类；成功则消费并写入 out。

#### `TokenStream::Position`（方法）

```cpp
SizeType Position() const noexcept
```

已消费的 token 数。

## ASL/CodeDom/LineNumberDirective.h

#### `LineNumberDirective`（类型）

```cpp
class LineNumberDirective final {
```

#line 指令格式化工具。

#### `LineNumberDirective::LineNumberDirective`（方法）

```cpp
LineNumberDirective()
```

静态类，禁止实例化。

#### `LineNumberDirective::Format`（方法）

```cpp
static SizeType Format(UInt32 line, StringView file, String& output, char newline = '\n')
```

格式化 #line N "file" 指令行。

- 参数 `line`：行号。
- 参数 `file`：源文件名（不含换行）。
- 参数 `output`：输出字符串（先清空）。
- 参数 `newline`：行尾字符。
- 返回：输出字节数；文件名非法返回 0。
## ASL/CodeDom/MacroArgSplit.h

#### `MacroArgSplit`（类型）

```cpp
class MacroArgSplit final {
```

宏参数列表拆分工具内核。

#### `MacroArgSplit::MacroArgSplit`（方法）

```cpp
MacroArgSplit()
```

静态类，禁止实例化。

#### `MacroArgSplit::Split`（方法）

```cpp
static SizeType Split(StringView args, StringView* output, SizeType capacity)
```

按顶层逗号拆分宏实参（忽略括号与引号内逗号）。

- 参数 `args`：参数列表文本。
- 参数 `output`：输出参数视图数组。
- 参数 `capacity`：输出容量。
- 返回：参数个数，括号不配对或容量不足返回 0。
#### `MacroArgSplit::Count`（方法）

```cpp
static SizeType Count(StringView args) noexcept
```

统计宏实参个数。

- 参数 `args`：参数列表文本。
- 返回：参数个数，非法返回 0。
## ASL/CodeDom/MarkdownDocEmitter.h

#### `MarkdownField`（类型）

```cpp
struct MarkdownField final {
```

Markdown 字段条目。

#### `MarkdownField::Name`（字段）

```cpp
String Name
```

字段名。

#### `MarkdownField::Type`（字段）

```cpp
String Type
```

字段类型。

#### `MarkdownField::Description`（字段）

```cpp
String Description
```

字段说明。

#### `MarkdownMethod`（类型）

```cpp
struct MarkdownMethod final {
```

Markdown 方法条目。

#### `MarkdownMethod::Name`（字段）

```cpp
String Name
```

方法名（类型内唯一）。

#### `MarkdownMethod::Signature`（字段）

```cpp
String Signature
```

完整签名文本；为空时以 Name 代替。

#### `MarkdownMethod::Description`（字段）

```cpp
String Description
```

方法说明。

#### `MarkdownMethod::Returns`（字段）

```cpp
String Returns
```

返回类型文本；为空则不输出 Returns 行。

#### `MarkdownType`（类型）

```cpp
struct MarkdownType final {
```

Markdown 类型条目。

#### `MarkdownType::Name`（字段）

```cpp
String Name
```

类型名。

#### `MarkdownType::String`（方法）

```cpp
String Kind = String("class")
```

类型种类（class / struct / interface 等）。

#### `MarkdownType::Summary`（字段）

```cpp
String Summary
```

类型摘要。

#### `MarkdownType::Fields`（字段）

```cpp
Collections::List<MarkdownField> Fields
```

字段列表。

#### `MarkdownType::Methods`（字段）

```cpp
Collections::List<MarkdownMethod> Methods
```

方法列表。

#### `MarkdownModule`（类型）

```cpp
struct MarkdownModule final {
```

Markdown 模块文档描述。

#### `MarkdownModule::Name`（字段）

```cpp
String Name
```

模块名。

#### `MarkdownModule::Summary`（字段）

```cpp
String Summary
```

模块简介。

#### `MarkdownModule::Types`（字段）

```cpp
Collections::List<MarkdownType> Types
```

类型列表。

#### `MarkdownDocEmitter`（类型）

```cpp
class MarkdownDocEmitter final {
```

Markdown API 文档生成器。

#### `MarkdownDocEmitter::Emit`（方法）

```cpp
static bool Emit(const MarkdownModule& module, String& output, String* error = nullptr)
```

生成 Markdown 文档文本。

- 参数 `module`：模块描述。
- 参数 `output`：输出：Markdown 文本；失败时保持不变。
- 参数 `error`：可选错误消息输出。
- 返回：成功返回 true。
#### `MarkdownDocEmitter::EscapeCell`（方法）

```cpp
static String EscapeCell(StringView text)
```

转义 Markdown 表格单元格文本（竖线转义、换行替换为空格）。

- 参数 `text`：原始文本。
- 返回：转义后文本。
## ASL/CodeDom/MermaidEmitter.h

#### `MermaidNode`（类型）

```cpp
struct MermaidNode final {
```

流程图节点描述。

#### `MermaidNode::Id`（字段）

```cpp
String Id
```

节点标识（合法标识符，全图唯一）。

#### `MermaidNode::Label`（字段）

```cpp
String Label
```

节点显示标签；为空时仅输出标识。

#### `MermaidEdge`（类型）

```cpp
struct MermaidEdge final {
```

流程图边描述。

#### `MermaidEdge::From`（字段）

```cpp
String From
```

起点节点标识。

#### `MermaidEdge::To`（字段）

```cpp
String To
```

终点节点标识。

#### `MermaidEdge::Label`（字段）

```cpp
String Label
```

边标签；为空则不带标签。

#### `MermaidEdge::Dashed`（字段）

```cpp
bool Dashed = false
```

是否为虚线边。

#### `MermaidClass`（类型）

```cpp
struct MermaidClass final {
```

类图成员/类描述。

#### `MermaidClass::Name`（字段）

```cpp
String Name
```

类名（合法标识符，全图唯一）。

#### `MermaidClass::Members`（字段）

```cpp
Collections::List<String> Members
```

成员行文本（如 "+int id"）。

#### `MermaidRelation`（类型）

```cpp
struct MermaidRelation final {
```

类图关系描述。

#### `MermaidRelation::From`（字段）

```cpp
String From
```

起点类名。

#### `MermaidRelation::To`（字段）

```cpp
String To
```

终点类名。

#### `MermaidRelation::Label`（字段）

```cpp
String Label
```

关系标签；为空则不带标签。

#### `MermaidRelation::String`（方法）

```cpp
String Kind = String("association")
```

关系类型：association / inherits / composition / aggregation。

#### `MermaidEmitter`（类型）

```cpp
class MermaidEmitter final {
```

Mermaid 文本图生成器。

#### `MermaidEmitter::Flowchart`（方法）

```cpp
static bool Flowchart(const String& title, const Collections::List<MermaidNode>& nodes, const Collections::List<MermaidEdge>& edges, String& output, String* error = nullptr)
```

生成 Mermaid 流程图。

- 参数 `title`：图标题；为空不输出注释行。
- 参数 `nodes`：节点列表。
- 参数 `edges`：边列表。
- 参数 `output`：输出：Mermaid 文本；失败时保持不变。
- 参数 `error`：可选错误消息输出。
- 返回：成功返回 true。
#### `MermaidEmitter::ClassDiagram`（方法）

```cpp
static bool ClassDiagram(const String& title, const Collections::List<MermaidClass>& classes, const Collections::List<MermaidRelation>& relations, String& output, String* error = nullptr)
```

生成 Mermaid 类图。

- 参数 `title`：图标题；为空不输出注释行。
- 参数 `classes`：类列表。
- 参数 `relations`：关系列表。
- 参数 `output`：输出：Mermaid 文本；失败时保持不变。
- 参数 `error`：可选错误消息输出。
- 返回：成功返回 true。
#### `MermaidEmitter::IsValidIdentifier`（方法）

```cpp
static bool IsValidIdentifier(StringView name) noexcept
```

判断是否为合法 Mermaid 标识符。

- 参数 `name`：标识符文本。
- 返回：合法返回 true。
## ASL/CodeDom/NamespaceDepth.h

#### `NamespaceDepth`（类型）

```cpp
class NamespaceDepth final {
```

命名空间大括号深度工具。

#### `NamespaceDepth::NamespaceDepth`（方法）

```cpp
NamespaceDepth()
```

静态类，禁止实例化。

#### `NamespaceDepth::Count`（方法）

```cpp
static SizeType Count(StringView source)
```

扫描源码中的最大花括号嵌套深度，跳过字符串与注释。

- 参数 `source`：源码文本。
- 返回：最大嵌套层数。
## ASL/CodeDom/OpenApiEmitter.h

#### `OpenApiParameter`（类型）

```cpp
struct OpenApiParameter final {
```

OpenAPI 参数描述。

#### `OpenApiParameter::Name`（字段）

```cpp
String Name
```

参数名。

#### `OpenApiParameter::String`（方法）

```cpp
String In = String("query")
```

参数位置：query / header / path / cookie。

#### `OpenApiParameter::Required`（字段）

```cpp
bool Required = false
```

是否必填。

#### `OpenApiParameter::String`（方法）

```cpp
String Type = String("String")
```

参数类型（常用语言类型名）。

#### `OpenApiParameter::Description`（字段）

```cpp
String Description
```

参数说明。

#### `OpenApiResponse`（类型）

```cpp
struct OpenApiResponse final {
```

OpenAPI 响应描述。

#### `OpenApiResponse::String`（方法）

```cpp
String Status = String("200")
```

HTTP 状态码文本，默认 "200"。

#### `OpenApiResponse::String`（方法）

```cpp
String Description = String("OK")
```

响应说明，默认 "OK"。

#### `OpenApiResponse::SchemaType`（字段）

```cpp
String SchemaType
```

响应体类型；为空表示无响应体。

#### `OpenApiOperation`（类型）

```cpp
struct OpenApiOperation final {
```

OpenAPI 操作描述。

#### `OpenApiOperation::String`（方法）

```cpp
String Method = String("get")
```

HTTP 方法（get/post/put/delete/patch/head/options/trace）。

#### `OpenApiOperation::Path`（字段）

```cpp
String Path
```

路径模板（以 '/' 开头）。

#### `OpenApiOperation::OperationId`（字段）

```cpp
String OperationId
```

操作标识。

#### `OpenApiOperation::Summary`（字段）

```cpp
String Summary
```

操作摘要。

#### `OpenApiOperation::Parameters`（字段）

```cpp
Collections::List<OpenApiParameter> Parameters
```

参数列表。

#### `OpenApiOperation::Responses`（字段）

```cpp
Collections::List<OpenApiResponse> Responses
```

响应列表（至少一个）。

#### `OpenApiInfo`（类型）

```cpp
struct OpenApiInfo final {
```

OpenAPI 文档元信息。

#### `OpenApiInfo::String`（方法）

```cpp
String Title = String("API")
```

API 标题。

#### `OpenApiInfo::String`（方法）

```cpp
String Version = String("1.0.0")
```

API 版本。

#### `OpenApiInfo::Description`（字段）

```cpp
String Description
```

API 描述。

#### `OpenApiDocument`（类型）

```cpp
struct OpenApiDocument final {
```

OpenAPI 文档模型。

#### `OpenApiDocument::Info`（字段）

```cpp
OpenApiInfo Info
```

文档元信息。

#### `OpenApiDocument::Operations`（字段）

```cpp
Collections::List<OpenApiOperation> Operations
```

操作列表（可为空）。

#### `OpenApiEmitter`（类型）

```cpp
class OpenApiEmitter final {
```

OpenAPI 3.0 YAML 生成器。

#### `OpenApiEmitter::Emit`（方法）

```cpp
static bool Emit(const OpenApiDocument& document, String& output, String* error = nullptr)
```

生成 OpenAPI YAML 文档。

- 参数 `document`：文档模型。
- 参数 `output`：输出：YAML 文本；失败时保持不变。
- 参数 `error`：可选错误消息输出。
- 返回：成功返回 true。
#### `OpenApiEmitter::MapType`（方法）

```cpp
static String MapType(StringView type)
```

把常用类型名映射为 OpenAPI schema type。

- 参数 `type`：类型名（数组返回 array）。
- 返回：Schema type 文本。
## ASL/CodeDom/ParameterStructGenerator.h

#### `StructMember`（类型）

```cpp
struct StructMember final {
```

结构体成员描述。

#### `StructMember::Type`（字段）

```cpp
Graphics::Compute::ParameterType Type = Graphics::Compute::ParameterType::Float
```

参数类型。

#### `StructMember::Name`（字段）

```cpp
String Name
```

成员名。

#### `ParameterStructGenerator`（类型）

```cpp
class ParameterStructGenerator final {
```

参数结构体镜像生成器。

#### `ParameterStructGenerator::ParameterStructGenerator`（方法）

```cpp
ParameterStructGenerator()
```

构造 `ParameterStructGenerator`：按参数初始化实例。

#### `ParameterStructGenerator::GenerateCppMirror`（方法）

```cpp
static String GenerateCppMirror( Graphics::Compute::ShaderLayout layout, StringView name, const StructMember* members, SizeType count)
```

生成 C++ 镜像结构体与偏移断言。

#### `ParameterStructGenerator::GenerateOffsetReport`（方法）

```cpp
static String GenerateOffsetReport( Graphics::Compute::ShaderLayout layout, StringView name, const StructMember* members, SizeType count)
```

生成偏移报告（诊断用）。

## ASL/CodeDom/Preprocessor.h

#### `Preprocessor`（类型）

```cpp
class Preprocessor final {
```

C 风格行式预处理器。

#### `Preprocessor::IncludeHandler`（别名）

```cpp
using IncludeHandler = bool (*)(StringView name, void* context, String& content)
```

#include 回调：返回 false 表示读取失败。

#### `Preprocessor::SetIncludeHandler`（方法）

```cpp
void SetIncludeHandler(IncludeHandler handler, void* context) noexcept
```

设置 #include 回调。

#### `Preprocessor::DefineObject`（方法）

```cpp
bool DefineObject(StringView name, StringView body)
```

定义对象宏。

- 参数 `name`：宏名。
- 参数 `body`：替换体。
- 返回：名字合法返回 true。
#### `Preprocessor::DefineFunction`（方法）

```cpp
bool DefineFunction(StringView name, StringView parameters, StringView body)
```

定义函数宏。

- 参数 `name`：宏名。
- 参数 `parameters`：逗号分隔的参数名。
- 参数 `body`：替换体。
- 返回：名字与参数合法返回 true。
#### `Preprocessor::Undefine`（方法）

```cpp
bool Undefine(StringView name)
```

删除宏定义。

#### `Preprocessor::IsDefined`（方法）

```cpp
bool IsDefined(StringView name) const noexcept
```

宏是否已定义。

#### `Preprocessor::MacroCount`（方法）

```cpp
SizeType MacroCount() const noexcept
```

宏数量。

#### `Preprocessor::Process`（方法）

```cpp
bool Process(StringView source, String& output, String& error)
```

处理一段源码。

- 参数 `source`：源码文本。
- 参数 `output`：输出文本。
- 参数 `error`：失败原因。
- 返回：成功返回 true。
## ASL/CodeDom/PreprocessorDirective.h

#### `PreprocessorDirective`（类型）

```cpp
class PreprocessorDirective final {
```

预处理指令行解析工具。

#### `PreprocessorDirective::PreprocessorDirective`（方法）

```cpp
PreprocessorDirective()
```

静态类，禁止实例化。

#### `PreprocessorDirective::Info`（类型）

```cpp
struct Info {
```

预处理指令解析结果。

#### `PreprocessorDirective::Info::Directive`（字段）

```cpp
StringView Directive
```

指令名视图（不含 #）。

#### `PreprocessorDirective::Info::Argument`（字段）

```cpp
StringView Argument
```

指令参数视图（已裁剪）。

#### `PreprocessorDirective::Info::IsAngled`（字段）

```cpp
bool IsAngled = false
```

是否为尖括号包含路径。

#### `PreprocessorDirective::Info::Valid`（字段）

```cpp
bool Valid = false
```

解析是否成功。

#### `PreprocessorDirective::Parse`（方法）

```cpp
static bool Parse(StringView line, Info& info) noexcept
```

解析单行预处理指令。

- 参数 `line`：输入行。
- 参数 `info`：输出信息。
- 返回：合法指令返回 true。
#### `PreprocessorDirective::IncludePath`（方法）

```cpp
static bool IncludePath(StringView line, String& path, bool& angled)
```

提取 #include 的路径并判断是否尖括号形式。

- 参数 `line`：输入行。
- 参数 `path`：输出路径（先清空）。
- 参数 `angled`：输出是否尖括号。
- 返回：合法 include 返回 true。
#### `PreprocessorDirective::DefineName`（方法）

```cpp
static bool DefineName(StringView line, StringView& name, StringView& value) noexcept
```

提取 #define 的宏名与替换文本。

- 参数 `line`：输入行。
- 参数 `name`：输出宏名视图。
- 参数 `value`：输出替换文本视图（可为空）。
- 返回：合法 define 返回 true。
#### `PreprocessorDirective::IsDirective`（方法）

```cpp
static bool IsDirective(StringView line, StringView directive) noexcept
```

判断行是否为指定名称的预处理指令。

- 参数 `line`：输入行。
- 参数 `directive`：指令名（不含 #）。
- 返回：匹配返回 true。
## ASL/CodeDom/ProtoSchemaGenerator.h

#### `ProtoField`（类型）

```cpp
struct ProtoField {
```

proto 字段描述。

#### `ProtoField::Type`（字段）

```cpp
String Type
```

类型（可用 ASL 类型名，生成时映射）。

#### `ProtoField::Name`（字段）

```cpp
String Name
```

字段名。

#### `ProtoField::Number`（字段）

```cpp
Int32 Number
```

字段编号（1..536870911）。

#### `ProtoField::Repeated`（字段）

```cpp
bool Repeated = false
```

是否 repeated。

#### `ProtoMessage`（类型）

```cpp
struct ProtoMessage {
```

proto 消息描述。

#### `ProtoMessage::Name`（字段）

```cpp
String Name
```

消息名。

#### `ProtoMessage::Fields`（字段）

```cpp
Collections::List<ProtoField> Fields
```

字段列表。

#### `ProtoRpc`（类型）

```cpp
struct ProtoRpc {
```

proto RPC 描述。

#### `ProtoRpc::Name`（字段）

```cpp
String Name
```

方法名。

#### `ProtoRpc::RequestType`（字段）

```cpp
String RequestType
```

请求消息类型。

#### `ProtoRpc::ResponseType`（字段）

```cpp
String ResponseType
```

响应消息类型。

#### `ProtoRpc::ClientStreaming`（字段）

```cpp
bool ClientStreaming = false
```

是否客户端流式。

#### `ProtoRpc::ServerStreaming`（字段）

```cpp
bool ServerStreaming = false
```

是否服务端流式。

#### `ProtoService`（类型）

```cpp
struct ProtoService {
```

proto 服务描述。

#### `ProtoService::Name`（字段）

```cpp
String Name
```

服务名。

#### `ProtoService::Methods`（字段）

```cpp
Collections::List<ProtoRpc> Methods
```

方法列表。

#### `ProtoFile`（类型）

```cpp
struct ProtoFile {
```

proto 文件描述。

#### `ProtoFile::Package`（字段）

```cpp
String Package
```

包名（可空，多级用点分隔）。

#### `ProtoFile::Messages`（字段）

```cpp
Collections::List<ProtoMessage> Messages
```

消息列表。

#### `ProtoFile::Services`（字段）

```cpp
Collections::List<ProtoService> Services
```

服务列表。

#### `ProtoSchemaGenerator`（类型）

```cpp
class ProtoSchemaGenerator final {
```

proto3 schema 生成器。

#### `ProtoSchemaGenerator::MaxFieldNumber`（字段）

```cpp
static constexpr Int32 MaxFieldNumber = 536870911
```

字段编号上限。

#### `ProtoSchemaGenerator::ProtoSchemaGenerator`（方法）

```cpp
ProtoSchemaGenerator()
```

静态类，禁止实例化。

#### `ProtoSchemaGenerator::Emit`（方法）

```cpp
static bool Emit(const ProtoFile& file, String& output, String* error = nullptr)
```

把描述渲染成 .proto 文本。

- 参数 `file`：文件描述。
- 参数 `output`：输出文本；失败时保持不变。
- 参数 `error`：可选错误说明。
- 返回：成功返回 true。
#### `ProtoSchemaGenerator::MapType`（方法）

```cpp
static String MapType(StringView type)
```

ASL 类型名映射为 proto3 标量类型。

- 参数 `type`：类型名。
- 返回：proto 类型名；未知类型原样返回。
#### `ProtoSchemaGenerator::IsValidIdentifier`（方法）

```cpp
static bool IsValidIdentifier(StringView name)
```

是否为合法 proto 标识符。

- 参数 `name`：名字。
- 返回：合法返回 true。
## ASL/CodeDom/PythonEmitter.h

#### `PythonField`（类型）

```cpp
struct PythonField final {
```

Python dataclass 字段描述。

#### `PythonField::Name`（字段）

```cpp
String Name
```

字段名。

#### `PythonField::Type`（字段）

```cpp
String Type
```

字段类型（常用语言类型名或 Python 类型名）。

#### `PythonField::Default`（字段）

```cpp
String Default
```

显式默认值源码文本；为空且 Optional 为 true 时输出 None。

#### `PythonField::Comment`（字段）

```cpp
String Comment
```

字段注释（行尾 # 注释）。

#### `PythonField::Optional`（字段）

```cpp
bool Optional = false
```

是否包装为 Optional[T]。

#### `PythonClass`（类型）

```cpp
struct PythonClass final {
```

Python dataclass 描述。

#### `PythonClass::Name`（字段）

```cpp
String Name
```

类名。

#### `PythonClass::Comment`（字段）

```cpp
String Comment
```

类文档注释。

#### `PythonClass::Base`（字段）

```cpp
String Base
```

可选基类名（为空表示无基类）。

#### `PythonClass::Fields`（字段）

```cpp
Collections::List<PythonField> Fields
```

字段列表。

#### `PythonEmitter`（类型）

```cpp
class PythonEmitter final {
```

Python dataclass 代码生成器。

#### `PythonEmitter::Emit`（方法）

```cpp
static bool Emit(const PythonClass& descriptor, String& output, String* error = nullptr)
```

生成 Python dataclass 源码。

- 参数 `descriptor`：数据类描述。
- 参数 `output`：输出：生成的源码；失败时保持不变。
- 参数 `error`：可选错误消息输出。
- 返回：成功返回 true。
#### `PythonEmitter::MapType`（方法）

```cpp
static String MapType(StringView type)
```

把常用类型名映射为 Python 类型注解。

- 参数 `type`：类型名（支持 "T[]" 列表后缀）。
- 返回：Python 类型文本。
#### `PythonEmitter::IsValidIdentifier`（方法）

```cpp
static bool IsValidIdentifier(StringView name) noexcept
```

判断是否为合法 Python 标识符（字母或下划线开头，后接字母/数字/下划线）。

- 参数 `name`：标识符文本。
- 返回：合法返回 true。
## ASL/CodeDom/RustEmitter.h

#### `RustField`（类型）

```cpp
struct RustField final {
```

Rust 结构体字段描述。

#### `RustField::Name`（字段）

```cpp
String Name
```

字段名（snake_case）。

#### `RustField::Type`（字段）

```cpp
String Type
```

字段类型（常用语言类型名或 Rust 类型名）。

#### `RustField::Optional`（字段）

```cpp
bool Optional = false
```

是否包装为 Option<T>。

#### `RustField::Comment`（字段）

```cpp
String Comment
```

字段文档注释。

#### `RustVariant`（类型）

```cpp
struct RustVariant final {
```

Rust 枚举变体描述。

#### `RustVariant::Name`（字段）

```cpp
String Name
```

变体名（UpperCamelCase）。

#### `RustVariant::Comment`（字段）

```cpp
String Comment
```

变体文档注释。

#### `RustType`（类型）

```cpp
struct RustType final {
```

Rust 类型描述（结构体或枚举）。

#### `RustType::Name`（字段）

```cpp
String Name
```

类型名。

#### `RustType::Comment`（字段）

```cpp
String Comment
```

类型文档注释。

#### `RustType::IsEnum`（字段）

```cpp
bool IsEnum = false
```

为 true 时按枚举生成，否则按结构体生成。

#### `RustType::Fields`（字段）

```cpp
Collections::List<RustField> Fields
```

结构体字段列表（IsEnum 为 false 时使用）。

#### `RustType::Variants`（字段）

```cpp
Collections::List<RustVariant> Variants
```

枚举变体列表（IsEnum 为 true 时使用）。

#### `RustEmitter`（类型）

```cpp
class RustEmitter final {
```

Rust 结构体 / 枚举代码生成器。

#### `RustEmitter::Emit`（方法）

```cpp
static bool Emit(const RustType& descriptor, String& output, String* error = nullptr)
```

生成 Rust 类型定义。

- 参数 `descriptor`：类型描述。
- 参数 `output`：输出：生成的源码；失败时保持不变。
- 参数 `error`：可选错误消息输出。
- 返回：成功返回 true。
#### `RustEmitter::MapType`（方法）

```cpp
static String MapType(StringView type)
```

把常用类型名映射为 Rust 类型。

- 参数 `type`：类型名（支持 "T[]" 切片后缀）。
- 返回：Rust 类型名。
#### `RustEmitter::IsValidIdentifier`（方法）

```cpp
static bool IsValidIdentifier(StringView name) noexcept
```

判断是否为合法 Rust 标识符（字母或下划线开头，后接字母/数字/下划线）。

- 参数 `name`：标识符文本。
- 返回：合法返回 true。
## ASL/CodeDom/ShaderDiagnostic.h

#### `ShaderDiagnosticSeverity`（类型）

```cpp
enum class ShaderDiagnosticSeverity : UInt8 {
```

诊断级别。

#### `Information`（枚举值）

```cpp
Information = 0
```

提示。

#### `Warning`（枚举值）

```cpp
Warning = 1
```

警告。

#### `Error`（枚举值）

```cpp
Error = 2
```

错误。

#### `ShaderDiagnosticEntry`（类型）

```cpp
struct ShaderDiagnosticEntry final {
```

一条着色器诊断。

#### `ShaderDiagnosticEntry::Severity`（字段）

```cpp
ShaderDiagnosticSeverity Severity = ShaderDiagnosticSeverity::Information
```

级别。

#### `ShaderDiagnosticEntry::Code`（字段）

```cpp
UInt32 Code
```

诊断码。

#### `ShaderDiagnosticEntry::File`（字段）

```cpp
String File
```

来源文件。

#### `ShaderDiagnosticEntry::Line`（字段）

```cpp
UInt32 Line
```

行号。

#### `ShaderDiagnosticEntry::Column`（字段）

```cpp
UInt32 Column
```

列号。

#### `ShaderDiagnosticSink`（类型）

```cpp
class ShaderDiagnosticSink final {
```

诊断收集器。

#### `ShaderDiagnosticSink::MaximumDiagnostics`（字段）

```cpp
static constexpr SizeType MaximumDiagnostics = 32
```

最大诊断条数。

#### `ShaderDiagnosticSink::ShaderDiagnosticSink`（方法）

```cpp
ShaderDiagnosticSink()
```

构造 `ShaderDiagnosticSink`：按参数初始化实例。

#### `ShaderDiagnosticSink::Add`（方法）

```cpp
bool Add(ShaderDiagnosticSeverity severity, UInt32 code, StringView file, UInt32 line, UInt32 column) noexcept
```

添加一条诊断；重复或满表时返回 false。

#### `ShaderDiagnosticSink::Count`（方法）

```cpp
SizeType Count() const noexcept
```

诊断条数。

#### `ShaderDiagnosticSink::CountOf`（方法）

```cpp
SizeType CountOf(ShaderDiagnosticSeverity severity) const noexcept
```

指定级别的条数。

#### `ShaderDiagnosticSink::HasErrors`（方法）

```cpp
bool HasErrors() const noexcept
```

是否有错误。

#### `ShaderDiagnosticSink::At`（方法）

```cpp
const ShaderDiagnosticEntry* At(SizeType index) const noexcept
```

第 index 条（越界返回 nullptr）。

#### `ShaderDiagnosticSink::UniqueCount`（方法）

```cpp
SizeType UniqueCount() const noexcept
```

去重后的条数（Add 已去重，此函数用于诊断状态确认）。

#### `ShaderDiagnosticSink::Format`（方法）

```cpp
String Format(SizeType index) const
```

格式化为 `file:line:col: severity E####: message ####`。

#### `ShaderDiagnosticSink::Clear`（方法）

```cpp
void Clear() noexcept
```

清空。

## ASL/CodeDom/SourceGenerator.h

#### `FieldDescriptor`（类型）

```cpp
struct FieldDescriptor final {
```

字段描述：类型与名字。

#### `FieldDescriptor::Type`（字段）

```cpp
String Type
```

字段类型。

#### `FieldDescriptor::Name`（字段）

```cpp
String Name
```

字段名。

#### `StructDescriptor`（类型）

```cpp
struct StructDescriptor final {
```

结构体描述。

#### `StructDescriptor::Name`（字段）

```cpp
String Name
```

结构体名。

#### `StructDescriptor::Fields`（字段）

```cpp
std::vector<FieldDescriptor> Fields
```

字段列表。

#### `EnumDescriptor`（类型）

```cpp
struct EnumDescriptor final {
```

枚举描述。

#### `EnumDescriptor::Name`（字段）

```cpp
String Name
```

枚举名。

#### `EnumDescriptor::Values`（字段）

```cpp
std::vector<String> Values
```

枚举值名列表。

#### `SourceGenerator`（类型）

```cpp
class SourceGenerator final {
```

确定性 C++ 源码片段生成器。

#### `SourceGenerator::SourceGenerator`（方法）

```cpp
SourceGenerator()
```

构造 `SourceGenerator`：按参数初始化实例。

#### `SourceGenerator::GenerateStruct`（方法）

```cpp
static String GenerateStruct(const StructDescriptor& descriptor)
```

生成 struct 声明（字段默认初始化为空）。

#### `SourceGenerator::GenerateEnumMapping`（方法）

```cpp
static String GenerateEnumMapping(const EnumDescriptor& descriptor)
```

生成枚举值到 const char* 的映射函数。

#### `SourceGenerator::GenerateEquality`（方法）

```cpp
static String GenerateEquality(const StructDescriptor& descriptor)
```

生成逐字段相等的 operator==。

#### `SourceGenerator::GenerateForwardDeclarations`（方法）

```cpp
static String GenerateForwardDeclarations(const std::vector<String>& names)
```

生成一组 struct 前向声明。

- 参数 `names`：类型名列表；空名跳过。
## ASL/CodeDom/SqlDdlGenerator.h

#### `SqlDialect`（类型）

```cpp
enum class SqlDialect : UInt8 {
```

SQL 方言。

#### `Generic`（枚举值）

```cpp
Generic = 0
```

通用方言，标识符用双引号。

#### `Sqlite`（枚举值）

```cpp
Sqlite = 1
```

SQLite，标识符用双引号。

#### `Postgres`（枚举值）

```cpp
Postgres = 2
```

PostgreSQL，标识符用双引号。

#### `MySql`（枚举值）

```cpp
MySql = 3
```

MySQL，标识符用反引号。

#### `SqlColumn`（类型）

```cpp
struct SqlColumn {
```

一列描述。

#### `SqlColumn::Name`（字段）

```cpp
String Name
```

列名。

#### `SqlColumn::Type`（字段）

```cpp
String Type
```

类型（可用 ASL 类型名，生成时映射为 SQL 类型）。

#### `SqlColumn::PrimaryKey`（字段）

```cpp
bool PrimaryKey = false
```

是否主键。

#### `SqlColumn::NotNull`（字段）

```cpp
bool NotNull = false
```

是否 NOT NULL。

#### `SqlColumn::Unique`（字段）

```cpp
bool Unique = false
```

是否 UNIQUE。

#### `SqlColumn::DefaultValue`（字段）

```cpp
String DefaultValue
```

默认值表达式；为空表示不写 DEFAULT。

#### `SqlColumn::ReferenceTable`（字段）

```cpp
String ReferenceTable
```

外键引用的表名；为空表示无外键。

#### `SqlColumn::ReferenceColumn`（字段）

```cpp
String ReferenceColumn
```

外键引用的列名（引用表非空时使用）。

#### `SqlTable`（类型）

```cpp
struct SqlTable {
```

一张表描述。

#### `SqlTable::Schema`（字段）

```cpp
String Schema
```

可选的 schema 前缀（如 public）。

#### `SqlTable::Name`（字段）

```cpp
String Name
```

表名。

#### `SqlTable::Columns`（字段）

```cpp
Collections::List<SqlColumn> Columns
```

列列表（按输出顺序）。

#### `SqlDdlGenerator`（类型）

```cpp
class SqlDdlGenerator final {
```

DDL 生成器。

#### `SqlDdlGenerator::SqlDdlGenerator`（方法）

```cpp
SqlDdlGenerator()
```

静态类，禁止实例化。

#### `SqlDdlGenerator::Emit`（方法）

```cpp
static bool Emit(const SqlTable& table, SqlDialect dialect, String& output, bool ifNotExists = false, String* error = nullptr)
```

生成单张表的 CREATE TABLE 语句。

- 参数 `table`：表描述。
- 参数 `dialect`：目标方言。
- 参数 `output`：输出 SQL；失败时保持不变。
- 参数 `ifNotExists`：是否写 IF NOT EXISTS。
- 参数 `error`：可选错误说明。
- 返回：成功返回 true。
#### `SqlDdlGenerator::EmitSchema`（方法）

```cpp
static bool EmitSchema(const Collections::List<SqlTable>& tables, SqlDialect dialect, String& output, bool ifNotExists = false, String* error = nullptr)
```

生成多张表的 DDL（按输入顺序，空行分隔）。

- 参数 `tables`：表列表。
- 参数 `dialect`：目标方言。
- 参数 `output`：输出 SQL；任一表失败时保持不变。
- 参数 `ifNotExists`：是否写 IF NOT EXISTS。
- 参数 `error`：可选错误说明。
- 返回：成功返回 true。
#### `SqlDdlGenerator::MapType`（方法）

```cpp
static String MapType(StringView type)
```

把 ASL 概念类型映射为 SQL 类型。

- 参数 `type`：类型名。
- 返回：SQL 类型名；未知类型原样返回。
#### `SqlDdlGenerator::QuoteName`（方法）

```cpp
static String QuoteName(const String& name, SqlDialect dialect, bool quote)
```

按方言给标识符加引号。

- 参数 `name`：标识符。
- 参数 `dialect`：方言。
- 参数 `quote`：是否加引号（false 时原样返回）。
- 返回：带引号的标识符。
#### `SqlDdlGenerator::IsValidIdentifier`（方法）

```cpp
static bool IsValidIdentifier(StringView name)
```

是否为合法 SQL 标识符（字母/下划线开头，仅字母数字下划线）。

- 参数 `name`：名字。
- 返回：合法返回 true。
## ASL/CodeDom/StringLiteral.h

#### `StringLiteral`（类型）

```cpp
class StringLiteral final {
```

字符串字面量转义工具。

#### `StringLiteral::StringLiteral`（方法）

```cpp
StringLiteral()
```

静态类，禁止实例化。

#### `StringLiteral::Escape`（方法）

```cpp
static SizeType Escape(StringView text, char quote, String& output, bool includeQuotes = true)
```

转义文本为字面量内容。

- 参数 `text`：原始文本。
- 参数 `quote`：包围引号字符（用于转义该字符）。
- 参数 `output`：输出字符串（先清空）。
- 参数 `includeQuotes`：是否包含首尾引号。
- 返回：输出字节数。
#### `StringLiteral::Unescape`（方法）

```cpp
static bool Unescape(StringView text, String& output)
```

反转义字面量内容（不含外层引号）。

- 参数 `text`：转义文本。
- 参数 `output`：输出字符串（先清空；失败时为空）。
- 返回：转义序列全部合法返回 true。
## ASL/CodeDom/StripLineComment.h

#### `StripLineComment`（类型）

```cpp
class StripLineComment final {
```

剥离行尾注释工具。

#### `StripLineComment::StripLineComment`（方法）

```cpp
StripLineComment()
```

静态类，禁止实例化。

#### `StripLineComment::Strip`（方法）

```cpp
static SizeType Strip(StringView line, String& output)
```

剥离行内 // 注释，保留字符串与字符字面量中的内容。

- 参数 `line`：输入行文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/CodeDom/StructuredBufferGenerator.h

#### `StructuredBufferLanguage`（类型）

```cpp
enum class StructuredBufferLanguage : UInt8 {
```

目标着色器语言（与 ComputeShaderLanguage 的取值一致）。

#### `Hlsl`（枚举值）

```cpp
Hlsl = 0
```

HLSL cbuffer。

#### `Glsl`（枚举值）

```cpp
Glsl = 1
```

GLSL uniform block。

#### `Wgsl`（枚举值）

```cpp
Wgsl = 2
```

WGSL struct。

#### `StructuredBufferGenerator`（类型）

```cpp
class StructuredBufferGenerator final {
```

着色器端结构体生成器。

#### `StructuredBufferGenerator::StructuredBufferGenerator`（方法）

```cpp
StructuredBufferGenerator()
```

构造 `StructuredBufferGenerator`：按参数初始化实例。

#### `StructuredBufferGenerator::Generate`（方法）

```cpp
static String Generate(StructuredBufferLanguage language, Graphics::Compute::ShaderLayout layout, StringView name, const StructMember* members, SizeType count)
```

生成结构体声明。

## ASL/CodeDom/TokenScanKernels.h

#### `TokenScanKernels`（类型）

```cpp
class TokenScanKernels final {
```

源码词法扫描内核工具。

#### `TokenScanKernels::TokenScanKernels`（方法）

```cpp
TokenScanKernels()
```

静态类，禁止实例化。

#### `TokenScanKernels::IsIdentifierStart`（方法）

```cpp
static bool IsIdentifierStart(char ch) noexcept
```

判断是否可作为标识符首字符。

- 参数 `ch`：字符。
- 返回：合法返回 true。
#### `TokenScanKernels::IsIdentifierPart`（方法）

```cpp
static bool IsIdentifierPart(char ch) noexcept
```

判断是否可作为标识符后续字符。

- 参数 `ch`：字符。
- 返回：合法返回 true。
#### `TokenScanKernels::ScanIdentifier`（方法）

```cpp
static bool ScanIdentifier(StringView text, SizeType start, SizeType& end) noexcept
```

扫描标识符并输出结束偏移。

- 参数 `text`：源码文本。
- 参数 `start`：起始下标。
- 参数 `end`：输出结束下标（不含）。
- 返回：起始位置为标识符首字符返回 true。
#### `TokenScanKernels::ScanNumber`（方法）

```cpp
static bool ScanNumber(StringView text, SizeType start, SizeType& end) noexcept
```

扫描十进制数字字面量并输出结束偏移。

- 参数 `text`：源码文本。
- 参数 `start`：起始下标。
- 参数 `end`：输出结束下标（不含）。
- 返回：起始位置为数字返回 true。
#### `TokenScanKernels::StripComments`（方法）

```cpp
static SizeType StripComments(StringView source, String& output)
```

剥离 // 与 /* */ 注释，保留字符串与换行。

- 参数 `source`：源码文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/CodeDom/TypeScriptEmitter.h

#### `TypeScriptField`（类型）

```cpp
struct TypeScriptField {
```

TypeScript 字段描述。

#### `TypeScriptField::Name`（字段）

```cpp
String Name
```

字段名。

#### `TypeScriptField::Type`（字段）

```cpp
String Type
```

类型（ASL 概念名或任意 TS 类型文本）。

#### `TypeScriptField::Optional`（字段）

```cpp
bool Optional = false
```

是否可选（输出 `?`）。

#### `TypeScriptField::Readonly`（字段）

```cpp
bool Readonly = false
```

是否只读（输出 `readonly`）。

#### `TypeScriptField::Comment`（字段）

```cpp
String Comment
```

字段注释（输出为上一行的 // 注释）。

#### `TypeScriptInterface`（类型）

```cpp
struct TypeScriptInterface {
```

TypeScript 接口描述。

#### `TypeScriptInterface::Name`（字段）

```cpp
String Name
```

接口名。

#### `TypeScriptInterface::Comment`（字段）

```cpp
String Comment
```

接口注释（输出为 /** ... */）。

#### `TypeScriptInterface::Fields`（字段）

```cpp
Collections::List<TypeScriptField> Fields
```

字段列表。

#### `TypeScriptInterface::Export`（字段）

```cpp
bool Export = true
```

是否加 export 前缀。

#### `TypeScriptEmitter`（类型）

```cpp
class TypeScriptEmitter final {
```

TypeScript 接口生成器。

#### `TypeScriptEmitter::TypeScriptEmitter`（方法）

```cpp
TypeScriptEmitter()
```

静态类，禁止实例化。

#### `TypeScriptEmitter::Emit`（方法）

```cpp
static bool Emit(const TypeScriptInterface& descriptor, String& output, String* error = nullptr)
```

渲染一个接口。

- 参数 `descriptor`：接口描述。
- 参数 `output`：输出文本；失败时保持不变。
- 参数 `error`：可选错误说明。
- 返回：成功返回 true。
#### `TypeScriptEmitter::MapType`（方法）

```cpp
static String MapType(StringView type)
```

ASL 概念类型映射为 TypeScript 类型。

- 参数 `type`：类型名（可带 [] 或 <> 后缀）。
- 返回：映射后的类型；未知类型原样返回。
#### `TypeScriptEmitter::IsValidIdentifier`（方法）

```cpp
static bool IsValidIdentifier(StringView name)
```

是否为合法 TypeScript 标识符。

- 参数 `name`：名字。
- 返回：合法返回 true。
## ASL/CodeDom/UiMarkup.h

#### `UiMarkupDiagnostic`（类型）

```cpp
struct UiMarkupDiagnostic final {
```

标记解析 / 生成诊断。

#### `UiMarkupDiagnostic::Message`（字段）

```cpp
String Message
```

错误消息。

#### `UiMarkupDiagnostic::Line`（字段）

```cpp
Int64 Line = 1
```

源码行（1 起）。

#### `UiMarkupDiagnostic::Column`（字段）

```cpp
Int64 Column = 1
```

源码列（1 起）。

#### `UiMarkupDocument`（类型）

```cpp
struct UiMarkupDocument final {
```

构建结果：控件树 + 名字索引。

#### `UiMarkupDocument::Root`（字段）

```cpp
std::unique_ptr<Graphics::Ui::UiElement> Root
```

根控件。

#### `UiMarkupDocument::Names`（字段）

```cpp
std::vector<std::pair<String, Graphics::Ui::UiElement*>> Names
```

name 属性到控件的索引。

#### `UiMarkupDocument::Find`（方法）

```cpp
Graphics::Ui::UiElement* Find(StringView name) const noexcept
```

按名字查找控件。

#### `UiMarkup`（类型）

```cpp
class UiMarkup final {
```

标记语言解析与代码生成。

#### `UiMarkup::Build`（方法）

```cpp
static bool Build(StringView source, UiMarkupDocument& document, UiMarkupDiagnostic& diagnostic)
```

解析并构建实时控件树。

#### `UiMarkup::GenerateCpp`（方法）

```cpp
static bool GenerateCpp(StringView source, String& code, UiMarkupDiagnostic& diagnostic)
```

解析并生成等价 C++ 初始化代码。

## ASL/CodeDom/UsingDirectiveSort.h

#### `UsingDirectiveSort`（类型）

```cpp
class UsingDirectiveSort final {
```

using 指令排序工具。

#### `UsingDirectiveSort::UsingDirectiveSort`（方法）

```cpp
UsingDirectiveSort()
```

静态类，禁止实例化。

#### `UsingDirectiveSort::Sort`（方法）

```cpp
static SizeType Sort(StringView text, String& output)
```

提取并字典序排序以 using 开头的指令行。

- 参数 `text`：输入源码文本，行数不设上限。
- 参数 `output`：输出排序后的指令行（先清空）。
- 返回：排序后的指令行数。
## ASL/CodeDom/VerbatimStringEscape.h

#### `VerbatimStringEscape`（类型）

```cpp
class VerbatimStringEscape final {
```

C# 逐字字符串转义工具。

#### `VerbatimStringEscape::VerbatimStringEscape`（方法）

```cpp
VerbatimStringEscape()
```

静态类，禁止实例化。

#### `VerbatimStringEscape::Apply`（方法）

```cpp
static SizeType Apply(StringView text, String& output)
```

将文本包装为 C# 逐字字符串字面量，内部双引号翻倍。

- 参数 `text`：原始文本。
- 参数 `output`：输出字面量（先清空）。
- 返回：输出字节数。