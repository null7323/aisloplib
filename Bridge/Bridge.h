#pragma once

// ============================================================================
//  Bridge/Bridge.h
//  ASL 跨语言桥接汇总头（与 ASL/、Extension/ 并列）
//
//  目录结构
//  --------------------------------------------------------------------------
//      Core/         BridgeValue、错误状态、句柄表、编组、注册表、C ABI、动态库
//      Python/       CPython C API 动态桥接（双向）
//      Lua/          Lua 5.4 C API 动态桥接（双向）
//      DotNet/       hostfxr / NativeAOT / C# P/Invoke 绑定
//      Node/         Node-API（N-API）动态桥接与插件导出
//      Java/         JNI 动态桥接与 JNA 绑定生成
//      Rust/         Rust FFI 映射与 extern "C" 绑定生成
//      Go/           Go cgo 映射与绑定生成
//      Generators/   Python / Node / Lua 绑定源码与接口清单生成
//
//  设计约束
//  * Bridge 不依赖 ASL::Scripting 主库虚拟机，也不修改 ASL/ 目录；
//  * 跨 ABI 只传递状态码、不透明句柄与 UTF-8 JSON 文本；
//  * 所有桥接模块按运行时动态加载，C++ 异常绝不穿越 C ABI；
//  * 独立测试位于 Bridge/Tests/，与主库 tests/ASL_Tests.cpp 完全隔离。
// ============================================================================

#include "Core/BridgeError.h"
#include "Core/BridgeValue.h"
#include "Core/BridgeHandleTable.h"
#include "Core/BridgeDynamicLibrary.h"
#include "Core/BridgeRegistry.h"
#include "Core/BridgeMarshalling.h"
#include "Core/BridgeCAbi.h"

#include "Python/PythonBridge.h"
#include "Lua/LuaBridge.h"
#include "DotNet/DotNetBridge.h"
#include "Node/NodeBridge.h"
#include "Java/JavaBridge.h"
#include "Rust/RustBridge.h"
#include "Go/GoBridge.h"
#include "Generators/BindingGenerators.h"

// ---- 200 批次 Bridge 分组头（每批 8 个类型）----
#include "Batches/B0001_B0010.h"
#include "Batches/B0011_B0020.h"
#include "Batches/B0021_B0030.h"
#include "Batches/B0031_B0040.h"
#include "Batches/B0041_B0050.h"
#include "Batches/B0051_B0060.h"
#include "Batches/B0061_B0070.h"
#include "Batches/B0071_B0080.h"
#include "Batches/B0081_B0090.h"
#include "Batches/B0091_B0100.h"
#include "Batches/B0101_B0110.h"
#include "Batches/B0111_B0120.h"
#include "Batches/B0121_B0130.h"
#include "Batches/B0131_B0140.h"
#include "Batches/B0141_B0150.h"
#include "Batches/B0151_B0160.h"
#include "Batches/B0161_B0170.h"
#include "Batches/B0171_B0180.h"
#include "Batches/B0181_B0190.h"
#include "Batches/B0191_B0200.h"

// ---- 第三轮 40 批次 Bridge 分组头（每批 8 个类型）----
#include "Batches/B0201_B0210.h"
#include "Batches/B0211_B0220.h"
#include "Batches/B0221_B0230.h"
#include "Batches/B0231_B0240.h"

// ---- 第四轮 10 批次 Bridge 分组头（每批 8 个类型）----
#include "Batches/B0241_B0250.h"
