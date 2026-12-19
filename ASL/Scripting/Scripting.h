#pragma once

// ============================================================================
//  ASL/Scripting/Scripting.h
//  脚本引擎门类汇总头 —— 运行时编译并执行 JavaScript / TypeScript / Lua
//
//  内容
//  --------------------------------------------------------------------------
//    * ScriptValue.h          —— 动态值、句柄对象池、内建函数与宿主函数注册
//    * NameTable.h            —— 名字驻留表与槽式全局表（专用设施）
//    * Bytecode.h             —— 指令集、字节码块、编译产物、Chunk 构造器
//    * BytecodeVerifier.h     —— 执行前的静态字节码安全校验
//    * Optimizer.h            —— 字节码后处理优化（superinstruction 融合、跳转压缩）
//    * HotPath.h              —— 基本块计划与可选的热点采样报告
//    * Disassembler.h          —— 反汇编与静态指令统计（不在 VM 热路径插桩）
//    * VirtualMachine.h       —— 栈式 VM、调用帧、执行预算与错误保护
//    * JavaScriptCompiler.h   —— JS / TS 前端（类型注解擦除与静态检查）
//    * LuaCompiler.h          —— Lua 前端（1-based 表、.. 连接、# 长度）
//    * ScriptEngine.h         —— 门面：Compile / Execute / Run / 宿主绑定
//    * EventLoop.h            —— 脚本事件循环（微任务 + 定时器，可注入时钟）
//    * Promise.h              —— Promises/A+ 子集（then/catch 链 + 微任务派发，第 141 轮）
//    * NativeBinding.h        —— 类型安全的宿主绑定（函数 / 值 / C++ 对象方法）
//    * GraphicsBinding.h      —— 可选扩展：把 Graphics::Ui 暴露成脚本 `ui` 对象
//    * CronBridge.h           —— 可选扩展：Cron 调度 → 脚本回调（依赖 Time 门类）
//                                （搭界面 / 渲染 PNG / 开窗），需显式包含与安装
//
//  两套前端编译到同一字节码、共用同一个 VM 与宿主函数表；
//  编译与执行分离，编译产物可缓存复用。头文件均为 header-only。
//
//  标准库（ScriptRuntime::InstallStandardLibrary）
//  --------------------------------------------------------------------------
//  按 **函数式** 形式提供（接收者作为第一个参数），与既有的 push / len / str
//  一致；命名空间对象的字段可直接调用（走对象字段 → Native 值这条路径）。
//
//      字符串  split(s, sep) · join(a, sep) · trim(s) · upper(s) · lower(s)
//              substr(s, start, len) · indexOf(容器, 值) · replace(s, from, to)
//              repeat(s, n)
//      数组    push(a, ...) · pop(a) · shift(a) · slice(a, start, end)
//              reverse(a) · sort(a) · indexOf(a, v)
//      数值    parseInt(s[, radix]) · parseFloat(s) · isNaN(x) · isFinite(x)
//              round / trunc / sign / pow / log / exp / sin / cos / tan /
//              atan2 / hypot / random
//      命名空间 Math.{abs,floor,ceil,sqrt,min,max,round,trunc,sign,pow,log,exp,
//                    sin,cos,tan,atan2,hypot,random,PI,E}
//              JSON.{stringify,parse} · Object.{keys,values}
//
//  值布局：`ScriptValue` 为 16 字节（1 字节 tag + 8 字节 payload + 尾部对齐），
//  字符串走共享缓冲，所以拷贝是位拷贝。去掉历史上从未参与语义的 4 字节
//  padding 后，操作数栈 / 局部槽每格的内存流量降 1/3；同机 A/B 实测
//  loop accumulate -25%、object field -24%、closure counter -8%。
// ============================================================================

#include "Bytecode.h"
#include "BytecodeVerifier.h"
#include "Disassembler.h"
#include "HotPath.h"
#include "JavaScriptCompiler.h"
#include "NameTable.h"
#include "LuaCompiler.h"
#include "NativeBinding.h"
#include "Optimizer.h"
#include "ScriptEngine.h"
#include "EventLoop.h"
#include "Promise.h"
#include "ScriptValue.h"
#include "VirtualMachine.h"
#include "RegisterMachine.h"
#include "SchemeInterpreter.h"
#include "ForthInterpreter.h"
#include "ScriptSourceMap.h"
#include "ScriptDiagnosticFormatter.h"
#include "ScriptRepl.h"
#include "ScriptModuleCache.h"
#include "ScriptTemplate.h"
#include "ScriptAssert.h"
#include "ScriptBenchmark.h"
#include "ScriptBatchRunner.h"
#include "BytecodeDiff.h"
#include "ScriptValueFormatter.h"
#include "RegisterOptimizer.h"
#include "ScriptSession.h"
