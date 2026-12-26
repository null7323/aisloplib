# ASL API 参考 · WebUi

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 5 |
| 类型 / 别名 | 7 |
| 方法 / 函数 | 25 |
| 字段 | 5 |
| 枚举值 | 0 |
| 符号总数 | 37 |
| 已文档化 | 37 |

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
#### `Controls::TextBox`（方法）

```cpp
static String TextBox(const String& name, const String& value, const String& placeholder = String())
```

文本输入框。

- 参数 `name`：字段名。
- 参数 `value`：当前值。
- 参数 `placeholder`：占位文字。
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
#### `Controls::Select`（方法）

```cpp
static String Select( const String& name, const Collections::List<std::pair<String, String>>& options, const String& selected = String())
```

下拉选择。

- 参数 `name`：字段名。
- 参数 `options`：值/显示文字对。
- 参数 `selected`：当前选中值。
- 返回：HTML 片段。
#### `Controls::Table`（方法）

```cpp
static String Table( const Collections::List<String>& headers, const Collections::List<Collections::List<String>>& rows)
```

表格。

- 参数 `headers`：表头文字。
- 参数 `rows`：行数据；每个元素为一行的单元格文本。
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
#### `Controls::Page`（方法）

```cpp
static String Page(const String& title, const String& body)
```

完整页面（带最小可读样式）。

- 参数 `title`：标题。
- 参数 `body`：正文片段。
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
#### `Html::Attribute`（方法）

```cpp
static String Attribute(const HtmlAttribute& attribute)
```

构造一个属性片段（含前导空格）。

- 参数 `attribute`：属性。
- 返回：` name="escaped-value"`。
#### `Html::Element`（方法）

```cpp
static String Element( StringView tag, const String& content, const Collections::List<HtmlAttribute>& attributes = {})
```

构造普通元素。

- 参数 `tag`：标签名。
- 参数 `content`：已生成的内容（不会再次转义）。
- 参数 `attributes`：属性列表。
- 返回：HTML 片段。
#### `Html::VoidElement`（方法）

```cpp
static String VoidElement( StringView tag, const Collections::List<HtmlAttribute>& attributes = {})
```

构造空元素（input/br/img 等）。

- 参数 `tag`：标签名。
- 参数 `attributes`：属性列表。
- 返回：HTML 片段。
#### `Html::Document`（方法）

```cpp
static String Document(StringView title, const String& body, StringView styles = StringView())
```

生成完整 HTML 文档。

- 参数 `title`：标题（转义后写入 <title>）。
- 参数 `body`：正文片段。
- 参数 `styles`：可选内联 CSS（原样写入 <style>）。
- 返回：完整文档字符串。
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
#### `WebResponse::Redirect`（方法）

```cpp
static WebResponse Redirect(const String& target, Int32 status = 302)
```

构造重定向响应。

- 参数 `target`：目标路径。
- 参数 `status`：状态码（默认 302）。
- 返回：响应值。
#### `WebApp`（类型）

```cpp
class WebApp final {
```

请求到响应的路由应用。

#### `WebApp::Handler`（别名）

```cpp
using Handler = Delegate<WebResponse(const Net::Http::HttpServerRequest&)>
```

请求处理器。

#### `WebApp::Route`（方法）

```cpp
bool Route(const Net::Http::HttpMethod& method, const String& path, Handler handler)
```

注册精确路径路由（同名同方法重复注册返回 false）。

- 参数 `method`：HTTP 方法。
- 参数 `path`：请求路径（不含查询串）。
- 参数 `handler`：处理器。
- 返回：注册成功返回 true。
#### `WebApp::Handle`（方法）

```cpp
WebResponse Handle( const Net::Http::HttpServerRequest& request) const
```

处理请求：优先精确匹配，路径存在但方法不符时返回 405。

- 参数 `request`：HTTP 服务端请求。
- 返回：应用层响应。
#### `WebApp::ParseQuery`（方法）

```cpp
static Collections::List<std::pair<String, String>> ParseQuery( StringView query)
```

解析查询串或 form-urlencoded 正文。

- 参数 `query`：不含前导 ? 的查询串。
- 返回：百分号解码后的键值列表。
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

已注册路由数。

- 返回：路由数。