#pragma once

// ============================================================================
//  ASL/Graphics/OpenGL/GlContext.h
//  OpenGL 4.6 Core Profile 装载器与 RAII 对象包装（ASL.Graphics GPU 层）
//
//  设计
//  ----------------------------------------------------------------------------
//  1. 不依赖任何外部 GL 头（glcorearb.h / GLEW / GLAD）：类型、常量、
//     函数指针类型全部内嵌声明，版本对齐 GL 4.6 Core（兼容 4.5 DSA、
//     4.6 的 anisotropic filtering 核心化与 polygon offset clamp）。
//  2. 装载走"用户提供的加载器回调"（多数窗口系统都暴露
//     wglGetProcAddress / glXGetProcAddress / eglGetProcAddress），
//     调用方一行注入；未加载前调用任何函数指针为 UB——由
//     GlContext::IsLoaded() 守护。
//  3. 对象包装（GlBuffer / GlShader / GlProgram / GlVertexArray /
//     GlTexture / GlFramebuffer）全部 RAII + move-only，使用 4.5 DSA
//     入口（glCreateBuffers / glCreateTextures / glCreateFramebuffers），
//     避免 bind-to-mutate 的旧式样板。
//  4. 整个头由 ASL_ENABLE_OPENGL 宏门控：默认构建不含 GPU 依赖。
// ============================================================================

#if ASL_ENABLE_OPENGL

#include "../../Core/Types.h"
#include "../../String.h"
#include "../../Collections/List.h"

#include <cstddef>
#include <cstring>

namespace ASL::Graphics::OpenGL
{
    // ---- 基础类型（与 glcorearb 一致的句柄语义） ---------------------------
    /// <summary>别名 <c>GlUint</c>：等价于声明中的目标类型。</summary>
    using GlUint = UInt32;
    /// <summary>别名 <c>GlEnum</c>：等价于声明中的目标类型。</summary>
    using GlEnum = UInt32;
    /// <summary>别名 <c>GlBool</c>：等价于声明中的目标类型。</summary>
    using GlBool = UInt8;
    /// <summary>别名 <c>GlSizei</c>：等价于声明中的目标类型。</summary>
    using GlSizei = Int32;
    /// <summary>别名 <c>GlInt</c>：等价于声明中的目标类型。</summary>
    using GlInt = Int32;
    /// <summary>GLintptr 是地址宽度有符号整数；IntPtr 已改为 void*，故用 NativeInteger 保持整数语义。</summary>
    using GlIntPtr = NativeInteger;
    /// <summary>别名 <c>GlSizeiptr</c>：等价于声明中的目标类型。</summary>
    using GlSizeiptr = std::ptrdiff_t;
    /// <summary>别名 <c>GlIntptr</c>：等价于声明中的目标类型。</summary>
    using GlIntptr = std::ptrdiff_t;
    /// <summary>别名 <c>GlFloat</c>：等价于声明中的目标类型。</summary>
    using GlFloat = float;
    /// <summary>别名 <c>GlDouble</c>：等价于声明中的目标类型。</summary>
    using GlDouble = double;

    // ---- 4.6 Core 常用常量 -------------------------------------------------
    namespace GlConstants
    {
        /// <summary>字段 <c>True</c>：保存所属类型的状态。</summary>
        constexpr GlEnum True = 1u;
        /// <summary>字段 <c>False</c>：保存所属类型的状态。</summary>
        constexpr GlEnum False = 0u;
        /// <summary>字段 <c>TriangleStrip</c>：保存所属类型的状态。</summary>
        constexpr GlEnum TriangleStrip = 0x0005u;
        /// <summary>字段 <c>Triangles</c>：保存所属类型的状态。</summary>
        constexpr GlEnum Triangles = 0x0004u;
        /// <summary>字段 <c>Lines</c>：保存所属类型的状态。</summary>
        constexpr GlEnum Lines = 0x0001u;
        /// <summary>字段 <c>Points</c>：保存所属类型的状态。</summary>
        constexpr GlEnum Points = 0x0000u;
        /// <summary>字段 <c>ArrayBuffer</c>：保存所属类型的状态。</summary>
        constexpr GlEnum ArrayBuffer = 0x8892u;
        /// <summary>字段 <c>ElementArrayBuffer</c>：保存所属类型的状态。</summary>
        constexpr GlEnum ElementArrayBuffer = 0x8893u;
        /// <summary>字段 <c>UniformBuffer</c>：保存所属类型的状态。</summary>
        constexpr GlEnum UniformBuffer = 0x8A11u;
        /// <summary>字段 <c>StaticDraw</c>：保存所属类型的状态。</summary>
        constexpr GlEnum StaticDraw = 0x88E4u;
        /// <summary>字段 <c>DynamicDraw</c>：保存所属类型的状态。</summary>
        constexpr GlEnum DynamicDraw = 0x88E8u;
        /// <summary>字段 <c>StreamDraw</c>：保存所属类型的状态。</summary>
        constexpr GlEnum StreamDraw = 0x88E0u;
        /// <summary>字段 <c>ReadOnly</c>：保存所属类型的状态。</summary>
        constexpr GlEnum ReadOnly = 0x88B8u;
        /// <summary>字段 <c>WriteOnly</c>：保存所属类型的状态。</summary>
        constexpr GlEnum WriteOnly = 0x88B9u;
        /// <summary>字段 <c>ReadWrite</c>：保存所属类型的状态。</summary>
        constexpr GlEnum ReadWrite = 0x88BAu;
        /// <summary>字段 <c>Float</c>：保存所属类型的状态。</summary>
        constexpr GlEnum Float = 0x1406u;
        /// <summary>字段 <c>UnsignedByte</c>：保存所属类型的状态。</summary>
        constexpr GlEnum UnsignedByte = 0x1401u;
        /// <summary>字段 <c>UnsignedInt</c>：保存所属类型的状态。</summary>
        constexpr GlEnum UnsignedInt = 0x1405u;
        /// <summary>字段 <c>Int</c>：保存所属类型的状态。</summary>
        constexpr GlEnum Int = 0x1404u;
        /// <summary>字段 <c>Rgba8</c>：保存所属类型的状态。</summary>
        constexpr GlEnum Rgba8 = 0x8058u;
        /// <summary>字段 <c>Rgb8</c>：保存所属类型的状态。</summary>
        constexpr GlEnum Rgb8 = 0x8051u;
        /// <summary>字段 <c>R32f</c>：保存所属类型的状态。</summary>
        constexpr GlEnum R32f = 0x822Eu;
        /// <summary>字段 <c>Rgba</c>：保存所属类型的状态。</summary>
        constexpr GlEnum Rgba = 0x1908u;
        /// <summary>字段 <c>Bgra</c>：保存所属类型的状态。</summary>
        constexpr GlEnum Bgra = 0x80E1u;
        /// <summary>字段 <c>Texture2d</c>：保存所属类型的状态。</summary>
        constexpr GlEnum Texture2d = 0x0DE1u;
        /// <summary>字段 <c>TextureMinFilter</c>：保存所属类型的状态。</summary>
        constexpr GlEnum TextureMinFilter = 0x2801u;
        /// <summary>字段 <c>TextureMagFilter</c>：保存所属类型的状态。</summary>
        constexpr GlEnum TextureMagFilter = 0x2800u;
        /// <summary>字段 <c>Linear</c>：保存所属类型的状态。</summary>
        constexpr GlEnum Linear = 0x2601u;
        /// <summary>字段 <c>Nearest</c>：保存所属类型的状态。</summary>
        constexpr GlEnum Nearest = 0x2600u;
        /// <summary>字段 <c>TextureMaxAnisotropy</c>：保存所属类型的状态。</summary>
        constexpr GlEnum TextureMaxAnisotropy = 0x84FFu;   // 4.6 核心化
        /// <summary>字段 <c>MaxTextureMaxAnisotropy</c>：保存所属类型的状态。</summary>
        constexpr GlEnum MaxTextureMaxAnisotropy = 0x84FFu + 1u;
        /// <summary>字段 <c>FragmentShader</c>：保存所属类型的状态。</summary>
        constexpr GlEnum FragmentShader = 0x8B30u;
        /// <summary>字段 <c>VertexShader</c>：保存所属类型的状态。</summary>
        constexpr GlEnum VertexShader = 0x8B31u;
        /// <summary>字段 <c>CompileStatus</c>：保存所属类型的状态。</summary>
        constexpr GlEnum CompileStatus = 0x8B81u;
        /// <summary>字段 <c>LinkStatus</c>：保存所属类型的状态。</summary>
        constexpr GlEnum LinkStatus = 0x8B82u;
        /// <summary>字段 <c>Framebuffer</c>：保存所属类型的状态。</summary>
        constexpr GlEnum Framebuffer = 0x8D40u;
        /// <summary>字段 <c>ColorAttachment0</c>：保存所属类型的状态。</summary>
        constexpr GlEnum ColorAttachment0 = 0x8CE0u;
        /// <summary>字段 <c>DepthComponent24</c>：保存所属类型的状态。</summary>
        constexpr GlEnum DepthComponent24 = 0x81A6u;
        /// <summary>字段 <c>FramebufferComplete</c>：保存所属类型的状态。</summary>
        constexpr GlEnum FramebufferComplete = 0x8CD5u;
        /// <summary>字段 <c>PolygonOffsetClamp</c>：保存所属类型的状态。</summary>
        constexpr GlEnum PolygonOffsetClamp = 0x8E59u;     // 4.6 新增入口
        /// <summary>字段 <c>MapReadBit</c>：保存所属类型的状态。</summary>
        constexpr GlEnum MapReadBit = 0x0001u;
        /// <summary>字段 <c>MapWriteBit</c>：保存所属类型的状态。</summary>
        constexpr GlEnum MapWriteBit = 0x0002u;
    }  // namespace GlConstants

    // ---- 函数指针类型（Core 4.6 常用子集） ---------------------------------
    /// <summary>别名 <c>PFN_glGenVertexArraysProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glGenVertexArraysProc = void (*)(GlSizei, GlUint*);
    /// <summary>别名 <c>PFN_glDeleteVertexArraysProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glDeleteVertexArraysProc = void (*)(GlSizei, const GlUint*);
    /// <summary>别名 <c>PFN_glBindVertexArrayProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glBindVertexArrayProc = void (*)(GlUint);
    /// <summary>别名 <c>PFN_glGenBuffersProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glGenBuffersProc = void (*)(GlSizei, GlUint*);
    /// <summary>别名 <c>PFN_glDeleteBuffersProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glDeleteBuffersProc = void (*)(GlSizei, const GlUint*);
    /// <summary>别名 <c>PFN_glBindBufferProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glBindBufferProc = void (*)(GlEnum, GlUint);
    /// <summary>别名 <c>PFN_glNamedBufferDataProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glNamedBufferDataProc = void (*)(GlUint, GlSizeiptr, const void*, GlEnum);
    /// <summary>别名 <c>PFN_glNamedBufferSubDataProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glNamedBufferSubDataProc = void (*)(GlUint, GlIntPtr, GlSizeiptr, const void*);
    /// <summary>别名 <c>PFN_glGetNamedBufferSubDataProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glGetNamedBufferSubDataProc = void (*)(GlUint, GlIntPtr, GlSizeiptr, void*);
    /// <summary>别名 <c>PFN_glMapNamedBufferRangeProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glMapNamedBufferRangeProc = void* (*)(GlUint, GlIntPtr, GlSizeiptr, GlEnum);
    /// <summary>别名 <c>PFN_glUnmapNamedBufferProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glUnmapNamedBufferProc = GlBool (*)(GlUint);
    /// <summary>别名 <c>PFN_glCreateShaderProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glCreateShaderProc = GlUint (*)(GlEnum);
    /// <summary>别名 <c>PFN_glDeleteShaderProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glDeleteShaderProc = void (*)(GlUint);
    /// <summary>别名 <c>PFN_glShaderSourceProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glShaderSourceProc = void (*)(GlUint, GlSizei, const char* const*, const GlInt*);
    /// <summary>别名 <c>PFN_glCompileShaderProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glCompileShaderProc = void (*)(GlUint);
    /// <summary>别名 <c>PFN_glGetShaderivProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glGetShaderivProc = void (*)(GlUint, GlEnum, GlInt*);
    /// <summary>别名 <c>PFN_glGetShaderInfoLogProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glGetShaderInfoLogProc = void (*)(GlUint, GlSizei, GlSizei*, char*);
    /// <summary>别名 <c>PFN_glCreateProgramProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glCreateProgramProc = GlUint (*)();
    /// <summary>别名 <c>PFN_glDeleteProgramProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glDeleteProgramProc = void (*)(GlUint);
    /// <summary>别名 <c>PFN_glAttachShaderProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glAttachShaderProc = void (*)(GlUint, GlUint);
    /// <summary>别名 <c>PFN_glLinkProgramProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glLinkProgramProc = void (*)(GlUint);
    /// <summary>别名 <c>PFN_glGetProgramivProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glGetProgramivProc = void (*)(GlUint, GlEnum, GlInt*);
    /// <summary>别名 <c>PFN_glGetProgramInfoLogProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glGetProgramInfoLogProc = void (*)(GlUint, GlSizei, GlSizei*, char*);
    /// <summary>别名 <c>PFN_glUseProgramProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glUseProgramProc = void (*)(GlUint);
    /// <summary>别名 <c>PFN_glGetUniformLocationProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glGetUniformLocationProc = GlInt (*)(GlUint, const char*);
    /// <summary>别名 <c>PFN_glUniformMatrix4fvProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glUniformMatrix4fvProc = void (*)(GlInt, GlSizei, GlBool, const GlFloat*);
    /// <summary>别名 <c>PFN_glUniform1fProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glUniform1fProc = void (*)(GlInt, GlFloat);
    /// <summary>别名 <c>PFN_glUniform1iProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glUniform1iProc = void (*)(GlInt, GlInt);
    /// <summary>别名 <c>PFN_glUniform2fProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glUniform2fProc = void (*)(GlInt, GlFloat, GlFloat);
    /// <summary>别名 <c>PFN_glUniform4fProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glUniform4fProc = void (*)(GlInt, GlFloat, GlFloat, GlFloat, GlFloat);
    /// <summary>别名 <c>PFN_glCreateTexturesProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glCreateTexturesProc = void (*)(GlEnum, GlSizei, GlUint*);
    /// <summary>别名 <c>PFN_glDeleteTexturesProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glDeleteTexturesProc = void (*)(GlSizei, const GlUint*);
    /// <summary>别名 <c>PFN_glBindTextureUnitProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glBindTextureUnitProc = void (*)(GlUint, GlUint);
    /// <summary>别名 <c>PFN_glTextureParameteriProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glTextureParameteriProc = void (*)(GlUint, GlEnum, GlInt);
    /// <summary>别名 <c>PFN_glTextureParameterfProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glTextureParameterfProc = void (*)(GlUint, GlEnum, GlFloat);
    /// <summary>别名 <c>PFN_glTextureStorage2DProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glTextureStorage2DProc = void (*)(GlUint, GlSizei, GlEnum, GlSizei, GlSizei);
    /// <summary>别名 <c>PFN_glTextureSubImage2DProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glTextureSubImage2DProc = void (*)(GlUint, GlInt, GlInt, GlInt, GlSizei,
                                                 GlSizei, GlEnum, GlEnum, const void*);
    /// <summary>别名 <c>PFN_glCreateFramebuffersProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glCreateFramebuffersProc = void (*)(GlSizei, GlUint*);
    /// <summary>glCreateBuffers 函数指针（DSA 创建缓冲，无 target）。</summary>
    using PFN_glCreateBuffersProc = void (*)(GlSizei, GlUint*);
    /// <summary>别名 <c>PFN_glDeleteFramebuffersProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glDeleteFramebuffersProc = void (*)(GlSizei, const GlUint*);
    /// <summary>别名 <c>PFN_glNamedFramebufferTextureProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glNamedFramebufferTextureProc = void (*)(GlUint, GlEnum, GlUint, GlInt);
    /// <summary>别名 <c>PFN_glCheckNamedFramebufferStatusProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glCheckNamedFramebufferStatusProc = GlEnum (*)(GlUint, GlEnum);
    /// <summary>别名 <c>PFN_glViewportProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glViewportProc = void (*)(GlInt, GlInt, GlSizei, GlSizei);
    /// <summary>别名 <c>PFN_glClearColorProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glClearColorProc = void (*)(GlFloat, GlFloat, GlFloat, GlFloat);
    /// <summary>别名 <c>PFN_glClearProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glClearProc = void (*)(GlEnum);
    /// <summary>别名 <c>PFN_glDrawArraysProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glDrawArraysProc = void (*)(GlEnum, GlInt, GlSizei);
    /// <summary>别名 <c>PFN_glDrawElementsProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glDrawElementsProc = void (*)(GlEnum, GlSizei, GlEnum, const void*);
    /// <summary>别名 <c>PFN_glEnableProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glEnableProc = void (*)(GlEnum);
    /// <summary>别名 <c>PFN_glDisableProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glDisableProc = void (*)(GlEnum);
    /// <summary>别名 <c>PFN_glFinishProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glFinishProc = void (*)();
    /// <summary>别名 <c>PFN_glPolygonOffsetClampProc</c>：等价于声明中的目标类型。</summary>
    using PFN_glPolygonOffsetClampProc = void (*)(GlFloat, GlFloat, GlFloat);   // 4.6

    /// <summary>函数指针装载结果（全部一次性注入）。</summary>
    struct GlProcs
    {
        /// <summary>字段 <c>glGenVertexArrays</c>：保存所属类型的状态。</summary>
        PFN_glGenVertexArraysProc glGenVertexArrays = nullptr;
        /// <summary>字段 <c>glDeleteVertexArrays</c>：保存所属类型的状态。</summary>
        PFN_glDeleteVertexArraysProc glDeleteVertexArrays = nullptr;
        /// <summary>字段 <c>glBindVertexArray</c>：保存所属类型的状态。</summary>
        PFN_glBindVertexArrayProc glBindVertexArray = nullptr;
        /// <summary>字段 <c>glGenBuffers</c>：保存所属类型的状态。</summary>
        PFN_glGenBuffersProc glGenBuffers = nullptr;
        /// <summary>字段 <c>glDeleteBuffers</c>：保存所属类型的状态。</summary>
        PFN_glDeleteBuffersProc glDeleteBuffers = nullptr;
        /// <summary>字段 <c>glBindBuffer</c>：保存所属类型的状态。</summary>
        PFN_glBindBufferProc glBindBuffer = nullptr;
        /// <summary>字段 <c>glNamedBufferData</c>：保存所属类型的状态。</summary>
        PFN_glNamedBufferDataProc glNamedBufferData = nullptr;
        /// <summary>字段 <c>glNamedBufferSubData</c>：保存所属类型的状态。</summary>
        PFN_glNamedBufferSubDataProc glNamedBufferSubData = nullptr;
        /// <summary>字段 <c>glGetNamedBufferSubData</c>：保存所属类型的状态。</summary>
        PFN_glGetNamedBufferSubDataProc glGetNamedBufferSubData = nullptr;
        /// <summary>字段 <c>glMapNamedBufferRange</c>：保存所属类型的状态。</summary>
        PFN_glMapNamedBufferRangeProc glMapNamedBufferRange = nullptr;
        /// <summary>字段 <c>glUnmapNamedBuffer</c>：保存所属类型的状态。</summary>
        PFN_glUnmapNamedBufferProc glUnmapNamedBuffer = nullptr;
        /// <summary>字段 <c>glCreateShader</c>：保存所属类型的状态。</summary>
        PFN_glCreateShaderProc glCreateShader = nullptr;
        /// <summary>字段 <c>glDeleteShader</c>：保存所属类型的状态。</summary>
        PFN_glDeleteShaderProc glDeleteShader = nullptr;
        /// <summary>字段 <c>glShaderSource</c>：保存所属类型的状态。</summary>
        PFN_glShaderSourceProc glShaderSource = nullptr;
        /// <summary>字段 <c>glCompileShader</c>：保存所属类型的状态。</summary>
        PFN_glCompileShaderProc glCompileShader = nullptr;
        /// <summary>字段 <c>glGetShaderiv</c>：保存所属类型的状态。</summary>
        PFN_glGetShaderivProc glGetShaderiv = nullptr;
        /// <summary>字段 <c>glGetShaderInfoLog</c>：保存所属类型的状态。</summary>
        PFN_glGetShaderInfoLogProc glGetShaderInfoLog = nullptr;
        /// <summary>字段 <c>glCreateProgram</c>：保存所属类型的状态。</summary>
        PFN_glCreateProgramProc glCreateProgram = nullptr;
        /// <summary>字段 <c>glDeleteProgram</c>：保存所属类型的状态。</summary>
        PFN_glDeleteProgramProc glDeleteProgram = nullptr;
        /// <summary>字段 <c>glAttachShader</c>：保存所属类型的状态。</summary>
        PFN_glAttachShaderProc glAttachShader = nullptr;
        /// <summary>字段 <c>glLinkProgram</c>：保存所属类型的状态。</summary>
        PFN_glLinkProgramProc glLinkProgram = nullptr;
        /// <summary>字段 <c>glGetProgramiv</c>：保存所属类型的状态。</summary>
        PFN_glGetProgramivProc glGetProgramiv = nullptr;
        /// <summary>字段 <c>glGetProgramInfoLog</c>：保存所属类型的状态。</summary>
        PFN_glGetProgramInfoLogProc glGetProgramInfoLog = nullptr;
        /// <summary>字段 <c>glUseProgram</c>：保存所属类型的状态。</summary>
        PFN_glUseProgramProc glUseProgram = nullptr;
        /// <summary>字段 <c>glGetUniformLocation</c>：保存所属类型的状态。</summary>
        PFN_glGetUniformLocationProc glGetUniformLocation = nullptr;
        /// <summary>字段 <c>glUniformMatrix4fv</c>：保存所属类型的状态。</summary>
        PFN_glUniformMatrix4fvProc glUniformMatrix4fv = nullptr;
        /// <summary>字段 <c>glUniform1f</c>：保存所属类型的状态。</summary>
        PFN_glUniform1fProc glUniform1f = nullptr;
        /// <summary>字段 <c>glUniform1i</c>：保存所属类型的状态。</summary>
        PFN_glUniform1iProc glUniform1i = nullptr;
        /// <summary>字段 <c>glUniform2f</c>：保存所属类型的状态。</summary>
        PFN_glUniform2fProc glUniform2f = nullptr;
        /// <summary>字段 <c>glUniform4f</c>：保存所属类型的状态。</summary>
        PFN_glUniform4fProc glUniform4f = nullptr;
        /// <summary>字段 <c>glCreateBuffers</c>：保存所属类型的状态。</summary>
        PFN_glCreateBuffersProc glCreateBuffers = nullptr;
        /// <summary>字段 <c>glCreateTextures</c>：保存所属类型的状态。</summary>
        PFN_glCreateTexturesProc glCreateTextures = nullptr;
        /// <summary>字段 <c>glDeleteTextures</c>：保存所属类型的状态。</summary>
        PFN_glDeleteTexturesProc glDeleteTextures = nullptr;
        /// <summary>字段 <c>glBindTextureUnit</c>：保存所属类型的状态。</summary>
        PFN_glBindTextureUnitProc glBindTextureUnit = nullptr;
        /// <summary>字段 <c>glTextureParameteri</c>：保存所属类型的状态。</summary>
        PFN_glTextureParameteriProc glTextureParameteri = nullptr;
        /// <summary>字段 <c>glTextureParameterf</c>：保存所属类型的状态。</summary>
        PFN_glTextureParameterfProc glTextureParameterf = nullptr;
        /// <summary>字段 <c>glTextureStorage2D</c>：保存所属类型的状态。</summary>
        PFN_glTextureStorage2DProc glTextureStorage2D = nullptr;
        /// <summary>字段 <c>glTextureSubImage2D</c>：保存所属类型的状态。</summary>
        PFN_glTextureSubImage2DProc glTextureSubImage2D = nullptr;
        /// <summary>字段 <c>glCreateFramebuffers</c>：保存所属类型的状态。</summary>
        PFN_glCreateFramebuffersProc glCreateFramebuffers = nullptr;
        /// <summary>字段 <c>glDeleteFramebuffers</c>：保存所属类型的状态。</summary>
        PFN_glDeleteFramebuffersProc glDeleteFramebuffers = nullptr;
        /// <summary>字段 <c>glNamedFramebufferTexture</c>：保存所属类型的状态。</summary>
        PFN_glNamedFramebufferTextureProc glNamedFramebufferTexture = nullptr;
        /// <summary>字段 <c>glCheckNamedFramebufferStatus</c>：保存所属类型的状态。</summary>
        PFN_glCheckNamedFramebufferStatusProc glCheckNamedFramebufferStatus = nullptr;
        /// <summary>字段 <c>glViewport</c>：保存所属类型的状态。</summary>
        PFN_glViewportProc glViewport = nullptr;
        /// <summary>字段 <c>glClearColor</c>：保存所属类型的状态。</summary>
        PFN_glClearColorProc glClearColor = nullptr;
        /// <summary>字段 <c>glClear</c>：保存所属类型的状态。</summary>
        PFN_glClearProc glClear = nullptr;
        /// <summary>字段 <c>glDrawArrays</c>：保存所属类型的状态。</summary>
        PFN_glDrawArraysProc glDrawArrays = nullptr;
        /// <summary>字段 <c>glDrawElements</c>：保存所属类型的状态。</summary>
        PFN_glDrawElementsProc glDrawElements = nullptr;
        /// <summary>字段 <c>glEnable</c>：保存所属类型的状态。</summary>
        PFN_glEnableProc glEnable = nullptr;
        /// <summary>字段 <c>glDisable</c>：保存所属类型的状态。</summary>
        PFN_glDisableProc glDisable = nullptr;
        /// <summary>字段 <c>glFinish</c>：保存所属类型的状态。</summary>
        PFN_glFinishProc glFinish = nullptr;
        /// <summary>字段 <c>glPolygonOffsetClamp</c>：保存所属类型的状态。</summary>
        PFN_glPolygonOffsetClampProc glPolygonOffsetClamp = nullptr;
    };

    /// <summary>全局装载态（单点注入；窗口系统初始化后调用一次）。</summary>
    class GlContext final
    {
    public:
        /// <summary>加载器回调：按名字返回函数指针（失败返回 nullptr）。</summary>
        using Loader = void* (*)(const char* name);

        /// <summary>构造 <c>GlContext</c>：按参数初始化实例。</summary>
        GlContext() = delete;

        /// <summary>装载全部函数指针（幂等；后一次覆盖前一次）。</summary>
        /// <param name="loader">窗口系统提供的加载器。</param>
        /// <returns>核心入口全部非空时 true。</returns>
        static bool Load(Loader loader)
        {
            Procs = GlProcs{};
            LoadOne(loader, Procs.glGenVertexArrays, "glGenVertexArrays");
            LoadOne(loader, Procs.glDeleteVertexArrays, "glDeleteVertexArrays");
            LoadOne(loader, Procs.glBindVertexArray, "glBindVertexArray");
            LoadOne(loader, Procs.glGenBuffers, "glGenBuffers");
            LoadOne(loader, Procs.glDeleteBuffers, "glDeleteBuffers");
            LoadOne(loader, Procs.glBindBuffer, "glBindBuffer");
            LoadOne(loader, Procs.glNamedBufferData, "glNamedBufferData");
            LoadOne(loader, Procs.glNamedBufferSubData, "glNamedBufferSubData");
            LoadOne(loader, Procs.glGetNamedBufferSubData, "glGetNamedBufferSubData");
            LoadOne(loader, Procs.glMapNamedBufferRange, "glMapNamedBufferRange");
            LoadOne(loader, Procs.glUnmapNamedBuffer, "glUnmapNamedBuffer");
            LoadOne(loader, Procs.glCreateShader, "glCreateShader");
            LoadOne(loader, Procs.glDeleteShader, "glDeleteShader");
            LoadOne(loader, Procs.glShaderSource, "glShaderSource");
            LoadOne(loader, Procs.glCompileShader, "glCompileShader");
            LoadOne(loader, Procs.glGetShaderiv, "glGetShaderiv");
            LoadOne(loader, Procs.glGetShaderInfoLog, "glGetShaderInfoLog");
            LoadOne(loader, Procs.glCreateProgram, "glCreateProgram");
            LoadOne(loader, Procs.glDeleteProgram, "glDeleteProgram");
            LoadOne(loader, Procs.glAttachShader, "glAttachShader");
            LoadOne(loader, Procs.glLinkProgram, "glLinkProgram");
            LoadOne(loader, Procs.glGetProgramiv, "glGetProgramiv");
            LoadOne(loader, Procs.glGetProgramInfoLog, "glGetProgramInfoLog");
            LoadOne(loader, Procs.glUseProgram, "glUseProgram");
            LoadOne(loader, Procs.glGetUniformLocation, "glGetUniformLocation");
            LoadOne(loader, Procs.glUniformMatrix4fv, "glUniformMatrix4fv");
            LoadOne(loader, Procs.glUniform1f, "glUniform1f");
            LoadOne(loader, Procs.glUniform1i, "glUniform1i");
            LoadOne(loader, Procs.glUniform2f, "glUniform2f");
            LoadOne(loader, Procs.glUniform4f, "glUniform4f");
            LoadOne(loader, Procs.glCreateBuffers, "glCreateBuffers");
            LoadOne(loader, Procs.glCreateTextures, "glCreateTextures");
            LoadOne(loader, Procs.glDeleteTextures, "glDeleteTextures");
            LoadOne(loader, Procs.glBindTextureUnit, "glBindTextureUnit");
            LoadOne(loader, Procs.glTextureParameteri, "glTextureParameteri");
            LoadOne(loader, Procs.glTextureParameterf, "glTextureParameterf");
            LoadOne(loader, Procs.glTextureStorage2D, "glTextureStorage2D");
            LoadOne(loader, Procs.glTextureSubImage2D, "glTextureSubImage2D");
            LoadOne(loader, Procs.glCreateFramebuffers, "glCreateFramebuffers");
            LoadOne(loader, Procs.glDeleteFramebuffers, "glDeleteFramebuffers");
            LoadOne(loader, Procs.glNamedFramebufferTexture, "glNamedFramebufferTexture");
            LoadOne(loader, Procs.glCheckNamedFramebufferStatus, "glCheckNamedFramebufferStatus");
            LoadOne(loader, Procs.glViewport, "glViewport");
            LoadOne(loader, Procs.glClearColor, "glClearColor");
            LoadOne(loader, Procs.glClear, "glClear");
            LoadOne(loader, Procs.glDrawArrays, "glDrawArrays");
            LoadOne(loader, Procs.glDrawElements, "glDrawElements");
            LoadOne(loader, Procs.glEnable, "glEnable");
            LoadOne(loader, Procs.glDisable, "glDisable");
            LoadOne(loader, Procs.glFinish, "glFinish");
            // 4.6 新入口：缺失不阻断装载（实现可选）
            LoadOne(loader, Procs.glPolygonOffsetClamp, "glPolygonOffsetClamp");
            loaded = Procs.glGenVertexArrays != nullptr && Procs.glNamedBufferData != nullptr &&
                     Procs.glCreateShader != nullptr && Procs.glCreateTextures != nullptr;
            return loaded;
        }

        /// <summary>是否已装载。</summary>
        /// <returns>已装载时 true。</returns>
        [[nodiscard]] static bool IsLoaded() noexcept { return loaded; }

        /// <summary>卸载（测试 / 上下文销毁）。</summary>
        static void Unload() noexcept
        {
            Procs = GlProcs{};
            loaded = false;
        }

        /// <summary>全局函数表。</summary>
        static inline GlProcs Procs{};

    private:
        /// <summary>装载单个入口（模板推导函数指针类型）。</summary>
        /// <param name="loader">加载器。</param>
        /// <param name="slot">函数指针槽。</param>
        /// <param name="name">入口名。</param>
        template <typename ProcType>
        static void LoadOne(Loader loader, ProcType& slot, const char* name)
        {
            slot = reinterpret_cast<ProcType>(loader(name));
        }

        /// <summary>保存 <c>loaded</c> 的状态；类型与取值范围见声明。</summary>
        static inline bool loaded = false;
    };

    // ========================================================================
    //  RAII 对象包装（全部 DSA：无 bind-to-mutate）
    // ========================================================================

    /// <summary>GPU 缓冲（DSA）。</summary>
    class GlDsaBuffer final
    {
    public:
        /// <summary>成员 <c>GlDsaBuffer</c>（创建空缓冲）。</summary>
        GlDsaBuffer()
        {
            if (GlContext::IsLoaded())
            {
                GlContext::Procs.glCreateBuffers(1, &handle);
            }
        }

        /// <summary>禁止拷贝。</summary>
        GlDsaBuffer(const GlDsaBuffer&) = delete;
        /// <summary>禁止拷贝赋值。</summary>
        GlDsaBuffer& operator=(const GlDsaBuffer&) = delete;

        /// <summary>移动构造。</summary>
        /// <param name="other">源。</param>
        GlDsaBuffer(GlDsaBuffer&& other) noexcept
            : handle(other.handle)
        {
            other.handle = 0u;
        }

        /// <summary>移动赋值。</summary>
        /// <param name="other">源。</param>
        /// <returns>自身。</returns>
        GlDsaBuffer& operator=(GlDsaBuffer&& other) noexcept
        {
            if (this != &other)
            {
                Destroy();
                handle = other.handle;
                other.handle = 0u;
            }
            return *this;
        }

        /// <summary>析构（删除缓冲）。</summary>
        ~GlDsaBuffer() { Destroy(); }

        /// <summary>上传数据（整体替换）。</summary>
        /// <param name="data">数据。</param>
        /// <param name="byteCount">字节数。</param>
        /// <param name="usage">使用模式。</param>
        void BufferData(const void* data, GlSizeiptr byteCount, GlEnum usage)
        {
            GlContext::Procs.glNamedBufferData(handle, byteCount, data, usage);
        }

        /// <summary>上传子区间数据。</summary>
        /// <param name="offset">字节偏移。</param>
        /// <param name="data">数据。</param>
        /// <param name="byteCount">字节数。</param>
        void SubData(GlIntPtr offset, const void* data, GlSizeiptr byteCount)
        {
            GlContext::Procs.glNamedBufferSubData(handle, offset, byteCount, data);
        }

        /// <summary>句柄。</summary>
        /// <returns>GL 对象名。</returns>
        [[nodiscard]] GlUint Handle() const noexcept { return handle; }

    private:
        /// <summary>销毁。</summary>
        void Destroy() noexcept
        {
            if (handle != 0u && GlContext::IsLoaded())
            {
                GlContext::Procs.glDeleteBuffers(1, &handle);
            }
            handle = 0u;
        }

        /// <summary>保存 <c>handle</c> 的状态；类型与取值范围见声明。</summary>
        GlUint handle = 0u;
    };

    /// <summary>着色器（编译 + 信息日志）。</summary>
    class GlDsaShader final
    {
    public:
        /// <summary>默认构造（空着色器）。</summary>
        GlDsaShader() = default;

        /// <summary>禁止拷贝。</summary>
        GlDsaShader(const GlDsaShader&) = delete;
        /// <summary>禁止拷贝赋值。</summary>
        GlDsaShader& operator=(const GlDsaShader&) = delete;

        /// <summary>移动构造。</summary>
        /// <param name="other">源。</param>
        GlDsaShader(GlDsaShader&& other) noexcept
            : handle(other.handle)
        {
            other.handle = 0u;
        }

        /// <summary>移动赋值。</summary>
        /// <param name="other">源。</param>
        /// <returns>自身。</returns>
        GlDsaShader& operator=(GlDsaShader&& other) noexcept
        {
            if (this != &other)
            {
                Destroy();
                handle = other.handle;
                other.handle = 0u;
            }
            return *this;
        }

        /// <summary>析构。</summary>
        ~GlDsaShader() { Destroy(); }

        /// <summary>从源码编译。</summary>
        /// <param name="shaderType">着色器类型。</param>
        /// <param name="source">源码（NUL 结尾）。</param>
        /// <param name="log">输出编译日志（失败时非空）。</param>
        /// <returns>编译成功时 true。</returns>
        bool Compile(GlEnum shaderType, const char* source, String& log)
        {
            Destroy();
            handle = GlContext::Procs.glCreateShader(shaderType);
            if (handle == 0u)
            {
                log = String("glCreateShader returned 0");
                return false;
            }
            const char* sources[1] = { source };
            GlContext::Procs.glShaderSource(handle, 1, sources, nullptr);
            GlContext::Procs.glCompileShader(handle);
            GlInt status = 0;
            GlContext::Procs.glGetShaderiv(handle, GlConstants::CompileStatus, &status);
            if (status == 0)
            {
                char buffer[1024];
                GlSizei written = 0;
                GlContext::Procs.glGetShaderInfoLog(handle, sizeof(buffer) - 1, &written, buffer);
                log = String(buffer, static_cast<SizeType>(written));
                Destroy();
                return false;
            }
            return true;
        }

        /// <summary>句柄。</summary>
        /// <returns>GL 对象名。</returns>
        [[nodiscard]] GlUint Handle() const noexcept { return handle; }

    private:
        /// <summary>销毁。</summary>
        void Destroy() noexcept
        {
            if (handle != 0u && GlContext::IsLoaded())
            {
                GlContext::Procs.glDeleteShader(handle);
            }
            handle = 0u;
        }

        /// <summary>保存 <c>handle</c> 的状态；类型与取值范围见声明。</summary>
        GlUint handle = 0u;
    };

    /// <summary>程序（链接着色器）。</summary>
    class GlDsaProgram final
    {
    public:
        /// <summary>默认构造（空程序）。</summary>
        GlDsaProgram() = default;

        /// <summary>禁止拷贝。</summary>
        GlDsaProgram(const GlDsaProgram&) = delete;
        /// <summary>禁止拷贝赋值。</summary>
        GlDsaProgram& operator=(const GlDsaProgram&) = delete;

        /// <summary>移动构造。</summary>
        /// <param name="other">源。</param>
        GlDsaProgram(GlDsaProgram&& other) noexcept
            : handle(other.handle)
        {
            other.handle = 0u;
        }

        /// <summary>移动赋值。</summary>
        /// <param name="other">源。</param>
        /// <returns>自身。</returns>
        GlDsaProgram& operator=(GlDsaProgram&& other) noexcept
        {
            if (this != &other)
            {
                Destroy();
                handle = other.handle;
                other.handle = 0u;
            }
            return *this;
        }

        /// <summary>析构。</summary>
        ~GlDsaProgram() { Destroy(); }

        /// <summary>链接顶点 + 片段着色器。</summary>
        /// <param name="vertex">顶点着色器。</param>
        /// <param name="fragment">片段着色器。</param>
        /// <param name="log">输出链接日志。</param>
        /// <returns>链接成功时 true。</returns>
        bool Link(const GlDsaShader& vertex, const GlDsaShader& fragment, String& log)
        {
            Destroy();
            handle = GlContext::Procs.glCreateProgram();
            if (handle == 0u)
            {
                log = String("glCreateProgram returned 0");
                return false;
            }
            GlContext::Procs.glAttachShader(handle, vertex.Handle());
            GlContext::Procs.glAttachShader(handle, fragment.Handle());
            GlContext::Procs.glLinkProgram(handle);
            GlInt status = 0;
            GlContext::Procs.glGetProgramiv(handle, GlConstants::LinkStatus, &status);
            if (status == 0)
            {
                char buffer[1024];
                GlSizei written = 0;
                GlContext::Procs.glGetProgramInfoLog(handle, sizeof(buffer) - 1, &written, buffer);
                log = String(buffer, static_cast<SizeType>(written));
                Destroy();
                return false;
            }
            return true;
        }

        /// <summary>使用该程序。</summary>
        void Use() { GlContext::Procs.glUseProgram(handle); }

        /// <summary>句柄。</summary>
        /// <returns>GL 对象名。</returns>
        [[nodiscard]] GlUint Handle() const noexcept { return handle; }

    private:
        /// <summary>销毁。</summary>
        void Destroy() noexcept
        {
            if (handle != 0u && GlContext::IsLoaded())
            {
                GlContext::Procs.glDeleteProgram(handle);
            }
            handle = 0u;
        }

        /// <summary>保存 <c>handle</c> 的状态；类型与取值范围见声明。</summary>
        GlUint handle = 0u;
    };

    /// <summary>纹理（DSA 不可变存储）。</summary>
    class GlDsaTexture final
    {
    public:
        /// <summary>提供 <c>GlTexture</c> 相关的功能；具体语义见实现。</summary>
        GlDsaTexture()
        {
            if (GlContext::IsLoaded())
            {
                GlContext::Procs.glCreateTextures(GlConstants::Texture2d, 1, &handle);
            }
        }

        /// <summary>禁止拷贝。</summary>
        GlDsaTexture(const GlDsaTexture&) = delete;
        /// <summary>禁止拷贝赋值。</summary>
        GlDsaTexture& operator=(const GlDsaTexture&) = delete;

        /// <summary>移动构造。</summary>
        /// <param name="other">源。</param>
        GlDsaTexture(GlDsaTexture&& other) noexcept
            : handle(other.handle)
        {
            other.handle = 0u;
        }

        /// <summary>移动赋值。</summary>
        /// <param name="other">源。</param>
        /// <returns>自身。</returns>
        GlDsaTexture& operator=(GlDsaTexture&& other) noexcept
        {
            if (this != &other)
            {
                Destroy();
                handle = other.handle;
                other.handle = 0u;
            }
            return *this;
        }

        /// <summary>析构。</summary>
        ~GlDsaTexture() { Destroy(); }

        /// <summary>分配不可变存储并上传 RGBA8 数据。</summary>
        /// <param name="width">宽。</param>
        /// <param name="height">高。</param>
        /// <param name="pixels">RGBA8 像素（可空 = 不上传）。</param>
        /// <param name="anisotropy">各向异性采样上限（0 = 不设）。</param>
        void Storage2D(GlSizei width, GlSizei height, const void* pixels, GlFloat anisotropy = 0.0f)
        {
            GlContext::Procs.glTextureParameteri(
                handle, GlConstants::TextureMinFilter, static_cast<GlInt>(GlConstants::Linear));
            GlContext::Procs.glTextureParameteri(
                handle, GlConstants::TextureMagFilter, static_cast<GlInt>(GlConstants::Linear));
            if (anisotropy > 0.0f)
            {
                GlContext::Procs.glTextureParameterf(
                    handle, GlConstants::TextureMaxAnisotropy, anisotropy);
            }
            GlContext::Procs.glTextureStorage2D(handle, 1, GlConstants::Rgba8, width, height);
            if (pixels != nullptr)
            {
                GlContext::Procs.glTextureSubImage2D(handle, 0, 0, 0, width, height,
                                                     GlConstants::Rgba,
                                                     GlConstants::UnsignedByte, pixels);
            }
        }

        /// <summary>绑定到纹理单元。</summary>
        /// <param name="unit">单元号。</param>
        void BindToUnit(GlUint unit) { GlContext::Procs.glBindTextureUnit(unit, handle); }

        /// <summary>句柄。</summary>
        /// <returns>GL 对象名。</returns>
        [[nodiscard]] GlUint Handle() const noexcept { return handle; }

    private:
        /// <summary>销毁。</summary>
        void Destroy() noexcept
        {
            if (handle != 0u && GlContext::IsLoaded())
            {
                GlContext::Procs.glDeleteTextures(1, &handle);
            }
            handle = 0u;
        }

        /// <summary>保存 <c>handle</c> 的状态；类型与取值范围见声明。</summary>
        GlUint handle = 0u;
    };

    /// <summary>帧缓冲（DSA + 完整性检查）。</summary>
    class GlDsaFramebuffer final
    {
    public:
        /// <summary>提供 <c>GlFramebuffer</c> 相关的功能；具体语义见实现。</summary>
        GlDsaFramebuffer()
        {
            if (GlContext::IsLoaded())
            {
                GlContext::Procs.glCreateFramebuffers(1, &handle);
            }
        }

        /// <summary>禁止拷贝。</summary>
        GlDsaFramebuffer(const GlDsaFramebuffer&) = delete;
        /// <summary>禁止拷贝赋值。</summary>
        GlDsaFramebuffer& operator=(const GlDsaFramebuffer&) = delete;

        /// <summary>移动构造。</summary>
        /// <param name="other">源。</param>
        GlDsaFramebuffer(GlDsaFramebuffer&& other) noexcept
            : handle(other.handle)
        {
            other.handle = 0u;
        }

        /// <summary>移动赋值。</summary>
        /// <param name="other">源。</param>
        /// <returns>自身。</returns>
        GlDsaFramebuffer& operator=(GlDsaFramebuffer&& other) noexcept
        {
            if (this != &other)
            {
                Destroy();
                handle = other.handle;
                other.handle = 0u;
            }
            return *this;
        }

        /// <summary>析构。</summary>
        ~GlDsaFramebuffer() { Destroy(); }

        /// <summary>挂接颜色附件。</summary>
        /// <param name="texture">颜色纹理。</param>
        void AttachColor(const GlDsaTexture& texture)
        {
            GlContext::Procs.glNamedFramebufferTexture(handle, GlConstants::ColorAttachment0,
                                                       texture.Handle(), 0);
        }

        /// <summary>检查完整性。</summary>
        /// <returns>FramebufferComplete 时 true。</returns>
        [[nodiscard]] bool IsComplete()
        {
            return GlContext::Procs.glCheckNamedFramebufferStatus(handle, GlConstants::Framebuffer) ==
                   GlConstants::FramebufferComplete;
        }

        /// <summary>句柄。</summary>
        /// <returns>GL 对象名。</returns>
        [[nodiscard]] GlUint Handle() const noexcept { return handle; }

    private:
        /// <summary>销毁。</summary>
        void Destroy() noexcept
        {
            if (handle != 0u && GlContext::IsLoaded())
            {
                GlContext::Procs.glDeleteFramebuffers(1, &handle);
            }
            handle = 0u;
        }

        /// <summary>保存 <c>handle</c> 的状态；类型与取值范围见声明。</summary>
        GlUint handle = 0u;
    };
}  // namespace ASL::Graphics::OpenGL

#endif  // ASL_ENABLE_OPENGL
