#pragma once

// ============================================================================
//  ASL/Graphics/OpenGL/Gl46.h
//  OpenGL 4.6 Core 层：**链接 opengl32.lib** + 运行期装载 1.2 以上入口
//
//  与同目录另外两个头的关系
//  --------------------------------------------------------------------------
//  * OpenGLBackend.h：运行时 LoadLibraryA("opengl32.dll") 取导出，完全不链接
//    GL 库，覆盖到 3.3 左右，定位是「零链接依赖的离屏后端」。
//  * GlContext.h：把装载策略交给窗口系统（用户注入 Loader 回调）的 4.6 表，
//    外加一组 DSA RAII 包装，定位是「宿主自己管入口地址」。
//  * 本头：显式链接的 4.6 层。1.1 与 WGL 直接声明为 __declspec(dllimport)，
//    由 opengl32.lib 解析；1.2 以上仍只能走 wglGetProcAddress —— 这不是偷懒，
//    而是 WGL 的硬规矩：opengl32.dll 的导出表只有 GL 1.1（实测 opengl32.lib
//    里 glGenBuffers / glCreateShader / glBindBuffer 全部不存在），
//    驱动把现代入口挂在 ICD 上，只有 wglGetProcAddress 能问到。
//
//  为什么要"必须链接"
//  --------------------------------------------------------------------------
//  直接调用 glGetString / glClear / glViewport 这类 1.1 入口时，链接器必须
//  在导入库里找到符号；这既是 API 契约的一部分（缺失即链接失败，而不是运行
//  到一半才空指针），也让调用点保持零开销。现代入口要按上下文装载，代价是
//  一次 wglGetProcAddress 的字符串查找，故只在 Load() 里做一次。
//
//  上下文与线程
//  --------------------------------------------------------------------------
//  OpenGL 的当前上下文是**线程绑定**的全局状态：GlContext46 只能在创建它的
//  线程上 MakeCurrent，其他线程要用必须各自 Create（或显式迁移并在新线程
//  MakeCurrent）。所有 RAII 对象和 Gl46Procs 都假定"调用时当前线程已有
//  上下文"，违反这一条时对象会退化为空句柄而不是崩溃。
//
//  失败语义
//  --------------------------------------------------------------------------
//  除标准库容器分配外不抛异常：能失败的都返回 bool + 输出参数，RAII 析构
//  永不失败；入口缺失时函数指针为 nullptr，调用方由 IsComplete() /
//  FirstMissing() 提前判定。
// ============================================================================

#include "../../Core/Features.h"

#if ASL_ENABLE_OPENGL && ASL_PLATFORM_WINDOWS

    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #ifndef WINVER
        #define WINVER 0x0A00
    #endif

    #include <windows.h>
    #include "../../Internal/WindowsAnsiMapping.h"
    #include "../../OSLibrary/Windows/Internal/StripWindowsMacros.h"

    #include "../../Core/Types.h"
    #include "../../String.h"
    #include "../../Collections/List.h"

    #include <cstddef>
    #include <cstdint>
    #include <cstdio>
    #include <cstring>

// ----------------------------------------------------------------------------
// 链接开关
//  1（默认）：1.1 入口走 __declspec(dllimport)，链接期解析，调用点零开销。
//  0        ：1.1 入口也改成 wglGetProcAddress 装载，用于"宿主自己提供实现"
//             （例如把 GL 转发到另一个进程 / 假 GL 做单测）。注意 WGL 本身
//             仍然来自 opengl32，任何模式下都得链接它。
// ----------------------------------------------------------------------------
#ifndef ASL_GL_LINK_OPENGL32
    #define ASL_GL_LINK_OPENGL32 1
#endif

#if ASL_GL_LINK_OPENGL32 && defined(_MSC_VER)
    #pragma comment(lib, "opengl32.lib")
#endif

    /// <summary>Windows 上 GL 与 WGL 的调用约定；x64 下被忽略但显式写出以便对齐 ABI 文档。</summary>
    #define ASL_GL46_CALL __stdcall

// ============================================================================
//  链接式声明：GL 1.1 与 WGL
//
//  声明放在**全局命名空间**（和所有真实 GL 头一致），调用方写 glGetString(...)
//  就能直接用，不必加命名空间前缀。这些名字在 opengl32.lib 里真实存在
//  （x64 无修饰名，x86 为 _name@N），声明成 dllimport 后调用点直接走 IAT。
//
//  **本块刻意不包含** glGenBuffers / glCreateShader / glBindBuffer 等 2.0 以上
//  名字：它们不在 opengl32.dll 的导出表里（实测 opengl32.lib 仅有 GL 1.1 的
//  300 余个符号），写成 dllimport 只会变成链接期未解析符号。现代入口一律由
//  Gl46Procs 通过 wglGetProcAddress 装载。
// ============================================================================
extern "C"
{
    // ---- 状态与信息 -----------------------------------------------------------
    __declspec(dllimport) const unsigned char* ASL_GL46_CALL glGetString(unsigned int name);
    __declspec(dllimport) unsigned int ASL_GL46_CALL glGetError(void);
    __declspec(dllimport) void ASL_GL46_CALL glGetIntegerv(unsigned int pname, int* data);
    __declspec(dllimport) void ASL_GL46_CALL glGetFloatv(unsigned int pname, float* data);

    // ---- 帧与视口 -------------------------------------------------------------
    __declspec(dllimport) void ASL_GL46_CALL glViewport(int x, int y, int width, int height);
    __declspec(dllimport) void ASL_GL46_CALL glScissor(int x, int y, int width, int height);
    __declspec(dllimport) void ASL_GL46_CALL glClear(unsigned int mask);
    __declspec(dllimport) void ASL_GL46_CALL glClearColor(float red, float green, float blue, float alpha);
    __declspec(dllimport) void ASL_GL46_CALL glClearDepth(double depth);
    __declspec(dllimport) void ASL_GL46_CALL glFinish(void);
    __declspec(dllimport) void ASL_GL46_CALL glFlush(void);

    // ---- 固定状态开关 ---------------------------------------------------------
    __declspec(dllimport) void ASL_GL46_CALL glEnable(unsigned int capability);
    __declspec(dllimport) void ASL_GL46_CALL glDisable(unsigned int capability);
    __declspec(dllimport) void ASL_GL46_CALL glBlendFunc(unsigned int source, unsigned int destination);
    __declspec(dllimport) void ASL_GL46_CALL glDepthFunc(unsigned int func);
    __declspec(dllimport) void ASL_GL46_CALL glDepthMask(unsigned char flag);
    __declspec(dllimport) void ASL_GL46_CALL glCullFace(unsigned int mode);
    __declspec(dllimport) void ASL_GL46_CALL glFrontFace(unsigned int mode);
    __declspec(dllimport) void ASL_GL46_CALL glPolygonMode(unsigned int face, unsigned int mode);
    __declspec(dllimport) void ASL_GL46_CALL glPixelStorei(unsigned int pname, int param);

    // ---- 像素读写 -------------------------------------------------------------
    __declspec(dllimport) void ASL_GL46_CALL glReadPixels(int x, int y, int width, int height,
                                                          unsigned int format, unsigned int type, void* pixels);
    __declspec(dllimport) void ASL_GL46_CALL glReadBuffer(unsigned int mode);
    __declspec(dllimport) void ASL_GL46_CALL glDrawBuffer(unsigned int mode);

    // ---- 1.1 的两种画法 -------------------------------------------------------
    __declspec(dllimport) void ASL_GL46_CALL glDrawArrays(unsigned int mode, int first, int count);
    __declspec(dllimport) void ASL_GL46_CALL glDrawElements(unsigned int mode, int count,
                                                            unsigned int type, const void* indices);

    // ---- 1.1 纹理（DSA 不可用时的退化通道） -----------------------------------
    __declspec(dllimport) void ASL_GL46_CALL glGenTextures(int count, unsigned int* textures);
    __declspec(dllimport) void ASL_GL46_CALL glBindTexture(unsigned int target, unsigned int texture);
    __declspec(dllimport) void ASL_GL46_CALL glDeleteTextures(int count, const unsigned int* textures);
    __declspec(dllimport) void ASL_GL46_CALL glTexImage2D(unsigned int target, int level, int internalFormat,
                                                          int width, int height, int border,
                                                          unsigned int format, unsigned int type, const void* pixels);
    __declspec(dllimport) void ASL_GL46_CALL glTexSubImage2D(unsigned int target, int level, int x, int y,
                                                             int width, int height, unsigned int format,
                                                             unsigned int type, const void* pixels);
    __declspec(dllimport) void ASL_GL46_CALL glTexParameteri(unsigned int target, unsigned int pname, int param);

    // ---- WGL ------------------------------------------------------------------
    __declspec(dllimport) HGLRC ASL_GL46_CALL wglCreateContext(HDC dc);
    __declspec(dllimport) BOOL ASL_GL46_CALL wglDeleteContext(HGLRC context);
    __declspec(dllimport) BOOL ASL_GL46_CALL wglMakeCurrent(HDC dc, HGLRC context);
    __declspec(dllimport) HGLRC ASL_GL46_CALL wglGetCurrentContext(void);
    __declspec(dllimport) HDC ASL_GL46_CALL wglGetCurrentDC(void);
    __declspec(dllimport) PROC ASL_GL46_CALL wglGetProcAddress(const char* name);
}

namespace ASL::Graphics::OpenGL
{
    // ========================================================================
    //  基础类型
    //  与 GlContext.h 中的同名列逐字相同（重复的别名声明在 C++ 里合法），
    //  因此两个头可以出现在同一个 TU 里而不冲突。
    // ========================================================================
    /// <summary>别名 <c>GlEnum</c>：等价于声明中的目标类型。</summary>
    using GlEnum = unsigned int;
    /// <summary>别名 <c>GlUint</c>：等价于声明中的目标类型。</summary>
    using GlUint = unsigned int;
    /// <summary>别名 <c>GlInt</c>：等价于声明中的目标类型。</summary>
    using GlInt = int;
    /// <summary>别名 <c>GlSizei</c>：等价于声明中的目标类型。</summary>
    using GlSizei = int;
    /// <summary>别名 <c>GlBoolean</c>：等价于声明中的目标类型。</summary>
    using GlBoolean = unsigned char;
    /// <summary>别名 <c>GlFloat</c>：等价于声明中的目标类型。</summary>
    using GlFloat = float;
    /// <summary>别名 <c>GlBitfield</c>：等价于声明中的目标类型。</summary>
    using GlBitfield = unsigned int;
    /// <summary>别名 <c>GlSizeiptr</c>：等价于声明中的目标类型。</summary>
    using GlSizeiptr = std::ptrdiff_t;
    /// <summary>别名 <c>GlIntptr</c>：等价于声明中的目标类型。</summary>
    using GlIntptr = std::ptrdiff_t;
    /// <summary>别名 <c>GlChar</c>：等价于声明中的目标类型。</summary>
    using GlChar = char;
    /// <summary>别名 <c>GlUint64</c>：等价于声明中的目标类型。</summary>
    using GlUint64 = unsigned long long;
    /// <summary>GLsync 在 ABI 上是不透明指针；只用于 glFenceSync / glClientWaitSync 往返传递。</summary>
    using GlSync = void*;

    // ========================================================================
    //  常量
    //  全部放在 Gl46Const 里，而不是宏：本头不包含 GL/gl.h（它会把 GL_* 定义
    //  成宏并与这里的名字打架，且只声明到 1.1），所以常量必须自带一份。
    //  命名取 PascalCase，与 GlContext.h 的 GlConstants 风格一致。
    // ========================================================================
    namespace Gl46Const
    {
        // ---- 上下文与设备信息 -------------------------------------------------
        /// <summary>字段 <c>Vendor</c>：保存所属类型的状态。</summary>
        constexpr GlEnum Vendor = 0x1F00u;
        /// <summary>字段 <c>Renderer</c>：保存所属类型的状态。</summary>
        constexpr GlEnum Renderer = 0x1F01u;
        /// <summary>字段 <c>Version</c>：保存所属类型的状态。</summary>
        constexpr GlEnum Version = 0x1F02u;
        /// <summary>字段 <c>Extensions</c>：保存所属类型的状态。</summary>
        constexpr GlEnum Extensions = 0x1F03u;
        /// <summary>字段 <c>ShadingLanguageVersion</c>：保存所属类型的状态。</summary>
        constexpr GlEnum ShadingLanguageVersion = 0x8B8Cu;
        /// <summary>字段 <c>MajorVersion</c>：保存所属类型的状态。</summary>
        constexpr GlEnum MajorVersion = 0x821Bu;
        /// <summary>字段 <c>MinorVersion</c>：保存所属类型的状态。</summary>
        constexpr GlEnum MinorVersion = 0x821Cu;
        /// <summary>字段 <c>NumExtensions</c>：保存所属类型的状态。</summary>
        constexpr GlEnum NumExtensions = 0x821Du;

        // ---- 能力上限 ---------------------------------------------------------
        /// <summary>字段 <c>MaxShaderStorageBlockSize</c>：保存所属类型的状态。</summary>
        constexpr GlEnum MaxShaderStorageBlockSize = 0x90DEu;
        /// <summary>字段 <c>MaxComputeWorkGroupInvocations</c>：保存所属类型的状态。</summary>
        constexpr GlEnum MaxComputeWorkGroupInvocations = 0x90EBu;
        /// <summary>字段 <c>MaxComputeWorkGroupCount</c>：保存所属类型的状态。</summary>
        constexpr GlEnum MaxComputeWorkGroupCount = 0x91BEu;
        /// <summary>字段 <c>MaxComputeWorkGroupSize</c>：保存所属类型的状态。</summary>
        constexpr GlEnum MaxComputeWorkGroupSize = 0x91BFu;
        /// <summary>字段 <c>MaxTextureSize</c>：保存所属类型的状态。</summary>
        constexpr GlEnum MaxTextureSize = 0x0D33u;
        /// <summary>字段 <c>MaxSamples</c>：保存所属类型的状态。</summary>
        constexpr GlEnum MaxSamples = 0x8D57u;
        /// <summary>4.6 核心化后的各向异性上限查询名（与 GL_TEXTURE_MAX_ANISOTROPY 同值）。</summary>
        constexpr GlEnum MaxTextureMaxAnisotropy = 0x84FFu;

        // ---- 枚举（只列本头用得到的） -----------------------------------------
        /// <summary>字段 <c>NoError</c>：保存所属类型的状态。</summary>
        constexpr GlEnum NoError = 0x0000u;
        /// <summary>字段 <c>InvalidEnum</c>：保存所属类型的状态。</summary>
        constexpr GlEnum InvalidEnum = 0x0500u;
        /// <summary>字段 <c>InvalidValue</c>：保存所属类型的状态。</summary>
        constexpr GlEnum InvalidValue = 0x0501u;
        /// <summary>字段 <c>InvalidOperation</c>：保存所属类型的状态。</summary>
        constexpr GlEnum InvalidOperation = 0x0502u;
        /// <summary>字段 <c>OutOfMemory</c>：保存所属类型的状态。</summary>
        constexpr GlEnum OutOfMemory = 0x0505u;

        /// <summary>字段 <c>Triangles</c>：保存所属类型的状态。</summary>
        constexpr GlEnum Triangles = 0x0004u;
        /// <summary>字段 <c>Float</c>：保存所属类型的状态。</summary>
        constexpr GlEnum Float = 0x1406u;
        /// <summary>字段 <c>UnsignedByte</c>：保存所属类型的状态。</summary>
        constexpr GlEnum UnsignedByte = 0x1401u;
        /// <summary>字段 <c>Rgba</c>：保存所属类型的状态。</summary>
        constexpr GlEnum Rgba = 0x1908u;
        /// <summary>字段 <c>Rgba8</c>：保存所属类型的状态。</summary>
        constexpr GlEnum Rgba8 = 0x8058u;
        /// <summary>字段 <c>Texture2d</c>：保存所属类型的状态。</summary>
        constexpr GlEnum Texture2d = 0x0DE1u;
        /// <summary>字段 <c>Texture0</c>：保存所属类型的状态。</summary>
        constexpr GlEnum Texture0 = 0x84C0u;
        /// <summary>字段 <c>TextureMinFilter</c>：保存所属类型的状态。</summary>
        constexpr GlEnum TextureMinFilter = 0x2801u;
        /// <summary>字段 <c>TextureMagFilter</c>：保存所属类型的状态。</summary>
        constexpr GlEnum TextureMagFilter = 0x2800u;
        /// <summary>字段 <c>TextureWrapS</c>：保存所属类型的状态。</summary>
        constexpr GlEnum TextureWrapS = 0x2802u;
        /// <summary>字段 <c>TextureWrapT</c>：保存所属类型的状态。</summary>
        constexpr GlEnum TextureWrapT = 0x2803u;
        /// <summary>字段 <c>Nearest</c>：保存所属类型的状态。</summary>
        constexpr GlEnum Nearest = 0x2600u;
        /// <summary>字段 <c>Linear</c>：保存所属类型的状态。</summary>
        constexpr GlEnum Linear = 0x2601u;
        /// <summary>字段 <c>ClampToEdge</c>：保存所属类型的状态。</summary>
        constexpr GlEnum ClampToEdge = 0x812Fu;
        /// <summary>字段 <c>Repeat</c>：保存所属类型的状态。</summary>
        constexpr GlEnum Repeat = 0x2901u;

        /// <summary>字段 <c>ArrayBuffer</c>：保存所属类型的状态。</summary>
        constexpr GlEnum ArrayBuffer = 0x8892u;
        /// <summary>字段 <c>ElementArrayBuffer</c>：保存所属类型的状态。</summary>
        constexpr GlEnum ElementArrayBuffer = 0x8893u;
        /// <summary>字段 <c>UniformBuffer</c>：保存所属类型的状态。</summary>
        constexpr GlEnum UniformBuffer = 0x8A11u;
        /// <summary>字段 <c>ShaderStorageBuffer</c>：保存所属类型的状态。</summary>
        constexpr GlEnum ShaderStorageBuffer = 0x90D2u;
        /// <summary>字段 <c>DispatchIndirectBuffer</c>：保存所属类型的状态。</summary>
        constexpr GlEnum DispatchIndirectBuffer = 0x90EEu;
        /// <summary>字段 <c>StaticDraw</c>：保存所属类型的状态。</summary>
        constexpr GlEnum StaticDraw = 0x88E4u;

        /// <summary>字段 <c>Framebuffer</c>：保存所属类型的状态。</summary>
        constexpr GlEnum Framebuffer = 0x8D40u;
        /// <summary>字段 <c>FramebufferComplete</c>：保存所属类型的状态。</summary>
        constexpr GlEnum FramebufferComplete = 0x8CD5u;
        /// <summary>字段 <c>ColorAttachment0</c>：保存所属类型的状态。</summary>
        constexpr GlEnum ColorAttachment0 = 0x8CE0u;
        /// <summary>字段 <c>DepthAttachment</c>：保存所属类型的状态。</summary>
        constexpr GlEnum DepthAttachment = 0x8D00u;

        /// <summary>字段 <c>VertexShader</c>：保存所属类型的状态。</summary>
        constexpr GlEnum VertexShader = 0x8B31u;
        /// <summary>字段 <c>FragmentShader</c>：保存所属类型的状态。</summary>
        constexpr GlEnum FragmentShader = 0x8B30u;
        /// <summary>字段 <c>CompileStatus</c>：保存所属类型的状态。</summary>
        constexpr GlEnum CompileStatus = 0x8B81u;
        /// <summary>字段 <c>LinkStatus</c>：保存所属类型的状态。</summary>
        constexpr GlEnum LinkStatus = 0x8B82u;
        /// <summary>字段 <c>InfoLogLength</c>：保存所属类型的状态。</summary>
        constexpr GlEnum InfoLogLength = 0x8B84u;
        /// <summary>字段 <c>ShaderStorageBlock</c>：保存所属类型的状态。</summary>
        constexpr GlEnum ShaderStorageBlock = 0x92DDu;

        // ---- 缓冲映射位 -------------------------------------------------------
        /// <summary>字段 <c>MapReadBit</c>：保存所属类型的状态。</summary>
        constexpr GlBitfield MapReadBit = 0x0001u;
        /// <summary>字段 <c>MapWriteBit</c>：保存所属类型的状态。</summary>
        constexpr GlBitfield MapWriteBit = 0x0002u;
        /// <summary>字段 <c>MapPersistentBit</c>：保存所属类型的状态。</summary>
        constexpr GlBitfield MapPersistentBit = 0x0040u;
        /// <summary>字段 <c>MapCoherentBit</c>：保存所属类型的状态。</summary>
        constexpr GlBitfield MapCoherentBit = 0x0080u;
        /// <summary>字段 <c>DynamicStorageBit</c>：保存所属类型的状态。</summary>
        constexpr GlBitfield DynamicStorageBit = 0x0100u;

        // ---- 屏障位 -----------------------------------------------------------
        /// <summary>字段 <c>TextureFetchBarrierBit</c>：保存所属类型的状态。</summary>
        constexpr GlBitfield TextureFetchBarrierBit = 0x00000008u;
        /// <summary>字段 <c>ShaderStorageBarrierBit</c>：保存所属类型的状态。</summary>
        constexpr GlBitfield ShaderStorageBarrierBit = 0x00002000u;
        /// <summary>字段 <c>AllBarrierBits</c>：保存所属类型的状态。</summary>
        constexpr GlBitfield AllBarrierBits = 0xFFFFFFFFu;

        // ---- 同步 -------------------------------------------------------------
        /// <summary>字段 <c>SyncGpuCommandsComplete</c>：保存所属类型的状态。</summary>
        constexpr GlEnum SyncGpuCommandsComplete = 0x9117u;
        /// <summary>字段 <c>SyncFlushCommandsBit</c>：保存所属类型的状态。</summary>
        constexpr GlBitfield SyncFlushCommandsBit = 0x00000001u;
        /// <summary>字段 <c>AlreadySignaled</c>：保存所属类型的状态。</summary>
        constexpr GlEnum AlreadySignaled = 0x911Au;
        /// <summary>字段 <c>TimeoutExpired</c>：保存所属类型的状态。</summary>
        constexpr GlEnum TimeoutExpired = 0x911Bu;
        /// <summary>字段 <c>ConditionSatisfied</c>：保存所属类型的状态。</summary>
        constexpr GlEnum ConditionSatisfied = 0x911Cu;
        /// <summary>字段 <c>WaitFailed</c>：保存所属类型的状态。</summary>
        constexpr GlEnum WaitFailed = 0x911Du;

        // ---- 查询对象 ---------------------------------------------------------
        /// <summary>字段 <c>TimeElapsed</c>：保存所属类型的状态。</summary>
        constexpr GlEnum TimeElapsed = 0x88BFu;
        /// <summary>字段 <c>SamplesPassed</c>：保存所属类型的状态。</summary>
        constexpr GlEnum SamplesPassed = 0x8914u;
        /// <summary>字段 <c>PrimitivesGenerated</c>：保存所属类型的状态。</summary>
        constexpr GlEnum PrimitivesGenerated = 0x8D59u;
        /// <summary>字段 <c>QueryResult</c>：保存所属类型的状态。</summary>
        constexpr GlEnum QueryResult = 0x8866u;
        /// <summary>字段 <c>QueryResultAvailable</c>：保存所属类型的状态。</summary>
        constexpr GlEnum QueryResultAvailable = 0x8867u;

        // ---- 调试 -------------------------------------------------------------
        /// <summary>字段 <c>DebugOutput</c>：保存所属类型的状态。</summary>
        constexpr GlEnum DebugOutput = 0x92E0u;
        /// <summary>字段 <c>DebugOutputSynchronous</c>：保存所属类型的状态。</summary>
        constexpr GlEnum DebugOutputSynchronous = 0x8242u;
        /// <summary>字段 <c>DontCare</c>：保存所属类型的状态。</summary>
        constexpr GlEnum DontCare = 0x1100u;
        /// <summary>字段 <c>DebugSourceApplication</c>：保存所属类型的状态。</summary>
        constexpr GlEnum DebugSourceApplication = 0x824Au;

        // ---- 其它 4.5/4.6 入口参数 --------------------------------------------
        /// <summary>字段 <c>ClipOrigin</c>：保存所属类型的状态。</summary>
        constexpr GlEnum ClipOrigin = 0x935Cu;
        /// <summary>字段 <c>LowerLeft</c>：保存所属类型的状态。</summary>
        constexpr GlEnum LowerLeft = 0x8CA1u;
        /// <summary>字段 <c>UpperLeft</c>：保存所属类型的状态。</summary>
        constexpr GlEnum UpperLeft = 0x8CA2u;

        // ---- WGL_ARB_create_context -------------------------------------------
        /// <summary>字段 <c>WglContextMajorVersion</c>：保存所属类型的状态。</summary>
        constexpr int WglContextMajorVersion = 0x2091;
        /// <summary>字段 <c>WglContextMinorVersion</c>：保存所属类型的状态。</summary>
        constexpr int WglContextMinorVersion = 0x2092;
        /// <summary>字段 <c>WglContextFlags</c>：保存所属类型的状态。</summary>
        constexpr int WglContextFlags = 0x2094;
        /// <summary>字段 <c>WglContextProfileMask</c>：保存所属类型的状态。</summary>
        constexpr int WglContextProfileMask = 0x9126;
        /// <summary>字段 <c>WglContextDebugBit</c>：保存所属类型的状态。</summary>
        constexpr int WglContextDebugBit = 0x00000001;
        /// <summary>字段 <c>WglContextForwardCompatibleBit</c>：保存所属类型的状态。</summary>
        constexpr int WglContextForwardCompatibleBit = 0x00000002;
        /// <summary>字段 <c>WglContextCoreProfileBit</c>：保存所属类型的状态。</summary>
        constexpr int WglContextCoreProfileBit = 0x00000001;
        /// <summary>字段 <c>WglContextCompatibilityProfileBit</c>：保存所属类型的状态。</summary>
        constexpr int WglContextCompatibilityProfileBit = 0x00000002;

        // ---- WGL_ARB_pixel_format ---------------------------------------------
        /// <summary>字段 <c>WglDrawToWindow</c>：保存所属类型的状态。</summary>
        constexpr int WglDrawToWindow = 0x2001;
        /// <summary>字段 <c>WglSupportOpenGL</c>：保存所属类型的状态。</summary>
        constexpr int WglSupportOpenGL = 0x2010;
        /// <summary>字段 <c>WglDoubleBuffer</c>：保存所属类型的状态。</summary>
        constexpr int WglDoubleBuffer = 0x2011;
        /// <summary>字段 <c>WglPixelType</c>：保存所属类型的状态。</summary>
        constexpr int WglPixelType = 0x2013;
        /// <summary>字段 <c>WglColorBits</c>：保存所属类型的状态。</summary>
        constexpr int WglColorBits = 0x2014;
        /// <summary>字段 <c>WglDepthBits</c>：保存所属类型的状态。</summary>
        constexpr int WglDepthBits = 0x2022;
        /// <summary>字段 <c>WglStencilBits</c>：保存所属类型的状态。</summary>
        constexpr int WglStencilBits = 0x2023;
        /// <summary>字段 <c>WglTypeRgba</c>：保存所属类型的状态。</summary>
        constexpr int WglTypeRgba = 0x202B;
        /// <summary>字段 <c>WglAcceleration</c>：保存所属类型的状态。</summary>
        constexpr int WglAcceleration = 0x2003;
        /// <summary>字段 <c>WglFullAcceleration</c>：保存所属类型的状态。</summary>
        constexpr int WglFullAcceleration = 0x2027;
        /// <summary>字段 <c>WglSampleBuffers</c>：保存所属类型的状态。</summary>
        constexpr int WglSampleBuffers = 0x2041;
        /// <summary>字段 <c>WglSamples</c>：保存所属类型的状态。</summary>
        constexpr int WglSamples = 0x2042;
    }  // namespace Gl46Const

    // ========================================================================
    //  内部：装载器、WGL 扩展缓存、1.1 函数表
    //  PFN_* 与 1.1 表放在 Detail46 里，避免与 GlContext.h 的同名别名重复定义
    //  （同名的 typedef 只有在类型完全一致时才允许重复，隔离命名空间更稳）。
    // ========================================================================
    namespace Detail46
    {
        /// <summary>按名字取入口地址；失败返回 nullptr。与 GlContext::Loader 签名不同，这里返回 void*。</summary>
        using Loader = void* (*)(const char* name);

        /// <summary>把 PROC 转成 void*：走 memcpy 而不是 reinterpret_cast，避开函数指针与数据指针互转的方言差异。</summary>
        /// <param name="proc">WGL 返回的函数指针。</param>
        /// <returns>宽度相同的数据指针；proc 为空时返回 nullptr。</returns>
        inline void* ToVoidPointer(PROC proc) noexcept
        {
            void* raw = nullptr;
            static_assert(sizeof(raw) == sizeof(proc), "函数指针与数据指针宽度不同，本平台不支持该转换");
            std::memcpy(&raw, &proc, sizeof(raw));
            return raw;
        }

        /// <summary>从当前线程的上下文里取入口。</summary>
        /// <param name="name">入口名（NUL 结尾）。</param>
        /// <returns>可用地址；未装载 / 驱动返回 1/2/3/-1 哨兵值时返回 nullptr。</returns>
        /// <remarks>
        /// 驱动对"本上下文不支持的入口"有时返回 1、2、3 或 -1 而不是空指针（老 NVIDIA
        /// 的遗留行为）。这些小整数一旦被当成函数指针调用就是跳转到地址 1，因此这里
        /// 统一过滤；调用前必须已有当前上下文，否则 wglGetProcAddress 一律返回空。
        /// </remarks>
        inline void* RawLoad(const char* name) noexcept
        {
            void* raw = ToVoidPointer(::wglGetProcAddress(name));
            if (raw != nullptr && reinterpret_cast<std::intptr_t>(raw) <= 3)
            {
                return nullptr;
            }
            return raw;
        }

        /// <summary>把已装载的原始地址写进函数指针槽；空地址保持 nullptr。</summary>
        /// <param name="loader">装载器。</param>
        /// <param name="slot">函数指针槽。</param>
        /// <param name="name">入口名。</param>
        template <typename ProcType>
        inline void LoadOne(Loader loader, ProcType& slot, const char* name) noexcept
        {
            void* raw = loader(name);
            if (raw == nullptr)
            {
                slot = nullptr;
                return;
            }
            static_assert(sizeof(slot) == sizeof(raw), "函数指针与数据指针宽度不同，本平台不支持该转换");
            std::memcpy(&slot, &raw, sizeof(raw));
        }

        // ---- 函数指针类型 -----------------------------------------------------
        /// <summary>别名 <c>PFN_glGetString</c>：等价于声明中的目标类型。</summary>
        using PFN_glGetString = const unsigned char* (ASL_GL46_CALL*)(GlEnum);
        /// <summary>别名 <c>PFN_glGetIntegerv</c>：等价于声明中的目标类型。</summary>
        using PFN_glGetIntegerv = void (ASL_GL46_CALL*)(GlEnum, GlInt*);
        /// <summary>别名 <c>PFN_glGetFloatv</c>：等价于声明中的目标类型。</summary>
        using PFN_glGetFloatv = void (ASL_GL46_CALL*)(GlEnum, GlFloat*);
        /// <summary>别名 <c>PFN_glGetError</c>：等价于声明中的目标类型。</summary>
        using PFN_glGetError = GlEnum (ASL_GL46_CALL*)();
        /// <summary>别名 <c>PFN_glViewport</c>：等价于声明中的目标类型。</summary>
        using PFN_glViewport = void (ASL_GL46_CALL*)(GlInt, GlInt, GlSizei, GlSizei);
        /// <summary>别名 <c>PFN_glScissor</c>：等价于声明中的目标类型。</summary>
        using PFN_glScissor = void (ASL_GL46_CALL*)(GlInt, GlInt, GlSizei, GlSizei);
        /// <summary>别名 <c>PFN_glClear</c>：等价于声明中的目标类型。</summary>
        using PFN_glClear = void (ASL_GL46_CALL*)(GlBitfield);
        /// <summary>别名 <c>PFN_glClearColor</c>：等价于声明中的目标类型。</summary>
        using PFN_glClearColor = void (ASL_GL46_CALL*)(GlFloat, GlFloat, GlFloat, GlFloat);
        /// <summary>别名 <c>PFN_glClearDepth</c>：等价于声明中的目标类型。</summary>
        using PFN_glClearDepth = void (ASL_GL46_CALL*)(double);
        /// <summary>别名 <c>PFN_glEnable</c>：等价于声明中的目标类型。</summary>
        using PFN_glEnable = void (ASL_GL46_CALL*)(GlEnum);
        /// <summary>别名 <c>PFN_glDisable</c>：等价于声明中的目标类型。</summary>
        using PFN_glDisable = void (ASL_GL46_CALL*)(GlEnum);
        /// <summary>别名 <c>PFN_glFinish</c>：等价于声明中的目标类型。</summary>
        using PFN_glFinish = void (ASL_GL46_CALL*)();
        /// <summary>别名 <c>PFN_glFlush</c>：等价于声明中的目标类型。</summary>
        using PFN_glFlush = void (ASL_GL46_CALL*)();
        /// <summary>别名 <c>PFN_glBlendFunc</c>：等价于声明中的目标类型。</summary>
        using PFN_glBlendFunc = void (ASL_GL46_CALL*)(GlEnum, GlEnum);
        /// <summary>别名 <c>PFN_glDepthFunc</c>：等价于声明中的目标类型。</summary>
        using PFN_glDepthFunc = void (ASL_GL46_CALL*)(GlEnum);
        /// <summary>别名 <c>PFN_glDepthMask</c>：等价于声明中的目标类型。</summary>
        using PFN_glDepthMask = void (ASL_GL46_CALL*)(GlBoolean);
        /// <summary>别名 <c>PFN_glCullFace</c>：等价于声明中的目标类型。</summary>
        using PFN_glCullFace = void (ASL_GL46_CALL*)(GlEnum);
        /// <summary>别名 <c>PFN_glFrontFace</c>：等价于声明中的目标类型。</summary>
        using PFN_glFrontFace = void (ASL_GL46_CALL*)(GlEnum);
        /// <summary>别名 <c>PFN_glPolygonMode</c>：等价于声明中的目标类型。</summary>
        using PFN_glPolygonMode = void (ASL_GL46_CALL*)(GlEnum, GlEnum);
        /// <summary>别名 <c>PFN_glPixelStorei</c>：等价于声明中的目标类型。</summary>
        using PFN_glPixelStorei = void (ASL_GL46_CALL*)(GlEnum, GlInt);
        /// <summary>别名 <c>PFN_glReadPixels</c>：等价于声明中的目标类型。</summary>
        using PFN_glReadPixels = void (ASL_GL46_CALL*)(GlInt, GlInt, GlSizei, GlSizei, GlEnum, GlEnum, void*);
        /// <summary>别名 <c>PFN_glReadBuffer</c>：等价于声明中的目标类型。</summary>
        using PFN_glReadBuffer = void (ASL_GL46_CALL*)(GlEnum);
        /// <summary>别名 <c>PFN_glDrawBuffer</c>：等价于声明中的目标类型。</summary>
        using PFN_glDrawBuffer = void (ASL_GL46_CALL*)(GlEnum);
        /// <summary>别名 <c>PFN_glDrawArrays</c>：等价于声明中的目标类型。</summary>
        using PFN_glDrawArrays = void (ASL_GL46_CALL*)(GlEnum, GlInt, GlSizei);
        /// <summary>别名 <c>PFN_glDrawElements</c>：等价于声明中的目标类型。</summary>
        using PFN_glDrawElements = void (ASL_GL46_CALL*)(GlEnum, GlSizei, GlEnum, const void*);
        /// <summary>别名 <c>PFN_glGenTextures</c>：等价于声明中的目标类型。</summary>
        using PFN_glGenTextures = void (ASL_GL46_CALL*)(GlSizei, GlUint*);
        /// <summary>别名 <c>PFN_glBindTexture</c>：等价于声明中的目标类型。</summary>
        using PFN_glBindTexture = void (ASL_GL46_CALL*)(GlEnum, GlUint);
        /// <summary>别名 <c>PFN_glDeleteTextures</c>：等价于声明中的目标类型。</summary>
        using PFN_glDeleteTextures = void (ASL_GL46_CALL*)(GlSizei, const GlUint*);
        /// <summary>别名 <c>PFN_glTexImage2D</c>：等价于声明中的目标类型。</summary>
        using PFN_glTexImage2D = void (ASL_GL46_CALL*)(GlEnum, GlInt, GlInt, GlSizei, GlSizei, GlInt,
                                                      GlEnum, GlEnum, const void*);
        /// <summary>别名 <c>PFN_glTexSubImage2D</c>：等价于声明中的目标类型。</summary>
        using PFN_glTexSubImage2D = void (ASL_GL46_CALL*)(GlEnum, GlInt, GlInt, GlInt, GlSizei, GlSizei,
                                                         GlEnum, GlEnum, const void*);
        /// <summary>别名 <c>PFN_glTexParameteri</c>：等价于声明中的目标类型。</summary>
        using PFN_glTexParameteri = void (ASL_GL46_CALL*)(GlEnum, GlEnum, GlInt);

        // ---- 着色器 / 程序（2.0+，全部运行期装载） ---------------------------
        /// <summary>别名 <c>PFN_glCreateShader</c>：等价于声明中的目标类型。</summary>
        using PFN_glCreateShader = GlUint (ASL_GL46_CALL*)(GlEnum);
        /// <summary>别名 <c>PFN_glShaderSource</c>：等价于声明中的目标类型。</summary>
        using PFN_glShaderSource = void (ASL_GL46_CALL*)(GlUint, GlSizei, const GlChar* const*, const GlInt*);
        /// <summary>别名 <c>PFN_glCompileShader</c>：等价于声明中的目标类型。</summary>
        using PFN_glCompileShader = void (ASL_GL46_CALL*)(GlUint);
        /// <summary>别名 <c>PFN_glGetShaderiv</c>：等价于声明中的目标类型。</summary>
        using PFN_glGetShaderiv = void (ASL_GL46_CALL*)(GlUint, GlEnum, GlInt*);
        /// <summary>别名 <c>PFN_glGetShaderInfoLog</c>：等价于声明中的目标类型。</summary>
        using PFN_glGetShaderInfoLog = void (ASL_GL46_CALL*)(GlUint, GlSizei, GlSizei*, GlChar*);
        /// <summary>别名 <c>PFN_glDeleteShader</c>：等价于声明中的目标类型。</summary>
        using PFN_glDeleteShader = void (ASL_GL46_CALL*)(GlUint);
        /// <summary>别名 <c>PFN_glCreateProgram</c>：等价于声明中的目标类型。</summary>
        using PFN_glCreateProgram = GlUint (ASL_GL46_CALL*)();
        /// <summary>别名 <c>PFN_glAttachShader</c>：等价于声明中的目标类型。</summary>
        using PFN_glAttachShader = void (ASL_GL46_CALL*)(GlUint, GlUint);
        /// <summary>别名 <c>PFN_glLinkProgram</c>：等价于声明中的目标类型。</summary>
        using PFN_glLinkProgram = void (ASL_GL46_CALL*)(GlUint);
        /// <summary>别名 <c>PFN_glGetProgramiv</c>：等价于声明中的目标类型。</summary>
        using PFN_glGetProgramiv = void (ASL_GL46_CALL*)(GlUint, GlEnum, GlInt*);
        /// <summary>别名 <c>PFN_glGetProgramInfoLog</c>：等价于声明中的目标类型。</summary>
        using PFN_glGetProgramInfoLog = void (ASL_GL46_CALL*)(GlUint, GlSizei, GlSizei*, GlChar*);
        /// <summary>别名 <c>PFN_glUseProgram</c>：等价于声明中的目标类型。</summary>
        using PFN_glUseProgram = void (ASL_GL46_CALL*)(GlUint);
        /// <summary>别名 <c>PFN_glDeleteProgram</c>：等价于声明中的目标类型。</summary>
        using PFN_glDeleteProgram = void (ASL_GL46_CALL*)(GlUint);
        /// <summary>别名 <c>PFN_glGetUniformLocation</c>：等价于声明中的目标类型。</summary>
        using PFN_glGetUniformLocation = GlInt (ASL_GL46_CALL*)(GlUint, const GlChar*);
        /// <summary>别名 <c>PFN_glUniform1i</c>：等价于声明中的目标类型。</summary>
        using PFN_glUniform1i = void (ASL_GL46_CALL*)(GlInt, GlInt);
        /// <summary>别名 <c>PFN_glUniform1f</c>：等价于声明中的目标类型。</summary>
        using PFN_glUniform1f = void (ASL_GL46_CALL*)(GlInt, GlFloat);
        /// <summary>别名 <c>PFN_glUniform2f</c>：等价于声明中的目标类型。</summary>
        using PFN_glUniform2f = void (ASL_GL46_CALL*)(GlInt, GlFloat, GlFloat);
        /// <summary>别名 <c>PFN_glUniform3f</c>：等价于声明中的目标类型。</summary>
        using PFN_glUniform3f = void (ASL_GL46_CALL*)(GlInt, GlFloat, GlFloat, GlFloat);
        /// <summary>别名 <c>PFN_glUniform4f</c>：等价于声明中的目标类型。</summary>
        using PFN_glUniform4f = void (ASL_GL46_CALL*)(GlInt, GlFloat, GlFloat, GlFloat, GlFloat);
        /// <summary>别名 <c>PFN_glUniformMatrix4fv</c>：等价于声明中的目标类型。</summary>
        using PFN_glUniformMatrix4fv = void (ASL_GL46_CALL*)(GlInt, GlSizei, GlBoolean, const GlFloat*);
        /// <summary>别名 <c>PFN_glGetUniformBlockIndex</c>：等价于声明中的目标类型。</summary>
        using PFN_glGetUniformBlockIndex = GlUint (ASL_GL46_CALL*)(GlUint, const GlChar*);
        /// <summary>别名 <c>PFN_glUniformBlockBinding</c>：等价于声明中的目标类型。</summary>
        using PFN_glUniformBlockBinding = void (ASL_GL46_CALL*)(GlUint, GlUint, GlUint);
        /// <summary>别名 <c>PFN_glGetProgramResourceIndex</c>：等价于声明中的目标类型。</summary>
        using PFN_glGetProgramResourceIndex = GlUint (ASL_GL46_CALL*)(GlUint, GlEnum, const GlChar*);

        // ---- 顶点数组 / 缓冲（1.5+） -----------------------------------------
        /// <summary>别名 <c>PFN_glGenBuffers</c>：等价于声明中的目标类型。</summary>
        using PFN_glGenBuffers = void (ASL_GL46_CALL*)(GlSizei, GlUint*);
        /// <summary>别名 <c>PFN_glDeleteBuffers</c>：等价于声明中的目标类型。</summary>
        using PFN_glDeleteBuffers = void (ASL_GL46_CALL*)(GlSizei, const GlUint*);
        /// <summary>别名 <c>PFN_glBindBuffer</c>：等价于声明中的目标类型。</summary>
        using PFN_glBindBuffer = void (ASL_GL46_CALL*)(GlEnum, GlUint);
        /// <summary>别名 <c>PFN_glBufferData</c>：等价于声明中的目标类型。</summary>
        using PFN_glBufferData = void (ASL_GL46_CALL*)(GlEnum, GlSizeiptr, const void*, GlEnum);
        /// <summary>别名 <c>PFN_glBufferSubData</c>：等价于声明中的目标类型。</summary>
        using PFN_glBufferSubData = void (ASL_GL46_CALL*)(GlEnum, GlIntptr, GlSizeiptr, const void*);
        /// <summary>别名 <c>PFN_glBindBufferBase</c>：等价于声明中的目标类型。</summary>
        using PFN_glBindBufferBase = void (ASL_GL46_CALL*)(GlEnum, GlUint, GlUint);
        /// <summary>别名 <c>PFN_glGenVertexArrays</c>：等价于声明中的目标类型。</summary>
        using PFN_glGenVertexArrays = void (ASL_GL46_CALL*)(GlSizei, GlUint*);
        /// <summary>别名 <c>PFN_glBindVertexArray</c>：等价于声明中的目标类型。</summary>
        using PFN_glBindVertexArray = void (ASL_GL46_CALL*)(GlUint);
        /// <summary>别名 <c>PFN_glDeleteVertexArrays</c>：等价于声明中的目标类型。</summary>
        using PFN_glDeleteVertexArrays = void (ASL_GL46_CALL*)(GlSizei, const GlUint*);
        /// <summary>别名 <c>PFN_glVertexAttribPointer</c>：等价于声明中的目标类型。</summary>
        using PFN_glVertexAttribPointer = void (ASL_GL46_CALL*)(GlUint, GlInt, GlEnum, GlBoolean, GlSizei, const void*);
        /// <summary>别名 <c>PFN_glEnableVertexAttribArray</c>：等价于声明中的目标类型。</summary>
        using PFN_glEnableVertexAttribArray = void (ASL_GL46_CALL*)(GlUint);
        /// <summary>别名 <c>PFN_glDisableVertexAttribArray</c>：等价于声明中的目标类型。</summary>
        using PFN_glDisableVertexAttribArray = void (ASL_GL46_CALL*)(GlUint);
        /// <summary>别名 <c>PFN_glVertexAttribDivisor</c>：等价于声明中的目标类型。</summary>
        using PFN_glVertexAttribDivisor = void (ASL_GL46_CALL*)(GlUint, GlUint);
        /// <summary>别名 <c>PFN_glDrawArraysInstanced</c>：等价于声明中的目标类型。</summary>
        using PFN_glDrawArraysInstanced = void (ASL_GL46_CALL*)(GlEnum, GlInt, GlSizei, GlSizei);
        /// <summary>别名 <c>PFN_glDrawElementsInstanced</c>：等价于声明中的目标类型。</summary>
        using PFN_glDrawElementsInstanced = void (ASL_GL46_CALL*)(GlEnum, GlSizei, GlEnum, const void*, GlSizei);

        // ---- 1.4 / 2.0 混合入口（仍然不是导出） -------------------------------
        /// <summary>别名 <c>PFN_glBlendFuncSeparate</c>：等价于声明中的目标类型。</summary>
        using PFN_glBlendFuncSeparate = void (ASL_GL46_CALL*)(GlEnum, GlEnum, GlEnum, GlEnum);
        /// <summary>别名 <c>PFN_glBlendEquation</c>：等价于声明中的目标类型。</summary>
        using PFN_glBlendEquation = void (ASL_GL46_CALL*)(GlEnum);
        /// <summary>别名 <c>PFN_glActiveTexture</c>：等价于声明中的目标类型。</summary>
        using PFN_glActiveTexture = void (ASL_GL46_CALL*)(GlEnum);

        // ---- DSA（4.5） ------------------------------------------------------
        /// <summary>别名 <c>PFN_glCreateBuffers</c>：等价于声明中的目标类型。</summary>
        using PFN_glCreateBuffers = void (ASL_GL46_CALL*)(GlSizei, GlUint*);
        /// <summary>别名 <c>PFN_glNamedBufferStorage</c>：等价于声明中的目标类型。</summary>
        using PFN_glNamedBufferStorage = void (ASL_GL46_CALL*)(GlUint, GlSizeiptr, const void*, GlBitfield);
        /// <summary>别名 <c>PFN_glNamedBufferSubData</c>：等价于声明中的目标类型。</summary>
        using PFN_glNamedBufferSubData = void (ASL_GL46_CALL*)(GlUint, GlIntptr, GlSizeiptr, const void*);
        /// <summary>别名 <c>PFN_glGetNamedBufferSubData</c>：等价于声明中的目标类型。</summary>
        using PFN_glGetNamedBufferSubData = void (ASL_GL46_CALL*)(GlUint, GlIntptr, GlSizeiptr, void*);
        /// <summary>别名 <c>PFN_glMapNamedBufferRange</c>：等价于声明中的目标类型。</summary>
        using PFN_glMapNamedBufferRange = void* (ASL_GL46_CALL*)(GlUint, GlIntptr, GlSizeiptr, GlBitfield);
        /// <summary>别名 <c>PFN_glUnmapNamedBuffer</c>：等价于声明中的目标类型。</summary>
        using PFN_glUnmapNamedBuffer = GlBoolean (ASL_GL46_CALL*)(GlUint);
        /// <summary>别名 <c>PFN_glCreateVertexArrays</c>：等价于声明中的目标类型。</summary>
        using PFN_glCreateVertexArrays = void (ASL_GL46_CALL*)(GlSizei, GlUint*);
        /// <summary>别名 <c>PFN_glEnableVertexArrayAttrib</c>：等价于声明中的目标类型。</summary>
        using PFN_glEnableVertexArrayAttrib = void (ASL_GL46_CALL*)(GlUint, GlUint);
        /// <summary>别名 <c>PFN_glDisableVertexArrayAttrib</c>：等价于声明中的目标类型。</summary>
        using PFN_glDisableVertexArrayAttrib = void (ASL_GL46_CALL*)(GlUint, GlUint);
        /// <summary>别名 <c>PFN_glVertexArrayAttribFormat</c>：等价于声明中的目标类型。</summary>
        using PFN_glVertexArrayAttribFormat = void (ASL_GL46_CALL*)(GlUint, GlUint, GlInt, GlEnum, GlBoolean, GlUint);
        /// <summary>别名 <c>PFN_glVertexArrayAttribBinding</c>：等价于声明中的目标类型。</summary>
        using PFN_glVertexArrayAttribBinding = void (ASL_GL46_CALL*)(GlUint, GlUint, GlUint);
        /// <summary>别名 <c>PFN_glVertexArrayVertexBuffer</c>：等价于声明中的目标类型。</summary>
        using PFN_glVertexArrayVertexBuffer = void (ASL_GL46_CALL*)(GlUint, GlUint, GlUint, GlIntptr, GlSizei);
        /// <summary>别名 <c>PFN_glVertexArrayElementBuffer</c>：等价于声明中的目标类型。</summary>
        using PFN_glVertexArrayElementBuffer = void (ASL_GL46_CALL*)(GlUint, GlUint);
        /// <summary>别名 <c>PFN_glCreateTextures</c>：等价于声明中的目标类型。</summary>
        using PFN_glCreateTextures = void (ASL_GL46_CALL*)(GlEnum, GlSizei, GlUint*);
        /// <summary>别名 <c>PFN_glTextureStorage2D</c>：等价于声明中的目标类型。</summary>
        using PFN_glTextureStorage2D = void (ASL_GL46_CALL*)(GlUint, GlSizei, GlEnum, GlSizei, GlSizei);
        /// <summary>别名 <c>PFN_glTextureSubImage2D</c>：等价于声明中的目标类型。</summary>
        using PFN_glTextureSubImage2D = void (ASL_GL46_CALL*)(GlUint, GlInt, GlInt, GlInt, GlSizei, GlSizei,
                                                             GlEnum, GlEnum, const void*);
        /// <summary>别名 <c>PFN_glTextureParameteri</c>：等价于声明中的目标类型。</summary>
        using PFN_glTextureParameteri = void (ASL_GL46_CALL*)(GlUint, GlEnum, GlInt);
        /// <summary>别名 <c>PFN_glGenerateTextureMipmap</c>：等价于声明中的目标类型。</summary>
        using PFN_glGenerateTextureMipmap = void (ASL_GL46_CALL*)(GlUint);
        /// <summary>别名 <c>PFN_glBindTextureUnit</c>：等价于声明中的目标类型。</summary>
        using PFN_glBindTextureUnit = void (ASL_GL46_CALL*)(GlUint, GlUint);
        /// <summary>别名 <c>PFN_glCreateFramebuffers</c>：等价于声明中的目标类型。</summary>
        using PFN_glCreateFramebuffers = void (ASL_GL46_CALL*)(GlSizei, GlUint*);
        /// <summary>别名 <c>PFN_glDeleteFramebuffers</c>：等价于声明中的目标类型。</summary>
        using PFN_glDeleteFramebuffers = void (ASL_GL46_CALL*)(GlSizei, const GlUint*);
        /// <summary>别名 <c>PFN_glNamedFramebufferTexture</c>：等价于声明中的目标类型。</summary>
        using PFN_glNamedFramebufferTexture = void (ASL_GL46_CALL*)(GlUint, GlEnum, GlUint, GlInt);
        /// <summary>别名 <c>PFN_glNamedFramebufferRenderbuffer</c>：等价于声明中的目标类型。</summary>
        using PFN_glNamedFramebufferRenderbuffer = void (ASL_GL46_CALL*)(GlUint, GlEnum, GlEnum, GlUint);
        /// <summary>别名 <c>PFN_glCreateRenderbuffers</c>：等价于声明中的目标类型。</summary>
        using PFN_glCreateRenderbuffers = void (ASL_GL46_CALL*)(GlSizei, GlUint*);
        /// <summary>别名 <c>PFN_glDeleteRenderbuffers</c>：等价于声明中的目标类型。</summary>
        using PFN_glDeleteRenderbuffers = void (ASL_GL46_CALL*)(GlSizei, const GlUint*);
        /// <summary>别名 <c>PFN_glNamedRenderbufferStorageMultisample</c>：等价于声明中的目标类型。</summary>
        using PFN_glNamedRenderbufferStorageMultisample = void (ASL_GL46_CALL*)(GlUint, GlSizei, GlEnum, GlSizei, GlSizei);
        /// <summary>别名 <c>PFN_glBlitNamedFramebuffer</c>：等价于声明中的目标类型。</summary>
        using PFN_glBlitNamedFramebuffer = void (ASL_GL46_CALL*)(GlUint, GlUint, GlInt, GlInt, GlInt, GlInt,
                                                                 GlInt, GlInt, GlInt, GlInt, GlBitfield, GlEnum);
        /// <summary>别名 <c>PFN_glCheckNamedFramebufferStatus</c>：等价于声明中的目标类型。</summary>
        using PFN_glCheckNamedFramebufferStatus = GlEnum (ASL_GL46_CALL*)(GlUint, GlEnum);
        /// <summary>别名 <c>PFN_glClearNamedFramebufferfv</c>：等价于声明中的目标类型。</summary>
        using PFN_glClearNamedFramebufferfv = void (ASL_GL46_CALL*)(GlUint, GlEnum, GlInt, const GlFloat*);

        // ---- 计算（4.3） -----------------------------------------------------
        /// <summary>别名 <c>PFN_glDispatchCompute</c>：等价于声明中的目标类型。</summary>
        using PFN_glDispatchCompute = void (ASL_GL46_CALL*)(GlUint, GlUint, GlUint);
        /// <summary>别名 <c>PFN_glDispatchComputeIndirect</c>：等价于声明中的目标类型。</summary>
        using PFN_glDispatchComputeIndirect = void (ASL_GL46_CALL*)(GlIntptr);
        /// <summary>别名 <c>PFN_glMemoryBarrier</c>：等价于声明中的目标类型。</summary>
        using PFN_glMemoryBarrier = void (ASL_GL46_CALL*)(GlBitfield);
        /// <summary>别名 <c>PFN_glBindImageTexture</c>：等价于声明中的目标类型。</summary>
        using PFN_glBindImageTexture = void (ASL_GL46_CALL*)(GlUint, GlUint, GlInt, GlBoolean, GlInt, GlEnum, GlEnum);
        /// <summary>别名 <c>PFN_glShaderStorageBlockBinding</c>：等价于声明中的目标类型。</summary>
        using PFN_glShaderStorageBlockBinding = void (ASL_GL46_CALL*)(GlUint, GlUint, GlUint);

        // ---- 间接绘制（4.0） -------------------------------------------------
        /// <summary>别名 <c>PFN_glDrawArraysIndirect</c>：等价于声明中的目标类型。</summary>
        using PFN_glDrawArraysIndirect = void (ASL_GL46_CALL*)(GlEnum, const void*);
        /// <summary>别名 <c>PFN_glDrawElementsIndirect</c>：等价于声明中的目标类型。</summary>
        using PFN_glDrawElementsIndirect = void (ASL_GL46_CALL*)(GlEnum, GlEnum, const void*);
        /// <summary>别名 <c>PFN_glMultiDrawArraysIndirect</c>：等价于声明中的目标类型。</summary>
        using PFN_glMultiDrawArraysIndirect = void (ASL_GL46_CALL*)(GlEnum, const void*, GlSizei, GlSizei);

        // ---- 同步（3.2） -----------------------------------------------------
        /// <summary>别名 <c>PFN_glFenceSync</c>：等价于声明中的目标类型。</summary>
        using PFN_glFenceSync = GlSync (ASL_GL46_CALL*)(GlEnum, GlBitfield);
        /// <summary>别名 <c>PFN_glClientWaitSync</c>：等价于声明中的目标类型。</summary>
        using PFN_glClientWaitSync = GlEnum (ASL_GL46_CALL*)(GlSync, GlBitfield, GlUint64);
        /// <summary>别名 <c>PFN_glDeleteSync</c>：等价于声明中的目标类型。</summary>
        using PFN_glDeleteSync = void (ASL_GL46_CALL*)(GlSync);

        // ---- 查询（1.5 / 3.3） -----------------------------------------------
        /// <summary>别名 <c>PFN_glGenQueries</c>：等价于声明中的目标类型。</summary>
        using PFN_glGenQueries = void (ASL_GL46_CALL*)(GlSizei, GlUint*);
        /// <summary>别名 <c>PFN_glDeleteQueries</c>：等价于声明中的目标类型。</summary>
        using PFN_glDeleteQueries = void (ASL_GL46_CALL*)(GlSizei, const GlUint*);
        /// <summary>别名 <c>PFN_glBeginQuery</c>：等价于声明中的目标类型。</summary>
        using PFN_glBeginQuery = void (ASL_GL46_CALL*)(GlEnum, GlUint);
        /// <summary>别名 <c>PFN_glEndQuery</c>：等价于声明中的目标类型。</summary>
        using PFN_glEndQuery = void (ASL_GL46_CALL*)(GlEnum);
        /// <summary>别名 <c>PFN_glGetQueryObjectiv</c>：等价于声明中的目标类型。</summary>
        using PFN_glGetQueryObjectiv = void (ASL_GL46_CALL*)(GlUint, GlEnum, GlInt*);
        /// <summary>别名 <c>PFN_glGetQueryObjectui64v</c>：等价于声明中的目标类型。</summary>
        using PFN_glGetQueryObjectui64v = void (ASL_GL46_CALL*)(GlUint, GlEnum, GlUint64*);

        // ---- 调试（4.3 KHR_debug） -------------------------------------------
        /// <summary>别名 <c>DebugProc</c>：等价于声明中的目标类型。</summary>
        using DebugProc = void (ASL_GL46_CALL*)(GlEnum, GlEnum, GlUint, GlEnum, GlSizei, const GlChar*, const void*);
        /// <summary>别名 <c>PFN_glDebugMessageCallback</c>：等价于声明中的目标类型。</summary>
        using PFN_glDebugMessageCallback = void (ASL_GL46_CALL*)(DebugProc, const void*);
        /// <summary>别名 <c>PFN_glDebugMessageControl</c>：等价于声明中的目标类型。</summary>
        using PFN_glDebugMessageControl = void (ASL_GL46_CALL*)(GlEnum, GlEnum, GlEnum, GlSizei, const GlUint*, GlBoolean);
        /// <summary>别名 <c>PFN_glPushDebugGroup</c>：等价于声明中的目标类型。</summary>
        using PFN_glPushDebugGroup = void (ASL_GL46_CALL*)(GlEnum, GlUint, GlSizei, const GlChar*);
        /// <summary>别名 <c>PFN_glPopDebugGroup</c>：等价于声明中的目标类型。</summary>
        using PFN_glPopDebugGroup = void (ASL_GL46_CALL*)();
        /// <summary>别名 <c>PFN_glObjectLabel</c>：等价于声明中的目标类型。</summary>
        using PFN_glObjectLabel = void (ASL_GL46_CALL*)(GlEnum, GlUint, GlSizei, const GlChar*);

        // ---- 采样器（3.3） ---------------------------------------------------
        /// <summary>别名 <c>PFN_glCreateSamplers</c>：等价于声明中的目标类型。</summary>
        using PFN_glCreateSamplers = void (ASL_GL46_CALL*)(GlSizei, GlUint*);
        /// <summary>别名 <c>PFN_glDeleteSamplers</c>：等价于声明中的目标类型。</summary>
        using PFN_glDeleteSamplers = void (ASL_GL46_CALL*)(GlSizei, const GlUint*);
        /// <summary>别名 <c>PFN_glBindSampler</c>：等价于声明中的目标类型。</summary>
        using PFN_glBindSampler = void (ASL_GL46_CALL*)(GlUint, GlUint);
        /// <summary>别名 <c>PFN_glSamplerParameteri</c>：等价于声明中的目标类型。</summary>
        using PFN_glSamplerParameteri = void (ASL_GL46_CALL*)(GlUint, GlEnum, GlInt);
        /// <summary>别名 <c>PFN_glSamplerParameterf</c>：等价于声明中的目标类型。</summary>
        using PFN_glSamplerParameterf = void (ASL_GL46_CALL*)(GlUint, GlEnum, GlFloat);

        // ---- 其它 ------------------------------------------------------------
        /// <summary>别名 <c>PFN_glGetStringi</c>：等价于声明中的目标类型。</summary>
        using PFN_glGetStringi = const unsigned char* (ASL_GL46_CALL*)(GlEnum, GlUint);
        /// <summary>别名 <c>PFN_glGetIntegeri_v</c>：等价于声明中的目标类型。</summary>
        using PFN_glGetIntegeri_v = void (ASL_GL46_CALL*)(GlEnum, GlUint, GlInt*);
        /// <summary>别名 <c>PFN_glClipControl</c>：等价于声明中的目标类型。</summary>
        using PFN_glClipControl = void (ASL_GL46_CALL*)(GlEnum, GlEnum);
        /// <summary>别名 <c>PFN_glPolygonOffsetClamp</c>：等价于声明中的目标类型。</summary>
        using PFN_glPolygonOffsetClamp = void (ASL_GL46_CALL*)(GlFloat, GlFloat, GlFloat);
        /// <summary>别名 <c>PFN_glClearBufferfv</c>：等价于声明中的目标类型。</summary>
        using PFN_glClearBufferfv = void (ASL_GL46_CALL*)(GlEnum, GlInt, const GlFloat*);
        /// <summary>别名 <c>PFN_glCopyImageSubData</c>：等价于声明中的目标类型。</summary>
        using PFN_glCopyImageSubData = void (ASL_GL46_CALL*)(GlUint, GlEnum, GlInt, GlInt, GlInt, GlInt,
                                                             GlUint, GlEnum, GlInt, GlInt, GlInt, GlInt,
                                                             GlSizei, GlSizei, GlSizei);
        /// <summary>别名 <c>PFN_glTextureView</c>：等价于声明中的目标类型。</summary>
        using PFN_glTextureView = void (ASL_GL46_CALL*)(GlUint, GlEnum, GlUint, GlEnum, GlUint, GlUint, GlUint, GlUint);

        // ---- WGL 扩展 --------------------------------------------------------
        /// <summary>别名 <c>PFN_wglChoosePixelFormatARB</c>：等价于声明中的目标类型。</summary>
        using PFN_wglChoosePixelFormatARB = BOOL (ASL_GL46_CALL*)(HDC, const int*, const FLOAT*, UINT, int*, UINT*);
        /// <summary>别名 <c>PFN_wglCreateContextAttribsARB</c>：等价于声明中的目标类型。</summary>
        using PFN_wglCreateContextAttribsARB = HGLRC (ASL_GL46_CALL*)(HDC, HGLRC, const int*);
        /// <summary>别名 <c>PFN_wglGetPixelFormatAttribivARB</c>：等价于声明中的目标类型。</summary>
        using PFN_wglGetPixelFormatAttribivARB = BOOL (ASL_GL46_CALL*)(HDC, int, int, UINT, const int*, int*);

        /// <summary>GL 1.1 的链接/装载表。</summary>
        /// <remarks>
        /// 链接模式下这一整张表在 Load() 里指向 opengl32.lib 的导入符号（取地址会
        /// 在 IAT 里留槽，链接器因此会校验符号存在）；ASL_GL_LINK_OPENGL32=0 时改为
        /// wglGetProcAddress 逐个装载。两条路径对上层完全同构，调用点不必分支。
        /// </remarks>
        struct Gl46Core
        {
            /// <summary>字段 <c>glGetString</c>：保存所属类型的状态。</summary>
            PFN_glGetString glGetString = nullptr;
            /// <summary>字段 <c>glGetIntegerv</c>：保存所属类型的状态。</summary>
            PFN_glGetIntegerv glGetIntegerv = nullptr;
            /// <summary>字段 <c>glGetFloatv</c>：保存所属类型的状态。</summary>
            PFN_glGetFloatv glGetFloatv = nullptr;
            /// <summary>字段 <c>glGetError</c>：保存所属类型的状态。</summary>
            PFN_glGetError glGetError = nullptr;
            /// <summary>字段 <c>glViewport</c>：保存所属类型的状态。</summary>
            PFN_glViewport glViewport = nullptr;
            /// <summary>字段 <c>glScissor</c>：保存所属类型的状态。</summary>
            PFN_glScissor glScissor = nullptr;
            /// <summary>字段 <c>glClear</c>：保存所属类型的状态。</summary>
            PFN_glClear glClear = nullptr;
            /// <summary>字段 <c>glClearColor</c>：保存所属类型的状态。</summary>
            PFN_glClearColor glClearColor = nullptr;
            /// <summary>字段 <c>glClearDepth</c>：保存所属类型的状态。</summary>
            PFN_glClearDepth glClearDepth = nullptr;
            /// <summary>字段 <c>glFinish</c>：保存所属类型的状态。</summary>
            PFN_glFinish glFinish = nullptr;
            /// <summary>字段 <c>glFlush</c>：保存所属类型的状态。</summary>
            PFN_glFlush glFlush = nullptr;
            /// <summary>字段 <c>glEnable</c>：保存所属类型的状态。</summary>
            PFN_glEnable glEnable = nullptr;
            /// <summary>字段 <c>glDisable</c>：保存所属类型的状态。</summary>
            PFN_glDisable glDisable = nullptr;
            /// <summary>字段 <c>glBlendFunc</c>：保存所属类型的状态。</summary>
            PFN_glBlendFunc glBlendFunc = nullptr;
            /// <summary>字段 <c>glDepthFunc</c>：保存所属类型的状态。</summary>
            PFN_glDepthFunc glDepthFunc = nullptr;
            /// <summary>字段 <c>glDepthMask</c>：保存所属类型的状态。</summary>
            PFN_glDepthMask glDepthMask = nullptr;
            /// <summary>字段 <c>glCullFace</c>：保存所属类型的状态。</summary>
            PFN_glCullFace glCullFace = nullptr;
            /// <summary>字段 <c>glFrontFace</c>：保存所属类型的状态。</summary>
            PFN_glFrontFace glFrontFace = nullptr;
            /// <summary>字段 <c>glPolygonMode</c>：保存所属类型的状态。</summary>
            PFN_glPolygonMode glPolygonMode = nullptr;
            /// <summary>字段 <c>glPixelStorei</c>：保存所属类型的状态。</summary>
            PFN_glPixelStorei glPixelStorei = nullptr;
            /// <summary>字段 <c>glReadPixels</c>：保存所属类型的状态。</summary>
            PFN_glReadPixels glReadPixels = nullptr;
            /// <summary>字段 <c>glReadBuffer</c>：保存所属类型的状态。</summary>
            PFN_glReadBuffer glReadBuffer = nullptr;
            /// <summary>字段 <c>glDrawBuffer</c>：保存所属类型的状态。</summary>
            PFN_glDrawBuffer glDrawBuffer = nullptr;
            /// <summary>字段 <c>glDrawArrays</c>：保存所属类型的状态。</summary>
            PFN_glDrawArrays glDrawArrays = nullptr;
            /// <summary>字段 <c>glDrawElements</c>：保存所属类型的状态。</summary>
            PFN_glDrawElements glDrawElements = nullptr;
            /// <summary>字段 <c>glGenTextures</c>：保存所属类型的状态。</summary>
            PFN_glGenTextures glGenTextures = nullptr;
            /// <summary>字段 <c>glBindTexture</c>：保存所属类型的状态。</summary>
            PFN_glBindTexture glBindTexture = nullptr;
            /// <summary>字段 <c>glDeleteTextures</c>：保存所属类型的状态。</summary>
            PFN_glDeleteTextures glDeleteTextures = nullptr;
            /// <summary>字段 <c>glTexImage2D</c>：保存所属类型的状态。</summary>
            PFN_glTexImage2D glTexImage2D = nullptr;
            /// <summary>字段 <c>glTexSubImage2D</c>：保存所属类型的状态。</summary>
            PFN_glTexSubImage2D glTexSubImage2D = nullptr;
            /// <summary>字段 <c>glTexParameteri</c>：保存所属类型的状态。</summary>
            PFN_glTexParameteri glTexParameteri = nullptr;
        };

        /// <summary>1.1 表的唯一实例（inline 静态局部变量，跨 TU 唯一）。</summary>
        /// <returns>可写的表。</returns>
        inline Gl46Core& Core() noexcept
        {
            static Gl46Core core;
            return core;
        }

        /// <summary>装填 1.1 表。链接模式直接取导入符号地址，否则按名字问 WGL。</summary>
        /// <param name="loader">非链接模式使用的装载器。</param>
        inline void LoadCore(Loader loader) noexcept
        {
            Gl46Core& core = Core();
#if ASL_GL_LINK_OPENGL32
            static_cast<void>(loader);
            core.glGetString = &::glGetString;
            core.glGetIntegerv = &::glGetIntegerv;
            core.glGetFloatv = &::glGetFloatv;
            core.glGetError = &::glGetError;
            core.glViewport = &::glViewport;
            core.glScissor = &::glScissor;
            core.glClear = &::glClear;
            core.glClearColor = &::glClearColor;
            core.glClearDepth = &::glClearDepth;
            core.glFinish = &::glFinish;
            core.glFlush = &::glFlush;
            core.glEnable = &::glEnable;
            core.glDisable = &::glDisable;
            core.glBlendFunc = &::glBlendFunc;
            core.glDepthFunc = &::glDepthFunc;
            core.glDepthMask = &::glDepthMask;
            core.glCullFace = &::glCullFace;
            core.glFrontFace = &::glFrontFace;
            core.glPolygonMode = &::glPolygonMode;
            core.glPixelStorei = &::glPixelStorei;
            core.glReadPixels = &::glReadPixels;
            core.glReadBuffer = &::glReadBuffer;
            core.glDrawBuffer = &::glDrawBuffer;
            core.glDrawArrays = &::glDrawArrays;
            core.glDrawElements = &::glDrawElements;
            core.glGenTextures = &::glGenTextures;
            core.glBindTexture = &::glBindTexture;
            core.glDeleteTextures = &::glDeleteTextures;
            core.glTexImage2D = &::glTexImage2D;
            core.glTexSubImage2D = &::glTexSubImage2D;
            core.glTexParameteri = &::glTexParameteri;
#else
            LoadOne(loader, core.glGetString, "glGetString");
            LoadOne(loader, core.glGetIntegerv, "glGetIntegerv");
            LoadOne(loader, core.glGetFloatv, "glGetFloatv");
            LoadOne(loader, core.glGetError, "glGetError");
            LoadOne(loader, core.glViewport, "glViewport");
            LoadOne(loader, core.glScissor, "glScissor");
            LoadOne(loader, core.glClear, "glClear");
            LoadOne(loader, core.glClearColor, "glClearColor");
            LoadOne(loader, core.glClearDepth, "glClearDepth");
            LoadOne(loader, core.glFinish, "glFinish");
            LoadOne(loader, core.glFlush, "glFlush");
            LoadOne(loader, core.glEnable, "glEnable");
            LoadOne(loader, core.glDisable, "glDisable");
            LoadOne(loader, core.glBlendFunc, "glBlendFunc");
            LoadOne(loader, core.glDepthFunc, "glDepthFunc");
            LoadOne(loader, core.glDepthMask, "glDepthMask");
            LoadOne(loader, core.glCullFace, "glCullFace");
            LoadOne(loader, core.glFrontFace, "glFrontFace");
            LoadOne(loader, core.glPolygonMode, "glPolygonMode");
            LoadOne(loader, core.glPixelStorei, "glPixelStorei");
            LoadOne(loader, core.glReadPixels, "glReadPixels");
            LoadOne(loader, core.glReadBuffer, "glReadBuffer");
            LoadOne(loader, core.glDrawBuffer, "glDrawBuffer");
            LoadOne(loader, core.glDrawArrays, "glDrawArrays");
            LoadOne(loader, core.glDrawElements, "glDrawElements");
            LoadOne(loader, core.glGenTextures, "glGenTextures");
            LoadOne(loader, core.glBindTexture, "glBindTexture");
            LoadOne(loader, core.glDeleteTextures, "glDeleteTextures");
            LoadOne(loader, core.glTexImage2D, "glTexImage2D");
            LoadOne(loader, core.glTexSubImage2D, "glTexSubImage2D");
            LoadOne(loader, core.glTexParameteri, "glTexParameteri");
#endif
        }

        /// <summary>前导十进制整数解析（用于从 GL_VERSION 字符串兜出版本号）。</summary>
        /// <param name="text">形如 <c>"4.6.0 NVIDIA 537.58"</c> 的文本。</param>
        /// <returns>首个整数；文本不以数字开头时返回 0。</returns>
        inline int ParseLeadingInt(const char* text) noexcept
        {
            if (text == nullptr)
            {
                return 0;
            }
            int value = 0;
            bool any = false;
            for (const char* p = text; *p >= '0' && *p <= '9'; ++p)
            {
                value = value * 10 + (*p - '0');
                any = true;
            }
            return any ? value : 0;
        }

        /// <summary>把原始字符串指针转成 <c>const char*</c>；空指针得到空串。</summary>
        /// <param name="raw">glGetString 的返回值。</param>
        /// <returns>只读文本，生命周期由驱动保证。</returns>
        inline const char* AsText(const unsigned char* raw) noexcept
        {
            return raw == nullptr ? "" : reinterpret_cast<const char*>(raw);
        }

        /// <summary>把整数按十进制追加到字符串；摘要文本不需要 <c>String::Format</c> 的异常路径。</summary>
        /// <param name="text">目标字符串。</param>
        /// <param name="value">要追加的整数。</param>
        inline void AppendInt(String& text, long long value)
        {
            char buffer[32];
            std::snprintf(buffer, sizeof(buffer), "%lld", value);
            text.Append(buffer);
        }

        /// <summary>把浮点数按 <c>%g</c> 追加到字符串。</summary>
        /// <param name="text">目标字符串。</param>
        /// <param name="value">要追加的浮点数。</param>
        inline void AppendFloat(String& text, float value)
        {
            char buffer[32];
            std::snprintf(buffer, sizeof(buffer), "%g", static_cast<double>(value));
            text.Append(buffer);
        }
    }  // namespace Detail46

    // ========================================================================
    //  4.6 入口表
    //  只装 1.2 以上的名字；1.1 在 Detail46::Core() 里。分开是为了让"链接来的"
    //  和"运行期装载的"界限在类型层面就可见。
    // ========================================================================
    /// <summary>类型 <c>Gl46Procs</c>：职责与用法见下列公开成员。</summary>
    struct Gl46Procs
    {
        // ---- 着色器 / 程序 ----------------------------------------------------
        /// <summary>字段 <c>glCreateShader</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glCreateShader glCreateShader = nullptr;
        /// <summary>字段 <c>glShaderSource</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glShaderSource glShaderSource = nullptr;
        /// <summary>字段 <c>glCompileShader</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glCompileShader glCompileShader = nullptr;
        /// <summary>字段 <c>glGetShaderiv</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glGetShaderiv glGetShaderiv = nullptr;
        /// <summary>字段 <c>glGetShaderInfoLog</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glGetShaderInfoLog glGetShaderInfoLog = nullptr;
        /// <summary>字段 <c>glDeleteShader</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glDeleteShader glDeleteShader = nullptr;
        /// <summary>字段 <c>glCreateProgram</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glCreateProgram glCreateProgram = nullptr;
        /// <summary>字段 <c>glAttachShader</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glAttachShader glAttachShader = nullptr;
        /// <summary>字段 <c>glLinkProgram</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glLinkProgram glLinkProgram = nullptr;
        /// <summary>字段 <c>glGetProgramiv</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glGetProgramiv glGetProgramiv = nullptr;
        /// <summary>字段 <c>glGetProgramInfoLog</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glGetProgramInfoLog glGetProgramInfoLog = nullptr;
        /// <summary>字段 <c>glUseProgram</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glUseProgram glUseProgram = nullptr;
        /// <summary>字段 <c>glDeleteProgram</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glDeleteProgram glDeleteProgram = nullptr;
        /// <summary>字段 <c>glGetUniformLocation</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glGetUniformLocation glGetUniformLocation = nullptr;
        /// <summary>字段 <c>glUniform1i</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glUniform1i glUniform1i = nullptr;
        /// <summary>字段 <c>glUniform1f</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glUniform1f glUniform1f = nullptr;
        /// <summary>字段 <c>glUniform2f</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glUniform2f glUniform2f = nullptr;
        /// <summary>字段 <c>glUniform3f</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glUniform3f glUniform3f = nullptr;
        /// <summary>字段 <c>glUniform4f</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glUniform4f glUniform4f = nullptr;
        /// <summary>字段 <c>glUniformMatrix4fv</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glUniformMatrix4fv glUniformMatrix4fv = nullptr;
        /// <summary>字段 <c>glGetUniformBlockIndex</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glGetUniformBlockIndex glGetUniformBlockIndex = nullptr;
        /// <summary>字段 <c>glUniformBlockBinding</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glUniformBlockBinding glUniformBlockBinding = nullptr;
        /// <summary>字段 <c>glGetProgramResourceIndex</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glGetProgramResourceIndex glGetProgramResourceIndex = nullptr;

        // ---- 缓冲 / 顶点数组（含 1.5 的 bind-to-mutate，DispatchIndirect 要用） -
        /// <summary>字段 <c>glGenBuffers</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glGenBuffers glGenBuffers = nullptr;
        /// <summary>字段 <c>glDeleteBuffers</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glDeleteBuffers glDeleteBuffers = nullptr;
        /// <summary>字段 <c>glBindBuffer</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glBindBuffer glBindBuffer = nullptr;
        /// <summary>字段 <c>glBufferData</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glBufferData glBufferData = nullptr;
        /// <summary>字段 <c>glBufferSubData</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glBufferSubData glBufferSubData = nullptr;
        /// <summary>字段 <c>glBindBufferBase</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glBindBufferBase glBindBufferBase = nullptr;
        /// <summary>字段 <c>glGenVertexArrays</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glGenVertexArrays glGenVertexArrays = nullptr;
        /// <summary>字段 <c>glBindVertexArray</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glBindVertexArray glBindVertexArray = nullptr;
        /// <summary>字段 <c>glDeleteVertexArrays</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glDeleteVertexArrays glDeleteVertexArrays = nullptr;
        /// <summary>字段 <c>glVertexAttribPointer</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glVertexAttribPointer glVertexAttribPointer = nullptr;
        /// <summary>字段 <c>glEnableVertexAttribArray</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glEnableVertexAttribArray glEnableVertexAttribArray = nullptr;
        /// <summary>字段 <c>glDisableVertexAttribArray</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glDisableVertexAttribArray glDisableVertexAttribArray = nullptr;
        /// <summary>字段 <c>glVertexAttribDivisor</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glVertexAttribDivisor glVertexAttribDivisor = nullptr;
        /// <summary>字段 <c>glDrawArraysInstanced</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glDrawArraysInstanced glDrawArraysInstanced = nullptr;
        /// <summary>字段 <c>glDrawElementsInstanced</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glDrawElementsInstanced glDrawElementsInstanced = nullptr;

        // ---- 混合（1.4 / 2.0） ----------------------------------------------
        /// <summary>字段 <c>glBlendFuncSeparate</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glBlendFuncSeparate glBlendFuncSeparate = nullptr;
        /// <summary>字段 <c>glBlendEquation</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glBlendEquation glBlendEquation = nullptr;
        /// <summary>字段 <c>glActiveTexture</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glActiveTexture glActiveTexture = nullptr;

        // ---- DSA（4.5） ------------------------------------------------------
        /// <summary>字段 <c>glCreateBuffers</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glCreateBuffers glCreateBuffers = nullptr;
        /// <summary>字段 <c>glNamedBufferStorage</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glNamedBufferStorage glNamedBufferStorage = nullptr;
        /// <summary>字段 <c>glNamedBufferSubData</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glNamedBufferSubData glNamedBufferSubData = nullptr;
        /// <summary>字段 <c>glGetNamedBufferSubData</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glGetNamedBufferSubData glGetNamedBufferSubData = nullptr;
        /// <summary>字段 <c>glMapNamedBufferRange</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glMapNamedBufferRange glMapNamedBufferRange = nullptr;
        /// <summary>字段 <c>glUnmapNamedBuffer</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glUnmapNamedBuffer glUnmapNamedBuffer = nullptr;
        /// <summary>字段 <c>glCreateVertexArrays</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glCreateVertexArrays glCreateVertexArrays = nullptr;
        /// <summary>字段 <c>glEnableVertexArrayAttrib</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glEnableVertexArrayAttrib glEnableVertexArrayAttrib = nullptr;
        /// <summary>字段 <c>glDisableVertexArrayAttrib</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glDisableVertexArrayAttrib glDisableVertexArrayAttrib = nullptr;
        /// <summary>字段 <c>glVertexArrayAttribFormat</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glVertexArrayAttribFormat glVertexArrayAttribFormat = nullptr;
        /// <summary>字段 <c>glVertexArrayAttribBinding</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glVertexArrayAttribBinding glVertexArrayAttribBinding = nullptr;
        /// <summary>字段 <c>glVertexArrayVertexBuffer</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glVertexArrayVertexBuffer glVertexArrayVertexBuffer = nullptr;
        /// <summary>字段 <c>glVertexArrayElementBuffer</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glVertexArrayElementBuffer glVertexArrayElementBuffer = nullptr;
        /// <summary>字段 <c>glCreateTextures</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glCreateTextures glCreateTextures = nullptr;
        /// <summary>字段 <c>glTextureStorage2D</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glTextureStorage2D glTextureStorage2D = nullptr;
        /// <summary>字段 <c>glTextureSubImage2D</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glTextureSubImage2D glTextureSubImage2D = nullptr;
        /// <summary>字段 <c>glTextureParameteri</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glTextureParameteri glTextureParameteri = nullptr;
        /// <summary>字段 <c>glGenerateTextureMipmap</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glGenerateTextureMipmap glGenerateTextureMipmap = nullptr;
        /// <summary>字段 <c>glBindTextureUnit</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glBindTextureUnit glBindTextureUnit = nullptr;
        /// <summary>字段 <c>glCreateFramebuffers</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glCreateFramebuffers glCreateFramebuffers = nullptr;
        /// <summary>字段 <c>glDeleteFramebuffers</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glDeleteFramebuffers glDeleteFramebuffers = nullptr;
        /// <summary>字段 <c>glNamedFramebufferTexture</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glNamedFramebufferTexture glNamedFramebufferTexture = nullptr;
        /// <summary>字段 <c>glNamedFramebufferRenderbuffer</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glNamedFramebufferRenderbuffer glNamedFramebufferRenderbuffer = nullptr;
        /// <summary>字段 <c>glCreateRenderbuffers</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glCreateRenderbuffers glCreateRenderbuffers = nullptr;
        /// <summary>字段 <c>glDeleteRenderbuffers</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glDeleteRenderbuffers glDeleteRenderbuffers = nullptr;
        /// <summary>字段 <c>glNamedRenderbufferStorageMultisample</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glNamedRenderbufferStorageMultisample glNamedRenderbufferStorageMultisample = nullptr;
        /// <summary>字段 <c>glBlitNamedFramebuffer</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glBlitNamedFramebuffer glBlitNamedFramebuffer = nullptr;
        /// <summary>字段 <c>glCheckNamedFramebufferStatus</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glCheckNamedFramebufferStatus glCheckNamedFramebufferStatus = nullptr;
        /// <summary>字段 <c>glClearNamedFramebufferfv</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glClearNamedFramebufferfv glClearNamedFramebufferfv = nullptr;

        // ---- 计算 ------------------------------------------------------------
        /// <summary>字段 <c>glDispatchCompute</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glDispatchCompute glDispatchCompute = nullptr;
        /// <summary>字段 <c>glDispatchComputeIndirect</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glDispatchComputeIndirect glDispatchComputeIndirect = nullptr;
        /// <summary>字段 <c>glMemoryBarrier</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glMemoryBarrier glMemoryBarrier = nullptr;
        /// <summary>字段 <c>glBindImageTexture</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glBindImageTexture glBindImageTexture = nullptr;
        /// <summary>字段 <c>glShaderStorageBlockBinding</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glShaderStorageBlockBinding glShaderStorageBlockBinding = nullptr;

        // ---- 间接绘制 --------------------------------------------------------
        /// <summary>字段 <c>glDrawArraysIndirect</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glDrawArraysIndirect glDrawArraysIndirect = nullptr;
        /// <summary>字段 <c>glDrawElementsIndirect</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glDrawElementsIndirect glDrawElementsIndirect = nullptr;
        /// <summary>字段 <c>glMultiDrawArraysIndirect</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glMultiDrawArraysIndirect glMultiDrawArraysIndirect = nullptr;

        // ---- 同步 ------------------------------------------------------------
        /// <summary>字段 <c>glFenceSync</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glFenceSync glFenceSync = nullptr;
        /// <summary>字段 <c>glClientWaitSync</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glClientWaitSync glClientWaitSync = nullptr;
        /// <summary>字段 <c>glDeleteSync</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glDeleteSync glDeleteSync = nullptr;

        // ---- 查询 ------------------------------------------------------------
        /// <summary>字段 <c>glGenQueries</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glGenQueries glGenQueries = nullptr;
        /// <summary>字段 <c>glDeleteQueries</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glDeleteQueries glDeleteQueries = nullptr;
        /// <summary>字段 <c>glBeginQuery</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glBeginQuery glBeginQuery = nullptr;
        /// <summary>字段 <c>glEndQuery</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glEndQuery glEndQuery = nullptr;
        /// <summary>字段 <c>glGetQueryObjectiv</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glGetQueryObjectiv glGetQueryObjectiv = nullptr;
        /// <summary>字段 <c>glGetQueryObjectui64v</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glGetQueryObjectui64v glGetQueryObjectui64v = nullptr;

        // ---- 调试 ------------------------------------------------------------
        /// <summary>字段 <c>glDebugMessageCallback</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glDebugMessageCallback glDebugMessageCallback = nullptr;
        /// <summary>字段 <c>glDebugMessageControl</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glDebugMessageControl glDebugMessageControl = nullptr;
        /// <summary>字段 <c>glPushDebugGroup</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glPushDebugGroup glPushDebugGroup = nullptr;
        /// <summary>字段 <c>glPopDebugGroup</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glPopDebugGroup glPopDebugGroup = nullptr;
        /// <summary>字段 <c>glObjectLabel</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glObjectLabel glObjectLabel = nullptr;

        // ---- 采样器 ----------------------------------------------------------
        /// <summary>字段 <c>glCreateSamplers</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glCreateSamplers glCreateSamplers = nullptr;
        /// <summary>字段 <c>glDeleteSamplers</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glDeleteSamplers glDeleteSamplers = nullptr;
        /// <summary>字段 <c>glBindSampler</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glBindSampler glBindSampler = nullptr;
        /// <summary>字段 <c>glSamplerParameteri</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glSamplerParameteri glSamplerParameteri = nullptr;
        /// <summary>字段 <c>glSamplerParameterf</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glSamplerParameterf glSamplerParameterf = nullptr;

        // ---- 其它 ------------------------------------------------------------
        /// <summary>字段 <c>glGetStringi</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glGetStringi glGetStringi = nullptr;
        /// <summary>字段 <c>glGetIntegeri_v</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glGetIntegeri_v glGetIntegeri_v = nullptr;
        /// <summary>字段 <c>glClipControl</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glClipControl glClipControl = nullptr;
        /// <summary>字段 <c>glPolygonOffsetClamp</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glPolygonOffsetClamp glPolygonOffsetClamp = nullptr;
        /// <summary>字段 <c>glClearBufferfv</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glClearBufferfv glClearBufferfv = nullptr;
        /// <summary>字段 <c>glCopyImageSubData</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glCopyImageSubData glCopyImageSubData = nullptr;
        /// <summary>字段 <c>glTextureView</c>：保存所属类型的状态。</summary>
        Detail46::PFN_glTextureView glTextureView = nullptr;

        /// <summary>全局唯一实例；所有 RAII 包装都从这里取入口。</summary>
        /// <returns>可写的表。</returns>
        static Gl46Procs& Instance() noexcept
        {
            static Gl46Procs table;
            return table;
        }

        /// <summary>当前函数表所属世代；Unload() 会递增。</summary>
        /// <returns>世代号。</returns>
        /// <remarks>
        /// RAII 对象在创建时记录世代，析构时只在同一世代才删除 GL 名字。
        /// 否则"旧上下文对象 A → Unload → 新上下文 Load（GL 名字复用）→ A 析构"
        /// 会用新表删掉新对象的名字。
        /// </remarks>
        [[nodiscard]] static UInt64 Generation() noexcept { return generationCounter; }

        /// <summary>字段 <c>generationCounter</c>：保存所属类型的状态。</summary>
        static inline UInt64 generationCounter = 0;

        /// <summary>清空全部函数指针（含 1.1 表）。</summary>
        /// <remarks>
        /// 上下文销毁后必须调用，否则表里留着上一个上下文的地址：驱动卸载或
        /// 上下文丢失后再调就是野指针。清空后世代递增；存活的 RAII 对象析构时会跳过删除，
        /// 而不是拿新表的入口去删一个可能已被复用的同名 GL 对象（泄漏优于误删）。
        /// </remarks>
        static void Unload() noexcept
        {
            ++generationCounter;
            Instance() = Gl46Procs{};
            Detail46::Core() = Detail46::Gl46Core{};
        }

        /// <summary>装填全部入口。</summary>
        /// <param name="loader">自定义装载器；为空时用 wglGetProcAddress。</param>
        /// <returns>核心 4.6 能力（计算 + DSA + 同步）齐全时 true。</returns>
        /// <remarks>
        /// 调用前必须已有当前上下文，否则 wglGetProcAddress 全部返回空。
        /// 缺失的入口只是保持 nullptr，不抛异常也不阻断装载：4.6 的某些扩展
        /// 入口在合规驱动上也可能有名无实，调用方应先用 IsComplete() 判定。
        /// </remarks>
        bool Load(Detail46::Loader loader = nullptr) noexcept
        {
            *this = Gl46Procs{};
            const Detail46::Loader effective = loader != nullptr ? loader : &Detail46::RawLoad;
            Detail46::LoadCore(effective);

            Detail46::LoadOne(effective, glCreateShader, "glCreateShader");
            Detail46::LoadOne(effective, glShaderSource, "glShaderSource");
            Detail46::LoadOne(effective, glCompileShader, "glCompileShader");
            Detail46::LoadOne(effective, glGetShaderiv, "glGetShaderiv");
            Detail46::LoadOne(effective, glGetShaderInfoLog, "glGetShaderInfoLog");
            Detail46::LoadOne(effective, glDeleteShader, "glDeleteShader");
            Detail46::LoadOne(effective, glCreateProgram, "glCreateProgram");
            Detail46::LoadOne(effective, glAttachShader, "glAttachShader");
            Detail46::LoadOne(effective, glLinkProgram, "glLinkProgram");
            Detail46::LoadOne(effective, glGetProgramiv, "glGetProgramiv");
            Detail46::LoadOne(effective, glGetProgramInfoLog, "glGetProgramInfoLog");
            Detail46::LoadOne(effective, glUseProgram, "glUseProgram");
            Detail46::LoadOne(effective, glDeleteProgram, "glDeleteProgram");
            Detail46::LoadOne(effective, glGetUniformLocation, "glGetUniformLocation");
            Detail46::LoadOne(effective, glUniform1i, "glUniform1i");
            Detail46::LoadOne(effective, glUniform1f, "glUniform1f");
            Detail46::LoadOne(effective, glUniform2f, "glUniform2f");
            Detail46::LoadOne(effective, glUniform3f, "glUniform3f");
            Detail46::LoadOne(effective, glUniform4f, "glUniform4f");
            Detail46::LoadOne(effective, glUniformMatrix4fv, "glUniformMatrix4fv");
            Detail46::LoadOne(effective, glGetUniformBlockIndex, "glGetUniformBlockIndex");
            Detail46::LoadOne(effective, glUniformBlockBinding, "glUniformBlockBinding");
            Detail46::LoadOne(effective, glGetProgramResourceIndex, "glGetProgramResourceIndex");

            Detail46::LoadOne(effective, glGenBuffers, "glGenBuffers");
            Detail46::LoadOne(effective, glDeleteBuffers, "glDeleteBuffers");
            Detail46::LoadOne(effective, glBindBuffer, "glBindBuffer");
            Detail46::LoadOne(effective, glBufferData, "glBufferData");
            Detail46::LoadOne(effective, glBufferSubData, "glBufferSubData");
            Detail46::LoadOne(effective, glBindBufferBase, "glBindBufferBase");
            Detail46::LoadOne(effective, glGenVertexArrays, "glGenVertexArrays");
            Detail46::LoadOne(effective, glBindVertexArray, "glBindVertexArray");
            Detail46::LoadOne(effective, glDeleteVertexArrays, "glDeleteVertexArrays");
            Detail46::LoadOne(effective, glVertexAttribPointer, "glVertexAttribPointer");
            Detail46::LoadOne(effective, glEnableVertexAttribArray, "glEnableVertexAttribArray");
            Detail46::LoadOne(effective, glDisableVertexAttribArray, "glDisableVertexAttribArray");
            Detail46::LoadOne(effective, glVertexAttribDivisor, "glVertexAttribDivisor");
            Detail46::LoadOne(effective, glDrawArraysInstanced, "glDrawArraysInstanced");
            Detail46::LoadOne(effective, glDrawElementsInstanced, "glDrawElementsInstanced");
            Detail46::LoadOne(effective, glBlendFuncSeparate, "glBlendFuncSeparate");
            Detail46::LoadOne(effective, glBlendEquation, "glBlendEquation");
            Detail46::LoadOne(effective, glActiveTexture, "glActiveTexture");

            Detail46::LoadOne(effective, glCreateBuffers, "glCreateBuffers");
            Detail46::LoadOne(effective, glNamedBufferStorage, "glNamedBufferStorage");
            Detail46::LoadOne(effective, glNamedBufferSubData, "glNamedBufferSubData");
            Detail46::LoadOne(effective, glGetNamedBufferSubData, "glGetNamedBufferSubData");
            Detail46::LoadOne(effective, glMapNamedBufferRange, "glMapNamedBufferRange");
            Detail46::LoadOne(effective, glUnmapNamedBuffer, "glUnmapNamedBuffer");
            Detail46::LoadOne(effective, glCreateVertexArrays, "glCreateVertexArrays");
            Detail46::LoadOne(effective, glEnableVertexArrayAttrib, "glEnableVertexArrayAttrib");
            Detail46::LoadOne(effective, glDisableVertexArrayAttrib, "glDisableVertexArrayAttrib");
            Detail46::LoadOne(effective, glVertexArrayAttribFormat, "glVertexArrayAttribFormat");
            Detail46::LoadOne(effective, glVertexArrayAttribBinding, "glVertexArrayAttribBinding");
            Detail46::LoadOne(effective, glVertexArrayVertexBuffer, "glVertexArrayVertexBuffer");
            Detail46::LoadOne(effective, glVertexArrayElementBuffer, "glVertexArrayElementBuffer");
            Detail46::LoadOne(effective, glCreateTextures, "glCreateTextures");
            Detail46::LoadOne(effective, glTextureStorage2D, "glTextureStorage2D");
            Detail46::LoadOne(effective, glTextureSubImage2D, "glTextureSubImage2D");
            Detail46::LoadOne(effective, glTextureParameteri, "glTextureParameteri");
            Detail46::LoadOne(effective, glGenerateTextureMipmap, "glGenerateTextureMipmap");
            Detail46::LoadOne(effective, glBindTextureUnit, "glBindTextureUnit");
            Detail46::LoadOne(effective, glCreateFramebuffers, "glCreateFramebuffers");
            Detail46::LoadOne(effective, glDeleteFramebuffers, "glDeleteFramebuffers");
            Detail46::LoadOne(effective, glNamedFramebufferTexture, "glNamedFramebufferTexture");
            Detail46::LoadOne(effective, glNamedFramebufferRenderbuffer, "glNamedFramebufferRenderbuffer");
            Detail46::LoadOne(effective, glCreateRenderbuffers, "glCreateRenderbuffers");
            Detail46::LoadOne(effective, glDeleteRenderbuffers, "glDeleteRenderbuffers");
            Detail46::LoadOne(effective, glNamedRenderbufferStorageMultisample,
                              "glNamedRenderbufferStorageMultisample");
            Detail46::LoadOne(effective, glBlitNamedFramebuffer, "glBlitNamedFramebuffer");
            Detail46::LoadOne(effective, glCheckNamedFramebufferStatus, "glCheckNamedFramebufferStatus");
            Detail46::LoadOne(effective, glClearNamedFramebufferfv, "glClearNamedFramebufferfv");

            Detail46::LoadOne(effective, glDispatchCompute, "glDispatchCompute");
            Detail46::LoadOne(effective, glDispatchComputeIndirect, "glDispatchComputeIndirect");
            Detail46::LoadOne(effective, glMemoryBarrier, "glMemoryBarrier");
            Detail46::LoadOne(effective, glBindImageTexture, "glBindImageTexture");
            Detail46::LoadOne(effective, glShaderStorageBlockBinding, "glShaderStorageBlockBinding");

            Detail46::LoadOne(effective, glDrawArraysIndirect, "glDrawArraysIndirect");
            Detail46::LoadOne(effective, glDrawElementsIndirect, "glDrawElementsIndirect");
            Detail46::LoadOne(effective, glMultiDrawArraysIndirect, "glMultiDrawArraysIndirect");

            Detail46::LoadOne(effective, glFenceSync, "glFenceSync");
            Detail46::LoadOne(effective, glClientWaitSync, "glClientWaitSync");
            Detail46::LoadOne(effective, glDeleteSync, "glDeleteSync");

            Detail46::LoadOne(effective, glGenQueries, "glGenQueries");
            Detail46::LoadOne(effective, glDeleteQueries, "glDeleteQueries");
            Detail46::LoadOne(effective, glBeginQuery, "glBeginQuery");
            Detail46::LoadOne(effective, glEndQuery, "glEndQuery");
            Detail46::LoadOne(effective, glGetQueryObjectiv, "glGetQueryObjectiv");
            Detail46::LoadOne(effective, glGetQueryObjectui64v, "glGetQueryObjectui64v");

            Detail46::LoadOne(effective, glDebugMessageCallback, "glDebugMessageCallback");
            Detail46::LoadOne(effective, glDebugMessageControl, "glDebugMessageControl");
            Detail46::LoadOne(effective, glPushDebugGroup, "glPushDebugGroup");
            Detail46::LoadOne(effective, glPopDebugGroup, "glPopDebugGroup");
            Detail46::LoadOne(effective, glObjectLabel, "glObjectLabel");

            Detail46::LoadOne(effective, glCreateSamplers, "glCreateSamplers");
            Detail46::LoadOne(effective, glDeleteSamplers, "glDeleteSamplers");
            Detail46::LoadOne(effective, glBindSampler, "glBindSampler");
            Detail46::LoadOne(effective, glSamplerParameteri, "glSamplerParameteri");
            Detail46::LoadOne(effective, glSamplerParameterf, "glSamplerParameterf");

            Detail46::LoadOne(effective, glGetStringi, "glGetStringi");
            Detail46::LoadOne(effective, glGetIntegeri_v, "glGetIntegeri_v");
            Detail46::LoadOne(effective, glClipControl, "glClipControl");
            Detail46::LoadOne(effective, glPolygonOffsetClamp, "glPolygonOffsetClamp");
            Detail46::LoadOne(effective, glClearBufferfv, "glClearBufferfv");
            Detail46::LoadOne(effective, glCopyImageSubData, "glCopyImageSubData");
            Detail46::LoadOne(effective, glTextureView, "glTextureView");

            return IsComplete();
        }

        /// <summary>核心入口是否齐全（计算 + DSA + 同步）。</summary>
        /// <returns>FirstMissing() 为空时 true。</returns>
        [[nodiscard]] bool IsComplete() const noexcept { return FirstMissing() == nullptr; }

        /// <summary>第一个缺失的核心入口名，供诊断直接打进日志。</summary>
        /// <returns>入口名；全部齐全时返回 nullptr。</returns>
        [[nodiscard]] const char* FirstMissing() const noexcept
        {
            struct Entry
            {
                const char* Name;
                bool Present;
            };
            const Entry entries[] = {
                {"glCreateBuffers", glCreateBuffers != nullptr},
                {"glNamedBufferStorage", glNamedBufferStorage != nullptr},
                {"glNamedBufferSubData", glNamedBufferSubData != nullptr},
                {"glMapNamedBufferRange", glMapNamedBufferRange != nullptr},
                {"glCreateVertexArrays", glCreateVertexArrays != nullptr},
                {"glCreateTextures", glCreateTextures != nullptr},
                {"glTextureStorage2D", glTextureStorage2D != nullptr},
                {"glCreateFramebuffers", glCreateFramebuffers != nullptr},
                {"glCreateSamplers", glCreateSamplers != nullptr},
                {"glCreateShader", glCreateShader != nullptr},
                {"glLinkProgram", glLinkProgram != nullptr},
                {"glGetStringi", glGetStringi != nullptr},
                {"glDispatchCompute", glDispatchCompute != nullptr},
                {"glDispatchComputeIndirect", glDispatchComputeIndirect != nullptr},
                {"glMemoryBarrier", glMemoryBarrier != nullptr},
                {"glBindImageTexture", glBindImageTexture != nullptr},
                {"glFenceSync", glFenceSync != nullptr},
                {"glClientWaitSync", glClientWaitSync != nullptr},
                {"glDeleteSync", glDeleteSync != nullptr},
            };
            for (const Entry& entry : entries)
            {
                if (!entry.Present)
                {
                    return entry.Name;
                }
            }
            return nullptr;
        }
    };

    // ========================================================================
    //  调试输出：默认回调
    //  放在 Gl46Procs 之后，因为它要读表。
    // ========================================================================
    namespace Detail46
    {
        /// <summary>默认调试回调：把驱动消息送到调试器（OutputDebugStringA），不弹窗、不记录日志文件。</summary>
        /// <param name="type">消息类型（错误 / 性能 / 警告 / 提示）。</param>
        /// <param name="id">驱动侧消息号。</param>
        /// <param name="severity">严重级别。</param>
        /// <param name="message">驱动生成的文本。</param>
        inline void ASL_GL46_CALL DefaultDebugCallback(GlEnum, GlEnum type, GlUint id, GlEnum severity,
                                                       GlSizei, const GlChar* message, const void*) noexcept
        {
            char line[1024];
            std::snprintf(line, sizeof(line), "[GL46] sev=0x%X type=0x%X id=%u: %s\n",
                          static_cast<unsigned int>(severity), static_cast<unsigned int>(type),
                          static_cast<unsigned int>(id), message == nullptr ? "" : message);
            ::OutputDebugStringA(line);
        }

        /// <summary>安装默认回调并打开 GL_DEBUG_OUTPUT。</summary>
        /// <param name="synchronous">true 时同步回调（出错点即可断点），代价是每次调用都要等驱动。</param>
        inline void InstallDefaultDebugCallback(bool synchronous) noexcept
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            Gl46Core& core = Core();
            if (procs.glDebugMessageCallback != nullptr)
            {
                procs.glDebugMessageCallback(&DefaultDebugCallback, nullptr);
            }
            if (core.glEnable != nullptr)
            {
                core.glEnable(Gl46Const::DebugOutput);
                if (synchronous)
                {
                    core.glEnable(Gl46Const::DebugOutputSynchronous);
                }
                else if (core.glDisable != nullptr)
                {
                    core.glDisable(Gl46Const::DebugOutputSynchronous);
                }
            }
            if (procs.glDebugMessageControl != nullptr)
            {
                // 默认全开（含提示级），需要静音时调用方自行再调一次。
                procs.glDebugMessageControl(Gl46Const::DontCare, Gl46Const::DontCare, Gl46Const::DontCare,
                                            0, nullptr, 1);
            }
        }
    }  // namespace Detail46

    // ========================================================================
    //  上下文创建
    // ========================================================================
    /// <summary>上下文请求参数；默认即"4.6 Core，前向兼容，单采样"。</summary>
    struct GlContextRequest
    {
        /// <summary>字段 <c>Major</c>：保存所属类型的状态。</summary>
        int Major = 4;
        /// <summary>字段 <c>Minor</c>：保存所属类型的状态。</summary>
        int Minor = 6;
        /// <summary>字段 <c>CoreProfile</c>：保存所属类型的状态。</summary>
        bool CoreProfile = true;
        /// <summary>字段 <c>ForwardCompatible</c>：保存所属类型的状态。</summary>
        bool ForwardCompatible = true;
        /// <summary>请求调试上下文（KHR_debug 消息 + 驱动侧校验层更积极）。</summary>
        bool Debug = false;
        /// <summary>MSAA 采样数；0 表示单采样，&gt;0 时优先走 wglChoosePixelFormatARB。</summary>
        int Samples = 0;
        /// <summary>字段 <c>ColorBits</c>：保存所属类型的状态。</summary>
        int ColorBits = 32;
        /// <summary>字段 <c>DepthBits</c>：保存所属类型的状态。</summary>
        int DepthBits = 24;
        /// <summary>字段 <c>StencilBits</c>：保存所属类型的状态。</summary>
        int StencilBits = 8;
    };

    namespace Detail46
    {
        /// <summary>WGL 扩展入口缓存：来自一次性的 dummy 上下文。</summary>
        struct Gl46WglArb
        {
            /// <summary>字段 <c>ChoosePixelFormat</c>：保存所属类型的状态。</summary>
            PFN_wglChoosePixelFormatARB ChoosePixelFormat = nullptr;
            /// <summary>字段 <c>CreateContextAttribs</c>：保存所属类型的状态。</summary>
            PFN_wglCreateContextAttribsARB CreateContextAttribs = nullptr;
            /// <summary>字段 <c>GetPixelFormatAttribiv</c>：保存所属类型的状态。</summary>
            PFN_wglGetPixelFormatAttribivARB GetPixelFormatAttribiv = nullptr;
            /// <summary>是否已经尝试过初始化；失败也置位，避免每次都建 dummy 窗口。</summary>
            bool Attempted = false;
        };

        /// <summary>WGL 扩展缓存的唯一实例。</summary>
        /// <returns>可写缓存。</returns>
        inline Gl46WglArb& Arb() noexcept
        {
            static Gl46WglArb arb;
            return arb;
        }

        /// <summary>建一个不显示的窗口并取它的 DC。</summary>
        /// <param name="className">已注册或待注册的窗口类名。</param>
        /// <param name="width">窗口宽（像素）。</param>
        /// <param name="height">窗口高（像素）。</param>
        /// <param name="outWindow">输出窗口句柄。</param>
        /// <param name="outDc">输出设备上下文（CS_OWNDC，随窗口销毁）。</param>
        /// <returns>成功时 true。</returns>
        /// <remarks>
        /// 类样式用 CS_OWNDC：GL 要求像素格式与 DC 一一对应，共享 DC 会让
        /// SetPixelFormat 的"只能设一次"约束在窗口之间互相污染。
        /// </remarks>
        inline bool CreateHiddenWindow(const wchar_t* className, int width, int height,
                                       HWND& outWindow, HDC& outDc) noexcept
        {
            const HINSTANCE instance = ::GetModuleHandleW(nullptr);
            WNDCLASSEXW descriptor{};
            descriptor.cbSize = sizeof(descriptor);
            descriptor.style = CS_OWNDC;
            descriptor.lpfnWndProc = ::DefWindowProcW;
            descriptor.hInstance = instance;
            descriptor.lpszClassName = className;
            if (::RegisterClassExW(&descriptor) == 0 && ::GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
            {
                return false;
            }
            const HWND window = ::CreateWindowExW(0, className, L"ASL GL46", WS_POPUP, 0, 0, width, height,
                                                  nullptr, nullptr, instance, nullptr);
            if (window == nullptr)
            {
                return false;
            }
            HDC dc = ::GetDC(window);
            if (dc == nullptr)
            {
                ::DestroyWindow(window);
                return false;
            }
            outWindow = window;
            outDc = dc;
            return true;
        }

        /// <summary>用一次性的 legacy 上下文取 wglChoosePixelFormatARB / wglCreateContextAttribsARB。</summary>
        /// <returns>CreateContextAttribs 可用时 true。</returns>
        /// <remarks>
        /// ARB 入口只在"已有当前上下文"时才被 wglGetProcAddress 认识，所以必须
        /// 先建一个 1.1 上下文。这个 dummy 窗口/上下文用完立刻销毁，不留给调用方；
        /// 结果缓存在 Arb() 里，第二次调用直接返回。失败也缓存，避免每个 Create
        /// 都白建一次窗口。
        /// </remarks>
        inline bool InitializeArb() noexcept
        {
            Gl46WglArb& arb = Arb();
            if (arb.Attempted)
            {
                return arb.CreateContextAttribs != nullptr;
            }
            arb.Attempted = true;

            HWND window = nullptr;
            HDC dc = nullptr;
            if (!CreateHiddenWindow(L"ASL.Gl46.Dummy", 8, 8, window, dc))
            {
                return false;
            }

            PIXELFORMATDESCRIPTOR format{};
            format.nSize = sizeof(format);
            format.nVersion = 1;
            format.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
            format.iPixelType = PFD_TYPE_RGBA;
            format.cColorBits = 32;
            format.cDepthBits = 24;
            format.cStencilBits = 8;
            format.iLayerType = PFD_MAIN_PLANE;
            const int pixelFormat = ::ChoosePixelFormat(dc, &format);
            if (pixelFormat == 0 || ::SetPixelFormat(dc, pixelFormat, &format) == 0)
            {
                ::DestroyWindow(window);
                return false;
            }
            const HGLRC context = ::wglCreateContext(dc);
            if (context == nullptr)
            {
                ::DestroyWindow(window);
                return false;
            }
            if (::wglMakeCurrent(dc, context) == 0)
            {
                ::wglDeleteContext(context);
                ::DestroyWindow(window);
                return false;
            }

            LoadOne(&RawLoad, arb.ChoosePixelFormat, "wglChoosePixelFormatARB");
            LoadOne(&RawLoad, arb.CreateContextAttribs, "wglCreateContextAttribsARB");
            LoadOne(&RawLoad, arb.GetPixelFormatAttribiv, "wglGetPixelFormatAttribivARB");

            ::wglMakeCurrent(nullptr, nullptr);
            ::wglDeleteContext(context);
            ::DestroyWindow(window);
            return arb.CreateContextAttribs != nullptr;
        }

        /// <summary>按请求挑像素格式并设到 DC 上。</summary>
        /// <param name="dc">目标 DC；同一 DC 只应调用一次 SetPixelFormat。</param>
        /// <param name="request">请求参数（用到颜色/深度/模板位与采样数）。</param>
        /// <returns>DC 上有可用像素格式时 true。</returns>
        /// <remarks>
        /// 有 MSAA 请求且 ARB 入口可用时走 wglChoosePixelFormatARB，否则退回
        /// ChoosePixelFormat（无 MSAA）。SetPixelFormat 返回失败时仍返回 true：
        /// 调用方可能传进来一个已经设过格式的 DC，这时"失败"其实是幂等冲突，
        /// 真正的判据是随后的上下文创建是否成功。
        /// </remarks>
        inline bool ApplyPixelFormat(HDC dc, const GlContextRequest& request) noexcept
        {
            Gl46WglArb& arb = Arb();
            if (request.Samples > 0 && arb.ChoosePixelFormat != nullptr)
            {
                const int attributes[] = {
                    Gl46Const::WglDrawToWindow, 1,
                    Gl46Const::WglSupportOpenGL, 1,
                    Gl46Const::WglDoubleBuffer, 1,
                    Gl46Const::WglPixelType, Gl46Const::WglTypeRgba,
                    Gl46Const::WglColorBits, request.ColorBits,
                    Gl46Const::WglDepthBits, request.DepthBits,
                    Gl46Const::WglStencilBits, request.StencilBits,
                    Gl46Const::WglSampleBuffers, 1,
                    Gl46Const::WglSamples, request.Samples,
                    Gl46Const::WglAcceleration, Gl46Const::WglFullAcceleration,
                    0};
                int pixelFormat = 0;
                UINT count = 0;
                if (arb.ChoosePixelFormat(dc, attributes, nullptr, 1, &pixelFormat, &count) != 0 && count > 0)
                {
                    PIXELFORMATDESCRIPTOR descriptor{};
                    if (::DescribePixelFormat(dc, pixelFormat, sizeof(descriptor), &descriptor) != 0 &&
                        ::SetPixelFormat(dc, pixelFormat, &descriptor) != 0)
                    {
                        return true;
                    }
                }
            }

            PIXELFORMATDESCRIPTOR descriptor{};
            descriptor.nSize = sizeof(descriptor);
            descriptor.nVersion = 1;
            descriptor.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
            descriptor.iPixelType = PFD_TYPE_RGBA;
            descriptor.cColorBits = static_cast<BYTE>(request.ColorBits);
            descriptor.cDepthBits = static_cast<BYTE>(request.DepthBits);
            descriptor.cStencilBits = static_cast<BYTE>(request.StencilBits);
            descriptor.iLayerType = PFD_MAIN_PLANE;
            const int pixelFormat = ::ChoosePixelFormat(dc, &descriptor);
            if (pixelFormat == 0)
            {
                return false;
            }
            if (::SetPixelFormat(dc, pixelFormat, &descriptor) == 0)
            {
                return true;
            }
            return true;
        }

        /// <summary>按 4.6 → 4.5 → 4.3 → 3.3 逐级回退创建上下文。</summary>
        /// <param name="dc">已设像素格式的 DC。</param>
        /// <param name="request">请求参数（Major/Minor 作为上限）。</param>
        /// <param name="majorOut">实际创建的版本主号；退回 legacy 时为 0。</param>
        /// <param name="minorOut">实际创建的版本次号；退回 legacy 时为 0。</param>
        /// <returns>上下文句柄；全部失败时 nullptr（此时不产生任何泄漏）。</returns>
        /// <remarks>
        /// 逐级回退而不是"一次 4.6 失败就放弃"：远程桌面、旧驱动、虚拟机的
        /// ICD 常常只到 4.5 或 3.3，能跑起来比严格 4.6 更有价值。最后一级
        /// wglCreateContext 拿到的是兼容档上下文（可能是 1.1 软件实现），
        /// 只保证 glGetString 一类 1.1 调用可用。
        /// </remarks>
        inline HGLRC CreateContextWithFallback(HDC dc, const GlContextRequest& request,
                                               int& majorOut, int& minorOut) noexcept
        {
            Gl46WglArb& arb = Arb();
            majorOut = 0;
            minorOut = 0;
            if (arb.CreateContextAttribs != nullptr)
            {
                const int candidates[4][2] = {{4, 6}, {4, 5}, {4, 3}, {3, 3}};
                for (const auto& candidate : candidates)
                {
                    const int major = candidate[0];
                    const int minor = candidate[1];
                    if (major > request.Major || (major == request.Major && minor > request.Minor))
                    {
                        continue;
                    }
                    int flags = 0;
                    if (request.ForwardCompatible)
                    {
                        flags |= Gl46Const::WglContextForwardCompatibleBit;
                    }
                    if (request.Debug)
                    {
                        flags |= Gl46Const::WglContextDebugBit;
                    }
                    const int attributes[] = {
                        Gl46Const::WglContextMajorVersion, major,
                        Gl46Const::WglContextMinorVersion, minor,
                        Gl46Const::WglContextProfileMask,
                        request.CoreProfile ? Gl46Const::WglContextCoreProfileBit
                                            : Gl46Const::WglContextCompatibilityProfileBit,
                        Gl46Const::WglContextFlags, flags,
                        0};
                    const HGLRC context = arb.CreateContextAttribs(dc, nullptr, attributes);
                    if (context != nullptr)
                    {
                        majorOut = major;
                        minorOut = minor;
                        return context;
                    }
                }
            }
            const HGLRC legacy = ::wglCreateContext(dc);
            return legacy;
        }
    }  // namespace Detail46

    /// <summary>拥有一个 HGLRC 的 4.6 上下文；move-only，析构释放。</summary>
    class GlContext46 final
    {
    public:
        /// <summary>构造 <c>GlContext46</c>：按参数初始化实例。</summary>
        GlContext46() = default;

        /// <summary>构造 <c>GlContext46</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const GlContext46&amp;</c>。</param>
        GlContext46(const GlContext46&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const GlContext46&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        GlContext46& operator=(const GlContext46&) = delete;

        /// <summary>接管另一个上下文的句柄与窗口所有权。</summary>
        /// <param name="other">源对象，移出后为空。</param>
        GlContext46(GlContext46&& other) noexcept
            : context(other.context), dc(other.dc), window(other.window), ownsWindow(other.ownsWindow)
        {
            other.context = nullptr;
            other.dc = nullptr;
            other.window = nullptr;
            other.ownsWindow = false;
        }

        /// <summary>释放自身后接管源对象。</summary>
        /// <param name="other">源对象，移出后为空。</param>
        /// <returns>自身引用。</returns>
        GlContext46& operator=(GlContext46&& other) noexcept
        {
            if (this != &other)
            {
                Destroy();
                context = other.context;
                dc = other.dc;
                window = other.window;
                ownsWindow = other.ownsWindow;
                other.context = nullptr;
                other.dc = nullptr;
                other.window = nullptr;
                other.ownsWindow = false;
            }
            return *this;
        }

        /// <summary>释放上下文；若它是当前线程的当前上下文，先解绑。</summary>
        ~GlContext46() { Destroy(); }

        /// <summary>在已有 DC 上创建上下文。</summary>
        /// <param name="dc">窗口或内存 DC；本函数会设置像素格式。</param>
        /// <param name="request">版本 / Profile / MSAA / 位深请求。</param>
        /// <param name="out">输出上下文；失败时保持原状。</param>
        /// <returns>拿到可用上下文时 true（含回退到 4.5/4.3/3.3/legacy）。</returns>
        /// <remarks>
        /// 成功后上下文**已经**在调用线程上 current，并已自动装填 Gl46Procs；
        /// 装填是否完整取决于实际版本（回退到 3.3 时 DSA/计算入口自然缺失，
        /// 用 Gl46Procs::IsComplete() 判定）。同一 DC 上重复调用会因
        /// SetPixelFormat 只能设一次而表现不确定，需要多个上下文请各自准备 DC。
        /// </remarks>
        static bool Create(HDC dc, const GlContextRequest& request, GlContext46& out)
        {
            if (dc == nullptr)
            {
                return false;
            }
            Detail46::InitializeArb();
            out.Destroy();
            if (!Detail46::ApplyPixelFormat(dc, request))
            {
                return false;
            }
            int major = 0;
            int minor = 0;
            const HGLRC context = Detail46::CreateContextWithFallback(dc, request, major, minor);
            if (context == nullptr)
            {
                return false;
            }
            if (::wglMakeCurrent(dc, context) == 0)
            {
                ::wglDeleteContext(context);
                return false;
            }
            out.context = context;
            out.dc = dc;
            out.window = nullptr;
            out.ownsWindow = false;
            Gl46Procs::Instance().Load();
            if (request.Debug)
            {
                Detail46::InstallDefaultDebugCallback(false);
            }
            return true;
        }

        /// <summary>自建隐藏窗口并创建上下文，调用方不需要准备任何窗口资源。</summary>
        /// <param name="request">版本 / Profile / MSAA / 位深请求。</param>
        /// <param name="out">输出上下文；失败时保持原状。</param>
        /// <returns>成功时 true；窗口与 DC 由 out 析构时一并销毁。</returns>
        /// <remarks>
        /// 适合后台渲染、计算、离线烘焙等没有窗口系统的场景。创建过程会先建
        /// 一个 8×8 的 dummy 窗口取 ARB 入口（见 InitializeArb），成功后再建
        /// 64×64 的真实窗口；dummy 用完立即销毁。
        /// </remarks>
        static bool CreateOnHiddenWindow(const GlContextRequest& request, GlContext46& out)
        {
            HWND window = nullptr;
            HDC dc = nullptr;
            if (!Detail46::CreateHiddenWindow(L"ASL.Gl46.Window", 64, 64, window, dc))
            {
                return false;
            }
            if (!Create(dc, request, out))
            {
                ::ReleaseDC(window, dc);
                ::DestroyWindow(window);
                return false;
            }
            out.window = window;
            out.ownsWindow = true;
            return true;
        }

        /// <summary>把上下文绑到调用线程。</summary>
        /// <remarks>没有上下文时等价于解绑；跨线程调用前必须确保 HGLRC 未被其他线程占用。</remarks>
        void MakeCurrent()
        {
            if (context != nullptr)
            {
                ::wglMakeCurrent(dc, context);
            }
            else
            {
                ::wglMakeCurrent(nullptr, nullptr);
            }
        }

        /// <summary>从当前线程解绑（上下文本身保留，可再次 MakeCurrent）。</summary>
        void ReleaseCurrent()
        {
            if (context != nullptr && ::wglGetCurrentContext() == context)
            {
                ::wglMakeCurrent(nullptr, nullptr);
            }
        }

        /// <summary>判断本上下文是否就是调用线程的当前上下文。</summary>
        /// <returns>是当前上下文时 true。</returns>
        [[nodiscard]] bool IsCurrent() const noexcept
        {
            return context != nullptr && ::wglGetCurrentContext() == context;
        }

        /// <summary>主版本号。</summary>
        /// <returns>版本主号；无上下文或 legacy 上下文解析失败时为 0。</returns>
        /// <remarks>
        /// 优先查 GL_MAJOR_VERSION（3.0+ 才有），拿不到时解析 GL_VERSION 字符串
        /// 的前导数字，这样 1.1 兼容档也能报出真实版本。
        /// </remarks>
        [[nodiscard]] int MajorVersion() const noexcept
        {
            return VersionComponent(0);
        }

        /// <summary>次版本号。</summary>
        /// <returns>版本次号；无上下文或解析失败时为 0。</returns>
        [[nodiscard]] int MinorVersion() const noexcept
        {
            return VersionComponent(1);
        }

        /// <summary>版本是否不低于给定值。</summary>
        /// <param name="major">要求的主版本。</param>
        /// <param name="minor">要求的次版本。</param>
        /// <returns>满足 (major, minor) 或更高时 true。</returns>
        [[nodiscard]] bool IsAtLeast(int major, int minor) const noexcept
        {
            const int actualMajor = MajorVersion();
            const int actualMinor = MinorVersion();
            if (actualMajor != major)
            {
                return actualMajor > major;
            }
            return actualMinor >= minor;
        }

        /// <summary>底层 HGLRC 句柄（交给外部 API 时用）。</summary>
        /// <returns>上下文句柄；空对象为 nullptr。</returns>
        [[nodiscard]] HGLRC Handle() const noexcept { return context; }

        /// <summary>创建时使用的 DC。</summary>
        /// <returns>设备上下文；空对象为 nullptr。</returns>
        [[nodiscard]] HDC DeviceContext() const noexcept { return dc; }

        /// <summary>自建隐藏窗口的句柄（CreateOnHiddenWindow 才有）。</summary>
        /// <returns>窗口句柄；由外部提供 DC 时为 nullptr。</returns>
        [[nodiscard]] HWND Window() const noexcept { return window; }

    private:
        /// <summary>取版本的某一分量（0 = 主，1 = 次）。</summary>
        /// <param name="component">0 或 1。</param>
        /// <returns>版本分量；取不到时为 0。</returns>
        [[nodiscard]] int VersionComponent(int component) const noexcept
        {
            if (!IsCurrent())
            {
                return 0;
            }
            Detail46::Gl46Core& core = Detail46::Core();
            if (core.glGetIntegerv != nullptr)
            {
                GlInt major = 0;
                GlInt minor = 0;
                core.glGetIntegerv(Gl46Const::MajorVersion, &major);
                core.glGetIntegerv(Gl46Const::MinorVersion, &minor);
                if (major > 0)
                {
                    return component == 0 ? static_cast<int>(major) : static_cast<int>(minor);
                }
            }
            if (core.glGetString == nullptr)
            {
                return 0;
            }
            const char* text = Detail46::AsText(core.glGetString(Gl46Const::Version));
            const int major = Detail46::ParseLeadingInt(text);
            const char* dot = text;
            while (*dot != '\0' && *dot != '.')
            {
                ++dot;
            }
            const int minor = *dot == '.' ? Detail46::ParseLeadingInt(dot + 1) : 0;
            return component == 0 ? major : minor;
        }

        /// <summary>释放上下文与自建窗口；可重复调用。</summary>
        void Destroy() noexcept
        {
            if (context != nullptr)
            {
                if (::wglGetCurrentContext() == context)
                {
                    ::wglMakeCurrent(nullptr, nullptr);
                }
                ::wglDeleteContext(context);
                context = nullptr;
            }
            if (ownsWindow && window != nullptr)
            {
                if (dc != nullptr)
                {
                    ::ReleaseDC(window, dc);
                }
                ::DestroyWindow(window);
            }
            dc = nullptr;
            window = nullptr;
            ownsWindow = false;
        }

        HGLRC context = nullptr;
        HDC dc = nullptr;
        HWND window = nullptr;
        bool ownsWindow = false;
    };

    // ========================================================================
    //  能力查询
    // ========================================================================
    /// <summary>设备与能力摘要；字段在 Query() 里一次性填好，之后只读。</summary>
    struct Gl46Info
    {
        /// <summary>字段 <c>Vendor</c>：保存所属类型的状态。</summary>
        String Vendor;
        /// <summary>字段 <c>Renderer</c>：保存所属类型的状态。</summary>
        String Renderer;
        /// <summary>字段 <c>Version</c>：保存所属类型的状态。</summary>
        String Version;
        /// <summary>字段 <c>ShadingLanguageVersion</c>：保存所属类型的状态。</summary>
        String ShadingLanguageVersion;
        /// <summary>字段 <c>Major</c>：保存所属类型的状态。</summary>
        int Major = 0;
        /// <summary>字段 <c>Minor</c>：保存所属类型的状态。</summary>
        int Minor = 0;
        /// <summary>字段 <c>MaxShaderStorageBlockSize</c>：保存所属类型的状态。</summary>
        Int64 MaxShaderStorageBlockSize = 0;
        /// <summary>字段 <c>MaxComputeWorkGroupInvocations</c>：保存所属类型的状态。</summary>
        int MaxComputeWorkGroupInvocations = 0;
        /// <summary>字段 <c>MaxComputeWorkGroupCount</c>：保存所属类型的状态。</summary>
        int MaxComputeWorkGroupCount[3] = {0, 0, 0};
        /// <summary>字段 <c>MaxComputeWorkGroupSize</c>：保存所属类型的状态。</summary>
        int MaxComputeWorkGroupSize[3] = {0, 0, 0};
        /// <summary>字段 <c>MaxTextureSize</c>：保存所属类型的状态。</summary>
        int MaxTextureSize = 0;
        /// <summary>字段 <c>MaxSamples</c>：保存所属类型的状态。</summary>
        int MaxSamples = 0;
        /// <summary>字段 <c>MaxAnisotropy</c>：保存所属类型的状态。</summary>
        float MaxAnisotropy = 0.0f;
        /// <summary>扩展名清单；Query() 返回前已按字典序排好，HasExtension 依赖这一点。</summary>
        Collections::List<String> Extensions;

        /// <summary>读取当前上下文的全部摘要字段。</summary>
        /// <returns>填好的摘要；没有当前上下文时返回全零对象。</returns>
        /// <remarks>
        /// 必须在有当前上下文的线程上调用。扩展清单优先用 glGetStringi
        /// 逐条取（3.0+），拿不到再退回 glGetString(GL_EXTENSIONS) 的空格分隔
        /// 整串 —— 后者在 4.6 core 里已被移除，只在兼容档上下文出现。
        /// </remarks>
        [[nodiscard]] static Gl46Info Query()
        {
            Gl46Info info;
            if (::wglGetCurrentContext() == nullptr)
            {
                return info;
            }
            Detail46::Gl46Core& core = Detail46::Core();
            Gl46Procs& procs = Gl46Procs::Instance();
            if (core.glGetString != nullptr)
            {
                info.Vendor = String(Detail46::AsText(core.glGetString(Gl46Const::Vendor)));
                info.Renderer = String(Detail46::AsText(core.glGetString(Gl46Const::Renderer)));
                info.Version = String(Detail46::AsText(core.glGetString(Gl46Const::Version)));
                info.ShadingLanguageVersion =
                    String(Detail46::AsText(core.glGetString(Gl46Const::ShadingLanguageVersion)));
            }
            if (core.glGetIntegerv != nullptr)
            {
                GlInt major = 0;
                GlInt minor = 0;
                core.glGetIntegerv(Gl46Const::MajorVersion, &major);
                core.glGetIntegerv(Gl46Const::MinorVersion, &minor);
                info.Major = static_cast<int>(major);
                info.Minor = static_cast<int>(minor);
                if (info.Major <= 0)
                {
                    info.Major = Detail46::ParseLeadingInt(info.Version.Data());
                    const char* dot = info.Version.Data();
                    while (*dot != '\0' && *dot != '.')
                    {
                        ++dot;
                    }
                    info.Minor = *dot == '.' ? Detail46::ParseLeadingInt(dot + 1) : 0;
                }
                GlInt shaderStorageSize = 0;
                core.glGetIntegerv(Gl46Const::MaxShaderStorageBlockSize, &shaderStorageSize);
                info.MaxShaderStorageBlockSize = static_cast<Int64>(shaderStorageSize);
                GlInt invocations = 0;
                core.glGetIntegerv(Gl46Const::MaxComputeWorkGroupInvocations, &invocations);
                info.MaxComputeWorkGroupInvocations = static_cast<int>(invocations);
                // 这两项是**带索引**的状态（每个轴一个值），必须用 glGetIntegeri_v；
                // 用 glGetIntegerv 会因 INVALID_ENUM 静默留 0。
                if (procs.glGetIntegeri_v != nullptr)
                {
                    for (GlUint axis = 0u; axis < 3u; ++axis)
                    {
                        procs.glGetIntegeri_v(Gl46Const::MaxComputeWorkGroupCount, axis,
                                             &info.MaxComputeWorkGroupCount[axis]);
                        procs.glGetIntegeri_v(Gl46Const::MaxComputeWorkGroupSize, axis,
                                             &info.MaxComputeWorkGroupSize[axis]);
                    }
                }
                GlInt textureSize = 0;
                core.glGetIntegerv(Gl46Const::MaxTextureSize, &textureSize);
                info.MaxTextureSize = static_cast<int>(textureSize);
                GlInt samples = 0;
                core.glGetIntegerv(Gl46Const::MaxSamples, &samples);
                info.MaxSamples = static_cast<int>(samples);
            }
            if (core.glGetFloatv != nullptr)
            {
                GlFloat anisotropy = 0.0f;
                core.glGetFloatv(Gl46Const::MaxTextureMaxAnisotropy, &anisotropy);
                info.MaxAnisotropy = anisotropy;
            }

            bool collected = false;
            if (core.glGetIntegerv != nullptr && procs.glGetStringi != nullptr)
            {
                GlInt count = 0;
                core.glGetIntegerv(Gl46Const::NumExtensions, &count);
                if (count > 0)
                {
                    info.Extensions.Reserve(static_cast<SizeType>(count));
                    for (GlInt index = 0; index < count; ++index)
                    {
                        const char* name = Detail46::AsText(
                            procs.glGetStringi(Gl46Const::Extensions, static_cast<GlUint>(index)));
                        if (*name != '\0')
                        {
                            info.Extensions.Add(String(name));
                        }
                    }
                    collected = true;
                }
            }
            if (!collected && core.glGetString != nullptr)
            {
                const char* all = Detail46::AsText(core.glGetString(Gl46Const::Extensions));
                const char* cursor = all;
                while (*cursor != '\0')
                {
                    while (*cursor == ' ')
                    {
                        ++cursor;
                    }
                    const char* start = cursor;
                    while (*cursor != '\0' && *cursor != ' ')
                    {
                        ++cursor;
                    }
                    if (cursor != start)
                    {
                        info.Extensions.Add(String(start, static_cast<SizeType>(cursor - start)));
                    }
                }
            }
            if (info.Extensions.Count() > 1)
            {
                info.Extensions.Sort();
            }
            return info;
        }

        /// <summary>扩展是否受支持（对已排序清单做二分）。</summary>
        /// <param name="name">扩展名，例如 <c>"GL_ARB_bindless_texture"</c>；大小写敏感。</param>
        /// <returns>存在时 true。</returns>
        [[nodiscard]] bool HasExtension(const StringView& name) const noexcept
        {
            SizeType low = 0;
            SizeType high = Extensions.Count();
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                const int order = Extensions[middle].CompareTo(name);
                if (order == 0)
                {
                    return true;
                }
                if (order < 0)
                {
                    low = middle + 1;
                }
                else
                {
                    high = middle;
                }
            }
            return false;
        }

        /// <summary>多行人读摘要，直接丢进日志或异常信息即可。</summary>
        /// <returns>形如 <c>"Vendor : ...\nContext: 4.6\n..."</c> 的文本。</returns>
        [[nodiscard]] String ToText() const
        {
            String text;
            text.Append("Vendor    : ").Append(Vendor).Append('\n');
            text.Append("Renderer  : ").Append(Renderer).Append('\n');
            text.Append("Version   : ").Append(Version).Append('\n');
            text.Append("GLSL      : ").Append(ShadingLanguageVersion).Append('\n');
            text.Append("Context   : ");
            Detail46::AppendInt(text, Major);
            text.Append('.');
            Detail46::AppendInt(text, Minor);
            text.Append('\n');
            text.Append("Max SSBO  : ");
            Detail46::AppendInt(text, static_cast<long long>(MaxShaderStorageBlockSize));
            text.Append('\n');
            text.Append("Max tex   : ");
            Detail46::AppendInt(text, MaxTextureSize);
            text.Append(", samples=");
            Detail46::AppendInt(text, MaxSamples);
            text.Append(", anisotropy=");
            Detail46::AppendFloat(text, MaxAnisotropy);
            text.Append('\n');
            text.Append("Compute   : invocations=");
            Detail46::AppendInt(text, MaxComputeWorkGroupInvocations);
            text.Append(", count=");
            for (int axis = 0; axis < 3; ++axis)
            {
                if (axis != 0)
                {
                    text.Append('x');
                }
                Detail46::AppendInt(text, MaxComputeWorkGroupCount[axis]);
            }
            text.Append(", size=");
            for (int axis = 0; axis < 3; ++axis)
            {
                if (axis != 0)
                {
                    text.Append('x');
                }
                Detail46::AppendInt(text, MaxComputeWorkGroupSize[axis]);
            }
            text.Append('\n');
            text.Append("Extensions: ");
            Detail46::AppendInt(text, static_cast<long long>(Extensions.Count()));
            text.Append('\n');
            return text;
        }
    };

    // ========================================================================
    //  RAII 包装（全部 DSA，move-only，析构释放）
    //  统一约定：构造时若入口缺失就保持 0 号句柄，之后每个会碰到 GL 的方法
    //  都先查表，缺入口返回 false/nullptr 而不是调用空指针。
    // ========================================================================

    /// <summary>不可变存储缓冲（DSA，glNamedBufferStorage）。</summary>
    /// <remarks>
    /// 用不可变存储而不是 glNamedBufferData：4.6 里 glMapNamedBufferRange 的
    /// persistent/coherent 映射只对不可变存储有效，且驱动能据此做更好的放置。
    /// 需要重新分配时只能新建对象 —— 这是 GL 的语义，不是本包装的限制。
    /// </remarks>
    class Gl46Buffer final
    {
    public:
        /// <summary>构造 <c>Gl46Buffer</c>：按参数初始化实例。</summary>
        Gl46Buffer() = default;

        /// <summary>构造 <c>Gl46Buffer</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Gl46Buffer&amp;</c>。</param>
        Gl46Buffer(const Gl46Buffer&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const Gl46Buffer&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        Gl46Buffer& operator=(const Gl46Buffer&) = delete;

        /// <summary>转移句柄与大小记录。</summary>
        /// <param name="other">源对象，移出后句柄清零。</param>
        Gl46Buffer(Gl46Buffer&& other) noexcept : handle(other.handle), ownerGeneration(other.ownerGeneration), byteSize(other.byteSize)
        {
            other.handle = 0u;
            other.byteSize = 0;
        }

        /// <summary>释放自身后接管源对象。</summary>
        /// <param name="other">源对象，移出后句柄清零。</param>
        /// <returns>自身引用。</returns>
        Gl46Buffer& operator=(Gl46Buffer&& other) noexcept
        {
            if (this != &other)
            {
                Destroy();
                handle = other.handle;
                byteSize = other.byteSize;
                other.handle = 0u;
                other.byteSize = 0;
            }
            return *this;
        }

        /// <summary>删除 GL 缓冲；表为空或句柄为 0 时无操作。</summary>
        ~Gl46Buffer() { Destroy(); }

        /// <summary>分配不可变存储并（可选）上传初始数据。</summary>
        /// <param name="size">字节数。</param>
        /// <param name="data">初始数据；为空表示只分配不初始化。</param>
        /// <param name="flags">用途位，例如 <c>DynamicStorageBit</c> / <c>MapPersistentBit</c>。</param>
        /// <returns>成功时 true；入口缺失或 size 为负时 false。</returns>
        /// <remarks>只能对同一个对象调用一次：不可变存储不允许二次 glNamedBufferStorage。</remarks>
        bool Storage(GlSizeiptr size, const void* data, GlBitfield flags)
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (size < 0 || procs.glCreateBuffers == nullptr || procs.glNamedBufferStorage == nullptr)
            {
                return false;
            }
            if (!EnsureCreated(procs))
            {
                return false;
            }
            procs.glNamedBufferStorage(handle, size, data, flags);
            byteSize = size;
            return true;
        }

        /// <summary>写入子区间。</summary>
        /// <param name="offset">字节偏移，须落在 [0, Size() - size]。</param>
        /// <param name="size">字节数。</param>
        /// <param name="data">源数据，不得为空。</param>
        /// <returns>成功时 true；入口缺失或对象为空时 false。</returns>
        bool SubData(GlIntptr offset, GlSizeiptr size, const void* data)
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (handle == 0u || data == nullptr || procs.glNamedBufferSubData == nullptr)
            {
                return false;
            }
            procs.glNamedBufferSubData(handle, offset, size, data);
            return true;
        }

        /// <summary>映射一段区间。</summary>
        /// <param name="offset">字节偏移。</param>
        /// <param name="size">映射长度。</param>
        /// <param name="access">访问位，例如 <c>MapReadBit | MapWriteBit</c>。</param>
        /// <returns>映射到的 CPU 地址；失败或入口缺失时 nullptr。</returns>
        /// <remarks>映射期间不得删除/重建该缓冲；用完必须 Unmap()，否则驱动无法回收。</remarks>
        void* MapRange(GlIntptr offset, GlSizeiptr size, GlBitfield access)
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (handle == 0u || procs.glMapNamedBufferRange == nullptr)
            {
                return nullptr;
            }
            return procs.glMapNamedBufferRange(handle, offset, size, access);
        }

        /// <summary>解除映射。</summary>
        /// <returns>成功时 true（驱动返回 GL_TRUE）；未映射或入口缺失时 false。</returns>
        bool Unmap()
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (handle == 0u || procs.glUnmapNamedBuffer == nullptr)
            {
                return false;
            }
            return procs.glUnmapNamedBuffer(handle) != 0u;
        }

        /// <summary>把缓冲绑到某个索引化目标（UBO/SSBO/图像）。</summary>
        /// <param name="target">目标，例如 <c>ShaderStorageBuffer</c>。</param>
        /// <param name="index">绑定索引，须小于该目标的上限。</param>
        /// <returns>成功时 true；入口缺失或对象为空时 false。</returns>
        bool BindBase(GlEnum target, GlUint index) const
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (handle == 0u || procs.glBindBufferBase == nullptr)
            {
                return false;
            }
            procs.glBindBufferBase(target, index, handle);
            return true;
        }

        /// <summary>GL 对象名。</summary>
        /// <returns>句柄；空对象为 0。</returns>
        [[nodiscard]] GlUint Handle() const noexcept { return handle; }

        /// <summary>分配时记录的字节数。</summary>
        /// <returns>大小；未分配为 0。</returns>
        [[nodiscard]] GlSizeiptr Size() const noexcept { return byteSize; }

    private:
        /// <summary>确保句柄存在（首次使用时惰性创建）。</summary>
        /// <param name="procs">已确认 glCreateBuffers 可用的函数表。</param>
        /// <returns>句柄非 0 时 true。</returns>
        bool EnsureCreated(Gl46Procs& procs)
        {
            if (handle != 0u)
            {
                return true;
            }
            procs.glCreateBuffers(1, &handle);
            ownerGeneration = Gl46Procs::Generation();
            return handle != 0u;
        }

        /// <summary>删除缓冲；可重复调用。</summary>
        void Destroy() noexcept
        {
            if (handle != 0u && ownerGeneration == Gl46Procs::Generation())
            {
                Gl46Procs& procs = Gl46Procs::Instance();
                if (procs.glDeleteBuffers != nullptr)
                {
                    procs.glDeleteBuffers(1, &handle);
                }
            }
            handle = 0u;
            byteSize = 0;
        }

        GlUint handle = 0u;

        UInt64 ownerGeneration = Gl46Procs::Generation();
        GlSizeiptr byteSize = 0;
    };

    /// <summary>顶点数组对象（DSA：全部设置都带 vaobj 参数，不 bind）。</summary>
    class Gl46VertexArray final
    {
    public:
        /// <summary>立即创建一个 VAO；入口缺失时保持 0 号句柄。</summary>
        Gl46VertexArray()
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (procs.glCreateVertexArrays != nullptr)
            {
                procs.glCreateVertexArrays(1, &handle);
                ownerGeneration = Gl46Procs::Generation();
            }
        }

        /// <summary>构造 <c>Gl46VertexArray</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Gl46VertexArray&amp;</c>。</param>
        Gl46VertexArray(const Gl46VertexArray&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const Gl46VertexArray&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        Gl46VertexArray& operator=(const Gl46VertexArray&) = delete;

        /// <summary>转移句柄。</summary>
        /// <param name="other">源对象，移出后句柄清零。</param>
        Gl46VertexArray(Gl46VertexArray&& other) noexcept : handle(other.handle), ownerGeneration(other.ownerGeneration) { other.handle = 0u; }

        /// <summary>释放自身后接管源对象。</summary>
        /// <param name="other">源对象，移出后句柄清零。</param>
        /// <returns>自身引用。</returns>
        Gl46VertexArray& operator=(Gl46VertexArray&& other) noexcept
        {
            if (this != &other)
            {
                Destroy();
                handle = other.handle;
                ownerGeneration = other.ownerGeneration;
handle = other.handle;
                other.handle = 0u;
            }
            return *this;
        }

        /// <summary>删除 VAO；表为空或句柄为 0 时无操作。</summary>
        ~Gl46VertexArray() { Destroy(); }

        /// <summary>把缓冲绑到一个顶点缓冲绑定槽。</summary>
        /// <param name="bindingIndex">绑定槽号（与 attrib 的 binding 对应）。</param>
        /// <param name="buffer">顶点缓冲。</param>
        /// <param name="offset">首个顶点的字节偏移。</param>
        /// <param name="stride">顶点步长（字节）。</param>
        void BindVertexBuffer(GlUint bindingIndex, const Gl46Buffer& buffer, GlIntptr offset, GlSizei stride)
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (handle != 0u && procs.glVertexArrayVertexBuffer != nullptr)
            {
                procs.glVertexArrayVertexBuffer(handle, bindingIndex, buffer.Handle(), offset, stride);
            }
        }

        /// <summary>声明一个属性的格式（分量数 / 类型 / 归一化 / 槽内偏移）。</summary>
        /// <param name="attribIndex">属性位置，对应着色器里的 <c>layout(location=...)</c>。</param>
        /// <param name="size">分量数 1~4，或 <c>GL_BGRA</c>。</param>
        /// <param name="type">分量类型，例如 <c>Float</c>。</param>
        /// <param name="normalized">整型分量是否归一化到 [0,1]。</param>
        /// <param name="relativeOffset">相对绑定槽起点的字节偏移。</param>
        void AttribFormat(GlUint attribIndex, GlInt size, GlEnum type, bool normalized, GlUint relativeOffset)
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (handle != 0u && procs.glVertexArrayAttribFormat != nullptr)
            {
                procs.glVertexArrayAttribFormat(handle, attribIndex, size, type,
                                                normalized ? 1u : 0u, relativeOffset);
            }
        }

        /// <summary>把属性接到某个绑定槽。</summary>
        /// <param name="attribIndex">属性位置。</param>
        /// <param name="bindingIndex">绑定槽号。</param>
        void AttribBinding(GlUint attribIndex, GlUint bindingIndex)
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (handle != 0u && procs.glVertexArrayAttribBinding != nullptr)
            {
                procs.glVertexArrayAttribBinding(handle, attribIndex, bindingIndex);
            }
        }

        /// <summary>启用属性数组。</summary>
        /// <param name="attribIndex">属性位置。</param>
        void EnableAttrib(GlUint attribIndex)
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (handle != 0u && procs.glEnableVertexArrayAttrib != nullptr)
            {
                procs.glEnableVertexArrayAttrib(handle, attribIndex);
            }
        }

        /// <summary>关闭属性数组（改为常量属性）。</summary>
        /// <param name="attribIndex">属性位置。</param>
        void DisableAttrib(GlUint attribIndex)
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (handle != 0u && procs.glDisableVertexArrayAttrib != nullptr)
            {
                procs.glDisableVertexArrayAttrib(handle, attribIndex);
            }
        }

        /// <summary>指定索引缓冲（可为 0 解除）。</summary>
        /// <param name="buffer">索引缓冲。</param>
        void SetElementBuffer(const Gl46Buffer& buffer)
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (handle != 0u && procs.glVertexArrayElementBuffer != nullptr)
            {
                procs.glVertexArrayElementBuffer(handle, buffer.Handle());
            }
        }

        /// <summary>GL 对象名。</summary>
        /// <returns>句柄；空对象为 0。</returns>
        [[nodiscard]] GlUint Handle() const noexcept { return handle; }

    private:
        /// <summary>删除 VAO；可重复调用。</summary>
        void Destroy() noexcept
        {
            if (handle != 0u && ownerGeneration == Gl46Procs::Generation())
            {
                Gl46Procs& procs = Gl46Procs::Instance();
                if (procs.glDeleteVertexArrays != nullptr)
                {
                    procs.glDeleteVertexArrays(1, &handle);
                }
            }
            handle = 0u;
        }

        GlUint handle = 0u;

        UInt64 ownerGeneration = Gl46Procs::Generation();
    };

    /// <summary>2D 纹理（DSA 不可变存储 + 直接按单元绑定）。</summary>
    class Gl46Texture2D final
    {
    public:
        /// <summary>立即创建纹理对象；入口缺失时保持 0 号句柄。</summary>
        Gl46Texture2D()
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (procs.glCreateTextures != nullptr)
            {
                procs.glCreateTextures(Gl46Const::Texture2d, 1, &handle);
                ownerGeneration = Gl46Procs::Generation();
            }
        }

        /// <summary>构造 <c>Gl46Texture2D</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Gl46Texture2D&amp;</c>。</param>
        Gl46Texture2D(const Gl46Texture2D&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const Gl46Texture2D&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        Gl46Texture2D& operator=(const Gl46Texture2D&) = delete;

        /// <summary>转移句柄。</summary>
        /// <param name="other">源对象，移出后句柄清零。</param>
        Gl46Texture2D(Gl46Texture2D&& other) noexcept : handle(other.handle), ownerGeneration(other.ownerGeneration) { other.handle = 0u; }

        /// <summary>释放自身后接管源对象。</summary>
        /// <param name="other">源对象，移出后句柄清零。</param>
        /// <returns>自身引用。</returns>
        Gl46Texture2D& operator=(Gl46Texture2D&& other) noexcept
        {
            if (this != &other)
            {
                Destroy();
                handle = other.handle;
                ownerGeneration = other.ownerGeneration;
handle = other.handle;
                other.handle = 0u;
            }
            return *this;
        }

        /// <summary>删除纹理；表为空或句柄为 0 时无操作。</summary>
        ~Gl46Texture2D() { Destroy(); }

        /// <summary>分配不可变存储。</summary>
        /// <param name="width">宽（像素），须大于 0。</param>
        /// <param name="height">高（像素），须大于 0。</param>
        /// <param name="internalFormat">内部格式，例如 <c>Rgba8</c>。</param>
        /// <param name="levels">mip 级数；1 表示只要 base level。</param>
        /// <returns>成功时 true；入口缺失或尺寸非法时 false。</returns>
        bool Storage(GlSizei width, GlSizei height, GlEnum internalFormat, GlSizei levels)
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (handle == 0u || width <= 0 || height <= 0 || levels <= 0 || procs.glTextureStorage2D == nullptr)
            {
                return false;
            }
            procs.glTextureStorage2D(handle, levels, internalFormat, width, height);
            return true;
        }

        /// <summary>上传一块像素子区域。</summary>
        /// <param name="level">mip 级。</param>
        /// <param name="x">左上角 x（texel）。</param>
        /// <param name="y">左上角 y（texel）。</param>
        /// <param name="width">宽（texel）。</param>
        /// <param name="height">高（texel）。</param>
        /// <param name="format">源格式，例如 <c>Rgba</c>。</param>
        /// <param name="type">源类型，例如 <c>UnsignedByte</c>。</param>
        /// <param name="pixels">源像素，不得为空。</param>
        /// <returns>成功时 true；入口缺失或对象为空时 false。</returns>
        bool SubImage(GlInt level, GlInt x, GlInt y, GlSizei width, GlSizei height,
                      GlEnum format, GlEnum type, const void* pixels)
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (handle == 0u || pixels == nullptr || procs.glTextureSubImage2D == nullptr)
            {
                return false;
            }
            procs.glTextureSubImage2D(handle, level, x, y, width, height, format, type, pixels);
            return true;
        }

        /// <summary>按现有内容生成完整 mip 链（仅对 &gt;1 级的存储有效）。</summary>
        /// <returns>成功时 true；入口缺失或对象为空时 false。</returns>
        bool GenerateMipmap()
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (handle == 0u || procs.glGenerateTextureMipmap == nullptr)
            {
                return false;
            }
            procs.glGenerateTextureMipmap(handle);
            return true;
        }

        /// <summary>绑定到纹理单元（等价 glActiveTexture + glBindTexture，但只花一次调用）。</summary>
        /// <param name="unit">单元号，从 0 起。</param>
        void BindUnit(GlUint unit)
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (handle != 0u && procs.glBindTextureUnit != nullptr)
            {
                procs.glBindTextureUnit(unit, handle);
            }
        }

        /// <summary>设置纹理参数。</summary>
        /// <param name="pname">参数名，例如 <c>TextureMinFilter</c>。</param>
        /// <param name="param">参数值。</param>
        void Parameteri(GlEnum pname, GlInt param)
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (handle != 0u && procs.glTextureParameteri != nullptr)
            {
                procs.glTextureParameteri(handle, pname, param);
            }
        }

        /// <summary>GL 对象名。</summary>
        /// <returns>句柄；空对象为 0。</returns>
        [[nodiscard]] GlUint Handle() const noexcept { return handle; }

    private:
        /// <summary>删除纹理；可重复调用。</summary>
        void Destroy() noexcept
        {
            if (handle != 0u && ownerGeneration == Gl46Procs::Generation())
            {
                Detail46::Gl46Core& core = Detail46::Core();
                if (core.glDeleteTextures != nullptr)
                {
                    core.glDeleteTextures(1, &handle);
                }
            }
            handle = 0u;
        }

        GlUint handle = 0u;

        UInt64 ownerGeneration = Gl46Procs::Generation();
    };

    /// <summary>采样器对象（采样状态与纹理内容解耦，4.6 里推荐的做法）。</summary>
    class Gl46Sampler final
    {
    public:
        /// <summary>立即创建采样器；入口缺失时保持 0 号句柄。</summary>
        Gl46Sampler()
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (procs.glCreateSamplers != nullptr)
            {
                procs.glCreateSamplers(1, &handle);
                ownerGeneration = Gl46Procs::Generation();
            }
        }

        /// <summary>构造 <c>Gl46Sampler</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Gl46Sampler&amp;</c>。</param>
        Gl46Sampler(const Gl46Sampler&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const Gl46Sampler&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        Gl46Sampler& operator=(const Gl46Sampler&) = delete;

        /// <summary>转移句柄。</summary>
        /// <param name="other">源对象，移出后句柄清零。</param>
        Gl46Sampler(Gl46Sampler&& other) noexcept : handle(other.handle), ownerGeneration(other.ownerGeneration) { other.handle = 0u; }

        /// <summary>释放自身后接管源对象。</summary>
        /// <param name="other">源对象，移出后句柄清零。</param>
        /// <returns>自身引用。</returns>
        Gl46Sampler& operator=(Gl46Sampler&& other) noexcept
        {
            if (this != &other)
            {
                Destroy();
                handle = other.handle;
                ownerGeneration = other.ownerGeneration;
handle = other.handle;
                other.handle = 0u;
            }
            return *this;
        }

        /// <summary>删除采样器；表为空或句柄为 0 时无操作。</summary>
        ~Gl46Sampler() { Destroy(); }

        /// <summary>设置整数型采样参数（过滤 / 环绕 / 比较模式）。</summary>
        /// <param name="pname">参数名，例如 <c>TextureMinFilter</c>。</param>
        /// <param name="param">参数值。</param>
        void Parameteri(GlEnum pname, GlInt param)
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (handle != 0u && procs.glSamplerParameteri != nullptr)
            {
                procs.glSamplerParameteri(handle, pname, param);
            }
        }

        /// <summary>设置浮点型采样参数（各向异性上限等）。</summary>
        /// <param name="pname">参数名。</param>
        /// <param name="param">参数值。</param>
        void Parameterf(GlEnum pname, GlFloat param)
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (handle != 0u && procs.glSamplerParameterf != nullptr)
            {
                procs.glSamplerParameterf(handle, pname, param);
            }
        }

        /// <summary>绑定到纹理单元；采样该单元时用这份状态。</summary>
        /// <param name="unit">单元号。</param>
        void Bind(GlUint unit)
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (handle != 0u && procs.glBindSampler != nullptr)
            {
                procs.glBindSampler(unit, handle);
            }
        }

        /// <summary>GL 对象名。</summary>
        /// <returns>句柄；空对象为 0。</returns>
        [[nodiscard]] GlUint Handle() const noexcept { return handle; }

    private:
        /// <summary>删除采样器；可重复调用。</summary>
        void Destroy() noexcept
        {
            if (handle != 0u && ownerGeneration == Gl46Procs::Generation())
            {
                Gl46Procs& procs = Gl46Procs::Instance();
                if (procs.glDeleteSamplers != nullptr)
                {
                    procs.glDeleteSamplers(1, &handle);
                }
            }
            handle = 0u;
        }

        GlUint handle = 0u;

        UInt64 ownerGeneration = Gl46Procs::Generation();
    };

    /// <summary>着色器程序（顶点 + 片段）；编译细节全部封装在 Build 里。</summary>
    class Gl46Program final
    {
    public:
        /// <summary>构造 <c>Gl46Program</c>：按参数初始化实例。</summary>
        Gl46Program() = default;

        /// <summary>构造 <c>Gl46Program</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Gl46Program&amp;</c>。</param>
        Gl46Program(const Gl46Program&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const Gl46Program&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        Gl46Program& operator=(const Gl46Program&) = delete;

        /// <summary>转移句柄。</summary>
        /// <param name="other">源对象，移出后句柄清零。</param>
        Gl46Program(Gl46Program&& other) noexcept : handle(other.handle), ownerGeneration(other.ownerGeneration) { other.handle = 0u; }

        /// <summary>释放自身后接管源对象。</summary>
        /// <param name="other">源对象，移出后句柄清零。</param>
        /// <returns>自身引用。</returns>
        Gl46Program& operator=(Gl46Program&& other) noexcept
        {
            if (this != &other)
            {
                Destroy();
                handle = other.handle;
                ownerGeneration = other.ownerGeneration;
handle = other.handle;
                other.handle = 0u;
            }
            return *this;
        }

        /// <summary>删除程序；表为空或句柄为 0 时无操作。</summary>
        ~Gl46Program() { Destroy(); }

        /// <summary>从两段源码构建程序。</summary>
        /// <param name="vertexSource">顶点着色器源码（可省略 #version，本函数补 460 core）。</param>
        /// <param name="fragmentSource">片段着色器源码（同上）。</param>
        /// <param name="out">输出程序；失败时保持原状。</param>
        /// <param name="error">输出诊断：包含编译失败的 stage 日志与链接日志。</param>
        /// <returns>链接成功时 true。</returns>
        /// <remarks>
        /// 源串已经自带 <c>#version</c> 时原样使用（允许调用方自己写 450/460 或
        /// 加 <c>#extension</c>）。失败路径不会留下半成品对象：着色器与程序在
        /// 返回前都已删除。调用前必须有当前上下文。
        /// </remarks>
        static bool Build(const StringView& vertexSource, const StringView& fragmentSource,
                          Gl46Program& out, String& error)
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (procs.glCreateShader == nullptr || procs.glCreateProgram == nullptr ||
                procs.glLinkProgram == nullptr)
            {
                error.Append("GL46: 着色器入口未装载（当前线程没有可用上下文或版本过低）");
                return false;
            }

            const String vertexText = WithVersion(vertexSource);
            const String fragmentText = WithVersion(fragmentSource);

            GlUint vertexShader = 0u;
            GlUint fragmentShader = 0u;
            bool ok = CompileStage(Gl46Const::VertexShader, vertexText, vertexShader, error);
            if (ok)
            {
                ok = CompileStage(Gl46Const::FragmentShader, fragmentText, fragmentShader, error);
            }
            if (!ok)
            {
                if (vertexShader != 0u)
                {
                    procs.glDeleteShader(vertexShader);
                }
                if (fragmentShader != 0u)
                {
                    procs.glDeleteShader(fragmentShader);
                }
                return false;
            }

            const GlUint program = procs.glCreateProgram();
            if (program == 0u)
            {
                procs.glDeleteShader(vertexShader);
                procs.glDeleteShader(fragmentShader);
                error.Append("GL46: glCreateProgram 返回 0");
                return false;
            }
            procs.glAttachShader(program, vertexShader);
            procs.glAttachShader(program, fragmentShader);
            procs.glLinkProgram(program);
            GlInt status = 0;
            procs.glGetProgramiv(program, Gl46Const::LinkStatus, &status);
            if (status == 0)
            {
                AppendProgramLog(program, "link", error);
                procs.glDeleteProgram(program);
                procs.glDeleteShader(vertexShader);
                procs.glDeleteShader(fragmentShader);
                return false;
            }
            procs.glDeleteShader(vertexShader);
            procs.glDeleteShader(fragmentShader);

            out.Destroy();
            out.handle = program;
            out.ownerGeneration = Gl46Procs::Generation();
            return true;
        }

        /// <summary>设为当前程序（后续 uniform 设置都作用于它）。</summary>
        void Use()
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (procs.glUseProgram != nullptr)
            {
                procs.glUseProgram(handle);
            }
        }

        /// <summary>取 uniform 位置。</summary>
        /// <param name="name">uniform 名（NUL 结尾）。</param>
        /// <returns>位置；不存在或未装载时 -1（可直接传给 SetXxx，会被忽略）。</returns>
        [[nodiscard]] GlInt UniformLocation(const char* name) const
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (handle == 0u || name == nullptr || procs.glGetUniformLocation == nullptr)
            {
                return -1;
            }
            return procs.glGetUniformLocation(handle, name);
        }

        /// <summary>设置 float uniform；须先 Use()。</summary>
        /// <param name="name">uniform 名。</param>
        /// <param name="value">值。</param>
        void SetFloat(const char* name, GlFloat value) const
        {
            const GlInt location = UniformLocation(name);
            Gl46Procs& procs = Gl46Procs::Instance();
            if (location >= 0 && procs.glUniform1f != nullptr)
            {
                procs.glUniform1f(location, value);
            }
        }

        /// <summary>设置 int/sampler uniform（采样器绑定单元号就是这条路径）；须先 Use()。</summary>
        /// <param name="name">uniform 名。</param>
        /// <param name="value">值。</param>
        void SetInt(const char* name, GlInt value) const
        {
            const GlInt location = UniformLocation(name);
            Gl46Procs& procs = Gl46Procs::Instance();
            if (location >= 0 && procs.glUniform1i != nullptr)
            {
                procs.glUniform1i(location, value);
            }
        }

        /// <summary>设置 vec2 uniform；须先 Use()。</summary>
        /// <param name="name">uniform 名。</param>
        /// <param name="x">x 分量。</param>
        /// <param name="y">y 分量。</param>
        void SetVec2(const char* name, GlFloat x, GlFloat y) const
        {
            const GlInt location = UniformLocation(name);
            Gl46Procs& procs = Gl46Procs::Instance();
            if (location >= 0 && procs.glUniform2f != nullptr)
            {
                procs.glUniform2f(location, x, y);
            }
        }

        /// <summary>设置 vec4 uniform；须先 Use()。</summary>
        /// <param name="name">uniform 名。</param>
        /// <param name="x">x 分量。</param>
        /// <param name="y">y 分量。</param>
        /// <param name="z">z 分量。</param>
        /// <param name="w">w 分量。</param>
        void SetVec4(const char* name, GlFloat x, GlFloat y, GlFloat z, GlFloat w) const
        {
            const GlInt location = UniformLocation(name);
            Gl46Procs& procs = Gl46Procs::Instance();
            if (location >= 0 && procs.glUniform4f != nullptr)
            {
                procs.glUniform4f(location, x, y, z, w);
            }
        }

        /// <summary>设置 4×4 矩阵 uniform（列主序，不转置）；须先 Use()。</summary>
        /// <param name="name">uniform 名。</param>
        /// <param name="matrix">16 个 float，按列主序排列。</param>
        void SetMat4(const char* name, const GlFloat* matrix) const
        {
            const GlInt location = UniformLocation(name);
            Gl46Procs& procs = Gl46Procs::Instance();
            if (location >= 0 && matrix != nullptr && procs.glUniformMatrix4fv != nullptr)
            {
                procs.glUniformMatrix4fv(location, 1, 0u, matrix);
            }
        }

        /// <summary>把着色器里的 uniform block 绑到指定 binding 点。</summary>
        /// <param name="name">block 名（不是实例名）。</param>
        /// <param name="binding">绑定点，须与 UBO 的 BindBase 索引一致。</param>
        /// <returns>找到并绑定成功时 true。</returns>
        /// <remarks>绑定是程序状态，改一次即可，不必每帧调用；程序须已链接。</remarks>
        bool BindUniformBlock(const char* name, GlUint binding)
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (handle == 0u || name == nullptr || procs.glGetUniformBlockIndex == nullptr ||
                procs.glUniformBlockBinding == nullptr)
            {
                return false;
            }
            const GlUint index = procs.glGetUniformBlockIndex(handle, name);
            if (index == 0xFFFFFFFFu)
            {
                return false;
            }
            procs.glUniformBlockBinding(handle, index, binding);
            return true;
        }

        /// <summary>把着色器里的 shader storage block 绑到指定 binding 点。</summary>
        /// <param name="name">block 名。</param>
        /// <param name="binding">绑定点，须与 SSBO 的 BindBase 索引一致。</param>
        /// <returns>找到并绑定成功时 true。</returns>
        /// <remarks>4.6 的 SSBO 布局默认是 std430；不显式写 layout 时按 std430 计算偏移。</remarks>
        bool BindStorageBlock(const char* name, GlUint binding)
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (handle == 0u || name == nullptr || procs.glGetProgramResourceIndex == nullptr ||
                procs.glShaderStorageBlockBinding == nullptr)
            {
                return false;
            }
            const GlUint index = procs.glGetProgramResourceIndex(handle, Gl46Const::ShaderStorageBlock, name);
            if (index == 0xFFFFFFFFu)
            {
                return false;
            }
            procs.glShaderStorageBlockBinding(handle, index, binding);
            return true;
        }

        /// <summary>GL 对象名。</summary>
        /// <returns>句柄；空对象为 0。</returns>
        [[nodiscard]] GlUint Handle() const noexcept { return handle; }

    private:
        /// <summary>若源码没有 #version 指令就补一行 <c>#version 460 core</c>。</summary>
        /// <param name="source">调用方源码。</param>
        /// <returns>可直接交给 glShaderSource 的文本。</returns>
        static String WithVersion(const StringView& source)
        {
            String text;
            if (!source.StartsWith(StringView("#version")))
            {
                text.Append("#version 460 core\n");
            }
            text.Append(source);
            if (text.Length() == 0 || text[text.Length() - 1] != '\n')
            {
                text.Append('\n');
            }
            return text;
        }

        /// <summary>把程序日志追加到诊断串，带一段可读前缀。</summary>
        /// <param name="program">程序对象。</param>
        /// <param name="stage">阶段名（用于日志前缀）。</param>
        /// <param name="error">目标诊断串。</param>
        static void AppendProgramLog(GlUint program, const char* stage, String& error)
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            error.Append("GL46: ").Append(stage).Append(" 失败\n");
            if (procs.glGetProgramInfoLog == nullptr)
            {
                return;
            }
            char buffer[2048];
            GlSizei written = 0;
            procs.glGetProgramInfoLog(program, static_cast<GlSizei>(sizeof(buffer) - 1), &written, buffer);
            buffer[written > 0 ? written : 0] = '\0';
            error.Append(buffer).Append('\n');
        }

        /// <summary>编译单个 stage；失败时把 infoLog 写进 error 并删除半成品。</summary>
        /// <param name="stage">着色器类型。</param>
        /// <param name="source">完整源码（已含 #version）。</param>
        /// <param name="outShader">输出着色器对象；失败时为 0。</param>
        /// <param name="error">目标诊断串。</param>
        /// <returns>编译成功时 true。</returns>
        static bool CompileStage(GlEnum stage, const String& source, GlUint& outShader, String& error)
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            outShader = 0u;
            const GlUint shader = procs.glCreateShader(stage);
            if (shader == 0u)
            {
                error.Append("GL46: glCreateShader 返回 0\n");
                return false;
            }
            const GlChar* text = source.Data();
            procs.glShaderSource(shader, 1, &text, nullptr);
            procs.glCompileShader(shader);
            GlInt status = 0;
            procs.glGetShaderiv(shader, Gl46Const::CompileStatus, &status);
            if (status == 0)
            {
                error.Append("GL46: ").Append(stage == Gl46Const::VertexShader ? "vertex" : "fragment")
                    .Append(" 编译失败\n");
                if (procs.glGetShaderInfoLog != nullptr)
                {
                    char buffer[2048];
                    GlSizei written = 0;
                    procs.glGetShaderInfoLog(shader, static_cast<GlSizei>(sizeof(buffer) - 1), &written, buffer);
                    buffer[written > 0 ? written : 0] = '\0';
                    error.Append(buffer).Append('\n');
                }
                procs.glDeleteShader(shader);
                return false;
            }
            outShader = shader;
            return true;
        }

        /// <summary>删除程序；可重复调用。</summary>
        void Destroy() noexcept
        {
            if (handle != 0u && ownerGeneration == Gl46Procs::Generation())
            {
                Gl46Procs& procs = Gl46Procs::Instance();
                if (procs.glDeleteProgram != nullptr)
                {
                    procs.glDeleteProgram(handle);
                }
            }
            handle = 0u;
        }

        GlUint handle = 0u;

        UInt64 ownerGeneration = Gl46Procs::Generation();
    };

    /// <summary>同步围栏（glFenceSync）；用于"提交后等 GPU 追上 CPU"。</summary>
    class Gl46Fence final
    {
    public:
        /// <summary>构造 <c>Gl46Fence</c>：按参数初始化实例。</summary>
        Gl46Fence() = default;

        /// <summary>构造 <c>Gl46Fence</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Gl46Fence&amp;</c>。</param>
        Gl46Fence(const Gl46Fence&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const Gl46Fence&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        Gl46Fence& operator=(const Gl46Fence&) = delete;

        /// <summary>转移围栏。</summary>
        /// <param name="other">源对象，移出后清空。</param>
        Gl46Fence(Gl46Fence&& other) noexcept : sync(other.sync), ownerGeneration(other.ownerGeneration) { other.sync = nullptr; }

        /// <summary>释放自身后接管源对象。</summary>
        /// <param name="other">源对象，移出后清空。</param>
        /// <returns>自身引用。</returns>
        Gl46Fence& operator=(Gl46Fence&& other) noexcept
        {
            if (this != &other)
            {
                Destroy();
                sync = other.sync;
                ownerGeneration = other.ownerGeneration;
sync = other.sync;
                other.sync = nullptr;
            }
            return *this;
        }

        /// <summary>删除围栏；未创建或入口缺失时无操作。</summary>
        ~Gl46Fence() { Destroy(); }

        /// <summary>在当前上下文里插入一个围栏。</summary>
        /// <returns>围栏对象；入口缺失时对象为空（IsValid() 为 false）。</returns>
        /// <remarks>创建本身不阻塞；等不等由 Wait() 决定。</remarks>
        static Gl46Fence Create()
        {
            Gl46Fence fence;
            Gl46Procs& procs = Gl46Procs::Instance();
            if (procs.glFenceSync != nullptr)
            {
                fence.sync = procs.glFenceSync(Gl46Const::SyncGpuCommandsComplete, 0u);
                fence.ownerGeneration = Gl46Procs::Generation();
            }
            return fence;
        }

        /// <summary>围栏是否真的创建出来了。</summary>
        /// <returns>句柄非空时 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return sync != nullptr; }

        /// <summary>等待围栏信号。</summary>
        /// <param name="timeoutNs">超时（纳秒）；0 表示只查询不等待。</param>
        /// <returns>已信号（含超时前完成）时 true；超时 / 失败 / 空对象为 false。</returns>
        /// <remarks>
        /// 内部带 GL_SYNC_FLUSH_COMMANDS_BIT：否则命令可能还躺在客户端缓冲里，
        /// 等待会一直拖到超时。跨线程等待时不要在主线程长时间阻塞。
        /// </remarks>
        bool Wait(GlUint64 timeoutNs) const
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (sync == nullptr || procs.glClientWaitSync == nullptr)
            {
                return false;
            }
            const GlEnum status = procs.glClientWaitSync(sync, Gl46Const::SyncFlushCommandsBit, timeoutNs);
            return status == Gl46Const::AlreadySignaled || status == Gl46Const::ConditionSatisfied;
        }

        /// <summary>底层 GLsync 句柄。</summary>
        /// <returns>句柄；空对象为 nullptr。</returns>
        [[nodiscard]] GlSync Handle() const noexcept { return sync; }

    private:
        /// <summary>删除围栏；可重复调用。</summary>
        void Destroy() noexcept
        {
            if (sync != nullptr && ownerGeneration == Gl46Procs::Generation())
            {
                Gl46Procs& procs = Gl46Procs::Instance();
                if (procs.glDeleteSync != nullptr)
                {
                    procs.glDeleteSync(sync);
                }
            }
            sync = nullptr;
        }

        GlSync sync = nullptr;

        UInt64 ownerGeneration = Gl46Procs::Generation();
    };

    /// <summary>时间戳查询标签（<c>GL_TIME_ELAPSED</c>，结果为纳秒）。</summary>
    struct Gl46TimestampQuery
    {
        /// <summary>字段 <c>Target</c>：保存所属类型的状态。</summary>
        static constexpr GlEnum Target = Gl46Const::TimeElapsed;
    };

    /// <summary>遮挡查询标签（<c>GL_SAMPLES_PASSED</c>，结果为通过深度测试的样本数）。</summary>
    struct Gl46OcclusionQuery
    {
        /// <summary>字段 <c>Target</c>：保存所属类型的状态。</summary>
        static constexpr GlEnum Target = Gl46Const::SamplesPassed;
    };

    /// <summary>图元查询标签（<c>GL_PRIMITIVES_GENERATED</c>）。</summary>
    struct Gl46PrimitivesQuery
    {
        /// <summary>字段 <c>Target</c>：保存所属类型的状态。</summary>
        static constexpr GlEnum Target = Gl46Const::PrimitivesGenerated;
    };

    /// <summary>64 位查询对象；标签决定目标，Begin/End 之间计入统计。</summary>
    /// <typeparam name="TTag">查询标签（Gl46TimestampQuery 等），提供 <c>Target</c>。</typeparam>
    template <typename TTag>
    class Gl46Query final
    {
    public:
        /// <summary>构造 <c>Gl46Query</c>：按参数初始化实例。</summary>
        Gl46Query() = default;

        /// <summary>构造 <c>Gl46Query</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Gl46Query&amp;</c>。</param>
        Gl46Query(const Gl46Query&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const Gl46Query&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        Gl46Query& operator=(const Gl46Query&) = delete;

        /// <summary>转移句柄。</summary>
        /// <param name="other">源对象，移出后句柄清零。</param>
        Gl46Query(Gl46Query&& other) noexcept : handle(other.handle), ownerGeneration(other.ownerGeneration) { other.handle = 0u; }

        /// <summary>释放自身后接管源对象。</summary>
        /// <param name="other">源对象，移出后句柄清零。</param>
        /// <returns>自身引用。</returns>
        Gl46Query& operator=(Gl46Query&& other) noexcept
        {
            if (this != &other)
            {
                Destroy();
                handle = other.handle;
                ownerGeneration = other.ownerGeneration;
handle = other.handle;
                other.handle = 0u;
            }
            return *this;
        }

        /// <summary>删除查询对象；未创建时无操作。</summary>
        ~Gl46Query() { Destroy(); }

        /// <summary>开始统计。</summary>
        /// <returns>成功时 true；入口缺失或已在统计中时 false。</returns>
        /// <remarks>同一目标在同一时刻只能有一个活动查询，嵌套会让 GL 报 INVALID_OPERATION。</remarks>
        bool Begin()
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (procs.glGenQueries == nullptr || procs.glBeginQuery == nullptr)
            {
                return false;
            }
            if (handle == 0u)
            {
                procs.glGenQueries(1, &handle);
                ownerGeneration = Gl46Procs::Generation();
                if (handle == 0u)
                {
                    return false;
                }
            }
            procs.glBeginQuery(TTag::Target, handle);
            active = true;
            return true;
        }

        /// <summary>结束统计。</summary>
        /// <returns>成功时 true；没有活动查询或入口缺失时 false。</returns>
        bool End()
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (!active || procs.glEndQuery == nullptr)
            {
                return false;
            }
            procs.glEndQuery(TTag::Target);
            active = false;
            return true;
        }

        /// <summary>读取结果（会阻塞到结果可用）。</summary>
        /// <param name="value">输出 64 位结果：时间戳查询是纳秒，其余是计数。</param>
        /// <returns>成功时 true；未 End / 入口缺失时 false。</returns>
        /// <remarks>
        /// 时间戳单位为纳秒。若想完全不阻塞，先用 glGetQueryObjectiv 查
        /// <c>QueryResultAvailable</c> 再取（本包装没有暴露这条路径，因为它
        /// 需要调用方自己轮询，语义上不属于"取结果"）。
        /// </remarks>
        bool Result(GlUint64& value) const
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (handle == 0u || active || procs.glGetQueryObjectui64v == nullptr)
            {
                return false;
            }
            procs.glGetQueryObjectui64v(handle, Gl46Const::QueryResult, &value);
            return true;
        }

        /// <summary>GL 对象名。</summary>
        /// <returns>句柄；未创建为 0。</returns>
        [[nodiscard]] GlUint Handle() const noexcept { return handle; }

    private:
        /// <summary>删除查询对象；可重复调用。</summary>
        void Destroy() noexcept
        {
            if (handle != 0u && ownerGeneration == Gl46Procs::Generation())
            {
                Gl46Procs& procs = Gl46Procs::Instance();
                if (procs.glDeleteQueries != nullptr)
                {
                    procs.glDeleteQueries(1, &handle);
                }
            }
            handle = 0u;
            active = false;
        }

        GlUint handle = 0u;

        UInt64 ownerGeneration = Gl46Procs::Generation();
        bool active = false;
    };

    /// <summary>调试分组（KHR_debug）：构造压栈，析构弹栈，作用域即分组。</summary>
    class Gl46DebugScope final
    {
    public:
        /// <summary>压入一个调试分组。</summary>
        /// <param name="label">分组名，显示在 RenderDoc / Nsight 的调用树里。</param>
        /// <param name="id">用户自定义 id（0 表示不用）。</param>
        /// <remarks>入口未装载（或上下文没开调试）时构造为无操作，析构同样无操作。</remarks>
        explicit Gl46DebugScope(const char* label, GlUint id = 0u)
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (label != nullptr && procs.glPushDebugGroup != nullptr)
            {
                procs.glPushDebugGroup(Gl46Const::DebugSourceApplication, id, -1, label);
                pushed = true;
                ownerGeneration = Gl46Procs::Generation();
            }
        }

        /// <summary>构造 <c>Gl46DebugScope</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Gl46DebugScope&amp;</c>。</param>
        Gl46DebugScope(const Gl46DebugScope&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const Gl46DebugScope&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        Gl46DebugScope& operator=(const Gl46DebugScope&) = delete;
        /// <summary>构造 <c>Gl46DebugScope</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>Gl46DebugScope&amp;&amp;</c>。</param>
        Gl46DebugScope(Gl46DebugScope&&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>Gl46DebugScope&amp;&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        Gl46DebugScope& operator=(Gl46DebugScope&&) = delete;

        /// <summary>弹出分组；只有压栈成功过才弹，避免 pop 不匹配。</summary>
        ~Gl46DebugScope()
        {
            if (pushed && ownerGeneration == Gl46Procs::Generation())
            {
                Gl46Procs& procs = Gl46Procs::Instance();
                if (procs.glPopDebugGroup != nullptr)
                {
                    procs.glPopDebugGroup();
                }
            }
        }

        /// <summary>打开 GL 调试输出并装上默认回调（输出到 OutputDebugStringA）。</summary>
        /// <param name="synchronous">true 时同步回调，错误点即可断点；false 时由驱动批量送出。</param>
        /// <remarks>
        /// 需要在调试上下文上调用（GlContextRequest::Debug = true 创建的那些），
        /// 且必须已有当前上下文。重复调用是幂等的。
        /// </remarks>
        static void EnableDebugOutput(bool synchronous)
        {
            Detail46::InstallDefaultDebugCallback(synchronous);
        }

    private:
        bool pushed = false;
        UInt64 ownerGeneration = 0;
    };

    // ========================================================================
    //  计算便捷入口
    // ========================================================================
    /// <summary>计算着色器的常用序列：用程序 → 派发 → 插屏障。</summary>
    class Gl46Compute final
    {
    public:
        /// <summary>构造 <c>Gl46Compute</c>：按参数初始化实例。</summary>
        Gl46Compute() = delete;

        /// <summary>按工作组数派发计算，随后插入内存屏障。</summary>
        /// <param name="program">计算程序（须已链接且未在别处 Use 成别的程序）。</param>
        /// <param name="gx">X 方向工作组数。</param>
        /// <param name="gy">Y 方向工作组数。</param>
        /// <param name="gz">Z 方向工作组数。</param>
        /// <param name="barrierBits">额外的屏障位，会与 SHADER_STORAGE / TEXTURE_FETCH 合并。</param>
        /// <remarks>
        /// SSBO 与纹理写入对后续绘制/派发不是自动可见的，必须插屏障；本函数
        /// 直接把 <c>ShaderStorageBarrierBit | TextureFetchBarrierBit</c> 并进去，
        /// 因此最常见的"写完就给下一次派发读"不需要调用方再想。
        /// 入口缺失时静默返回（不抛异常，也不留下半套状态）。
        /// </remarks>
        static void Dispatch(const Gl46Program& program, int gx, int gy, int gz, GlBitfield barrierBits = 0u)
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (procs.glDispatchCompute == nullptr || gx <= 0 || gy <= 0 || gz <= 0)
            {
                return;
            }
            if (procs.glUseProgram != nullptr)
            {
                procs.glUseProgram(program.Handle());
            }
            procs.glDispatchCompute(static_cast<GlUint>(gx), static_cast<GlUint>(gy), static_cast<GlUint>(gz));
            Barrier(barrierBits | Gl46Const::ShaderStorageBarrierBit | Gl46Const::TextureFetchBarrierBit);
        }

        /// <summary>用间接缓冲里的参数派发（参数由 GPU 侧写入，适合 GPU 驱动的工作量）。</summary>
        /// <param name="indirectBuffer">含 3 个 uint 的缓冲（x, y, z）。</param>
        /// <param name="barrierBits">额外的屏障位。</param>
        /// <remarks>
        /// glDispatchComputeIndirect 只接受"当前绑到 GL_DISPATCH_INDIRECT_BUFFER 的缓冲 +
        /// 偏移"，没有 DSA 版本，所以这里必须先 bind。绑定属于上下文状态，
        /// 调用后不解绑（解绑反而会让后续调用意外失败）。
        /// </remarks>
        static void DispatchIndirect(const Gl46Buffer& indirectBuffer, GlBitfield barrierBits = 0u)
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (procs.glDispatchComputeIndirect == nullptr || procs.glBindBuffer == nullptr ||
                indirectBuffer.Handle() == 0u)
            {
                return;
            }
            procs.glBindBuffer(Gl46Const::DispatchIndirectBuffer, indirectBuffer.Handle());
            procs.glDispatchComputeIndirect(0);
            Barrier(barrierBits | Gl46Const::ShaderStorageBarrierBit | Gl46Const::TextureFetchBarrierBit);
        }

        /// <summary>只插屏障，用于手写多阶段流水线。</summary>
        /// <param name="bits">屏障位组合；<c>AllBarrierBits</c> 表示全量（最慢但最省心）。</param>
        static void Barrier(GlBitfield bits)
        {
            Gl46Procs& procs = Gl46Procs::Instance();
            if (procs.glMemoryBarrier != nullptr)
            {
                procs.glMemoryBarrier(bits);
            }
        }
    };
}  // namespace ASL::Graphics::OpenGL

#endif  // ASL_ENABLE_OPENGL && ASL_PLATFORM_WINDOWS
