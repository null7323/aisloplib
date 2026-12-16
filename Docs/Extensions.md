# Extension 扩展层

`Extension/` 是建立在 ASL 本体之上的可选扩展层：头文件只依赖 `ASL/` 与标准库，
命名空间按功能归入 `ASL::Text` / `ASL::Serialization` / `ASL::Utility` / `ASL::Agent`，
**不增加额外的 Extension 命名空间**。按需包含 `Extension/Extension.h` 即可一次带入全部扩展。

## 模块划分

| 目录 | 内容 |
|---|---|
| `Extension/Agent` | Agent 工具注册表与脚本/文本/格式工具的联动层（本轮新增） |
| `Extension/Algorithms` | 经典算法专题（数组、DP、图、回溯、排序等） |
| `Extension/Cli` | 命令行参数解析 |
| `Extension/Configuration` | 配置档案、环境文件与开关 |
| `Extension/Diagnostics` | 诊断辅助 |
| `Extension/Drawing` | 绘图扩展 |
| `Extension/Formats` | CSV / INI / Gorilla / JSON Patch / JSON Pointer / JSON Lines |
| `Extension/IO` | 文件与流扩展 |
| `Extension/Net` | 网络辅助 |
| `Extension/Text` | 多模式匹配、模板、slug、脱敏、分词与文本差异 |
| `Extension/Time` | Cron 调度与重复规则 |
| `Extension/Utility` | 表达式求值、熔断、重试、分页、货币与数字读法 |

## Agent 联动层（`Extension/Agent`）

这一层把 `ASL/Agent` 的工具注册表接到脚本引擎与其它工具模块上，形成双向链路：

```
           +---------------------+         callTool / hasTool / listTools
 脚本代码  |  ScriptEngine       | <--------------------------------------+
           +---------------------+                                        |
                    ^                                                   |
                    | run_script（Agent 工具）                           |
                    v                                                   |
           +---------------------+      TryExecute      +----------------+
 模型/调用 |  ToolRegistry       | -------------------> | ScriptBridge   |
           +---------------------+                      +----------------+
                    ^
                    | UtilityTools（slugify / mask_secret / render_template / json_diff）
                    +-> Extension/Text、Extension/Formats
```

### ScriptBridge：在脚本里调用 Agent 工具

```cpp
#include "Extension/Agent/ScriptBridge.h"

ASL::Agent::ToolRegistry registry;
ASL::BuiltinTools::RegisterAll(registry);

ASL::Scripting::ScriptEngine engine;
{
    ASL::Agent::ScriptBridge bridge(registry, engine);
    bridge.Install();          // 注册 callTool / hasTool / listTools
}                              // 桥析构后回调仍安全：只捕获 registry/engine 指针

ASL::Scripting::ScriptResult result;
engine.Run(ASL::Scripting::ScriptLanguage::JavaScript,
           ASL::StringView("hasTool(\"text_stats\")"), result);
```

- `callTool(name, args)`：`args` 可为 JSON 字符串或脚本对象；返回工具结果文本；
  工具不存在/参数非法时写入宿主错误，脚本执行失败。
- `hasTool(name)`：布尔查询。
- `listTools()`：函数定义数组（`name` / `description` / `parameters`）。
- `RunScript(language, source, jsonOutput, error, printed?)`：宿主侧执行脚本并把
  返回值转换为 `Serialization::JsonValue`。

### ToolPrompt：工具 schema → LLM 提示词

```cpp
#include "Extension/Agent/ToolPrompt.h"

const ASL::String markdown = ASL::Agent::ToolPrompt::Markdown(registry);
const ASL::String compact  = ASL::Agent::ToolPrompt::Compact(registry);
const ASL::String section  = ASL::Agent::ToolPrompt::Section(registry);
const ASL::String prompt   = ASL::Agent::ToolPrompt::RenderPrompt(
    registry, ASL::StringView("工具：\n{{tools}}\n结束"), true);
```

- `Markdown()`：名称、描述、参数类型与必填标记；`Compact()`：单行签名；
- `Section()`：带标题的 Markdown 片段，便于直接拼接系统提示；
- `Names()` / `Json()`：注册顺序名称与原始 OpenAI function JSON；
- `RenderPrompt()`：把上述文本写入 `PromptBuilder::Render` 的 `{{tools}}` 变量；
- 内部一次遍历 `ToolsJson()`，不逐工具反复序列化。

### 脚本定义工具：`defineTool`

脚本可以直接向同一个 `ToolRegistry` 注册新工具（C++ 侧等价调用
`bridge.DefineTool(name, description, parametersJson, source, language)`）：

```js
defineTool(
    "double",                       // 工具名（不可重名）
    "Double an integer",            // 描述
    [{name: "n", type: "integer"}], // 参数声明数组：string/integer/number/boolean/array/object
    "args.n * 2"                    // 工具体；实参 JSON 对象作为全局 args
);
callTool("double", {n: 21});        // -> {"ok":true,"value":42}
```

- 参数数组也可直接传 JSON 字符串；省略第 5 个参数时语言为 `js`；
- 工具体返回值经 `ScriptTool::Execute` 包成 `{"ok":true,"value":...}`；
- 工具体内部还能继续 `defineTool` 或 `callTool`：`ToolRegistry::TryExecute`
  在调用前复制处理器，因此处理器注册/注销工具不会使执行中的引用悬垂。

### ScriptTool：把脚本执行注册为 Agent 工具

```cpp
ASL::Agent::ScriptTool::Register(registry, engine);   // 默认工具名 run_script
```

调用参数：`{"language":"js|ts|lua|bf","source":"...","arguments":"{...}"}`。

- `arguments` 解析为 JSON 对象后作为脚本全局 `args` 注入；
- 调用前后保存/恢复原有 `args` 全局，避免污染共享引擎；
- 返回 `{"ok":true,"value":<JSON>,"printed":"..."}` 或 `{"ok":false,"error":"..."}`。

### UtilityTools：把扩展工具模块暴露给模型

```cpp
ASL::Agent::UtilityTools::RegisterAll(registry);
```

| 工具 | 依赖模块 | 参数 |
|---|---|---|
| `slugify` | `Extension/Text/Slug` | `text` |
| `mask_secret` | `Extension/Text/SecretMask` | `kind`（email/phone/token/id/bank/name）、`value` |
| `render_template` | `Extension/Text/StringTemplate` | `template`、`variables`（JSON 对象文本） |
| `json_diff` | `Extension/Formats/JsonDiff` | `left`、`right`（JSON 文档） |

### ToolChain：顺序编排多个工具

```cpp
ASL::Agent::ToolChain::Register(registry);   // 注册 run_chain 工具
```

链定义：

```json
[
  {"tool":"slugify","arguments":{"text":"Hello World"},"as":"slug"},
  {"tool":"render_template","arguments":{
     "template":"ID={{name}}",
     "variables":"{\"name\":\"{{slug}}\"}"}}
]
```

- `arguments` 先渲染 `{{alias}}` / `{{stepN}}`（复用 `StringTemplate`），再解析回 JSON；
- 每个结果同时写入 `alias` 与 `stepN` 变量，供后续步骤使用；
- 成功返回 `{"ok":true,"results":[...],"outputs":{...}}`；
- 任一步失败即停，返回 `{"ok":false,"failedStep":N,"tool":...,"error":...}`；
- `steps` 参数可传 JSON 数组或数组文本；`maxSteps` 默认 32，防止失控链；
  工具处理器抛出的异常会被转成失败 JSON。

### ToolResilience：重试与缓存包装

```cpp
ASL::Agent::ToolResilience::Options options;
options.Retry.MaxAttempts = 3;
options.Retry.InitialDelayMs = 0;
options.CacheCapacity = 128;

ASL::Agent::ToolResilience wrapper(options);
wrapper.Wrap(registry, ASL::String("flaky_tool"), ASL::String("safe_tool"));
```

- 用 `Extension/Utility/RetryPolicy` 按指数退避重试瞬态失败；
- 用 `Extension/Utility/LruCache` 缓存成功结果：相同实参 JSON 文本不再执行源工具；
- 包装工具**继承源工具的 JSON Schema**，可直接出现在 `ToolPrompt` 生成的提示词里；
- 最终失败返回 `tool failed after N attempts: ...` 可读文本（默认不缓存失败）；
- 通过 `CacheHits()` / `CacheMisses()` / `LastAttempts()` / `LastError()` 观测；
- 包装器持有状态（独占 `std::unique_ptr`），生命周期须覆盖工具注册表。

## 工具错误约定

`UtilityTools` 的适配器对非法输入返回可读错误文本，而不是静默返回空串：

- `mask_secret` 未知 `kind` → `unknown secret kind: ...`
- `render_template` 非法 `variables` → `invalid variables JSON: ...` /
  `variables must be a JSON object`
- `json_diff` 左右文档解析失败 → `invalid left/right JSON: ...`

`run_script` 与脚本定义工具统一使用 `{"ok":false,"error":"..."}` JSON。

## 生命周期与重入约定

- `ScriptBridge` 安装的宿主函数只捕获 `ToolRegistry*` 与 `ScriptEngine*`，
  桥对象可先于引擎析构；
- 工具处理器复制后再执行：允许在处理器内注册/注销工具（脚本 `defineTool`、
  `registry.Unregister`），不会因容器重新分配而访问失效引用；
- `run_script` 与脚本定义工具都会保存并恢复全局 `args`，共享引擎状态不被污染。

## 完整联动示例

```cpp
#include "Extension/Extension.h"

ASL::Agent::ToolRegistry registry;
ASL::Agent::ScriptTool::Register(registry, engine);   // 模型 → 脚本
ASL::Agent::UtilityTools::RegisterAll(registry);      // 模型 → 文本/格式工具

ASL::Agent::ScriptBridge bridge(registry, engine);
bridge.Install();                                     // 脚本 → 任意已注册工具
```

此时脚本里可以 `callTool("slugify", {text: "Hello World"})`，
模型侧也可以调用 `run_script` 执行脚本，脚本内部再调用同一个注册表里的工具。
