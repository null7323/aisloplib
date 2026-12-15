#pragma once

// ============================================================================
//  ASL/Scripting/NameTable.h
//  专用设施：名字驻留表（ScriptNameTable）与槽式全局表（ScriptGlobals）
//
//  两者的定义位于 ScriptValue.h（紧接 ScriptValue 之后、ScriptRuntime 之前）：
//  ScriptGlobals 以值语义保存 ScriptValue，ScriptRuntime 又持有 ScriptGlobals，
//  放在同一个头里才能避免循环包含。本头保留为稳定的包含入口与架构说明。
//
//  设计动机：把 GetGlobal / GetField 的运行时字符串查找降到按 ID 下标访问；
//  详见 ScriptValue.h 头注释与各类的注释。
// ============================================================================

#include "ScriptValue.h"
