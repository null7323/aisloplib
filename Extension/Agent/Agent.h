#pragma once

// ============================================================================
//  Extension/Agent/Agent.h
//  Extension 的 Agent 模块汇总头
//
//  把 ASL/Agent 的工具注册表与 Scripting、Text、Formats 等扩展模块连起来：
//    * ScriptBridge  —— 在脚本里 callTool/hasTool/listTools 调 Agent 工具
//    * ScriptTool    —— 向 Agent 注册 run_script 工具
//    * UtilityTools  —— slugify / mask_secret / render_template / json_diff
// ============================================================================

#include "ScriptBridge.h"
#include "ScriptTool.h"
#include "UtilityTools.h"
