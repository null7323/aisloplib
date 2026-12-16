#pragma once

// ============================================================================
//  Extension/Agent/Agent.h
//  Extension 的 Agent 模块汇总头
//
//  把 ASL/Agent 的工具注册表与 Scripting、Text、Formats 等扩展模块连起来：
//    * ScriptBridge  —— 在脚本里 callTool/hasTool/listTools 调 Agent 工具
//    * ScriptTool    —— 向 Agent 注册 run_script 工具
//    * UtilityTools  —— slugify / mask_secret / render_template / json_diff
//    * ToolPrompt    —— 从 schema 生成 Markdown/紧凑提示词与工具 JSON
//    * ToolResilience—— 用 RetryPolicy + LruCache 包装工具
//    * ToolChain    —— 顺序编排工具并用前序结果渲染后续参数
// ============================================================================

#include "ScriptBridge.h"
#include "ScriptTool.h"
#include "UtilityTools.h"
#include "ToolPrompt.h"
#include "ToolResilience.h"
#include "ToolChain.h"
