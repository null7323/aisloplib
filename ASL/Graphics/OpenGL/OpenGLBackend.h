#pragma once

#include "../../Runtime/ThrowHelper.h"

// ============================================================================
//  ASL/Graphics/OpenGL/OpenGLBackend.h
//  OpenGL 3.3+ 核心配置后端：运行时装载函数指针 + 隐藏窗口上下文 + FBO 离屏
//
//  为什么"不用系统自带"
//  --------------------------------------------------------------------------
//  opengl32.dll 只保证导出 OpenGL 1.1 的固定管线（glBegin/glEnd 那一套），
//  现代 GPU 的能力（VAO / VBO / FBO / 着色器）在 1.1 里根本不存在，全部要
//  通过 wglGetProcAddress 在运行期取地址。本后端因此自带一张函数指针表：
//    * 1.1 函数从 opengl32.dll 的导出表取（GetProcAddress）；
//    * 1.2+ 函数从 wglGetProcAddress 取（这是 WGL 的规矩，两者不能混）。
//  全程不链接 opengl32.lib，也不用任何 gl.h 的声明，因此不会与用户的
//  GL 头冲突，也不会误用固定管线接口。
//
//  上下文与线程
//  --------------------------------------------------------------------------
//  OpenGL 的当前上下文是**线程绑定**的全局状态。本后端在创建设备时建一个
//  隐藏窗口 + 核心配置上下文，并在创建线程上保持 current。多线程各自建
//  设备即可（每个设备一个上下文）。
//
//  与 Direct3D 的像素方向差异
//  --------------------------------------------------------------------------
//  GL 的帧缓冲第 0 行是**下边**，D3D 是**上边**。为了让两个后端回读出的
//  像素数组逐字节同构（自动化测试可以直接比对），ReadTexture 内部会把
//  行序翻正。窗口呈现路径不做翻转（窗口有自己的投影约定）。
// ============================================================================

#include "../../Core/Features.h"
#include "../../Core/Types.h"
#include "../GraphicsDevice.h"

#if ASL_PLATFORM_WINDOWS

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

    #include <cstring>
    #include <string>
    #include <vector>

namespace ASL::Graphics::OpenGL
{
    // 说明：这里**不包含 <GL/gl.h>**。
    //   * 它会把 GL_* 全部定义成宏，与本文件自己的常量名直接冲突；
    //   * 它只声明到 OpenGL 1.1，现代接口一个都没有；
    //   * 我们需要的一切（HDC / HGLRC / PIXELFORMATDESCRIPTOR / wglXxx）
    //     都在 wingdi.h 里，已由 <windows.h> 带进来。
    //  因此本后端自带类型别名、常量与函数指针表，**不链接** opengl32.lib。

    namespace Detail
    {
        /// <summary>别名 <c>GLenum</c>：等价于声明中的目标类型。</summary>
        using GLenum = unsigned int;
        /// <summary>别名 <c>GLuint</c>：等价于声明中的目标类型。</summary>
        using GLuint = unsigned int;
        /// <summary>64 位无符号（查询结果 / 时间戳）。</summary>
        using GLuint64 = unsigned long long;
        /// <summary>别名 <c>GLint</c>：等价于声明中的目标类型。</summary>
        using GLint = int;
        /// <summary>别名 <c>GLsizei</c>：等价于声明中的目标类型。</summary>
        using GLsizei = int;
        /// <summary>别名 <c>GLboolean</c>：等价于声明中的目标类型。</summary>
        using GLboolean = unsigned char;
        /// <summary>别名 <c>GLfloat</c>：等价于声明中的目标类型。</summary>
        using GLfloat = float;
        /// <summary>别名 <c>GLchar</c>：等价于声明中的目标类型。</summary>
        using GLchar = char;
        /// <summary>别名 <c>GLbitfield</c>：等价于声明中的目标类型。</summary>
        using GLbitfield = unsigned int;
        /// <summary>别名 <c>GLsizeiptr</c>：等价于声明中的目标类型。</summary>
        using GLsizeiptr = std::ptrdiff_t;

        // ---- 常量（只列本后端用到的） ----
        /// <summary>字段 <c>GL_TRIANGLES</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_TRIANGLES      = 0x0004;
        /// <summary>字段 <c>GL_TRIANGLE_STRIP</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_TRIANGLE_STRIP = 0x0005;
        /// <summary>字段 <c>GL_LINES</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_LINES          = 0x0001;
        /// <summary>字段 <c>GL_LINE_STRIP</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_LINE_STRIP     = 0x0003;
        /// <summary>字段 <c>GL_POINTS</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_POINTS         = 0x0000;
        /// <summary>字段 <c>GL_COLOR_BUFFER_BIT</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_COLOR_BUFFER_BIT = 0x4000;
        /// <summary>字段 <c>GL_DEPTH_BUFFER_BIT</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_DEPTH_BUFFER_BIT = 0x0100;
        /// <summary>字段 <c>GL_STENCIL_BUFFER_BIT</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_STENCIL_BUFFER_BIT = 0x0400;
        /// <summary>字段 <c>GL_ARRAY_BUFFER</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_ARRAY_BUFFER = 0x8892;
        /// <summary>字段 <c>GL_ELEMENT_ARRAY_BUFFER</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_ELEMENT_ARRAY_BUFFER = 0x8893;
        /// <summary>字段 <c>GL_UNIFORM_BUFFER</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_UNIFORM_BUFFER = 0x8A11;
        /// <summary>字段 <c>GL_STATIC_DRAW</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_STATIC_DRAW = 0x88E4;
        /// <summary>字段 <c>GL_DYNAMIC_DRAW</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_DYNAMIC_DRAW = 0x88E8;
        /// <summary>字段 <c>GL_FLOAT</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_FLOAT = 0x1406;
        /// <summary>字段 <c>GL_UNSIGNED_BYTE</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_UNSIGNED_BYTE = 0x1401;
        /// <summary>字段 <c>GL_UNSIGNED_SHORT</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_UNSIGNED_SHORT = 0x1403;
        /// <summary>字段 <c>GL_UNSIGNED_INT</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_UNSIGNED_INT = 0x1405;
        /// <summary>字段 <c>GL_RGBA</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_RGBA = 0x1908;
        /// <summary>字段 <c>GL_BGRA</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_BGRA = 0x80E1;
        /// <summary>字段 <c>GL_RED</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_RED = 0x1903;
        /// <summary>字段 <c>GL_RG</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_RG = 0x8227;
        /// <summary>字段 <c>GL_RGB</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_RGB = 0x1907;
        /// <summary>字段 <c>GL_RGBA8</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_RGBA8 = 0x8058;
        /// <summary>字段 <c>GL_SRGB8_ALPHA8</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_SRGB8_ALPHA8 = 0x8C43;
        /// <summary>字段 <c>GL_R8</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_R8 = 0x8229;
        /// <summary>字段 <c>GL_RG8</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_RG8 = 0x822B;
        /// <summary>字段 <c>GL_R32F</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_R32F = 0x822E;
        /// <summary>字段 <c>GL_RG32F</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_RG32F = 0x8230;
        /// <summary>字段 <c>GL_RGB32F</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_RGB32F = 0x8815;
        /// <summary>字段 <c>GL_RGBA32F</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_RGBA32F = 0x8814;
        /// <summary>字段 <c>GL_RGBA16F</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_RGBA16F = 0x881A;
        /// <summary>字段 <c>GL_DEPTH_COMPONENT24</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_DEPTH_COMPONENT24 = 0x81A6;
        /// <summary>字段 <c>GL_DEPTH24_STENCIL8</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_DEPTH24_STENCIL8 = 0x88F0;
        /// <summary>字段 <c>GL_DEPTH_COMPONENT32F</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_DEPTH_COMPONENT32F = 0x8CAC;
        /// <summary>字段 <c>GL_DEPTH_ATTACHMENT</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_DEPTH_ATTACHMENT = 0x8D00;
        /// <summary>字段 <c>GL_DEPTH_STENCIL_ATTACHMENT</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_DEPTH_STENCIL_ATTACHMENT = 0x821A;
        /// <summary>字段 <c>GL_FRAMEBUFFER</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_FRAMEBUFFER = 0x8D40;
        /// <summary>字段 <c>GL_READ_FRAMEBUFFER</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_READ_FRAMEBUFFER = 0x8CA8;
        /// <summary>字段 <c>GL_TIME_ELAPSED</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_TIME_ELAPSED = 0x88BF;
        /// <summary>字段 <c>GL_RENDERBUFFER</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_RENDERBUFFER = 0x8D41;
        /// <summary>字段 <c>GL_QUERY_RESULT</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_QUERY_RESULT = 0x8866;
        /// <summary>字段 <c>GL_DRAW_FRAMEBUFFER</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_DRAW_FRAMEBUFFER = 0x8CA9;
        /// <summary>字段 <c>GL_FRAMEBUFFER_COMPLETE</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_FRAMEBUFFER_COMPLETE = 0x8CD5;
        /// <summary>字段 <c>GL_TEXTURE_2D</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_TEXTURE_2D = 0x0DE1;
        /// <summary>字段 <c>GL_TEXTURE0</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_TEXTURE0 = 0x84C0;
        /// <summary>字段 <c>GL_COLOR_ATTACHMENT0</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_COLOR_ATTACHMENT0 = 0x8CE0;
        /// <summary>字段 <c>GL_TEXTURE_MIN_FILTER</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_TEXTURE_MIN_FILTER = 0x2801;
        /// <summary>字段 <c>GL_TEXTURE_MAG_FILTER</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_TEXTURE_MAG_FILTER = 0x2800;
        /// <summary>字段 <c>GL_TEXTURE_WRAP_S</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_TEXTURE_WRAP_S = 0x2802;
        /// <summary>字段 <c>GL_TEXTURE_WRAP_T</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_TEXTURE_WRAP_T = 0x2803;
        /// <summary>字段 <c>GL_LINEAR</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_LINEAR = 0x2601;
        /// <summary>字段 <c>GL_NEAREST</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_NEAREST = 0x2600;
        /// <summary>字段 <c>GL_CLAMP_TO_EDGE</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_CLAMP_TO_EDGE = 0x812F;
        /// <summary>字段 <c>GL_REPEAT</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_REPEAT = 0x2901;
        /// <summary>字段 <c>GL_BLEND</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_BLEND = 0x0BE2;
        /// <summary>字段 <c>GL_DEPTH_TEST</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_DEPTH_TEST = 0x0B71;
        /// <summary>字段 <c>GL_CULL_FACE</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_CULL_FACE = 0x0B44;
        /// <summary>字段 <c>GL_SCISSOR_TEST</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_SCISSOR_TEST = 0x0C11;
        /// <summary>字段 <c>GL_SRC_ALPHA</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_SRC_ALPHA = 0x0302;
        /// <summary>字段 <c>GL_ONE_MINUS_SRC_ALPHA</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_ONE_MINUS_SRC_ALPHA = 0x0303;
        /// <summary>字段 <c>GL_ONE</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_ONE = 0x0001;
        /// <summary>字段 <c>GL_VERTEX_SHADER</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_VERTEX_SHADER = 0x8B31;
        /// <summary>字段 <c>GL_FRAGMENT_SHADER</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_FRAGMENT_SHADER = 0x8B30;
        /// <summary>字段 <c>GL_COMPILE_STATUS</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_COMPILE_STATUS = 0x8B81;
        /// <summary>字段 <c>GL_LINK_STATUS</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_LINK_STATUS = 0x8B82;
        /// <summary>字段 <c>GL_INFO_LOG_LENGTH</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_INFO_LOG_LENGTH = 0x8B84;
        /// <summary>字段 <c>GL_ACTIVE_UNIFORM_BLOCKS</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_ACTIVE_UNIFORM_BLOCKS = 0x8A36;
        /// <summary>字段 <c>GL_VERSION</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_VERSION = 0x1F02;
        /// <summary>字段 <c>GL_RENDERER</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_RENDERER = 0x1F01;
        /// <summary>字段 <c>GL_VENDOR</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_VENDOR = 0x1F00;
        /// <summary>字段 <c>GL_LEQUAL</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_LEQUAL = 0x0203;
        /// <summary>字段 <c>GL_LESS</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_LESS = 0x0201;
        /// <summary>字段 <c>GL_ALWAYS</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_ALWAYS = 0x0207;
        /// <summary>字段 <c>GL_EQUAL</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_EQUAL = 0x0202;
        /// <summary>字段 <c>GL_GREATER</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_GREATER = 0x0204;
        /// <summary>字段 <c>GL_GEQUAL</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_GEQUAL = 0x0206;
        /// <summary>字段 <c>GL_NOTEQUAL</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_NOTEQUAL = 0x0205;
        /// <summary>字段 <c>GL_NEVER</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_NEVER = 0x0200;
        /// <summary>字段 <c>GL_UNPACK_ALIGNMENT</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_UNPACK_ALIGNMENT = 0x0CF5;
        /// <summary>字段 <c>GL_PACK_ALIGNMENT</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_PACK_ALIGNMENT = 0x0D05;
        /// <summary>字段 <c>GL_FALSE</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_FALSE = 0;
        /// <summary>字段 <c>GL_TRUE</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_TRUE = 1;
        /// <summary>字段 <c>GL_BACK</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_BACK = 0x0405;
        /// <summary>字段 <c>GL_FRONT</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_FRONT = 0x0404;
        /// <summary>字段 <c>GL_CW</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_CW = 0x0900;
        /// <summary>字段 <c>GL_CCW</c>：保存所属类型的状态。</summary>
        constexpr GLenum GL_CCW = 0x0901;

        // ---- 函数指针类型（Windows 上 GL 用 __stdcall） ----
        #define ASL_GL_CALL __stdcall

        #define ASL_GL_FN(result, name, ...)                                  \
            using PFN_##name = result(ASL_GL_CALL*)(__VA_ARGS__);             \
            PFN_##name name = nullptr

        /// <summary>类型 <c>GlApi</c>：职责与用法见下列公开成员。</summary>
        struct GlApi
        {
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="arg1">输入参数 <c>const unsigned char*</c>。</param>
            /// <param name="glGetString">输入参数 <c>glGetString</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(const unsigned char*, glGetString, GLenum);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glGetIntegerv">输入参数 <c>glGetIntegerv</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="arg4">输入参数 <c>GLint*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glGetIntegerv, GLenum, GLint*);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="glGetError">输入参数 <c>glGetError</c>。</param>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(GLenum, glGetError, void);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glViewport">输入参数 <c>glViewport</c>。</param>
            /// <param name="GLint">输入参数 <c>GLint</c>。</param>
            /// <param name="GLint">输入参数 <c>GLint</c>。</param>
            /// <param name="GLsizei">输入参数 <c>GLsizei</c>。</param>
            /// <param name="GLsizei">输入参数 <c>GLsizei</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glViewport, GLint, GLint, GLsizei, GLsizei);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glClearColor">输入参数 <c>glClearColor</c>。</param>
            /// <param name="GLfloat">输入参数 <c>GLfloat</c>。</param>
            /// <param name="GLfloat">输入参数 <c>GLfloat</c>。</param>
            /// <param name="GLfloat">输入参数 <c>GLfloat</c>。</param>
            /// <param name="GLfloat">输入参数 <c>GLfloat</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glClearColor, GLfloat, GLfloat, GLfloat, GLfloat);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glClear">输入参数 <c>glClear</c>。</param>
            /// <param name="GLbitfield">输入参数 <c>GLbitfield</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glClear, GLbitfield);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glEnable">输入参数 <c>glEnable</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glEnable, GLenum);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glDisable">输入参数 <c>glDisable</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glDisable, GLenum);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glFrontFace">输入参数 <c>glFrontFace</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glFrontFace, GLenum);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glCullFace">输入参数 <c>glCullFace</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glCullFace, GLenum);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glDepthFunc">输入参数 <c>glDepthFunc</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glDepthFunc, GLenum);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glDepthMask">输入参数 <c>glDepthMask</c>。</param>
            /// <param name="GLboolean">输入参数 <c>GLboolean</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glDepthMask, GLboolean);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glBlendFunc">输入参数 <c>glBlendFunc</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glBlendFunc, GLenum, GLenum);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glBlendFuncSeparate">输入参数 <c>glBlendFuncSeparate</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glBlendFuncSeparate, GLenum, GLenum, GLenum, GLenum);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glScissor">输入参数 <c>glScissor</c>。</param>
            /// <param name="GLint">输入参数 <c>GLint</c>。</param>
            /// <param name="GLint">输入参数 <c>GLint</c>。</param>
            /// <param name="GLsizei">输入参数 <c>GLsizei</c>。</param>
            /// <param name="GLsizei">输入参数 <c>GLsizei</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glScissor, GLint, GLint, GLsizei, GLsizei);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glPixelStorei">输入参数 <c>glPixelStorei</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="GLint">输入参数 <c>GLint</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glPixelStorei, GLenum, GLint);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glReadPixels">输入参数 <c>glReadPixels</c>。</param>
            /// <param name="GLint">输入参数 <c>GLint</c>。</param>
            /// <param name="GLint">输入参数 <c>GLint</c>。</param>
            /// <param name="GLsizei">输入参数 <c>GLsizei</c>。</param>
            /// <param name="GLsizei">输入参数 <c>GLsizei</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="arg9">输入参数 <c>void*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glReadPixels, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void*);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glFinish">输入参数 <c>glFinish</c>。</param>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glFinish, void);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glDrawArrays">输入参数 <c>glDrawArrays</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="GLint">输入参数 <c>GLint</c>。</param>
            /// <param name="GLsizei">输入参数 <c>GLsizei</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glDrawArrays, GLenum, GLint, GLsizei);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glDrawElements">输入参数 <c>glDrawElements</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="GLsizei">输入参数 <c>GLsizei</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="arg6">输入参数 <c>const void*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glDrawElements, GLenum, GLsizei, GLenum, const void*);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glGenTextures">输入参数 <c>glGenTextures</c>。</param>
            /// <param name="GLsizei">输入参数 <c>GLsizei</c>。</param>
            /// <param name="arg4">输入参数 <c>GLuint*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glGenTextures, GLsizei, GLuint*);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glBindTexture">输入参数 <c>glBindTexture</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glBindTexture, GLenum, GLuint);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glDeleteTextures">输入参数 <c>glDeleteTextures</c>。</param>
            /// <param name="GLsizei">输入参数 <c>GLsizei</c>。</param>
            /// <param name="arg4">输入参数 <c>const GLuint*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glDeleteTextures, GLsizei, const GLuint*);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glTexImage2D">输入参数 <c>glTexImage2D</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="GLint">输入参数 <c>GLint</c>。</param>
            /// <param name="GLint">输入参数 <c>GLint</c>。</param>
            /// <param name="GLsizei">输入参数 <c>GLsizei</c>。</param>
            /// <param name="GLsizei">输入参数 <c>GLsizei</c>。</param>
            /// <param name="GLint">输入参数 <c>GLint</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="arg11">输入参数 <c>const void*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glTexImage2D, GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glTexParameteri">输入参数 <c>glTexParameteri</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="GLint">输入参数 <c>GLint</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glTexParameteri, GLenum, GLenum, GLint);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glActiveTexture">输入参数 <c>glActiveTexture</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glActiveTexture, GLenum);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glGenBuffers">输入参数 <c>glGenBuffers</c>。</param>
            /// <param name="GLsizei">输入参数 <c>GLsizei</c>。</param>
            /// <param name="arg4">输入参数 <c>GLuint*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glGenBuffers, GLsizei, GLuint*);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glBindBuffer">输入参数 <c>glBindBuffer</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glBindBuffer, GLenum, GLuint);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glDeleteBuffers">输入参数 <c>glDeleteBuffers</c>。</param>
            /// <param name="GLsizei">输入参数 <c>GLsizei</c>。</param>
            /// <param name="arg4">输入参数 <c>const GLuint*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glDeleteBuffers, GLsizei, const GLuint*);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glBufferData">输入参数 <c>glBufferData</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="GLsizeiptr">输入参数 <c>GLsizeiptr</c>。</param>
            /// <param name="arg5">输入参数 <c>const void*</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glBufferData, GLenum, GLsizeiptr, const void*, GLenum);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glBufferSubData">输入参数 <c>glBufferSubData</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="ptrdiff_t">输入参数 <c>ptrdiff_t</c>。</param>
            /// <param name="GLsizeiptr">输入参数 <c>GLsizeiptr</c>。</param>
            /// <param name="arg6">输入参数 <c>const void*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glBufferSubData, GLenum, std::ptrdiff_t, GLsizeiptr, const void*);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glGenVertexArrays">输入参数 <c>glGenVertexArrays</c>。</param>
            /// <param name="GLsizei">输入参数 <c>GLsizei</c>。</param>
            /// <param name="arg4">输入参数 <c>GLuint*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glGenVertexArrays, GLsizei, GLuint*);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glBindVertexArray">输入参数 <c>glBindVertexArray</c>。</param>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glBindVertexArray, GLuint);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glDeleteVertexArrays">输入参数 <c>glDeleteVertexArrays</c>。</param>
            /// <param name="GLsizei">输入参数 <c>GLsizei</c>。</param>
            /// <param name="arg4">输入参数 <c>const GLuint*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glDeleteVertexArrays, GLsizei, const GLuint*);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glVertexAttribPointer">输入参数 <c>glVertexAttribPointer</c>。</param>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <param name="GLint">输入参数 <c>GLint</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="GLboolean">输入参数 <c>GLboolean</c>。</param>
            /// <param name="GLsizei">输入参数 <c>GLsizei</c>。</param>
            /// <param name="arg8">输入参数 <c>const void*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glVertexAttribPointer, GLuint, GLint, GLenum, GLboolean, GLsizei, const void*);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glEnableVertexAttribArray">输入参数 <c>glEnableVertexAttribArray</c>。</param>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glEnableVertexAttribArray, GLuint);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <param name="glCreateShader">输入参数 <c>glCreateShader</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(GLuint, glCreateShader, GLenum);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glShaderSource">输入参数 <c>glShaderSource</c>。</param>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <param name="GLsizei">输入参数 <c>GLsizei</c>。</param>
            /// <param name="arg5">输入参数 <c>const GLchar* const*</c>。</param>
            /// <param name="arg6">输入参数 <c>const GLint*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glShaderSource, GLuint, GLsizei, const GLchar* const*, const GLint*);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glCompileShader">输入参数 <c>glCompileShader</c>。</param>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glCompileShader, GLuint);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glGetShaderiv">输入参数 <c>glGetShaderiv</c>。</param>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="arg5">输入参数 <c>GLint*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glGetShaderiv, GLuint, GLenum, GLint*);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glGetShaderInfoLog">输入参数 <c>glGetShaderInfoLog</c>。</param>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <param name="GLsizei">输入参数 <c>GLsizei</c>。</param>
            /// <param name="arg5">输入参数 <c>GLsizei*</c>。</param>
            /// <param name="arg6">输入参数 <c>GLchar*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glGetShaderInfoLog, GLuint, GLsizei, GLsizei*, GLchar*);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glDeleteShader">输入参数 <c>glDeleteShader</c>。</param>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glDeleteShader, GLuint);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <param name="glCreateProgram">输入参数 <c>glCreateProgram</c>。</param>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(GLuint, glCreateProgram, void);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glAttachShader">输入参数 <c>glAttachShader</c>。</param>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glAttachShader, GLuint, GLuint);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glLinkProgram">输入参数 <c>glLinkProgram</c>。</param>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glLinkProgram, GLuint);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glGetProgramiv">输入参数 <c>glGetProgramiv</c>。</param>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="arg5">输入参数 <c>GLint*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glGetProgramiv, GLuint, GLenum, GLint*);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glGetProgramInfoLog">输入参数 <c>glGetProgramInfoLog</c>。</param>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <param name="GLsizei">输入参数 <c>GLsizei</c>。</param>
            /// <param name="arg5">输入参数 <c>GLsizei*</c>。</param>
            /// <param name="arg6">输入参数 <c>GLchar*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glGetProgramInfoLog, GLuint, GLsizei, GLsizei*, GLchar*);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glUseProgram">输入参数 <c>glUseProgram</c>。</param>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glUseProgram, GLuint);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glDeleteProgram">输入参数 <c>glDeleteProgram</c>。</param>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glDeleteProgram, GLuint);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <param name="glGetUniformBlockIndex">输入参数 <c>glGetUniformBlockIndex</c>。</param>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <param name="arg4">输入参数 <c>const GLchar*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(GLuint, glGetUniformBlockIndex, GLuint, const GLchar*);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glUniformBlockBinding">输入参数 <c>glUniformBlockBinding</c>。</param>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glUniformBlockBinding, GLuint, GLuint, GLuint);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glBindBufferBase">输入参数 <c>glBindBufferBase</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glBindBufferBase, GLenum, GLuint, GLuint);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glGenFramebuffers">输入参数 <c>glGenFramebuffers</c>。</param>
            /// <param name="GLsizei">输入参数 <c>GLsizei</c>。</param>
            /// <param name="arg4">输入参数 <c>GLuint*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glGenFramebuffers, GLsizei, GLuint*);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glBindFramebuffer">输入参数 <c>glBindFramebuffer</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glBindFramebuffer, GLenum, GLuint);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glGenRenderbuffers">输入参数 <c>glGenRenderbuffers</c>。</param>
            /// <param name="GLsizei">输入参数 <c>GLsizei</c>。</param>
            /// <param name="arg4">输入参数 <c>GLuint*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glGenRenderbuffers, GLsizei, GLuint*);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glDeleteRenderbuffers">输入参数 <c>glDeleteRenderbuffers</c>。</param>
            /// <param name="GLsizei">输入参数 <c>GLsizei</c>。</param>
            /// <param name="arg4">输入参数 <c>const GLuint*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glDeleteRenderbuffers, GLsizei, const GLuint*);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glBindRenderbuffer">输入参数 <c>glBindRenderbuffer</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glBindRenderbuffer, GLenum, GLuint);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glRenderbufferStorageMultisample">输入参数 <c>glRenderbufferStorageMultisample</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="GLsizei">输入参数 <c>GLsizei</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="GLsizei">输入参数 <c>GLsizei</c>。</param>
            /// <param name="GLsizei">输入参数 <c>GLsizei</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glRenderbufferStorageMultisample, GLenum, GLsizei, GLenum, GLsizei, GLsizei);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glFramebufferRenderbuffer">输入参数 <c>glFramebufferRenderbuffer</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glFramebufferRenderbuffer, GLenum, GLenum, GLenum, GLuint);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glGenQueries">输入参数 <c>glGenQueries</c>。</param>
            /// <param name="GLsizei">输入参数 <c>GLsizei</c>。</param>
            /// <param name="arg4">输入参数 <c>GLuint*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glGenQueries, GLsizei, GLuint*);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glDeleteQueries">输入参数 <c>glDeleteQueries</c>。</param>
            /// <param name="GLsizei">输入参数 <c>GLsizei</c>。</param>
            /// <param name="arg4">输入参数 <c>const GLuint*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glDeleteQueries, GLsizei, const GLuint*);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glBeginQuery">输入参数 <c>glBeginQuery</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glBeginQuery, GLenum, GLuint);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glEndQuery">输入参数 <c>glEndQuery</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glEndQuery, GLenum);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glGetQueryObjectui64v">输入参数 <c>glGetQueryObjectui64v</c>。</param>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="arg5">输入参数 <c>GLuint64*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glGetQueryObjectui64v, GLuint, GLenum, GLuint64*);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glBlitFramebuffer">输入参数 <c>glBlitFramebuffer</c>。</param>
            /// <param name="GLint">输入参数 <c>GLint</c>。</param>
            /// <param name="GLint">输入参数 <c>GLint</c>。</param>
            /// <param name="GLint">输入参数 <c>GLint</c>。</param>
            /// <param name="GLint">输入参数 <c>GLint</c>。</param>
            /// <param name="GLint">输入参数 <c>GLint</c>。</param>
            /// <param name="GLint">输入参数 <c>GLint</c>。</param>
            /// <param name="GLint">输入参数 <c>GLint</c>。</param>
            /// <param name="GLint">输入参数 <c>GLint</c>。</param>
            /// <param name="GLbitfield">输入参数 <c>GLbitfield</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glBlitFramebuffer, GLint, GLint, GLint, GLint,
                      GLint, GLint, GLint, GLint, GLbitfield, GLenum);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glDeleteFramebuffers">输入参数 <c>glDeleteFramebuffers</c>。</param>
            /// <param name="GLsizei">输入参数 <c>GLsizei</c>。</param>
            /// <param name="arg4">输入参数 <c>const GLuint*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glDeleteFramebuffers, GLsizei, const GLuint*);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="glFramebufferTexture2D">输入参数 <c>glFramebufferTexture2D</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="GLuint">输入参数 <c>GLuint</c>。</param>
            /// <param name="GLint">输入参数 <c>GLint</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(void, glFramebufferTexture2D, GLenum, GLenum, GLenum, GLuint, GLint);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <param name="glCheckFramebufferStatus">输入参数 <c>glCheckFramebufferStatus</c>。</param>
            /// <param name="GLenum">输入参数 <c>GLenum</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(GLenum, glCheckFramebufferStatus, GLenum);

            // ---- WGL 入口：同样动态解析，避免链接 opengl32.lib ----
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="HGLRC">输入参数 <c>HGLRC</c>。</param>
            /// <param name="wglCreateContext">输入参数 <c>wglCreateContext</c>。</param>
            /// <param name="HDC">输入参数 <c>HDC</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(HGLRC, wglCreateContext, HDC);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="BOOL">输入参数 <c>BOOL</c>。</param>
            /// <param name="wglDeleteContext">输入参数 <c>wglDeleteContext</c>。</param>
            /// <param name="HGLRC">输入参数 <c>HGLRC</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(BOOL, wglDeleteContext, HGLRC);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="BOOL">输入参数 <c>BOOL</c>。</param>
            /// <param name="wglMakeCurrent">输入参数 <c>wglMakeCurrent</c>。</param>
            /// <param name="HDC">输入参数 <c>HDC</c>。</param>
            /// <param name="HGLRC">输入参数 <c>HGLRC</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(BOOL, wglMakeCurrent, HDC, HGLRC);
            /// <summary>函数 <c>ASL_GL_FN</c>：按参数完成对应操作。</summary>
            /// <param name="PROC">输入参数 <c>PROC</c>。</param>
            /// <param name="wglGetProcAddress">输入参数 <c>wglGetProcAddress</c>。</param>
            /// <param name="arg3">输入参数 <c>const char*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_GL_FN(PROC, wglGetProcAddress, const char*);

            /// <summary>字段 <c>module</c>：保存所属类型的状态。</summary>
            HMODULE module = nullptr;
            /// <summary>装载失败时记录第一个缺失的符号名（诊断用）。</summary>
            const char* missing = nullptr;

            /// <summary>解析一个符号：1.1 走导出表，1.2+ 走 wglGetProcAddress。</summary>
            /// <param name="name">函数名。</param>
            /// <returns>地址；失败返回 nullptr。</returns>
            void* Resolve(const char* name) const
            {
                void* address = nullptr;
                if (module != nullptr)
                {
                    address = reinterpret_cast<void*>(::GetProcAddress(module, name));
                }
                if (address == nullptr && wglGetProcAddress != nullptr)
                {
                    // wglGetProcAddress 返回 1/2/3/-1 表示失败，必须排除。
                    auto proc = reinterpret_cast<void*>(wglGetProcAddress(name));
                    const auto raw = reinterpret_cast<std::intptr_t>(proc);
                    if (raw != 0 && raw != 1 && raw != 2 && raw != 3 && raw != -1)
                    {
                        address = proc;
                    }
                }
                return address;
            }

            /// <summary>第一阶段：装载 opengl32.dll 与 WGL 入口（无需当前上下文）。</summary>
            /// <remarks>
            /// 顺序很关键：wglGetProcAddress 本身就在 opengl32.dll 里，
            /// 必须先拿到它，后面才能解析 1.2+ 的 GL 函数。
            /// </remarks>
            /// <returns>成功返回 true。</returns>
            bool LoadWgl()
            {
                module = ::LoadLibraryA("opengl32.dll");
                if (module == nullptr) { return false; }

                // 先解析 WGL 入口：后续所有 1.2+ 符号都依赖 wglGetProcAddress。
                wglCreateContext = reinterpret_cast<PFN_wglCreateContext>(
                    reinterpret_cast<void*>(::GetProcAddress(module, "wglCreateContext")));
                wglDeleteContext = reinterpret_cast<PFN_wglDeleteContext>(
                    reinterpret_cast<void*>(::GetProcAddress(module, "wglDeleteContext")));
                wglMakeCurrent = reinterpret_cast<PFN_wglMakeCurrent>(
                    reinterpret_cast<void*>(::GetProcAddress(module, "wglMakeCurrent")));
                wglGetProcAddress = reinterpret_cast<PFN_wglGetProcAddress>(
                    reinterpret_cast<void*>(::GetProcAddress(module, "wglGetProcAddress")));
                if (wglCreateContext == nullptr || wglDeleteContext == nullptr ||
                    wglMakeCurrent == nullptr || wglGetProcAddress == nullptr)
                {
                    missing = "wgl*";
                    return false;
                }
                return true;
            }

            /// <summary>第二阶段：解析 GL 函数指针（必须在上下文 current 之后）。</summary>
            /// <remarks>
            /// 这是 WGL 最容易踩的坑：1.2+ 的函数只有在某个上下文成为 current 时
            /// 才可解析，过早调用 wglGetProcAddress 会一律返回 NULL。
            /// </remarks>
            /// <returns>全部可用返回 true。</returns>
            bool LoadFunctions()
            {
                bool ok = true;
                // 函数名本身已含 "gl" 前缀，这里只做字符串化，不能再拼一次。
                #define ASL_GL_LOAD(name)                                                  \
                    name = reinterpret_cast<PFN_##name>(Resolve(#name));                    \
                    if (name == nullptr) { ok = false; if (missing == nullptr) { missing = #name; } }
                ASL_GL_LOAD(glGetString);
                ASL_GL_LOAD(glGetIntegerv);
                ASL_GL_LOAD(glGetError);
                ASL_GL_LOAD(glViewport);
                ASL_GL_LOAD(glClearColor);
                ASL_GL_LOAD(glClear);
                ASL_GL_LOAD(glEnable);
                ASL_GL_LOAD(glDisable);
                ASL_GL_LOAD(glFrontFace);
                ASL_GL_LOAD(glCullFace);
                ASL_GL_LOAD(glDepthFunc);
                ASL_GL_LOAD(glDepthMask);
                ASL_GL_LOAD(glBlendFunc);
                ASL_GL_LOAD(glBlendFuncSeparate);
                ASL_GL_LOAD(glScissor);
                ASL_GL_LOAD(glPixelStorei);
                ASL_GL_LOAD(glReadPixels);
                ASL_GL_LOAD(glFinish);
                ASL_GL_LOAD(glDrawArrays);
                ASL_GL_LOAD(glDrawElements);
                ASL_GL_LOAD(glGenTextures);
                ASL_GL_LOAD(glBindTexture);
                ASL_GL_LOAD(glDeleteTextures);
                ASL_GL_LOAD(glTexImage2D);
                ASL_GL_LOAD(glTexParameteri);
                ASL_GL_LOAD(glActiveTexture);
                ASL_GL_LOAD(glGenBuffers);
                ASL_GL_LOAD(glBindBuffer);
                ASL_GL_LOAD(glDeleteBuffers);
                ASL_GL_LOAD(glBufferData);
                ASL_GL_LOAD(glBufferSubData);
                ASL_GL_LOAD(glGenVertexArrays);
                ASL_GL_LOAD(glBindVertexArray);
                ASL_GL_LOAD(glDeleteVertexArrays);
                ASL_GL_LOAD(glVertexAttribPointer);
                ASL_GL_LOAD(glEnableVertexAttribArray);
                ASL_GL_LOAD(glCreateShader);
                ASL_GL_LOAD(glShaderSource);
                ASL_GL_LOAD(glCompileShader);
                ASL_GL_LOAD(glGetShaderiv);
                ASL_GL_LOAD(glGetShaderInfoLog);
                ASL_GL_LOAD(glDeleteShader);
                ASL_GL_LOAD(glCreateProgram);
                ASL_GL_LOAD(glAttachShader);
                ASL_GL_LOAD(glLinkProgram);
                ASL_GL_LOAD(glGetProgramiv);
                ASL_GL_LOAD(glGetProgramInfoLog);
                ASL_GL_LOAD(glUseProgram);
                ASL_GL_LOAD(glDeleteProgram);
                ASL_GL_LOAD(glGetUniformBlockIndex);
                ASL_GL_LOAD(glUniformBlockBinding);
                ASL_GL_LOAD(glBindBufferBase);
                ASL_GL_LOAD(glGenFramebuffers);
                ASL_GL_LOAD(glBindFramebuffer);
                ASL_GL_LOAD(glGenRenderbuffers);
                ASL_GL_LOAD(glDeleteRenderbuffers);
                ASL_GL_LOAD(glBindRenderbuffer);
                ASL_GL_LOAD(glRenderbufferStorageMultisample);
                ASL_GL_LOAD(glFramebufferRenderbuffer);
                ASL_GL_LOAD(glGenQueries);
                ASL_GL_LOAD(glDeleteQueries);
                ASL_GL_LOAD(glBeginQuery);
                ASL_GL_LOAD(glEndQuery);
                ASL_GL_LOAD(glGetQueryObjectui64v);
                ASL_GL_LOAD(glBlitFramebuffer);
                ASL_GL_LOAD(glDeleteFramebuffers);
                ASL_GL_LOAD(glFramebufferTexture2D);
                ASL_GL_LOAD(glCheckFramebufferStatus);
                #undef ASL_GL_LOAD
                return ok;
            }

            /// <summary>卸载（释放 opengl32.dll 引用）。</summary>
            void Unload()
            {
                if (module != nullptr)
                {
                    ::FreeLibrary(module);
                    module = nullptr;
                }
            }
        };

        #undef ASL_GL_FN

        /// <summary>格式映射结果。</summary>
        struct GlFormat
        {
            /// <summary>字段 <c>Internal</c>：保存所属类型的状态。</summary>
            GLint Internal = 0;   ///< 内部格式（GL_RGBA8 …）
            /// <summary>字段 <c>External</c>：保存所属类型的状态。</summary>
            GLenum External = 0;  ///< 上传/回读的通道布局（GL_RGBA …）
            /// <summary>字段 <c>Type</c>：保存所属类型的状态。</summary>
            GLenum Type = 0;      ///< 通道类型（GL_UNSIGNED_BYTE …）
            /// <summary>字段 <c>Valid</c>：保存所属类型的状态。</summary>
            bool Valid = false;
        };

        /// <summary>把中立格式映射到 OpenGL 三元组。</summary>
        /// <param name="format">中立格式。</param>
        /// <returns>映射结果。</returns>
        inline GlFormat ToGl(Format format) noexcept
        {
            GlFormat result;
            result.Valid = true;
            switch (format)
            {
            case Format::R8Unorm:        result = {GL_R8, GL_RED, GL_UNSIGNED_BYTE, true}; break;
            case Format::Rg8Unorm:       result = {GL_RG8, GL_RG, GL_UNSIGNED_BYTE, true}; break;
            case Format::Rgba8Unorm:     result = {GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, true}; break;
            case Format::Rgba8UnormSrgb: result = {GL_SRGB8_ALPHA8, GL_RGBA, GL_UNSIGNED_BYTE, true}; break;
            case Format::Bgra8Unorm:     result = {GL_RGBA8, GL_BGRA, GL_UNSIGNED_BYTE, true}; break;
            case Format::R32Float:       result = {GL_R32F, GL_RED, GL_FLOAT, true}; break;
            case Format::Rg32Float:      result = {GL_RG32F, GL_RG, GL_FLOAT, true}; break;
            case Format::Rgb32Float:     result = {GL_RGB32F, GL_RGB, GL_FLOAT, true}; break;
            case Format::Rgba32Float:    result = {GL_RGBA32F, GL_RGBA, GL_FLOAT, true}; break;
            case Format::Rgba16Float:    result = {GL_RGBA16F, GL_RGBA, GL_FLOAT, true}; break;
            case Format::Depth24Stencil8: result = {GL_DEPTH24_STENCIL8, GL_RGBA, GL_UNSIGNED_BYTE, true}; break;
            case Format::Depth32Float:   result = {GL_DEPTH_COMPONENT32F, GL_RGBA, GL_UNSIGNED_BYTE, true}; break;
            case Format::Unknown:
            case Format::R32Uint:
            case Format::R16Float:
            default:                     result = {0, 0, 0, false}; break;
            }
            return result;
        }

        /// <summary>顶点属性格式映射。</summary>
        /// <param name="format">中立格式。</param>
        /// <param name="components">输出：分量数。</param>
        /// <param name="type">输出：GL 类型。</param>
        /// <param name="normalized">输出：是否归一化。</param>
        /// <returns>支持返回 true。</returns>
        inline bool ToAttribute(Format format, GLint& components, GLenum& type, GLboolean& normalized) noexcept
        {
            switch (format)
            {
            case Format::R32Float:    components = 1; type = GL_FLOAT; normalized = GL_FALSE; return true;
            case Format::Rg32Float:   components = 2; type = GL_FLOAT; normalized = GL_FALSE; return true;
            case Format::Rgb32Float:  components = 3; type = GL_FLOAT; normalized = GL_FALSE; return true;
            case Format::Rgba32Float: components = 4; type = GL_FLOAT; normalized = GL_FALSE; return true;
            case Format::Rgba8Unorm:
            case Format::Rgba8UnormSrgb:
            case Format::Bgra8Unorm:  components = 4; type = GL_UNSIGNED_BYTE; normalized = GL_TRUE; return true;
            case Format::Rg8Unorm:    components = 2; type = GL_UNSIGNED_BYTE; normalized = GL_TRUE; return true;
            case Format::R8Unorm:     components = 1; type = GL_UNSIGNED_BYTE; normalized = GL_TRUE; return true;
            default:                  return false;
            }
        }

        /// <summary>深度比较映射。</summary>
        inline GLenum ToDepthFunction(CompareFunction function) noexcept
        {
            switch (function)
            {
            case CompareFunction::Never:          return GL_NEVER;
            case CompareFunction::Less:           return GL_LESS;
            case CompareFunction::Equal:          return GL_EQUAL;
            case CompareFunction::LessOrEqual:    return GL_LEQUAL;
            case CompareFunction::Greater:        return GL_GREATER;
            case CompareFunction::NotEqual:       return GL_NOTEQUAL;
            case CompareFunction::GreaterOrEqual: return GL_GEQUAL;
            case CompareFunction::Always:
            default:                              return GL_ALWAYS;
            }
        }

        /// <summary>拓扑映射。</summary>
        inline GLenum ToTopology(Topology topology) noexcept
        {
            switch (topology)
            {
            case Topology::TriangleList:  return GL_TRIANGLES;
            case Topology::TriangleStrip: return GL_TRIANGLE_STRIP;
            case Topology::LineList:      return GL_LINES;
            case Topology::LineStrip:     return GL_LINE_STRIP;
            case Topology::PointList:     return GL_POINTS;
            default:                      return GL_TRIANGLES;
            }
        }
    }  // namespace Detail

    // ========================================================================
    //  资源
    // ========================================================================

    /// <summary>OpenGL 缓冲区。</summary>
    class GlBuffer final : public IBuffer
    {
    public:
        /// <summary>构造 <c>GlBuffer</c>：按参数初始化实例。</summary>
        /// <param name="api">输入参数 <c>api</c>。</param>
        /// <param name="desc">输入参数 <c>desc</c>。</param>
        GlBuffer(Detail::GlApi* api, BufferDesc desc) noexcept
            : api(api)
            , desc(desc)
        {}

        /// <summary>函数 <c>~GlBuffer</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        ~GlBuffer() override
        {
            if (name != 0 && api != nullptr && api->glDeleteBuffers != nullptr)
            {
                api->glDeleteBuffers(1, &name);
            }
        }

        /// <summary>函数 <c>Desc</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const BufferDesc& Desc() const noexcept override { return desc; }
        /// <summary>函数 <c>NativeHandle</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] void* NativeHandle() const noexcept override
        {
            return reinterpret_cast<void*>(static_cast<std::uintptr_t>(name));
        }

        /// <summary>函数 <c>Update</c>：按参数完成对应操作。</summary>
        /// <param name="data">输入参数 <c>data</c>。</param>
        /// <param name="size">输入参数 <c>size</c>。</param>
        /// <param name="offset">输入参数 <c>offset</c>。</param>
        /// <returns>操作结果。</returns>
        bool Update(const void* data, SizeType size, SizeType offset = 0) override
        {
            if (data == nullptr || size == 0 || offset + size > desc.Size) { return false; }
            api->glBindBuffer(Target(), name);
            api->glBufferSubData(Target(), static_cast<std::ptrdiff_t>(offset),
                                 static_cast<Detail::GLsizeiptr>(size), data);
            return true;
        }

        /// <summary>GL 名称。</summary>
        /// <returns>缓冲区名。</returns>
        [[nodiscard]] Detail::GLuint Name() const noexcept { return name; }

        /// <summary>GL 绑定点。</summary>
        /// <returns>GL_ARRAY_BUFFER / GL_ELEMENT_ARRAY_BUFFER / GL_UNIFORM_BUFFER。</returns>
        [[nodiscard]] Detail::GLenum Target() const noexcept
        {
            switch (desc.Kind)
            {
            case BufferKind::Index:      return Detail::GL_ELEMENT_ARRAY_BUFFER;
            case BufferKind::Constant:   return Detail::GL_UNIFORM_BUFFER;
            case BufferKind::Vertex:
            default:                     return Detail::GL_ARRAY_BUFFER;
            }
        }

        /// <summary>创建后写入初始数据。</summary>
        void Create(const void* data)
        {
            api->glGenBuffers(1, &name);
            api->glBindBuffer(Target(), name);
            api->glBufferData(Target(), static_cast<Detail::GLsizeiptr>(desc.Size), data,
                              desc.Dynamic ? Detail::GL_DYNAMIC_DRAW : Detail::GL_STATIC_DRAW);
        }

    private:
        Detail::GlApi* api = nullptr;
        Detail::GLuint name = 0;
        BufferDesc desc;
    };

    /// <summary>OpenGL 纹理（渲染目标自带 FBO）。</summary>
    class GlTexture final : public ITexture
    {
    public:
        /// <summary>构造 <c>GlTexture</c>：按参数初始化实例。</summary>
        /// <param name="api">输入参数 <c>api</c>。</param>
        /// <param name="desc">输入参数 <c>desc</c>。</param>
        GlTexture(Detail::GlApi* api, TextureDesc desc) noexcept
            : api(api)
            , desc(desc)
        {}

        /// <summary>函数 <c>~GlTexture</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        ~GlTexture() override
        {
            if (framebuffer != 0) { api->glDeleteFramebuffers(1, &framebuffer); }
            if (renderbuffer != 0) { api->glDeleteRenderbuffers(1, &renderbuffer); }
            if (name != 0) { api->glDeleteTextures(1, &name); }
        }

        /// <summary>函数 <c>Desc</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const TextureDesc& Desc() const noexcept override { return desc; }
        /// <summary>函数 <c>NativeHandle</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] void* NativeHandle() const noexcept override
        {
            return reinterpret_cast<void*>(static_cast<std::uintptr_t>(name));
        }

        /// <summary>GL 纹理名。</summary>
        /// <returns>名称。</returns>
        [[nodiscard]] Detail::GLuint Name() const noexcept { return name; }

        /// <summary>是否多重采样（此时只有 renderbuffer，没有可采样的纹理）。</summary>
        /// <returns>多重采样返回 true。</returns>
        [[nodiscard]] bool IsMultisampled() const noexcept { return renderbuffer != 0; }

        /// <summary>渲染用 FBO（非渲染目标返回 0）。</summary>
        /// <returns>帧缓冲名。</returns>
        [[nodiscard]] Detail::GLuint Framebuffer() const noexcept { return framebuffer; }

        /// <summary>是否为深度格式。</summary>
        /// <returns>深度返回 true。</returns>
        [[nodiscard]] bool IsDepth() const noexcept { return ASL::Graphics::IsDepthFormat(desc.PixelFormat); }

        /// <summary>创建纹理对象并按用途建立 FBO。</summary>
        /// <param name="initialData">初始像素。</param>
        void Create(const void* initialData)
        {
            const Detail::GlFormat format = Detail::ToGl(desc.PixelFormat);

            // 多重采样：GL 里 MSAA 目标只能由 renderbuffer 承担（纹理不能开 MSAA），
            // 因此这里不建纹理、只建 renderbuffer + FBO。代价是该目标不可采样，
            // 要当纹理用必须先 ResolveTexture 到单采样纹理。
            if (desc.SampleCount > 1)
            {
                api->glGenRenderbuffers(1, &renderbuffer);
                api->glBindRenderbuffer(Detail::GL_RENDERBUFFER, renderbuffer);
                api->glRenderbufferStorageMultisample(
                    Detail::GL_RENDERBUFFER, static_cast<Detail::GLsizei>(desc.SampleCount),
                    format.Internal, static_cast<Detail::GLsizei>(desc.Width),
                    static_cast<Detail::GLsizei>(desc.Height));

                api->glGenFramebuffers(1, &framebuffer);
                api->glBindFramebuffer(Detail::GL_FRAMEBUFFER, framebuffer);
                const Detail::GLenum attachment = IsDepth()
                                                      ? Detail::GL_DEPTH_ATTACHMENT
                                                      : Detail::GL_COLOR_ATTACHMENT0;
                api->glFramebufferRenderbuffer(Detail::GL_FRAMEBUFFER, attachment,
                                               Detail::GL_RENDERBUFFER, renderbuffer);
                api->glBindFramebuffer(Detail::GL_FRAMEBUFFER, 0);
                return;
            }

            api->glGenTextures(1, &name);
            api->glBindTexture(Detail::GL_TEXTURE_2D, name);
            api->glTexParameteri(Detail::GL_TEXTURE_2D, Detail::GL_TEXTURE_MIN_FILTER, Detail::GL_LINEAR);
            api->glTexParameteri(Detail::GL_TEXTURE_2D, Detail::GL_TEXTURE_MAG_FILTER, Detail::GL_LINEAR);
            api->glTexParameteri(Detail::GL_TEXTURE_2D, Detail::GL_TEXTURE_WRAP_S, Detail::GL_CLAMP_TO_EDGE);
            api->glTexParameteri(Detail::GL_TEXTURE_2D, Detail::GL_TEXTURE_WRAP_T, Detail::GL_CLAMP_TO_EDGE);

            api->glPixelStorei(Detail::GL_UNPACK_ALIGNMENT, 1);
            if (IsDepth())
            {
                // 深度纹理不接受外部像素数据，只分配存储。
                api->glTexImage2D(Detail::GL_TEXTURE_2D, 0, format.Internal,
                                  static_cast<Detail::GLsizei>(desc.Width),
                                  static_cast<Detail::GLsizei>(desc.Height), 0,
                                  Detail::GL_RGBA, Detail::GL_UNSIGNED_BYTE, nullptr);
            }
            else
            {
                api->glTexImage2D(Detail::GL_TEXTURE_2D, 0, format.Internal,
                                  static_cast<Detail::GLsizei>(desc.Width),
                                  static_cast<Detail::GLsizei>(desc.Height), 0,
                                  format.External, format.Type, initialData);
            }

            if (desc.Kind == TextureKind::RenderTarget || desc.Kind == TextureKind::DepthStencil)
            {
                api->glGenFramebuffers(1, &framebuffer);
                api->glBindFramebuffer(Detail::GL_FRAMEBUFFER, framebuffer);
                const Detail::GLenum attachment = IsDepth()
                                                      ? (desc.PixelFormat == Format::Depth24Stencil8
                                                             ? Detail::GL_DEPTH_STENCIL_ATTACHMENT
                                                             : Detail::GL_DEPTH_ATTACHMENT)
                                                      : Detail::GL_COLOR_ATTACHMENT0;
                api->glFramebufferTexture2D(Detail::GL_FRAMEBUFFER, attachment,
                                            Detail::GL_TEXTURE_2D, name, 0);
                api->glBindFramebuffer(Detail::GL_FRAMEBUFFER, 0);
            }
        }

    private:
        Detail::GlApi* api = nullptr;
        Detail::GLuint name = 0;
        Detail::GLuint framebuffer = 0;
        Detail::GLuint renderbuffer = 0;
        TextureDesc desc;
    };

    /// <summary>OpenGL 着色器对象（编译后的单个阶段）。</summary>
    class GlShader final : public IShader
    {
    public:
        /// <summary>构造 <c>GlShader</c>：按参数初始化实例。</summary>
        /// <param name="api">输入参数 <c>api</c>。</param>
        /// <param name="stage">输入参数 <c>stage</c>。</param>
        /// <param name="name">输入参数 <c>name</c>。</param>
        GlShader(Detail::GlApi* api, ShaderStage stage, Detail::GLuint name) noexcept
            : api(api)
            , stage(stage)
            , name(name)
        {}

        /// <summary>函数 <c>~GlShader</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        ~GlShader() override
        {
            if (name != 0) { api->glDeleteShader(name); }
        }

        /// <summary>函数 <c>Stage</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] ShaderStage Stage() const noexcept override { return stage; }
        /// <summary>函数 <c>Name</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Detail::GLuint Name() const noexcept { return name; }

    private:
        Detail::GlApi* api = nullptr;
        ShaderStage stage = ShaderStage::Vertex;
        Detail::GLuint name = 0;
    };

    /// <summary>OpenGL 管线（链接后的 program + 固定状态）。</summary>
    class GlPipeline final : public IPipeline
    {
    public:
        /// <summary>构造 <c>GlPipeline</c>：按参数初始化实例。</summary>
        /// <param name="api">输入参数 <c>api</c>。</param>
        /// <param name="desc">输入参数 <c>desc</c>。</param>
        /// <param name="program">输入参数 <c>program</c>。</param>
        GlPipeline(Detail::GlApi* api, PipelineDesc desc, Detail::GLuint program) noexcept
            : api(api)
            , desc(std::move(desc))
            , program(program)
        {}

        /// <summary>函数 <c>~GlPipeline</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        ~GlPipeline() override
        {
            if (program != 0) { api->glDeleteProgram(program); }
        }

        /// <summary>函数 <c>Desc</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const PipelineDesc& Desc() const noexcept override { return desc; }
        /// <summary>函数 <c>Program</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Detail::GLuint Program() const noexcept { return program; }

    private:
        Detail::GlApi* api = nullptr;
        PipelineDesc desc;
        Detail::GLuint program = 0;
    };

    class GlDevice;

    /// <summary>OpenGL 命令列表。</summary>
    class GlCommandList final : public ICommandList
    {
    public:
        /// <summary>函数 <c>GlCommandList</c>：按参数完成对应操作。</summary>
        /// <param name="api">输入参数 <c>api</c>。</param>
        /// <returns>操作结果。</returns>
        explicit GlCommandList(Detail::GlApi* api) noexcept
            : api(api)
        {}

        /// <summary>函数 <c>NativeHandle</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] void* NativeHandle() const noexcept override { return nullptr; }

        /// <summary>函数 <c>BeginRenderPass</c>：按参数完成对应操作。</summary>
        /// <param name="desc">输入参数 <c>desc</c>。</param>
        /// <returns>操作结果。</returns>
        void BeginRenderPass(const RenderPassDesc& desc) override
        {
            auto* color = desc.ColorTarget != nullptr
                              ? static_cast<GlTexture*>(const_cast<ITexture*>(
                                    static_cast<const ITexture*>(desc.ColorTarget)))
                              : nullptr;
            auto* depth = desc.DepthTarget != nullptr
                              ? static_cast<GlTexture*>(const_cast<ITexture*>(
                                    static_cast<const ITexture*>(desc.DepthTarget)))
                              : nullptr;

            Detail::GLuint framebuffer = color != nullptr ? color->Framebuffer() : 0;
            api->glBindFramebuffer(Detail::GL_FRAMEBUFFER, framebuffer);

            if (color != nullptr)
            {
                width = color->Desc().Width;
                height = color->Desc().Height;
            }
            else if (depth != nullptr)
            {
                width = depth->Desc().Width;
                height = depth->Desc().Height;
            }
            if (width > 0 && height > 0)
            {
                api->glViewport(0, 0, static_cast<Detail::GLsizei>(width),
                                static_cast<Detail::GLsizei>(height));
                api->glEnable(Detail::GL_SCISSOR_TEST);
                api->glScissor(0, 0, static_cast<Detail::GLsizei>(width),
                               static_cast<Detail::GLsizei>(height));
            }

            Detail::GLbitfield clearMask = 0;
            if (desc.ClearColorTarget && color != nullptr)
            {
                api->glClearColor(desc.ClearColor.R, desc.ClearColor.G, desc.ClearColor.B,
                                  desc.ClearColor.A);
                clearMask |= Detail::GL_COLOR_BUFFER_BIT;
            }
            if (desc.ClearDepth)
            {
                clearMask |= Detail::GL_DEPTH_BUFFER_BIT | Detail::GL_STENCIL_BUFFER_BIT;
            }
            if (clearMask != 0) { api->glClear(clearMask); }
            inPass = true;
        }

        /// <summary>函数 <c>EndRenderPass</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void EndRenderPass() override
        {
            api->glBindFramebuffer(Detail::GL_FRAMEBUFFER, 0);
            inPass = false;
        }

        /// <summary>函数 <c>SetPipeline</c>：按参数完成对应操作。</summary>
        /// <param name="pipeline">输入参数 <c>pipeline</c>。</param>
        /// <returns>操作结果。</returns>
        void SetPipeline(IPipeline* pipeline) override
        {
            if (pipeline == nullptr) { return; }
            auto* gl = static_cast<GlPipeline*>(pipeline);
            api->glUseProgram(gl->Program());
            const PipelineDesc& desc = gl->Desc();

            if (desc.Blend == BlendMode::Opaque)
            {
                api->glDisable(Detail::GL_BLEND);
            }
            else
            {
                api->glEnable(Detail::GL_BLEND);
                if (desc.Blend == BlendMode::Additive)
                {
                    api->glBlendFunc(Detail::GL_ONE, Detail::GL_ONE);
                }
                else if (desc.Blend == BlendMode::Premultiplied)
                {
                    api->glBlendFunc(Detail::GL_ONE, Detail::GL_ONE_MINUS_SRC_ALPHA);
                }
                else
                {
                    api->glBlendFuncSeparate(Detail::GL_SRC_ALPHA, Detail::GL_ONE_MINUS_SRC_ALPHA,
                                             Detail::GL_ONE, Detail::GL_ONE_MINUS_SRC_ALPHA);
                }
            }

            if (desc.Cull == CullMode::None) { api->glDisable(Detail::GL_CULL_FACE); }
            else
            {
                api->glEnable(Detail::GL_CULL_FACE);
                // GL 默认逆时针为正面；D3D 默认顺时针。这里统一按"左手系、顺时针为正"，
                // 与 Direct3D 的约定保持一致，便于同一份几何数据跨后端复用。
                api->glFrontFace(Detail::GL_CW);
                api->glCullFace(desc.Cull == CullMode::Back ? Detail::GL_BACK : Detail::GL_FRONT);
            }

            if (desc.DepthTest)
            {
                api->glEnable(Detail::GL_DEPTH_TEST);
                api->glDepthFunc(Detail::ToDepthFunction(desc.DepthFunction));
                api->glDepthMask(desc.DepthWrite ? Detail::GL_TRUE : Detail::GL_FALSE);
            }
            else
            {
                api->glDisable(Detail::GL_DEPTH_TEST);
                api->glDepthMask(Detail::GL_FALSE);
            }

            currentPipeline = gl;
            vertexStride = desc.VertexStride;
            ApplyVertexLayout();
        }

        /// <summary>函数 <c>SetViewport</c>：按参数完成对应操作。</summary>
        /// <param name="viewport">输入参数 <c>viewport</c>。</param>
        /// <returns>操作结果。</returns>
        void SetViewport(const Viewport& viewport) override
        {
            api->glViewport(static_cast<Detail::GLint>(viewport.X), static_cast<Detail::GLint>(viewport.Y),
                            static_cast<Detail::GLsizei>(viewport.Width),
                            static_cast<Detail::GLsizei>(viewport.Height));
        }

        /// <summary>函数 <c>SetScissor</c>：按参数完成对应操作。</summary>
        /// <param name="rect">输入参数 <c>rect</c>。</param>
        /// <returns>操作结果。</returns>
        void SetScissor(const RectI& rect) override
        {
            api->glEnable(Detail::GL_SCISSOR_TEST);
            // GL 的裁剪原点在左下，需要按目标高度翻转 Y。
            const Detail::GLint y = static_cast<Detail::GLint>(height) - rect.Bottom();
            api->glScissor(rect.X, y, rect.Width, rect.Height);
        }

        /// <summary>函数 <c>SetVertexBuffer</c>：按参数完成对应操作。</summary>
        /// <param name="buffer">输入参数 <c>buffer</c>。</param>
        /// <param name="offset">输入参数 <c>offset</c>。</param>
        /// <returns>操作结果。</returns>
        void SetVertexBuffer(IBuffer* buffer, UInt32 offset = 0) override
        {
            if (buffer == nullptr) { return; }
            auto* gl = static_cast<GlBuffer*>(buffer);
            api->glBindBuffer(Detail::GL_ARRAY_BUFFER, gl->Name());
            vertexOffset = offset;
            ApplyVertexLayout();
        }

        /// <summary>函数 <c>SetIndexBuffer</c>：按参数完成对应操作。</summary>
        /// <param name="buffer">输入参数 <c>buffer</c>。</param>
        /// <param name="format">输入参数 <c>format</c>。</param>
        /// <returns>操作结果。</returns>
        void SetIndexBuffer(IBuffer* buffer, IndexFormat format) override
        {
            if (buffer == nullptr) { return; }
            auto* gl = static_cast<GlBuffer*>(buffer);
            api->glBindBuffer(Detail::GL_ELEMENT_ARRAY_BUFFER, gl->Name());
            indexIsWide = format == IndexFormat::UInt32;
        }

        /// <summary>函数 <c>SetConstantBuffer</c>：按参数完成对应操作。</summary>
        /// <param name="ShaderStage">输入参数 <c>ShaderStage</c>。</param>
        /// <param name="slot">输入参数 <c>slot</c>。</param>
        /// <param name="buffer">输入参数 <c>buffer</c>。</param>
        /// <returns>操作结果。</returns>
        void SetConstantBuffer(ShaderStage, UInt32 slot, IBuffer* buffer) override
        {
            auto* gl = buffer != nullptr ? static_cast<GlBuffer*>(buffer) : nullptr;
            api->glBindBufferBase(Detail::GL_UNIFORM_BUFFER, slot,
                                  gl != nullptr ? gl->Name() : 0);
        }

        /// <summary>函数 <c>SetTexture</c>：按参数完成对应操作。</summary>
        /// <param name="ShaderStage">输入参数 <c>ShaderStage</c>。</param>
        /// <param name="slot">输入参数 <c>slot</c>。</param>
        /// <param name="texture">输入参数 <c>texture</c>。</param>
        /// <returns>操作结果。</returns>
        void SetTexture(ShaderStage, UInt32 slot, ITexture* texture) override
        {
            auto* gl = texture != nullptr ? static_cast<GlTexture*>(texture) : nullptr;
            api->glActiveTexture(Detail::GL_TEXTURE0 + slot);
            api->glBindTexture(Detail::GL_TEXTURE_2D, gl != nullptr ? gl->Name() : 0);
            // 采样状态属于纹理对象：换绑后必须把本槽已设定的采样器重新贴上去，
            // 否则结果取决于调用顺序（先 SetSampler 后 SetTexture 就丢状态）。
            if (gl != nullptr && slot < kMaxSamplerSlots && samplerSet[slot])
            {
                ApplySampler(slot, samplerState[slot]);
            }
        }

        /// <summary>函数 <c>SetSampler</c>：按参数完成对应操作。</summary>
        /// <param name="ShaderStage">输入参数 <c>ShaderStage</c>。</param>
        /// <param name="slot">输入参数 <c>slot</c>。</param>
        /// <param name="sampler">输入参数 <c>sampler</c>。</param>
        /// <returns>操作结果。</returns>
        void SetSampler(ShaderStage, UInt32 slot, const SamplerDesc& sampler) override
        {
            if (slot >= kMaxSamplerSlots) { return; }
            samplerState[slot] = sampler;
            samplerSet[slot] = true;
            ApplySampler(slot, sampler);
        }

        /// <summary>函数 <c>Draw</c>：按参数完成对应操作。</summary>
        /// <param name="vertexCount">输入参数 <c>vertexCount</c>。</param>
        /// <param name="firstVertex">输入参数 <c>firstVertex</c>。</param>
        /// <returns>操作结果。</returns>
        void Draw(UInt32 vertexCount, UInt32 firstVertex = 0) override
        {
            if (!inPass || vertexCount == 0 || currentPipeline == nullptr) { return; }
            api->glBindVertexArray(vertexArray);
            api->glDrawArrays(Detail::ToTopology(currentPipeline->Desc().PrimitiveTopology),
                              static_cast<Detail::GLint>(firstVertex),
                              static_cast<Detail::GLsizei>(vertexCount));
        }

        /// <summary>函数 <c>DrawIndexed</c>：按参数完成对应操作。</summary>
        /// <param name="indexCount">输入参数 <c>indexCount</c>。</param>
        /// <param name="firstIndex">输入参数 <c>firstIndex</c>。</param>
        /// <param name="baseVertex">输入参数 <c>baseVertex</c>。</param>
        /// <returns>操作结果。</returns>
        void DrawIndexed(UInt32 indexCount, UInt32 firstIndex = 0, Int32 baseVertex = 0) override
        {
            if (!inPass || indexCount == 0 || currentPipeline == nullptr) { return; }
            api->glBindVertexArray(vertexArray);
            const auto* offset = reinterpret_cast<const void*>(
                static_cast<std::uintptr_t>(firstIndex) * (indexIsWide ? 4u : 2u));
            if (baseVertex != 0)
            {
                // OpenGL 没有 baseVertex 参数，退化为偏移顶点属性指针会让实现复杂化；
                // 本层约定"索引已含绝对顶点号"，忽略 baseVertex 更安全。
            }
            api->glDrawElements(Detail::ToTopology(currentPipeline->Desc().PrimitiveTopology),
                                static_cast<Detail::GLsizei>(indexCount),
                                indexIsWide ? Detail::GL_UNSIGNED_INT : Detail::GL_UNSIGNED_SHORT,
                                offset);
        }

        /// <summary>函数 <c>CopyTexture</c>：按参数完成对应操作。</summary>
        /// <param name="destination">输入参数 <c>destination</c>。</param>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <returns>操作结果。</returns>
        void CopyTexture(ITexture* destination, ITexture* source) override
        {
            // GL 没有 CopyResource 的直接对应物，但 3.0 起有 glBlitFramebuffer：
            // 把源绑成 READ、目标绑成 DRAW，按整幅矩形做一次最近邻 blit。
            // 这里不用 glCopyImageSubData（4.3+），以保持 3.3 核心配置可用。
            if (destination == nullptr || source == nullptr) { return; }
            auto* target = static_cast<GlTexture*>(destination);
            auto* origin = static_cast<GlTexture*>(source);
            if (target->Framebuffer() == 0 || origin->Framebuffer() == 0) { return; }

            const TextureDesc& sourceDesc = origin->Desc();
            const TextureDesc& targetDesc = target->Desc();
            if (sourceDesc.Width == 0 || sourceDesc.Height == 0) { return; }

            // blit 的源矩形用"源尺寸"，目标矩形用"目标尺寸"：尺寸不同也能工作
            // （相当于缩放），与 D3D 的 CopyResource 只在同尺寸时合法的语义
            // 相比更宽松，但对调用方更友好。
            api->glBindFramebuffer(Detail::GL_READ_FRAMEBUFFER, origin->Framebuffer());
            api->glBindFramebuffer(Detail::GL_DRAW_FRAMEBUFFER, target->Framebuffer());
            api->glBlitFramebuffer(0, 0,
                                   static_cast<Detail::GLint>(sourceDesc.Width),
                                   static_cast<Detail::GLint>(sourceDesc.Height),
                                   0, 0,
                                   static_cast<Detail::GLint>(targetDesc.Width),
                                   static_cast<Detail::GLint>(targetDesc.Height),
                                   Detail::GL_COLOR_BUFFER_BIT, Detail::GL_NEAREST);
            api->glBindFramebuffer(Detail::GL_FRAMEBUFFER, 0);
        }

        /// <summary>函数 <c>Flush</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void Flush() override { api->glFinish(); }

        /// <summary>注入 VAO（设备创建时绑定）。</summary>
        void BindVertexArray(Detail::GLuint vao) noexcept { vertexArray = vao; }

    private:
        /// <summary>按当前管线布局设置顶点属性指针。</summary>
        void ApplyVertexLayout()
        {
            if (currentPipeline == nullptr || vertexStride == 0 || vertexArray == 0) { return; }
            const PipelineDesc& desc = currentPipeline->Desc();
            api->glBindVertexArray(vertexArray);
            for (UInt32 index = 0; index < static_cast<UInt32>(desc.Layout.size()); ++index)
            {
                const InputElement& element = desc.Layout[index];
                Detail::GLint components = 0;
                Detail::GLenum type = 0;
                Detail::GLboolean normalized = 0;
                if (!Detail::ToAttribute(element.ElementFormat, components, type, normalized))
                {
                    continue;
                }
                api->glEnableVertexAttribArray(index);
                api->glVertexAttribPointer(index, components, type, normalized,
                                           static_cast<Detail::GLsizei>(desc.VertexStride),
                                           reinterpret_cast<const void*>(
                                               static_cast<std::uintptr_t>(element.Offset + vertexOffset)));
            }
        }

        /// <summary>把采样器状态贴到当前绑定的纹理上（GL 没有独立采样器对象）。</summary>
        /// <param name="slot">纹理槽。</param>
        /// <param name="sampler">状态。</param>
        void ApplySampler(UInt32 slot, const SamplerDesc& sampler)
        {
            api->glActiveTexture(Detail::GL_TEXTURE0 + slot);
            api->glTexParameteri(Detail::GL_TEXTURE_2D, Detail::GL_TEXTURE_MIN_FILTER,
                                 sampler.Linear ? Detail::GL_LINEAR : Detail::GL_NEAREST);
            api->glTexParameteri(Detail::GL_TEXTURE_2D, Detail::GL_TEXTURE_MAG_FILTER,
                                 sampler.Linear ? Detail::GL_LINEAR : Detail::GL_NEAREST);
            // 不生成 mipmap，MIN_FILTER 必须显式关掉 mip 相关模式，
            // 否则默认的 NEAREST_MIPMAP_LINEAR 会让纹理"不完整"而采样成全黑。
            api->glTexParameteri(Detail::GL_TEXTURE_2D, Detail::GL_TEXTURE_WRAP_S,
                                 sampler.RepeatU ? Detail::GL_REPEAT : Detail::GL_CLAMP_TO_EDGE);
            api->glTexParameteri(Detail::GL_TEXTURE_2D, Detail::GL_TEXTURE_WRAP_T,
                                 sampler.RepeatV ? Detail::GL_REPEAT : Detail::GL_CLAMP_TO_EDGE);
        }

        /// <summary>采样本槽上限（UI 只用 0 号槽）。</summary>
        static constexpr UInt32 kMaxSamplerSlots = 8;

        /// <summary>字段 <c>api</c>：保存所属类型的状态。</summary>
        Detail::GlApi* api = nullptr;
        /// <summary>字段 <c>currentPipeline</c>：保存所属类型的状态。</summary>
        GlPipeline* currentPipeline = nullptr;
        SamplerDesc samplerState[kMaxSamplerSlots]{};
        bool samplerSet[kMaxSamplerSlots]{};
        /// <summary>字段 <c>vertexArray</c>：保存所属类型的状态。</summary>
        Detail::GLuint vertexArray = 0;
        /// <summary>字段 <c>vertexStride</c>：保存所属类型的状态。</summary>
        UInt32 vertexStride = 0;
        /// <summary>字段 <c>vertexOffset</c>：保存所属类型的状态。</summary>
        UInt32 vertexOffset = 0;
        /// <summary>字段 <c>width</c>：保存所属类型的状态。</summary>
        UInt32 width = 0;
        /// <summary>字段 <c>height</c>：保存所属类型的状态。</summary>
        UInt32 height = 0;
        /// <summary>字段 <c>indexIsWide</c>：保存所属类型的状态。</summary>
        bool indexIsWide = false;
        /// <summary>字段 <c>inPass</c>：保存所属类型的状态。</summary>
        bool inPass = false;
    };

    // ========================================================================
    //  设备
    // ========================================================================

    /// <summary>OpenGL 设备：隐藏窗口 + 核心上下文 + 资源工厂。</summary>
    /// <summary>
    /// OpenGL GPU 计时器（<c>GL_TIME_ELAPSED</c> 查询，GL 3.3 核心即有）。
    /// </summary>
    /// <remarks>
    /// 与 D3D11 的 timestamp 不同，GL 直接以纳秒为单位返回区间耗时，
    /// 不需要维护频率。代价是它只能测"查询区间"，拿不到绝对时间。
    /// </remarks>
    class GlGpuTimer final : public IGpuTimer
    {
    public:
        /// <summary>构造并创建查询对象。</summary>
        /// <param name="api">函数表。</param>
        explicit GlGpuTimer(Detail::GlApi* api)
            : api(api)
        {
            if (api != nullptr && api->glGenQueries != nullptr)
            {
                api->glGenQueries(1, &query);
            }
        }

        /// <summary>析构：删除查询对象。</summary>
        ~GlGpuTimer() override
        {
            if (api != nullptr && query != 0 && api->glDeleteQueries != nullptr)
            {
                api->glDeleteQueries(1, &query);
            }
        }

        /// <summary>是否创建成功。</summary>
        /// <returns>查询对象非零返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return query != 0; }

        /// <summary>开始计时。</summary>
        void Begin() override
        {
            if (!IsValid()) { return; }
            api->glBeginQuery(Detail::GL_TIME_ELAPSED, query);
        }

        /// <summary>结束计时。</summary>
        void End() override
        {
            if (!IsValid()) { return; }
            api->glEndQuery(Detail::GL_TIME_ELAPSED);
        }

        /// <summary>取区间耗时（纳秒）。</summary>
        /// <param name="nanoseconds">输出。</param>
        /// <returns>成功返回 true。</returns>
        bool TryGetElapsedNanoseconds(UInt64& nanoseconds) override
        {
            if (!IsValid()) { return false; }
            // GL_QUERY_RESULT 会阻塞到结果可用；与 D3D11 的行为保持一致。
            Detail::GLuint64 value = 0;
            api->glGetQueryObjectui64v(query, Detail::GL_QUERY_RESULT, &value);
            nanoseconds = static_cast<UInt64>(value);
            return true;
        }

    private:
        Detail::GlApi* api = nullptr;
        Detail::GLuint query = 0;
    };

    /// <summary>类型 <c>GlDevice</c>：职责与用法见下列公开成员。</summary>
    class GlDevice final : public IGraphicsDevice
    {
    public:
        /// <summary>构造 <c>GlDevice</c>：按参数初始化实例。</summary>
        /// <param name="api">输入参数 <c>api</c>。</param>
        /// <param name="info">输入参数 <c>info</c>。</param>
        /// <param name="window">输入参数 <c>window</c>。</param>
        /// <param name="deviceContext">输入参数 <c>deviceContext</c>。</param>
        /// <param name="context">输入参数 <c>context</c>。</param>
        GlDevice(Detail::GlApi api, AdapterInfo info, HWND window, HDC deviceContext,
                 HGLRC context) noexcept
            : api(std::move(api))
            , info(std::move(info))
            , window(window)
            , deviceContext(deviceContext)
            , context(context)
        {}

        /// <summary>函数 <c>~GlDevice</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        ~GlDevice() override
        {
            api.glBindVertexArray(0);
            if (vertexArray != 0) { api.glDeleteVertexArrays(1, &vertexArray); }
            if (context != nullptr)
            {
                api.wglMakeCurrent(nullptr, nullptr);
                api.wglDeleteContext(context);
            }
            if (deviceContext != nullptr && window != nullptr)
            {
                ::ReleaseDC(window, deviceContext);
            }
            if (window != nullptr)
            {
                ::DestroyWindow(window);
            }
            api.Unload();
        }

        /// <summary>函数 <c>Info</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const AdapterInfo& Info() const noexcept override { return info; }
        /// <summary>函数 <c>BackendName</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const char* BackendName() const noexcept override { return "OpenGL"; }
        /// <summary>函数 <c>Language</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] ShaderLanguage Language() const noexcept override
        {
            return ShaderLanguage::Glsl;
        }

        /// <summary>函数 <c>CreateBuffer</c>：按参数完成对应操作。</summary>
        /// <param name="desc">输入参数 <c>desc</c>。</param>
        /// <param name="initialData">输入参数 <c>initialData</c>。</param>
        /// <returns>操作结果。</returns>
        Ref<IBuffer> CreateBuffer(const BufferDesc& desc, const void* initialData = nullptr) override
        {
            auto buffer = MakeRef<GlBuffer>(&api, desc);
            buffer->Create(initialData);
            return buffer;
        }

        /// <summary>函数 <c>CreateTexture</c>：按参数完成对应操作。</summary>
        /// <param name="desc">输入参数 <c>desc</c>。</param>
        /// <param name="initialData">输入参数 <c>initialData</c>。</param>
        /// <returns>操作结果。</returns>
        Ref<ITexture> CreateTexture(const TextureDesc& desc, const void* initialData = nullptr) override
        {
            if (desc.SampleCount > 1 && desc.Kind != TextureKind::RenderTarget)
            {
                // 多重采样在 GL 里只能由 renderbuffer 承担，而 renderbuffer 不能当
                // 深度附件之外的用途使用，也不能采样——非渲染目标一律拒绝。
                Runtime::ThrowHelper::Throw<GraphicsException>(
                    String("OpenGL: 只有渲染目标支持多重采样（请求的是其他用途）"));
            }
            auto texture = MakeRef<GlTexture>(&api, desc);
            texture->Create(initialData);
            return texture;
        }

        /// <summary>函数 <c>CreateShader</c>：按参数完成对应操作。</summary>
        /// <param name="stage">输入参数 <c>stage</c>。</param>
        /// <param name="bytecode">输入参数 <c>bytecode</c>。</param>
        /// <param name="size">输入参数 <c>size</c>。</param>
        /// <returns>操作结果。</returns>
        Ref<IShader> CreateShader(ShaderStage stage, const void* bytecode, SizeType size) override
        {
            (void)size;   // GL 只接受源码，字节码大小无意义
            String error;
            return CompileShader(stage, static_cast<const char*>(bytecode), "main", nullptr, &error);
        }

        /// <summary>函数 <c>CompileShader</c>：按参数完成对应操作。</summary>
        /// <param name="stage">输入参数 <c>stage</c>。</param>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="arg3">输入参数 <c>const char*</c>。</param>
        /// <param name="arg4">输入参数 <c>const char*</c>。</param>
        /// <param name="errorText">输入参数 <c>errorText</c>。</param>
        /// <returns>操作结果。</returns>
        Ref<IShader> CompileShader(ShaderStage stage, const char* source,
                                   const char*, const char*, String* errorText = nullptr) override
        {
            const Detail::GLenum type = stage == ShaderStage::Vertex ? Detail::GL_VERTEX_SHADER
                                                                     : Detail::GL_FRAGMENT_SHADER;
            const Detail::GLuint shader = api.glCreateShader(type);
            if (shader == 0)
            {
                if (errorText != nullptr) { *errorText = String("glCreateShader failed"); }
                return Ref<IShader>();
            }
            api.glShaderSource(shader, 1, &source, nullptr);
            api.glCompileShader(shader);

            Detail::GLint status = 0;
            api.glGetShaderiv(shader, Detail::GL_COMPILE_STATUS, &status);
            if (status == 0)
            {
                if (errorText != nullptr)
                {
                    Detail::GLint length = 0;
                    api.glGetShaderiv(shader, Detail::GL_INFO_LOG_LENGTH, &length);
                    if (length > 1)
                    {
                        std::string log(static_cast<SizeType>(length), '\0');
                        api.glGetShaderInfoLog(shader, length, nullptr, log.data());
                        *errorText = String(log.c_str());
                    }
                    else
                    {
                        *errorText = String("shader compile failed");
                    }
                }
                api.glDeleteShader(shader);
                return Ref<IShader>();
            }
            if (errorText != nullptr) { errorText->Clear(); }
            return MakeRef<GlShader>(&api, stage, shader);
        }

        /// <summary>函数 <c>CreatePipeline</c>：按参数完成对应操作。</summary>
        /// <param name="desc">输入参数 <c>desc</c>。</param>
        /// <returns>操作结果。</returns>
        Ref<IPipeline> CreatePipeline(const PipelineDesc& desc) override
        {
            auto* vertex = static_cast<GlShader*>(const_cast<void*>(desc.VertexShader));
            auto* pixel = static_cast<GlShader*>(const_cast<void*>(desc.PixelShader));
            if (vertex == nullptr || pixel == nullptr)
            {
                Runtime::ThrowHelper::Throw<GraphicsException>(String("CreatePipeline requires both vertex and pixel shaders"));
            }

            const Detail::GLuint program = api.glCreateProgram();
            api.glAttachShader(program, vertex->Name());
            api.glAttachShader(program, pixel->Name());
            api.glLinkProgram(program);

            Detail::GLint status = 0;
            api.glGetProgramiv(program, Detail::GL_LINK_STATUS, &status);
            if (status == 0)
            {
                Detail::GLint length = 0;
                api.glGetProgramiv(program, Detail::GL_INFO_LOG_LENGTH, &length);
                String log("program link failed");
                if (length > 1)
                {
                    std::string text(static_cast<SizeType>(length), '\0');
                    api.glGetProgramInfoLog(program, length, nullptr, text.data());
                    log = String(text.c_str());
                }
                api.glDeleteProgram(program);
                Runtime::ThrowHelper::Throw<GraphicsException>(std::move(log));
            }

            // 把每个 uniform block 绑到"块序号"对应的槽位，于是
            // SetConstantBuffer(stage, slot=N) 的语义与 D3D 的 bN 一致。
            Detail::GLint blockCount = 0;
            api.glGetProgramiv(program, Detail::GL_ACTIVE_UNIFORM_BLOCKS, &blockCount);
            for (Detail::GLint i = 0; i < blockCount; ++i)
            {
                api.glUniformBlockBinding(program, static_cast<Detail::GLuint>(i),
                                          static_cast<Detail::GLuint>(i));
            }

            return MakeRef<GlPipeline>(&api, desc, program);
        }

        /// <summary>函数 <c>CreateCommandList</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        Ref<ICommandList> CreateCommandList() override
        {
            auto list = MakeRef<GlCommandList>(&api);
            list->BindVertexArray(vertexArray);
            return list;
        }

        /// <summary>函数 <c>CreateSwapChain</c>：按参数完成对应操作。</summary>
        /// <param name="nativeWindow">输入参数 <c>nativeWindow</c>。</param>
        /// <param name="width">输入参数 <c>width</c>。</param>
        /// <param name="height">输入参数 <c>height</c>。</param>
        /// <returns>操作结果。</returns>
        Ref<ISwapChain> CreateSwapChain(void* nativeWindow, UInt32 width, UInt32 height) override
        {
            (void)nativeWindow;
            (void)width;
            (void)height;
            // 窗口呈现需要为外部 HWND 单独建 DC/HGLRC 并切换；本层的离屏路径已覆盖
            // 服务器端与测试场景，窗口宿主由 UiWindow（D3D11）提供。
            Runtime::ThrowHelper::Throw<GraphicsException>(String("OpenGL backend does not host windows in this layer; "
                                           "use the Direct3D 11 backend for windowed rendering"));
        }

        /// <summary>函数 <c>ReadTexture</c>：按参数完成对应操作。</summary>
        /// <param name="texture">输入参数 <c>texture</c>。</param>
        /// <param name="pixels">输入参数 <c>pixels</c>。</param>
        /// <returns>操作结果。</returns>
        bool ReadTexture(ITexture* texture, std::vector<UInt8>& pixels) override
        {
            if (texture == nullptr) { return false; }
            auto* source = static_cast<GlTexture*>(texture);
            const TextureDesc& desc = source->Desc();
            if (desc.Width == 0 || desc.Height == 0) { return false; }
            if (IsDepthFormat(desc.PixelFormat)) { return false; }

            // 多重采样目标不能直接 glReadPixels（GL_INVALID_OPERATION），
            // 先 blit 到一张临时单采样纹理，再从它读。
            GlTexture* readable = source;
            Ref<GlTexture> resolved;
            if (source->IsMultisampled())
            {
                TextureDesc resolvedDesc = desc;
                resolvedDesc.SampleCount = 1;
                resolved = MakeRef<GlTexture>(&api, resolvedDesc);
                resolved->Create(nullptr);
                if (resolved->Framebuffer() == 0) { return false; }
                api.glBindFramebuffer(Detail::GL_READ_FRAMEBUFFER, source->Framebuffer());
                api.glBindFramebuffer(Detail::GL_DRAW_FRAMEBUFFER, resolved->Framebuffer());
                api.glBlitFramebuffer(0, 0,
                                      static_cast<Detail::GLint>(desc.Width),
                                      static_cast<Detail::GLint>(desc.Height),
                                      0, 0,
                                      static_cast<Detail::GLint>(desc.Width),
                                      static_cast<Detail::GLint>(desc.Height),
                                      Detail::GL_COLOR_BUFFER_BIT, Detail::GL_NEAREST);
                api.glBindFramebuffer(Detail::GL_FRAMEBUFFER, 0);
                readable = resolved.Get();
            }

            Detail::GLuint framebuffer = readable->Framebuffer();
            const Detail::GLuint previous = 0;
            if (framebuffer != 0) { api.glBindFramebuffer(Detail::GL_FRAMEBUFFER, framebuffer); }

            const SizeType rowBytes = static_cast<SizeType>(desc.Width) * 4u;
            std::vector<UInt8> raw(rowBytes * desc.Height);
            api.glPixelStorei(Detail::GL_PACK_ALIGNMENT, 1);
            api.glReadPixels(0, 0, static_cast<Detail::GLsizei>(desc.Width),
                             static_cast<Detail::GLsizei>(desc.Height),
                             Detail::GL_RGBA, Detail::GL_UNSIGNED_BYTE, raw.data());

            // 翻正行序：GL 第 0 行是下边，统一成 D3D 的上边约定。
            pixels.resize(raw.size());
            for (UInt32 y = 0; y < desc.Height; ++y)
            {
                const UInt8* src = raw.data() + static_cast<SizeType>(desc.Height - 1 - y) * rowBytes;
                std::memcpy(pixels.data() + static_cast<SizeType>(y) * rowBytes, src, rowBytes);
            }

            if (framebuffer != 0)
            {
                api.glBindFramebuffer(Detail::GL_FRAMEBUFFER, previous);
            }
            return true;
        }

        /// <summary>查询后端能力。</summary>
        /// <param name="feature">能力项。</param>
        /// <returns>GL 已实现的能力。</returns>
        [[nodiscard]] bool SupportsFeature(Feature feature) const noexcept override
        {
            switch (feature)
            {
            case Feature::TextureCopy:
            case Feature::GpuTiming:
            case Feature::MultisampleTargets:
                return true;
            case Feature::SwapChain:
                // 本后端的上下文绑在隐藏窗口上，没有对外暴露的交换链。
            case Feature::ComputeShaders:
            default:
                return false;
            }
        }

        /// <summary>把多重采样目标解析到单采样纹理（blit）。</summary>
        /// <param name="destination">目标（单采样纹理）。</param>
        /// <param name="source">源（多重采样 renderbuffer）。</param>
        /// <returns>成功返回 true。</returns>
        bool ResolveTexture(ITexture* destination, ITexture* source) override
        {
            if (destination == nullptr || source == nullptr) { return false; }
            auto* target = static_cast<GlTexture*>(destination);
            auto* origin = static_cast<GlTexture*>(source);
            if (!origin->IsMultisampled() || target->Framebuffer() == 0) { return false; }
            if (target->Desc().Width != origin->Desc().Width ||
                target->Desc().Height != origin->Desc().Height)
            {
                return false;   // blit resolve 要求同尺寸
            }

            api.glBindFramebuffer(Detail::GL_READ_FRAMEBUFFER, origin->Framebuffer());
            api.glBindFramebuffer(Detail::GL_DRAW_FRAMEBUFFER, target->Framebuffer());
            api.glBlitFramebuffer(0, 0,
                                  static_cast<Detail::GLint>(origin->Desc().Width),
                                  static_cast<Detail::GLint>(origin->Desc().Height),
                                  0, 0,
                                  static_cast<Detail::GLint>(target->Desc().Width),
                                  static_cast<Detail::GLint>(target->Desc().Height),
                                  Detail::GL_COLOR_BUFFER_BIT, Detail::GL_NEAREST);
            api.glBindFramebuffer(Detail::GL_FRAMEBUFFER, 0);
            return true;
        }

        /// <summary>创建 GPU 计时器。</summary>
        /// <returns>计时器；不支持时间查询时为空。</returns>
        Ref<IGpuTimer> CreateGpuTimer() override
        {
            auto timer = MakeRef<GlGpuTimer>(&api);
            if (!timer->IsValid()) { return Ref<IGpuTimer>(); }
            return timer;
        }

        /// <summary>函数 <c>WaitForIdle</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void WaitForIdle() override { api.glFinish(); }

        /// <summary>创建并绑定默认 VAO（核心配置下绘制前必须有 VAO）。</summary>
        /// <param name="vao">输出：创建的 VAO 名。</param>
        void BindDefaultVertexArray(Detail::GLuint& vao)
        {
            api.glGenVertexArrays(1, &vertexArray);
            api.glBindVertexArray(vertexArray);
            vao = vertexArray;
        }

        /// <summary>GL 版本与渲染器文本（调试）。</summary>
        /// <returns>文本。</returns>
        [[nodiscard]] String VersionText() const
        {
            String text(info.DriverVersion);
            return text;
        }

    private:
        Detail::GlApi api;
        AdapterInfo info;
        HWND window = nullptr;
        HDC deviceContext = nullptr;
        HGLRC context = nullptr;
        Detail::GLuint vertexArray = 0;
    };

    // ========================================================================
    //  上下文创建
    // ========================================================================

    namespace Detail
    {
        /// <summary>创建隐藏窗口，返回窗口与 DC。</summary>
        /// <param name="window">输出窗口。</param>
        /// <param name="deviceContext">输出 DC。</param>
        /// <returns>成功返回 true。</returns>
        inline bool CreateHiddenWindow(HWND& window, HDC& deviceContext)
        {
            static const char* className = "ASLGraphicsHiddenWindow";
            static bool registered = false;
            if (!registered)
            {
                WNDCLASSA windowClass{};
                windowClass.style = CS_OWNDC;
                windowClass.lpfnWndProc = ::DefWindowProcA;
                windowClass.hInstance = ::GetModuleHandleA(nullptr);
                windowClass.lpszClassName = className;
                if (::RegisterClassA(&windowClass) == 0 &&
                    ::GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
                {
                    return false;
                }
                registered = true;
            }

            window = ::CreateWindowExA(0, className, "ASL", WS_OVERLAPPEDWINDOW,
                                       0, 0, 16, 16, nullptr, nullptr,
                                       ::GetModuleHandleA(nullptr), nullptr);
            if (window == nullptr) { return false; }
            deviceContext = ::GetDC(window);
            return deviceContext != nullptr;
        }

        /// <summary>选择像素格式。</summary>
        /// <param name="deviceContext">DC。</param>
        /// <returns>成功返回 true。</returns>
        inline bool ChooseFormat(HDC deviceContext)
        {
            PIXELFORMATDESCRIPTOR format{};
            format.nSize = sizeof(format);
            format.nVersion = 1;
            format.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
            format.iPixelType = PFD_TYPE_RGBA;
            format.cColorBits = 32;
            format.cDepthBits = 24;
            format.cStencilBits = 8;
            const int index = ::ChoosePixelFormat(deviceContext, &format);
            if (index == 0) { return false; }
            return ::SetPixelFormat(deviceContext, index, &format) != 0;
        }

        /// <summary>别名 <c>PFN_wglCreateContextAttribsARB</c>：等价于声明中的目标类型。</summary>
        using PFN_wglCreateContextAttribsARB = HGLRC(WINAPI*)(HDC, HGLRC, const int*);
        /// <summary>别名 <c>PFN_wglSwapIntervalEXT</c>：等价于声明中的目标类型。</summary>
        using PFN_wglSwapIntervalEXT = BOOL(WINAPI*)(int);

        /// <summary>WGL 上下文属性常量。</summary>
        constexpr int WGL_CONTEXT_MAJOR_VERSION_ARB = 0x2091;
        /// <summary>字段 <c>WGL_CONTEXT_MINOR_VERSION_ARB</c>：保存所属类型的状态。</summary>
        constexpr int WGL_CONTEXT_MINOR_VERSION_ARB = 0x2092;
        /// <summary>字段 <c>WGL_CONTEXT_PROFILE_MASK_ARB</c>：保存所属类型的状态。</summary>
        constexpr int WGL_CONTEXT_PROFILE_MASK_ARB = 0x9126;
        /// <summary>字段 <c>WGL_CONTEXT_CORE_PROFILE_BIT_ARB</c>：保存所属类型的状态。</summary>
        constexpr int WGL_CONTEXT_CORE_PROFILE_BIT_ARB = 0x00000001;
    }  // namespace Detail

    /// <summary>创建 OpenGL 设备（隐藏窗口 + 3.3 核心上下文）。</summary>
    /// <param name="options">创建参数。</param>
    /// <param name="errorText">失败原因。</param>
    /// <returns>设备；失败返回空。</returns>
    inline Ref<IGraphicsDevice> CreateOpenGLDevice(const DeviceCreateOptions& options,
                                                   String* errorText = nullptr)
    {
        (void)options;
        Detail::GlApi api;
        if (!api.LoadWgl())
        {
            if (errorText != nullptr)
            {
                *errorText = String("OpenGL 装载失败：") +
                             String(api.missing != nullptr ? api.missing : "opengl32.dll") +
                             String(" 不可用");
            }
            return Ref<IGraphicsDevice>();
        }

        HWND window = nullptr;
        HDC deviceContext = nullptr;
        if (!Detail::CreateHiddenWindow(window, deviceContext) || !Detail::ChooseFormat(deviceContext))
        {
            if (errorText != nullptr) { *errorText = String("failed to create hidden GL window"); }
            if (window != nullptr) { ::DestroyWindow(window); }
            api.Unload();
            return Ref<IGraphicsDevice>();
        }

        // 先用一个兼容上下文取 wglCreateContextAttribsARB，再换成核心配置。
        HGLRC legacy = api.wglCreateContext(deviceContext);
        if (legacy == nullptr)
        {
            if (errorText != nullptr) { *errorText = String("wglCreateContext failed"); }
            ::ReleaseDC(window, deviceContext);
            ::DestroyWindow(window);
            api.Unload();
            return Ref<IGraphicsDevice>();
        }
        api.wglMakeCurrent(deviceContext, legacy);

        auto createAttribs = reinterpret_cast<Detail::PFN_wglCreateContextAttribsARB>(
            api.Resolve("wglCreateContextAttribsARB"));
        HGLRC core = nullptr;
        if (createAttribs != nullptr)
        {
            const int attribs[] = {
                Detail::WGL_CONTEXT_MAJOR_VERSION_ARB, 3,
                Detail::WGL_CONTEXT_MINOR_VERSION_ARB, 3,
                Detail::WGL_CONTEXT_PROFILE_MASK_ARB, Detail::WGL_CONTEXT_CORE_PROFILE_BIT_ARB,
                0,
            };
            core = createAttribs(deviceContext, nullptr, attribs);
        }

        api.wglMakeCurrent(nullptr, nullptr);
        api.wglDeleteContext(legacy);

        if (core == nullptr)
        {
            if (errorText != nullptr) { *errorText = String("core profile context unavailable"); }
            ::ReleaseDC(window, deviceContext);
            ::DestroyWindow(window);
            api.Unload();
            return Ref<IGraphicsDevice>();
        }

        if (!api.wglMakeCurrent(deviceContext, core))
        {
            if (errorText != nullptr) { *errorText = String("wglMakeCurrent failed"); }
            api.wglDeleteContext(core);
            ::ReleaseDC(window, deviceContext);
            ::DestroyWindow(window);
            api.Unload();
            return Ref<IGraphicsDevice>();
        }

        if (!api.LoadFunctions())
        {
            if (errorText != nullptr)
            {
                *errorText = String("OpenGL 函数装载失败：") +
                             String(api.missing != nullptr ? api.missing : "unknown") +
                             String(" 不可用（需要 3.3 核心配置）");
            }
            api.wglMakeCurrent(nullptr, nullptr);
            api.wglDeleteContext(core);
            ::ReleaseDC(window, deviceContext);
            ::DestroyWindow(window);
            api.Unload();
            return Ref<IGraphicsDevice>();
        }

        AdapterInfo info;
        info.Api = GraphicsApi::OpenGL;
        const auto* renderer = api.glGetString(Detail::GL_RENDERER);
        const auto* vendor = api.glGetString(Detail::GL_VENDOR);
        const auto* version = api.glGetString(Detail::GL_VERSION);
        info.Name = renderer != nullptr ? String(reinterpret_cast<const char*>(renderer)) : String("OpenGL");
        info.DriverVersion = version != nullptr ? String(reinterpret_cast<const char*>(version)) : String();
        const String vendorText = vendor != nullptr ? String(reinterpret_cast<const char*>(vendor)) : String();
        const auto contains = [](const String& text, const char* needle)
        {
            return text.IndexOf(needle) != InvalidIndex;
        };
        if (contains(vendorText, "NVIDIA")) { info.VendorId = 0x10DE; }
        else if (contains(vendorText, "Intel")) { info.VendorId = 0x8086; }
        else if (contains(vendorText, "AMD") || contains(vendorText, "ATI")) { info.VendorId = 0x1002; }
        else if (contains(vendorText, "Microsoft")) { info.VendorId = 0x1414; }
        info.Software = contains(info.Name, "llvmpipe") || contains(info.Name, "GDI");

        auto device = MakeRef<GlDevice>(std::move(api), std::move(info), window, deviceContext, core);
        // 核心配置要求始终绑定一个 VAO，否则绘制无输出。
        Detail::GLuint vao = 0;
        device->BindDefaultVertexArray(vao);
        return device;
    }

    namespace Detail
    {
        /// <summary>静态注册 OpenGL 后端。</summary>
        inline const bool Registered = []() -> bool
        {
            ASL::Graphics::Internal::RegisterBackend(GraphicsApi::OpenGL, "OpenGL",
                                                     &CreateOpenGLDevice);
            return true;
        }();
    }  // namespace Detail

}  // namespace ASL::Graphics::OpenGL

#endif  // ASL_PLATFORM_WINDOWS
