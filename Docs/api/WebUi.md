# ASL API 参考 · WebUi

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 5 |
| 类型 / 别名 | 14 |
| 方法 / 函数 | 121 |
| 字段 | 14 |
| 枚举值 | 0 |
| 符号总数 | 149 |
| 已文档化 | 149 |

## 头文件

- `ASL/WebUi/Controls.h`
- `ASL/WebUi/Html.h`
- `ASL/WebUi/MarkupPerfKernels.h`
- `ASL/WebUi/WebApp.h`
- `ASL/WebUi/WebUi.h`

## ASL/WebUi/Controls.h

#### `Controls`（类型）

```cpp
class Controls final {
```

常用表单与展示控件的 HTML 生成器。

#### `Controls::Button`（方法）

```cpp
static String Button(const String& text, const String& type = String("button"))
```

按钮。

- 参数 `text`：按钮文字。
- 参数 `type`：type 属性（button/submit）。
- 返回：HTML 片段。
#### `Controls::Button`（方法）

```cpp
static String Button(const String& text, const String& type, StringView attributes)
```

带附加属性的按钮。

- 参数 `text`：按钮文字。
- 参数 `type`：type 属性。
- 参数 `attributes`：预拼属性片段（如 ` class="primary" id="ok"`）。
- 返回：HTML 片段。
#### `Controls::TextBox`（方法）

```cpp
static String TextBox(const String& name, const String& value, const String& placeholder = String())
```

文本输入框。

- 参数 `name`：字段名。
- 参数 `value`：当前值。
- 参数 `placeholder`：占位文字。
- 返回：HTML 片段。
#### `Controls::PasswordBox`（方法）

```cpp
static String PasswordBox(StringView name, StringView value, StringView attributes = StringView())
```

密码输入框。

- 参数 `name`：字段名。
- 参数 `value`：当前值（通常为空）。
- 参数 `attributes`：预拼属性片段。
- 返回：HTML 片段。
#### `Controls::NumberBox`（方法）

```cpp
static String NumberBox(StringView name, StringView value, StringView attributes = StringView())
```

数字输入框。

- 参数 `name`：字段名。
- 参数 `value`：当前值。
- 参数 `attributes`：预拼属性片段（如 ` min="0" max="100"`）。
- 返回：HTML 片段。
#### `Controls::EmailBox`（方法）

```cpp
static String EmailBox(StringView name, StringView value, StringView attributes = StringView())
```

邮箱输入框。

- 参数 `name`：字段名。
- 参数 `value`：当前值。
- 参数 `attributes`：预拼属性片段。
- 返回：HTML 片段。
#### `Controls::HiddenInput`（方法）

```cpp
static String HiddenInput(StringView name, StringView value)
```

隐藏字段。

- 参数 `name`：字段名。
- 参数 `value`：字段值。
- 返回：HTML 片段。
#### `Controls::TextArea`（方法）

```cpp
static String TextArea(StringView name, StringView value, StringView attributes = StringView())
```

多行文本输入框。

- 参数 `name`：字段名。
- 参数 `value`：初始内容，自动转义。
- 参数 `attributes`：预拼属性片段（如 ` rows="5"`）。
- 返回：HTML 片段。
#### `Controls::CheckBox`（方法）

```cpp
static String CheckBox(const String& name, const String& label, bool checked)
```

复选框。

- 参数 `name`：字段名。
- 参数 `label`：显示文字。
- 参数 `checked`：是否勾选。
- 返回：HTML 片段。
#### `Controls::Radio`（方法）

```cpp
static String Radio(StringView name, StringView value, StringView label, bool checked)
```

单选按钮。

- 参数 `name`：字段名。
- 参数 `value`：选项值。
- 参数 `label`：显示文字。
- 参数 `checked`：是否选中。
- 返回：HTML 片段。
#### `Controls::Label`（方法）

```cpp
static String Label(StringView forId, StringView text, StringView attributes = StringView())
```

表单标签。

- 参数 `forId`：关联控件 id。
- 参数 `text`：标签文字。
- 参数 `attributes`：预拼属性片段。
- 返回：HTML 片段。
#### `Controls::Link`（方法）

```cpp
static String Link(StringView href, StringView text, StringView attributes = StringView())
```

超链接。

- 参数 `href`：目标地址。
- 参数 `text`：链接文字。
- 参数 `attributes`：预拼属性片段。
- 返回：HTML 片段。
#### `Controls::Image`（方法）

```cpp
static String Image(StringView src, StringView alt, StringView attributes = StringView())
```

图片。

- 参数 `src`：图片地址。
- 参数 `alt`：替代文字。
- 参数 `attributes`：预拼属性片段。
- 返回：HTML 片段。
#### `Controls::Div`（方法）

```cpp
static String Div(StringView content, StringView attributes = StringView())
```

块容器 div（内容为已生成的片段）。

- 参数 `content`：HTML 片段。
- 参数 `attributes`：预拼属性片段。
- 返回：HTML 片段。
#### `Controls::Span`（方法）

```cpp
static String Span(StringView text, StringView attributes = StringView())
```

行内容器 span（文本自动转义）。

- 参数 `text`：纯文本。
- 参数 `attributes`：预拼属性片段。
- 返回：HTML 片段。
#### `Controls::Heading`（方法）

```cpp
static String Heading(int level, StringView text, StringView attributes = StringView())
```

标题 h1..h6（层级自动钳制到 1..6）。

- 参数 `level`：标题层级。
- 参数 `text`：标题文字。
- 参数 `attributes`：预拼属性片段。
- 返回：HTML 片段。
#### `Controls::Paragraph`（方法）

```cpp
static String Paragraph(StringView text, StringView attributes = StringView())
```

段落（文本自动转义）。

- 参数 `text`：纯文本。
- 参数 `attributes`：预拼属性片段。
- 返回：HTML 片段。
#### `Controls::Select`（方法）

```cpp
static String Select( const String& name, const Collections::List<std::pair<String, String>>& options, const String& selected = String())
```

下拉选择。

- 参数 `name`：字段名。
- 参数 `options`：值/显示文字对。
- 参数 `selected`：当前选中值。
- 返回：HTML 片段。
#### `Controls::List`（方法）

```cpp
static String List(bool ordered, const Collections::List<String>& items, StringView attributes = StringView())
```

列表（ul 或 ol）。

- 参数 `ordered`：为 true 生成 ol，否则生成 ul。
- 参数 `items`：列表项文本（逐项转义）。
- 参数 `attributes`：预拼属性片段。
- 返回：HTML 片段。
#### `Controls::Alert`（方法）

```cpp
static String Alert(StringView message, StringView kind = StringView("info"))
```

提示条。

- 参数 `message`：提示文字，自动转义。
- 参数 `kind`：样式类别（info/success/warning/error）。
- 返回：HTML 片段。
#### `Controls::Card`（方法）

```cpp
static String Card(StringView title, StringView body)
```

卡片容器（标题与内容）。

- 参数 `title`：卡片标题，自动转义。
- 参数 `body`：卡片正文（已生成的片段）。
- 返回：HTML 片段。
#### `Controls::Nav`（方法）

```cpp
static String Nav( const Collections::List<std::pair<String, String>>& links)
```

导航栏。

- 参数 `links`：显示文字与 URL 对。
- 返回：HTML 片段。
#### `Controls::Table`（方法）

```cpp
static String Table( const Collections::List<String>& headers, const Collections::List<Collections::List<String>>& rows)
```

表格。

- 参数 `headers`：表头文字。
- 参数 `rows`：行数据；每个元素为一行的单元格文本。
- 返回：HTML 片段。
#### `Controls::Table`（方法）

```cpp
static String Table( const Collections::List<String>& headers, const Collections::List<Collections::List<String>>& rows, StringView attributes)
```

带表格属性的表格。

- 参数 `headers`：表头文字。
- 参数 `rows`：行数据。
- 参数 `attributes`：预拼属性片段。
- 返回：HTML 片段。
#### `Controls::Form`（方法）

```cpp
static String Form(const String& action, const String& content, const String& method = String("POST"))
```

表单。

- 参数 `action`：提交路径。
- 参数 `content`：表单内容（已生成的控件片段）。
- 参数 `method`：HTTP 方法（默认 POST）。
- 返回：HTML 片段。
#### `Controls::Script`（方法）

```cpp
static String Script(StringView code)
```

内联脚本块（内容按原样写入）。

- 参数 `code`：JavaScript 代码。
- 返回：HTML 片段。
#### `Controls::Style`（方法）

```cpp
static String Style(StringView css)
```

内联样式块（内容按原样写入）。

- 参数 `css`：CSS 文本。
- 返回：HTML 片段。
#### `Controls::Break`（方法）

```cpp
static String Break()
```

换行元素。

- 返回：HTML 片段。
#### `Controls::HorizontalRule`（方法）

```cpp
static String HorizontalRule()
```

水平分隔线。

- 返回：HTML 片段。
#### `Controls::Page`（方法）

```cpp
static String Page(const String& title, const String& body)
```

完整页面（带最小可读样式）。

- 参数 `title`：标题。
- 参数 `body`：正文片段。
- 返回：完整 HTML 文档。
#### `Controls::Page`（方法）

```cpp
static String Page(const String& title, const String& body, StringView extraStyles)
```

完整页面并附加自定义样式。

- 参数 `title`：标题。
- 参数 `body`：正文片段。
- 参数 `extraStyles`：追加到默认样式之后的 CSS。
- 返回：完整 HTML 文档。
## ASL/WebUi/Html.h

#### `HtmlAttribute`（类型）

```cpp
struct HtmlAttribute final {
```

HTML 属性（名值对）。

#### `HtmlAttribute::Name`（字段）

```cpp
String Name
```

属性名。

#### `HtmlAttribute::Value`（字段）

```cpp
String Value
```

属性值。

#### `Html`（类型）

```cpp
class Html final {
```

HTML 片段构造工具（全静态）。

#### `Html::Escape`（方法）

```cpp
static String Escape(StringView text)
```

转义 HTML 特殊字符（& < > &quot; &apos;）。

- 参数 `text`：原文。
- 返回：可安全放入文本节点或属性值的字符串。
#### `Html::EscapeTo`（方法）

```cpp
static StringBuilder& EscapeTo(StringBuilder& builder, StringView text)
```

把转义后的文本追加到已有构建器，避免中间字符串分配。

- 参数 `builder`：目标构建器。
- 参数 `text`：原文。
- 返回：自身构建器引用，便于链式调用。
- 说明：单次扫描 32/16 字节块：先做 5 路 SIMD 比较得到命中位图， 无命中整块拷贝，有命中按位图逐项转义，避免每个特殊字符都重新分派查找内核。
#### `Html::IsSafeName`（方法）

```cpp
static bool IsSafeName(StringView name) noexcept
```

属性名安全检查：仅允许 ASCII 字母、数字、下划线、连字符与冒号。

- 参数 `name`：待检查的属性名。
- 返回：可用作 HTML 属性名时返回 true。
#### `Html::AppendAttribute`（方法）

```cpp
static bool AppendAttribute(StringBuilder& builder, StringView name, StringView value)
```

向构建器追加一个转义后的属性片段（含前导空格）。

- 参数 `builder`：目标构建器。
- 参数 `name`：属性名；非安全名称会被忽略。
- 参数 `value`：属性值，自动做 HTML 转义。
- 返回：写入成功返回 true，属性名非法时返回 false。
#### `Html::AppendAttributes`（方法）

```cpp
static SizeType AppendAttributes( StringBuilder& builder, const Collections::List<HtmlAttribute>& attributes)
```

向构建器追加属性值列表（每个属性含前导空格）。

- 参数 `builder`：目标构建器。
- 参数 `attributes`：属性名值对。
- 返回：写入的属性个数。
#### `Html::Attribute`（方法）

```cpp
static String Attribute(const HtmlAttribute& attribute)
```

构造一个属性片段（含前导空格）。

- 参数 `attribute`：属性。
- 返回：` name="escaped-value"`，属性名非法时为空串。
#### `Html::AppendTagStart`（方法）

```cpp
static bool AppendTagStart(StringBuilder& builder, StringView tag, StringView attributes = StringView())
```

向构建器写入已含属性的开始标签（不含结尾的 >）。

- 参数 `builder`：目标构建器。
- 参数 `tag`：标签名。
- 参数 `attributes`：预拼好的属性片段（每个属性以空格开头）。
- 返回：写入成功返回 true；标签名非法时返回 false。
#### `Html::AppendTagEnd`（方法）

```cpp
static void AppendTagEnd(StringBuilder& builder, StringView tag)
```

向构建器写入结束标签。

- 参数 `builder`：目标构建器。
- 参数 `tag`：标签名。
- 返回：无。
#### `Html::Element`（方法）

```cpp
static String Element( StringView tag, const String& content, const Collections::List<HtmlAttribute>& attributes = {})
```

构造普通元素。

- 参数 `tag`：标签名。
- 参数 `content`：已生成的内容（不会再次转义）。
- 参数 `attributes`：属性列表。
- 返回：HTML 片段。
#### `Html::Element`（方法）

```cpp
static String Element( StringView tag, StringView content, StringView attributes = StringView())
```

用预拼属性文本构造元素，免属性列表分配。

- 参数 `tag`：标签名。
- 参数 `content`：已生成的内容（不会再次转义）。
- 参数 `attributes`：预拼属性片段（如 ` class="card"`）。
- 返回：HTML 片段。
#### `Html::TextElement`（方法）

```cpp
static String TextElement( StringView tag, StringView text, StringView attributes = StringView())
```

构造文本元素：标签之间的内容自动转义。

- 参数 `tag`：标签名。
- 参数 `text`：纯文本内容。
- 参数 `attributes`：预拼属性片段。
- 返回：HTML 片段。
#### `Html::VoidElement`（方法）

```cpp
static String VoidElement( StringView tag, const Collections::List<HtmlAttribute>& attributes = {})
```

构造空元素（input/br/img 等）。

- 参数 `tag`：标签名。
- 参数 `attributes`：属性列表。
- 返回：HTML 片段。
#### `Html::VoidElement`（方法）

```cpp
static String VoidElement(StringView tag, StringView attributes)
```

用预拼属性文本构造空元素。

- 参数 `tag`：标签名。
- 参数 `attributes`：预拼属性片段。
- 返回：HTML 片段。
#### `Html::Document`（方法）

```cpp
static String Document(StringView title, const String& body, StringView styles = StringView())
```

生成完整 HTML 文档。

- 参数 `title`：标题（转义后写入 title 元素）。
- 参数 `body`：正文片段。
- 参数 `styles`：可选内联 CSS（原样写入 style 元素）。
- 返回：完整文档字符串。
#### `HtmlBuilder`（类型）

```cpp
class HtmlBuilder final {
```

流式 HTML 构建器：链式打开/关闭标签、写文本与属性，零中间字符串。

#### `HtmlBuilder::HtmlBuilder`（方法）

```cpp
HtmlBuilder()
```

构造空构建器。

#### `HtmlBuilder::HtmlBuilder`（方法）

```cpp
explicit HtmlBuilder(SizeType initialCapacity)
```

构造并预留输出容量。

- 参数 `initialCapacity`：预期字符容量。
#### `HtmlBuilder::Begin`（方法）

```cpp
HtmlBuilder& Begin(StringView tag)
```

开始一个标签但不闭合尖括号，随后可链式调用 Attr()。

- 参数 `tag`：标签名。
- 返回：自身引用。
#### `HtmlBuilder::Attr`（方法）

```cpp
HtmlBuilder& Attr(StringView name, StringView value)
```

为当前未闭合的开始标签追加一个属性。

- 参数 `name`：属性名。
- 参数 `value`：属性值，自动转义。
- 返回：自身引用。
#### `HtmlBuilder::AttrRaw`（方法）

```cpp
HtmlBuilder& AttrRaw(StringView attributes)
```

追加预拼属性片段。

- 参数 `attributes`：以空格开头的属性文本。
- 返回：自身引用。
#### `HtmlBuilder::EndBegin`（方法）

```cpp
HtmlBuilder& EndBegin()
```

闭合当前开始标签的尖括号。

- 返回：自身引用。
#### `HtmlBuilder::Open`（方法）

```cpp
HtmlBuilder& Open(StringView tag, StringView attributes = StringView())
```

一次写入带可选属性的开始标签。

- 参数 `tag`：标签名。
- 参数 `attributes`：预拼属性片段。
- 返回：自身引用。
#### `HtmlBuilder::Close`（方法）

```cpp
HtmlBuilder& Close(StringView tag)
```

写入闭合标签。

- 参数 `tag`：标签名。
- 返回：自身引用。
#### `HtmlBuilder::Void`（方法）

```cpp
HtmlBuilder& Void(StringView tag, StringView attributes = StringView())
```

写入一个空元素。

- 参数 `tag`：标签名。
- 参数 `attributes`：预拼属性片段。
- 返回：自身引用。
#### `HtmlBuilder::Text`（方法）

```cpp
HtmlBuilder& Text(StringView text)
```

写入自动转义的文本。

- 参数 `text`：纯文本。
- 返回：自身引用。
#### `HtmlBuilder::Raw`（方法）

```cpp
HtmlBuilder& Raw(StringView markup)
```

写入原始 HTML 片段（不转义）。

- 参数 `markup`：HTML 片段。
- 返回：自身引用。
#### `HtmlBuilder::Length`（方法）

```cpp
SizeType Length() const noexcept
```

当前已生成的字符数。

- 返回：字符数。
#### `HtmlBuilder::Clear`（方法）

```cpp
HtmlBuilder& Clear() noexcept
```

清空内容但保留容量。

- 返回：自身引用。
#### `HtmlBuilder::ToString`（方法）

```cpp
String ToString() const
```

复制成字符串（构建器保持可用）。

- 返回：生成的 HTML 文本。
#### `HtmlBuilder::ToStringMove`（方法）

```cpp
String ToStringMove() noexcept
```

移出字符串（零拷贝，构建器变为空）。

- 返回：生成的 HTML 文本。
#### `HtmlTemplate`（类型）

```cpp
class HtmlTemplate final {
```

轻量模板引擎：用双花括号占位符替换变量并自动转义。

- 说明：`{{name}}` 替换为转义后的值，`{{{name}}}` 替换为原始值（用于已生成的 HTML 片段）， 未知占位符替换为空串；不执行脚本或表达式，避免模板注入。
#### `HtmlTemplate::Render`（方法）

```cpp
static String Render( StringView pattern, const Collections::List<std::pair<String, String>>& values)
```

按键值列表渲染模板。

- 参数 `pattern`：模板文本。
- 参数 `values`：变量名与取值列表。
- 返回：渲染后的 HTML 文本。
#### `HtmlTemplate::Render`（方法）

```cpp
static String Render( StringView pattern, const Collections::List<std::pair<StringView, StringView>>& values)
```

用零拷贝视图键值列表渲染模板（免键名与值拷贝）。

- 参数 `pattern`：模板文本。
- 参数 `values`：变量名与取值的只读视图对。
- 返回：渲染后的 HTML 文本。
#### `HtmlTemplate::Render`（方法）

```cpp
static String Render( StringView pattern, const Collections::Dictionary<String, String>& values)
```

按键值字典渲染模板。

- 参数 `pattern`：模板文本。
- 参数 `values`：变量名到取值的映射。
- 返回：渲染后的 HTML 文本。
## ASL/WebUi/MarkupPerfKernels.h

#### `MarkupPerfKernels`（类型）

```cpp
class MarkupPerfKernels final {
```

标记文本扫描与编码内核。

#### `MarkupPerfKernels::MarkupPerfKernels`（方法）

```cpp
MarkupPerfKernels()
```

静态类，禁止实例化。

#### `MarkupPerfKernels::MarkupPerfKernelsCountByte`（方法）

```cpp
static SizeType MarkupPerfKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
```

统计缓冲区中目标字节出现次数（AVX2 32 字节比较 + SWAR 兜底，无分支）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `target`：目标字节。
- 返回：目标字节出现次数。
#### `MarkupPerfKernels::MarkupPerfKernelsFindFirstInSet`（方法）

```cpp
static SizeType MarkupPerfKernelsFindFirstInSet(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count) noexcept
```

在字节流中定位首个属于候选集合的位置（AVX2 双半字节查表 / SSE2 多候选 / 位图兜底）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `candidates`：候选字节集合。
- 参数 `count`：候选个数。
- 返回：首个命中下标；未命中返回 length。
#### `MarkupPerfKernels::MarkupPerfKernelsEncodeHex`（方法）

```cpp
static void MarkupPerfKernelsEncodeHex(const UInt8* src, SizeType length, char* dst) noexcept
```

把字节序列编码为大写十六进制文本（AVX2 半字节查表，对比格式化输出）。

- 参数 `src`：源字节序列。
- 参数 `length`：字节个数。
- 参数 `dst`：输出缓冲，长度至少 2 * length。
- 返回：无。
## ASL/WebUi/WebApp.h

#### `WebCookie`（类型）

```cpp
struct WebCookie final {
```

HTTP Cookie 描述，可写入 Set-Cookie 响应头。

#### `WebCookie::Name`（字段）

```cpp
String Name
```

Cookie 名称。

#### `WebCookie::Value`（字段）

```cpp
String Value
```

Cookie 值（写出时做百分号编码）。

#### `WebCookie::Path`（字段）

```cpp
String Path
```

作用路径；为空时不写 Path 属性。

#### `WebCookie::Domain`（字段）

```cpp
String Domain
```

作用域名；为空时不写 Domain 属性。

#### `WebCookie::String`（方法）

```cpp
String SameSite = String("Lax")
```

SameSite 属性（Lax / Strict / None）；为空时不写。

#### `WebCookie::MaxAge`（字段）

```cpp
Int32 MaxAge = -1
```

有效期（秒）；负数表示会话 Cookie。

#### `WebCookie::HttpOnly`（字段）

```cpp
bool HttpOnly = true
```

是否禁止脚本读取。

#### `WebCookie::Secure`（字段）

```cpp
bool Secure = false
```

是否仅通过 HTTPS 发送。

#### `WebCookie::ToHeader`（方法）

```cpp
String ToHeader() const
```

生成 Set-Cookie 头的值。

- 返回：可直接作为 Set-Cookie 头写入的文本文本；非法名称或属性返回空串。
#### `WebResponse`（类型）

```cpp
struct WebResponse final {
```

应用层 HTTP 响应（值语义）。

#### `WebResponse::StatusCode`（字段）

```cpp
Int32 StatusCode = 200
```

状态码。

#### `WebResponse::String`（方法）

```cpp
String ContentType = String("text/html; charset=utf-8")
```

Content-Type。

#### `WebResponse::Body`（字段）

```cpp
String Body
```

响应正文。

#### `WebResponse::Location`（字段）

```cpp
String Location
```

重定向目标（非空时写入 Location 头）。

#### `WebResponse::Headers`（字段）

```cpp
Collections::List<std::pair<String, String>> Headers
```

附加响应头（不含 Content-Type 与 Location）。

#### `WebResponse::HasHeader`（方法）

```cpp
bool HasHeader(StringView name) const noexcept
```

判断是否存在指定响应头（忽略大小写）。

- 参数 `name`：响应头名称。
- 返回：存在时返回 true。
#### `WebResponse::GetHeader`（方法）

```cpp
String GetHeader(StringView name) const
```

读取指定响应头的值（忽略大小写）。

- 参数 `name`：响应头名称。
- 返回：找到时返回其值，否则返回空串。
#### `WebResponse::SetHeader`（方法）

```cpp
WebResponse& SetHeader(StringView name, StringView value)
```

覆盖或追加响应头（忽略大小写）。

- 参数 `name`：响应头名称。
- 参数 `value`：响应头值。
- 返回：自身引用，便于链式设置。
#### `WebResponse::AddHeader`（方法）

```cpp
WebResponse& AddHeader(StringView name, StringView value)
```

追加同名响应头（允许重复头）。

- 参数 `name`：响应头名称。
- 参数 `value`：响应头值。
- 返回：自身引用。
#### `WebResponse::SetCookie`（方法）

```cpp
WebResponse& SetCookie(const WebCookie& cookie)
```

写入 Set-Cookie 头。

- 参数 `cookie`：Cookie 描述。
- 返回：自身引用。
#### `WebResponse::Html`（方法）

```cpp
static WebResponse Html(const String& body, Int32 status = 200)
```

构造 HTML 响应。

- 参数 `body`：HTML 片段或完整文档。
- 参数 `status`：状态码（默认 200）。
- 返回：响应值。
#### `WebResponse::Json`（方法）

```cpp
static WebResponse Json(const String& json, Int32 status = 200)
```

构造 JSON 响应。

- 参数 `json`：JSON 文本。
- 参数 `status`：状态码（默认 200）。
- 返回：响应值。
#### `WebResponse::Text`（方法）

```cpp
static WebResponse Text(const String& text, Int32 status = 200)
```

构造纯文本响应。

- 参数 `text`：纯文本内容。
- 参数 `status`：状态码（默认 200）。
- 返回：响应值。
#### `WebResponse::Css`（方法）

```cpp
static WebResponse Css(const String& css)
```

构造 CSS 样式表响应。

- 参数 `css`：CSS 文本。
- 返回：响应值。
#### `WebResponse::JavaScript`（方法）

```cpp
static WebResponse JavaScript(const String& script)
```

构造 JavaScript 脚本响应。

- 参数 `script`：脚本文本。
- 返回：响应值。
#### `WebResponse::Bytes`（方法）

```cpp
static WebResponse Bytes( const Collections::List<Byte>& bytes, StringView contentType = StringView("application/octet-stream"), Int32 status = 200)
```

构造二进制字节响应。

- 参数 `bytes`：原始字节。
- 参数 `contentType`：MIME 类型。
- 参数 `status`：状态码（默认 200）。
- 返回：响应值。
#### `WebResponse::File`（方法）

```cpp
static WebResponse File(const String& filePath, StringView contentType = StringView())
```

从磁盘读取文件并构造下载响应；文件不存在返回 404。

- 参数 `filePath`：文件路径。
- 参数 `contentType`：MIME 类型；为空时按扩展名推断。
- 返回：响应值。
#### `WebResponse::Redirect`（方法）

```cpp
static WebResponse Redirect(const String& target, Int32 status = 302)
```

构造重定向响应。

- 参数 `target`：目标路径。
- 参数 `status`：状态码（默认 302）。
- 返回：响应值。
#### `WebResponse::NoContent`（方法）

```cpp
static WebResponse NoContent()
```

构造无内容响应（204）。

- 返回：响应值。
#### `WebResponse::Error`（方法）

```cpp
static WebResponse Error(Int32 status, StringView message)
```

构造常见错误页响应（HTML）。

- 参数 `status`：HTTP 状态码。
- 参数 `message`：错误说明。
- 返回：响应值。
#### `WebResponse::NotFound`（方法）

```cpp
static WebResponse NotFound()
```

构造 404 响应。

- 返回：响应值。
#### `WebResponse::BadRequest`（方法）

```cpp
static WebResponse BadRequest()
```

构造 400 响应。

- 返回：响应值。
#### `WebResponse::Unauthorized`（方法）

```cpp
static WebResponse Unauthorized()
```

构造 401 响应。

- 返回：响应值。
#### `WebResponse::Forbidden`（方法）

```cpp
static WebResponse Forbidden()
```

构造 403 响应。

- 返回：响应值。
#### `WebResponse::InternalServerError`（方法）

```cpp
static WebResponse InternalServerError()
```

构造 500 响应。

- 返回：响应值。
#### `WebResponse::Created`（方法）

```cpp
static WebResponse Created(const String& body, const String& location = String())
```

构造 201 Created 响应。

- 参数 `body`：响应正文。
- 参数 `location`：新资源的 Location 地址。
- 返回：响应值。
#### `WebJson`（类型）

```cpp
class WebJson final {
```

JSON 文本辅助：转义与最小对象/数组拼装。

#### `WebJson::Escape`（方法）

```cpp
static String Escape(StringView text)
```

转义 JSON 字符串内容（不含两侧引号）。

- 参数 `text`：原文。
- 返回：可安全放在 JSON 字符串字面量中的文本。
#### `WebJson::Quote`（方法）

```cpp
static String Quote(StringView text)
```

生成带引号的 JSON 字符串字面量。

- 参数 `text`：原文。
- 返回：带首尾双引号的 JSON 字符串。
#### `WebJson::Object`（方法）

```cpp
static String Object( const Collections::List<std::pair<String, String>>& fields)
```

把文本拼装为 JSON 对象（值必须是已序列化的 JSON 片段）。

- 参数 `fields`：键名与原始 JSON 值对。
- 返回：JSON 对象文本。
#### `WebJson::Array`（方法）

```cpp
static String Array(const Collections::List<String>& items)
```

把已序列化的 JSON 片段拼装为数组。

- 参数 `items`：原始 JSON 值列表。
- 返回：JSON 数组文本。
#### `RouteParams`（类型）

```cpp
struct RouteParams final {
```

路径参数集合（名为花括号占位符，值为百分号解码后的文本）。

#### `RouteParams::Items`（字段）

```cpp
Collections::List<std::pair<String, String>> Items
```

参数名值对。

#### `RouteParams::TryGet`（方法）

```cpp
bool TryGet(StringView name, String& value) const
```

按名称查找参数。

- 参数 `name`：参数名。
- 参数 `value`：命中时写入参数值。
- 返回：找到返回 true。
#### `RouteParams::GetOrEmpty`（方法）

```cpp
String GetOrEmpty(StringView name) const
```

按名称读取参数，不存在时返回空串。

- 参数 `name`：参数名。
- 返回：参数值或空串。
#### `WebApp`（类型）

```cpp
class WebApp final {
```

请求到响应的路由应用。

#### `WebApp::Handler`（别名）

```cpp
using Handler = Delegate<WebResponse(const Net::Http::HttpServerRequest&)>
```

普通请求处理器。

#### `WebApp::ParamHandler`（别名）

```cpp
using ParamHandler = Delegate<WebResponse( const Net::Http::HttpServerRequest&, const RouteParams&)>
```

带路径参数的请求处理器。

#### `WebApp::Middleware`（别名）

```cpp
using Middleware = Delegate<bool(const Net::Http::HttpServerRequest&, WebResponse&)>
```

中间件：返回 true 时短路后续处理，响应取自 response 参数。

#### `WebApp::Route`（方法）

```cpp
bool Route(const Net::Http::HttpMethod& method, const String& path, Handler handler)
```

注册精确路径或参数路径路由（方法+路径重复注册返回 false）。

- 参数 `method`：HTTP 方法。
- 参数 `path`：请求路径（不含查询串），支持 `{name}` 与结尾 `*`。
- 参数 `handler`：普通处理器。
- 返回：注册成功返回 true。
#### `WebApp::RouteWithParams`（方法）

```cpp
bool RouteWithParams(const Net::Http::HttpMethod& method, const String& path, ParamHandler handler)
```

注册带路径参数的路由（用独立方法名避免 lambdas 与 Handler 重载歧义）。

- 参数 `method`：HTTP 方法。
- 参数 `path`：请求路径模板。
- 参数 `handler`：带路径参数的处理器。
- 返回：注册成功返回 true。
#### `WebApp::Get`（方法）

```cpp
WebApp& Get(const String& path, Handler handler)
```

注册 GET 精确/参数路径路由（支持链式调用）。

- 参数 `path`：请求路径模板。
- 参数 `handler`：处理器。
- 返回：自身引用。
#### `WebApp::GetWithParams`（方法）

```cpp
WebApp& GetWithParams(const String& path, ParamHandler handler)
```

注册 GET 路由并接收路径参数（链式）。

- 参数 `path`：请求路径模板。
- 参数 `handler`：带参数处理器。
- 返回：自身引用。
#### `WebApp::Post`（方法）

```cpp
WebApp& Post(const String& path, Handler handler)
```

注册 POST 路由。

- 参数 `path`：请求路径模板。
- 参数 `handler`：处理器。
- 返回：自身引用。
#### `WebApp::Put`（方法）

```cpp
WebApp& Put(const String& path, Handler handler)
```

注册 PUT 路由。

- 参数 `path`：请求路径模板。
- 参数 `handler`：处理器。
- 返回：自身引用。
#### `WebApp::Delete`（方法）

```cpp
WebApp& Delete(const String& path, Handler handler)
```

注册 DELETE 路由。

- 参数 `path`：请求路径模板。
- 参数 `handler`：处理器。
- 返回：自身引用。
#### `WebApp::Patch`（方法）

```cpp
WebApp& Patch(const String& path, Handler handler)
```

注册 PATCH 路由。

- 参数 `path`：请求路径模板。
- 参数 `handler`：处理器。
- 返回：自身引用。
#### `WebApp::Head`（方法）

```cpp
WebApp& Head(const String& path, Handler handler)
```

注册 HEAD 路由。

- 参数 `path`：请求路径模板。
- 参数 `handler`：处理器。
- 返回：自身引用。
#### `WebApp::Use`（方法）

```cpp
WebApp& Use(Middleware middleware)
```

注册前置中间件：可用于鉴权、限流、CORS 预检短路。

- 参数 `middleware`：中间件；返回 true 时使用 response 直接返回。
- 返回：自身引用。
#### `WebApp::UseAfter`（方法）

```cpp
WebApp& UseAfter(Middleware middleware)
```

注册后置中间件：可用于统一追加安全头、日志与统计。

- 参数 `middleware`：中间件；返回 true 时停止后续后置中间件。
- 返回：自身引用。
#### `WebApp::SetDefaultHeader`（方法）

```cpp
WebApp& SetDefaultHeader(StringView name, StringView value)
```

设置默认响应头（若响应未显式设置同名头则自动追加）。

- 参数 `name`：响应头名称。
- 参数 `value`：响应头值。
- 返回：自身引用。
#### `WebApp::SetNotFoundHandler`（方法）

```cpp
WebApp& SetNotFoundHandler(Handler handler)
```

设置自定义 404 处理器。

- 参数 `handler`：处理器。
- 返回：自身引用。
#### `WebApp::SetMethodNotAllowedHandler`（方法）

```cpp
WebApp& SetMethodNotAllowedHandler(Handler handler)
```

设置自定义 405 处理器。

- 参数 `handler`：处理器。
- 返回：自身引用。
#### `WebApp::ServeStatic`（方法）

```cpp
WebApp& ServeStatic(StringView urlPrefix, StringView rootDir, StringView indexFile = StringView("index.html"))
```

挂载静态文件目录（GET/HEAD，含路径穿越防护与 MIME 推断）。

- 参数 `urlPrefix`：URL 前缀，如 `/static/`。
- 参数 `rootDir`：磁盘根目录。
- 参数 `indexFile`：目录默认文件，默认 index.html。
- 返回：自身引用。
#### `WebApp::Handle`（方法）

```cpp
WebResponse Handle( const Net::Http::HttpServerRequest& request) const
```

处理请求：先前置中间件，再精确路由、参数路由，最后后置中间件。

- 参数 `request`：HTTP 服务端请求。
- 返回：应用层响应。
#### `WebApp::ParseQuery`（方法）

```cpp
static Collections::List<std::pair<String, String>> ParseQuery( StringView query)
```

解析查询串或 form-urlencoded 正文。

- 参数 `query`：不含前导 ? 的查询串。
- 返回：百分号解码后的键值列表。
#### `WebApp::QueryValue`（方法）

```cpp
static bool QueryValue(StringView query, StringView key, String& value)
```

从查询串或表单正文中取出指定键（不构造完整键值列表）。

- 参数 `query`：查询串。
- 参数 `key`：目标键名。
- 参数 `value`：命中时写入解码后的值。
- 返回：找到返回 true。
#### `WebApp::CookieValue`（方法）

```cpp
static bool CookieValue(StringView header, StringView name, String& value)
```

从 Cookie 请求头中读取指定名称的值。

- 参数 `header`：Cookie 头原文。
- 参数 `name`：Cookie 名称。
- 参数 `value`：命中时写入解码后的值。
- 返回：找到返回 true。
#### `WebApp::MimeType`（方法）

```cpp
static String MimeType(StringView path)
```

按文件扩展名推断常见 MIME 类型。

- 参数 `path`：文件路径或 URL。
- 返回：Content-Type 字符串；未知类型返回 application/octet-stream。
#### `WebApp::ToHttpResponse`（方法）

```cpp
static Net::Http::HttpResponseMessage ToHttpResponse( const WebResponse& response)
```

把应用层响应转换为 HTTP 响应消息。

- 参数 `response`：应用层响应。
- 返回：可交给 HttpResponseWriter 的消息。
#### `WebApp::RouteCount`（方法）

```cpp
SizeType RouteCount() const noexcept
```

已注册路由总数（精确 + 参数/通配）。

- 返回：路由数。
#### `WebApp::RouteList`（方法）

```cpp
Collections::List<String> RouteList() const
```

列出已注册路由模板（便于调试页面展示）。

- 返回：形如 `GET /users/{id}` 的路由描述列表。
#### `File`（方法）

```cpp
inline WebResponse WebResponse::File(const String& filePath, StringView contentType)
```

从磁盘读取文件并构造下载响应；文件不存在返回 404。

- 参数 `filePath`：文件路径。
- 参数 `contentType`：MIME 类型；为空时按扩展名推断。
- 返回：响应值。