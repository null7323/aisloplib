#pragma once

// ============================================================================
//  ASL/Core/Features.h
//  可选模块开关
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 有些命名空间天然绑平台或绑重量级依赖（绘图、音频、窗口……），
//     它们在嵌入式 / 无 GUI 环境里毫无意义，还会拖入额外系统库。
//     这里用宏把它们做成"可选编译单元"：
//         ASL_ENABLE_PLATFORM_BINDINGS   平台绑定模块总开关（默认 1）
//         ASL_ENABLE_DRAWING             System.Drawing 子集（默认跟随总开关）
//         ASL_ENABLE_MEDIA               System.Media 子集（默认跟随总开关）
//         ASL_ENABLE_GRAPHICS            GPU 图形抽象 + WPF 风格 UI（默认跟随总开关）
//         ASL_ENABLE_WINDOWS_API         ASL::OSLibrary::Windows 薄封装（默认跟随总开关，
//                                        且只在 Windows 上开启）
//  2. 关闭方式（任选其一）：
//         - 编译期定义：-DASL_ENABLE_DRAWING=0
//         - 或者只定义 -DASL_ENABLE_PLATFORM_BINDINGS=0 一次性关掉全部
//     关闭后对应的头文件仍然可以安全包含（内容会被整体跳过），
//     因此不会出现"某处 #include 了但没定义符号"的链接错误。
//  3. 这些宏只影响"有没有这个命名空间"，不影响核心库的任何行为。
//  4. 另有「Windows 宏卫生」开关，与模块开关相互独立：
//         ASL_WINDOWS_KEEP_ANSI_MAPPING=1   保留 windows.h 的 A/W 映射宏
//         ASL_WINDOWS_STRIP_ANSI_MAPPING=0  同上（旧拼写，兼容保留）
//     默认两档宏都清理；详见 ASL/Internal/WindowsAnsiMapping.h。
// ============================================================================

#include "Types.h"

// ----------------------------------------------------------------------------
// 总开关：桌面平台默认开启
// ----------------------------------------------------------------------------
#ifndef ASL_ENABLE_PLATFORM_BINDINGS
    #if ASL_PLATFORM_WINDOWS || ASL_PLATFORM_POSIX
        #define ASL_ENABLE_PLATFORM_BINDINGS 1
    #else
        #define ASL_ENABLE_PLATFORM_BINDINGS 0
    #endif
#endif

// ----------------------------------------------------------------------------
// 各模块开关
// ----------------------------------------------------------------------------
#ifndef ASL_ENABLE_DRAWING
    #define ASL_ENABLE_DRAWING ASL_ENABLE_PLATFORM_BINDINGS
#ifndef ASL_ENABLE_OPENGL
#define ASL_ENABLE_OPENGL 0
#endif
#endif

#ifndef ASL_ENABLE_MEDIA
    #define ASL_ENABLE_MEDIA ASL_ENABLE_PLATFORM_BINDINGS
#endif

// 图形模块：核心（类型/设备抽象/UI 布局与控件）本身跨平台，
// 但三个后端分别依赖 D3D11 / WGL / Vulkan 运行时，因此跟随平台总开关。
// 注意：后端头文件不在汇总头里，需要显式包含（见 Graphics/Graphics.h 说明）。
#ifndef ASL_ENABLE_GRAPHICS
    #define ASL_ENABLE_GRAPHICS ASL_ENABLE_PLATFORM_BINDINGS
#endif

#if !defined(ASL_ENABLE_WINDOWS_API)
    #if ASL_PLATFORM_WINDOWS && ASL_ENABLE_PLATFORM_BINDINGS
        #define ASL_ENABLE_WINDOWS_API 1
    #else
        #define ASL_ENABLE_WINDOWS_API 0
    #endif
#endif

// ----------------------------------------------------------------------------
// 编译期提示：让 "为什么这个类型不存在" 有迹可循
// ----------------------------------------------------------------------------
#if ASL_ENABLE_DRAWING
    #define ASL_DRAWING_AVAILABLE 1
#else
    #define ASL_DRAWING_AVAILABLE 0
#endif

#if ASL_ENABLE_MEDIA
    #define ASL_MEDIA_AVAILABLE 1
#else
    #define ASL_MEDIA_AVAILABLE 0
#endif

#if ASL_ENABLE_WINDOWS_API
    #define ASL_WINDOWS_API_AVAILABLE 1
#else
    #define ASL_WINDOWS_API_AVAILABLE 0
#endif

#if ASL_ENABLE_GRAPHICS
    #define ASL_GRAPHICS_AVAILABLE 1
#else
    #define ASL_GRAPHICS_AVAILABLE 0
#endif
