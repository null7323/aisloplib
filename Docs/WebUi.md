# WebUi：用 ASL 编写 WebUI 程序

`ASL/WebUi` 提供**编写 WebUI 程序**所需的服务端能力：SIMD 加速的 HTML 生成与转义、流式构建器、模板渲染、常用控件、哈希表路由（含路径参数与通配符）、中间件、Cookie/JSON 辅助、静态文件服务，以及到现有 `Net/Http` 响应模型的桥接。它不自带监听循环，线程与网络 I/O 由调用方选择，便于接入已有服务或事件循环。

## 分层

| 头文件 | 职责 |
|---|---|
| `Html.h` | `Escape` / `EscapeTo` / `Attribute` / `Element` / `TextElement` / `VoidElement` / `Document`；`HtmlBuilder` 流式构建；`HtmlTemplate` 模板渲染；属性名安全校验 |
| `Controls.h` | 表单与展示控件：`Button` / `TextBox` / `PasswordBox` / `NumberBox` / `EmailBox` / `TextArea` / `HiddenInput` / `CheckBox` / `Radio` / `Select` / `Label` / `Link` / `Image` / `Div` / `Span` / `Heading` / `Paragraph` / `List` / `Table` / `Form` / `Alert` / `Card` / `Nav` / `Script` / `Style` / `Page` |
| `WebApp.h` | `WebResponse`（HTML/JSON/文本/CSS/JS/文件/重定向/错误页/自定义头）、`WebCookie`、`WebJson`、`RouteParams`、`WebApp`（O(1) 哈希路由、参数路径、通配符、中间件、静态文件）、查询串与 Cookie 解析、`ToHttpResponse()` 桥接 |
| `MarkupPerfKernels.h` | 标记文本扫描与编码的硬件内核（共享 `PerfKernelCommon.h`） |

```cpp
#include "ASL/WebUi/WebUi.h"
```

## 快速上手

```cpp
using namespace ASL;
using namespace ASL::WebUi;
namespace Http = ASL::Net::Http;

WebApp app;
app.SetDefaultHeader(StringView("X-Frame-Options"), StringView("DENY"))
   .Use([](const Http::HttpServerRequest& r, WebResponse& out) -> bool
   {
       if (r.Target.StartsWith(StringView("/admin")) &&
           WebApp::CookieValue(StringView(r.Headers.GetOrEmpty(String("Cookie"))),
                               StringView("role"), out.Body) &&
           out.Body != String("admin"))
       {
           out = WebResponse::Forbidden();
           return true;   // 短路后续路由
       }
       return false;
   })
   .UseAfter([](const Http::HttpServerRequest&, WebResponse& out) -> bool
   {
       out.SetHeader(StringView("X-Powered-By"), StringView("ASL"));
       return false;
   });

app.Get(String("/hello"), [](const Http::HttpServerRequest&)
{
    HtmlBuilder b;
    b.Open(StringView("h1")).EndBegin().Text(StringView("Hello ASL")).Close(StringView("h1"))
     .Raw(StringView(Controls::Button(String("提交"), String("submit"), String(" class=\"primary\""))));
    return WebResponse::Html(Controls::Page(String("首页"), String(b.ToStringMove())));
});

app.GetWithParams(String("/users/{id}"),
    [](const Http::HttpServerRequest&, const RouteParams& params)
    {
        return WebResponse::Json(
            WebJson::Object({{"id", WebJson::Quote(StringView(params.GetOrEmpty(StringView("id"))))}}));
    });

app.Post(String("/submit"), [](const Http::HttpServerRequest& request)
{
    String name;
    (void)WebApp::QueryValue(StringView(request.BodyAsString()), StringView("name"), name);
    return WebResponse::Json(WebJson::Object({{"name", WebJson::Quote(StringView(name))}}));
});

app.ServeStatic(StringView("/static/"), StringView("wwwroot"));

Http::HttpServerRequest request;
request.Method = Http::HttpMethod::Get();
request.Target = String("/hello");
const WebResponse response = app.Handle(request);
const Http::HttpResponseMessage message = WebApp::ToHttpResponse(response);
```

## 主要能力

### 1. HTML 生成与流式构建

- `Html::EscapeTo(StringBuilder&, StringView)` 单次 SIMD 扫描：AVX2 32 字节 / SSE2 16 字节位掩码，无特殊字符时整块拷贝，混合文本按位图逐项转义。
- `Html::AppendAttribute` 校验属性名（仅 ASCII 字母、数字、`_`、`-`、`:`），拒绝非法属性名以防属性注入；`Html::TextElement` 自动转义文本内容。
- `HtmlBuilder` 用 `Begin`/`Attr`/`EndBegin`/`Text`/`Raw`/`Close`/`Void`/`Open` 链式书写嵌套标签，全过程零中间字符串：

```cpp
HtmlBuilder b(512);
b.Begin(StringView("ul")).Attr(StringView("class"), StringView("nav")).EndBegin()
 .Open(StringView("li")).EndBegin().Text(StringView("A & B")).Close(StringView("li"))
 .Close(StringView("ul"));
// <ul class="nav"><li>A &amp; B</li></ul>
```

### 2. 模板渲染

`HtmlTemplate::Render` 支持 `{{name}}`（自动转义）与 `{{{name}}}`（原始片段，用于已生成的 HTML），未知占位符输出空串；提供 `List<pair<String,String>>`、零拷贝 `List<pair<StringView,StringView>>` 与 `Dictionary<String,String>` 三种输入。不执行表达式或脚本，避免模板注入。

### 3. 路由与中间件

- 精确定位使用 `Collections::Dictionary<String, PathRoutes>`，哈希 O(1) 查找并保留「路径存在但方法不符 → 405」语义；路径不存在返回 404。
- 方法快捷注册：`Get` / `Post` / `Put` / `Delete` / `Patch` / `Head` 均返回 `WebApp&` 可链式调用；带路径参数使用 `GetWithParams` 或 `RouteWithParams(method, path, ParamHandler)`。
- 路径模板：`/users/{id}` 匹配单个路径段并百分号解码到 `RouteParams`；结尾 `/files/*` 为通配符，剩余路径保存在 `*` 参数中。精确路由优先于参数路由。
- 前置中间件 `Use`：返回 `true` 时直接使用传入的 `WebResponse` 短路（鉴权、CORS 预检、限流）；后置中间件 `UseAfter` 可统一追加响应头，返回 `true` 停止后续后置中间件。
- `SetDefaultHeader` 统一注入安全头（不覆盖处理器已设置的同名头）；`SetNotFoundHandler` / `SetMethodNotAllowedHandler` 定制错误页。
- `ServeStatic(urlPrefix, rootDir, indexFile)` 挂载静态目录：自动推断 MIME、拒绝 `..` 与盘符路径穿越、目录请求回退到 `index.html`。

### 4. 请求与响应辅助

- `WebResponse` 工厂：`Html` / `Json` / `Text` / `Css` / `JavaScript` / `Bytes` / `File` / `Redirect` / `NoContent` / `Created` / `Error` / `NotFound` / `BadRequest` / `Unauthorized` / `Forbidden` / `InternalServerError`，并提供 `SetHeader` / `AddHeader` / `GetHeader` / `HasHeader` / `SetCookie`。
- `WebCookie::ToHeader()` 生成带百分号编码值、`Path`、`Domain`、`Max-Age`、`HttpOnly`、`Secure`、`SameSite` 的 `Set-Cookie`；`WebApp::CookieValue` 从 `Cookie` 头读取。
- `WebJson::Escape` / `Quote` / `Object` / `Array` 提供 SIMD 加速的 JSON 文本拼装；转义控制字符为 `\u00XX`。
- `WebApp::ParseQuery` 单遍解析查询串或 `application/x-www-form-urlencoded`；`QueryValue` 直接定位单个键，不构造完整列表。

## 安全与边界

- `Html::Escape`（及 `EscapeTo`）对 `& < > " '` 做转义；`Controls` 中所有文本字段默认转义，但调用方自行拼接的 `body` 片段需确保已经安全；
- 属性名与标签名经 `Html::IsSafeName` 校验，非法名称被忽略；
- 静态文件服务对百分号解码后的每一段做 `..` / `\\` / `:` 检查，防止路径穿越；
- 路由精确匹配优先于参数/通配匹配，查询串不参与匹配；路径存在但方法不符返回 405；
- `WebResponse` 是纯值类型，没有共享所有权开销；只有 `ToHttpResponse()` 桥接层才创建 `StringContent`（与 `Net/Http` 的既有模型保持一致）；
- 模板引擎只做变量替换，不解析表达式；需要逻辑分支时请在 C++ 侧生成片段或视图模型。

## 性能（`./build.sh webuibench`）

同机对比旧的逐字符转义 + String 拼接 + 线性路由扫描，数值为每次调用纳秒（越小越好）：

| 场景 | 旧实现 | 新实现 | 加速比 |
|---|---:|---:|---:|
| 无特殊字符转义 2KB | 3757 ns | 198 ns | 18.94x |
| 混合特殊字符转义 2KB | 4617 ns | 3058 ns | 1.51x |
| 短串转义 | 78 ns | 15 ns | 5.32x |
| 2 个属性拼接 | 245 ns | 129 ns | 1.90x |
| 10×20 表格 | 29928 ns | 7886 ns | 3.79x |
| 20 控件表单 | 8989 ns | 5053 ns | 1.78x |
| 500 条路由查找 | 1721 ns | 338 ns | 5.09x |
| 64 字段查询取值 | 3659 ns | 863 ns | 4.24x |
| JSON 转义 1KB | 2240 ns | 995 ns | 2.25x |
| 模板渲染 3 变量 | 171 ns | 256 ns | 0.67x（动态解析 vs 手写标记） |

详细日志见 `Docs/Benchmarks/webuibench.log`，完整基准汇总见 [REPORT.md](Benchmarks/REPORT.md)。

## 与文档站 WebUI 演示的区别

`Docs/webui/index.html` 是零依赖的浏览器端演示页，用于浏览模块、示意控件与演练工具链；
`ASL/WebUi` 是**库代码**，用于在 C++ 程序中真正生成页面和处理请求。二者互补，互不依赖。
