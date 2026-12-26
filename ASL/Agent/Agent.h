#pragma once

// ============================================================================
//  ASL/Agent/Agent.h —— Agent / AI 工具调用分域汇总头
//
//    AiClients      —— OpenAI / Grok / Anthropic / Gemini 统一薄封装
//    SseParser      —— SSE 流式解析器
//    ToolSchema     —— OpenAI function-calling 工具定义 JSON Schema
//    ToolRegistry   —— 工具注册与调度
//    AgentLoop      —— 注入 ChatFunction 的 tool-calling 循环
//    PromptBuilder  —— 提示词模板与消息构造
// ============================================================================

#include "AiClients.h"
#include "SseParser.h"
#include "ToolSchema.h"
#include "ToolRegistry.h"
#include "AgentLoop.h"
#include "PromptBuilder.h"
#include "RequestBuilder.h"
#include "JsonSchemaValidator.h"
#include "TokenBudget.h"
#include "AgentSession.h"
#include "ClientAdapter.h"
#include "ToolHelpers.h"
#include "BuiltinTools.h"
#include "ToolSandbox.h"
#include "SystemTools.h"
#include "RetryChat.h"
#include "AgentMetrics.h"
#include "StreamingToolCalls.h"
#include "AgentClient.h"
#include "ToolArgKernels.h"
