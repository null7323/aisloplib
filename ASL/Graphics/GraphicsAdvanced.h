#pragma once

// ============================================================================
//  ASL/Graphics/GraphicsAdvanced.h
//  GPU 后端"进阶层"聚合入口：按需包含，不进入 Graphics.h / ASL.h
//
//  为什么单独成头
//  --------------------------------------------------------------------------
//  Graphics.h 只保留后端中立的抽象层与 UI 层。下列头各自引入重量级平台 SDK
//  （d3d11.h / d3d12.h / d3d9.h / opengl32.dll 的导入声明），而且 OpenGL 4.6
//  这一层**需要链接 opengl32.lib**：把它们塞进总入口会让所有只用 UI 布局的 TU
//  都背上平台依赖与链接代价。需要时用本头一次性引入，或逐个包含具体头。
//
//  内容
//  --------------------------------------------------------------------------
//    Direct3D11/D3D11Compute.h   计算着色器、结构化缓冲、UAV 纹理、派发与能力查询
//    Direct3D11/D3D11Advanced.h  输入布局/反射/GS/MRT/立方体与体纹理/遮挡查询/MSAA
//    Direct3D12/D3D12Advanced.h  描述符分配器、根签名构建器、屏障批处理、帧环、
//                                时间戳与遮挡查询、上传/回读缓冲、状态跟踪
//    Direct3D9/D3D9Advanced.h    顶点声明、状态块、RT、遮挡查询、CTAB 解析、
//                                多采样与设备丢失处理
//    OpenGL/Gl46.h               OpenGL 4.6 Core：链接式 GL 1.1/WGL 入口 +
//                                wglGetProcAddress 装载的 4.6 函数表 +
//                                4.6 上下文请求 + DSA/计算/同步/查询/调试包装
//
//  平台与开关
//  --------------------------------------------------------------------------
//  D3D 头在 #if ASL_PLATFORM_WINDOWS 内有效；Gl46.h 额外要求
//  ASL_ENABLE_OPENGL=1（默认 0）。启用后必须链接 opengl32.lib：
//    * MSVC / clang-cl：Gl46.h 内的 #pragma comment(lib, "opengl32.lib") 已处理；
//    * 其它 clang / GCC 命令行驱动：加 -lopengl32。
//  本仓库的 build.sh 与 tests/ASL_Tests.vcxproj 已经带上该链接项。
// ============================================================================

#include "Direct3D11/D3D11Compute.h"
#include "Direct3D11/D3D11Advanced.h"
#include "Direct3D11/D3D11Tessellation.h"
#include "Direct3D12/D3D12Advanced.h"
#include "Direct3D12/D3D12Workloads.h"
#include "Direct3D9/D3D9Advanced.h"
#include "OpenGL/Gl46.h"
