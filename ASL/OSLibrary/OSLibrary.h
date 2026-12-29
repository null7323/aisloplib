#pragma once

// ============================================================================
//  ASL/OSLibrary/OSLibrary.h
//  OSLibrary 汇总头 —— 操作系统原生能力的封装层
//
//  这里的东西和 .NET BCL 的托管类型不是一回事：它们是"把某个平台的原生
//  接口整理成符合本库风格的样子"。所以单独开一个命名空间，
//  而不是塞进 ASL::Runtime / ASL::IO：
//    * 平台相关的类型不会污染跨平台模块；
//    * 用户一眼就能看出"这段代码不可移植"；
//    * 关闭 ASL_ENABLE_PLATFORM_BINDINGS 时整个层消失，其余模块照常编译。
//
//  当前包含
//  --------------------------------------------------------------------------
//    Windows   Win32 API 薄封装（句柄 / 系统信息 / 卷 / 进程 / 内核对象 /
//              剪贴板 / Shell / 对话框），见 Windows/WindowsApi.h
//    ExecutableMemory  可执行内存（W^X 分配/切换、指令缓存刷新），
//              跨平台门面，Windows 走 VirtualAlloc，POSIX 走 mmap
// ============================================================================

#include "../Core/Features.h"

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
    #include "Windows/WindowsApi.h"
    #include "Windows/InputDevices.h"
    #include "Windows/Windowing.h"
#include "SysInfoPerfKernels.h"
#endif

#include "ExecutableMemory.h"
