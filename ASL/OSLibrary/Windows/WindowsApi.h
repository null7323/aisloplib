#pragma once

// ============================================================================
//  ASL/OSLibrary/Windows/WindowsApi.h
//  ASL::OSLibrary::Windows 汇总头
//
//  这个命名空间放的是"Windows 原生能力的薄封装"：Win32 API 本身还在，
//  但用 C++ 的方式重新组织了一遍——RAII 句柄、异常/错误码双通道、
//  强类型枚举、UTF-8 字符串接口，并且**不把 windows.h 的宏带进来**。
//
//  模块划分
//  --------------------------------------------------------------------------
//    Error              错误码 → 文本、Win32Exception、HRESULT 换算
//    Handles            句柄的 RAII（CloseHandle / FindClose / RegCloseKey / FreeLibrary）
//    SystemInformation  OS 版本、机器名、内存、屏幕、系统目录、系统性能计数
//    Environment        环境变量枚举、大小写不敏感查询与 %VAR% 展开
//    Memory             虚拟内存：保留 / 提交 / 保护 / 查询 / 工作集（VirtualBuffer）
//    Volumes            驱动器枚举、卷类型/标签/容量
//    NetworkInterfaces  网络接口枚举（名称/类型/MTU/速率/MAC/IPv4）
//    Certificates       系统证书存储只读枚举（主题/颁发者/指纹/有效期）
//    Processes          进程枚举/控制、令牌身份与完整性级别
//    KernelObjects      跨进程命名 Event / Mutex / Semaphore
//    NamedPipe          命名管道（服务端 / 客户端，字节流与消息流）
//    ConsoleScreen      屏幕缓冲区：颜色 / 光标 / 尺寸 / 标题 / 清屏 / VT
//    Clipboard          剪贴板文本读写与格式枚举
//    Shell              已知文件夹、ShellExecute、资源管理器、回收站
//    Modules            动态库加载/卸载、符号解析、模块枚举、导出表与地址归属
//    Dialogs            MessageBox 与提示音
//    Registry           注册表键和值的 RAII 访问
//
//  设计约定
//  --------------------------------------------------------------------------
//  1. 命名空间是 ASL::OSLibrary::Windows，**不再嵌套** Win32 的名字；
//     公开类型名避开 Win32 的通用词（例如用 ShellIntegration 而不是 Shell，
//     因为 shldisp.h 在全局命名空间里 typedef 了一个 Shell）。
//  2. 公开接口只出现 ASL 自己的类型：String / UInt32 / UInt64 / bool / void*，
//     不出现 HANDLE / DWORD / BOOL / LPWSTR。
//  3. 句柄统一 void*，用 UniqueHandle 管理生命周期。
//  4. 失败处理分两档：查询类返回 bool / 空串（失败是常态），
//     操作类抛 Win32Exception 或返回 false（调用方选择）。
//  5. 宏卫生分两档，最终结果是：包含 ASL 之后 TU 里既没有通用名宏，
//     也没有 ANSI/WIDE 映射宏，用户代码不会被静默改写。
//     · 通用名（min / max / small / interface / ERROR / 1 / 0 /
//       DELETE / IN / OUT …）由 Internal/StripWindowsMacros.h 在聚合头
//       末尾清理——放在末尾是因为库内较老的模块仍直接使用 1/0。
//     · 映射宏（CreateFile → CreateFileA/W 等 243 个）由
//       Internal/WindowsAnsiMapping.h 在**每个** #include <windows.h>
//       之后立刻清理。必须在声明之前清，否则 ASL 里同名的公开成员
//       （Path::GetTempPath / Directory::CreateDirectory /
//       SequencePosition::GetObject …）会在 ANSI TU 里叫 ...A、
//       在 Unicode TU 里叫 ...W，构成 ODR 违规。
//     库内 Win32 调用一律显式写 ...A / ...W，所以清理不改变任何语义。
//     若你自己的代码依赖 CreateFile(...) 这类隐式映射，定义
//     ASL_WINDOWS_KEEP_ANSI_MAPPING=1 保留（此时需保证所有 TU 的
//     UNICODE 设置一致）。
//  6. <windows.h> 以 WIN32_LEAN_AND_MEAN + NOMINMAX 引入，避免把旧
//     <winsock.h> 拉进来与 ASL/Network 需要的 <winsock2.h> 冲突。
//     若你自己的代码要在包含 ASL 之前先包含 <windows.h>，请同样先定义
//     WIN32_LEAN_AND_MEAN（或先包含 <winsock2.h> 再包含 <windows.h>）——
//     这是 Windows SDK 的固有约束，事后无法补救。
//  7. 用户 TU 先包含过 <windows.h> 也没关系：Core/Types.h 与每个
//     windows.h 引入点都会提前撤掉 min / max / small / interface，
//     不会让 std::numeric_limits<>::max() 这类限定名被宏改写。
//
//  链接依赖（Windows）
//  --------------------------------------------------------------------------
//    kernel32 user32 advapi32 shell32 ole32 uuid userenv psapi crypt32
//
//  用法
//  --------------------------------------------------------------------------
//      #include "ASL/OSLibrary/Windows/WindowsApi.h"
//      using namespace ASL::OSLibrary::Windows;
//
//      const auto version = SystemInformation::OsVersion();
//      std::printf("%s %s\n", version.ProductName.CStr(), version.VersionString.CStr());
//
//      for (const auto& volume : Volumes::GetVolumes())
//      {
//          std::printf("%s %s %.1f%%\n", volume.RootPath.CStr(),
//                      ToString(volume.Type), volume.UsageRatio() * 100.0);
//      }
// ============================================================================

#include "../../Core/Features.h"

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API

    #include "Error.h"
    #include "Handles.h"
    #include "SystemInformation.h"
    #include "Environment.h"
    #include "Memory.h"
    #include "Volumes.h"
    #include "NetworkInterfaces.h"
    #include "Certificates.h"
    #include "Processes.h"
    #include "Services.h"
    #include "SharedMemory.h"
    #include "FileVersion.h"
    #include "SyncWait.h"
    #include "KernelObjects.h"
    #include "NamedPipe.h"
    #include "ConsoleScreen.h"
    #include "Clipboard.h"
    #include "Shell.h"
    #include "Modules.h"
    #include "Dialogs.h"
    #include "Registry.h"

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
