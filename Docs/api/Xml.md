# ASL API 参考 · Xml

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 11 |
| 类型 / 别名 | 75 |
| 方法 / 函数 | 441 |
| 字段 | 50 |
| 枚举值 | 122 |
| 符号总数 | 688 |
| 已文档化 | 688 |

## 头文件

- `ASL/Xml/MarkupScanPerfKernels.h`
- `ASL/Xml/XPath.h`
- `ASL/Xml/Xml.h`
- `ASL/Xml/XmlNode.h`
- `ASL/Xml/XmlReader.h`
- `ASL/Xml/XmlWriter.h`
- `ASL/Xml/Linq/XDocument.h`
- `ASL/Xml/Resolvers/XmlResolver.h`
- `ASL/Xml/Schema/XmlSchema.h`
- `ASL/Xml/Serialization/XmlSerializer.h`
- `ASL/Xml/Xsl/XslCompiledTransform.h`

## ASL/Xml/MarkupScanPerfKernels.h

#### `MarkupScanPerfKernels`（类型）

```cpp
class MarkupScanPerfKernels final {
```

XML 标记扫描与解析内核。

#### `MarkupScanPerfKernels::MarkupScanPerfKernels`（方法）

```cpp
MarkupScanPerfKernels()
```

静态类，禁止实例化。

#### `MarkupScanPerfKernels::MarkupScanPerfKernelsFindFirstInSet`（方法）

```cpp
static SizeType MarkupScanPerfKernelsFindFirstInSet(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count) noexcept
```

在字节流中定位首个属于候选集合的位置（AVX2 双半字节查表 / SSE2 多候选 / 位图兜底）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `candidates`：候选字节集合。
- 参数 `count`：候选个数。
- 返回：首个命中下标；未命中返回 length。
#### `MarkupScanPerfKernels::MarkupScanPerfKernelsCountByte`（方法）

```cpp
static SizeType MarkupScanPerfKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
```

统计缓冲区中目标字节出现次数（AVX2 32 字节比较 + SWAR 兜底，无分支）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `target`：目标字节。
- 返回：目标字节出现次数。
#### `MarkupScanPerfKernels::MarkupScanPerfKernelsParseUInt32`（方法）

```cpp
static bool MarkupScanPerfKernelsParseUInt32(const char* text, SizeType length, UInt32& out) noexcept
```

零分配无符号整数解析（指针扫描与溢出前置检查，对比 substr + stoul）。

- 参数 `text`：十进制数字视图。
- 参数 `length`：字符个数。
- 参数 `out`：解析结果输出。
- 返回：解析成功返回 true。
## ASL/Xml/XPath.h

#### `XPathNodeIterator`（类型）

```cpp
class XPathNodeIterator {
```

类型 `XPathNodeIterator`：职责与用法见下列公开成员。

#### `XPathNodeIterator::XPathNodeIterator`（方法）

```cpp
XPathNodeIterator() noexcept : cursor(InvalidIndex)
```

提供 `XPathNodeIterator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XPathNodeIterator::XPathNodeIterator`（方法）

```cpp
explicit XPathNodeIterator(Collections::List<XmlNode*> results) : nodes(std::move(results)) , cursor(InvalidIndex)
```

提供 `XPathNodeIterator` 相关的功能；具体语义见实现。

- 参数 `results`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XPathNodeIterator::MoveNext`（方法）

```cpp
bool MoveNext() noexcept
```

提供 `MoveNext` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XPathNodeIterator::Current`（方法）

```cpp
XmlNode* Current() const noexcept
```

提供 `Current` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XPathNodeIterator::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `XPathNodeIterator::Nodes`（方法）

```cpp
const Collections::List<XmlNode*>& Nodes() const noexcept
```

提供 `Nodes` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XPathNodeIterator::Clone`（方法）

```cpp
XPathNodeIterator Clone() const
```

提供 `Clone` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XPathNodeIterator::Reset`（方法）

```cpp
void Reset() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XPathNodeIterator::First`（方法）

```cpp
XmlNode* First() const noexcept
```

取第一个结果（没有则 nullptr）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XPathExpression`（类型）

```cpp
class XPathExpression {
```

类型 `XPathExpression`：职责与用法见下列公开成员。

#### `XPathExpression::XPathExpression`（方法）

```cpp
XPathExpression()
```

提供 `XPathExpression` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XPathExpression::Compile`（方法）

```cpp
static XPathExpression Compile(const String& expression)
```

提供 `Compile` 相关的功能；具体语义见实现。

- 参数 `expression`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XPathExpression::Expression`（方法）

```cpp
const String& Expression() const noexcept
```

提供 `Expression` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XPathAxis`（类型）

```cpp
enum class XPathAxis : UInt8 {
```

类型 `XPathAxis`：职责与用法见下列公开成员。

#### `Child`（枚举值）

```cpp
Child
```

枚举值 `Child`。

#### `Attribute`（枚举值）

```cpp
Attribute
```

枚举值 `Attribute`。

#### `Self`（枚举值）

```cpp
Self
```

枚举值 `Self`。

#### `Parent`（枚举值）

```cpp
Parent
```

枚举值 `Parent`。

#### `Text`（枚举值）

```cpp
Text
```

枚举值 `Text`。

#### `Node`（枚举值）

```cpp
Node
```

枚举值 `Node`。

#### `XPathStep`（类型）

```cpp
struct XPathStep {
```

类型 `XPathStep`：职责与用法见下列公开成员。

#### `XPathStep::Axis`（字段）

```cpp
XPathAxis Axis
```

保存 `Axis` 的状态；类型与取值范围见声明。

#### `XPathStep::Predicates`（字段）

```cpp
Collections::List<String> Predicates
```

保存 `Predicates` 的状态；类型与取值范围见声明。

#### `XPathStep::XPathStep`（方法）

```cpp
XPathStep() noexcept : Descendant(false) , Axis(XPathAxis::Child)
```

提供 `XPathStep` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TrimCopy`（方法）

```cpp
inline String TrimCopy(const String& text)
```

执行 `TrimCopy` 定义的操作；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsAllDigits`（方法）

```cpp
inline bool IsAllDigits(const String& text)
```

判断 `IsAllDigits` 描述的条件是否成立。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ParseInt64`（方法）

```cpp
inline Int64 ParseInt64(const String& text)
```

从输入构造或解析出 `ParseInt64` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Unquote`（方法）

```cpp
inline String Unquote(const String& text)
```

去掉谓词里的引号："'v'" → "v"

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ParseXPath`（方法）

```cpp
inline bool ParseXPath(const String& expression, Collections::List<XPathStep>& steps, bool& absolute)
```

拆分路径为若干步；返回 false 表示语法非法

#### `NameMatches`（方法）

```cpp
inline bool NameMatches(const XmlNode* node, const String& test)
```

执行 `NameMatches` 定义的操作；具体语义见实现。

- 参数 `node`：其类型与用途由方法签名决定。
- 参数 `test`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CollectSubtree`（方法）

```cpp
inline void CollectSubtree(XmlNode* node, Collections::List<XmlNode*>& output)
```

执行 `CollectSubtree` 定义的操作；具体语义见实现。

- 参数 `node`：其类型与用途由方法签名决定。
- 参数 `output`：输出缓冲；成功时被写入结果。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EvaluatePredicate`（方法）

```cpp
inline bool EvaluatePredicate(const XmlNode* node, const String& predicate, SizeType position, SizeType size)
```

求值一个谓词：position / size 为该步在当前上下文节点下的序号与总数

#### `XPath`（类型）

```cpp
class XPath {
```

类型 `XPath`：职责与用法见下列公开成员。

#### `XPath::Select`（方法）

```cpp
static XPathNodeIterator Select(XmlNode* context, const String& expression)
```

在 context 节点上求值，返回节点集合

- 参数 `context`：其类型与用途由方法签名决定。
- 参数 `expression`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XPath::SelectSingleNode`（方法）

```cpp
static XmlNode* SelectSingleNode(XmlNode* context, const String& expression)
```

提供 `SelectSingleNode` 相关的功能；具体语义见实现。

- 参数 `context`：其类型与用途由方法签名决定。
- 参数 `expression`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XPath::SelectValue`（方法）

```cpp
static String SelectValue(XmlNode* context, const String& expression)
```

第一个结果的文本值

- 参数 `context`：其类型与用途由方法签名决定。
- 参数 `expression`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XPath::SelectList`（方法）

```cpp
static Collections::List<XmlNode*> SelectList(XmlNode* context, const String& expression)
```

函数 `SelectList`：按参数完成对应操作。

- 参数 `context`：输入参数 `context`。
- 参数 `expression`：输入参数 `expression`。
- 返回：操作结果。
#### `SelectNodes`（方法）

```cpp
inline Collections::List<XmlNode*> XmlElement::SelectNodes(const String& xpath) const
```

函数 `SelectNodes`：按参数完成对应操作。

- 参数 `xpath`：输入参数 `xpath`。
- 返回：操作结果。
#### `SelectSingleNode`（方法）

```cpp
inline XmlNode* XmlElement::SelectSingleNode(const String& xpath) const
```

函数 `SelectSingleNode`：按参数完成对应操作。

- 参数 `xpath`：输入参数 `xpath`。
- 返回：操作结果。
## ASL/Xml/XmlNode.h

#### `nodeType`（字段）

```cpp
XmlNodeType nodeType
```

保存 `nodeType` 的状态；类型与取值范围见声明。

#### `name`（字段）

```cpp
String name
```

保存 `name` 的状态；类型与取值范围见声明。

#### `prefix`（字段）

```cpp
String prefix
```

保存 `prefix` 的状态；类型与取值范围见声明。

#### `localName`（字段）

```cpp
String localName
```

保存 `localName` 的状态；类型与取值范围见声明。

#### `value`（字段）

```cpp
String value
```

保存 `value` 的状态；类型与取值范围见声明。

#### `parent`（字段）

```cpp
XmlNode* parent
```

保存 `parent` 的状态；类型与取值范围见声明。

#### `ownerDocument`（字段）

```cpp
XmlDocument* ownerDocument
```

保存 `ownerDocument` 的状态；类型与取值范围见声明。

#### `children`（字段）

```cpp
Collections::List<XmlNode*> children
```

保存 `children` 的状态；类型与取值范围见声明。

#### `XmlNode`（方法）

```cpp
XmlNode(XmlNodeType type, XmlDocument* owner, String nodeName) noexcept : nodeType(type) , name(std::move(nodeName)) , parent(nullptr) , ownerDocument(owner)
```

提供 `XmlNode` 相关的功能；具体语义见实现。

- 参数 `type`：类型标识。
- 参数 `owner`：其类型与用途由方法签名决定。
- 参数 `nodeName`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `~XmlNode`（方法）

```cpp
virtual ~XmlNode()
```

提供 `~XmlNode` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlNode`（方法）

```cpp
XmlNode(const XmlNode&)
```

函数 `XmlNode`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const XmlNode&`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
XmlNode& operator=(const XmlNode&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `NodeType`（方法）

```cpp
XmlNodeType NodeType() const noexcept
```

提供 `NodeType` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Name`（方法）

```cpp
const String& Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LocalName`（方法）

```cpp
const String& LocalName() const noexcept
```

提供 `LocalName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Prefix`（方法）

```cpp
const String& Prefix() const noexcept
```

提供 `Prefix` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Value`（方法）

```cpp
const String& Value() const noexcept
```

提供 `Value` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SetValue`（方法）

```cpp
virtual void SetValue(const String& newValue)
```

设置 `SetValue` 对应的值；校验与副作用见实现。

- 参数 `newValue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ParentNode`（方法）

```cpp
XmlNode* ParentNode() const noexcept
```

提供 `ParentNode` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OwnerDocument`（方法）

```cpp
XmlDocument* OwnerDocument() const noexcept
```

提供 `OwnerDocument` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasChildNodes`（方法）

```cpp
bool HasChildNodes() const noexcept
```

判断当前对象是否具有 `HasChildNodes` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ChildNodes`（方法）

```cpp
const Collections::List<XmlNode*>& ChildNodes() const noexcept
```

提供 `ChildNodes` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FirstChild`（方法）

```cpp
XmlNode* FirstChild() const noexcept
```

提供 `FirstChild` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LastChild`（方法）

```cpp
XmlNode* LastChild() const noexcept
```

提供 `LastChild` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NextSibling`（方法）

```cpp
XmlNode* NextSibling() const noexcept
```

提供 `NextSibling` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AppendChild`（方法）

```cpp
XmlNode* AppendChild(XmlNode* child)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `child`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PrependChild`（方法）

```cpp
XmlNode* PrependChild(XmlNode* child)
```

提供 `PrependChild` 相关的功能；具体语义见实现。

- 参数 `child`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RemoveChild`（方法）

```cpp
bool RemoveChild(XmlNode* child)
```

移除 `RemoveChild` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `child`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RemoveAll`（方法）

```cpp
void RemoveAll()
```

移除 `RemoveAll` 对应的元素；元素不存在时的行为见实现说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `InnerText`（方法）

```cpp
virtual String InnerText() const
```

所有后代文本拼接（Element / Document 覆写行为更精确）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `InnerXml`（方法）

```cpp
String InnerXml() const
```

提供 `InnerXml` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OuterXml`（方法）

```cpp
virtual String OuterXml() const
```

提供 `OuterXml` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ChildOfType`（方法）

```cpp
XmlNode* ChildOfType(XmlNodeType type) const
```

找第一个指定类型的子节点

- 参数 `type`：类型标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SplitName`（方法）

```cpp
void SplitName()
```

提供 `SplitName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlAttribute`（类型）

```cpp
class XmlAttribute : public XmlNode {
```

类型 `XmlAttribute`：职责与用法见下列公开成员。

#### `XmlAttribute::XmlAttribute`（方法）

```cpp
XmlAttribute(XmlDocument* owner, String attributeName, String attributeValue) : XmlNode(XmlNodeType::Attribute, owner, std::move(attributeName)) , ownerElement(nullptr)
```

提供 `XmlAttribute` 相关的功能；具体语义见实现。

- 参数 `owner`：其类型与用途由方法签名决定。
- 参数 `attributeName`：其类型与用途由方法签名决定。
- 参数 `attributeValue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlAttribute::OwnerElement`（方法）

```cpp
XmlNode* OwnerElement() const noexcept
```

提供 `OwnerElement` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlAttribute::SetOwnerElement`（方法）

```cpp
void SetOwnerElement(XmlNode* element) noexcept
```

设置 `SetOwnerElement` 对应的值；校验与副作用见实现。

- 参数 `element`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlAttribute::OuterXml`（方法）

```cpp
String OuterXml() const override
```

提供 `OuterXml` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlAttribute::InnerText`（方法）

```cpp
String InnerText() const override
```

提供 `InnerText` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlElement`（类型）

```cpp
class XmlElement : public XmlNode {
```

类型 `XmlElement`：职责与用法见下列公开成员。

#### `XmlElement::XmlElement`（方法）

```cpp
XmlElement(XmlDocument* owner, String elementName) : XmlNode(XmlNodeType::Element, owner, std::move(elementName))
```

提供 `XmlElement` 相关的功能；具体语义见实现。

- 参数 `owner`：其类型与用途由方法签名决定。
- 参数 `elementName`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlElement::Attributes`（方法）

```cpp
const Collections::List<XmlAttribute*>& Attributes() const noexcept
```

提供 `Attributes` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlElement::GetAttributeNode`（方法）

```cpp
XmlAttribute* GetAttributeNode(const String& attributeName) const
```

获取 `GetAttributeNode` 对应的值；只读，不改变对象状态。

- 参数 `attributeName`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `XmlElement::HasAttribute`（方法）

```cpp
bool HasAttribute(const String& attributeName) const
```

判断当前对象是否具有 `HasAttribute` 描述的特征或成员。

- 参数 `attributeName`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `XmlElement::GetAttribute`（方法）

```cpp
String GetAttribute(const String& attributeName) const
```

属性值；不存在时返回空串

- 参数 `attributeName`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `XmlElement::SetAttribute`（方法）

```cpp
void SetAttribute(const String& attributeName, const String& attributeValue)
```

设置 `SetAttribute` 对应的值；校验与副作用见实现。

- 参数 `attributeName`：其类型与用途由方法签名决定。
- 参数 `attributeValue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlElement::RemoveAttribute`（方法）

```cpp
bool RemoveAttribute(const String& attributeName)
```

移除 `RemoveAttribute` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `attributeName`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlElement::CollectElements`（方法）

```cpp
void CollectElements(const String& tagName, Collections::List<XmlElement*>& output) const
```

按标签名查找后代元素；name 为 "*" 时匹配全部

- 参数 `tagName`：其类型与用途由方法签名决定。
- 参数 `output`：输出缓冲；成功时被写入结果。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlElement::GetElementsByTagName`（方法）

```cpp
Collections::List<XmlElement*> GetElementsByTagName(const String& tagName) const
```

获取 `GetElementsByTagName` 对应的值；只读，不改变对象状态。

- 参数 `tagName`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `XmlElement::SelectSingleNode`（方法）

```cpp
XmlNode* SelectSingleNode(const String& xpath) const
```

提供 `SelectSingleNode` 相关的功能；具体语义见实现。

- 参数 `xpath`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlElement::SelectNodes`（方法）

```cpp
Collections::List<XmlNode*> SelectNodes(const String& xpath) const
```

提供 `SelectNodes` 相关的功能；具体语义见实现。

- 参数 `xpath`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlElement::InnerText`（方法）

```cpp
String InnerText() const override
```

元素的文本内容：所有后代 Text / CDATA 的拼接

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlElement::OuterXml`（方法）

```cpp
String OuterXml() const override
```

提供 `OuterXml` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlDocument`（类型）

```cpp
class XmlDocument : public XmlNode {
```

类型 `XmlDocument`：职责与用法见下列公开成员。

#### `XmlDocument::XmlDocument`（方法）

```cpp
XmlDocument() noexcept : XmlNode(XmlNodeType::Document, nullptr, String("#document")) , root(nullptr)
```

提供 `XmlDocument` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlDocument::XmlDocument`（方法）

```cpp
XmlDocument(const XmlDocument&)
```

构造 `XmlDocument`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const XmlDocument&`。
#### `XmlDocument::operator`（方法）

```cpp
XmlDocument& operator=(const XmlDocument&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `XmlDocument::CreateElement`（方法）

```cpp
XmlElement* CreateElement(const String& elementName)
```

构造并返回 `CreateElement` 描述的新实例或结果。

- 参数 `elementName`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlDocument::CreateTextNode`（方法）

```cpp
XmlNode* CreateTextNode(const String& text)
```

构造并返回 `CreateTextNode` 描述的新实例或结果。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlDocument::CreateCDataSection`（方法）

```cpp
XmlNode* CreateCDataSection(const String& text)
```

构造并返回 `CreateCDataSection` 描述的新实例或结果。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlDocument::CreateComment`（方法）

```cpp
XmlNode* CreateComment(const String& text)
```

构造并返回 `CreateComment` 描述的新实例或结果。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlDocument::CreateProcessingInstruction`（方法）

```cpp
XmlNode* CreateProcessingInstruction(const String& target, const String& data)
```

构造并返回 `CreateProcessingInstruction` 描述的新实例或结果。

- 参数 `target`：其类型与用途由方法签名决定。
- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlDocument::CreateXmlDeclaration`（方法）

```cpp
XmlNode* CreateXmlDeclaration(const String& version = String("1.0"), const String& encoding = String("utf-8"))
```

函数 `CreateXmlDeclaration`：按参数完成对应操作。

- 参数 `version`：输入参数 `version`。
- 参数 `encoding`：输入参数 `encoding`。
- 返回：操作结果。
#### `XmlDocument::DocumentElement`（方法）

```cpp
XmlElement* DocumentElement() const noexcept
```

提供 `DocumentElement` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlDocument::AppendChild`（方法）

```cpp
XmlNode* AppendChild(XmlNode* child)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `child`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlDocument::LoadXml`（方法）

```cpp
void LoadXml(const String& xml, XmlReaderSettings settings = XmlReaderSettings())
```

执行 `LoadXml` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `xml`：其类型与用途由方法签名决定。
- 参数 `settings`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlDocument::Load`（方法）

```cpp
bool Load(const String& path, XmlReaderSettings settings = XmlReaderSettings())
```

执行 `Load` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `path`：文件或路径字符串。
- 参数 `settings`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlDocument::Save`（方法）

```cpp
bool Save(const String& path) const
```

执行 `Save` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlDocument::OuterXml`（方法）

```cpp
String OuterXml() const override
```

提供 `OuterXml` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlDocument::InnerText`（方法）

```cpp
String InnerText() const override
```

提供 `InnerText` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlDocument::ToIndentedString`（方法）

```cpp
String ToIndentedString() const
```

带缩进的可读形式

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SetAttribute`（方法）

```cpp
inline void XmlElement::SetAttribute(const String& attributeName, const String& attributeValue)
```

函数 `SetAttribute`：按参数完成对应操作。

- 参数 `attributeName`：输入参数 `attributeName`。
- 参数 `attributeValue`：输入参数 `attributeValue`。
- 返回：操作结果。
## ASL/Xml/XmlReader.h

#### `XmlNodeType`（类型）

```cpp
enum class XmlNodeType : UInt8 {
```

类型 `XmlNodeType`：职责与用法见下列公开成员。

#### `None`（枚举值）

```cpp
None = 0
```

枚举值 `None`。

#### `Element`（枚举值）

```cpp
Element = 1
```

枚举值 `Element`。

#### `Attribute`（枚举值）

```cpp
Attribute = 2
```

枚举值 `Attribute`。

#### `Text`（枚举值）

```cpp
Text = 3
```

枚举值 `Text`。

#### `CDATA`（枚举值）

```cpp
CDATA = 4
```

枚举值 `CDATA`。

#### `EntityReference`（枚举值）

```cpp
EntityReference = 5
```

枚举值 `EntityReference`。

#### `ProcessingInstruction`（枚举值）

```cpp
ProcessingInstruction = 7
```

枚举值 `ProcessingInstruction`。

#### `Comment`（枚举值）

```cpp
Comment = 8
```

枚举值 `Comment`。

#### `Document`（枚举值）

```cpp
Document = 9
```

枚举值 `Document`。

#### `DocumentType`（枚举值）

```cpp
DocumentType = 10
```

枚举值 `DocumentType`。

#### `DocumentFragment`（枚举值）

```cpp
DocumentFragment = 11
```

枚举值 `DocumentFragment`。

#### `Whitespace`（枚举值）

```cpp
Whitespace = 13
```

枚举值 `Whitespace`。

#### `EndElement`（枚举值）

```cpp
EndElement = 15
```

枚举值 `EndElement`。

#### `XmlDeclaration`（枚举值）

```cpp
XmlDeclaration = 17
```

枚举值 `XmlDeclaration`。

#### `XmlNodeTypeExtensions`（类型）

```cpp
class XmlNodeTypeExtensions {
```

类型 `XmlNodeTypeExtensions`：职责与用法见下列公开成员。

#### `XmlNodeTypeExtensions::Name`（方法）

```cpp
static inline const char* Name(XmlNodeType type) noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 参数 `type`：类型标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlException`（类型）

```cpp
class XmlException : public Runtime::SystemException {
```

类型 `XmlException`：职责与用法见下列公开成员。

#### `XmlException::XmlException`（方法）

```cpp
XmlException(String text, Int64 lineNumber = 0, Int64 columnNumber = 0) : Runtime::SystemException(BuildMessage(text, lineNumber, columnNumber)) , line(lineNumber) , column(columnNumber)
```

提供 `XmlException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `lineNumber`：其类型与用途由方法签名决定。
- 参数 `columnNumber`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlException::LineNumber`（方法）

```cpp
Int64 LineNumber() const noexcept
```

提供 `LineNumber` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlException::LinePosition`（方法）

```cpp
Int64 LinePosition() const noexcept
```

提供 `LinePosition` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DtdProcessing`（类型）

```cpp
enum class DtdProcessing : UInt8 {
```

类型 `DtdProcessing`：职责与用法见下列公开成员。

#### `Prohibit`（枚举值）

```cpp
Prohibit = 0
```

枚举值 `Prohibit`。

#### `Ignore`（枚举值）

```cpp
Ignore = 1
```

枚举值 `Ignore`。

#### `Parse`（枚举值）

```cpp
Parse = 2
```

枚举值 `Parse`。

#### `XmlReaderSettings`（类型）

```cpp
class XmlReaderSettings {
```

类型 `XmlReaderSettings`：职责与用法见下列公开成员。

#### `XmlReaderSettings::IgnoreWhitespace`（字段）

```cpp
bool IgnoreWhitespace
```

保存 `IgnoreWhitespace` 的状态；类型与取值范围见声明。

#### `XmlReaderSettings::IgnoreComments`（字段）

```cpp
bool IgnoreComments
```

保存 `IgnoreComments` 的状态；类型与取值范围见声明。

#### `XmlReaderSettings::IgnoreProcessingInstructions`（字段）

```cpp
bool IgnoreProcessingInstructions
```

保存 `IgnoreProcessingInstructions` 的状态；类型与取值范围见声明。

#### `XmlReaderSettings::DtdProcessing`（字段）

```cpp
DtdProcessing DtdProcessing
```

保存 `DtdProcessing` 的状态；类型与取值范围见声明。

#### `XmlReaderSettings::CheckCharacters`（字段）

```cpp
bool CheckCharacters
```

保存 `CheckCharacters` 的状态；类型与取值范围见声明。

#### `XmlReaderSettings::XmlReaderSettings`（方法）

```cpp
XmlReaderSettings() noexcept : IgnoreWhitespace(true) , IgnoreComments(false) , IgnoreProcessingInstructions(false) , DtdProcessing(DtdProcessing::Prohibit) , CheckCharacters(true)
```

提供 `XmlReaderSettings` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlToken`（类型）

```cpp
struct XmlToken {
```

XML 词法记号

#### `XmlToken::Type`（字段）

```cpp
XmlNodeType Type
```

保存 `Type` 的状态；类型与取值范围见声明。

#### `XmlToken::Name`（字段）

```cpp
String Name
```

保存 `Name` 的状态；类型与取值范围见声明。

#### `XmlToken::LocalName`（字段）

```cpp
String LocalName
```

保存 `LocalName` 的状态；类型与取值范围见声明。

#### `XmlToken::Prefix`（字段）

```cpp
String Prefix
```

保存 `Prefix` 的状态；类型与取值范围见声明。

#### `XmlToken::Value`（字段）

```cpp
String Value
```

保存 `Value` 的状态；类型与取值范围见声明。

#### `XmlToken::IsEmptyElement`（字段）

```cpp
bool IsEmptyElement
```

保存 `IsEmptyElement` 的状态；类型与取值范围见声明。

#### `XmlToken::Depth`（字段）

```cpp
SizeType Depth
```

保存 `Depth` 的状态；类型与取值范围见声明。

#### `XmlToken::AttributeNames`（字段）

```cpp
Collections::List<String> AttributeNames
```

保存 `AttributeNames` 的状态；类型与取值范围见声明。

#### `XmlToken::AttributeValues`（字段）

```cpp
Collections::List<String> AttributeValues
```

保存 `AttributeValues` 的状态；类型与取值范围见声明。

#### `XmlToken::XmlToken`（方法）

```cpp
XmlToken() noexcept : Type(XmlNodeType::None) , IsEmptyElement(false) , Depth(0)
```

提供 `XmlToken` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlToken::GetAttribute`（方法）

```cpp
String GetAttribute(const String& name) const
```

获取 `GetAttribute` 对应的值；只读，不改变对象状态。

- 参数 `name`：名称标识。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `XmlToken::HasAttribute`（方法）

```cpp
bool HasAttribute(const String& name) const
```

判断当前对象是否具有 `HasAttribute` 描述的特征或成员。

- 参数 `name`：名称标识。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `AppendCodePoint`（方法）

```cpp
inline void AppendCodePoint(StringBuilder& builder, UInt32 codePoint)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `builder`：其类型与用途由方法签名决定。
- 参数 `codePoint`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DecodeEntities`（方法）

```cpp
inline String DecodeEntities(const char* text, SizeType length, bool& ok)
```

执行 `DecodeEntities` 定义的操作；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `ok`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsXmlWhitespace`（方法）

```cpp
inline bool IsXmlWhitespace(char character) noexcept
```

判断 `IsXmlWhitespace` 描述的条件是否成立。

- 参数 `character`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IsNameStartChar`（方法）

```cpp
inline bool IsNameStartChar(char character) noexcept
```

判断 `IsNameStartChar` 描述的条件是否成立。

- 参数 `character`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IsNameChar`（方法）

```cpp
inline bool IsNameChar(char character) noexcept
```

判断 `IsNameChar` 描述的条件是否成立。

- 参数 `character`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `AppendEscapedText`（方法）

```cpp
inline void AppendEscapedText(StringBuilder& builder, const String& text)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `builder`：其类型与用途由方法签名决定。
- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AppendEscapedAttribute`（方法）

```cpp
inline void AppendEscapedAttribute(StringBuilder& builder, const String& text)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `builder`：其类型与用途由方法签名决定。
- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AppendIndent`（方法）

```cpp
inline void AppendIndent(StringBuilder& builder, SizeType depth)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `builder`：其类型与用途由方法签名决定。
- 参数 `depth`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LocatePosition`（方法）

```cpp
inline void LocatePosition(const char* text, SizeType offset, Int64& line, Int64& column)
```

文本 → 行列号（错误报告用）

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `offset`：相对起始位置的偏移量。
- 参数 `line`：其类型与用途由方法签名决定。
- 参数 `column`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlReader`（类型）

```cpp
class XmlReader {
```

类型 `XmlReader`：职责与用法见下列公开成员。

#### `XmlReader::XmlReader`（方法）

```cpp
explicit XmlReader(const String& xml, XmlReaderSettings readerSettings = XmlReaderSettings()) : cursor(InvalidIndex) , settings(readerSettings) , documentText(xml)
```

提供 `XmlReader` 相关的功能；具体语义见实现。

- 参数 `xml`：其类型与用途由方法签名决定。
- 参数 `readerSettings`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlReader::Read`（方法）

```cpp
bool Read()
```

前进到下一个记号；第一次调用停在第一个记号上（与 .NET 一致）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlReader::NodeType`（方法）

```cpp
XmlNodeType NodeType() const
```

提供 `NodeType` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlReader::Name`（方法）

```cpp
const String& Name() const
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlReader::LocalName`（方法）

```cpp
const String& LocalName() const
```

提供 `LocalName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlReader::Prefix`（方法）

```cpp
const String& Prefix() const
```

提供 `Prefix` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlReader::Value`（方法）

```cpp
const String& Value() const
```

提供 `Value` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlReader::IsEmptyElement`（方法）

```cpp
bool IsEmptyElement() const
```

判断 `IsEmptyElement` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `XmlReader::Depth`（方法）

```cpp
SizeType Depth() const
```

提供 `Depth` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlReader::AttributeCount`（方法）

```cpp
SizeType AttributeCount() const
```

提供 `AttributeCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlReader::GetAttribute`（方法）

```cpp
String GetAttribute(const String& name) const
```

获取 `GetAttribute` 对应的值；只读，不改变对象状态。

- 参数 `name`：名称标识。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `XmlReader::GetAttribute`（方法）

```cpp
String GetAttribute(SizeType index) const
```

获取 `GetAttribute` 对应的值；只读，不改变对象状态。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `XmlReader::GetAttributeName`（方法）

```cpp
String GetAttributeName(SizeType index) const
```

获取 `GetAttributeName` 对应的值；只读，不改变对象状态。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `XmlReader::HasAttribute`（方法）

```cpp
bool HasAttribute(const String& name) const
```

判断当前对象是否具有 `HasAttribute` 描述的特征或成员。

- 参数 `name`：名称标识。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `XmlReader::ReadElementContentAsString`（方法）

```cpp
String ReadElementContentAsString()
```

读取当前元素的文本内容（连续 Text/CDATA 拼接）

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `XmlReader::TokenCount`（方法）

```cpp
SizeType TokenCount() const noexcept
```

提供 `TokenCount` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
## ASL/Xml/XmlWriter.h

#### `XmlWriterSettings`（类型）

```cpp
class XmlWriterSettings {
```

类型 `XmlWriterSettings`：职责与用法见下列公开成员。

#### `XmlWriterSettings::Indent`（字段）

```cpp
bool Indent
```

保存 `Indent` 的状态；类型与取值范围见声明。

#### `XmlWriterSettings::IndentChars`（字段）

```cpp
SizeType IndentChars
```

保存 `IndentChars` 的状态；类型与取值范围见声明。

#### `XmlWriterSettings::OmitXmlDeclaration`（字段）

```cpp
bool OmitXmlDeclaration
```

保存 `OmitXmlDeclaration` 的状态；类型与取值范围见声明。

#### `XmlWriterSettings::Encoding`（字段）

```cpp
String Encoding
```

保存 `Encoding` 的状态；类型与取值范围见声明。

#### `XmlWriterSettings::XmlWriterSettings`（方法）

```cpp
XmlWriterSettings() noexcept : Indent(true) , IndentChars(2) , OmitXmlDeclaration(false) , Encoding("utf-8")
```

提供 `XmlWriterSettings` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlWriter`（类型）

```cpp
class XmlWriter {
```

类型 `XmlWriter`：职责与用法见下列公开成员。

#### `XmlWriter::XmlWriter`（方法）

```cpp
explicit XmlWriter(XmlWriterSettings writerSettings = XmlWriterSettings()) : settings(std::move(writerSettings)) , startTagOpen(false) , hasContent(false) , documentStarted(false)
```

提供 `XmlWriter` 相关的功能；具体语义见实现。

- 参数 `writerSettings`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlWriter::WriteStartDocument`（方法）

```cpp
void WriteStartDocument()
```

执行 `WriteStartDocument` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlWriter::WriteEndDocument`（方法）

```cpp
void WriteEndDocument()
```

执行 `WriteEndDocument` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlWriter::WriteStartElement`（方法）

```cpp
void WriteStartElement(const String& name)
```

执行 `WriteStartElement` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlWriter::WriteEndElement`（方法）

```cpp
void WriteEndElement()
```

执行 `WriteEndElement` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlWriter::WriteElementString`（方法）

```cpp
void WriteElementString(const String& name, const String& value)
```

执行 `WriteElementString` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlWriter::WriteAttributeString`（方法）

```cpp
void WriteAttributeString(const String& name, const String& value)
```

执行 `WriteAttributeString` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlWriter::WriteString`（方法）

```cpp
void WriteString(const String& text)
```

执行 `WriteString` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlWriter::WriteRaw`（方法）

```cpp
void WriteRaw(const String& text)
```

执行 `WriteRaw` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlWriter::WriteCData`（方法）

```cpp
void WriteCData(const String& text)
```

执行 `WriteCData` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlWriter::WriteComment`（方法）

```cpp
void WriteComment(const String& text)
```

执行 `WriteComment` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlWriter::WriteProcessingInstruction`（方法）

```cpp
void WriteProcessingInstruction(const String& target, const String& data)
```

执行 `WriteProcessingInstruction` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `target`：其类型与用途由方法签名决定。
- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlWriter::Flush`（方法）

```cpp
void Flush()
```

提供 `Flush` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlWriter::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `XmlWriter::Length`（方法）

```cpp
SizeType Length() const noexcept
```

返回 `Length` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `XmlWriter::Reset`（方法）

```cpp
void Reset()
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlWriter::SaveToFile`（方法）

```cpp
bool SaveToFile(const String& path) const
```

执行 `SaveToFile` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Xml/Linq/XDocument.h

#### `XName`（类型）

```cpp
class XName {
```

类型 `XName`：职责与用法见下列公开成员。

#### `XName::XName`（方法）

```cpp
XName()
```

提供 `XName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XName::XName`（方法）

```cpp
explicit XName(String local, String nameSpace = String()) : localName(std::move(local)) , namespaceName(std::move(nameSpace))
```

提供 `XName` 相关的功能；具体语义见实现。

- 参数 `local`：其类型与用途由方法签名决定。
- 参数 `nameSpace`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XName::Get`（方法）

```cpp
static XName Get(const String& expandedName)
```

获取 `Get` 对应的值；只读，不改变对象状态。

- 参数 `expandedName`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `XName::Get`（方法）

```cpp
static XName Get(const String& local, const String& nameSpace)
```

获取 `Get` 对应的值；只读，不改变对象状态。

- 参数 `local`：其类型与用途由方法签名决定。
- 参数 `nameSpace`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `XName::LocalName`（方法）

```cpp
const String& LocalName() const noexcept
```

提供 `LocalName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XName::NamespaceName`（方法）

```cpp
const String& NamespaceName() const noexcept
```

提供 `NamespaceName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XName::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `XName::operator`（方法）

```cpp
bool operator==(const XName& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `XName::operator`（方法）

```cpp
bool operator!=(const XName& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `XAttribute`（类型）

```cpp
class XAttribute {
```

类型 `XAttribute`：职责与用法见下列公开成员。

#### `XAttribute::XAttribute`（方法）

```cpp
XAttribute()
```

提供 `XAttribute` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XAttribute::XAttribute`（方法）

```cpp
XAttribute(XName attributeName, String attributeValue) : name(std::move(attributeName)) , value(std::move(attributeValue))
```

提供 `XAttribute` 相关的功能；具体语义见实现。

- 参数 `attributeName`：其类型与用途由方法签名决定。
- 参数 `attributeValue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XAttribute::Name`（方法）

```cpp
const XName& Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XAttribute::Value`（方法）

```cpp
const String& Value() const noexcept
```

提供 `Value` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XAttribute::SetValue`（方法）

```cpp
void SetValue(const String& newValue)
```

设置 `SetValue` 对应的值；校验与副作用见实现。

- 参数 `newValue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XAttribute::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `XElement`（类型）

```cpp
class XElement {
```

类型 `XElement`：职责与用法见下列公开成员。

#### `XElement::XElement`（方法）

```cpp
XElement()
```

提供 `XElement` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XElement::XElement`（方法）

```cpp
explicit XElement(XName name, String value = String()) : elementName(std::move(name)) , text(std::move(value))
```

提供 `XElement` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XElement::XElement`（方法）

```cpp
XElement(const String& name, const String& value = String()) : elementName(XName::Get(name)) , text(value)
```

提供 `XElement` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XElement::Name`（方法）

```cpp
const XName& Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XElement::SetName`（方法）

```cpp
void SetName(const XName& name)
```

设置 `SetName` 对应的值；校验与副作用见实现。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XElement::Value`（方法）

```cpp
String Value() const
```

所有后代文本（含子元素文本）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XElement::SetValue`（方法）

```cpp
void SetValue(const String& value)
```

设置 `SetValue` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XElement::Attributes`（方法）

```cpp
const Collections::List<XAttribute>& Attributes() const noexcept
```

提供 `Attributes` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XElement::Attribute`（方法）

```cpp
XAttribute* Attribute(const XName& name)
```

提供 `Attribute` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XElement::AttributeValue`（方法）

```cpp
String AttributeValue(const String& name) const
```

提供 `AttributeValue` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XElement::SetAttributeValue`（方法）

```cpp
XElement& SetAttributeValue(const String& name, const String& value)
```

设置 `SetAttributeValue` 对应的值；校验与副作用见实现。

- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XElement::Add`（方法）

```cpp
XElement& Add(const XAttribute& attribute)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `attribute`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XElement::Add`（方法）

```cpp
XElement& Add(const XElement& child)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `child`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XElement::Add`（方法）

```cpp
XElement& Add(const String& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XElement::HasElements`（方法）

```cpp
bool HasElements() const noexcept
```

判断当前对象是否具有 `HasElements` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `XElement::ElementCount`（方法）

```cpp
SizeType ElementCount() const noexcept
```

提供 `ElementCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XElement::Elements`（方法）

```cpp
Collections::List<XElement>& Elements() noexcept
```

提供 `Elements` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XElement::Elements`（方法）

```cpp
const Collections::List<XElement>& Elements() const noexcept
```

提供 `Elements` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XElement::Elements`（方法）

```cpp
Collections::List<XElement> Elements(const String& name) const
```

提供 `Elements` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XElement::Element`（方法）

```cpp
XElement* Element(const String& name)
```

提供 `Element` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XElement::Descendants`（方法）

```cpp
Collections::List<XElement*> Descendants()
```

所有后代元素（深度优先，不含自身）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XElement::Descendants`（方法）

```cpp
Collections::List<XElement*> Descendants(const String& name)
```

提供 `Descendants` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XElement::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `XElement::ToIndentedString`（方法）

```cpp
String ToIndentedString() const
```

提供 `ToIndentedString` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `XElement::ToCompactString`（方法）

```cpp
String ToCompactString() const
```

紧凑输出（无换行缩进）

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `XElement::Parse`（方法）

```cpp
static XElement Parse(const String& xml)
```

从输入构造或解析出 `Parse` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `xml`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XElement::FromDom`（方法）

```cpp
static XElement FromDom(const XmlElement& element)
```

从 DOM 元素转换

- 参数 `element`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XElement::Save`（方法）

```cpp
bool Save(const String& path) const
```

执行 `Save` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XDocument`（类型）

```cpp
class XDocument {
```

类型 `XDocument`：职责与用法见下列公开成员。

#### `XDocument::XDocument`（方法）

```cpp
XDocument()
```

提供 `XDocument` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XDocument::XDocument`（方法）

```cpp
explicit XDocument(const XElement& root)
```

提供 `XDocument` 相关的功能；具体语义见实现。

- 参数 `root`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XDocument::Root`（方法）

```cpp
XElement* Root()
```

提供 `Root` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XDocument::Root`（方法）

```cpp
const XElement* Root() const
```

提供 `Root` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XDocument::Add`（方法）

```cpp
void Add(const XElement& element)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `element`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XDocument::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `XDocument::Save`（方法）

```cpp
bool Save(const String& path) const
```

执行 `Save` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XDocument::Parse`（方法）

```cpp
static XDocument Parse(const String& xml)
```

从输入构造或解析出 `Parse` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `xml`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XDocument::Load`（方法）

```cpp
static XDocument Load(const String& path)
```

执行 `Load` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Xml/Resolvers/XmlResolver.h

#### `XmlResolver`（类型）

```cpp
class XmlResolver {
```

类型 `XmlResolver`：职责与用法见下列公开成员。

#### `XmlResolver::~XmlResolver`（方法）

```cpp
virtual ~XmlResolver()
```

提供 `~XmlResolver` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlResolver::ResolveUri`（方法）

```cpp
virtual bool ResolveUri(const String& baseUri, const String& relativeUri, String& absoluteUri)
```

把相对 URI 解析成绝对 URI；失败返回 false

#### `XmlResolver::GetEntity`（方法）

```cpp
virtual bool GetEntity(const String& /*absoluteUri*/, Collections::List<Byte>& /*data*/)
```

读取 URI 指向的内容；失败返回 false

#### `XmlResolver::GetString`（方法）

```cpp
virtual bool GetString(const String& absoluteUri, String& text)
```

读取为文本（UTF-8）

- 参数 `absoluteUri`：其类型与用途由方法签名决定。
- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlResolver::LoadDocument`（方法）

```cpp
bool LoadDocument(XmlDocument& document, const String& baseUri, const String& relativeUri)
```

直接解析成 DOM 文档

- 参数 `document`：其类型与用途由方法签名决定。
- 参数 `baseUri`：其类型与用途由方法签名决定。
- 参数 `relativeUri`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlUrlResolver`（类型）

```cpp
class XmlUrlResolver : public XmlResolver {
```

类型 `XmlUrlResolver`：职责与用法见下列公开成员。

#### `XmlUrlResolver::BaseDirectory`（字段）

```cpp
String BaseDirectory
```

可选的基准目录：相对路径按它解析

#### `XmlUrlResolver::XmlUrlResolver`（方法）

```cpp
XmlUrlResolver()
```

提供 `XmlUrlResolver` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlUrlResolver::XmlUrlResolver`（方法）

```cpp
explicit XmlUrlResolver(String baseDirectory) : BaseDirectory(std::move(baseDirectory))
```

提供 `XmlUrlResolver` 相关的功能；具体语义见实现。

- 参数 `baseDirectory`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlUrlResolver::ResolveUri`（方法）

```cpp
bool ResolveUri(const String& baseUri, const String& relativeUri, String& absoluteUri) override
```

提供 `ResolveUri` 相关的功能；具体语义见实现。

- 参数 `baseUri`：其类型与用途由方法签名决定。
- 参数 `relativeUri`：其类型与用途由方法签名决定。
- 参数 `absoluteUri`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlUrlResolver::GetEntity`（方法）

```cpp
bool GetEntity(const String& absoluteUri, Collections::List<Byte>& data) override
```

获取 `GetEntity` 对应的值；只读，不改变对象状态。

- 参数 `absoluteUri`：其类型与用途由方法签名决定。
- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `XmlPreloadedResolver`（类型）

```cpp
class XmlPreloadedResolver : public XmlResolver {
```

类型 `XmlPreloadedResolver`：职责与用法见下列公开成员。

#### `XmlPreloadedResolver::XmlPreloadedResolver`（方法）

```cpp
XmlPreloadedResolver()
```

提供 `XmlPreloadedResolver` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlPreloadedResolver::Add`（方法）

```cpp
void Add(const String& uri, const Byte* data, SizeType length)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `uri`：其类型与用途由方法签名决定。
- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlPreloadedResolver::Add`（方法）

```cpp
void Add(const String& uri, const String& text)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `uri`：其类型与用途由方法签名决定。
- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlPreloadedResolver::Contains`（方法）

```cpp
bool Contains(const String& uri) const
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `uri`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `XmlPreloadedResolver::GetEntity`（方法）

```cpp
bool GetEntity(const String& absoluteUri, Collections::List<Byte>& data) override
```

获取 `GetEntity` 对应的值；只读，不改变对象状态。

- 参数 `absoluteUri`：其类型与用途由方法签名决定。
- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `XmlPreloadedResolver::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
## ASL/Xml/Schema/XmlSchema.h

#### `XmlSchemaException`（类型）

```cpp
class XmlSchemaException : public Runtime::SystemException {
```

类型 `XmlSchemaException`：职责与用法见下列公开成员。

#### `XmlSchemaException::XmlSchemaException`（方法）

```cpp
XmlSchemaException() noexcept : Runtime::SystemException(String("XML schema error"))
```

构造默认 schema 异常，消息为 "XML schema error"、行列号为 0。用于 schema 解析或编译失败但无具体位置信息的场合。

#### `XmlSchemaException::XmlSchemaException`（方法）

```cpp
explicit XmlSchemaException(String text, Int64 line = 0, Int64 position = 0) noexcept : Runtime::SystemException(std::move(text)) , lineNumber(line) , linePosition(position)
```

构造带诊断消息与出错位置的 schema 异常。位置信息在源文档不记录行号时可为 0；校验回调抛出的异常通常通过事件而非 throw 上报。

- 参数 `text`：人类可读的错误描述；按值传入并移入基类。
- 参数 `line`：出错行号，1 基；未知时传 0。
- 参数 `position`：出错列号，1 基；未知时传 0。
#### `XmlSchemaException::LineNumber`（方法）

```cpp
Int64 LineNumber() const noexcept
```

返回异常关联的行号，对应 XSD 源文档或待校验 XML 中出错的位置。

- 返回：1 基行号；位置未知时为 0。
#### `XmlSchemaException::LinePosition`（方法）

```cpp
Int64 LinePosition() const noexcept
```

返回异常关联的列号（行内位置）。

- 返回：1 基列号；位置未知时为 0。
#### `XmlSchemaValidationException`（类型）

```cpp
class XmlSchemaValidationException : public XmlSchemaException {
```

类型 `XmlSchemaValidationException`：职责与用法见下列公开成员。

#### `XmlSchemaValidationException::XmlSchemaException::XmlSchemaException`（别名）

```cpp
using XmlSchemaException::XmlSchemaException
```

别名 `XmlSchemaException::XmlSchemaException`：等价于声明中的目标类型。

#### `XmlSchemaValidationEventHandler`（别名）

```cpp
using XmlSchemaValidationEventHandler = Delegate<void(const XmlSchemaValidationException&)>
```

别名 `XmlSchemaValidationEventHandler`：等价于声明中的目标类型。

#### `XmlTypeCode`（类型）

```cpp
enum class XmlTypeCode : Int32 {
```

类型 `XmlTypeCode`：职责与用法见下列公开成员。

#### `None`（枚举值）

```cpp
None = 0
```

枚举值 `None`。

#### `Item`（枚举值）

```cpp
Item
```

枚举值 `Item`。

#### `Node`（枚举值）

```cpp
Node
```

枚举值 `Node`。

#### `Document`（枚举值）

```cpp
Document
```

枚举值 `Document`。

#### `Element`（枚举值）

```cpp
Element
```

枚举值 `Element`。

#### `Attribute`（枚举值）

```cpp
Attribute
```

枚举值 `Attribute`。

#### `Namespace`（枚举值）

```cpp
Namespace
```

枚举值 `Namespace`。

#### `ProcessingInstruction`（枚举值）

```cpp
ProcessingInstruction
```

枚举值 `ProcessingInstruction`。

#### `Comment`（枚举值）

```cpp
Comment
```

枚举值 `Comment`。

#### `Text`（枚举值）

```cpp
Text
```

枚举值 `Text`。

#### `AnyAtomicType`（枚举值）

```cpp
AnyAtomicType
```

枚举值 `AnyAtomicType`。

#### `UntypedAtomic`（枚举值）

```cpp
UntypedAtomic
```

枚举值 `UntypedAtomic`。

#### `String`（枚举值）

```cpp
String
```

枚举值 `String`。

#### `Boolean`（枚举值）

```cpp
Boolean
```

枚举值 `Boolean`。

#### `Decimal`（枚举值）

```cpp
Decimal
```

枚举值 `Decimal`。

#### `Float`（枚举值）

```cpp
Float
```

枚举值 `Float`。

#### `Double`（枚举值）

```cpp
Double
```

枚举值 `Double`。

#### `Duration`（枚举值）

```cpp
Duration
```

枚举值 `Duration`。

#### `DateTime`（枚举值）

```cpp
DateTime
```

枚举值 `DateTime`。

#### `Time`（枚举值）

```cpp
Time
```

枚举值 `Time`。

#### `Date`（枚举值）

```cpp
Date
```

枚举值 `Date`。

#### `GYearMonth`（枚举值）

```cpp
GYearMonth
```

枚举值 `GYearMonth`。

#### `GYear`（枚举值）

```cpp
GYear
```

枚举值 `GYear`。

#### `GMonthDay`（枚举值）

```cpp
GMonthDay
```

枚举值 `GMonthDay`。

#### `GDay`（枚举值）

```cpp
GDay
```

枚举值 `GDay`。

#### `GMonth`（枚举值）

```cpp
GMonth
```

枚举值 `GMonth`。

#### `HexBinary`（枚举值）

```cpp
HexBinary
```

枚举值 `HexBinary`。

#### `Base64Binary`（枚举值）

```cpp
Base64Binary
```

枚举值 `Base64Binary`。

#### `AnyUri`（枚举值）

```cpp
AnyUri
```

枚举值 `AnyUri`。

#### `QName`（枚举值）

```cpp
QName
```

枚举值 `QName`。

#### `Notation`（枚举值）

```cpp
Notation
```

枚举值 `Notation`。

#### `NormalizedString`（枚举值）

```cpp
NormalizedString
```

枚举值 `NormalizedString`。

#### `Token`（枚举值）

```cpp
Token
```

枚举值 `Token`。

#### `Language`（枚举值）

```cpp
Language
```

枚举值 `Language`。

#### `Name`（枚举值）

```cpp
Name
```

枚举值 `Name`。

#### `NCName`（枚举值）

```cpp
NCName
```

枚举值 `NCName`。

#### `Id`（枚举值）

```cpp
Id
```

枚举值 `Id`。

#### `Idref`（枚举值）

```cpp
Idref
```

枚举值 `Idref`。

#### `Entity`（枚举值）

```cpp
Entity
```

枚举值 `Entity`。

#### `Integer`（枚举值）

```cpp
Integer
```

枚举值 `Integer`。

#### `NonPositiveInteger`（枚举值）

```cpp
NonPositiveInteger
```

枚举值 `NonPositiveInteger`。

#### `NegativeInteger`（枚举值）

```cpp
NegativeInteger
```

枚举值 `NegativeInteger`。

#### `Long`（枚举值）

```cpp
Long
```

枚举值 `Long`。

#### `Int`（枚举值）

```cpp
Int
```

枚举值 `Int`。

#### `Short`（枚举值）

```cpp
Short
```

枚举值 `Short`。

#### `Byte`（枚举值）

```cpp
Byte
```

枚举值 `Byte`。

#### `NonNegativeInteger`（枚举值）

```cpp
NonNegativeInteger
```

枚举值 `NonNegativeInteger`。

#### `UnsignedLong`（枚举值）

```cpp
UnsignedLong
```

枚举值 `UnsignedLong`。

#### `UnsignedInt`（枚举值）

```cpp
UnsignedInt
```

枚举值 `UnsignedInt`。

#### `UnsignedShort`（枚举值）

```cpp
UnsignedShort
```

枚举值 `UnsignedShort`。

#### `UnsignedByte`（枚举值）

```cpp
UnsignedByte
```

枚举值 `UnsignedByte`。

#### `PositiveInteger`（枚举值）

```cpp
PositiveInteger
```

枚举值 `PositiveInteger`。

#### `XmlTypeCodeName`（方法）

```cpp
inline const char* XmlTypeCodeName(XmlTypeCode code) noexcept
```

把内建类型编号映射回其规范名称字符串（如 XmlTypeCode::Int → "Int"），与 System.Xml.Schema.XmlTypeCode 的枚举名一致。用于错误消息与诊断输出。

- 参数 `code`：要转换的类型编号。
- 返回：类型名的静态 C 字符串；未知或 None 时返回 "None"。返回指针指向静态存储，无需释放。
#### `TypeCodeFromName`（方法）

```cpp
inline XmlTypeCode TypeCodeFromName(const String& name) noexcept
```

把 XSD 类型名解析为内建类型编号，支持带命名空间前缀（xs:/xsd: 等）与不带前缀两种写法，按最后一个冒号后的本地名匹配。"anyType"/"anySimpleType" 归一为 Item/AnyAtomicType。

- 参数 `name`：类型名字符串，可含命名空间前缀；为空或不认识时返回 None。
- 返回：匹配的内建 XmlTypeCode；未识别的名称返回 XmlTypeCode::None。
#### `XmlSchemaObject`（类型）

```cpp
class XmlSchemaObject {
```

类型 `XmlSchemaObject`：职责与用法见下列公开成员。

#### `XmlSchemaObject::XmlSchemaObject`（方法）

```cpp
XmlSchemaObject()
```

构造 schema 对象，Id 为空串、位置为 0。所有 XSD 组件（element、type、facet 等）的公共基类。

#### `XmlSchemaObject::~XmlSchemaObject`（方法）

```cpp
virtual ~XmlSchemaObject()
```

虚析构，保证通过基类指针删除派生 schema 组件时行为正确。

#### `XmlSchemaObject::Id`（方法）

```cpp
const String& Id() const noexcept
```

返回组件的 xs:ID 属性值，用于在 schema 内唯一标识该组件；未设置时为空串。

- 返回：Id 字符串的常量引用。
#### `XmlSchemaObject::SetId`（方法）

```cpp
void SetId(const String& value)
```

设置组件的 xs:ID 标识，schema 对象中应全局唯一。

- 参数 `value`：要设置的 ID 字符串；空串表示无 ID。
#### `XmlSchemaObject::LineNumber`（方法）

```cpp
Int64 LineNumber() const noexcept
```

返回该组件在 XSD 源文档中的行号，用于定位校验或解析错误。

- 返回：1 基行号；未记录时为 0。
#### `XmlSchemaObject::LinePosition`（方法）

```cpp
Int64 LinePosition() const noexcept
```

返回该组件在 XSD 源文档中的列号。

- 返回：1 基列号；未记录时为 0。
#### `XmlSchemaAnnotated`（类型）

```cpp
class XmlSchemaAnnotated : public XmlSchemaObject {
```

类型 `XmlSchemaAnnotated`：职责与用法见下列公开成员。

#### `XmlSchemaAnnotated::Annotation`（方法）

```cpp
const String& Annotation() const noexcept
```

返回组件的 xs:annotation 文档文本，供工具生成文档用，不参与校验语义。

- 返回：注解字符串的常量引用；未设置时为空串。
#### `XmlSchemaAnnotated::SetAnnotation`（方法）

```cpp
void SetAnnotation(const String& value)
```

设置组件的 xs:annotation 文档文本。

- 参数 `value`：注解文本；空串表示无注解。
#### `XmlSchemaFacetType`（类型）

```cpp
enum class XmlSchemaFacetType : UInt8 {
```

类型 `XmlSchemaFacetType`：职责与用法见下列公开成员。

#### `None`（枚举值）

```cpp
None = 0
```

枚举值 `None`。

#### `Enumeration`（枚举值）

```cpp
Enumeration
```

枚举值 `Enumeration`。

#### `Pattern`（枚举值）

```cpp
Pattern
```

枚举值 `Pattern`。

#### `Length`（枚举值）

```cpp
Length
```

枚举值 `Length`。

#### `MinLength`（枚举值）

```cpp
MinLength
```

枚举值 `MinLength`。

#### `MaxLength`（枚举值）

```cpp
MaxLength
```

枚举值 `MaxLength`。

#### `MinInclusive`（枚举值）

```cpp
MinInclusive
```

枚举值 `MinInclusive`。

#### `MaxInclusive`（枚举值）

```cpp
MaxInclusive
```

枚举值 `MaxInclusive`。

#### `MinExclusive`（枚举值）

```cpp
MinExclusive
```

枚举值 `MinExclusive`。

#### `MaxExclusive`（枚举值）

```cpp
MaxExclusive
```

枚举值 `MaxExclusive`。

#### `TotalDigits`（枚举值）

```cpp
TotalDigits
```

枚举值 `TotalDigits`。

#### `FractionDigits`（枚举值）

```cpp
FractionDigits
```

枚举值 `FractionDigits`。

#### `WhiteSpace`（枚举值）

```cpp
WhiteSpace
```

枚举值 `WhiteSpace`。

#### `XmlSchemaFacet`（类型）

```cpp
class XmlSchemaFacet : public XmlSchemaAnnotated {
```

类型 `XmlSchemaFacet`：职责与用法见下列公开成员。

#### `XmlSchemaFacet::XmlSchemaFacet`（方法）

```cpp
XmlSchemaFacet()
```

构造一个未指定类型的空面元（facet），类型默认为 None。校验时应避免将此类面元加入简单类型。

#### `XmlSchemaFacet::XmlSchemaFacet`（方法）

```cpp
XmlSchemaFacet(XmlSchemaFacetType type, String value) : facetType(type) , facetValue(std::move(value))
```

构造指定类型与取值的面元，对应 XSD 中 restriction 下的一个约束子节点（如 enumeration value="..."）。

- 参数 `type`：面元种类（枚举、模式、长度、边界等）。
- 参数 `value`：面元的 value 属性文本，按值传入并移入存储。
#### `XmlSchemaFacet::FacetType`（方法）

```cpp
XmlSchemaFacetType FacetType() const noexcept
```

返回面元种类，决定校验时按枚举、正则、长度还是数值边界解释 Value。

- 返回：面元类型枚举；默认构造的对象为 None。
#### `XmlSchemaFacet::Value`（方法）

```cpp
const String& Value() const noexcept
```

返回面元的 value 属性文本，其语义随 FacetType 变化（模式串、边界数、枚举值等）。

- 返回：面元取值字符串的常量引用。
#### `XmlSchemaFacet::IsFixed`（方法）

```cpp
bool IsFixed() const noexcept
```

返回该面元是否被标记为 fixed（xs:fixed），即派生类型不可覆盖它。

- 返回：为 true 表示该约束固定不可重写；当前校验器不强制此约束。
#### `XmlSchemaFacet::SetFixed`（方法）

```cpp
void SetFixed(bool value) noexcept
```

设置面元的 fixed 标记，对应 XSD 的 fixed 属性。

- 参数 `value`：true 表示该面元不可被派生类型覆盖。
#### `XmlSchemaSimpleType`（类型）

```cpp
class XmlSchemaSimpleType : public XmlSchemaAnnotated {
```

类型 `XmlSchemaSimpleType`：职责与用法见下列公开成员。

#### `XmlSchemaSimpleType::XmlSchemaSimpleType`（方法）

```cpp
XmlSchemaSimpleType()
```

构造一个简单类型定义（xs:simpleType），其类型名为空表示匿名类型，需由调用方设置基类型与面元。

#### `XmlSchemaSimpleType::TypeName`（方法）

```cpp
const String& TypeName() const noexcept
```

返回简单类型的名称（xs:simpleType 的 name 属性）；匿名类型返回空串。

- 返回：类型名字符串的常量引用。
#### `XmlSchemaSimpleType::SetTypeName`（方法）

```cpp
void SetTypeName(const String& value)
```

设置简单类型名，对应 xs:simpleType 的 name 属性。

- 参数 `value`：类型名；空串表示匿名。
#### `XmlSchemaSimpleType::BaseTypeName`（方法）

```cpp
const String& BaseTypeName() const noexcept
```

返回该类型 restriction 的基类型名，可能是内建类型（如 xs:string），也可能是 schema 中的另一个命名简单类型。空串表示回退到 xs:string。

- 返回：基类型名字符串；未设置时为空。
#### `XmlSchemaSimpleType::SetBaseTypeName`（方法）

```cpp
void SetBaseTypeName(const String& value)
```

设置 restriction 的基类型名。

- 参数 `value`：基类型名，可带前缀（如 xs:int）或为另一命名简单类型。
#### `XmlSchemaSimpleType::Facets`（方法）

```cpp
const Collections::List<XmlSchemaFacet>& Facets() const noexcept
```

返回该简单类型上所有约束面元（enumeration、pattern、length、边界等），供校验器逐条应用。

- 返回：面元列表的常量引用。
#### `XmlSchemaSimpleType::AddFacet`（方法）

```cpp
void AddFacet(const XmlSchemaFacet& facet)
```

追加一个约束面元到该简单类型，对应 restriction 中的一个约束子节点。面元按加入顺序应用。

- 参数 `facet`：要加入的面元，按值复制。
#### `XmlSchemaSimpleType::IsAnonymous`（方法）

```cpp
bool IsAnonymous() const noexcept
```

判断该简单类型是否匿名（未设置名称），匿名类型通常内嵌在元素或属性声明中，不能通过名字被引用。

- 返回：类型名为空时返回 true。
#### `XmlSchemaUse`（类型）

```cpp
enum class XmlSchemaUse : UInt8 {
```

类型 `XmlSchemaUse`：职责与用法见下列公开成员。

#### `None`（枚举值）

```cpp
None = 0
```

枚举值 `None`。

#### `Optional`（枚举值）

```cpp
Optional
```

枚举值 `Optional`。

#### `Required`（枚举值）

```cpp
Required
```

枚举值 `Required`。

#### `Prohibited`（枚举值）

```cpp
Prohibited
```

枚举值 `Prohibited`。

#### `XmlSchemaAttribute`（类型）

```cpp
class XmlSchemaAttribute : public XmlSchemaAnnotated {
```

类型 `XmlSchemaAttribute`：职责与用法见下列公开成员。

#### `XmlSchemaAttribute::XmlSchemaAttribute`（方法）

```cpp
XmlSchemaAttribute()
```

构造属性声明（xs:attribute），默认类型为 xs:string、use 为 None、非全局。

#### `XmlSchemaAttribute::AttributeName`（方法）

```cpp
const String& AttributeName() const noexcept
```

返回属性名（xs:attribute 的 name 属性），校验时按本地名匹配 XML 属性。

- 返回：属性名字符串；使用 ref 时由解析器从引用中提取。
#### `XmlSchemaAttribute::SetAttributeName`（方法）

```cpp
void SetAttributeName(const String& value)
```

设置属性名。

- 参数 `value`：属性名，应与 XML 中的属性本地名一致。
#### `XmlSchemaAttribute::AttributeTypeName`（方法）

```cpp
const String& AttributeTypeName() const noexcept
```

返回属性的类型名，可为内建类型或命名简单类型；默认为 xs:string。

- 返回：类型名字符串；默认值为 "xs:string"。
#### `XmlSchemaAttribute::SetAttributeTypeName`（方法）

```cpp
void SetAttributeTypeName(const String& value)
```

设置属性类型名。

- 参数 `value`：类型名，可带 xs: 前缀；空串可能导致校验时报未知类型。
#### `XmlSchemaAttribute::Use`（方法）

```cpp
XmlSchemaUse Use() const noexcept
```

返回属性的使用约束（可选/必需/禁止），对应 xs:attribute 的 use 属性。

- 返回：XmlSchemaUse 枚举值；默认 None。
#### `XmlSchemaAttribute::SetUse`（方法）

```cpp
void SetUse(XmlSchemaUse value) noexcept
```

设置属性是否必需、可选或禁止。

- 参数 `value`：Optional 表示可缺省，Required 表示必须出现，Prohibited 表示禁止出现。
#### `XmlSchemaAttribute::DefaultValue`（方法）

```cpp
const String& DefaultValue() const noexcept
```

返回属性的默认值（xs:attribute 的 default 属性），当 XML 中未出现该属性时采用，不能与 fixed 同时有效。

- 返回：默认值字符串；未设置时为空串。
#### `XmlSchemaAttribute::SetDefaultValue`（方法）

```cpp
void SetDefaultValue(const String& value)
```

设置属性默认值。

- 参数 `value`：默认词法值；空串表示无默认值。
#### `XmlSchemaAttribute::FixedValue`（方法）

```cpp
const String& FixedValue() const noexcept
```

返回属性的固定值（fixed 属性）：若属性出现，其值必须严格等于此字符串，否则上报校验错误。

- 返回：固定值字符串；未设置时为空串。
#### `XmlSchemaAttribute::SetFixedValue`（方法）

```cpp
void SetFixedValue(const String& value)
```

设置属性固定值。

- 参数 `value`：必须匹配的词法值；空串表示无约束。
#### `XmlSchemaAttribute::IsGlobal`（方法）

```cpp
bool IsGlobal() const noexcept
```

判断该属性是否为全局声明（schema 根下的 attribute），全局属性可被其他声明通过 ref 引用。

- 返回：为 true 表示全局属性。
#### `XmlSchemaAttribute::SetGlobal`（方法）

```cpp
void SetGlobal(bool value) noexcept
```

设置属性的全局/局部标记。

- 参数 `value`：true 表示全局声明。
#### `XmlSchemaAttribute::RefName`（方法）

```cpp
const String& RefName() const noexcept
```

返回属性引用的名称（ref 属性），解析器按本地名解析到全局属性声明。

- 返回：被引用属性名；未使用 ref 时为空串。
#### `XmlSchemaAttribute::SetRefName`（方法）

```cpp
void SetRefName(const String& value)
```

设置属性 ref 引用名。

- 参数 `value`：被引用全局属性的名称，可带前缀；空串表示不使用 ref。
#### `XmlSchemaParticleKind`（类型）

```cpp
enum class XmlSchemaParticleKind : UInt8 {
```

类型 `XmlSchemaParticleKind`：职责与用法见下列公开成员。

#### `Element`（枚举值）

```cpp
Element = 0
```

枚举值 `Element`。

#### `Sequence`（枚举值）

```cpp
Sequence
```

枚举值 `Sequence`。

#### `Choice`（枚举值）

```cpp
Choice
```

枚举值 `Choice`。

#### `All`（枚举值）

```cpp
All
```

枚举值 `All`。

#### `XmlSchemaParticle`（类型）

```cpp
class XmlSchemaParticle : public XmlSchemaAnnotated {
```

类型 `XmlSchemaParticle`：职责与用法见下列公开成员。

#### `XmlSchemaParticle::MinOccurs`（方法）

```cpp
SizeType MinOccurs() const noexcept
```

返回粒子的最小出现次数（minOccurs），对应 XSD 中该元素或分组在内容模型中必须出现的次数。默认为 1。

- 返回：最小出现次数；0 表示该粒子可选。
#### `XmlSchemaParticle::SetMinOccurs`（方法）

```cpp
void SetMinOccurs(SizeType value) noexcept
```

设置粒子的最小出现次数。

- 参数 `value`：最小次数；0 表示可缺省。应不大于 MaxOccurs。
#### `XmlSchemaParticle::MaxOccurs`（方法）

```cpp
SizeType MaxOccurs() const noexcept
```

返回粒子的最大出现次数（maxOccurs），等于 Unbounded 常量时表示无上限。默认为 1。

- 返回：最大出现次数，或 Unbounded 哨兵值。
#### `XmlSchemaParticle::SetMaxOccurs`（方法）

```cpp
void SetMaxOccurs(SizeType value) noexcept
```

设置粒子的最大出现次数。

- 参数 `value`：最大次数；用 Unbounded 表示 xs:unbounded（不限次数）。
#### `XmlSchemaParticle::IsUnbounded`（方法）

```cpp
bool IsUnbounded() const noexcept
```

判断最大出现次数是否为无界（xs:maxOccurs="unbounded"）。

- 返回：maxOccurs 等于 Unbounded 时返回 true。
#### `XmlSchemaElement`（类型）

```cpp
class XmlSchemaElement : public XmlSchemaParticle {
```

类型 `XmlSchemaElement`：职责与用法见下列公开成员。

#### `XmlSchemaElement::XmlSchemaElement`（方法）

```cpp
XmlSchemaElement()
```

构造元素声明（xs:element），继承粒子的出现次数约束，默认非 nillable、非全局、类型未指定。

#### `XmlSchemaElement::ElementName`（方法）

```cpp
const String& ElementName() const noexcept
```

返回元素名（xs:element 的 name 属性），校验时按本地名与 XML 元素匹配。使用 ref 时解析器会从引用中提取名称。

- 返回：元素名字符串；未设置时为空。
#### `XmlSchemaElement::SetElementName`（方法）

```cpp
void SetElementName(const String& value)
```

设置元素名。

- 参数 `value`：元素本地名。
#### `XmlSchemaElement::ElementTypeName`（方法）

```cpp
const String& ElementTypeName() const noexcept
```

返回元素声明的类型名，可指向内建类型或 schema 中的命名简单/复杂类型。空串表示 anyType：只校验子结构而不校验文本内容。

- 返回：类型名字符串；空串表示 anyType。
#### `XmlSchemaElement::SetElementTypeName`（方法）

```cpp
void SetElementTypeName(const String& value)
```

设置元素类型名。

- 参数 `value`：类型名，可带 xs: 前缀或指向命名类型；空串表示 anyType。
#### `XmlSchemaElement::IsNillable`（方法）

```cpp
bool IsNillable() const noexcept
```

返回元素是否可被声明为 xsi:nil="true"（nillable 属性）。非 nillable 元素出现 xsi:nil 时上报校验错误。

- 返回：为 true 表示允许 nil；默认 false。
#### `XmlSchemaElement::SetNillable`（方法）

```cpp
void SetNillable(bool value) noexcept
```

设置元素的 nillable 标记。

- 参数 `value`：true 表示允许 xsi:nil="true"。
#### `XmlSchemaElement::DefaultValue`（方法）

```cpp
const String& DefaultValue() const noexcept
```

返回元素的默认值（default 属性），当元素为空时按此值参与校验；未设置时为空串。

- 返回：默认值字符串。
#### `XmlSchemaElement::SetDefaultValue`（方法）

```cpp
void SetDefaultValue(const String& value)
```

设置元素默认值。

- 参数 `value`：默认词法值；空串表示无默认值。
#### `XmlSchemaElement::FixedValue`（方法）

```cpp
const String& FixedValue() const noexcept
```

返回元素的固定值（fixed 属性）：元素文本内容必须严格等于此值，否则上报校验错误。

- 返回：固定值字符串；未设置时为空串。
#### `XmlSchemaElement::SetFixedValue`（方法）

```cpp
void SetFixedValue(const String& value)
```

设置元素固定值。

- 参数 `value`：必须匹配的文本值；空串表示无约束。
#### `XmlSchemaElement::IsGlobal`（方法）

```cpp
bool IsGlobal() const noexcept
```

判断元素是否为全局声明（schema 根下的 element），全局元素构成文档根元素的合法入口。

- 返回：为 true 表示全局元素。
#### `XmlSchemaElement::SetGlobal`（方法）

```cpp
void SetGlobal(bool value) noexcept
```

设置元素的全局/局部标记。

- 参数 `value`：true 表示全局声明。
#### `XmlSchemaElement::RefName`（方法）

```cpp
const String& RefName() const noexcept
```

返回 ref 引用中元素的本地名（去掉前缀后），用于解析到全局元素声明。

- 返回：被引用元素名；未使用 ref 时为空串。
#### `XmlSchemaElement::SetRefName`（方法）

```cpp
void SetRefName(const String& value)
```

设置元素 ref 引用名。

- 参数 `value`：被引用全局元素名，可带前缀；空串表示不使用 ref。
#### `XmlSchemaContentType`（类型）

```cpp
enum class XmlSchemaContentType : UInt8 {
```

类型 `XmlSchemaContentType`：职责与用法见下列公开成员。

#### `Empty`（枚举值）

```cpp
Empty = 0
```

枚举值 `Empty`。

#### `TextOnly`（枚举值）

```cpp
TextOnly
```

枚举值 `TextOnly`。

#### `ElementOnly`（枚举值）

```cpp
ElementOnly
```

枚举值 `ElementOnly`。

#### `Mixed`（枚举值）

```cpp
Mixed
```

枚举值 `Mixed`。

#### `XmlSchemaComplexType`（类型）

```cpp
class XmlSchemaComplexType : public XmlSchemaAnnotated {
```

类型 `XmlSchemaComplexType`：职责与用法见下列公开成员。

#### `XmlSchemaComplexType::XmlSchemaComplexType`（方法）

```cpp
XmlSchemaComplexType()
```

构造复杂类型定义（xs:complexType），默认内容模型为 sequence、无属性、非混合。

#### `XmlSchemaComplexType::TypeName`（方法）

```cpp
const String& TypeName() const noexcept
```

返回复杂类型名；匿名类型（内嵌在元素声明中）返回空串。

- 返回：类型名字符串。
#### `XmlSchemaComplexType::SetTypeName`（方法）

```cpp
void SetTypeName(const String& value)
```

设置复杂类型名。

- 参数 `value`：类型名；空串表示匿名。
#### `XmlSchemaComplexType::ParticleKind`（方法）

```cpp
XmlSchemaParticleKind ParticleKind() const noexcept
```

返回内容模型中分组的种类（sequence/choice/all），决定子元素如何匹配：顺序、择一或任意顺序各一次。

- 返回：粒子种类枚举，默认 Sequence。
#### `XmlSchemaComplexType::SetParticleKind`（方法）

```cpp
void SetParticleKind(XmlSchemaParticleKind value) noexcept
```

设置内容模型的分组种类。

- 参数 `value`：Sequence 顺序匹配、Choice 择一、All 任意顺序各一次。
#### `XmlSchemaComplexType::Elements`（方法）

```cpp
const Collections::List<XmlSchemaElement>& Elements() const noexcept
```

返回该复杂类型的子元素声明列表（只读视图），对应内容模型中的 xs:element。

- 返回：元素声明列表的常量引用。
#### `XmlSchemaComplexType::Elements`（方法）

```cpp
Collections::List<XmlSchemaElement>& Elements() noexcept
```

返回可修改的子元素声明列表，供 schema 解析器构建内容模型。

- 返回：元素声明列表的可写引用。
#### `XmlSchemaComplexType::Attributes`（方法）

```cpp
const Collections::List<XmlSchemaAttribute>& Attributes() const noexcept
```

返回该复杂类型的属性声明列表（只读视图）。

- 返回：属性声明列表的常量引用。
#### `XmlSchemaComplexType::Attributes`（方法）

```cpp
Collections::List<XmlSchemaAttribute>& Attributes() noexcept
```

返回可修改的属性声明列表，供解析器添加属性。

- 返回：属性声明列表的可写引用。
#### `XmlSchemaComplexType::IsMixed`（方法）

```cpp
bool IsMixed() const noexcept
```

返回该复杂类型是否允许混合内容（mixed="true"），即子元素之间可夹带文本；不允许时非空白文本会触发校验错误。

- 返回：为 true 表示允许混合内容。
#### `XmlSchemaComplexType::SetMixed`（方法）

```cpp
void SetMixed(bool value) noexcept
```

设置是否允许混合内容。

- 参数 `value`：true 表示元素间允许文本内容。
#### `XmlSchemaComplexType::AnyAttributeAllowed`（方法）

```cpp
bool AnyAttributeAllowed() const noexcept
```

返回是否存在 xs:anyAttribute 声明，为 true 时未声明的属性不会因"不允许"而上报错。

- 返回：为 true 表示接受任意属性。
#### `XmlSchemaComplexType::SetAnyAttributeAllowed`（方法）

```cpp
void SetAnyAttributeAllowed(bool value) noexcept
```

设置是否允许任意属性。

- 参数 `value`：true 表示接受未声明的属性。
#### `XmlSchemaComplexType::IsAnonymous`（方法）

```cpp
bool IsAnonymous() const noexcept
```

判断复杂类型是否匿名（未设置名称），匿名类型仅在其声明的元素处生效。

- 返回：类型名为空时返回 true。
#### `XmlSchemaComplexType::ContentType`（方法）

```cpp
XmlSchemaContentType ContentType() const noexcept
```

根据子元素列表与 mixed 标记推导内容类型：无子元素为 Empty，否则 Mixed 或 ElementOnly。注意本实现不支持纯文本（TextOnly）。

- 返回：推导出的 XmlSchemaContentType。
#### `XmlSchema`（类型）

```cpp
class XmlSchema : public XmlSchemaAnnotated {
```

类型 `XmlSchema`：职责与用法见下列公开成员。

#### `XmlSchema::XmlSchema`（方法）

```cpp
XmlSchema()
```

构造一份空的 XSD schema 文档对象，默认 schema 命名空间为 W3C XMLSchema 命名空间；调用后可填充全局声明。

#### `XmlSchema::TargetNamespace`（方法）

```cpp
const String& TargetNamespace() const noexcept
```

返回该 schema 的 targetNamespace（xs:schema 的 targetNamespace 属性），声明的全局组件属于此命名空间。空串表示无目标命名空间。

- 返回：目标命名空间 URI 字符串。
#### `XmlSchema::SetTargetNamespace`（方法）

```cpp
void SetTargetNamespace(const String& value)
```

设置目标命名空间。

- 参数 `value`：命名空间 URI；空串表示无命名空间。当前实现不做命名空间感知校验，仅按本地名匹配。
#### `XmlSchema::SchemaNamespace`（方法）

```cpp
const String& SchemaNamespace() const noexcept
```

返回该文档使用的 schema 命名空间前缀所绑定的 URI（如 http://www.w3.org/2001/XMLSchema），默认即 W3C XSD 2001 命名空间。

- 返回：schema 命名空间 URI 字符串。
#### `XmlSchema::SetSchemaNamespace`（方法）

```cpp
void SetSchemaNamespace(const String& value)
```

设置 schema 命名空间 URI。

- 参数 `value`：XSD 命名空间 URI；解析器从 xmlns:xs 读取并覆盖默认值。
#### `XmlSchema::SourceUri`（方法）

```cpp
const String& SourceUri() const noexcept
```

返回该 schema 的来源 URI 或文件路径，用于诊断信息中标识来源；不参与校验语义。

- 返回：来源标识字符串；未设置时为空。
#### `XmlSchema::SetSourceUri`（方法）

```cpp
void SetSourceUri(const String& value)
```

设置 schema 来源标识。

- 参数 `value`：来源 URI 或文件路径；空串表示未知。
#### `XmlSchema::Elements`（方法）

```cpp
const Collections::List<XmlSchemaElement>& Elements() const noexcept
```

返回全局元素声明列表（只读），它们构成 XML 文档根元素的合法入口。

- 返回：全局元素列表的常量引用。
#### `XmlSchema::Elements`（方法）

```cpp
Collections::List<XmlSchemaElement>& Elements() noexcept
```

返回可修改的全局元素声明列表，供解析器或调用方添加声明。

- 返回：全局元素列表的可写引用。
#### `XmlSchema::Attributes`（方法）

```cpp
const Collections::List<XmlSchemaAttribute>& Attributes() const noexcept
```

返回全局属性声明列表（只读），可被局部属性通过 ref 引用。

- 返回：全局属性列表的常量引用。
#### `XmlSchema::Attributes`（方法）

```cpp
Collections::List<XmlSchemaAttribute>& Attributes() noexcept
```

返回可修改的全局属性声明列表。

- 返回：全局属性列表的可写引用。
#### `XmlSchema::ComplexTypes`（方法）

```cpp
const Collections::List<XmlSchemaComplexType>& ComplexTypes() const noexcept
```

返回全局复杂类型定义列表（只读）。

- 返回：复杂类型列表的常量引用。
#### `XmlSchema::ComplexTypes`（方法）

```cpp
Collections::List<XmlSchemaComplexType>& ComplexTypes() noexcept
```

返回可修改的全局复杂类型定义列表。

- 返回：复杂类型列表的可写引用。
#### `XmlSchema::SimpleTypes`（方法）

```cpp
const Collections::List<XmlSchemaSimpleType>& SimpleTypes() const noexcept
```

返回全局简单类型定义列表（只读）。

- 返回：简单类型列表的常量引用。
#### `XmlSchema::SimpleTypes`（方法）

```cpp
Collections::List<XmlSchemaSimpleType>& SimpleTypes() noexcept
```

返回可修改的全局简单类型定义列表。

- 返回：简单类型列表的可写引用。
#### `XmlSchema::FindElement`（方法）

```cpp
const XmlSchemaElement* FindElement(const String& elementName) const
```

按名称在本 schema 的全局元素中线性查找声明，供根元素校验与 ref 解析使用。

- 参数 `elementName`：要查找的元素本地名；应已去除命名空间前缀。
- 返回：匹配的全局元素指针；未找到时返回 nullptr，指针指向列表内部元素，列表修改后失效。
#### `XmlSchema::FindAttribute`（方法）

```cpp
const XmlSchemaAttribute* FindAttribute(const String& attributeName) const
```

按名称在本 schema 的全局属性中线性查找声明，供属性 ref 解析使用。

- 参数 `attributeName`：要查找的属性本地名。
- 返回：匹配的全局属性指针；未找到时返回 nullptr。
#### `XmlSchema::FindComplexType`（方法）

```cpp
const XmlSchemaComplexType* FindComplexType(const String& typeName) const
```

按名称在本 schema 的全局复杂类型中线性查找定义，供元素类型解析使用。

- 参数 `typeName`：要查找的类型名。
- 返回：匹配的复杂类型指针；未找到时返回 nullptr。
#### `XmlSchema::FindSimpleType`（方法）

```cpp
const XmlSchemaSimpleType* FindSimpleType(const String& typeName) const
```

按名称在本 schema 的全局简单类型中线性查找定义，供元素与属性类型解析使用。

- 参数 `typeName`：要查找的类型名。
- 返回：匹配的简单类型指针；未找到时返回 nullptr。
#### `IsAsciiDigit`（方法）

```cpp
inline bool IsAsciiDigit(char value) noexcept
```

判断一个字节字符是否为 ASCII 数字 '0'..'9'，用于内建类型的词法扫描，避免依赖可能受区域设置影响的 std::isdigit。

- 参数 `value`：待判定的字符字节。
- 返回：位于 '0' 到 '9' 之间时返回 true，否则 false。
#### `TrimSchemaText`（方法）

```cpp
inline String TrimSchemaText(const String& text)
```

去除 XSD 文本值两端的空白，作为词法校验前的规范化步骤（对应多数内建类型的 whiteSpace=collapse 处理的第一阶段）。

- 参数 `text`：原始文本词法值。
- 返回：去掉首尾空白后的新字符串；无空白时返回等价副本。
#### `ValidateIntegerLexical`（方法）

```cpp
inline bool ValidateIntegerLexical(const String& text, Int64 low, Int64 high, const char* typeName, String& error)
```

函数 `ValidateIntegerLexical`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 参数 `low`：输入参数 `low`。
- 参数 `high`：输入参数 `high`。
- 参数 `typeName`：输入参数 `typeName`。
- 参数 `error`：输入参数 `error`。
- 返回：操作结果。
#### `ValidateDecimalLexical`（方法）

```cpp
inline bool ValidateDecimalLexical(const String& text, String& error)
```

校验字符串是否符合 xs:decimal 的词法形式：可选正负号，整数与小数部分至少有一位数字，允许以小数点开头或结尾（如 ".5"、"5."），不允许指数记法。先做 TrimSchemaText 规范化。

- 参数 `text`：待校验的 decimal 文本。
- 参数 `error`：输出参数：失败时写入描述性错误消息，成功时不修改。
- 返回：词法合法返回 true；空串、无数字或含非法字符时返回 false 并填充 error。
#### `ValidateDoubleLexical`（方法）

```cpp
inline bool ValidateDoubleLexical(const String& text, String& error)
```

校验 xs:double/float 的词法形式：接受 strtod 可解析的浮点字面量，以及 XSD 专用的 "INF"、"-INF"、"NaN"。先做 TrimSchemaText 规范化。

- 参数 `text`：待校验的浮点文本。
- 参数 `error`：输出参数：失败时写入错误消息，成功时不修改。
- 返回：词法合法返回 true；空串或含无法解析内容时返回 false 并填充 error。
#### `ValidateDateLexical`（方法）

```cpp
inline bool ValidateDateLexical(const String& text, String& error)
```

校验 xs:date 的词法形式 YYYY-MM-DD，允许末尾 Z 或 ±hh:mm 时区；检查月 1..12、日 1..该月天数（闰年按 2 月 29 天宽松处理），年份非负。先做 TrimSchemaText 规范化。

- 参数 `text`：待校验的日期文本。
- 参数 `error`：输出参数：失败时写入错误消息，成功时不修改。
- 返回：格式与范围均合法返回 true；否则返回 false 并填充 error。
#### `ValidateTimeLexical`（方法）

```cpp
inline bool ValidateTimeLexical(const String& text, String& error)
```

校验 xs:time 的词法形式 hh:mm:ss，允许末尾 Z 或 ±hh:mm 时区；检查时 0..23、分 0..59、秒 0..60（容纳闰秒）。先做 TrimSchemaText 规范化。

- 参数 `text`：待校验的时间文本。
- 参数 `error`：输出参数：失败时写入错误消息，成功时不修改。
- 返回：格式与范围均合法返回 true；否则返回 false 并填充 error。
#### `ValidateDateTimeLexical`（方法）

```cpp
inline bool ValidateDateTimeLexical(const String& text, String& error)
```

校验 xs:dateTime：必须以 'T' 分隔日期与时间两部分，再分别交给 ValidateDateLexical 与 ValidateTimeLexical（时区约定由两部分各自处理）。先做 TrimSchemaText 规范化。

- 参数 `text`：待校验的日期时间文本，如 2024-01-01T10:00:00Z。
- 参数 `error`：输出参数：失败时写入错误消息，成功时不修改。
- 返回：两部分均合法返回 true；缺少 'T' 或任一成分非法时返回 false。
#### `ValidateDurationLexical`（方法）

```cpp
inline bool ValidateDurationLexical(const String& text, String& error)
```

校验 xs:duration 的 ISO 8601 词法形式：可选前导负号，以 'P' 开头，日期部分用 Y/M/D、时间部分（'T' 后）用 H/M/S，各成分需跟在数字后且至少一个成分。先做 TrimSchemaText 规范化。

- 参数 `text`：待校验的持续时间文本，如 P1Y2M3DT4H5M6S。
- 参数 `error`：输出参数：失败时写入错误消息，成功时不修改。
- 返回：词法合法返回 true；缺少 P、单位非法或无成分时返回 false。
#### `ValidateBuiltinValue`（方法）

```cpp
inline bool ValidateBuiltinValue(XmlTypeCode code, const String& text, String& error)
```

内建类型的词法 + 取值域校验

#### `IsNumericTypeCode`（方法）

```cpp
inline bool IsNumericTypeCode(XmlTypeCode code) noexcept
```

判断内建类型编号是否属于数值类型（decimal/float/double 及整数家族）。校验器据此决定面元比较是按数值大小还是按字符串词法进行。

- 参数 `code`：要判定的内建类型编号。
- 返回：数值类型返回 true，其余（字符串、日期、布尔等）返回 false。
#### `XmlSchemaSet`（类型）

```cpp
class XmlSchemaSet {
```

类型 `XmlSchemaSet`：职责与用法见下列公开成员。

#### `XmlSchemaSet::XmlSchemaSet`（方法）

```cpp
XmlSchemaSet()
```

构造空的 schema 集合，尚未编译。典型流程：Add 一份或多份 schema 后调用 Compile，再用 Validate 校验文档。

#### `XmlSchemaSet::XmlSchemaSet`（方法）

```cpp
XmlSchemaSet(const XmlSchemaSet&)
```

构造 `XmlSchemaSet`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const XmlSchemaSet&`。
#### `XmlSchemaSet::operator`（方法）

```cpp
XmlSchemaSet& operator=(const XmlSchemaSet&)
```

禁止拷贝赋值：集合内 schema 组件的指针在拷贝后会失效，故改为显式删除。

#### `XmlSchemaSet::Add`（方法）

```cpp
XmlSchema* Add(const String& targetNamespace, const String& xsdText)
```

解析一份 XSD 文本并加入集合（返回新加入的 schema）。加入后应调用 Compile 以检查类型引用；解析失败且无根元素时抛 XmlSchemaException。

- 参数 `targetNamespace`：目标命名空间，非空时覆盖 XSD 中的 targetNamespace 属性；空串则从 XSD 读取。
- 参数 `xsdText`：XSD 文档文本，须有根元素；解析器仅支持 XSD 1.0 子集。
- 返回：指向新加入 schema 的指针；集合后续扩容可能使其失效。
#### `XmlSchemaSet::Add`（方法）

```cpp
void Add(XmlSchema schema)
```

直接加入一个已构造好的 schema 对象（按值复制），并把集合标记为未编译，需重新 Compile。

- 参数 `schema`：要加入的 schema，按值传入并复制进列表。
#### `XmlSchemaSet::Compile`（方法）

```cpp
void Compile()
```

建立跨 schema 的引用索引并检查类型名是否存在，结果写入 CompileErrors。任何新增 schema 后都应重新调用；未编译直接校验可能导致未知类型误报。

#### `XmlSchemaSet::IsCompiled`（方法）

```cpp
bool IsCompiled() const noexcept
```

返回集合是否已成功编译（Compile 无错误）。新增 schema 后会重置为 false。

- 返回：编译通过返回 true；未编译或存在 CompileErrors 时返回 false。
#### `XmlSchemaSet::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回集合中 schema 文档的数量。

- 返回：schema 个数。
#### `XmlSchemaSet::Schemas`（方法）

```cpp
Collections::List<XmlSchema>& Schemas() noexcept
```

返回可修改的 schema 列表，供直接操作底层声明。

- 返回：schema 列表的可写引用；修改后需重新 Compile。
#### `XmlSchemaSet::Schemas`（方法）

```cpp
const Collections::List<XmlSchema>& Schemas() const noexcept
```

返回 schema 列表的只读视图。

- 返回：schema 列表的常量引用。
#### `XmlSchemaSet::Find`（方法）

```cpp
XmlSchema* Find(const String& targetNamespace)
```

按目标命名空间URI在整个集合中查找 schema 文档，用于 Add 时检测重复命名空间。

- 参数 `targetNamespace`：要查找的目标命名空间 URI。
- 返回：匹配的 schema 可写指针；未找到时返回 nullptr。
#### `XmlSchemaSet::FindElement`（方法）

```cpp
const XmlSchemaElement* FindElement(const String& elementName) const
```

在所有 schema 中按本地名查找全局元素声明，供根元素校验与 ref 解析使用。

- 参数 `elementName`：元素本地名，应已去除命名空间前缀。
- 返回：匹配的元素指针；任何 schema 中都未找到时返回 nullptr。
#### `XmlSchemaSet::FindAttribute`（方法）

```cpp
const XmlSchemaAttribute* FindAttribute(const String& attributeName) const
```

在所有 schema 中按本地名查找全局属性声明。

- 参数 `attributeName`：属性本地名。
- 返回：匹配的属性指针；未找到时返回 nullptr。
#### `XmlSchemaSet::FindComplexType`（方法）

```cpp
const XmlSchemaComplexType* FindComplexType(const String& typeName) const
```

在所有 schema 中按名称查找全局复杂类型定义。

- 参数 `typeName`：类型名。
- 返回：匹配的复杂类型指针；未找到时返回 nullptr。
#### `XmlSchemaSet::FindSimpleType`（方法）

```cpp
const XmlSchemaSimpleType* FindSimpleType(const String& typeName) const
```

在所有 schema 中按名称查找全局简单类型定义。

- 参数 `typeName`：类型名。
- 返回：匹配的简单类型指针；未找到时返回 nullptr。
#### `XmlSchemaSet::Validate`（方法）

```cpp
bool Validate(const XmlDocument& document, XmlSchemaValidationEventHandler handler = nullptr) const
```

按集合中的 schema 校验整份 XML 文档：逐条把结构与取值错误通过 handler 回调上报。handler 为空时仅返回是否存在错误，不收集详情。

- 参数 `document`：待校验的 XML 文档，须有根元素。
- 参数 `handler`：校验事件回调，每个错误调用一次；默认 nullptr 表示忽略错误详情。
- 返回：全部校验通过返回 true；只要出现任一错误即返回 false，错误会持续上报而非首错即停。
#### `XmlSchemaSet::TryValidate`（方法）

```cpp
bool TryValidate(const XmlDocument& document, Collections::List<String>& errors) const
```

校验文档并把全部错误消息文本收集到 errors，无需事件回调的便捷重载。

- 参数 `document`：待校验的 XML 文档。
- 参数 `errors`：输出列表：调用前会被追加全部错误文本；建议传入空列表。
- 返回：无错误返回 true；有错误时返回 false 且 errors 包含对应消息。
#### `XmlSchemaSet::ValidateElement`（方法）

```cpp
bool ValidateElement(const XmlElement& element, XmlSchemaValidationEventHandler handler = nullptr) const
```

校验单个元素节点（按其本地名匹配全局元素声明），适合对子树做局部校验。

- 参数 `element`：待校验的元素节点。
- 参数 `handler`：校验事件回调；默认 nullptr 表示忽略错误详情。
- 返回：该元素及其子树全部通过返回 true；否则返回 false。无匹配全局声明时上报错误并返回 false。
#### `XmlSchemaSet::CompileErrors`（方法）

```cpp
Collections::List<String> CompileErrors() const
```

返回最近一次 Compile 收集的错误消息列表（未知类型引用等），供诊断 schema 定义问题。

- 返回：编译错误文本列表；编译成功时为空。
#### `SchemaParser`（类型）

```cpp
class SchemaParser {
```

类型 `SchemaParser`：职责与用法见下列公开成员。

#### `SchemaParser::SchemaParser`（方法）

```cpp
SchemaParser(XmlSchema& schema) : target(schema)
```

构造解析器，指向要填充的目标 schema 对象。解析器不持有所有权，目标须在解析期间保持有效。

- 参数 `schema`：要写入解析结果的目标 schema，原地修改。
#### `SchemaParser::Parse`（方法）

```cpp
void Parse(const XmlElement& root)
```

从 xs:schema 根元素开始解析：读取 targetNamespace 与 xmlns:xs 绑定，然后遍历子节点构建全局声明。未识别的节点（如 annotation/import/include）被忽略。

- 参数 `root`：XSD 文档的根元素，通常名为 schema。
#### `SchemaValidator`（类型）

```cpp
class SchemaValidator {
```

类型 `SchemaValidator`：职责与用法见下列公开成员。

#### `SchemaValidator::SchemaValidator`（方法）

```cpp
SchemaValidator(const XmlSchemaSet& schemaSet, XmlSchemaValidationEventHandler eventHandler) : set(schemaSet) , handler(std::move(eventHandler))
```

构造校验器，持有 schema 集合的引用与错误回调。集合须在校验期间保持有效；回调可为空表示只关心通过与否。

- 参数 `schemaSet`：提供全局声明的 schema 集合，按引用持有。
- 参数 `eventHandler`：校验事件回调，按值移入；为空时不收集错误详情。
#### `SchemaValidator::ValidateDocument`（方法）

```cpp
bool ValidateDocument(const XmlDocument& document)
```

校验整份 XML 文档：取根元素并匹配全局元素声明后递归校验其子树。无根元素时上报错误并返回失败。

- 参数 `document`：待校验的 XML 文档。
- 返回：无错误返回 true；出现任一错误返回 false（错误经回调上报）。
#### `SchemaValidator::ValidateRootElement`（方法）

```cpp
bool ValidateRootElement(const XmlElement& element)
```

校验单个元素作为文档根：按本地名查找全局元素声明，无声明时上报 "No global element declaration" 错误，否则递归校验该元素及其子树。

- 参数 `element`：作为根的元素节点。
- 返回：通过返回 true；无匹配声明或子树有错返回 false。
#### `SchemaValidatorAccess`（类型）

```cpp
class SchemaValidatorAccess {
```

让 XmlSchemaSet::Validate 能访问上面的校验器（无需公开细节）

#### `SchemaValidatorAccess::Run`（方法）

```cpp
static bool Run(const XmlSchemaSet& set, const XmlDocument& document, XmlSchemaValidationEventHandler handler)
```

函数 `Run`：按参数完成对应操作。

- 参数 `set`：输入参数 `set`。
- 参数 `document`：输入参数 `document`。
- 参数 `handler`：输入参数 `handler`。
- 返回：操作结果。
#### `SchemaValidatorAccess::RunElement`（方法）

```cpp
static bool RunElement(const XmlSchemaSet& set, const XmlElement& element, XmlSchemaValidationEventHandler handler)
```

函数 `RunElement`：按参数完成对应操作。

- 参数 `set`：输入参数 `set`。
- 参数 `element`：输入参数 `element`。
- 参数 `handler`：输入参数 `handler`。
- 返回：操作结果。
#### `Add`（方法）

```cpp
inline XmlSchema* XmlSchemaSet::Add(const String& targetNamespace, const String& xsdText)
```

函数 `Add`：按参数完成对应操作。

- 参数 `targetNamespace`：输入参数 `targetNamespace`。
- 参数 `xsdText`：输入参数 `xsdText`。
- 返回：操作结果。
#### `Compile`（方法）

```cpp
inline void XmlSchemaSet::Compile()
```

函数 `Compile`：按参数完成对应操作。

- 返回：操作结果。
#### `FindElement`（方法）

```cpp
inline const XmlSchemaElement* XmlSchemaSet::FindElement(const String& elementName) const
```

函数 `FindElement`：按参数完成对应操作。

- 参数 `elementName`：输入参数 `elementName`。
- 返回：操作结果。
#### `FindAttribute`（方法）

```cpp
inline const XmlSchemaAttribute* XmlSchemaSet::FindAttribute(const String& attributeName) const
```

函数 `FindAttribute`：按参数完成对应操作。

- 参数 `attributeName`：输入参数 `attributeName`。
- 返回：操作结果。
#### `FindComplexType`（方法）

```cpp
inline const XmlSchemaComplexType* XmlSchemaSet::FindComplexType(const String& typeName) const
```

函数 `FindComplexType`：按参数完成对应操作。

- 参数 `typeName`：输入参数 `typeName`。
- 返回：操作结果。
#### `FindSimpleType`（方法）

```cpp
inline const XmlSchemaSimpleType* XmlSchemaSet::FindSimpleType(const String& typeName) const
```

函数 `FindSimpleType`：按参数完成对应操作。

- 参数 `typeName`：输入参数 `typeName`。
- 返回：操作结果。
#### `Validate`（方法）

```cpp
inline bool XmlSchemaSet::Validate(const XmlDocument& document, XmlSchemaValidationEventHandler handler) const
```

函数 `Validate`：按参数完成对应操作。

- 参数 `document`：输入参数 `document`。
- 参数 `handler`：输入参数 `handler`。
- 返回：操作结果。
#### `TryValidate`（方法）

```cpp
inline bool XmlSchemaSet::TryValidate(const XmlDocument& document, Collections::List<String>& errors) const
```

函数 `TryValidate`：按参数完成对应操作。

- 参数 `document`：输入参数 `document`。
- 参数 `errors`：输入参数 `errors`。
- 返回：操作结果。
#### `ValidateElement`（方法）

```cpp
inline bool XmlSchemaSet::ValidateElement(const XmlElement& element, XmlSchemaValidationEventHandler handler) const
```

函数 `ValidateElement`：按参数完成对应操作。

- 参数 `element`：输入参数 `element`。
- 参数 `handler`：输入参数 `handler`。
- 返回：操作结果。
## ASL/Xml/Serialization/XmlSerializer.h

#### `XmlMappingKind`（类型）

```cpp
enum class XmlMappingKind : UInt8 {
```

类型 `XmlMappingKind`：职责与用法见下列公开成员。

#### `Element`（枚举值）

```cpp
Element = 0
```

枚举值 `Element`。

#### `Attribute`（枚举值）

```cpp
Attribute
```

枚举值 `Attribute`。

#### `Text`（枚举值）

```cpp
Text
```

对应 [XmlText]：直接写进父元素的文本节点。

#### `Array`（枚举值）

```cpp
Array
```

对应 [XmlArray] / [XmlArrayItem]：容器元素 + 项元素各自取名。

#### `Ignore`（枚举值）

```cpp
Ignore
```

对应 [XmlIgnore]：完全不参与序列化。

#### `XmlMember`（类型）

```cpp
struct XmlMember {
```

类型 `XmlMember`：职责与用法见下列公开成员。

#### `XmlMember::Name`（字段）

```cpp
const char* Name
```

保存 `Name` 的状态；类型与取值范围见声明。

#### `XmlMember::Pointer`（字段）

```cpp
TMember TOwner::* Pointer
```

保存 `Pointer` 的状态；类型与取值范围见声明。

#### `XmlMember::Kind`（字段）

```cpp
XmlMappingKind Kind
```

保存 `Kind` 的状态；类型与取值范围见声明。

#### `XmlMember::ItemName`（字段）

```cpp
const char* ItemName = nullptr
```

集合项的元素名（仅 `Array` 用；其余可留空）。

#### `XmlMember::Default`（字段）

```cpp
const char* Default = nullptr
```

对应 [DefaultValue]：序列化时若值等于它（按文本比较）就整个省略。 仅对标量成员生效，集合与嵌套契约类型忽略此字段。

#### `XmlEnumEntry`（类型）

```cpp
struct XmlEnumEntry {
```

枚举项：值 ↔ 文本名。

#### `XmlEnumTraits`（类型）

```cpp
struct XmlEnumTraits {
```

枚举的序列化契约。默认为"未定义"——C++ 无法在编译期枚举一个枚举的取值， 所以要序列化某个枚举，必须为它特化本模板并提供 `Entries()`。

- 说明：用法： template <> struct ASL::Xml::Serialization::XmlEnumTraits<Color> { static constexpr bool IsDefined = true; static constexpr auto Entries() { return std::array{ XmlEnumEntry<Color>{ Color::Red, "Red" }, XmlEnumEntry<Color>{ Color::Green, "Green" } }; } };
#### `XmlEnumTraits::IsDefined`（字段）

```cpp
static constexpr bool IsDefined = false
```

是否已为该枚举提供映射。

#### `Element`（方法）

```cpp
constexpr XmlMember<TOwner, TMember> Element(const char* name, TMember TOwner::* pointer)
```

函数 `Element`：按参数完成对应操作。

- 参数 `name`：输入参数 `name`。
- 参数 `pointer`：输入参数 `pointer`。
- 返回：操作结果。
#### `Element`（方法）

```cpp
constexpr XmlMember<TOwner, TMember> Element(const char* name, TMember TOwner::* pointer, const char* defaultValue)
```

对应 [XmlElement] + [DefaultValue]：值等于 （按序列化后的文本比较）时整个元素省略。

- 参数 `name`：元素名。
- 参数 `pointer`：成员指针。
- 参数 `defaultValue`：默认值的文本形式。
- 返回：映射描述。
#### `Attribute`（方法）

```cpp
constexpr XmlMember<TOwner, TMember> Attribute(const char* name, TMember TOwner::* pointer)
```

函数 `Attribute`：按参数完成对应操作。

- 参数 `name`：输入参数 `name`。
- 参数 `pointer`：输入参数 `pointer`。
- 返回：操作结果。
#### `Text`（方法）

```cpp
constexpr XmlMember<TOwner, TMember> Text(TMember TOwner::* pointer)
```

对应 [XmlText]：成员值直接成为父元素的文本，不再包一层子元素。

- 参数 `pointer`：成员指针。
- 返回：映射描述。
- 说明：一个元素最多只能有一个 Text 成员；与其它 Element 成员共存时， 读取走的 `InnerText()` 会把子元素的文本一并拼进来——.NET 的 `XmlSerializer` 同样只允许"文本 + 属性"这种组合，这里保持一致。
#### `Array`（方法）

```cpp
constexpr XmlMember<TOwner, TMember> Array(const char* name, const char* itemName, TMember TOwner::* pointer)
```

对应 [XmlArray] + [XmlArrayItem]：外层容器元素叫 ， 每个元素再包一层 。

- 参数 `name`：容器元素名。
- 参数 `itemName`：项元素名。
- 参数 `pointer`：成员指针（必须是 List<T>）。
- 返回：映射描述。
#### `Ignore`（方法）

```cpp
constexpr XmlMember<TOwner, TMember> Ignore()
```

对应 [XmlIgnore]：该成员既不写也不读。

- 返回：映射描述。
#### `XmlTypeContract`（类型）

```cpp
struct XmlTypeContract {
```

契约主模板：未特化表示"该类型不能直接序列化"

#### `XmlTypeContract::IsDefined`（字段）

```cpp
static constexpr bool IsDefined = false
```

保存 `IsDefined` 的状态；类型与取值范围见声明。

#### `XmlTypeContract::RootName`（字段）

```cpp
static constexpr const char* RootName = ""
```

保存 `RootName` 的状态；类型与取值范围见声明。

#### `IsListType`（类型）

```cpp
struct IsListType : std::false_type {
```

判定是否为 ASL 的 List<T>

#### `IsListType`（类型）

```cpp
struct IsListType<Collections::List<TElement>> : std::true_type {
```

类型 `IsListType`：职责与用法见下列公开成员。

#### `WriteObjectMembers`（方法）

```cpp
void WriteObjectMembers(XmlElement& element, const T& value)
```

执行 `WriteObjectMembers` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `element`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadObjectMembers`（方法）

```cpp
bool ReadObjectMembers(const XmlElement& element, T& value)
```

执行 `ReadObjectMembers` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `element`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TryParseInt64Text`（方法）

```cpp
inline bool TryParseInt64Text(const String& text, Int64& result) noexcept
```

尝试完成 `TryParseInt64Text` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `TryParseDoubleText`（方法）

```cpp
inline bool TryParseDoubleText(const String& text, double& result) noexcept
```

尝试完成 `TryParseDoubleText` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `EncodeBoolean`（方法）

```cpp
inline String EncodeBoolean(bool value)
```

执行 `EncodeBoolean` 定义的操作；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DecodeBoolean`（方法）

```cpp
inline bool DecodeBoolean(const String& text, bool& value) noexcept
```

执行 `DecodeBoolean` 定义的操作；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FindChildElement`（方法）

```cpp
inline const XmlElement* FindChildElement(const XmlElement& parent, const String& name)
```

函数 `FindChildElement`：按参数完成对应操作。

- 参数 `parent`：输入参数 `parent`。
- 参数 `name`：输入参数 `name`。
- 返回：操作结果。
#### `CollectChildElements`（方法）

```cpp
inline void CollectChildElements(const XmlElement& parent, const String& name, Collections::List<const XmlElement*>& output)
```

函数 `CollectChildElements`：按参数完成对应操作。

- 参数 `parent`：输入参数 `parent`。
- 参数 `name`：输入参数 `name`。
- 参数 `output`：输入参数 `output`。
- 返回：操作结果。
#### `CreateChild`（方法）

```cpp
inline XmlElement* CreateChild(XmlElement& parent, const String& name)
```

构造并返回 `CreateChild` 描述的新实例或结果。

- 参数 `parent`：其类型与用途由方法签名决定。
- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WriteTextElement`（方法）

```cpp
void WriteTextElement(XmlElement& parent, const String& name, const T& value)
```

执行 `WriteTextElement` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `parent`：其类型与用途由方法签名决定。
- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadTextElement`（方法）

```cpp
bool ReadTextElement(const XmlElement& parent, const String& name, T& value)
```

执行 `ReadTextElement` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `parent`：其类型与用途由方法签名决定。
- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlTextCodec`（类型）

```cpp
struct XmlTextCodec {
```

标量编解码器的公共基类：把 Encode / Decode 包装成元素读写

#### `XmlTextCodec::WriteElement`（方法）

```cpp
static void WriteElement(XmlElement& parent, const String& name, const T& value)
```

执行 `WriteElement` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `parent`：其类型与用途由方法签名决定。
- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlTextCodec::ReadElement`（方法）

```cpp
static bool ReadElement(const XmlElement& parent, const String& name, T& value)
```

执行 `ReadElement` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `parent`：其类型与用途由方法签名决定。
- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlValueCodec`（类型）

```cpp
struct XmlValueCodec {
```

基础编解码器：算术 / bool / String

#### `XmlValueCodec`（类型）

```cpp
struct XmlValueCodec<T, EnableIf<std::is_integral_v<T> && !std::is_same_v<T, bool>>> : XmlTextCodec<T> {
```

类型 `XmlValueCodec`：职责与用法见下列公开成员。

#### `XmlValueCodec::Encode`（方法）

```cpp
static String Encode(const T& value)
```

提供 `Encode` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlValueCodec::Decode`（方法）

```cpp
static bool Decode(const String& text, T& value)
```

提供 `Decode` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlValueCodec`（类型）

```cpp
struct XmlValueCodec<T, EnableIf<std::is_floating_point_v<T>>> : XmlTextCodec<T> {
```

类型 `XmlValueCodec`：职责与用法见下列公开成员。

#### `XmlValueCodec::Encode`（方法）

```cpp
static String Encode(const T& value)
```

提供 `Encode` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlValueCodec::Decode`（方法）

```cpp
static bool Decode(const String& text, T& value)
```

提供 `Decode` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlValueCodec`（类型）

```cpp
struct XmlValueCodec<T, EnableIf<std::is_enum_v<T> && XmlEnumTraits<T>::IsDefined>> : XmlTextCodec<T> {
```

枚举编解码器（需要 XmlEnumTraits<T> 特化）

#### `XmlValueCodec::Encode`（方法）

```cpp
static String Encode(const T& value)
```

把枚举值写成它的映射名。

- 参数 `value`：枚举值。
- 返回：名字。
#### `XmlValueCodec::Decode`（方法）

```cpp
static bool Decode(const String& text, T& value)
```

按映射名解析枚举值。

- 参数 `text`：文本。
- 参数 `value`：输出：枚举值（失败时不修改）。
- 返回：成功时为 true。
#### `XmlValueCodec`（类型）

```cpp
struct XmlValueCodec<bool, void> : XmlTextCodec<bool> {
```

类型 `XmlValueCodec`：职责与用法见下列公开成员。

#### `XmlValueCodec::Encode`（方法）

```cpp
static String Encode(const bool& value)
```

提供 `Encode` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlValueCodec::Decode`（方法）

```cpp
static bool Decode(const String& text, bool& value)
```

提供 `Decode` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlValueCodec`（类型）

```cpp
struct XmlValueCodec<String, void> : XmlTextCodec<String> {
```

类型 `XmlValueCodec`：职责与用法见下列公开成员。

#### `XmlValueCodec::Encode`（方法）

```cpp
static String Encode(const String& value)
```

提供 `Encode` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlValueCodec::Decode`（方法）

```cpp
static bool Decode(const String& text, String& value)
```

提供 `Decode` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlValueCodec`（类型）

```cpp
struct XmlValueCodec<T, EnableIf<XmlTypeContract<T>::IsDefined>> {
```

契约类型：嵌套对象

#### `XmlValueCodec::Encode`（方法）

```cpp
static String Encode(const T&)
```

函数 `Encode`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const T&`。
- 返回：操作结果。
#### `XmlValueCodec::Decode`（方法）

```cpp
static bool Decode(const String&, T&)
```

函数 `Decode`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const String&`。
- 参数 `arg2`：输入参数 `T&`。
- 返回：操作结果。
#### `XmlValueCodec::WriteElement`（方法）

```cpp
static void WriteElement(XmlElement& parent, const String& name, const T& value)
```

执行 `WriteElement` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `parent`：其类型与用途由方法签名决定。
- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlValueCodec::ReadElement`（方法）

```cpp
static bool ReadElement(const XmlElement& parent, const String& name, T& value)
```

执行 `ReadElement` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `parent`：其类型与用途由方法签名决定。
- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlValueCodec`（类型）

```cpp
struct XmlValueCodec<Collections::List<TElement>, void> {
```

列表：平铺为同名重复元素

#### `XmlValueCodec::Encode`（方法）

```cpp
static String Encode(const Collections::List<TElement>&)
```

函数 `Encode`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const Collections::List<TElement>&`。
- 返回：操作结果。
#### `XmlValueCodec::Decode`（方法）

```cpp
static bool Decode(const String&, Collections::List<TElement>&)
```

函数 `Decode`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const String&`。
- 参数 `arg2`：输入参数 `Collections::List<TElement>&`。
- 返回：操作结果。
#### `XmlValueCodec::WriteElement`（方法）

```cpp
static void WriteElement(XmlElement& parent, const String& name, const Collections::List<TElement>& value)
```

函数 `WriteElement`：按参数完成对应操作。

- 参数 `parent`：输入参数 `parent`。
- 参数 `name`：输入参数 `name`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `XmlValueCodec::ReadElement`（方法）

```cpp
static bool ReadElement(const XmlElement& parent, const String& name, Collections::List<TElement>& value)
```

函数 `ReadElement`：按参数完成对应操作。

- 参数 `parent`：输入参数 `parent`。
- 参数 `name`：输入参数 `name`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `WriteMember`（方法）

```cpp
void WriteMember(XmlElement& element, const XmlMember<TOwner, TMember>& member, const TObject& object)
```

函数 `WriteMember`：按参数完成对应操作。

- 参数 `element`：输入参数 `element`。
- 参数 `member`：输入参数 `member`。
- 参数 `object`：输入参数 `object`。
- 返回：操作结果。
#### `ReadMember`（方法）

```cpp
void ReadMember(const XmlElement& element, const XmlMember<TOwner, TMember>& member, TObject& object)
```

函数 `ReadMember`：按参数完成对应操作。

- 参数 `element`：输入参数 `element`。
- 参数 `member`：输入参数 `member`。
- 参数 `object`：输入参数 `object`。
- 返回：操作结果。
#### `WriteMembersImpl`（方法）

```cpp
void WriteMembersImpl(XmlElement& element, const T& value, const TTuple& members, std::index_sequence<Indices...>)
```

函数 `WriteMembersImpl`：按参数完成对应操作。

- 参数 `element`：输入参数 `element`。
- 参数 `value`：输入参数 `value`。
- 参数 `members`：输入参数 `members`。
- 参数 `arg4`：输入参数 `std::index_sequence<Indices...>`。
- 返回：操作结果。
#### `ReadMembersImpl`（方法）

```cpp
void ReadMembersImpl(const XmlElement& element, T& value, const TTuple& members, std::index_sequence<Indices...>)
```

函数 `ReadMembersImpl`：按参数完成对应操作。

- 参数 `element`：输入参数 `element`。
- 参数 `value`：输入参数 `value`。
- 参数 `members`：输入参数 `members`。
- 参数 `arg4`：输入参数 `std::index_sequence<Indices...>`。
- 返回：操作结果。
#### `WriteObjectMembers`（方法）

```cpp
void WriteObjectMembers(XmlElement& element, const T& value)
```

执行 `WriteObjectMembers` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `element`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadObjectMembers`（方法）

```cpp
bool ReadObjectMembers(const XmlElement& element, T& value)
```

执行 `ReadObjectMembers` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `element`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlSerializer`（类型）

```cpp
class XmlSerializer {
```

类型 `XmlSerializer`：职责与用法见下列公开成员。

#### `XmlSerializer::XmlSerializer`（方法）

```cpp
XmlSerializer()
```

提供 `XmlSerializer` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlSerializer::XmlSerializer`（方法）

```cpp
explicit XmlSerializer(String rootName) : rootName(std::move(rootName))
```

提供 `XmlSerializer` 相关的功能；具体语义见实现。

- 参数 `rootName`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlSerializer::RootName`（方法）

```cpp
String RootName() const
```

提供 `RootName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlSerializer::SetRootName`（方法）

```cpp
void SetRootName(const String& value)
```

设置 `SetRootName` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlSerializer::Serialize`（方法）

```cpp
String Serialize(const T& value) const
```

序列化为 XML 文本（含 XML 声明）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlSerializer::SerializeToFile`（方法）

```cpp
bool SerializeToFile(const String& path, const T& value) const
```

序列化到文件（失败返回 false）

- 参数 `path`：文件或路径字符串。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlSerializer::Deserialize`（方法）

```cpp
bool Deserialize(const String& xml, T& value) const
```

从 XML 文本反序列化

- 参数 `xml`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlSerializer::Deserialize`（方法）

```cpp
T Deserialize(const String& xml) const
```

反序列化并返回新对象（失败抛 XmlException）

- 参数 `xml`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XmlSerializer::DeserializeFromFile`（方法）

```cpp
bool DeserializeFromFile(const String& path, T& value) const
```

提供 `DeserializeFromFile` 相关的功能；具体语义见实现。

- 参数 `path`：文件或路径字符串。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Xml/Xsl/XslCompiledTransform.h

#### `XslTransformException`（类型）

```cpp
class XslTransformException : public Runtime::SystemException {
```

类型 `XslTransformException`：职责与用法见下列公开成员。

#### `XslTransformException::XslTransformException`（方法）

```cpp
XslTransformException() noexcept : Runtime::SystemException(String("XSLT transform error"))
```

提供 `XslTransformException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XslTransformException::XslTransformException`（方法）

```cpp
explicit XslTransformException(String text) noexcept : Runtime::SystemException(std::move(text))
```

提供 `XslTransformException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TrimCopy`（方法）

```cpp
inline String TrimCopy(const String& text)
```

执行 `TrimCopy` 定义的操作；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsWhitespaceOnly`（方法）

```cpp
inline bool IsWhitespaceOnly(const String& text)
```

判断 `IsWhitespaceOnly` 描述的条件是否成立。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `EscapeText`（方法）

```cpp
inline String EscapeText(const String& text)
```

执行 `EscapeText` 定义的操作；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EscapeAttribute`（方法）

```cpp
inline String EscapeAttribute(const String& text)
```

执行 `EscapeAttribute` 定义的操作；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsIdentifierText`（方法）

```cpp
inline bool IsIdentifierText(const String& text)
```

判断 `IsIdentifierText` 描述的条件是否成立。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `KeyDefinition`（类型）

```cpp
struct KeyDefinition {
```

xsl:key 的定义（match 用模板匹配的同一套规则）

#### `KeyDefinition::name`（字段）

```cpp
String name
```

保存 `name` 的状态；类型与取值范围见声明。

#### `KeyDefinition::match`（字段）

```cpp
String match
```

保存 `match` 的状态；类型与取值范围见声明。

#### `KeyDefinition::use`（字段）

```cpp
String use
```

保存 `use` 的状态；类型与取值范围见声明。

#### `XPathLite`（类型）

```cpp
class XPathLite {
```

类型 `XPathLite`：职责与用法见下列公开成员。

#### `XPathLite::NodeSet`（别名）

```cpp
using NodeSet = Collections::List<const XmlNode*>
```

别名 `NodeSet`：等价于声明中的目标类型。

#### `XPathLite::keyDefinitions`（字段）

```cpp
static inline thread_local const Collections::List<KeyDefinition>* keyDefinitions = nullptr
```

当前转换的 xsl:key 定义与文档根（Transform 期间设置）

#### `XPathLite::keyDocumentRoot`（字段）

```cpp
static inline thread_local const XmlNode* keyDocumentRoot = nullptr
```

保存 `keyDocumentRoot` 的状态；类型与取值范围见声明。

#### `XPathLite::SetKeys`（方法）

```cpp
static void SetKeys(const Collections::List<KeyDefinition>* definitions, const XmlNode* documentRoot) noexcept
```

函数 `SetKeys`：按参数完成对应操作。

- 参数 `definitions`：输入参数 `definitions`。
- 参数 `documentRoot`：输入参数 `documentRoot`。
- 返回：操作结果。
#### `XPathLite::ClearKeys`（方法）

```cpp
static void ClearKeys() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XPathLite::Bindings`（类型）

```cpp
class Bindings {
```

变量绑定（后进先出；快照回滚用于作用域）

#### `XPathLite::Bindings::Set`（方法）

```cpp
void Set(const String& name, const String& value)
```

设置 `Set` 对应的值；校验与副作用见实现。

- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XPathLite::Bindings::Snapshot`（方法）

```cpp
SizeType Snapshot() const noexcept
```

提供 `Snapshot` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XPathLite::Bindings::Restore`（方法）

```cpp
void Restore(SizeType snapshot)
```

提供 `Restore` 相关的功能；具体语义见实现。

- 参数 `snapshot`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XPathLite::Bindings::Find`（方法）

```cpp
const String* Find(const String& name) const
```

提供 `Find` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `XPathLite::Select`（方法）

```cpp
static NodeSet Select(const XmlNode* context, const String& expression, const Bindings* bindings = nullptr)
```

函数 `Select`：按参数完成对应操作。

- 参数 `context`：输入参数 `context`。
- 参数 `expression`：输入参数 `expression`。
- 参数 `bindings`：输入参数 `bindings`。
- 返回：操作结果。
#### `XPathLite::StringValue`（方法）

```cpp
static String StringValue(const NodeSet& nodes)
```

节点集的字符串值（拼接各节点文本）

- 参数 `nodes`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XPathLite::Evaluate`（方法）

```cpp
static String Evaluate(const XmlNode* context, const String& expression, const Bindings* bindings = nullptr)
```

函数 `Evaluate`：按参数完成对应操作。

- 参数 `context`：输入参数 `context`。
- 参数 `expression`：输入参数 `expression`。
- 参数 `bindings`：输入参数 `bindings`。
- 返回：操作结果。
#### `XPathLite::Test`（方法）

```cpp
static bool Test(const XmlNode* context, const String& expression, const Bindings* bindings = nullptr)
```

test 属性求值

#### `XPathLite::NodeText`（方法）

```cpp
static String NodeText(const XmlNode* node)
```

节点文本：元素/文档取 InnerText，属性取 Value

- 参数 `node`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XslInstruction`（类型）

```cpp
struct XslInstruction {
```

类型 `XslInstruction`：职责与用法见下列公开成员。

#### `XslInstruction::Kind`（类型）

```cpp
enum class Kind : UInt8 {
```

类型 `Kind`：职责与用法见下列公开成员。

#### `XslInstruction::LiteralElement`（枚举值）

```cpp
LiteralElement = 0
```

枚举值 `LiteralElement`。

#### `XslInstruction::LiteralText`（枚举值）

```cpp
LiteralText
```

枚举值 `LiteralText`。

#### `XslInstruction::ValueOf`（枚举值）

```cpp
ValueOf
```

枚举值 `ValueOf`。

#### `XslInstruction::ApplyTemplates`（枚举值）

```cpp
ApplyTemplates
```

枚举值 `ApplyTemplates`。

#### `XslInstruction::ForEach`（枚举值）

```cpp
ForEach
```

枚举值 `ForEach`。

#### `XslInstruction::If`（枚举值）

```cpp
If
```

枚举值 `If`。

#### `XslInstruction::Choose`（枚举值）

```cpp
Choose
```

枚举值 `Choose`。

#### `XslInstruction::When`（枚举值）

```cpp
When
```

枚举值 `When`。

#### `XslInstruction::Otherwise`（枚举值）

```cpp
Otherwise
```

枚举值 `Otherwise`。

#### `XslInstruction::CopyOf`（枚举值）

```cpp
CopyOf
```

枚举值 `CopyOf`。

#### `XslInstruction::Comment`（枚举值）

```cpp
Comment
```

枚举值 `Comment`。

#### `XslInstruction::Attribute`（枚举值）

```cpp
Attribute
```

枚举值 `Attribute`。

#### `XslInstruction::Variable`（枚举值）

```cpp
Variable
```

枚举值 `Variable`。

#### `XslInstruction::Param`（枚举值）

```cpp
Param
```

枚举值 `Param`。

#### `XslInstruction::Sort`（枚举值）

```cpp
Sort
```

枚举值 `Sort`。

#### `XslInstruction::CallTemplate`（枚举值）

```cpp
CallTemplate
```

枚举值 `CallTemplate`。

#### `XslInstruction::ApplyImports`（枚举值）

```cpp
ApplyImports
```

枚举值 `ApplyImports`。

#### `XslInstruction::kind`（字段）

```cpp
Kind kind = Kind::LiteralText
```

保存 `kind` 的状态；类型与取值范围见声明。

#### `XslInstruction::test`（字段）

```cpp
String select; // select / test
```

字段 `test`：保存所属类型的状态。

#### `XslInstruction::String`（方法）

```cpp
String order = String("ascending")
```

保存 `order` 的状态；类型与取值范围见声明。

#### `XslInstruction::String`（方法）

```cpp
String dataType = String("text")
```

保存 `dataType` 的状态；类型与取值范围见声明。

#### `XslInstruction::attributes`（字段）

```cpp
Collections::List<Pair<String, String>> attributes
```

保存 `attributes` 的状态；类型与取值范围见声明。

#### `XslInstruction::children`（字段）

```cpp
Collections::List<XslInstruction> children
```

保存 `children` 的状态；类型与取值范围见声明。

#### `XslInstruction::sorts`（字段）

```cpp
Collections::List<XslInstruction> sorts
```

保存 `sorts` 的状态；类型与取值范围见声明。

#### `XslTemplate`（类型）

```cpp
struct XslTemplate {
```

类型 `XslTemplate`：职责与用法见下列公开成员。

#### `XslTemplate::match`（字段）

```cpp
String match
```

保存 `match` 的状态；类型与取值范围见声明。

#### `XslTemplate::name`（字段）

```cpp
String name
```

保存 `name` 的状态；类型与取值范围见声明。

#### `XslTemplate::body`（字段）

```cpp
Collections::List<XslInstruction> body
```

保存 `body` 的状态；类型与取值范围见声明。

#### `StylesheetParser`（类型）

```cpp
class StylesheetParser {
```

把样式表 DOM 解析成指令树

#### `StylesheetParser::Parse`（方法）

```cpp
void Parse(const XmlElement& root, String& outputMethod, Collections::List<XslTemplate>& templates, Collections::List<XslInstruction>& parameters)
```

函数 `Parse`：按参数完成对应操作。

- 参数 `root`：输入参数 `root`。
- 参数 `outputMethod`：输入参数 `outputMethod`。
- 参数 `templates`：输入参数 `templates`。
- 参数 `parameters`：输入参数 `parameters`。
- 返回：操作结果。
#### `XslCompiledTransform`（类型）

```cpp
class XslCompiledTransform {
```

类型 `XslCompiledTransform`：职责与用法见下列公开成员。

#### `XslCompiledTransform::XslCompiledTransform`（方法）

```cpp
XslCompiledTransform()
```

提供 `XslCompiledTransform` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XslCompiledTransform::Load`（方法）

```cpp
void Load(const String& stylesheetXml)
```

解析样式表；失败抛 XslTransformException

- 参数 `stylesheetXml`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XslCompiledTransform::SetBaseDirectory`（方法）

```cpp
void SetBaseDirectory(const String& directory)
```

指定 include / import 的相对路径基准目录（默认当前目录）

- 参数 `directory`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XslCompiledTransform::KeyCount`（方法）

```cpp
SizeType KeyCount() const noexcept
```

提供 `KeyCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XslCompiledTransform::IsLoaded`（方法）

```cpp
bool IsLoaded() const noexcept
```

判断 `IsLoaded` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `XslCompiledTransform::OutputMethod`（方法）

```cpp
const String& OutputMethod() const noexcept
```

提供 `OutputMethod` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XslCompiledTransform::TemplateCount`（方法）

```cpp
SizeType TemplateCount() const noexcept
```

提供 `TemplateCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XslCompiledTransform::ParamCount`（方法）

```cpp
SizeType ParamCount() const noexcept
```

提供 `ParamCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XslCompiledTransform::Transform`（方法）

```cpp
String Transform(const XmlDocument& input) const
```

执行转换，返回序列化后的结果

- 参数 `input`：输入数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XslCompiledTransform::TransformToFile`（方法）

```cpp
bool TransformToFile(const XmlDocument& input, const String& path) const
```

提供 `TransformToFile` 相关的功能；具体语义见实现。

- 参数 `input`：输入数据。
- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Transformer`（类型）

```cpp
class Transformer {
```

类型 `Transformer`：职责与用法见下列公开成员。

#### `Transformer::Transformer`（方法）

```cpp
explicit Transformer(const XslCompiledTransform& compiled) : transform(compiled)
```

提供 `Transformer` 相关的功能；具体语义见实现。

- 参数 `compiled`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Transformer::Run`（方法）

```cpp
String Run(const XmlDocument& input)
```

提供 `Run` 相关的功能；具体语义见实现。

- 参数 `input`：输入数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Transform`（方法）

```cpp
inline String XslCompiledTransform::Transform(const XmlDocument& input) const
```

函数 `Transform`：按参数完成对应操作。

- 参数 `input`：输入参数 `input`。
- 返回：操作结果。
#### `TransformToFile`（方法）

```cpp
inline bool XslCompiledTransform::TransformToFile(const XmlDocument& input, const String& path) const
```

函数 `TransformToFile`：按参数完成对应操作。

- 参数 `input`：输入参数 `input`。
- 参数 `path`：输入参数 `path`。
- 返回：操作结果。