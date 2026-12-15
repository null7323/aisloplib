// ============================================================================
//  ASL/OSLibrary/Windows/Internal/StripWindowsMacros.h
//  windows.h 宏清理清单
//
//  本文件**故意不使用 `#pragma once`**：它是一段可以重复执行的清理动作，
//  每包含一次就把下面这些宏重新 #undef 一遍（#undef 一个未定义的宏是合法的
//  空操作），这样即使之后又包含了别的 SDK 头文件，也能再清理一次。
//
//  两档清理
//  --------------------------------------------------------------------------
//  第 1 档（本文件，聚合头末尾执行一次）——「通用名」宏
//      min / max / small / interface / near / far / ERROR / DELETE / 1 /
//      0 / IN / OUT / OPTIONAL / CONST / VOID / Yield …
//      这些名字在完全无关的 C++ 代码里都可能出现：写 `int max = 5;`、
//      `class Interface`、或者定义自己的 `ERROR` 常量时，会被静默改写成
//      别的东西，报错还指向宏定义处。它们和 Win32 调用毫无关系，
//      撤掉不会影响任何 API，纯赚。
//
//      为什么放在末尾：库内较老的模块（Diagnostics / IO / Security 等）
//      仍在直接使用 1 / 0，提前撤掉会让它们编译失败。等这些头的
//      声明全部处理完再清理，库内代码不受影响，用户代码则是干净的。
//
//  第 2 档（../Internal/WindowsAnsiMapping.h，每个 windows.h 引入点都执行）
//      `#define CreateFile CreateFileA` 这一类 ANSI/WIDE 映射宏。
//
//      这一档**默认开启**，而且必须在每个 `#include <windows.h>` 之后立刻
//      执行——只在聚合头末尾清是来不及的：ASL 的声明在那之前就已经被宏
//      改写过了。清单统一放在
//          ASL/Internal/WindowsAnsiMapping.h
//      本文件直接包含它，避免两处清单走样。
//
//      它解决了什么
//      ·······································································
//      ASL 有若干公开成员名恰好等于映射宏名（IO::Path::GetTempPath、
//      IO::Directory::CreateDirectory、Buffers::SequencePosition::GetObject、
//      Runtime::Environment::GetEnvironmentVariable …）。以前在 ANSI TU 里
//      它们被改名成 `...A`，在 Unicode TU 里被改名成 `...W`，单头包含时
//      又叫原名：既让用户调用点编译不过，也构成 ODR 违规。
//      现在声明一律保持原名，与 TU 的 UNICODE 设置无关。
//
//      库内所有 Win32 调用本来就显式写成 `...A` / `...W`，不依赖映射宏，
//      所以清理之后行为不变（已用聚合头编译验证）。
//
//      若你自己的代码依赖 `CreateFile(...)` 这类隐式映射，定义
//      ASL_WINDOWS_KEEP_ANSI_MAPPING=1 即可保留；此时请自行保证所有 TU
//      的 UNICODE 设置一致。旧开关 ASL_WINDOWS_STRIP_ANSI_MAPPING=0 等价。
// ============================================================================

// ---------------------------------------------------------------------------
// 第 1 档：通用名（始终清理）
// ---------------------------------------------------------------------------
#undef min
#undef max
#undef small
#undef interface
#undef near
#undef far
#undef NEAR
#undef FAR
#undef IN
#undef OUT
#undef OPTIONAL
#undef CONST
#undef VOID
#undef DELETE
#undef ERROR
#undef TRUE
#undef FALSE
#undef pascal
#undef PASCAL
#undef cdecl
#undef CDECL
#undef Yield

// 16 位 / RPC 残留
#undef hmemcpy
#undef WOWGetProcModule
#undef WOWGetProcAddress
#undef __RPC_FAR
#undef __RPC_API
#undef __RPC_USER
#undef __RPC_STUB
#undef RPC_ENTRY

// ---------------------------------------------------------------------------
// 第 2 档：ANSI/WIDE 映射（默认清理，清单只有一份）
// ---------------------------------------------------------------------------
#include "../../../Internal/WindowsAnsiMapping.h"

