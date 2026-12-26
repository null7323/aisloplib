#pragma once

// ============================================================================
//  ASL/WebUi/WebUi.h
//  WebUI 模块汇总头：HTML/控件生成 + 路由响应 + HTTP 桥接。
//  只负责“请求 → 页面/接口响应”，监听与线程由调用方选择（Net 或 OSLibrary）。
// ============================================================================

#include "Html.h"
#include "Controls.h"
#include "WebApp.h"
#include "MarkupPerfKernels.h"
