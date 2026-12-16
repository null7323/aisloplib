# WebUi：用 ASL 编写 WebUI 程序

`ASL/WebUi` 提供**编写 WebUI 程序**所需的最小服务端能力：HTML/控件生成、请求路由、响应值，以及到现有 `Net/Http` 响应模型的桥接。它不自带监听循环，线程与网络 I/O 由调用方选择，便于接入已有服务或事件循环。

## 分层

| 头文件 | 职责 |
|---|---|
| `Html.h` | `Escape` / `Attribute` / `Element` / `VoidElement` / `Document`，所有动态文本默认转义 |
| `Controls.h` | `Button` / `TextBox` / `CheckBox` / `Select` / `Table` / `Form` / `Page` |
| `WebApp.h` | `WebResponse`（HTML/JSON/Redirect）、精确路径路由、查询串解析、HTTP 响应桥接 |

```cpp
#include "ASL/WebUi/WebUi.h"
```

## 最小示例

```cpp
using namespace ASL;
using namespace ASL::WebUi;
namespace Http = ASL::Net::Http;

WebApp app;
app.Route(Http::HttpMethod::Get(), String("/hello"),
          [](const Http::HttpServerRequest&)
          {
              const String body =
                  Controls::Element(StringView("h1"), String("Hello ASL")) +
                  Controls::Button(String("Submit"));
              return WebResponse::Html(Controls::Page(String("首页"), body));
          });

app.Route(Http::HttpMethod::Post(), String("/submit"),
          [](const Http::HttpServerRequest& request)
          {
              const auto values = WebApp::ParseQuery(StringView(request.BodyAsString()));
              const String name = values.IsEmpty() ? String() : values[0].second;
              return WebResponse::Json(String("{\"name\":\"") + name + String("\"}"));
          });

Http::HttpServerRequest request;
request.Method = Http::HttpMethod::Get();
request.Target = String("/hello");
const WebResponse response = app.Handle(request);
const Http::HttpResponseMessage message = WebApp::ToHttpResponse(response);
```

## 安全与边界

- `Html::Escape` 对 `& < > " '` 做转义；`Controls` 中所有文本字段都经过转义，
  但调用方自行拼接的 `body` 片段需确保已经安全；
- 路由是**方法 + 精确路径**，查询串不参与匹配；路径存在但方法不符返回 405；
- `WebResponse` 是纯值类型，没有共享所有权开销；只有 `ToHttpResponse()` 桥接层
  才创建 `StringContent`（与 `Net/Http` 的既有模型保持一致）；
- `ParseQuery` 对键和值做百分号解码，适用于查询串与 `application/x-www-form-urlencoded` 正文；
- 会话、鉴权、模板引擎、静态文件服务可组合 `Net/Http`、`OSLibrary` 与 `Extension` 实现。

## 与文档站 WebUI 演示的区别

`Docs/webui/index.html` 是零依赖的浏览器端演示页，用于浏览模块、示意控件与演练工具链；
`ASL/WebUi` 是**库代码**，用于在 C++ 程序中真正生成页面和处理请求。二者互补，互不依赖。
