# ASL API 参考 · Agent

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 28 |
| 类型 / 别名 | 48 |
| 方法 / 函数 | 202 |
| 字段 | 83 |
| 枚举值 | 6 |
| 符号总数 | 339 |
| 已文档化 | 339 |

## 头文件

- `ASL/Agent/Agent.h`
- `ASL/Agent/AgentClient.h`
- `ASL/Agent/AgentLoop.h`
- `ASL/Agent/AgentMetrics.h`
- `ASL/Agent/AgentSession.h`
- `ASL/Agent/AiClients.h`
- `ASL/Agent/BuiltinTools.h`
- `ASL/Agent/ClientAdapter.h`
- `ASL/Agent/JsonSchemaValidator.h`
- `ASL/Agent/PromptBuilder.h`
- `ASL/Agent/RequestBuilder.h`
- `ASL/Agent/RetryChat.h`
- `ASL/Agent/SseParser.h`
- `ASL/Agent/StreamingToolCalls.h`
- `ASL/Agent/SystemTools.h`
- `ASL/Agent/TokenBudget.h`
- `ASL/Agent/ToolArgKernels.h`
- `ASL/Agent/ToolHelpers.h`
- `ASL/Agent/ToolRegistry.h`
- `ASL/Agent/ToolSandbox.h`
- `ASL/Agent/ToolSchema.h`
- `Extension/Agent/Agent.h`
- `Extension/Agent/ScriptBridge.h`
- `Extension/Agent/ScriptTool.h`
- `Extension/Agent/ToolChain.h`
- `Extension/Agent/ToolPrompt.h`
- `Extension/Agent/ToolResilience.h`
- `Extension/Agent/UtilityTools.h`

## ASL/Agent/AgentClient.h

#### `AgentClient`（类型）

```cpp
class AgentClient final {
```

Agent 门面：持有工具注册表、聊天委托、循环配置、预算与会话，对外只暴露 "配置 + Run/Ask"两件事。所有底层部件都可通过引用访问器取出做精细控制， 因此门面是"便捷入口"而非"能力天花板"。

#### `AgentClient::ChatFunction`（别名）

```cpp
using ChatFunction = AgentLoop::ChatFunction
```

聊天委托类型直接复用 AgentLoop 的定义：这样 mock lambda 与真客户端 适配出来的委托都能原样注入，门面自身不引入新的接缝。

#### `AgentClient::AgentClient`（方法）

```cpp
explicit AgentClient(ChatFunction chat) : chat_(std::move(chat))
```

以给定的聊天委托构造门面。显式构造避免把任意 Delegate 误隐式转成门面； 配置走后面的 fluent setter，保持构造参数最小。

- 参数 `chat`：聊天委托（真客户端适配体或 mock lambda）。
#### `AgentClient::AgentClient`（方法）

```cpp
AgentClient(ToolRegistry& registry, ChatFunction chat) : registryPtr_(&registry) , chat_(std::move(chat))
```

使用外部工具注册表构造：适用于"客户端适配时就要把同一份 registry 传给 ChatWithTools"的在线闭环场景，避免门面内部 registry 与请求体 使用的 registry 不是同一个对象。

- 参数 `registry`：外部注册表；调用方负责其生命周期。
- 参数 `chat`：聊天委托。
#### `AgentClient::FromClient`（方法）

```cpp
static AgentClient FromClient(TClient& client)
```

从任意 LLM 客户端构造：只要 TClient 提供 Chat(messages) 方法即可。 适配逻辑交给 ClientAdapter::From，门面不重复绑定代码，也不要求客户端 继承某个基类（鸭子类型），因此第三方客户端无需改动就能接入。

- 参数 `client`：带 Chat(messages) 方法的客户端（须活得比门面久）。
- 返回：已绑定该客户端的门面。
#### `AgentClient::FromToolClient`（方法）

```cpp
static AgentClient FromToolClient(TClient& client, ToolRegistry& registry)
```

从支持 ChatWithTools 的客户端构造**在线工具闭环**门面：与本门面共享 同一份外部 registry，每次 chat 都会把 registry 当前 ToolsJson() 发给模型， 因此构造后继续 Register 的新工具也会立刻生效。

- 参数 `client`：带 ChatWithTools(messages, tools, model) 的客户端。
- 参数 `registry`：工具注册表；须活得比门面久。
- 返回：已绑定客户端与共享 registry 的门面。
#### `AgentClient::System`（方法）

```cpp
AgentClient& System(StringView prompt) noexcept
```

设置系统提示词：直接写进 AgentOptions，使每次 Run 的 AgentLoop 都带上 同一条 system 消息。链式返回 *this，便于一句完成多项配置。

- 参数 `prompt`：系统提示词。
- 返回：*this，支持链式调用。
#### `AgentClient::MaxTurns`（方法）

```cpp
AgentClient& MaxTurns(UInt32 turns) noexcept
```

设置最大对话轮数：透传给 AgentOptions，防止失控的 tool 往返。

- 参数 `turns`：轮数上限。
- 返回：*this，支持链式调用。
#### `AgentClient::TokenLimit`（方法）

```cpp
AgentClient& TokenLimit(Int64 maxTokens) noexcept
```

设置 token 预算上限：0（或负数）表示无限制，符合 TokenBudget 的约定； 门面默认不设限，因此不调用本方法时不会意外截断长对话。

- 参数 `maxTokens`：预算上限；非正数表示无限制。
- 返回：*this，支持链式调用。
#### `AgentClient::StopOnToolError`（方法）

```cpp
AgentClient& StopOnToolError(bool value) noexcept
```

设置工具失败处置策略：透传给 AgentOptions，决定工具失败是立即终止 还是把错误文本回灌给模型自我纠正。

- 参数 `value`：true=失败即停；false=回灌错误文本继续。
- 返回：*this，支持链式调用。
#### `AgentClient::KeepSession`（方法）

```cpp
AgentClient& KeepSession(bool value) noexcept
```

是否把每次 Run 的结果记入会话。默认 true，让多轮对话自动累积历史； 需要"一次一问、互不干扰"的场景可置 false。

- 参数 `value`：是否保留会话。
- 返回：*this，支持链式调用。
#### `AgentClient::UseBuiltinTools`（方法）

```cpp
SizeType UseBuiltinTools()
```

注册全部内置基础工具（calculate / text_stats / json_query / current_time）。 这是"先跑起来"的最短路径：不需要自己写 schema 与 handler。

- 返回：成功注册的工具数量；重名项跳过。
#### `AgentClient::Tools`（方法）

```cpp
ToolRegistry& Tools() noexcept
```

暴露工具注册表：注册 handler 后既供 AgentLoop 执行，也用于生成 ToolsJson 交给请求体。返回引用，便于链式注册。

- 返回：内部工具注册表。
#### `AgentClient::Budget`（方法）

```cpp
TokenBudget& Budget() noexcept
```

暴露预算：Run 之后累计用量已自动记录，这里可读回总数或再调用 Estimate/CanSpend 做精细控制。

- 返回：内部预算对象。
#### `AgentClient::Session`（方法）

```cpp
AgentSession& Session() noexcept
```

暴露会话：可读取跨轮轨迹、导出 JSON 快照或手动 Trim/SetSystemPrompt。

- 返回：内部会话对象。
#### `AgentClient::Metrics`（方法）

```cpp
AgentMetrics& Metrics() noexcept
```

暴露运行指标：每次 Run 的轮数/工具调用/token/耗时都会自动记入， 便于在 UI 或日志里展示"这次跑得怎么样"而不必自己计时。

- 返回：内部指标对象。
#### `AgentClient::LastResult`（方法）

```cpp
const AgentResult& LastResult() const noexcept
```

最近一次 Run 的完整结果（含最终答案、轮数、token 计数、标志位与消息 轨迹）。门面保留它，省得调用方自己保存 Run 的返回值。

- 返回：最近一次的 AgentResult 常量引用。
#### `AgentClient::Run`（方法）

```cpp
AgentResult Run(StringView prompt)
```

运行一次对话。三步：① 用当前 registry_/chat_/options_ 构造 AgentLoop 并 Run；② 把结果的 token 计数记入 budget_（未知计 0）；③ keepSession_ 为真时把消息轨迹逐条 Append 到 session_。对调用方而言，"跑一次"和 "记账 + 留痕"合成一个动作，不会漏做后两步。

- 参数 `prompt`：用户输入文本。
- 返回：本次运行的完整 AgentResult。
#### `AgentClient::Ask`（方法）

```cpp
String Ask(StringView prompt)
```

只要最终答案文本的便捷入口：本质就是 Run(prompt).FinalAnswer。 "问一句、拿答案"这种最常见用法不必再解构 AgentResult。

- 参数 `prompt`：用户输入文本。
- 返回：最终答案文本。
## ASL/Agent/AgentLoop.h

#### `AgentOptions`（类型）

```cpp
struct AgentOptions final {
```

循环配置。之所以把轮数、系统提示、失败策略都放进一个值对象，是为了 让同一个 AgentLoop 实例在不同测试场景里只需换一份配置，而不用改代码。

#### `AgentOptions::MaxTurns`（字段）

```cpp
UInt32 MaxTurns = 8
```

最大对话轮数；到达即终止，避免失控的 tool 往返。

#### `AgentOptions::String`（方法）

```cpp
String SystemPrompt = String("You are a helpful assistant.")
```

系统提示词；为空时不追加 system 消息。

#### `AgentOptions::StopOnToolError`（字段）

```cpp
bool StopOnToolError = false
```

true=工具失败立即终止循环；false=把错误文本当作一条 tool 消息 反馈给模型，让它有机会自我纠正（后者更适合离线多轮测试）。

#### `AgentOptions::ParallelToolExecution`（字段）

```cpp
bool ParallelToolExecution = false
```

同一轮里多个 tool_calls 是否并发执行（false=按序逐个执行，默认）。 开启后每轮的每个调用各起一个线程（std::async），调用通常只有个位数， 线程开销可接受。注意两点约定： 1. 工具处理器必须线程安全——TryExecute 对注册表只读，但 handler 是用户代码，注册表保证不了它的并发安全； 2. StopOnToolError=true 时语义与串行略有差别：并行下**所有**调用 都会执行完毕（副作用都发生），然后按调用顺序检查结果、遇到首个 失败才终止并返回；串行下失败之后的调用根本不会启动。 无论开关与否，tool 消息都严格按调用顺序追加到轨迹——并行的完成 顺序不会打乱协议顺序。

#### `AgentResult`（类型）

```cpp
struct AgentResult final {
```

一次运行的完整产物。Messages 保留全部轨迹不是为了业务展示，而是为了 测试能直接断言 role 序列——这是验证 tool-calling 协议顺序最省事的手段。

#### `AgentResult::FinalAnswer`（字段）

```cpp
String FinalAnswer
```

最终答案（成功/到达上限时取最后一轮 result.Content）。

#### `AgentResult::Turns`（字段）

```cpp
UInt32 Turns
```

实际执行的 chat 轮数。

#### `AgentResult::ToolCallCount`（字段）

```cpp
SizeType ToolCallCount
```

尝试执行的工具调用次数（含失败与抛异常的调用）。

#### `AgentResult::PromptTokens`（字段）

```cpp
Int64 PromptTokens
```

本轮各次 chat 返回的输入 token 累计（未知计 0）。

#### `AgentResult::CompletionTokens`（字段）

```cpp
Int64 CompletionTokens
```

本轮各次 chat 返回的输出 token 累计（未知计 0）。

#### `AgentResult::ReachedMaxTurns`（字段）

```cpp
bool ReachedMaxTurns = false
```

是否因达到 MaxTurns 而终止。

#### `AgentResult::Failed`（字段）

```cpp
bool Failed = false
```

是否异常终止（chat 抛错，或 StopOnToolError 下工具失败）。

#### `AgentResult::Error`（字段）

```cpp
String Error
```

失败原因（来自 std::exception::what() 或工具错误文本）。

#### `AgentResult::Messages`（字段）

```cpp
Collections::List<AiChatMessage> Messages
```

完整对话轨迹（system / user / assistant / tool ...）。 保留它使离线测试能逐条核对，而不是靠 mock 的副作用间接推断。

#### `AgentLoop`（类型）

```cpp
class AgentLoop final {
```

tool-calling 循环驱动器。它是纯编排层：唯一的两个外部依赖分别是注入的 ChatFunction 与传入的 ToolRegistry，因此可以在没有任何网络与真实工具的 情况下完成全部逻辑测试。

#### `AgentLoop::ChatFunction`（别名）

```cpp
using ChatFunction = Delegate<AiChatResult(const Collections::List<AiChatMessage>&)>
```

chat 委托类型。用 Delegate 而非直接持有客户端，是为了让 mock lambda 能原样注入——这是"可离线测试"这一设计目标的核心接缝。

#### `AgentLoop::AgentLoop`（方法）

```cpp
AgentLoop(ToolRegistry& registry, ChatFunction chat, AgentOptions options = {}) : registry_(registry) , chat_(std::move(chat)) , options_(std::move(options))
```

构造循环。registry 与 chat 都由调用方提供，本类不拥有、也不创建它们。

- 参数 `registry`：工具注册表（调用方负责注册 handler）。
- 参数 `chat`：聊天委托，可注入真客户端或 mock lambda。
- 参数 `options`：循环配置。
#### `AgentLoop::Run`（方法）

```cpp
AgentResult Run(const String& userPrompt)
```

执行 tool-calling 循环。算法： 1. messages = [system?, user]； 2. 每轮 chat(messages)，Turns++，先追加 assistant 消息； 3. 解析 result.Raw 的 tool_calls： - 有调用：逐个 TryExecute（ParallelToolExecution=true 且多于 一个调用时并发执行），tool 消息仍按调用顺序追加，继续下一轮； - 无调用：FinalAnswer = result.Content，成功返回； 4. Turns >= MaxTurns 时置 ReachedMaxTurns 并返回最后内容； 5. chat 抛异常 → Failed=true、Error=e.what()； 6. StopOnToolError 下工具失败 → Failed=true 返回。 整个函数不发网络请求：ChatFunction 由调用方注入。

- 参数 `userPrompt`：用户输入文本。
- 返回：包含答案与完整轨迹的 AgentResult。
## ASL/Agent/AgentMetrics.h

#### `AgentRunRecord`（类型）

```cpp
struct AgentRunRecord final {
```

一次运行的精简指标记录。只保留可聚合的数值字段，不含消息轨迹与错误文本， 因此拷贝廉价，适合长期累积与只读展示。

#### `AgentRunRecord::Turns`（字段）

```cpp
UInt32 Turns
```

实际执行的 chat 轮数。

#### `AgentRunRecord::ToolCalls`（字段）

```cpp
SizeType ToolCalls
```

尝试执行的工具调用次数（含失败与抛异常的调用）。

#### `AgentRunRecord::PromptTokens`（字段）

```cpp
Int64 PromptTokens
```

输入 token 数（未知计 0）。

#### `AgentRunRecord::CompletionTokens`（字段）

```cpp
Int64 CompletionTokens
```

输出 token 数（未知计 0）。

#### `AgentRunRecord::DurationMs`（字段）

```cpp
Int64 DurationMs
```

运行时长（毫秒，由调用方传入，本模块不取时钟）。

#### `AgentRunRecord::Failed`（字段）

```cpp
bool Failed = false
```

是否异常终止。

#### `AgentRunRecord::ReachedMaxTurns`（字段）

```cpp
bool ReachedMaxTurns = false
```

是否因达到最大轮数而终止。

#### `AgentRunRecord::TotalTokens`（方法）

```cpp
Int64 TotalTokens() const noexcept
```

本次运行的总 token 数（输入 + 输出）。

- 返回：输入与输出 token 之和。
#### `AgentMetrics`（类型）

```cpp
class AgentMetrics final {
```

跨运行的纯数据聚合器。Record 写入，各 Total / Average 读取，Runs() 暴露只读轨迹。 所有合计值在 Record 时增量维护，Reset 归零后对象可继续使用。

#### `AgentMetrics::Record`（方法）

```cpp
void Record(const AgentResult& result, Int64 durationMs)
```

从一次 AgentResult 搬运字段生成记录；负的 token 计 0，其余字段原样搬运。

- 参数 `result`：一次运行的完整结果。
- 参数 `durationMs`：运行时长（毫秒，由调用方传入）。
#### `AgentMetrics::Record`（方法）

```cpp
void Record(const AgentRunRecord& record)
```

直接追加一条现成的运行记录，字段按原样保存并计入聚合。

- 参数 `record`：待追加的运行记录。
#### `AgentMetrics::RunCount`（方法）

```cpp
SizeType RunCount() const noexcept
```

已记录的运行次数。

- 返回：运行记录条数。
#### `AgentMetrics::TotalPromptTokens`（方法）

```cpp
Int64 TotalPromptTokens() const noexcept
```

累计输入 token 数。

- 返回：所有运行的输入 token 之和。
#### `AgentMetrics::TotalCompletionTokens`（方法）

```cpp
Int64 TotalCompletionTokens() const noexcept
```

累计输出 token 数。

- 返回：所有运行的输出 token 之和。
#### `AgentMetrics::TotalTokens`（方法）

```cpp
Int64 TotalTokens() const noexcept
```

累计总 token 数（输入 + 输出）。

- 返回：所有运行的输入与输出 token 之和。
#### `AgentMetrics::TotalDurationMs`（方法）

```cpp
Int64 TotalDurationMs() const noexcept
```

累计运行时长（毫秒）。

- 返回：所有运行的时长之和。
#### `AgentMetrics::FailedRuns`（方法）

```cpp
SizeType FailedRuns() const noexcept
```

失败运行次数（Failed 为 true 的记录数）。

- 返回：失败运行次数。
#### `AgentMetrics::MaxTurnRuns`（方法）

```cpp
SizeType MaxTurnRuns() const noexcept
```

到达最大轮数的运行次数（ReachedMaxTurns 为 true 的记录数）。

- 返回：到达最大轮数的运行次数。
#### `AgentMetrics::AverageTurns`（方法）

```cpp
double AverageTurns() const noexcept
```

平均轮数；无运行时返回 0。

- 返回：每次运行的平均轮数。
#### `AgentMetrics::AverageDurationMs`（方法）

```cpp
double AverageDurationMs() const noexcept
```

平均运行时长（毫秒）；无运行时返回 0。

- 返回：每次运行的平均时长。
#### `AgentMetrics::AverageToolCalls`（方法）

```cpp
double AverageToolCalls() const noexcept
```

平均工具调用次数；无运行时返回 0。

- 返回：每次运行的平均工具调用次数。
#### `AgentMetrics::LastRun`（方法）

```cpp
const AgentRunRecord& LastRun() const noexcept
```

最后一条运行记录；无运行时返回一个全 0 的静态记录（保证引用始终有效）。

- 返回：最后一条记录的常量引用。
#### `AgentMetrics::Runs`（方法）

```cpp
const Collections::List<AgentRunRecord>& Runs() const noexcept
```

全部运行记录的只读视图，不做额外拷贝。

- 返回：记录列表的常量引用。
#### `AgentMetrics::Reset`（方法）

```cpp
void Reset() noexcept
```

清空全部记录与合计值；对象随后可继续 Record。

## ASL/Agent/AgentSession.h

#### `AgentSession`（类型）

```cpp
class AgentSession final {
```

会话状态：跨轮保留历史、按上限裁剪、JSON 快照/恢复。 不持有任何外部资源，拷贝即得到独立的会话副本。

#### `AgentSession::AgentSession`（方法）

```cpp
AgentSession() noexcept
```

构造空会话（Messages 为空，SystemPrompt 为空）。

#### `AgentSession::AgentSession`（方法）

```cpp
explicit AgentSession(StringView systemPrompt)
```

构造带系统提示的会话（插入一条 role=system 的消息）。

- 参数 `systemPrompt`：系统提示词。
#### `AgentSession::SetSystemPrompt`（方法）

```cpp
void SetSystemPrompt(StringView prompt)
```

设置系统提示：更新首条 system 消息的 Content；不存在则插入为第一条。 已有 system 消息时消息条数不变，也不会重复制造系统消息。

- 参数 `prompt`：新的系统提示词。
#### `AgentSession::SystemPrompt`（方法）

```cpp
String SystemPrompt() const noexcept
```

取系统提示（首条 system 消息的 Content）；没有则返回空串。

- 返回：系统提示词。
#### `AgentSession::Append`（方法）

```cpp
void Append(const AiChatMessage& message)
```

追加一条完整消息（保留 ToolCallId / ToolCalls）。

- 参数 `message`：待追加的消息。
#### `AgentSession::Append`（方法）

```cpp
void Append(StringView role, StringView content)
```

按角色与内容追加一条消息（ToolCallId 为空）。

- 参数 `role`：角色文本。
- 参数 `content`：内容文本。
#### `AgentSession::Messages`（方法）

```cpp
const Collections::List<AiChatMessage>& Messages() const noexcept
```

当前完整消息轨迹（含 system 消息）的只读引用。

- 返回：消息列表。
#### `AgentSession::Count`（方法）

```cpp
SizeType Count() const noexcept
```

当前消息条数（含 system 消息）。

- 返回：条数。
#### `AgentSession::Trim`（方法）

```cpp
void Trim(SizeType maxMessages)
```

裁剪历史：保留 system 消息 + 最近 maxMessages 条非 system 消息。 maxMessages=0 时只剩 system（没有 system 时则清空）。其余更早的消息 按原顺序丢弃；保留下来的消息顺序不变。额外的 system 消息（如果有） 不参与"最近 maxMessages"计数，也不被保留，确保至多一条 system。

- 参数 `maxMessages`：保留的非 system 消息上限。
#### `AgentSession::ToJson`（方法）

```cpp
Serialization::JsonValue ToJson() const
```

生成快照：{"system":"...","messages":[{"role":...,"content":..., "tool_call_id":...}]}。messages 数组是完整轨迹（含 system 消息）， system 字段是同一提示词的可读副本。ToolCalls 刻意不序列化——它属于 assistant 携带的协议旁路数据，会话快照只需可回放的文本轨迹与 tool_call_id；恢复后 ToolCalls 为空 JsonValue（null）。

- 返回：快照 JSON（对象）。
#### `AgentSession::TryFromJson`（方法）

```cpp
static bool TryFromJson(const Serialization::JsonValue& json, AgentSession& result)
```

从快照恢复。严格校验：json 必须是对象，必须含 messages 数组，且每条 消息必须是含字符串 role 与字符串 content 的对象（tool_call_id 可选， 出现时须为字符串）。任何校验失败都返回 false 且不触碰 result； system 字段不单独解析，SystemPrompt() 由恢复出的 system 消息派生。

- 参数 `json`：快照 JSON。
- 参数 `result`：恢复目标；仅成功时被写入。
- 返回：成功为 true，否则为 false。
#### `AgentSession::Clear`（方法）

```cpp
void Clear() noexcept
```

清空会话（消息数归零，SystemPrompt 随之为空）。

## ASL/Agent/AiClients.h

#### `ASL::Net::Uri`（别名）

```cpp
using ASL::Net::Uri; // 迁到 ASL::Agent 后不再自动继承 ASL::Net 的名字查找 struct AiChatMessage
```

别名 `ASL::Net::Uri`：等价于声明中的目标类型。

#### `Role`（字段）

```cpp
String Role
```

角色（system / user / assistant）。

#### `Content`（字段）

```cpp
String Content
```

内容文本。

#### `ToolCallId`（字段）

```cpp
String ToolCallId
```

tool 角色消息对应的 tool_call_id（发给 OpenAI 兼容 API 时使用）。

#### `ToolCalls`（字段）

```cpp
Serialization::JsonValue ToolCalls
```

assistant 角色消息携带的 tool_calls 数组（可选，默认 null）。

#### `AiChatResult`（类型）

```cpp
struct AiChatResult {
```

统一的聊天回复。

#### `AiChatResult::Content`（字段）

```cpp
String Content
```

助手回复文本。

#### `AiChatResult::Model`（字段）

```cpp
String Model
```

模型标识（响应中的 model 字段）。

#### `AiChatResult::FinishReason`（字段）

```cpp
String FinishReason
```

完成原因（finish_reason / stop_reason 等；原样保留）。

#### `AiChatResult::PromptTokens`（字段）

```cpp
Int64 PromptTokens = -1
```

输入 token 计数（API 未提供时为 -1）。

#### `AiChatResult::CompletionTokens`（字段）

```cpp
Int64 CompletionTokens = -1
```

输出 token 计数（API 未提供时为 -1）。

#### `AiChatResult::Raw`（字段）

```cpp
Serialization::JsonValue Raw
```

原始响应 JSON（完整保留以便上层自行解析）。

#### `AiRequestException`（类型）

```cpp
class AiRequestException final : public Runtime::Exception {
```

AI 请求异常（非 2xx 响应）。

#### `AiRequestException::AiRequestException`（方法）

```cpp
explicit AiRequestException(const String& message) : Runtime::Exception(message)
```

提供 `AiRequestException` 相关的功能；具体语义见实现。

- 参数 `message`：错误描述（含状态码与响应正文）。
#### `ResponseBodyText`（方法）

```cpp
String ResponseBodyText(const HttpResponseMessage& response)
```

读响应正文为文本（前向声明）。

- 参数 `response`：HTTP 响应。
- 返回：正文文本。
#### `BuildOpenAiBody`（方法）

```cpp
inline Serialization::JsonValue BuildOpenAiBody( const Collections::List<AiChatMessage>& messages, const String& model, const Serialization::JsonValue& tools, bool stream, Int32 maxTokens, double temperature)
```

构造 OpenAI 兼容 chat/completions 请求体。

- 说明：Chat 与 ChatWithTools 共用同一份消息序列化，避免两处漂移： tool 消息必须带 tool_call_id，带 tool_calls 的 assistant 消息必须原样回传， 否则真实 API 会拒绝多轮工具调用。
#### `ParseOpenAiShape`（方法）

```cpp
inline AiChatResult ParseOpenAiShape(const HttpResponseMessage& response)
```

把 HttpResponseMessage 转成 AiChatResult，并抽取 OpenAI 兼容形状（choices[0].message.content + usage）。

- 参数 `response`：HTTP 响应。
- 返回：统一回复。
#### `ResponseBodyText`（方法）

```cpp
inline String ResponseBodyText(const HttpResponseMessage& response)
```

读响应正文为文本。

- 参数 `response`：HTTP 响应。
- 返回：正文文本。
#### `EnsureSuccess`（方法）

```cpp
inline void EnsureSuccess(const HttpResponseMessage& response)
```

校验 2xx；非 2xx 抛 AiRequestException。

- 参数 `response`：HTTP 响应。
#### `OpenAiClient`（类型）

```cpp
class OpenAiClient final {
```

OpenAI Chat Completions 客户端。

#### `OpenAiClient::ApiKey`（字段）

```cpp
String ApiKey
```

API 密钥（Bearer 头）。

#### `OpenAiClient::String`（方法）

```cpp
String Model = String("gpt-4o-mini")
```

默认模型（每次调用可覆盖）。

#### `OpenAiClient::String`（方法）

```cpp
String BaseUrl = String("https://api.openai.com/v1")
```

API 基址（默认官方；测试指向环回假服务器）。

#### `OpenAiClient::MaxTokens`（字段）

```cpp
Int32 MaxTokens
```

max_tokens（0 = 不发送）。

#### `OpenAiClient::quiet_NaN`（方法）

```cpp
double Temperature = std::numeric_limits<double>::quiet_NaN()
```

温度（NaN = 不发送）。

#### `OpenAiClient::Client`（字段）

```cpp
HttpClient Client
```

底层 HTTP 客户端（可配置超时/代理）。

#### `OpenAiClient::Chat`（方法）

```cpp
AiChatResult Chat(const Collections::List<AiChatMessage>& messages)
```

对话补全。

- 参数 `messages`：消息列表。
- 返回：统一回复。
#### `OpenAiClient::Chat`（方法）

```cpp
AiChatResult Chat(const Collections::List<AiChatMessage>& messages, const String& model)
```

对话补全（显式模型）。

- 参数 `messages`：消息列表。
- 参数 `model`：模型标识。
- 返回：统一回复。
#### `OpenAiClient::ChatWithTools`（方法）

```cpp
AiChatResult ChatWithTools(const Collections::List<AiChatMessage>& messages, const Serialization::JsonValue& tools, const String& model = String())
```

带工具定义的对话补全（OpenAI function calling）。

- 参数 `messages`：消息列表（含 assistant tool_calls / tool 结果）。
- 参数 `tools`：ToolRegistry::ToolsJson() 或 ToolSchema::ToolsArray 的结果。
- 参数 `model`：模型标识（空 = 用默认模型）。
- 返回：统一回复；tool_calls 保留在 Raw 中供 ToolRegistry::ParseToolCalls 解析。
#### `OpenAiClient::ChatStream`（方法）

```cpp
AiChatResult ChatStream(const Collections::List<AiChatMessage>& messages, const std::function<void(const String&)>& onDelta, const String& model = String())
```

流式对话补全（SSE，stream=true）。

- 参数 `messages`：消息列表。
- 参数 `onDelta`：增量回调：每解析出一个内容片段调用一次（实时送达，不等流结束）。
- 参数 `model`：模型标识（空 = 用默认模型）。
- 返回：拼接后的统一回复（Content 为全量文本；token 计数通常缺省）。
- 说明：协议：响应是 text/event-stream，每帧 data 为 choices[0].delta 的 JSON（见 SseParser::ParseOpenAiStreamDelta），data == "[DONE]" 结束。 传输层用 HttpClient::SendStreaming 逐段消费——回调在传输过程中 就会陆续触发。非 2xx 时错误正文（通常是 JSON）不进 SSE 解析， 直接抛 AiRequestException。原始字节在内存里保留 ≤1 MiB 用于 错误诊断与回放，超出只影响诊断不影响流式回调。
#### `GrokClient`（类型）

```cpp
class GrokClient final {
```

Grok 客户端（x.ai 的 OpenAI 兼容协议）。

#### `GrokClient::ApiKey`（字段）

```cpp
String ApiKey
```

API 密钥。

#### `GrokClient::String`（方法）

```cpp
String Model = String("grok-3-mini")
```

默认模型。

#### `GrokClient::String`（方法）

```cpp
String BaseUrl = String("https://api.x.ai/v1")
```

API 基址。

#### `GrokClient::MaxTokens`（字段）

```cpp
Int32 MaxTokens
```

max_tokens。

#### `GrokClient::quiet_NaN`（方法）

```cpp
double Temperature = std::numeric_limits<double>::quiet_NaN()
```

温度。

#### `GrokClient::Client`（字段）

```cpp
HttpClient Client
```

底层 HTTP 客户端。

#### `GrokClient::Chat`（方法）

```cpp
AiChatResult Chat(const Collections::List<AiChatMessage>& messages)
```

对话补全。

- 参数 `messages`：消息列表。
- 返回：统一回复。
#### `GrokClient::ChatWithTools`（方法）

```cpp
AiChatResult ChatWithTools(const Collections::List<AiChatMessage>& messages, const Serialization::JsonValue& tools, const String& model = String())
```

带工具定义的对话补全（x.ai 与 OpenAI 协议兼容）。

- 参数 `messages`：消息列表。
- 参数 `tools`：工具定义数组。
- 参数 `model`：模型标识（空 = 用默认模型）。
- 返回：统一回复。
#### `AnthropicClient`（类型）

```cpp
class AnthropicClient final {
```

Anthropic Messages 客户端。

#### `AnthropicClient::ApiKey`（字段）

```cpp
String ApiKey
```

API 密钥（x-api-key 头）。

#### `AnthropicClient::String`（方法）

```cpp
String Model = String("claude-sonnet-4-5")
```

默认模型。

#### `AnthropicClient::String`（方法）

```cpp
String BaseUrl = String("https://api.anthropic.com/v1")
```

API 基址。

#### `AnthropicClient::String`（方法）

```cpp
String Version = String("2023-06-01")
```

协议版本头。

#### `AnthropicClient::MaxTokens`（字段）

```cpp
Int32 MaxTokens = 1024
```

max_tokens（Anthropic 必填；默认 1024）。

#### `AnthropicClient::quiet_NaN`（方法）

```cpp
double Temperature = std::numeric_limits<double>::quiet_NaN()
```

温度。

#### `AnthropicClient::SystemPrompt`（字段）

```cpp
String SystemPrompt
```

system 提示（可选）。

#### `AnthropicClient::Client`（字段）

```cpp
HttpClient Client
```

底层 HTTP 客户端。

#### `AnthropicClient::pendingToolCalls_`（字段）

```cpp
Collections::List<ToolCall> pendingToolCalls_
```

待回传的 tool_use 调用（id/name/args）：ChatWithTools 返回时填充， 序列化轨迹时按 FIFO 消费——用于把 assistant 的 tool_use 块与 tool 消息的 tool_result 块精确配对。

#### `AnthropicClient::Chat`（方法）

```cpp
AiChatResult Chat(const Collections::List<AiChatMessage>& messages)
```

对话补全（messages 只含 user/assistant；system 单独传）。

- 参数 `messages`：消息列表。
- 返回：统一回复。
#### `AnthropicClient::ChatWithTools`（方法）

```cpp
AiChatResult ChatWithTools(const Collections::List<AiChatMessage>& messages, const Serialization::JsonValue& tools, const String& model = String())
```

工具调用对话（Anthropic Messages 协议）。tools 为 ToolRegistry::ToolsJsonAnthropic() 的结果（{"name","description", "input_schema"} 数组）。

- 参数 `messages`：消息轨迹（AgentLoop 的 user/assistant/tool 序列）。
- 参数 `tools`：Anthropic 形状的工具定义数组。
- 参数 `model`：模型标识（空 = 用默认模型）。
- 返回：统一回复。**Raw 已归一化为 OpenAI 形状**： content 里的 tool_use 块合成为 choices[0].message.tool_calls （arguments 是 JSON 文本），text 块拼成 message.content； AgentLoop::Run 因此无需任何改动即可驱动 Anthropic 工具循环。
- 说明：协议适配要点（第 73 轮）：Anthropic 的 tool 结果以 user 消息里 type=="tool_result" 块回传（OpenAI 是独立的 role=="tool" 消息）； AgentLoop 的轨迹只有文本内容，未保留 tool_use id，因此本轮把 tool 结果作为带前缀的纯文本 user 消息回传（"Tool <name> result: ..."） ——单轮工具调用可正常闭环；需要精确 tool_result 块的多轮嵌套调用 是已登记的后续工作。
#### `GeminiClient`（类型）

```cpp
class GeminiClient final {
```

Gemini 客户端（generateContent，key 查询参数鉴权）。

#### `GeminiClient::ApiKey`（字段）

```cpp
String ApiKey
```

API 密钥（key 查询参数）。

#### `GeminiClient::String`（方法）

```cpp
String Model = String("gemini-2.0-flash")
```

默认模型。

#### `GeminiClient::String`（方法）

```cpp
String BaseUrl = String("https://generativelanguage.googleapis.com/v1beta")
```

API 基址。

#### `GeminiClient::quiet_NaN`（方法）

```cpp
double Temperature = std::numeric_limits<double>::quiet_NaN()
```

温度。

#### `GeminiClient::SystemInstruction`（字段）

```cpp
String SystemInstruction
```

system 指令（可选）。

#### `GeminiClient::Client`（字段）

```cpp
HttpClient Client
```

底层 HTTP 客户端。

#### `GeminiClient::pendingFunctionCalls_`（字段）

```cpp
Collections::List<ToolCall> pendingFunctionCalls_
```

待回传的 functionCall 调用（name/args）：ChatWithTools 返回时填充， 序列化轨迹时按 FIFO 消费——用于把 model 消息的 functionCall 块与 tool 消息的 functionResponse 块精确配对。

#### `GeminiClient::Chat`（方法）

```cpp
AiChatResult Chat(const Collections::List<AiChatMessage>& messages)
```

对话补全。

- 参数 `messages`：消息列表（role: user/model）。
- 返回：统一回复。
#### `GeminiClient::ChatWithTools`（方法）

```cpp
AiChatResult ChatWithTools(const Collections::List<AiChatMessage>& messages, const Serialization::JsonValue& tools, const String& model = String())
```

工具调用对话（Gemini generateContent 协议）。tools 为 ToolRegistry::ToolsJsonGemini() 的结果。

- 参数 `messages`：消息轨迹（AgentLoop 的 user/assistant/tool 序列）。
- 参数 `tools`：Gemini 形状的工具定义数组。
- 参数 `model`：模型标识（空 = 用默认模型）。
- 返回：统一回复。**Raw 已归一化为 OpenAI 形状**： candidates[0].content.parts 里的 functionCall 合成为 choices[0].message.tool_calls；text part 拼成 message.content； AgentLoop::Run 零改动即可驱动 Gemini 工具循环。
- 说明：协议适配要点（第 74 轮）：Gemini 的 tool 结果以 user 消息里 functionResponse 块回传（OpenAI 是独立的 role=="tool" 消息）； functionResponse 需要 name，但 AgentLoop 轨迹只有结果文本——本轮 把 tool 结果作为带工具名前缀的纯文本 user 消息回传（"Tool result for <name>: ..."），name 从轨迹里该消息之前的 assistant functionCall 中恢复。需要精确 functionResponse 块的多轮嵌套是 已登记的后续工作。
## ASL/Agent/BuiltinTools.h

#### `BuiltinTools`（类型）

```cpp
class BuiltinTools final {
```

内置工具集合：只向 ToolRegistry 注册定义与处理器，自身不持有状态， 因此可以安全地被多处、多次调用（重复注册由 ToolRegistry 拒绝）。

#### `BuiltinTools::RegisterAll`（方法）

```cpp
static SizeType RegisterAll(ToolRegistry& registry)
```

注册全部 6 个纯本地工具（不含 file_read）。

- 参数 `registry`：目标注册表。
- 返回：本次成功注册的数量；已存在的同名工具被跳过，不计入。
#### `BuiltinTools::RegisterAll`（方法）

```cpp
static SizeType RegisterAll(ToolRegistry& registry, StringView fileRoot, SizeType maxReadBytes = 64 * 1024)
```

注册全部 7 个工具（含 file_read，需给定基准目录）。

- 参数 `registry`：目标注册表。
- 参数 `fileRoot`：file_read 的基准目录：相对路径相对它解析，且绝对路径必须落在它 之内（经 ToolSandbox::ResolvePath 边界判定）。
- 参数 `maxReadBytes`：file_read 单次读取的字节上限（0 = 一个字节也不读，fail-closed）。
- 返回：本次成功注册的数量。
#### `BuiltinTools::RegisterCalculator`（方法）

```cpp
static bool RegisterCalculator(ToolRegistry& registry)
```

注册 "calculate"：对算术表达式求值并返回十进制结果文本。

- 参数 `registry`：目标注册表。
- 返回：注册成功返回 true；同名工具已存在返回 false（不覆盖原处理器）。
#### `BuiltinTools::RegisterTextStats`（方法）

```cpp
static bool RegisterTextStats(ToolRegistry& registry)
```

注册 "text_stats"：统计字符数、词数与行数。

- 参数 `registry`：目标注册表。
- 返回：注册成功返回 true；同名工具已存在返回 false（不覆盖原处理器）。
#### `BuiltinTools::RegisterJsonQuery`（方法）

```cpp
static bool RegisterJsonQuery(ToolRegistry& registry)
```

注册 "json_query"：按 RFC 6901 JSON Pointer 子集取值。

- 参数 `registry`：目标注册表。
- 返回：注册成功返回 true；同名工具已存在返回 false（不覆盖原处理器）。
#### `BuiltinTools::RegisterCurrentTime`（方法）

```cpp
static bool RegisterCurrentTime(ToolRegistry& registry)
```

注册 "current_time"：返回本地时间文本。

- 参数 `registry`：目标注册表。
- 返回：注册成功返回 true；同名工具已存在返回 false（不覆盖原处理器）。
#### `BuiltinTools::RegisterRegexMatch`（方法）

```cpp
static bool RegisterRegexMatch(ToolRegistry& registry)
```

注册 "regex_match"：在文本中查找正则表达式的全部匹配。

- 参数 `registry`：目标注册表。
- 返回：注册成功返回 true；同名工具已存在返回 false（不覆盖原处理器）。
- 说明：返回紧凑 JSON 数组，每项 {"match":"...","index":N,"groups":["..."]}； groups 只在模式含有捕获组时输出。max_matches 钳制防灾难性回溯把 输出撑爆。pattern 非法返回 "error: invalid pattern"。
#### `BuiltinTools::RegisterUnitConvert`（方法）

```cpp
static bool RegisterUnitConvert(ToolRegistry& registry)
```

注册 "unit_convert"：长度 / 质量 / 温度 / 数据量的单位换算。

- 参数 `registry`：目标注册表。
- 返回：注册成功返回 true；同名工具已存在返回 false（不覆盖原处理器）。
- 说明：换算因子取官方定义（英寸 2.54 cm、磅 0.45359237 kg 等均为精确值）； 温度用公式换算而非乘法因子。未知单位返回 "error: unknown unit"。
#### `BuiltinTools::RegisterFileRead`（方法）

```cpp
static bool RegisterFileRead(ToolRegistry& registry, StringView fileRoot, SizeType maxReadBytes = 64 * 1024)
```

注册 "file_read"：读取基准目录内文本文件（带字节上限）。

- 参数 `registry`：目标注册表。
- 参数 `fileRoot`：基准目录：相对路径相对它解析，绝对路径必须落在它之内。
- 参数 `maxReadBytes`：单次读取字节上限（0 = 一个字节也不读，fail-closed）。
- 返回：注册成功返回 true；同名工具已存在返回 false。
- 说明：与 SystemTools::RegisterReadFile 同一套沙箱边界判定（ResolvePath）， 但作为内置工具按需注册——基准目录由宿主在注册时固定，运行期不可变。 超过上限在末尾追加 "\n[truncated]"；二进制读取后按文本原样返回。
## ASL/Agent/ClientAdapter.h

#### `ClientAdapter`（类型）

```cpp
class ClientAdapter final {
```

把带 Chat 方法的 AI 客户端转换成 AgentLoop::ChatFunction 的无状态适配器。 所有方法都是静态的；适配器本身不持有任何客户端状态。

#### `ClientAdapter::From`（方法）

```cpp
static AgentLoop::ChatFunction From(TClient& client) requires requires(TClient& candidate, const Collections::List<AiChatMessage>& messages) { { candidate.Chat(messages) } -> std::convertible_to<AiChatResult>; }
```

从任意提供 Chat(const List<AiChatMessage>&) 的客户端生成 ChatFunction。 返回类型必须是 AiChatResult（或可隐式转换为它），否则 requires 约束不满足， 会在编译期给出“没有匹配的 From”这一清楚错误。

- 参数 `client`：客户端实例；按引用捕获，调用方负责保持其存活，适配器不拥有客户端。
- 类型参数 `TClient`：客户端类型；须具有单参数 Chat 成员。
- 返回：调用 client.Chat(messages) 的 ChatFunction。
#### `ClientAdapter::From`（方法）

```cpp
static AgentLoop::ChatFunction From(TClient& client, const String& model) requires requires(TClient& candidate, const Collections::List<AiChatMessage>& messages, const String& candidateModel) { { candidate.Chat(messages, candidateModel) } -> std::convertible_to<AiChatResult>; }
```

从任意提供 Chat(const List<AiChatMessage>&, const String&) 的客户端生成 ChatFunction，并在每次调用时传入显式模型标识。

- 参数 `client`：客户端实例；按引用捕获，调用方负责保持其存活，适配器不拥有客户端。
- 参数 `model`：模型标识；按值捕获到委托中，避免临时字符串造成悬空引用。
- 类型参数 `TClient`：客户端类型；须具有带模型参数的 Chat 成员。
- 返回：调用 client.Chat(messages, model) 的 ChatFunction。
#### `ClientAdapter::FromToolClient`（方法）

```cpp
static AgentLoop::ChatFunction FromToolClient( TClient& client, ToolRegistry& registry, const String& model = String()) requires requires(TClient& candidate, const Collections::List<AiChatMessage>& messages, const Serialization::JsonValue& tools, const String& candidateModel) { { candidate.ChatWi...
```

从支持 ChatWithTools 的客户端生成 ChatFunction：每次调用时把 registry 当前的 ToolsJson() 一并发给模型，形成真正的在线工具闭环。

- 参数 `client`：客户端实例；调用方负责其生命周期。
- 参数 `registry`：工具注册表；调用方负责其生命周期。
- 参数 `model`：模型标识；空表示用客户端默认模型。
- 类型参数 `TClient`：须具有 ChatWithTools(messages, tools, model) 成员。
- 返回：调用 client.ChatWithTools(messages, registry.ToolsJson(), model) 的委托。
- 说明：registry 与 client 都按引用捕获：这样在 AgentClient 构造之后继续 Register 新工具，下一轮请求会立刻带上，不需要重建适配器。
## ASL/Agent/JsonSchemaValidator.h

#### `JsonSchemaValidator`（类型）

```cpp
class JsonSchemaValidator final {
```

工具调用参数的 JSON Schema 子集校验器（纯静态、header-only）。

- 说明：宽松策略：schema.properties 未声明的额外键允许通过，不产生错误；只校验显式声明的属性、 required、enum 与 items。校验在首个错误处立即返回，Error 只保留该错误信息。
#### `JsonSchemaValidator::ValidationResult`（类型）

```cpp
struct ValidationResult final {
```

一次校验的结果。

#### `JsonSchemaValidator::ValidationResult::Valid`（字段）

```cpp
bool Valid = false
```

是否通过校验；默认失败。

#### `JsonSchemaValidator::ValidationResult::Error`（字段）

```cpp
String Error
```

首个错误信息；校验通过时为空串。

#### `JsonSchemaValidator::Validate`（方法）

```cpp
static ValidationResult Validate( const Serialization::JsonValue& schema, const Serialization::JsonValue& value)
```

按 schema 校验 value。schema 必须是 JSON 对象且含非空字符串 type； 依次检查 type / enum / required / properties / items，递归校验子 schema。

- 参数 `schema`：ToolSchema::Object(...) 或 function.parameters 的结果。
- 参数 `value`：待校验的工具调用参数。
- 返回：校验结果；首个失败原因写入 Error，成功时 Error 为空。
#### `JsonSchemaValidator::IsType`（方法）

```cpp
static bool IsType(const Serialization::JsonValue& value, StringView typeName) noexcept
```

判断 value 是否匹配给定的 JSON Schema 类型名。

- 参数 `value`：待判断的 JSON 值。
- 参数 `typeName`：string / integer / number / boolean / array / object。
- 返回：匹配返回 true；未知类型名返回 false。
- 说明：integer 要求值为数字且以整数位型保存（拒绝浮点，例如 JsonValue(1.5)）； number 同时接受整数与浮点。
## ASL/Agent/PromptBuilder.h

#### `PromptBuilder`（类型）

```cpp
class PromptBuilder final {
```

提示词模板与聊天消息的构造辅助（全静态、无状态）。

#### `PromptBuilder::Render`（方法）

```cpp
static String Render(StringView templateText, const Collections::List<std::pair<String, String>>& variables)
```

模板变量替换：把 `{{name}}` 形态的占位符替换为同名变量的值。 支持同一变量多次出现；变量名不含 '}'；未知变量保留 `{{...}}` 原样。

- 参数 `templateText`：模板文本。
- 参数 `variables`：变量名到值的映射。
- 返回：替换后的文本。
#### `PromptBuilder::Build`（方法）

```cpp
static Collections::List<AiChatMessage> Build(StringView systemPrompt, StringView userPrompt)
```

构造 [system, user] 两条消息；system 为空时省略该条，仅返回 user 一条。

- 参数 `systemPrompt`：系统提示词（可为空）。
- 参数 `userPrompt`：用户提示词。
- 返回：消息列表。
#### `PromptBuilder::Append`（方法）

```cpp
static void Append(Collections::List<AiChatMessage>& messages, StringView role, StringView content)
```

在已有消息列表末尾追加一条消息（role 允许任意字符串）。

- 参数 `messages`：目标消息列表。
- 参数 `role`：角色（system / user / assistant / tool 等）。
- 参数 `content`：消息内容。
#### `PromptBuilder::ToTranscript`（方法）

```cpp
static String ToTranscript(const Collections::List<AiChatMessage>& messages)
```

把对话拼成单个可读文本，每行形如 "role: content\n"。

- 参数 `messages`：消息列表。
- 返回：可读文本。
#### `PromptBuilder::Truncate`（方法）

```cpp
static String Truncate(StringView text, SizeType maxChars)
```

截断过长文本（按字符数），尾部追加 "..."。maxChars 为 0 时返回空串； 文本长度不超过 maxChars 时原样返回。

- 参数 `text`：源文本。
- 参数 `maxChars`：保留的最大字符数。
- 返回：截断后的文本。
## ASL/Agent/RequestBuilder.h

#### `RequestBuilder`（类型）

```cpp
class RequestBuilder final {
```

把消息与工具定义序列化成 OpenAI 兼容请求体的构造器（全静态、无状态）。

#### `RequestBuilder::Options`（类型）

```cpp
struct Options final {
```

请求体可选项。

#### `RequestBuilder::Options::Model`（字段）

```cpp
String Model
```

模型标识。

#### `RequestBuilder::Options::Temperature`（字段）

```cpp
Float64 Temperature
```

采样温度。

#### `RequestBuilder::Options::MaxTokens`（字段）

```cpp
UInt32 MaxTokens
```

最大生成 token 数；0 表示不写 max_tokens。

#### `RequestBuilder::Options::Stream`（字段）

```cpp
bool Stream
```

是否流式返回；该字段恒写入请求体。

#### `RequestBuilder::Options::ToolChoice`（字段）

```cpp
String ToolChoice
```

工具选择策略：auto / none / required 字符串，或形如 `{"type":"function","function":{...}}` 的 JSON 对象字符串。

#### `RequestBuilder::Options::Options`（方法）

```cpp
Options() : Model(String("gpt-4o-mini")) , Temperature(0.7) , MaxTokens(0) , Stream(false) , ToolChoice(String("auto"))
```

以默认值构造选项。

#### `RequestBuilder::Build`（方法）

```cpp
static Serialization::JsonValue Build( const Collections::List<AiChatMessage>& messages, const Serialization::JsonValue& tools, const Options& options = {})
```

构造带工具定义的请求体。tools 为数组且非空时才写 tools 与 tool_choice。

- 参数 `messages`：消息列表。
- 参数 `tools`：工具定义数组（ToolRegistry::ToolsJson() 的结果）。
- 参数 `options`：请求选项。
- 返回：请求体 JSON 对象。
#### `RequestBuilder::Build`（方法）

```cpp
static Serialization::JsonValue Build( const Collections::List<AiChatMessage>& messages, const Options& options = {})
```

构造不含 tools / tool_choice 的请求体。

- 参数 `messages`：消息列表。
- 参数 `options`：请求选项。
- 返回：请求体 JSON 对象。
## ASL/Agent/RetryChat.h

#### `RetryChat`（类型）

```cpp
class RetryChat final {
```

ChatFunction 的重试装饰器。语义刻意做得很窄：只在"抛异常"时重试， 成功即返回，连续失败到上限后把最后一次的异常原样抛给调用方。

- 说明：不把"返回空 Content / 5xx 字段"也当失败，是因为 `AiChatResult` 里 没有可靠的失败标志位：错误只能由客户端以异常形式表达（ `AiRequestException` 等）。因此 `catch (...)` 覆盖的就是全部 可重试失败，而"业务上不理想的正常响应"交给上层判断。
#### `RetryChat::Options`（类型）

```cpp
struct Options final {
```

退避参数。全部为值语义，可安全复制进包装后的委托。

#### `RetryChat::Options::Options`（方法）

```cpp
Options() noexcept : MaxAttempts(3) , BaseDelayMs(200) , MaxDelayMs(5000) , UseSleep(true)
```

显式默认构造：成员默认值不能直接用于同一类体内的默认实参 （clang 报 "default member initializer needed within definition of enclosing class"），因此用初始化列表提供等价默认值。

#### `RetryChat::Options::MaxAttempts`（字段）

```cpp
UInt32 MaxAttempts = 3
```

总尝试次数（含首次）。0 与 1 都等价于"只调用一次、不重试"， 这样配置里写 0 表示"关闭重试"时不会意外地一次都不调用。

#### `RetryChat::Options::BaseDelayMs`（字段）

```cpp
UInt32 BaseDelayMs = 200
```

退避基数：第 attempt 次失败后等待 BaseDelayMs * 2^(attempt-1)。

#### `RetryChat::Options::MaxDelayMs`（字段）

```cpp
UInt32 MaxDelayMs = 5000
```

单次等待上限，防止指数增长把线程睡死。

#### `RetryChat::Options::UseSleep`（字段）

```cpp
bool UseSleep = true
```

是否真的等待。置 false 时仍按 DelayFor 计数但不 sleep， 让测试能在毫秒级跑完多次重试。

#### `RetryChat::Wrap`（方法）

```cpp
static AgentLoop::ChatFunction Wrap(AgentLoop::ChatFunction chat, Options options = {})
```

包装 chat：失败（抛异常）时按指数退避重试，最后一次仍失败则原样抛出。

- 参数 `chat`：被包装的聊天委托（可为真客户端绑定或 mock lambda）。
- 参数 `options`：重试与退避参数，按值捕获进返回的委托。
- 返回：与入参同签名的新委托，可复制/移动，可直接赋给 AgentLoop::ChatFunction。
- 说明：返回的 lambda 按值持有 与 ， 因此原对象析构后包装仍然有效；代价是一次委托复制，相对于一次网络往返 可以忽略。
#### `RetryChat::DelayFor`（方法）

```cpp
static UInt32 DelayFor(UInt32 attempt, const Options& options) noexcept
```

计算第 attempt 次失败后的等待毫秒数（attempt 从 1 开始，封顶 MaxDelayMs）。

- 参数 `attempt`：失败序号，1 表示首次失败后；0 也按 1 处理。
- 参数 `options`：退避参数。
- 返回：等待毫秒数；BaseDelayMs 或 MaxDelayMs 为 0 时返回 0。
## ASL/Agent/SseParser.h

#### `SseEvent`（类型）

```cpp
struct SseEvent final {
```

单个 SSE 事件（空行分帧后的字段集合）。

#### `SseEvent::Event`（字段）

```cpp
String Event
```

event 字段（缺省为 "message"；本文直接存原文，空 = 未提供）。

#### `SseEvent::Data`（字段）

```cpp
String Data
```

data 字段（多行按 \n 连接）。

#### `SseEvent::Id`（字段）

```cpp
String Id
```

id 字段（缺省为空）。

#### `SseEventStream`（类型）

```cpp
class SseEventStream final {
```

SSE 流式解析器：字节流进，完整事件出。

#### `SseEventStream::SseEventStream`（方法）

```cpp
SseEventStream()
```

构造空解析器。

#### `SseEventStream::Feed`（方法）

```cpp
void Feed(const char* data, SizeType length)
```

喂进一段流式字节（任意分片大小，含半行 / 半 CRLF）。

- 参数 `data`：字节。
- 参数 `length`：字节数。
#### `SseEventStream::Feed`（方法）

```cpp
void Feed(const Byte* data, SizeType length)
```

喂进一段流式字节（传输层回调直接给 Byte*，免去调用方转型）。

- 参数 `data`：字节。
- 参数 `length`：字节数。
#### `SseEventStream::Feed`（方法）

```cpp
void Feed(const String& text)
```

喂进一段文本。

- 参数 `text`：文本。
#### `SseEventStream::TryNext`（方法）

```cpp
bool TryNext(SseEvent& out)
```

弹出下一个完整事件。

- 参数 `out`：输出事件。
- 返回：有完整事件返回 true。
#### `SseEventStream::HasEvents`（方法）

```cpp
bool HasEvents() const noexcept
```

是否还有未取走的完整事件。

- 返回：有返回 true。
#### `SseEventStream::Reset`（方法）

```cpp
void Reset()
```

清空缓冲（断线重连时调用）。

#### `SseEventStream::ParseOpenAiStreamDelta`（方法）

```cpp
static String ParseOpenAiStreamDelta(const String& dataPayload)
```

解析 OpenAI 风格 SSE data 载荷里的增量文本 （choices[0].delta.content；无则返回空串）。

- 参数 `dataPayload`：data 行的 JSON 文本。
- 返回：增量文本。
## ASL/Agent/StreamingToolCalls.h

#### `StreamedToolCall`（类型）

```cpp
struct StreamedToolCall final {
```

流式累积得到的一次工具调用（arguments 仍是未解析的完整文本）。

#### `StreamedToolCall::Index`（字段）

```cpp
UInt32 Index
```

分片索引（tool_calls[].index），用于把同一次调用的分片归组。

#### `StreamedToolCall::Id`（字段）

```cpp
String Id
```

调用标识（首帧 tool_call.id，后续帧可能缺省）。

#### `StreamedToolCall::Name`（字段）

```cpp
String Name
```

工具名（首帧 function.name，后续帧可能缺省）。

#### `StreamedToolCall::ArgumentsText`（字段）

```cpp
String ArgumentsText
```

完整拼接的 arguments 文本（未做 TryParse，交由 ParseToolCalls 处理）。

#### `StreamingToolCalls`（类型）

```cpp
class StreamingToolCalls final {
```

流式 tool_calls 片段累积器：把 OpenAI SSE delta 里的分片按 index 聚合， 产出与非流式响应同形的 JSON。所有操作不抛异常；畸形输入安全忽略。

- 说明：类本身不做 SSE 分帧与 JSON 解析（由 SseEventStream 与 JsonValue::TryParse 负责）；Feed 接收的已经是解析好的完整 SSE data 对象。线程安全由调用方保证。
#### `StreamingToolCalls::Feed`（方法）

```cpp
void Feed(const Serialization::JsonValue& delta)
```

喂入一帧 delta 的 JSON（完整 SSE data 对象： {"choices":[{"delta":{"tool_calls":[...]}}]}）。无工具分片时安全忽略； 同时兼容省略 choices 包裹、直接给 {"delta":{...}} 的实现。

- 参数 `delta`：已解析的 SSE data JSON 对象。
#### `StreamingToolCalls::Calls`（方法）

```cpp
Collections::List<StreamedToolCall> Calls() const noexcept
```

已经累积的调用（按 Index 升序）。

- 返回：调用的副本，按 Index 升序排列。
#### `StreamingToolCalls::ToRawResponse`（方法）

```cpp
Serialization::JsonValue ToRawResponse() const
```

组装成非流式同形响应（choices[0].message.tool_calls[]），交给 ToolRegistry::ParseToolCalls。

- 返回：与 OpenAI 非流式响应同形的 JSON 对象。
#### `StreamingToolCalls::HasCalls`（方法）

```cpp
bool HasCalls() const noexcept
```

是否至少收到过一个有效的 function 工具分片。

- 返回：有返回 true。
#### `StreamingToolCalls::Reset`（方法）

```cpp
void Reset() noexcept
```

清空累积状态，便于同一实例复用。

## ASL/Agent/SystemTools.h

#### `SystemTools`（类型）

```cpp
class SystemTools final {
```

系统工具集合：把 grep / read_file / write_file / list_dir / glob / shell 注册进 ToolRegistry。类本身不持有状态（工作目录放在函数内静态变量里）， 所有方法都是静态的。

- 说明：线程安全：SetWorkingDirectory 与读取工作目录之间没有任何同步， 建议在启动阶段设置一次、之后只读。工具处理器本身不写共享状态。
#### `SystemTools::SetWorkingDirectory`（方法）

```cpp
static void SetWorkingDirectory(StringView directory)
```

设置相对路径的解析基准目录（交给 ToolSandbox::ResolvePath 的第二参数）。

- 参数 `directory`：基准目录；空视图表示"跟随进程当前目录"。
- 说明：这里只保存一份副本，不校验目录是否存在——路径合法性由 ResolvePath 在每次调用时判定。空值即"进程当前目录"，这一语义由 ToolSandbox 解释。
#### `SystemTools::RegisterGrep`（方法）

```cpp
static bool RegisterGrep(ToolRegistry& registry)
```

注册 "grep"：按行做字面量子串匹配。

- 参数 `registry`：目标注册表。
- 返回：注册成功返回 true；同名工具已存在返回 false（不覆盖原处理器）。
- 说明：纯文本处理，不读文件、不启动进程，因此不需要 ToolSandbox。 参数：pattern(string)、text(string)、ignore_case(bool，默认 false)、 max_matches(integer，默认 100，0 表示不限)。 返回 "行号:内容" 以 '\n' 连接；无匹配返回空字符串；空 pattern 返回 "error: empty pattern"。大小写折叠只覆盖 ASCII A-Z，不做 Unicode 折叠。
#### `SystemTools::RegisterReadFile`（方法）

```cpp
static bool RegisterReadFile(ToolRegistry& registry, const ToolSandbox& sandbox)
```

注册 "read_file"：读取允许根目录内的文本文件。

- 参数 `registry`：目标注册表。
- 参数 `sandbox`：安全策略；按值快照进处理器。
- 返回：注册成功返回 true；同名工具已存在返回 false（不覆盖原处理器）。
- 说明：参数：path(string)。先判 AllowFileRead，再 ResolvePath；任一失败返回 "error: path not allowed"。文件不存在/打不开返回 "error: cannot open"。 最多读 sandbox.MaxReadBytes 字节（0 表示一个字节也不读，按字面执行而非"不限"）， 超出时在末尾追加 "\n[truncated]"。以二进制方式读取后按文本返回，因此原样保留 \r\n。
#### `SystemTools::RegisterWriteFile`（方法）

```cpp
static bool RegisterWriteFile(ToolRegistry& registry, const ToolSandbox& sandbox)
```

注册 "write_file"：在允许根目录内写入文本文件。

- 参数 `registry`：目标注册表。
- 参数 `sandbox`：安全策略；按值快照进处理器。
- 返回：注册成功返回 true；同名工具已存在返回 false（不覆盖原处理器）。
- 说明：参数：path(string，必填)、content(string，必填)、append(bool，默认 false)。 先判 AllowFileWrite，再 ResolvePath；任一失败返回 "error: path not allowed"。 content 超过 sandbox.MaxReadBytes（复用读取上限作为写入上限）返回 "error: content too large"；父目录不存在返回 "error: cannot write"。 成功返回 "ok: wrote <bytes> bytes"，append 时为 "ok: appended <bytes> bytes"，打开的二进制流写失败也返回 "error: cannot write"。
#### `SystemTools::RegisterListDirectory`（方法）

```cpp
static bool RegisterListDirectory(ToolRegistry& registry, const ToolSandbox& sandbox)
```

注册 "list_dir"：列出一个允许目录的条目。

- 参数 `registry`：目标注册表。
- 参数 `sandbox`：安全策略；按值快照进处理器。
- 返回：注册成功返回 true；同名工具已存在返回 false（不覆盖原处理器）。
- 说明：参数：path(string)。先判 AllowDirectoryList，再 ResolvePath；任一失败返回 "error: path not allowed"。ResolvePath 只做路径边界判定，不再要求 AllowFileRead，因此列目录可以独立于读文件权限开启。 每行 "d <name>"（目录）或 "f <name>" （文件），按名称升序；空目录返回空串；列举失败返回 "error: cannot list"。 不递归，不跟随符号链接判断类型（类型取目录项自身）。
#### `SystemTools::RegisterGlob`（方法）

```cpp
static bool RegisterGlob(ToolRegistry& registry, const ToolSandbox& sandbox)
```

注册 "glob"：在沙箱根内按简化通配符查找文件。

- 参数 `registry`：目标注册表。
- 参数 `sandbox`：安全策略；按值快照进处理器。
- 返回：注册成功返回 true；同名工具已存在返回 false（不覆盖原处理器）。
- 说明：参数：pattern(string，必填)、max_results(integer，默认 200，0 表示不限)。 先判 AllowDirectoryList；为 false 时返回 "error: path not allowed"。 pattern 相对于 AllowedRoots 首项（为空则工作目录，再为空则进程当前目录）， 支持 '*'、'?' 与独立段 '**'，是简化实现而非完整 glob（详见 Glob/MatchSegments 注释）。只返回文件，按 '/' 分隔的相对路径升序，每行一个；无匹配返回空串。
#### `SystemTools::RegisterShell`（方法）

```cpp
static bool RegisterShell(ToolRegistry& registry, const ToolSandbox& sandbox)
```

注册 "shell"：执行一条 shell 命令并捕获输出。

- 参数 `registry`：目标注册表。
- 参数 `sandbox`：安全策略；按值快照进处理器。
- 返回：注册成功返回 true；同名工具已存在返回 false（不覆盖原处理器）。
- 说明：参数：command(string)、timeout_ms(integer，默认 5000，仅为建议值)。 先判 AllowShell，再 CheckCommand；任一失败返回 "error: command not allowed"。 返回 "exit=<code>\n<合并后的 stdout+stderr>"，输出最多 sandbox.MaxReadBytes 字节（按字面执行，0 即不捕获），超出追加 "[truncated]"。 命令原样交给 shell，不做任何拼接或转义。
#### `SystemTools::RegisterApplyPatch`（方法）

```cpp
static bool RegisterApplyPatch(ToolRegistry& registry, const ToolSandbox& sandbox)
```

注册 "apply_patch"：对文件做精确匹配的查找替换（文本补丁）。

- 参数 `registry`：目标注册表。
- 参数 `sandbox`：安全策略；按值快照进处理器。
- 返回：注册成功返回 true；同名工具已存在返回 false（不覆盖原处理器）。
- 说明：参数：path(string)、old_text(string)、new_text(string)、 replace_all(boolean，默认 false)。 先判 AllowFileWrite，再 ResolvePath；任一失败返回 "error: path not allowed"。 文件不存在返回 "error: cannot open"；文件超过 sandbox.MaxReadBytes 返回 "error: file too large"——补丁必须整文件读入后整体替换，不能像 read_file 那样截断（截断会把未读入的尾部一起丢掉），因此超限一律 fail-closed。old_text 为空串返回 "error: empty old_text"。 统计非重叠出现次数：0 次返回 "error: old_text not found"；多于 1 次 且未开 replace_all 返回 "error: ambiguous match (N occurrences)"—— 宁可拒绝也不替调用方猜要改哪一处，要求显式确认后才批量替换。 成功返回 "ok: replaced N occurrence(s)"，整体截断重写（与 write_file 相同的 ofstream 路径，不创建父目录）。
## ASL/Agent/TokenBudget.h

#### `TokenBudget`（类型）

```cpp
class TokenBudget final {
```

累计 Chat 的 token 用量，并在超出预算时拒绝下一步。

- 说明：上限为 0（构造/配置时把负数也归一化为 0）表示无限制：此时 `Remaining()` 恒为 -1，`CanSpend()` 对任意值返回 true。 计数只在 `Record()` 时累加；API 未提供的计数（-1）按 0 计。
#### `TokenBudget::TokenBudget`（方法）

```cpp
TokenBudget() noexcept
```

默认构造：无预算上限，计数清零。

#### `TokenBudget::TokenBudget`（方法）

```cpp
explicit TokenBudget(Int64 maxTokens) noexcept
```

以给定上限构造（0 或负数表示无限制）。

- 参数 `maxTokens`：token 预算上限；非正数归一化为无限制。
#### `TokenBudget::Configure`（方法）

```cpp
void Configure(Int64 maxTokens) noexcept
```

重设预算上限，不清除已累计的计数。

- 参数 `maxTokens`：token 预算上限；0 或负数表示无限制。
#### `TokenBudget::MaxTokens`（方法）

```cpp
Int64 MaxTokens() const noexcept
```

当前预算上限；0 表示无限制。

- 返回：预算上限。
#### `TokenBudget::PromptTokens`（方法）

```cpp
Int64 PromptTokens() const noexcept
```

累计的输入 token 数。

- 返回：输入 token 数。
#### `TokenBudget::CompletionTokens`（方法）

```cpp
Int64 CompletionTokens() const noexcept
```

累计的输出 token 数。

- 返回：输出 token 数。
#### `TokenBudget::TotalTokens`（方法）

```cpp
Int64 TotalTokens() const noexcept
```

累计总 token 数（输入 + 输出）。

- 返回：总 token 数。
#### `TokenBudget::Remaining`（方法）

```cpp
Int64 Remaining() const noexcept
```

剩余可用 token 数；无限制返回 -1，超限后可为负。

- 返回：剩余额度。
#### `TokenBudget::Record`（方法）

```cpp
bool Record(const AiChatResult& result)
```

记录一次 Chat 用量；未知字段（-1）按 0 计。超出预算时仍照常累加， 但返回 false，调用方可据此停止循环。

- 参数 `result`：一次 Chat 的返回结果。
- 返回：本次之后仍在预算内为 true；已超预算为 false。
#### `TokenBudget::CanSpend`（方法）

```cpp
bool CanSpend(Int64 estimate) const noexcept
```

判断给定估算量能否在剩余额度内支出。

- 参数 `estimate`：预计要消耗的 token 数。
- 返回：无限制，或 estimate 不超过剩余额度时为 true。
#### `TokenBudget::Reset`（方法）

```cpp
void Reset() noexcept
```

清空累计计数，保留当前预算配置。

#### `TokenBudget::Estimate`（方法）

```cpp
static Int64 Estimate(StringView text) noexcept
```

粗略估算文本 token 数：每 4 个 ASCII 字符约 1 token； 每个非 ASCII 码点（CJK 等）按 1 token 计。

- 参数 `text`：待估算文本（UTF-8）。
- 返回：估算 token 数；空文本为 0。
- 说明：非 ASCII 码点按 UTF-8 续字节跳过，保证「你好」这类三字节汉字 每字只计 1 token，而不是按字节数计。
## ASL/Agent/ToolArgKernels.h

#### `ToolArgKernels`（类型）

```cpp
class ToolArgKernels final {
```

工具调用文本与参数扫描。

#### `ToolArgKernels::ToolArgKernels`（方法）

```cpp
ToolArgKernels()
```

静态类，禁止实例化。

#### `ToolArgKernels::ToolArgKernelsCountByte`（方法）

```cpp
static SizeType ToolArgKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
```

统计缓冲区中目标字节出现次数（AVX2 32 字节比较 + SWAR 兜底，无分支）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `target`：目标字节。
- 返回：目标字节出现次数。
#### `ToolArgKernels::ToolArgKernelsFindFirstInSet`（方法）

```cpp
static SizeType ToolArgKernelsFindFirstInSet(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count) noexcept
```

在字节流中定位首个属于候选集合的位置（AVX2 双半字节查表 / SSE2 多候选 / 位图兜底）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `candidates`：候选字节集合。
- 参数 `count`：候选个数。
- 返回：首个命中下标；未命中返回 length。
#### `ToolArgKernels::ToolArgKernelsHash64`（方法）

```cpp
static UInt64 ToolArgKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
## ASL/Agent/ToolHelpers.h

#### `ToolHelpers`（类型）

```cpp
class ToolHelpers final {
```

为 ToolSchema::Parameter 提供按常见 JSON Schema 形态分类的静态工厂， 让工具注册处可以用一行代码完成参数的名称、类型、描述与必填性设置。

- 说明：所有工厂均返回按值构造的 Parameter；枚举取值与数组元素 schema 由对应 工厂填充，其余字段保持 ToolSchema::Parameter 的默认值。
#### `ToolHelpers::Text`（方法）

```cpp
static ToolSchema::Parameter Text(const String& name, const String& description, bool required = true) noexcept
```

创建字符串（JSON string）参数。

- 参数 `name`：参数名。
- 参数 `description`：参数描述。
- 参数 `required`：是否必填，默认必填。
- 返回：类型为 String 的参数声明。
#### `ToolHelpers::WholeNumber`（方法）

```cpp
static ToolSchema::Parameter WholeNumber(const String& name, const String& description, bool required = true) noexcept
```

创建整数（JSON integer）参数。

- 参数 `name`：参数名。
- 参数 `description`：参数描述。
- 参数 `required`：是否必填，默认必填。
- 返回：类型为 Integer 的参数声明。
#### `ToolHelpers::Decimal`（方法）

```cpp
static ToolSchema::Parameter Decimal(const String& name, const String& description, bool required = true) noexcept
```

创建浮点数（JSON number）参数。

- 参数 `name`：参数名。
- 参数 `description`：参数描述。
- 参数 `required`：是否必填，默认必填。
- 返回：类型为 Number 的参数声明。
#### `ToolHelpers::Flag`（方法）

```cpp
static ToolSchema::Parameter Flag(const String& name, const String& description, bool required = true) noexcept
```

创建布尔（JSON boolean）参数。

- 参数 `name`：参数名。
- 参数 `description`：参数描述。
- 参数 `required`：是否必填，默认必填。
- 返回：类型为 Boolean 的参数声明。
#### `ToolHelpers::Choice`（方法）

```cpp
static ToolSchema::Parameter Choice(const String& name, const String& description, const Collections::List<String>& choices, bool required = true)
```

创建字符串枚举参数，枚举取值按输入顺序写入 EnumValues。

- 参数 `name`：参数名。
- 参数 `description`：参数描述。
- 参数 `choices`：允许的枚举取值列表。
- 参数 `required`：是否必填，默认必填。
- 返回：类型为 String 且带 EnumValues 的参数声明。
#### `ToolHelpers::TextList`（方法）

```cpp
static ToolSchema::Parameter TextList(const String& name, const String& description, bool required = true)
```

创建字符串数组参数，元素 schema 固定为 {"type":"string"}。

- 参数 `name`：参数名。
- 参数 `description`：参数描述。
- 参数 `required`：是否必填，默认必填。
- 返回：类型为 Array 且 Items 为字符串元素 schema 的参数声明。
#### `ToolHelpers::Params`（方法）

```cpp
static Collections::List<ToolSchema::Parameter> Params( std::initializer_list<ToolSchema::Parameter> values)
```

把若干参数声明打包成 List，元素顺序与输入一致。

- 参数 `values`：参数声明的初始化列表。
- 返回：按输入顺序排列的参数列表。
## ASL/Agent/ToolRegistry.h

#### `ToolCall`（类型）

```cpp
struct ToolCall final {
```

从 AI 响应里解析出的一次工具调用。

#### `ToolCall::Id`（字段）

```cpp
String Id
```

调用标识（tool_call.id）。

#### `ToolCall::Name`（字段）

```cpp
String Name
```

工具名（tool_call.function.name）。

#### `ToolCall::Arguments`（字段）

```cpp
Serialization::JsonValue Arguments
```

实参对象（tool_call.function.arguments 解析后的 JSON）。

#### `ToolRegistry`（类型）

```cpp
class ToolRegistry final {
```

工具注册表：按注册顺序维护工具定义与处理器；线程安全需由调用方保证。

#### `ToolRegistry::Handler`（别名）

```cpp
using Handler = Delegate<String(const Serialization::JsonValue&)>
```

工具处理器：接收实参对象，返回工具执行结果文本。

#### `ToolRegistry::Register`（方法）

```cpp
bool Register(const String& name, const String& description, const Serialization::JsonValue& parametersSchema, Handler handler)
```

注册工具；同名已存在时返回 false 且不覆盖既有处理器。

- 参数 `name`：工具名。
- 参数 `description`：工具描述。
- 参数 `parametersSchema`：参数的 JSON Schema（object）。
- 参数 `handler`：处理器。
- 返回：注册成功返回 true；同名冲突返回 false。
#### `ToolRegistry::Register`（方法）

```cpp
bool Register(const String& name, const String& description, const Collections::List<ToolSchema::Parameter>& parameters, Handler handler)
```

以参数描述列表的形式注册工具（便捷重载）。

- 参数 `name`：工具名。
- 参数 `description`：工具描述。
- 参数 `parameters`：参数描述列表；由 ToolSchema 转成参数 Schema。
- 参数 `handler`：处理器。
- 返回：注册成功返回 true；同名冲突返回 false。
#### `ToolRegistry::Unregister`（方法）

```cpp
bool Unregister(const String& name) noexcept
```

注销指定工具。

- 参数 `name`：工具名。
- 返回：存在并移除返回 true；不存在返回 false。
#### `ToolRegistry::Contains`（方法）

```cpp
bool Contains(const StringView& name) const noexcept
```

是否包含指定工具。

- 参数 `name`：工具名视图。
- 返回：存在返回 true。
#### `ToolRegistry::Count`（方法）

```cpp
SizeType Count() const noexcept
```

已注册工具数量。

- 返回：工具数。
#### `ToolRegistry::Clear`（方法）

```cpp
void Clear() noexcept
```

清空所有已注册工具。

#### `ToolRegistry::ToolsJson`（方法）

```cpp
Serialization::JsonValue ToolsJson() const
```

生成 OpenAI chat/completions 的 tools 数组（顺序与注册顺序一致）。

- 返回：tools JSON 数组。
#### `ToolRegistry::ToolsJsonAnthropic`（方法）

```cpp
Serialization::JsonValue ToolsJsonAnthropic() const
```

生成 Anthropic Messages API 的 tools 数组：{"name","description", "input_schema"} 形状（与 OpenAI 的 {"type":"function","function":{...}} 不同）。

- 返回：Anthropic 形状的 tools JSON 数组（顺序与注册顺序一致）。
- 说明：第 73 轮新增，配合 AnthropicClient::ChatWithTools 使用。参数 Schema 直接取自注册时的 parametersSchema（OpenAI 与 Anthropic 的 input_schema 都是 JSON Schema object，无需转换）。
#### `ToolRegistry::ToolsJsonGemini`（方法）

```cpp
Serialization::JsonValue ToolsJsonGemini() const
```

生成 Gemini generateContent 的 tools 数组： [{"function_declarations":[{name,description,parameters}]}] 形状。

- 返回：Gemini 形状的 tools JSON 数组。
- 说明：第 74 轮新增，配合 GeminiClient::ChatWithTools 使用。parameters 与 OpenAI/Anthropic 的 JSON Schema object 相同，直接取用。
#### `ToolRegistry::ParseFunctionCalls`（方法）

```cpp
static Collections::List<ToolCall> ParseFunctionCalls( const Serialization::JsonValue& rawResponse)
```

解析 Gemini 响应 candidates[0].content.parts 里的 functionCall （Gemini 工具调用协议）。

- 参数 `rawResponse`：generateContent 的完整响应 JSON。
- 返回：解析出的调用列表；无 functionCall 块时为空。
- 说明：Gemini 工具调用形状：parts[] 里 functionCall 携带 {"name","args"}—— args 是**已解析的对象**（同 Anthropic 的 input）。一个 part 可能同时 含 text 与 functionCall？不会：functionCall 是独立 part。
#### `ToolRegistry::ParseToolUseBlocks`（方法）

```cpp
static Collections::List<ToolCall> ParseToolUseBlocks( const Serialization::JsonValue& rawResponse)
```

解析 Anthropic 响应 content 块里的 tool_use（Anthropic 工具调用协议）。

- 参数 `rawResponse`：Anthropic /messages 的完整响应 JSON。
- 返回：解析出的调用列表；无 tool_use 块时为空。
- 说明：Anthropic 工具调用形状：content[] 里 type=="tool_use" 的块携带 {"id","name","input"}——input 是**已解析的对象**（不像 OpenAI 的 arguments 是字符串），因此无需二次解析。
#### `ToolRegistry::TryExecute`（方法）

```cpp
bool TryExecute(const StringView& name, const Serialization::JsonValue& arguments, String& result) const
```

执行指定工具。处理器抛出的异常不做任何捕获，原样透传给调用方； 未找到工具或处理器为空时返回 false，且不修改 result。

- 参数 `name`：工具名视图。
- 参数 `arguments`：实参对象。
- 参数 `result`：结果写回位置（仅成功时写入）。
- 返回：成功执行返回 true；工具不存在或处理器为空返回 false。
#### `ToolRegistry::ParseToolCalls`（方法）

```cpp
static Collections::List<ToolCall> ParseToolCalls( const Serialization::JsonValue& rawResponse)
```

从 AI 响应的原始 JSON 中解析 tool_calls（OpenAI 形状： choices[0].message.tool_calls[]，每项含 id、type、function{name, arguments}）。 arguments 是 JSON 字符串，逐项 TryParse；解析失败或非 function 类型的项跳过， 不影响其余项。

- 参数 `rawResponse`：AI 响应的原始 JSON。
- 返回：解析出的工具调用列表（按响应中出现顺序）。
## ASL/Agent/ToolSandbox.h

#### `ToolSandbox`（类型）

```cpp
struct ToolSandbox final {
```

工具沙箱策略：路径白名单、命令黑名单与大小上限。

- 说明：路径检查的核心是「按路径组件比较前缀」，而不是按字符串比较前缀。 字符串前缀会把 `C:\data2` 判成位于 `C:\data` 之内， 也会被大小写、分隔符、`..` 等形式绕过；组件比较先把两边规范化， 再逐段比较，只有完全相同的组件序列才视为父子关系。 规范化优先使用 `std::filesystem::weakly_canonical`：对已存在的部分 解析符号链接与 `..`，对不存在的尾部只做词法归一化。因此「根内文件 是指向根外的符号链接」也会被解析到根外并被拒绝。只有在 `weakly_canonical` 报错时才退回 `absolute + lexically_normal`， 后者不触碰文件系统，仍能挡住 `..` 逃逸。 大小写处理：Windows 文件系统语义上不区分大小写，本实现把路径组件转成 UTF-8 后按 ASCII 大小写折叠比较；非 ASCII 字符按字节精确比较。取舍是 不依赖进程 locale、不做额外磁盘查询，且只会「更严格」而不会误放行； 没有使用 `equivalent`，因为它只适用于已存在的路径，而策略必须能 在目标尚不存在时给出结论。
#### `ToolSandbox::AllowShell`（字段）

```cpp
bool AllowShell = false
```

是否允许执行 shell 命令；默认禁止。

#### `ToolSandbox::AllowFileRead`（字段）

```cpp
bool AllowFileRead = false
```

是否允许读取文件；默认禁止。仅 read_file 工具检查此项。

#### `ToolSandbox::AllowFileWrite`（字段）

```cpp
bool AllowFileWrite = false
```

是否允许写入文件；默认禁止。仅 write_file 工具检查此项。

- 说明：与 AllowFileRead 相互独立：能读不代表能写，反之亦然。写操作同样只由 ResolvePath 做路径边界判定，本开关不参与路径解析，避免两套权限逻辑耦合。
#### `ToolSandbox::AllowDirectoryList`（字段）

```cpp
bool AllowDirectoryList = false
```

是否允许列举目录；默认禁止。

- 说明：路径边界仍由 `ResolvePath` 统一判定；列举工具在调用它之前 必须自行确认本开关为 true，本结构体不代替工具做能力分派。
#### `ToolSandbox::AllowedRoots`（字段）

```cpp
Collections::List<String> AllowedRoots
```

允许访问的根目录列表。空列表表示「不限制根」，但仍受 Allow* 开关约束。

- 说明：相对根目录与相对待检查路径一样，按 `currentDirectory` 解析。 列表非空但条目全为空串时按「没有可用根」处理，即拒绝所有路径（fail-closed）。
#### `ToolSandbox::DeniedCommands`（字段）

```cpp
Collections::List<String> DeniedCommands
```

禁止的 shell 命令子串（大小写不敏感）。命令包含任一条目即拒绝。

- 说明：默认留空，由调用方按自身威胁模型填充；空条目会被忽略，不会变成「拒绝全部」。
#### `ToolSandbox::MaxReadBytes`（字段）

```cpp
SizeType MaxReadBytes = 64 * 1024
```

单次读取允许的最大字节数，默认 64 KiB。

#### `ToolSandbox::MaxCommandLength`（字段）

```cpp
SizeType MaxCommandLength = 512
```

允许执行的最长命令长度（按字节计），默认 512。

#### `ToolSandbox::ResolvePath`（方法）

```cpp
bool ResolvePath(StringView path, StringView currentDirectory, String& normalizedOut) const
```

把路径规范化，并检查是否位于 `AllowedRoots` 之内。

- 参数 `path`：待检查路径，可为相对路径或绝对路径。
- 参数 `currentDirectory`：相对路径的基准目录；为空时使用进程当前目录。
- 参数 `normalizedOut`：成功时写入规范化后的绝对路径；失败时保持不变。
- 返回：允许访问时为 true。
- 说明：只做路径解析与根目录边界判定，**不检查** AllowFileRead/AllowFileWrite/AllowDirectoryList：权限由具体工具各自的前置 布尔门控制。早期版本把 AllowFileRead 当总开关，会导致「列目录必须同时 开读文件」的耦合，已修正。 判定顺序：拒绝空路径 → 解析为绝对路径 → 规范化（解析已存在部分的符号链接 与 `..`）→ 按组件逐段匹配根目录。根目录本身视为位于根内。 为什么必须按组件比较：`C:\data2` 以字符串 `C:\data` 为前缀， 但它是完全不同的目录；`C:\data\..\data2` 经词法归一化后同样会暴露 这种误判。组件比较要求根目录的每一段都与候选路径的对应段相等（Windows 下折叠 ASCII 大小写），从而同时挡住「兄弟目录」「`..` 逃逸」和 分隔符混用。
#### `ToolSandbox::CheckCommand`（方法）

```cpp
bool CheckCommand(StringView command) const
```

判断命令是否允许执行。

- 参数 `command`：待执行的命令文本。
- 返回：允许执行时为 true。
- 说明：依次检查：`AllowShell` 已开启、命令非空、长度不超过 `MaxCommandLength`、不包含 `DeniedCommands` 中任一子串（大小写不敏感）。空命令一律拒绝，空拒绝项会被跳过。 长度按 UTF-8 字节数计算。
#### `ToolSandbox::ContainsIgnoreCase`（方法）

```cpp
static bool ContainsIgnoreCase(StringView text, StringView needle) noexcept
```

大小写不敏感的子串查找，供 `CheckCommand` 复用。

- 参数 `text`：被搜索的文本。
- 参数 `needle`：要查找的子串；为空时返回 false。
- 返回：找到子串时为 true。
- 说明：只折叠 ASCII 字母，非 ASCII 字节按原值比较；不依赖进程 locale， 避免拒绝列表的匹配结果随宿主环境变化。
## ASL/Agent/ToolSchema.h

#### `JsonValue`（别名）

```cpp
using JsonValue = Serialization::JsonValue
```

JSON 值类型别名，便于工具定义 API 直接使用 JsonValue。

#### `ToolSchema`（类型）

```cpp
class ToolSchema final {
```

构造 OpenAI function-calling 工具定义的纯静态工具类。

#### `ToolSchema::ValueType`（类型）

```cpp
enum class ValueType : UInt8 {
```

参数在 JSON Schema 中的取值类型。

#### `ToolSchema::String`（枚举值）

```cpp
String
```

JSON 字符串。

#### `ToolSchema::Integer`（枚举值）

```cpp
Integer
```

JSON 整数。

#### `ToolSchema::Number`（枚举值）

```cpp
Number
```

JSON 浮点数。

#### `ToolSchema::Boolean`（枚举值）

```cpp
Boolean
```

JSON 布尔值。

#### `ToolSchema::Array`（枚举值）

```cpp
Array
```

JSON 数组。

#### `ToolSchema::Object`（枚举值）

```cpp
Object
```

JSON 对象。

#### `ToolSchema::Parameter`（类型）

```cpp
struct Parameter final {
```

一个工具函数的参数声明。

#### `ToolSchema::Parameter::Name`（字段）

```cpp
String Name
```

参数名；为空或与先前参数重名时该参数被跳过。

#### `ToolSchema::Parameter::Type`（字段）

```cpp
ValueType Type = ValueType::String
```

参数的 schema 类型，默认 string。

#### `ToolSchema::Parameter::Description`（字段）

```cpp
String Description
```

参数描述；允许空字符串，但仍输出 description 键。

#### `ToolSchema::Parameter::EnumValues`（字段）

```cpp
Collections::List<String> EnumValues
```

枚举取值；非空时生成 enum 数组。

#### `ToolSchema::Parameter::Required`（字段）

```cpp
bool Required = true
```

是否必填；仅必填参数进入 required 数组。

#### `ToolSchema::Parameter::Items`（字段）

```cpp
JsonValue Items
```

Type==Array 时可选的元素 schema；为 null 时不输出 items。

#### `ToolSchema::Object`（方法）

```cpp
static JsonValue Object(const String& description, const Collections::List<Parameter>& parameters)
```

生成 JSON Schema 对象：{"type":"object","description":...,"properties":{...},"required":[...]}。 空名与重名参数被跳过；required 按参数声明顺序排列。

- 参数 `description`：schema 描述，可为空字符串。
- 参数 `parameters`：参数声明列表。
- 返回：JSON Schema 对象。
#### `ToolSchema::Function`（方法）

```cpp
static JsonValue Function(const String& name, const String& description, const Collections::List<Parameter>& parameters)
```

生成 OpenAI function tool： {"type":"function","function":{"name":...,"description":...,"parameters":{...}}}。

- 参数 `name`：函数名。
- 参数 `description`：函数描述，可为空字符串。
- 参数 `parameters`：参数声明列表。
- 返回：单个 function tool 对象。
#### `ToolSchema::ToolsArray`（方法）

```cpp
static JsonValue ToolsArray(const Collections::List<JsonValue>& functions)
```

生成 tools 数组，元素顺序与输入一致。

- 参数 `functions`：function tool 对象列表。
- 返回：tools 数组。
#### `ToolSchema::TypeName`（方法）

```cpp
static StringView TypeName(ValueType type) noexcept
```

返回类型名：string / integer / number / boolean / array / object。

- 参数 `type`：取值类型。
- 返回：对应的类型名视图。
## Extension/Agent/ScriptBridge.h

#### `ScriptBridge`（类型）

```cpp
class ScriptBridge final {
```

把工具注册表暴露给脚本引擎的桥接器。

#### `ScriptBridge::ScriptBridge`（方法）

```cpp
ScriptBridge(ToolRegistry& registry, Scripting::ScriptEngine& engine) noexcept : registry_(&registry), engine_(&engine)
```

构造桥接器（不立即注册函数）。

- 参数 `registry`：工具注册表（须比脚本引擎活得久）。
- 参数 `engine`：脚本引擎。
#### `ScriptBridge::Install`（方法）

```cpp
void Install()
```

安装脚本宿主函数（重复调用无副作用）。

#### `ScriptBridge::DefineTool`（方法）

```cpp
bool DefineTool(const String& name, const String& description, const String& parametersJson, const String& source, Scripting::ScriptLanguage language = Scripting::ScriptLanguage::JavaScript, String* error = nullptr)
```

用脚本定义并注册一个 Agent 工具。

- 参数 `name`：工具名（不能为空且不能与已注册工具重名）。
- 参数 `description`：工具描述。
- 参数 `parametersJson`：参数声明数组 JSON： [{"name":"x","description":"...","type":"string","required":true}]， type 支持 string/integer/number/boolean/array/object。
- 参数 `source`：工具体脚本源码；实参 JSON 对象作为全局 args 注入。
- 参数 `language`：脚本语言，默认 JavaScript。
- 参数 `error`：失败原因（可选）。
- 返回：注册成功返回 true。
#### `ScriptBridge::TryCallTool`（方法）

```cpp
bool TryCallTool(const StringView& name, const String& argsJson, String& result, String* error = nullptr) const
```

宿主侧执行工具并解析 JSON 实参。

- 参数 `name`：工具名。
- 参数 `argsJson`：JSON 对象文本。
- 参数 `result`：结果文本（成功写回）。
- 参数 `error`：失败原因（可选）。
- 返回：工具存在且执行成功返回 true。
#### `ScriptBridge::RunScript`（方法）

```cpp
bool RunScript(Scripting::ScriptLanguage language, const String& source, Serialization::JsonValue& output, String& error, String* printed = nullptr) const
```

执行脚本并把返回值转成 JSON 值。

- 参数 `language`：脚本语言。
- 参数 `source`：脚本源码。
- 参数 `output`：JSON 结果（成功写回）。
- 参数 `error`：失败时的诊断文本（成功时清空）。
- 参数 `printed`：可选：接收脚本 print 输出。
- 返回：执行成功返回 true。
#### `ScriptBridge::Installed`（方法）

```cpp
bool Installed() const noexcept
```

是否已安装宿主函数。

- 返回：已安装返回 true。
#### `ScriptBridge::Tools`（方法）

```cpp
ToolRegistry& Tools() noexcept
```

关联的工具注册表。

- 返回：注册表引用。
#### `ScriptBridge::Engine`（方法）

```cpp
Scripting::ScriptEngine& Engine() noexcept
```

关联的脚本引擎。

- 返回：引擎引用。
## Extension/Agent/ScriptTool.h

#### `ScriptTool`（类型）

```cpp
class ScriptTool final {
```

脚本执行工具的注册与执行辅助。

#### `ScriptTool::LanguageName`（方法）

```cpp
static String LanguageName(Scripting::ScriptLanguage language)
```

语言枚举转工具参数文本。

- 参数 `language`：语言。
- 返回：js/ts/lua/bf。
#### `ScriptTool::ParseLanguage`（方法）

```cpp
static bool ParseLanguage(const StringView& text, Scripting::ScriptLanguage& language)
```

工具参数文本转语言枚举。

- 参数 `text`：js/ts/lua/bf（大小写不敏感）。
- 参数 `language`：解析结果。
- 返回：识别成功返回 true。
#### `ScriptTool::Execute`（方法）

```cpp
static String Execute(Scripting::ScriptEngine& engine, Scripting::ScriptLanguage language, const String& source, const String& argumentsJson)
```

执行脚本并生成标准结果 JSON。

- 参数 `engine`：复用的脚本引擎。
- 参数 `language`：语言。
- 参数 `source`：源码。
- 参数 `argumentsJson`：JSON 对象文本（空 = 无参数）。
- 返回：结果 JSON 文本。
#### `ScriptTool::Register`（方法）

```cpp
static bool Register(ToolRegistry& registry, Scripting::ScriptEngine& engine, const String& name = String("run_script"))
```

注册 run_script 工具。

- 参数 `registry`：目标注册表。
- 参数 `engine`：执行脚本的引擎。
- 参数 `name`：工具名（默认 run_script）。
- 返回：注册成功返回 true；同名已存在返回 false。
## Extension/Agent/ToolChain.h

#### `ToolChain`（类型）

```cpp
class ToolChain final {
```

顺序执行工具链并汇总结果。

#### `ToolChain::DefaultMaxSteps`（字段）

```cpp
static constexpr UInt32 DefaultMaxSteps = 32
```

默认最大步数。

#### `ToolChain::Run`（方法）

```cpp
static Serialization::JsonValue Run( const ToolRegistry& registry, const Serialization::JsonValue& chain, UInt32 maxSteps = 0)
```

执行工具链。

- 参数 `registry`：工具注册表。
- 参数 `chain`：步骤数组 JSON。
- 参数 `maxSteps`：最大步数（0 时用默认值）。
- 返回：结果 JSON：成功为 {ok,results,outputs}，失败为 {ok:false,failedStep,tool,error,results}。
#### `ToolChain::RunText`（方法）

```cpp
static String RunText(const ToolRegistry& registry, const String& chainText, UInt32 maxSteps = 0)
```

执行 JSON 文本形式的工具链。

- 参数 `registry`：工具注册表。
- 参数 `chainText`：步骤数组 JSON 文本。
- 参数 `maxSteps`：最大步数（0 用默认值）。
- 返回：结果 JSON 文本。
#### `ToolChain::Register`（方法）

```cpp
static bool Register(ToolRegistry& registry, const String& name = String("run_chain"))
```

注册 run_chain 工具。

- 参数 `registry`：目标注册表。
- 参数 `name`：工具名（默认 run_chain）。
- 返回：注册成功返回 true。
## Extension/Agent/ToolPrompt.h

#### `ToolPrompt`（类型）

```cpp
class ToolPrompt final {
```

工具注册表到提示词文本的转换器。

#### `ToolPrompt::Markdown`（方法）

```cpp
static String Markdown(const ToolRegistry& registry)
```

生成 Markdown 工具列表。

- 参数 `registry`：工具注册表。
- 返回：Markdown 文本；无工具时返回 "(no tools)"。
#### `ToolPrompt::Compact`（方法）

```cpp
static String Compact(const ToolRegistry& registry)
```

生成紧凑的一行一个工具的签名列表。

- 参数 `registry`：工具注册表。
- 返回：每行 `name(param:type,...) - description`。
#### `ToolPrompt::Section`（方法）

```cpp
static String Section(const ToolRegistry& registry, const String& heading = String())
```

生成带标题的 Markdown 提示词片段（可嵌入系统提示）。

- 参数 `registry`：工具注册表。
- 参数 `heading`：标题；空串时使用 "## 可用工具"。
- 返回：标题 + 工具列表。
#### `ToolPrompt::Names`（方法）

```cpp
static Collections::List<String> Names(const ToolRegistry& registry)
```

按注册顺序取工具名。

- 参数 `registry`：工具注册表。
- 返回：名称列表。
#### `ToolPrompt::Json`（方法）

```cpp
static String Json(const ToolRegistry& registry, bool pretty = false)
```

取工具定义 JSON（OpenAI function 形状数组）。

- 参数 `registry`：工具注册表。
- 参数 `pretty`：是否美化输出。
- 返回：JSON 文本。
#### `ToolPrompt::RenderPrompt`（方法）

```cpp
static String RenderPrompt(const ToolRegistry& registry, StringView templateText, bool compact = false)
```

把工具说明渲染进 PromptBuilder 模板的 {{tools}} 变量。

- 参数 `registry`：工具注册表。
- 参数 `templateText`：包含 {{tools}} 的模板。
- 参数 `compact`：true 用紧凑签名，false 用 Markdown 列表。
- 返回：替换后的提示词。
## Extension/Agent/ToolResilience.h

#### `ToolResilience`（类型）

```cpp
class ToolResilience final {
```

为工具添加重试与缓存的包装器（不可拷贝）。

#### `ToolResilience::Options`（类型）

```cpp
struct Options final {
```

包装选项。

#### `ToolResilience::Options::Retry`（字段）

```cpp
Utility::RetryOptions Retry
```

重试策略；默认 3 次、不等待。

#### `ToolResilience::Options::CacheCapacity`（字段）

```cpp
SizeType CacheCapacity
```

缓存条目上限；0 表示不缓存。

#### `ToolResilience::Options::CacheFailures`（字段）

```cpp
bool CacheFailures = false
```

是否缓存最终失败结果（默认只缓存成功）。

#### `ToolResilience::ToolResilience`（方法）

```cpp
ToolResilience() : ToolResilience(Options())
```

默认构造：使用默认重试与缓存选项。

#### `ToolResilience::ToolResilience`（方法）

```cpp
explicit ToolResilience(Options options)
```

按给定选项构造包装器。

- 参数 `options`：重试与缓存选项。
#### `ToolResilience::ToolResilience`（方法）

```cpp
ToolResilience(const ToolResilience&)
```

不可拷贝构造。

#### `ToolResilience::operator`（方法）

```cpp
ToolResilience& operator=(const ToolResilience&)
```

不可拷贝赋值。

#### `ToolResilience::Wrap`（方法）

```cpp
bool Wrap(ToolRegistry& registry, const String& source, const String& alias, String* error = nullptr)
```

把一个已注册工具包装成新的别名工具。

- 参数 `registry`：工具注册表。
- 参数 `source`：源工具名。
- 参数 `alias`：新工具名。
- 参数 `error`：失败原因（可选）。
- 返回：注册成功返回 true。
#### `ToolResilience::CacheCount`（方法）

```cpp
SizeType CacheCount() const noexcept
```

缓存当前条目数。

- 返回：条目数。
#### `ToolResilience::CacheHits`（方法）

```cpp
UInt64 CacheHits() const noexcept
```

缓存命中次数。

- 返回：命中次数。
#### `ToolResilience::CacheMisses`（方法）

```cpp
UInt64 CacheMisses() const noexcept
```

缓存未命中次数。

- 返回：未命中次数。
#### `ToolResilience::LastAttempts`（方法）

```cpp
UInt32 LastAttempts() const noexcept
```

最近一次包装调用的实际尝试次数。

- 返回：尝试次数。
#### `ToolResilience::LastError`（方法）

```cpp
String LastError() const noexcept
```

最近一次包装调用的错误文本。

- 返回：错误文本；成功时为空。
## Extension/Agent/UtilityTools.h

#### `UtilityTools`（类型）

```cpp
class UtilityTools final {
```

把 Extension 工具模块注册为 Agent 工具。

#### `UtilityTools::RegisterSlugify`（方法）

```cpp
static bool RegisterSlugify(ToolRegistry& registry)
```

注册 "slugify"：生成 URL 别名。

- 参数 `registry`：目标注册表。
- 返回：注册成功返回 true。
#### `UtilityTools::RegisterMaskSecret`（方法）

```cpp
static bool RegisterMaskSecret(ToolRegistry& registry)
```

注册 "mask_secret"：按类型脱敏敏感信息。

- 参数 `registry`：目标注册表。
- 返回：注册成功返回 true。
#### `UtilityTools::RegisterRenderTemplate`（方法）

```cpp
static bool RegisterRenderTemplate(ToolRegistry& registry)
```

注册 "render_template"：用 JSON 变量渲染模板。

- 参数 `registry`：目标注册表。
- 返回：注册成功返回 true。
#### `UtilityTools::RegisterJsonDiff`（方法）

```cpp
static bool RegisterJsonDiff(ToolRegistry& registry)
```

注册 "json_diff"：生成 RFC 6902 Patch。

- 参数 `registry`：目标注册表。
- 返回：注册成功返回 true。
#### `UtilityTools::RegisterAll`（方法）

```cpp
static bool RegisterAll(ToolRegistry& registry)
```

注册全部扩展工具。

- 参数 `registry`：目标注册表。
- 返回：全部注册成功返回 true（同名冲突不覆盖原处理器）。