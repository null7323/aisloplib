#pragma once

// ============================================================================
//  ASL/Graphics/Direct3D9/D3D9Backend.h
//  Direct3D 9 后端（着色器模型 3.0）
//
//  为什么还要 D3D9
//  --------------------------------------------------------------------------
//  1. 覆盖面：XP 至今所有 Windows 都有 d3d9.dll，虚拟机 / 远程桌面 /
//     老旧工控机 / 只装了基本显示驱动的环境里，D3D11 可能只能拿到 WARP 甚至
//     创建失败，而 D3D9 往往还能跑硬件光栅化。
//  2. 成本：D3D9 不需要命令队列 / 描述符堆 / 同步栅栏，设备与资源模型简单，
//     对"只要把 UI 画出来"的场景是更小的依赖面。
//  3. 校验：同一套 UI 在四个后端下逐像素一致，是对 UI 渲染器抽象是否真的
//     "后端中立"最硬的检验——SM3 没有 cbuffer / SV_ 语义 / 分离采样器，
//     任何隐藏的后端假设都会在这里暴露。
//
//  与 D3D11 / D3D12 的结构性差异（都在本文件里显式处理）
//  --------------------------------------------------------------------------
//  * **没有管线状态对象**：D3D9 是全局状态机。IPipeline 在这里退化成
//    "顶点声明 + 着色器 + 一组待应用的 RenderState"，由 SetPipeline 时写入。
//  * **没有常量缓冲**：常量直接绑到 c0 起的寄存器（SetXShaderConstantF）。
//    IBuffer 的 Constant 类型在这里只是 CPU 侧影子缓冲，绘制时才上传。
//  * **没有纹理/采样器分离**：SM3 里 sampler2D 自带采样状态，采样器状态由
//    SetSamplerState 设在 stage 上，作用于该 stage 绑定的纹理。
//  * **没有自定义顶点语义**：D3DDECLUSAGE 是封闭枚举，所以 UiRenderer 用的
//    PARAMS / EXTRA 固定映射到 TEXCOORD1 / TEXCOORD2（见 MapSemantic），
//    配套的 SM3 着色器也按这个别名书写。若布局里另有 TEXCOORD1/2 会冲突，
//    创建管线时直接抛异常而不是静默画错。
//  * **渲染目标必须是纹理的 surface**：BeginRenderPass 拿 level-0 surface
//    绑定；回读走 GetRenderTargetData → SYSTEM 内存 surface → LockRect。
//  * **池**：着色器资源用 D3DPOOL_MANAGED（可直接 Lock 上传），渲染目标与
//    动态缓冲用 D3DPOOL_DEFAULT。也正因为 MANAGED 池，这里**只支持经典
//    IDirect3D9**：D3D9Ex 取消了托管池，用它反而要引入一套额外的中转上传。
//  * **FPU**：创建设备必须带 D3DCREATE_FPU_PRESERVE。D3D9 默认会把 FPU 精度
//    降到单精度，那会破坏宿主进程里所有 double 运算——这不是可选项。
//
//  像素格式
//  --------------------------------------------------------------------------
//  D3D9 没有 RGBA8，最接近的是 D3DFMT_A8R8G8B8：内存里是 B,G,R,A 四个字节。
//  回读时按此重排成 RGBA，因此外部看到的像素数组与 D3D11 / D3D12 / OpenGL
//  完全同构（测试里就是这么逐像素比的）。
// ============================================================================

#if defined(_WIN32)

#include "../Com/ComPtr.h"
#include "../GraphicsDevice.h"
#include "../../Core/Types.h"
#include "../../String.h"
#include "../../Runtime/Exceptions.h"

#include <cstring>
#include <utility>
#include <vector>

#ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
    #define NOMINMAX
#endif

#include <windows.h>
#include "../../Internal/WindowsAnsiMapping.h"

// 本库的宏卫生层会撤掉 interface / EXTERN_C / FAR / CONST / VOID 等 SDK 宏。
// 如果本头不是 TU 里第一个接触 SDK 的头（例如用户先包含了 ASL/ASL.h），
// 清理动作已经执行过，这里必须补回来，否则 d3d9.h / d3dcompiler.h 展开就
// 语法错误。本文件末尾的 StripWindowsMacros 会再清理一次。
#if !defined(interface)
    #define interface struct
#endif
#if !defined(EXTERN_C)
    #define EXTERN_C extern "C"
#endif
#if !defined(FAR)
    #define FAR
#endif
#if !defined(CONST)
    #define CONST const
#endif
#if !defined(VOID)
    #define VOID void
#endif
#if !defined(TRUE)
    #define TRUE 1
#endif
#if !defined(FALSE)
    #define FALSE 0
#endif

#include <d3d9.h>
#include <d3dcompiler.h>

#include "../../OSLibrary/Windows/Internal/StripWindowsMacros.h"

namespace ASL::Graphics::Direct3D9
{
    // ========================================================================
    //  内部工具
    // ========================================================================

    namespace Detail
    {
        /// <summary>
        /// COM 智能指针（共用实现见 <c>Graphics/Com/ComPtr.h</c>）。
        /// </summary>
        /// <typeparam name="T">COM 接口类型。</typeparam>
        template <typename T>
        using ComPtr = ASL::Graphics::Com::ComPtr<T>;

        /// <summary>十六进制文本（实现在 Graphics/Com/ComPtr.h）。</summary>
        using ASL::Graphics::Com::Hex;

        /// <summary>HRESULT 检查（实现在 Graphics/Com/ComPtr.h）。</summary>
        using ASL::Graphics::Com::ThrowIfFailed;

        /// <summary>D3D9 纹理格式映射。</summary>
        /// <param name="format">中立格式。</param>
        /// <returns>D3D9 格式；不支持返回 D3DFMT_UNKNOWN。</returns>
        inline D3DFORMAT ToD3DFormat(Format format) noexcept
        {
            switch (format)
            {
            // D3D9 没有 RGBA8：A8R8G8B8 就是 32 位带 alpha 的颜色格式，
            // 只是内存字节序为 B,G,R,A（回读时重排）。
            case Format::Rgba8Unorm:
            case Format::Rgba8UnormSrgb:
            case Format::Bgra8Unorm:      return D3DFMT_A8R8G8B8;
            case Format::R8Unorm:         return D3DFMT_L8;
            case Format::Rg8Unorm:        return D3DFMT_A8L8;
            case Format::R16Float:        return D3DFMT_R16F;
            case Format::Rgba16Float:     return D3DFMT_A16B16G16R16F;
            case Format::R32Float:        return D3DFMT_R32F;
            case Format::Rg32Float:       return D3DFMT_G32R32F;
            case Format::Rgb32Float:      return D3DFMT_UNKNOWN;   // D3D9 无三通道浮点
            case Format::Rgba32Float:     return D3DFMT_A32B32G32R32F;
            case Format::R32Uint:         return D3DFMT_UNKNOWN;   // 无无符号整型纹理
            case Format::Depth24Stencil8: return D3DFMT_D24S8;
            case Format::Depth32Float:    return D3DFMT_D32F_LOCKABLE;
            case Format::Unknown:
            default:                      return D3DFMT_UNKNOWN;
            }
        }

        /// <summary>D3D9 顶点元素类型映射。</summary>
        /// <param name="format">中立格式。</param>
        /// <returns>声明类型；不支持返回 D3DDECLTYPE_UNUSED。</returns>
        inline D3DDECLTYPE ToDeclType(Format format) noexcept
        {
            switch (format)
            {
            case Format::R32Float:    return D3DDECLTYPE_FLOAT1;
            case Format::Rg32Float:   return D3DDECLTYPE_FLOAT2;
            case Format::Rgb32Float:  return D3DDECLTYPE_FLOAT3;
            case Format::Rgba32Float: return D3DDECLTYPE_FLOAT4;
            case Format::Rgba8Unorm:
            case Format::Bgra8Unorm:  return D3DDECLTYPE_UBYTE4N;
            case Format::R16Float:    return D3DDECLTYPE_FLOAT16_2;
            default:                  return D3DDECLTYPE_UNUSED;
            }
        }

        /// <summary>不区分大小写的字符串相等（语义名比较）。</summary>
        /// <param name="left">左。</param>
        /// <param name="right">右。</param>
        /// <returns>相等返回 true。</returns>
        inline bool EqualsIgnoreCase(const char* left, const char* right) noexcept
        {
            if (left == nullptr || right == nullptr) { return false; }
            while (*left != '\0' && *right != '\0')
            {
                char a = *left;
                char b = *right;
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
                ++left;
                ++right;
            }
            return *left == '\0' && *right == '\0';
        }

        /// <summary>把中立语义名映射到 D3DDECLUSAGE。</summary>
        /// <remarks>
        /// D3D9 的用途枚举是封闭的，没有 D3D11 那样的自定义语义字符串。
        /// UiRenderer 使用的 PARAMS / EXTRA 在这里固定借 TEXCOORD1 / TEXCOORD2，
        /// 配套的 SM3 着色器（UiRenderer 的 kHlslSm3Vertex）按同一别名声明。
        /// </remarks>
        /// <param name="semantic">语义名。</param>
        /// <param name="index">语义索引。</param>
        /// <param name="usage">输出：用途。</param>
        /// <param name="usageIndex">输出：用途索引。</param>
        /// <returns>支持返回 true。</returns>
        inline bool MapSemantic(const char* semantic, UInt32 index,
                                D3DDECLUSAGE& usage, BYTE& usageIndex) noexcept
        {
            if (semantic == nullptr) { return false; }

            struct Entry
            {
                const char* Name;
                D3DDECLUSAGE Usage;
            };
            static const Entry table[] = {
                {"POSITION",     D3DDECLUSAGE_POSITION},
                {"NORMAL",       D3DDECLUSAGE_NORMAL},
                {"TANGENT",      D3DDECLUSAGE_TANGENT},
                {"BINORMAL",     D3DDECLUSAGE_BINORMAL},
                {"COLOR",        D3DDECLUSAGE_COLOR},
                {"TEXCOORD",     D3DDECLUSAGE_TEXCOORD},
                {"BLENDINDICES", D3DDECLUSAGE_BLENDINDICES},
                {"BLENDWEIGHT",  D3DDECLUSAGE_BLENDWEIGHT},
            };
            for (const Entry& entry : table)
            {
                if (EqualsIgnoreCase(semantic, entry.Name))
                {
                    usage = entry.Usage;
                    usageIndex = static_cast<BYTE>(index);
                    return true;
                }
            }

            // D3D9 没有自定义语义：UI 渲染器的两个私有语义固定别名到备用 TEXCOORD。
            if (EqualsIgnoreCase(semantic, "PARAMS"))
            {
                usage = D3DDECLUSAGE_TEXCOORD;
                usageIndex = 1;
                return true;
            }
            if (EqualsIgnoreCase(semantic, "EXTRA"))
            {
                usage = D3DDECLUSAGE_TEXCOORD;
                usageIndex = 2;
                return true;
            }
            return false;
        }

        /// <summary>采样数映射到 D3D9 的多重采样类型。</summary>
        /// <param name="samples">采样数。</param>
        /// <returns>类型；不支持返回 D3DMULTISAMPLE_NONE。</returns>
        inline D3DMULTISAMPLE_TYPE ToMultisampleType(UInt32 samples) noexcept
        {
            switch (samples)
            {
            case 2:  return D3DMULTISAMPLE_2_SAMPLES;
            case 4:  return D3DMULTISAMPLE_4_SAMPLES;
            case 8:  return D3DMULTISAMPLE_8_SAMPLES;
            case 16: return D3DMULTISAMPLE_16_SAMPLES;
            default: return D3DMULTISAMPLE_NONE;
            }
        }

        /// <summary>D3DCOLOR 打包（0xAARRGGBB）。</summary>
        /// <param name="color">颜色。</param>
        /// <returns>D3DCOLOR。</returns>
        inline D3DCOLOR ToD3DColor(const Color& color) noexcept
        {
            const auto toByte = [](Float32 value) noexcept -> UInt32
            {
                const Float32 clamped = value <= 0.0f ? 0.0f : (value >= 1.0f ? 1.0f : value);
                return static_cast<UInt32>(clamped * 255.0f + 0.5f);
            };
            return D3DCOLOR_ARGB(toByte(color.A), toByte(color.R), toByte(color.G), toByte(color.B));
        }

        /// <summary>D3D9 设备工厂的隐藏窗口类名。</summary>
        inline const char* HiddenWindowClass() noexcept { return "ASL_D3D9_Headless"; }

        /// <summary>隐藏窗口的窗口过程（什么都不做）。</summary>
        /// <param name="window">窗口。</param>
        /// <param name="message">消息。</param>
        /// <param name="wparam">参数。</param>
        /// <param name="lparam">参数。</param>
        /// <returns>默认处理结果。</returns>
        inline LRESULT CALLBACK HiddenWindowProc(HWND window, UINT message,
                                                 WPARAM wparam, LPARAM lparam)
        {
            return ::DefWindowProcA(window, message, wparam, lparam);
        }
    }  // namespace Detail

    // ========================================================================
    //  前置声明
    // ========================================================================

    class D3D9Device;
    class D3D9Buffer;
    class D3D9Texture;
    class D3D9Shader;
    class D3D9Pipeline;
    class D3D9CommandList;
    class D3D9SwapChain;

    // ========================================================================
    //  缓冲区
    // ========================================================================

    /// <summary>
    /// D3D9 缓冲区。
    /// </summary>
    /// <remarks>
    /// 常量缓冲在 D3D9 里没有对应的 GPU 对象：这里只保留一份 CPU 影子副本，
    /// 由命令列表在绘制前用 SetXShaderConstantF 上传。
    /// </remarks>
    class D3D9Buffer final : public IBuffer
    {
    public:
        /// <summary>构造顶点/索引缓冲。</summary>
        /// <param name="desc">描述。</param>
        /// <param name="vertexBuffer">顶点缓冲（可为空）。</param>
        /// <param name="indexBuffer">索引缓冲（可为空）。</param>
        D3D9Buffer(BufferDesc desc, Detail::ComPtr<IDirect3DVertexBuffer9> vertexBuffer,
                   Detail::ComPtr<IDirect3DIndexBuffer9> indexBuffer) noexcept
            : desc(desc)
            , vertexBuffer(std::move(vertexBuffer))
            , indexBuffer(std::move(indexBuffer))
        {}

        /// <summary>构造常量缓冲（无 GPU 对象）。</summary>
        /// <param name="desc">描述。</param>
        explicit D3D9Buffer(BufferDesc desc)
            : desc(desc)
            , shadow(desc.Size, 0)
        {}

        /// <summary>描述。</summary>
        /// <returns>描述。</returns>
        [[nodiscard]] const BufferDesc& Desc() const noexcept override { return desc; }

        /// <summary>更新内容。</summary>
        /// <param name="data">源数据。</param>
        /// <param name="size">字节数。</param>
        /// <param name="offset">目标偏移。</param>
        /// <returns>成功返回 true。</returns>
        bool Update(const void* data, SizeType size, SizeType offset = 0) override
        {
            if (data == nullptr || size == 0) { return false; }
            if (offset + size > desc.Size) { return false; }

            if (desc.Kind == BufferKind::Constant)
            {
                std::memcpy(shadow.data() + offset, data, size);
                return true;
            }

            void* mapped = nullptr;
            // 整块覆盖用 DISCARD（避免驱动等待 GPU 读完），部分更新用 NOOVERWRITE。
            const DWORD flags = desc.Dynamic
                                    ? (offset == 0 ? D3DLOCK_DISCARD : D3DLOCK_NOOVERWRITE)
                                    : 0u;
            HRESULT result = E_FAIL;
            if (vertexBuffer || desc.Kind == BufferKind::Vertex)
            {
                if (!vertexBuffer) { return false; }
                result = vertexBuffer->Lock(static_cast<UINT>(offset), static_cast<UINT>(size),
                                           &mapped, flags);
            }
            else
            {
                if (!indexBuffer) { return false; }
                result = indexBuffer->Lock(static_cast<UINT>(offset), static_cast<UINT>(size),
                                           &mapped, flags);
            }
            if (FAILED(result)) { return false; }
            std::memcpy(mapped, data, size);
            if (vertexBuffer) { vertexBuffer->Unlock(); }
            else { indexBuffer->Unlock(); }
            return true;
        }

        /// <summary>顶点缓冲原生指针。</summary>
        /// <returns>指针（可为空）。</returns>
        [[nodiscard]] IDirect3DVertexBuffer9* VertexRaw() const noexcept { return vertexBuffer.Get(); }

        /// <summary>索引缓冲原生指针。</summary>
        /// <returns>指针（可为空）。</returns>
        [[nodiscard]] IDirect3DIndexBuffer9* IndexRaw() const noexcept { return indexBuffer.Get(); }

        /// <summary>常量缓冲的影子数据（仅 Constant 类型有意义）。</summary>
        /// <returns>字节数组。</returns>
        [[nodiscard]] const std::vector<UInt8>& Shadow() const noexcept { return shadow; }

        /// <summary>原生指针（顶点/索引缓冲）。</summary>
        /// <returns>指针。</returns>
        [[nodiscard]] void* NativeHandle() const noexcept override
        {
            return vertexBuffer ? static_cast<void*>(vertexBuffer.Get())
                                : static_cast<void*>(indexBuffer.Get());
        }

    private:
        /// <summary>字段 <c>desc</c>：保存所属类型的状态。</summary>
        BufferDesc desc;
        /// <summary>字段 <c>vertexBuffer</c>：保存所属类型的状态。</summary>
        Detail::ComPtr<IDirect3DVertexBuffer9> vertexBuffer;
        /// <summary>字段 <c>indexBuffer</c>：保存所属类型的状态。</summary>
        Detail::ComPtr<IDirect3DIndexBuffer9> indexBuffer;
        std::vector<UInt8> shadow;   // 仅常量缓冲使用
    };

    // ========================================================================
    //  纹理
    // ========================================================================

    /// <summary>
    /// D3D9 纹理。
    /// </summary>
    /// <remarks>
    /// 三种来源：纹理对象（level 0 surface）、深度模板 surface、交换链后台缓冲
    /// surface。三者统一暴露 <c>Surface()</c>，因为 D3D9 的渲染目标绑定、
    /// 回读与 StretchRect 都只认 IDirect3DSurface9。
    /// </remarks>
    class D3D9Texture final : public ITexture
    {
    public:
        /// <summary>由纹理对象构造（缓存 level-0 surface）。</summary>
        /// <param name="desc">描述。</param>
        /// <param name="texture">纹理。</param>
        /// <param name="surface">level-0 surface。</param>
        /// <param name="nativeFormat">原生格式。</param>
        D3D9Texture(TextureDesc desc, Detail::ComPtr<IDirect3DTexture9> texture,
                    Detail::ComPtr<IDirect3DSurface9> surface, D3DFORMAT nativeFormat) noexcept
            : desc(desc)
            , texture(std::move(texture))
            , surface(std::move(surface))
            , nativeFormat(nativeFormat)
        {}

        /// <summary>由裸 surface 构造（深度的 surface / 交换链后台缓冲）。</summary>
        /// <param name="desc">描述。</param>
        /// <param name="surface">surface。</param>
        /// <param name="nativeFormat">原生格式。</param>
        D3D9Texture(TextureDesc desc, Detail::ComPtr<IDirect3DSurface9> surface,
                    D3DFORMAT nativeFormat) noexcept
            : desc(desc)
            , surface(std::move(surface))
            , nativeFormat(nativeFormat)
        {}

        /// <summary>描述。</summary>
        /// <returns>描述。</returns>
        [[nodiscard]] const TextureDesc& Desc() const noexcept override { return desc; }

        /// <summary>level-0 surface。</summary>
        /// <returns>指针（可能为空）。</returns>
        [[nodiscard]] IDirect3DSurface9* Surface() const noexcept { return surface.Get(); }

        /// <summary>纹理对象（surface-only 时为空）。</summary>
        /// <returns>指针。</returns>
        [[nodiscard]] IDirect3DTexture9* Raw() const noexcept { return texture.Get(); }

        /// <summary>原生格式。</summary>
        /// <returns>D3D9 格式。</returns>
        [[nodiscard]] D3DFORMAT NativeFormat() const noexcept { return nativeFormat; }

        /// <summary>原生指针（优先返回纹理对象）。</summary>
        /// <returns>指针。</returns>
        [[nodiscard]] void* NativeHandle() const noexcept override
        {
            return texture ? static_cast<void*>(texture.Get())
                           : static_cast<void*>(surface.Get());
        }

    private:
        TextureDesc desc;
        Detail::ComPtr<IDirect3DTexture9> texture;
        Detail::ComPtr<IDirect3DSurface9> surface;
        D3DFORMAT nativeFormat = D3DFMT_UNKNOWN;
    };

    // ========================================================================
    //  着色器
    // ========================================================================

    /// <summary>D3D9 着色器（VS 3.0 / PS 3.0）。</summary>
    class D3D9Shader final : public IShader
    {
    public:
        /// <summary>构造顶点着色器。</summary>
        /// <param name="shader">对象。</param>
        D3D9Shader(Detail::ComPtr<IDirect3DVertexShader9> shader) noexcept
            : vertexShader(std::move(shader))
        {}

        /// <summary>构造像素着色器。</summary>
        /// <param name="shader">对象。</param>
        D3D9Shader(Detail::ComPtr<IDirect3DPixelShader9> shader) noexcept
            : pixelShader(std::move(shader))
        {}

        /// <summary>阶段。</summary>
        /// <returns>阶段。</returns>
        [[nodiscard]] ShaderStage Stage() const noexcept override
        {
            return vertexShader ? ShaderStage::Vertex : ShaderStage::Pixel;
        }

        /// <summary>顶点着色器原生指针。</summary>
        /// <returns>指针（像素着色器时为空）。</returns>
        [[nodiscard]] IDirect3DVertexShader9* VertexRaw() const noexcept { return vertexShader.Get(); }

        /// <summary>像素着色器原生指针。</summary>
        /// <returns>指针（顶点着色器时为空）。</returns>
        [[nodiscard]] IDirect3DPixelShader9* PixelRaw() const noexcept { return pixelShader.Get(); }

        /// <summary>原生指针。</summary>
        /// <returns>指针。</returns>
        [[nodiscard]] void* NativeHandle() const noexcept override
        {
            return vertexShader ? static_cast<void*>(vertexShader.Get())
                                : static_cast<void*>(pixelShader.Get());
        }

    private:
        Detail::ComPtr<IDirect3DVertexShader9> vertexShader;
        Detail::ComPtr<IDirect3DPixelShader9> pixelShader;
    };

    // ========================================================================
    //  管线（退化为"顶点声明 + 着色器 + 待应用状态"）
    // ========================================================================

    /// <summary>D3D9 管线。</summary>
    class D3D9Pipeline final : public IPipeline
    {
    public:
        /// <summary>构造。</summary>
        /// <param name="desc">描述（着色器以 IShader* 放入 const void* 字段）。</param>
        /// <param name="device">设备（用于创建顶点声明）。</param>
        D3D9Pipeline(PipelineDesc desc, IDirect3DDevice9* device)
            : desc(std::move(desc))
        {
            BuildVertexDeclaration(device);
        }

        /// <summary>描述。</summary>
        /// <returns>描述。</returns>
        [[nodiscard]] const PipelineDesc& Desc() const noexcept override { return desc; }

        /// <summary>顶点声明。</summary>
        /// <returns>指针（可为空）。</returns>
        [[nodiscard]] IDirect3DVertexDeclaration9* Declaration() const noexcept
        {
            return declaration.Get();
        }

        /// <summary>顶点着色器。</summary>
        /// <returns>指针。</returns>
        [[nodiscard]] IDirect3DVertexShader9* VertexShaderRaw() const noexcept
        {
            return vertexShader.Get();
        }

        /// <summary>像素着色器。</summary>
        /// <returns>指针。</returns>
        [[nodiscard]] IDirect3DPixelShader9* PixelShaderRaw() const noexcept
        {
            return pixelShader.Get();
        }

        /// <summary>把本管线的固定状态写入设备（D3D9 没有 PSO，只能逐个设）。</summary>
        /// <param name="device">设备。</param>
        void ApplyStates(IDirect3DDevice9* device) const noexcept
        {
            // 光照/裁剪等默认值在 D3D9 里是"开"的，用着色器时必须显式关掉。
            device->SetRenderState(D3DRS_LIGHTING, 0);
            device->SetRenderState(D3DRS_ALPHATESTENABLE, 0);
            device->SetRenderState(D3DRS_SRGBWRITEENABLE, 0);
            device->SetRenderState(D3DRS_COLORWRITEENABLE,
                                   D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN |
                                   D3DCOLORWRITEENABLE_BLUE | D3DCOLORWRITEENABLE_ALPHA);

            // 深度
            device->SetRenderState(D3DRS_ZENABLE, desc.DepthTest ? 1u : 0u);
            device->SetRenderState(D3DRS_ZWRITEENABLE, desc.DepthWrite ? 1u : 0u);
            device->SetRenderState(D3DRS_ZFUNC, ToDepthFunc(desc.DepthFunction));

            // 剔除：D3D 默认以顺时针为正面，所以"剔除背面"= 剔除逆时针面。
            DWORD cull = D3DCULL_NONE;
            if (desc.Cull == CullMode::Back) { cull = D3DCULL_CCW; }
            else if (desc.Cull == CullMode::Front) { cull = D3DCULL_CW; }
            device->SetRenderState(D3DRS_CULLMODE, cull);

            // 混合
            if (desc.Blend == BlendMode::Opaque)
            {
                device->SetRenderState(D3DRS_ALPHABLENDENABLE, 0);
            }
            else
            {
                device->SetRenderState(D3DRS_ALPHABLENDENABLE, 1);
                device->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, 0);
                device->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
                switch (desc.Blend)
                {
                case BlendMode::Premultiplied:
                    device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
                    device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
                    break;
                case BlendMode::Additive:
                    device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
                    device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
                    break;
                case BlendMode::AlphaBlend:
                default:
                    device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
                    device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
                    break;
                }
            }
        }

        /// <summary>把着色器与顶点声明绑定到设备。</summary>
        /// <param name="device">设备。</param>
        void Bind(IDirect3DDevice9* device) const noexcept
        {
            device->SetVertexDeclaration(declaration.Get());
            device->SetVertexShader(vertexShader.Get());
            device->SetPixelShader(pixelShader.Get());
        }

    private:
        /// <summary>深度比较函数映射。</summary>
        /// <param name="function">中立函数。</param>
        /// <returns>D3DCMPFUNC。</returns>
        static DWORD ToDepthFunc(CompareFunction function) noexcept
        {
            switch (function)
            {
            case CompareFunction::Never:          return D3DCMP_NEVER;
            case CompareFunction::Less:           return D3DCMP_LESS;
            case CompareFunction::Equal:          return D3DCMP_EQUAL;
            case CompareFunction::LessOrEqual:    return D3DCMP_LESSEQUAL;
            case CompareFunction::Greater:        return D3DCMP_GREATER;
            case CompareFunction::NotEqual:       return D3DCMP_NOTEQUAL;
            case CompareFunction::GreaterOrEqual: return D3DCMP_GREATEREQUAL;
            case CompareFunction::Always:
            default:                              return D3DCMP_ALWAYS;
            }
        }

        /// <summary>按输入布局创建顶点声明，并接管两个着色器的引用。</summary>
        /// <param name="device">设备。</param>
        void BuildVertexDeclaration(IDirect3DDevice9* device)
        {
            if (device == nullptr) { return; }

            std::vector<D3DVERTEXELEMENT9> elements;
            elements.reserve(desc.Layout.size() + 1);

            for (const InputElement& element : desc.Layout)
            {
                D3DDECLUSAGE usage = D3DDECLUSAGE_POSITION;
                BYTE usageIndex = 0;
                if (!Detail::MapSemantic(element.Semantic, element.SemanticIndex,
                                         usage, usageIndex))
                {
                    // 静默映射成别的语义会让画面错得毫无线索，直接拒绝。
                    String message("D3D9: 不支持的顶点语义 \"");
                    message += String(element.Semantic != nullptr ? element.Semantic : "(null)");
                    message += String("\"（D3D9 的 D3DDECLUSAGE 是封闭枚举）");
                    Runtime::ThrowHelper::Throw<GraphicsException>(std::move(message));
                }

                D3DVERTEXELEMENT9 native{};
                native.Stream = static_cast<WORD>(element.Slot);
                native.Offset = static_cast<WORD>(element.Offset);
                native.Type = Detail::ToDeclType(element.ElementFormat);
                native.Method = D3DDECLMETHOD_DEFAULT;
                native.Usage = static_cast<BYTE>(usage);
                native.UsageIndex = usageIndex;
                if (native.Type == D3DDECLTYPE_UNUSED)
                {
                    String message("D3D9: 顶点元素不支持该格式（格式编号 ");
                    message += AdapterInfo::Decimal(static_cast<UInt64>(element.ElementFormat));
                    message += String("）");
                    Runtime::ThrowHelper::Throw<GraphicsException>(std::move(message));
                }

                // 同一 (usage, usageIndex) 出现两次会让声明无效（PARAMS/EXTRA 别名
                // 与真实 TEXCOORD1/2 同时存在时就会撞），这里提前指出。
                for (const D3DVERTEXELEMENT9& existing : elements)
                {
                    if (existing.Usage == native.Usage && existing.UsageIndex == native.UsageIndex &&
                        existing.Stream == native.Stream)
                    {
                        String message("D3D9: 顶点语义冲突——\"");
                        message += String(element.Semantic != nullptr ? element.Semantic : "(null)");
                        message += String("\" 与前面的元素落到同一个 D3DDECLUSAGE 槽位");
                        Runtime::ThrowHelper::Throw<GraphicsException>(std::move(message));
                    }
                }
                elements.push_back(native);
            }

            D3DVERTEXELEMENT9 end = D3DDECL_END();
            elements.push_back(end);

            Detail::ThrowIfFailed(
                device->CreateVertexDeclaration(elements.data(), declaration.GetAddressOf()),
                "IDirect3DDevice9::CreateVertexDeclaration");

            // PipelineDesc 的这两个字段装的是 IShader*（与 D3D11 后端同一约定），
            // 不是原生 COM 指针——必须经 NativeHandle 取，且要自己 AddRef：
            // 调用方的 IShader 完全可能先于管线释放。
            if (desc.VertexShader != nullptr)
            {
                auto* shader = static_cast<D3D9Shader*>(const_cast<void*>(desc.VertexShader));
                IDirect3DVertexShader9* native = shader->VertexRaw();
                if (native == nullptr)
                {
                    Runtime::ThrowHelper::Throw<GraphicsException>(String("D3D9: 管线需要顶点着色器，但传入的是像素着色器"));
                }
                native->AddRef();
                vertexShader.Attach(native);
            }
            if (desc.PixelShader != nullptr)
            {
                auto* shader = static_cast<D3D9Shader*>(const_cast<void*>(desc.PixelShader));
                IDirect3DPixelShader9* native = shader->PixelRaw();
                if (native == nullptr)
                {
                    Runtime::ThrowHelper::Throw<GraphicsException>(String("D3D9: 管线需要像素着色器，但传入的是顶点着色器"));
                }
                native->AddRef();
                pixelShader.Attach(native);
            }
        }

        PipelineDesc desc;
        Detail::ComPtr<IDirect3DVertexDeclaration9> declaration;
        Detail::ComPtr<IDirect3DVertexShader9> vertexShader;
        Detail::ComPtr<IDirect3DPixelShader9> pixelShader;
    };

    // ========================================================================
    //  命令列表（立即模式）
    // ========================================================================

    /// <summary>D3D9 命令列表：所有调用立即作用到设备（D3D9 没有延迟录制）。</summary>
    class D3D9CommandList final : public ICommandList
    {
    public:
        /// <summary>构造。</summary>
        /// <param name="device">原生设备（本对象持有引用）。</param>
        explicit D3D9CommandList(Detail::ComPtr<IDirect3DDevice9> device) noexcept
            : device(std::move(device))
        {}

        /// <summary>开始渲染通道。</summary>
        /// <param name="desc">通道参数。</param>
        void BeginRenderPass(const RenderPassDesc& desc) override
        {
            if (!device) { return; }

            auto* color = desc.ColorTarget != nullptr
                              ? static_cast<D3D9Texture*>(const_cast<ITexture*>(
                                    static_cast<const ITexture*>(desc.ColorTarget)))
                              : nullptr;
            auto* depth = desc.DepthTarget != nullptr
                              ? static_cast<D3D9Texture*>(const_cast<ITexture*>(
                                    static_cast<const ITexture*>(desc.DepthTarget)))
                              : nullptr;

            if (!inScene)
            {
                device->BeginScene();
                inScene = true;
            }

            if (color != nullptr)
            {
                device->SetRenderTarget(0, color->Surface());
                currentWidth = color->Desc().Width;
                currentHeight = color->Desc().Height;
            }
            if (depth != nullptr)
            {
                device->SetDepthStencilSurface(depth->Surface());
                if (currentWidth == 0) { currentWidth = depth->Desc().Width; }
                if (currentHeight == 0) { currentHeight = depth->Desc().Height; }
            }

            if (desc.ClearColorTarget && color != nullptr)
            {
                device->Clear(0, nullptr, D3DCLEAR_TARGET,
                              Detail::ToD3DColor(desc.ClearColor), desc.DepthValue, 0);
            }
            if (desc.ClearDepth && depth != nullptr)
            {
                device->Clear(0, nullptr, D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL,
                              Detail::ToD3DColor(desc.ClearColor), desc.DepthValue, 0);
            }

            if (currentWidth > 0 && currentHeight > 0)
            {
                D3DVIEWPORT9 viewport{};
                viewport.X = 0;
                viewport.Y = 0;
                viewport.Width = currentWidth;
                viewport.Height = currentHeight;
                viewport.MinZ = 0.0f;
                viewport.MaxZ = 1.0f;
                device->SetViewport(&viewport);
            }
        }

        /// <summary>结束渲染通道。</summary>
        void EndRenderPass() override
        {
            if (!device) { return; }
            // 视口/裁剪是设备全局状态，缩到最小避免影响宿主的其它绘制。
            RECT empty{0, 0, 0, 0};
            device->SetScissorRect(&empty);
            device->SetRenderState(D3DRS_SCISSORTESTENABLE, 0);
            if (inScene)
            {
                device->EndScene();
                inScene = false;
            }
        }

        /// <summary>绑定管线。</summary>
        /// <param name="pipeline">管线。</param>
        void SetPipeline(IPipeline* pipeline) override
        {
            if (!device) { return; }
            currentPipeline = pipeline != nullptr
                                  ? static_cast<D3D9Pipeline*>(pipeline)
                                  : nullptr;
            if (currentPipeline == nullptr) { return; }

            currentPipeline->Bind(device.Get());
            currentPipeline->ApplyStates(device.Get());
            vertexStride = currentPipeline->Desc().VertexStride;
        }

        /// <summary>设置视口。</summary>
        /// <param name="viewport">视口。</param>
        void SetViewport(const Viewport& viewport) override
        {
            if (!device) { return; }
            D3DVIEWPORT9 native{};
            native.X = static_cast<DWORD>(viewport.X < 0.0f ? 0.0f : viewport.X);
            native.Y = static_cast<DWORD>(viewport.Y < 0.0f ? 0.0f : viewport.Y);
            native.Width = static_cast<DWORD>(viewport.Width < 0.0f ? 0.0f : viewport.Width);
            native.Height = static_cast<DWORD>(viewport.Height < 0.0f ? 0.0f : viewport.Height);
            native.MinZ = viewport.MinDepth;
            native.MaxZ = viewport.MaxDepth;
            device->SetViewport(&native);
        }

        /// <summary>设置裁剪矩形。</summary>
        /// <param name="rect">矩形。</param>
        void SetScissor(const RectI& rect) override
        {
            if (!device) { return; }
            RECT native{};
            native.left = rect.X;
            native.top = rect.Y;
            native.right = rect.X + rect.Width;
            native.bottom = rect.Y + rect.Height;
            device->SetScissorRect(&native);
            device->SetRenderState(D3DRS_SCISSORTESTENABLE, 1);
        }

        /// <summary>绑定顶点缓冲。</summary>
        /// <param name="buffer">缓冲。</param>
        /// <param name="offset">偏移。</param>
        void SetVertexBuffer(IBuffer* buffer, UInt32 offset = 0) override
        {
            if (!device) { return; }
            currentVertexBuffer = buffer != nullptr ? static_cast<D3D9Buffer*>(buffer) : nullptr;
            if (currentVertexBuffer == nullptr)
            {
                device->SetStreamSource(0, nullptr, 0, 0);
                return;
            }
            device->SetStreamSource(0, currentVertexBuffer->VertexRaw(),
                                    static_cast<UINT>(offset), vertexStride);
        }

        /// <summary>绑定索引缓冲。</summary>
        /// <param name="buffer">缓冲。</param>
        /// <param name="format">格式。</param>
        void SetIndexBuffer(IBuffer* buffer, IndexFormat format) override
        {
            (void)format;   // D3D9 的索引格式在创建缓冲时就固定了
            if (!device) { return; }
            currentIndexBuffer = buffer != nullptr ? static_cast<D3D9Buffer*>(buffer) : nullptr;
            device->SetIndices(currentIndexBuffer != nullptr ? currentIndexBuffer->IndexRaw()
                                                             : nullptr);
        }

        /// <summary>记录常量缓冲（绘制时上传到寄存器）。</summary>
        /// <param name="stage">阶段。</param>
        /// <param name="slot">槽位。</param>
        /// <param name="buffer">缓冲。</param>
        void SetConstantBuffer(ShaderStage stage, UInt32 slot, IBuffer* buffer) override
        {
            if (slot != 0) { return; }   // D3D9 只有一个常量寄存器组
            auto* constant = buffer != nullptr ? static_cast<D3D9Buffer*>(buffer) : nullptr;
            if (stage == ShaderStage::Pixel) { pixelConstants = constant; }
            else { vertexConstants = constant; }
        }

        /// <summary>绑定纹理。</summary>
        /// <param name="stage">阶段。</param>
        /// <param name="slot">槽位。</param>
        /// <param name="texture">纹理。</param>
        void SetTexture(ShaderStage stage, UInt32 slot, ITexture* texture) override
        {
            if (!device) { return; }
            // D3D9 的顶点纹理槽从 D3DVERTEXTEXTURESAMPLER0 开始；UI 只用到像素阶段。
            if (stage != ShaderStage::Pixel) { return; }
            auto* native = texture != nullptr ? static_cast<D3D9Texture*>(texture) : nullptr;
            device->SetTexture(slot, native != nullptr ? native->Raw() : nullptr);
        }

        /// <summary>设置采样器状态。</summary>
        /// <param name="stage">阶段。</param>
        /// <param name="slot">槽位。</param>
        /// <param name="sampler">描述。</param>
        void SetSampler(ShaderStage stage, UInt32 slot, const SamplerDesc& sampler) override
        {
            if (!device) { return; }
            if (stage != ShaderStage::Pixel) { return; }
            const DWORD filter = sampler.Linear ? D3DTEXF_LINEAR : D3DTEXF_POINT;
            device->SetSamplerState(slot, D3DSAMP_MINFILTER, filter);
            device->SetSamplerState(slot, D3DSAMP_MAGFILTER, filter);
            device->SetSamplerState(slot, D3DSAMP_MIPFILTER,
                                    sampler.Linear ? D3DTEXF_LINEAR : D3DTEXF_NONE);
            device->SetSamplerState(slot, D3DSAMP_ADDRESSU,
                                    sampler.RepeatU ? D3DTADDRESS_WRAP : D3DTADDRESS_CLAMP);
            device->SetSamplerState(slot, D3DSAMP_ADDRESSV,
                                    sampler.RepeatV ? D3DTADDRESS_WRAP : D3DTADDRESS_CLAMP);
            device->SetSamplerState(slot, D3DSAMP_ADDRESSW, D3DTADDRESS_CLAMP);
        }

        /// <summary>绘制。</summary>
        /// <param name="vertexCount">顶点数。</param>
        /// <param name="firstVertex">起始顶点。</param>
        void Draw(UInt32 vertexCount, UInt32 firstVertex = 0) override
        {
            if (!device || currentPipeline == nullptr) { return; }
            UploadConstants();
            const UInt32 primitiveCount = PrimitiveCount(vertexCount);
            if (primitiveCount == 0) { return; }
            device->DrawPrimitive(ToNativeTopology(currentPipeline->Desc().PrimitiveTopology),
                                  static_cast<UINT>(firstVertex), static_cast<UINT>(primitiveCount));
        }

        /// <summary>索引绘制。</summary>
        /// <param name="indexCount">索引数。</param>
        /// <param name="firstIndex">起始索引。</param>
        /// <param name="baseVertex">基顶点。</param>
        void DrawIndexed(UInt32 indexCount, UInt32 firstIndex = 0,
                         Int32 baseVertex = 0) override
        {
            if (!device || currentPipeline == nullptr || currentIndexBuffer == nullptr) { return; }
            UploadConstants();

            const UInt32 primitiveCount = PrimitiveCount(indexCount);
            if (primitiveCount == 0) { return; }

            // D3D9 的 DrawIndexedPrimitive 要求给出"顶点缓冲里参与索引的顶点数"，
            // 且 MinVertexIndex + NumVertices 不能超出缓冲容量。这里用整个缓冲的
            // 顶点数（容量已知），既安全又不需要逐次统计。
            UInt32 vertexCountInBuffer = 0;
            if (currentVertexBuffer != nullptr)
            {
                const BufferDesc& desc = currentVertexBuffer->Desc();
                if (desc.Stride > 0)
                {
                    vertexCountInBuffer = static_cast<UInt32>(desc.Size / desc.Stride);
                }
            }
            if (vertexCountInBuffer == 0) { return; }

            device->DrawIndexedPrimitive(
                ToNativeTopology(currentPipeline->Desc().PrimitiveTopology),
                baseVertex, 0, static_cast<UINT>(vertexCountInBuffer),
                static_cast<UINT>(firstIndex), static_cast<UINT>(primitiveCount));
        }

        /// <summary>StretchRect 复制（仅限 DEFAULT 池的 surface）。</summary>
        /// <param name="destination">目标纹理。</param>
        /// <param name="source">源纹理。</param>
        void CopyTexture(ITexture* destination, ITexture* source) override
        {
            if (!device || destination == nullptr || source == nullptr) { return; }
            auto* target = static_cast<D3D9Texture*>(destination);
            auto* origin = static_cast<D3D9Texture*>(source);
            if (target->Surface() == nullptr || origin->Surface() == nullptr) { return; }
            device->StretchRect(origin->Surface(), nullptr, target->Surface(), nullptr,
                                D3DTEXF_NONE);
        }

        /// <summary>提交（D3D9 是立即模式，这里只结束场景）。</summary>
        void Flush() override
        {
            if (device && inScene)
            {
                device->EndScene();
                inScene = false;
            }
        }

    private:
        /// <summary>把常量缓冲上传到寄存器（SM3 只有 c0 起的连续寄存器组）。</summary>
        void UploadConstants()
        {
            const auto upload = [this](D3D9Buffer* buffer, bool pixel)
            {
                if (buffer == nullptr) { return; }
                const std::vector<UInt8>& shadow = buffer->Shadow();
                if (shadow.empty()) { return; }
                const UINT registers = static_cast<UINT>((shadow.size() + 15u) / 16u);
                const auto* values = reinterpret_cast<const float*>(shadow.data());
                if (pixel)
                {
                    device->SetPixelShaderConstantF(0, values, registers);
                }
                else
                {
                    device->SetVertexShaderConstantF(0, values, registers);
                }
            };
            upload(vertexConstants, false);
            upload(pixelConstants, true);
        }

        /// <summary>把顶点/索引数换算成图元数。</summary>
        /// <param name="count">顶点或索引数。</param>
        /// <returns>图元数。</returns>
        UInt32 PrimitiveCount(UInt32 count) const noexcept
        {
            if (currentPipeline == nullptr) { return 0; }
            switch (currentPipeline->Desc().PrimitiveTopology)
            {
            case Topology::TriangleList:  return count / 3u;
            case Topology::TriangleStrip: return count >= 3u ? count - 2u : 0u;
            case Topology::LineList:      return count / 2u;
            case Topology::LineStrip:     return count >= 2u ? count - 1u : 0u;
            case Topology::PointList:     return count;
            default:                      return count / 3u;
            }
        }

        /// <summary>拓扑映射。</summary>
        /// <param name="topology">中立拓扑。</param>
        /// <returns>D3D 拓扑。</returns>
        static D3DPRIMITIVETYPE ToNativeTopology(Topology topology) noexcept
        {
            switch (topology)
            {
            case Topology::TriangleStrip: return D3DPT_TRIANGLESTRIP;
            case Topology::LineList:      return D3DPT_LINELIST;
            case Topology::LineStrip:     return D3DPT_LINESTRIP;
            case Topology::PointList:     return D3DPT_POINTLIST;
            case Topology::TriangleList:
            default:                      return D3DPT_TRIANGLELIST;
            }
        }

        Detail::ComPtr<IDirect3DDevice9> device;
        D3D9Pipeline* currentPipeline = nullptr;
        D3D9Buffer* currentVertexBuffer = nullptr;
        D3D9Buffer* currentIndexBuffer = nullptr;
        D3D9Buffer* vertexConstants = nullptr;
        D3D9Buffer* pixelConstants = nullptr;
        UInt32 vertexStride = 0;
        UInt32 currentWidth = 0;
        UInt32 currentHeight = 0;
        bool inScene = false;
    };

    // ========================================================================
    //  交换链
    // ========================================================================

    /// <summary>D3D9 交换链（附加交换链，绑定窗口）。</summary>
    class D3D9SwapChain final : public ISwapChain
    {
    public:
        /// <summary>构造。</summary>
        /// <param name="device">原生设备（持有引用）。</param>
        /// <param name="swapChain">交换链。</param>
        /// <param name="width">宽。</param>
        /// <param name="height">高。</param>
        D3D9SwapChain(Detail::ComPtr<IDirect3DDevice9> device,
                      Detail::ComPtr<IDirect3DSwapChain9> swapChain,
                      const D3DPRESENT_PARAMETERS& parameters,
                      UInt32 width, UInt32 height)
            : device(std::move(device))
            , swapChain(std::move(swapChain))
            , parameters(parameters)
        {
            RefreshBackBuffer(width, height);
        }

        /// <summary>呈现。</summary>
        /// <param name="vsync">是否垂直同步。</param>
        void Present(bool vsync = true) override
        {
            if (!swapChain) { return; }
            // D3D9 的 Present 间隔由交换链创建时的 D3DPRESENT_PARAMETERS 决定，
            // 这里按调用方意图选择"立即"或"跟随显示刷新"。
            swapChain->Present(nullptr, nullptr, nullptr, nullptr,
                               vsync ? D3DPRESENT_INTERVAL_DEFAULT
                                     : D3DPRESENT_INTERVAL_IMMEDIATE);
        }

        /// <summary>调整尺寸。</summary>
        /// <param name="width">宽。</param>
        /// <param name="height">高。</param>
        void Resize(UInt32 width, UInt32 height) override
        {
            if (!device || width == 0 || height == 0) { return; }

            // 附加交换链（CreateAdditionalSwapChain 创建的）没有 Reset
            // ——Reset 只在 IDirect3DDevice9 上、且只作用于隐式交换链。
            // 因此这里只能先释放再重建。
            backBuffer.Reset();
            swapChain.Reset();

            parameters.BackBufferWidth = width;
            parameters.BackBufferHeight = height;
            Detail::ThrowIfFailed(
                device->CreateAdditionalSwapChain(&parameters, swapChain.GetAddressOf()),
                "IDirect3DDevice9::CreateAdditionalSwapChain");
            RefreshBackBuffer(width, height);
        }

        /// <summary>后台缓冲。</summary>
        /// <returns>纹理。</returns>
        [[nodiscard]] ITexture* BackBuffer() override { return backBuffer.Get(); }

        /// <summary>宽。</summary>
        /// <returns>像素。</returns>
        [[nodiscard]] UInt32 Width() const noexcept override
        {
            return backBuffer ? backBuffer->Desc().Width : 0;
        }

        /// <summary>高。</summary>
        /// <returns>像素。</returns>
        [[nodiscard]] UInt32 Height() const noexcept override
        {
            return backBuffer ? backBuffer->Desc().Height : 0;
        }

        /// <summary>原生交换链。</summary>
        /// <returns>指针。</returns>
        [[nodiscard]] IDirect3DSwapChain9* Raw() const noexcept { return swapChain.Get(); }

    private:
        /// <summary>重新取后台缓冲并包装成纹理。</summary>
        /// <param name="width">宽。</param>
        /// <param name="height">高。</param>
        void RefreshBackBuffer(UInt32 width, UInt32 height)
        {
            Detail::ComPtr<IDirect3DSurface9> surface;
            Detail::ThrowIfFailed(
                swapChain->GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, surface.GetAddressOf()),
                "IDirect3DSwapChain9::GetBackBuffer");
            const TextureDesc desc = TextureDesc::Texture2D(width, height, Format::Bgra8Unorm,
                                                           TextureKind::RenderTarget);
            backBuffer = MakeRef<D3D9Texture>(desc, std::move(surface), D3DFMT_A8R8G8B8);
        }

        Detail::ComPtr<IDirect3DDevice9> device;
        Detail::ComPtr<IDirect3DSwapChain9> swapChain;
        D3DPRESENT_PARAMETERS parameters{};
        Ref<D3D9Texture> backBuffer;
    };

    // ========================================================================
    //  设备
    // ========================================================================

    /// <summary>D3D9 图形设备。</summary>
    class D3D9Device final : public IGraphicsDevice
    {
    public:
        /// <summary>构造并创建原生设备。</summary>
        /// <param name="options">创建选项。</param>
        /// <param name="errorText">失败时的错误文本。</param>
        D3D9Device(const DeviceCreateOptions& options, String* errorText)
        {
            Create(options, errorText);
        }

        /// <summary>析构：按依赖顺序释放。</summary>
        ~D3D9Device() override
        {
            ReleaseResources();
        }

        /// <summary>适配器信息。</summary>
        /// <returns>信息。</returns>
        [[nodiscard]] const AdapterInfo& Info() const noexcept override { return info; }

        /// <summary>后端名称。</summary>
        /// <returns>静态字符串。</returns>
        [[nodiscard]] const char* BackendName() const noexcept override { return "Direct3D 9"; }

        /// <summary>着色器语言（D3D9 是 HLSL SM3）。</summary>
        /// <returns>语言。</returns>
        [[nodiscard]] ShaderLanguage Language() const noexcept override
        {
            return ShaderLanguage::HlslSm3;
        }

        /// <summary>创建缓冲。</summary>
        /// <param name="desc">描述。</param>
        /// <param name="initialData">初始数据。</param>
        /// <returns>缓冲。</returns>
        Ref<IBuffer> CreateBuffer(const BufferDesc& desc, const void* initialData = nullptr) override
        {
            if (!device) { return Ref<IBuffer>(); }

            if (desc.Kind == BufferKind::Constant)
            {
                auto buffer = MakeRef<D3D9Buffer>(desc);
                if (initialData != nullptr)
                {
                    buffer->Update(initialData, desc.Size, 0);
                }
                return buffer;
            }

            if (desc.Kind == BufferKind::Vertex)
            {
                // 动态缓冲必须用 DEFAULT 池（D3D9 不允许 MANAGED + DYNAMIC）。
                const DWORD usage = D3DUSAGE_WRITEONLY |
                                    (desc.Dynamic ? D3DUSAGE_DYNAMIC : 0u);
                const D3DPOOL pool = desc.Dynamic ? D3DPOOL_DEFAULT : D3DPOOL_MANAGED;
                Detail::ComPtr<IDirect3DVertexBuffer9> native;
                Detail::ThrowIfFailed(
                    device->CreateVertexBuffer(static_cast<UINT>(desc.Size), usage, 0, pool,
                                               native.GetAddressOf(), nullptr),
                    "IDirect3DDevice9::CreateVertexBuffer");
                auto buffer = MakeRef<D3D9Buffer>(desc, std::move(native),
                                                  Detail::ComPtr<IDirect3DIndexBuffer9>());
                if (initialData != nullptr)
                {
                    buffer->Update(initialData, desc.Size, 0);
                }
                return buffer;
            }

            if (desc.Kind == BufferKind::Index)
            {
                const DWORD usage = D3DUSAGE_WRITEONLY |
                                    (desc.Dynamic ? D3DUSAGE_DYNAMIC : 0u);
                const D3DPOOL pool = desc.Dynamic ? D3DPOOL_DEFAULT : D3DPOOL_MANAGED;
                const D3DFORMAT format = desc.Stride == 4 ? D3DFMT_INDEX32 : D3DFMT_INDEX16;
                Detail::ComPtr<IDirect3DIndexBuffer9> native;
                Detail::ThrowIfFailed(
                    device->CreateIndexBuffer(static_cast<UINT>(desc.Size), usage, format, pool,
                                              native.GetAddressOf(), nullptr),
                    "IDirect3DDevice9::CreateIndexBuffer");
                auto buffer = MakeRef<D3D9Buffer>(desc,
                                                  Detail::ComPtr<IDirect3DVertexBuffer9>(),
                                                  std::move(native));
                if (initialData != nullptr)
                {
                    buffer->Update(initialData, desc.Size, 0);
                }
                return buffer;
            }

            // 结构化/回读缓冲在 D3D9 里没有对应概念，明确拒绝而不是返回一个
            // 看起来能用、实际绑定不上的对象。
            Runtime::ThrowHelper::Throw<GraphicsException>(String("D3D9: 不支持结构化/回读缓冲区"));
            return Ref<IBuffer>();   // 不可达，仅满足"所有路径有返回值"
        }

        /// <summary>创建纹理。</summary>
        /// <param name="desc">描述。</param>
        /// <param name="initialData">初始像素。</param>
        /// <returns>纹理。</returns>
        Ref<ITexture> CreateTexture(const TextureDesc& desc,
                                   const void* initialData = nullptr) override
        {
            if (!device || desc.Width == 0 || desc.Height == 0) { return Ref<ITexture>(); }

            const D3DFORMAT format = Detail::ToD3DFormat(desc.PixelFormat);
            if (format == D3DFMT_UNKNOWN)
            {
                Runtime::ThrowHelper::Throw<GraphicsException>(String("D3D9: 不支持的纹理格式"));
            }

            // 多重采样只能走 CreateRenderTarget 建 surface（D3DUSAGE_RENDERTARGET 的
            // 纹理不支持 MSAA）。采样数会先向驱动确认，不支持就抛异常而不是静默降级。
            if (desc.SampleCount > 1)
            {
                if (desc.Kind != TextureKind::RenderTarget)
                {
                    Runtime::ThrowHelper::Throw<GraphicsException>(
                        String("D3D9: 只有渲染目标支持多重采样（请求的是其他用途）"));
                }
                const D3DMULTISAMPLE_TYPE multisample = Detail::ToMultisampleType(desc.SampleCount);
                if (multisample == D3DMULTISAMPLE_NONE)
                {
                    Runtime::ThrowHelper::Throw<GraphicsException>(
                        String("D3D9: 采样数只支持 2/4/8/16（请求值与驱动能力不符）"));
                }
                DWORD qualityLevels = 0;
                const HRESULT check = direct3D->CheckDeviceMultiSampleType(
                    adapterIndex, D3DDEVTYPE_HAL, format, 1, multisample, &qualityLevels);
                if (FAILED(check) || qualityLevels == 0)
                {
                    String message("D3D9: 该适配器不支持 ");
                    message += AdapterInfo::Decimal(desc.SampleCount);
                    message += String(" 倍多重采样的该格式渲染目标");
                    Runtime::ThrowHelper::Throw<GraphicsException>(std::move(message));
                }
                Detail::ComPtr<IDirect3DSurface9> multisampled;
                Detail::ThrowIfFailed(
                    device->CreateRenderTarget(desc.Width, desc.Height, format, multisample, 0, 0,
                                               multisampled.GetAddressOf(), nullptr),
                    "IDirect3DDevice9::CreateRenderTarget");
                return MakeRef<D3D9Texture>(desc, std::move(multisampled), format);
            }

            // 深度目标没有"深度纹理"可用，只能建 surface。
            if (desc.Kind == TextureKind::DepthStencil)
            {
                Detail::ComPtr<IDirect3DSurface9> surface;
                D3DFORMAT depthFormat = format;
                HRESULT result = device->CreateDepthStencilSurface(
                    desc.Width, desc.Height, depthFormat, D3DMULTISAMPLE_NONE, 0, 1,
                    surface.GetAddressOf(), nullptr);
                if (FAILED(result) && depthFormat == D3DFMT_D32F_LOCKABLE)
                {
                    // 有些驱动不支持可锁定的 32F 深度，退到最常见的 D24S8。
                    depthFormat = D3DFMT_D24S8;
                    result = device->CreateDepthStencilSurface(
                        desc.Width, desc.Height, depthFormat, D3DMULTISAMPLE_NONE, 0, 1,
                        surface.GetAddressOf(), nullptr);
                }
                Detail::ThrowIfFailed(result, "IDirect3DDevice9::CreateDepthStencilSurface");
                return MakeRef<D3D9Texture>(desc, std::move(surface), depthFormat);
            }

            DWORD usage = 0;
            D3DPOOL pool = D3DPOOL_MANAGED;
            switch (desc.Kind)
            {
            case TextureKind::RenderTarget:
                usage = D3DUSAGE_RENDERTARGET;
                pool = D3DPOOL_DEFAULT;
                break;
            case TextureKind::Readback:
                usage = 0;
                pool = D3DPOOL_SYSTEMMEM;
                break;
            case TextureKind::ShaderResource:
            default:
                // MANAGED 池允许直接 Lock 上传，不需要额外的 staging 中转。
                usage = 0;
                pool = D3DPOOL_MANAGED;
                break;
            }

            Detail::ComPtr<IDirect3DTexture9> native;
            Detail::ThrowIfFailed(
                device->CreateTexture(desc.Width, desc.Height, desc.MipLevels, usage, format,
                                      pool, native.GetAddressOf(), nullptr),
                "IDirect3DDevice9::CreateTexture");

            Detail::ComPtr<IDirect3DSurface9> surface;
            Detail::ThrowIfFailed(native->GetSurfaceLevel(0, surface.GetAddressOf()),
                                  "IDirect3DTexture9::GetSurfaceLevel");

            auto texture = MakeRef<D3D9Texture>(desc, std::move(native), std::move(surface), format);
            if (initialData != nullptr)
            {
                UploadPixels(texture.Get(), desc, initialData);
            }
            return texture;
        }

        /// <summary>用字节码创建着色器。</summary>
        /// <param name="stage">阶段。</param>
        /// <param name="bytecode">字节码。</param>
        /// <param name="size">字节数。</param>
        /// <returns>着色器。</returns>
        Ref<IShader> CreateShader(ShaderStage stage, const void* bytecode,
                                  SizeType size) override
        {
            if (!device || bytecode == nullptr || size == 0) { return Ref<IShader>(); }
            if (stage == ShaderStage::Vertex)
            {
                Detail::ComPtr<IDirect3DVertexShader9> native;
                Detail::ThrowIfFailed(
                    device->CreateVertexShader(static_cast<const DWORD*>(bytecode),
                                               native.GetAddressOf()),
                    "IDirect3DDevice9::CreateVertexShader");
                return MakeRef<D3D9Shader>(std::move(native));
            }
            Detail::ComPtr<IDirect3DPixelShader9> native;
            Detail::ThrowIfFailed(
                device->CreatePixelShader(static_cast<const DWORD*>(bytecode),
                                          native.GetAddressOf()),
                "IDirect3DDevice9::CreatePixelShader");
            return MakeRef<D3D9Shader>(std::move(native));
        }

        /// <summary>从源码编译着色器。</summary>
        /// <param name="stage">阶段。</param>
        /// <param name="source">HLSL 源码。</param>
        /// <param name="entryPoint">入口。</param>
        /// <param name="profile">配置（vs_3_0 / ps_3_0）。</param>
        /// <param name="errorText">失败日志。</param>
        /// <returns>着色器。</returns>
        Ref<IShader> CompileShader(ShaderStage stage, const char* source, const char* entryPoint,
                                   const char* profile, String* errorText = nullptr) override
        {
            if (source == nullptr || entryPoint == nullptr || profile == nullptr)
            {
                if (errorText != nullptr) { *errorText = String("D3D9: 着色器参数为空"); }
                return Ref<IShader>();
            }

            Detail::ComPtr<ID3DBlob> bytecode;
            Detail::ComPtr<ID3DBlob> errors;
            const HRESULT result = ::D3DCompile(
                source, std::strlen(source), nullptr, nullptr, nullptr, entryPoint, profile,
                D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, bytecode.GetAddressOf(),
                errors.GetAddressOf());
            if (FAILED(result))
            {
                if (errorText != nullptr)
                {
                    if (errors)
                    {
                        *errorText = String(static_cast<const char*>(errors->GetBufferPointer()),
                                            errors->GetBufferSize());
                    }
                    else
                    {
                        *errorText = String("D3D9: D3DCompile 失败（HRESULT=0x") +
                                     Detail::Hex(static_cast<UInt32>(result)) + String("）");
                    }
                }
                return Ref<IShader>();
            }

            return CreateShader(stage, bytecode->GetBufferPointer(),
                                static_cast<SizeType>(bytecode->GetBufferSize()));
        }

        /// <summary>创建管线。</summary>
        /// <param name="desc">描述。</param>
        /// <returns>管线。</returns>
        Ref<IPipeline> CreatePipeline(const PipelineDesc& desc) override
        {
            if (!device) { return Ref<IPipeline>(); }
            // 着色器在描述里以 const void* 传入（与 D3D11 一致），这里要求是
            // D3D9Shader 的原生指针。
            return MakeRef<D3D9Pipeline>(desc, device.Get());
        }

        /// <summary>创建命令列表。</summary>
        /// <returns>命令列表。</returns>
        Ref<ICommandList> CreateCommandList() override
        {
            Detail::ComPtr<IDirect3DDevice9> clone(device.Get());
            if (clone)
            {
                clone->AddRef();
            }
            return MakeRef<D3D9CommandList>(std::move(clone));
        }

        /// <summary>创建交换链。</summary>
        /// <param name="nativeWindow">HWND。</param>
        /// <param name="width">宽。</param>
        /// <param name="height">高。</param>
        /// <returns>交换链。</returns>
        Ref<ISwapChain> CreateSwapChain(void* nativeWindow, UInt32 width, UInt32 height) override
        {
            if (!device) { return Ref<ISwapChain>(); }

            D3DPRESENT_PARAMETERS parameters{};
            parameters.BackBufferWidth = width;
            parameters.BackBufferHeight = height;
            parameters.BackBufferFormat = D3DFMT_X8R8G8B8;
            parameters.BackBufferCount = 1;
            parameters.MultiSampleType = D3DMULTISAMPLE_NONE;
            parameters.SwapEffect = D3DSWAPEFFECT_DISCARD;
            parameters.hDeviceWindow = static_cast<HWND>(nativeWindow);
            parameters.Windowed = 1;
            parameters.EnableAutoDepthStencil = 0;
            parameters.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;

            Detail::ComPtr<IDirect3DSwapChain9> swapChain;
            Detail::ThrowIfFailed(
                device->CreateAdditionalSwapChain(&parameters, swapChain.GetAddressOf()),
                "IDirect3DDevice9::CreateAdditionalSwapChain");

            Detail::ComPtr<IDirect3DDevice9> clone(device.Get());
            if (clone) { clone->AddRef(); }
            return MakeRef<D3D9SwapChain>(std::move(clone), std::move(swapChain), parameters,
                                          width, height);
        }

        /// <summary>把纹理读回 CPU（RGBA8 紧密排列）。</summary>
        /// <param name="texture">纹理。</param>
        /// <param name="pixels">输出。</param>
        /// <returns>成功返回 true。</returns>
        bool ReadTexture(ITexture* texture, std::vector<UInt8>& pixels) override
        {
            if (!device || texture == nullptr) { return false; }
            auto* source = static_cast<D3D9Texture*>(texture);
            IDirect3DSurface9* sourceSurface = source->Surface();
            if (sourceSurface == nullptr) { return false; }

            const TextureDesc& desc = source->Desc();

            // GetRenderTargetData 不接多重采样源（格式/采样维度必须一致），
            // 先 StretchRect 解析到一张 1 采样的临时目标再走正常路径。
            Ref<D3D9Texture> resolved;
            if (desc.SampleCount > 1)
            {
                TextureDesc resolvedDesc = desc;
                resolvedDesc.SampleCount = 1;
                resolved = static_cast<D3D9Texture*>(CreateTexture(resolvedDesc).Detach());
                if (!resolved) { return false; }
                const HRESULT stretch = device->StretchRect(sourceSurface, nullptr,
                                                            resolved->Surface(), nullptr,
                                                            D3DTEXF_NONE);
                if (FAILED(stretch)) { return false; }
                sourceSurface = resolved->Surface();
            }
            const D3DFORMAT format = source->NativeFormat();
            const UInt32 bpp = BytesPerPixel(desc.PixelFormat);
            if (bpp == 0) { return false; }

            Detail::ComPtr<IDirect3DSurface9> staging;
            const HRESULT created = device->CreateOffscreenPlainSurface(
                desc.Width, desc.Height, format, D3DPOOL_SYSTEMMEM,
                staging.GetAddressOf(), nullptr);
            if (FAILED(created)) { return false; }

            // GetRenderTargetData 要求源 surface 当前不作为渲染目标；
            // 先记下当前绑定，读完再还原，避免悄悄破坏宿主的帧内状态。
            Detail::ComPtr<IDirect3DSurface9> previousTarget;
            device->GetRenderTarget(0, previousTarget.GetAddressOf());
            if (previousTarget.Get() == sourceSurface)
            {
                device->SetRenderTarget(0, nullptr);
            }

            const HRESULT copied = device->GetRenderTargetData(sourceSurface, staging.Get());

            if (previousTarget.Get() == sourceSurface && previousTarget)
            {
                device->SetRenderTarget(0, previousTarget.Get());
            }
            if (FAILED(copied)) { return false; }

            D3DLOCKED_RECT locked{};
            if (FAILED(staging->LockRect(&locked, nullptr, D3DLOCK_READONLY))) { return false; }

            pixels.resize(static_cast<SizeType>(desc.Width) * desc.Height * 4u);
            const auto* source_bytes = static_cast<const UInt8*>(locked.pBits);
            for (UInt32 y = 0; y < desc.Height; ++y)
            {
                const UInt8* row = source_bytes + static_cast<SizeType>(y) * locked.Pitch;
                UInt8* out = pixels.data() + static_cast<SizeType>(y) * desc.Width * 4u;
                ConvertRow(row, out, desc.Width, desc.PixelFormat);
            }

            staging->UnlockRect();
            return true;
        }

        /// <summary>查询后端能力。</summary>
        /// <param name="feature">能力项。</param>
        /// <returns>D3D9 已实现的能力。</returns>
        [[nodiscard]] bool SupportsFeature(Feature feature) const noexcept override
        {
            switch (feature)
            {
            case Feature::TextureCopy:
            case Feature::SwapChain:
            case Feature::MultisampleTargets:
                return true;
            case Feature::GpuTiming:
                // TIMESTAMP 查询只在 D3D9Ex 上可用，本后端刻意用经典接口。
            case Feature::ComputeShaders:
            default:
                return false;
            }
        }

        /// <summary>把多重采样源解析到单采样目标（StretchRect 顺带完成 resolve）。</summary>
        /// <param name="destination">目标（单采样）。</param>
        /// <param name="source">源（多重采样）。</param>
        /// <returns>成功返回 true。</returns>
        bool ResolveTexture(ITexture* destination, ITexture* source) override
        {
            if (!device || destination == nullptr || source == nullptr) { return false; }
            auto* target = static_cast<D3D9Texture*>(destination);
            auto* origin = static_cast<D3D9Texture*>(source);
            if (origin->Desc().SampleCount <= 1) { return false; }
            if (target->Surface() == nullptr || origin->Surface() == nullptr) { return false; }
            if (target->Desc().Width != origin->Desc().Width ||
                target->Desc().Height != origin->Desc().Height)
            {
                return false;   // StretchRect 解析要求同尺寸
            }
            return SUCCEEDED(device->StretchRect(origin->Surface(), nullptr, target->Surface(),
                                                 nullptr, D3DTEXF_NONE));
        }

        /// <summary>等待 GPU 完成（D3D9 的 event query 是最可靠的等待方式）。</summary>
        void WaitForIdle() override
        {
            if (!device) { return; }
            if (!idleQuery)
            {
                if (FAILED(device->CreateQuery(D3DQUERYTYPE_EVENT,
                                               idleQuery.GetAddressOf())))
                {
                    return;
                }
            }
            idleQuery->Issue(D3DISSUE_END);
            // GetData 返回 S_FALSE 表示还在忙；加一点退让避免空转占满一个核。
            while (idleQuery->GetData(nullptr, 0, D3DGETDATA_FLUSH) == S_FALSE)
            {
                ::SwitchToThread();
            }
        }

        /// <summary>原生设备。</summary>
        /// <returns>指针。</returns>
        [[nodiscard]] IDirect3DDevice9* Raw() const noexcept { return device.Get(); }

        /// <summary>原生 D3D9 接口。</summary>
        /// <returns>指针。</returns>
        [[nodiscard]] IDirect3D9* RawDirect3D() const noexcept { return direct3D.Get(); }

    private:
        /// <summary>创建隐藏窗口 + 原生设备。</summary>
        /// <param name="options">选项。</param>
        /// <param name="errorText">错误文本。</param>
        void Create(const DeviceCreateOptions& options, String* errorText)
        {
            // 1) 隐藏窗口：D3D9 没有"无窗口设备"，即使只做离屏渲染也必须有一个
            //    focus window。
            HINSTANCE instance = ::GetModuleHandleA(nullptr);
            WNDCLASSA windowClass{};
            windowClass.style = CS_OWNDC;
            windowClass.lpfnWndProc = &Detail::HiddenWindowProc;
            windowClass.hInstance = instance;
            windowClass.lpszClassName = Detail::HiddenWindowClass();
            // 重复注册返回 false 且 GetLastError()==ERROR_CLASS_ALREADY_EXISTS，属正常。
            ::RegisterClassA(&windowClass);

            hwnd = ::CreateWindowExA(0, Detail::HiddenWindowClass(), "xcl-d3d9", WS_POPUP,
                                     0, 0, 8, 8, nullptr, nullptr, instance, nullptr);
            if (hwnd == nullptr)
            {
                Fail(errorText, "无法创建 D3D9 所需的隐藏窗口");
                return;
            }

            // 2) IDirect3D9。这里刻意用经典接口而不是 Direct3DCreate9Ex：
            //    Ex 取消了 D3DPOOL_MANAGED，会让纹理上传多一层中转。
            direct3D.Attach(::Direct3DCreate9(D3D_SDK_VERSION));
            if (!direct3D)
            {
                Fail(errorText, "Direct3DCreate9 失败（系统缺少 d3d9.dll？）");
                return;
            }

            adapterIndex = options.AdapterIndex;
            if (adapterIndex >= direct3D->GetAdapterCount())
            {
                Fail(errorText, "适配器序号超出范围");
                return;
            }

            // 3) 设备能力：低于 SM3 的机器跑不了 UI 着色器，直接判失败。
            D3DCAPS9 caps{};
            // 先试 HAL（硬件）；只在失败时才退到 REF，所以这里固定用 HAL 查能力。
            const D3DDEVTYPE deviceType = D3DDEVTYPE_HAL;
            if (FAILED(direct3D->GetDeviceCaps(adapterIndex, deviceType, &caps)))
            {
                Fail(errorText, "GetDeviceCaps 失败");
                return;
            }
            if (caps.VertexShaderVersion < D3DVS_VERSION(3, 0) ||
                caps.PixelShaderVersion < D3DPS_VERSION(3, 0))
            {
                Fail(errorText, "该适配器不支持着色器模型 3.0（D3D9 后端需要 SM3）");
                return;
            }

            D3DPRESENT_PARAMETERS parameters{};
            parameters.BackBufferWidth = 8;
            parameters.BackBufferHeight = 8;
            parameters.BackBufferFormat = D3DFMT_X8R8G8B8;
            parameters.BackBufferCount = 1;
            parameters.MultiSampleType = D3DMULTISAMPLE_NONE;
            parameters.SwapEffect = D3DSWAPEFFECT_DISCARD;
            parameters.hDeviceWindow = hwnd;
            parameters.Windowed = 1;
            parameters.EnableAutoDepthStencil = 0;
            parameters.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;

            // D3DCREATE_FPU_PRESERVE 不是可选项：不带它 D3D9 会把本进程的 FPU
            // 降到单精度，宿主里所有 double 运算都会静默失真。
            DWORD behavior = D3DCREATE_FPU_PRESERVE | D3DCREATE_HARDWARE_VERTEXPROCESSING;
            HRESULT result = direct3D->CreateDevice(adapterIndex, deviceType, hwnd, behavior,
                                                    &parameters, device.GetAddressOf());
            if (FAILED(result))
            {
                // 退到软件顶点处理（老集显常见）。
                behavior = D3DCREATE_FPU_PRESERVE | D3DCREATE_SOFTWARE_VERTEXPROCESSING;
                result = direct3D->CreateDevice(adapterIndex, deviceType, hwnd, behavior,
                                                &parameters, device.GetAddressOf());
            }
            if (FAILED(result))
            {
                // 最后退到 REF 光栅器（纯软件，速度慢但功能完整）。
                behavior = D3DCREATE_FPU_PRESERVE | D3DCREATE_SOFTWARE_VERTEXPROCESSING;
                result = direct3D->CreateDevice(adapterIndex, D3DDEVTYPE_REF, hwnd, behavior,
                                                &parameters, device.GetAddressOf());
                software = SUCCEEDED(result);
            }
            if (FAILED(result))
            {
                Fail(errorText, "CreateDevice 失败（HAL / SW / REF 三档都不可用）");
                return;
            }

            // 4) 适配器信息
            D3DADAPTER_IDENTIFIER9 identifier{};
            if (SUCCEEDED(direct3D->GetAdapterIdentifier(adapterIndex, 0, &identifier)))
            {
                info.Name = String(identifier.Description);
                info.VendorId = identifier.VendorId;
                info.DeviceId = identifier.DeviceId;
                info.DriverVersion = AdapterInfo::Decimal(
                    static_cast<UInt64>(identifier.DriverVersion.QuadPart));
            }
            info.Api = GraphicsApi::Direct3D9;
            info.Software = software;
            // D3D9 不提供显存查询（GetAvailableTextureMem 是估算且含 AGP 孔径），
            // 这里如实留 0，避免给出误导性数字。
            info.DedicatedMemory = 0;
        }

        /// <summary>上传紧密排列的像素到 MANAGED 纹理。</summary>
        /// <param name="texture">目标。</param>
        /// <param name="desc">描述。</param>
        /// <param name="initialData">像素。</param>
        void UploadPixels(D3D9Texture* texture, const TextureDesc& desc, const void* initialData)
        {
            D3DLOCKED_RECT locked{};
            if (FAILED(texture->Raw()->LockRect(0, &locked, nullptr, 0))) { return; }

            const UInt32 bpp = BytesPerPixel(desc.PixelFormat);
            const UInt32 rowBytes = desc.Width * bpp;
            const auto* source = static_cast<const UInt8*>(initialData);
            auto* destination = static_cast<UInt8*>(locked.pBits);

            for (UInt32 y = 0; y < desc.Height; ++y)
            {
                UInt8* row = destination + static_cast<SizeType>(y) * locked.Pitch;
                const UInt8* from = source + static_cast<SizeType>(y) * rowBytes;
                // 输入是 RGBA 顺序，D3DFMT_A8R8G8B8 的内存顺序是 BGRA，需重排。
                if (desc.PixelFormat == Format::Rgba8Unorm ||
                    desc.PixelFormat == Format::Rgba8UnormSrgb)
                {
                    for (UInt32 x = 0; x < desc.Width; ++x)
                    {
                        row[x * 4u + 0] = from[x * 4u + 2];
                        row[x * 4u + 1] = from[x * 4u + 1];
                        row[x * 4u + 2] = from[x * 4u + 0];
                        row[x * 4u + 3] = from[x * 4u + 3];
                    }
                }
                else
                {
                    std::memcpy(row, from, rowBytes);
                }
            }

            texture->Raw()->UnlockRect(0);
        }

        /// <summary>把一行原生像素转换成 RGBA8。</summary>
        /// <param name="source">源行。</param>
        /// <param name="destination">目标行。</param>
        /// <param name="width">宽。</param>
        /// <param name="format">像素格式。</param>
        static void ConvertRow(const UInt8* source, UInt8* destination, UInt32 width,
                               Format format) noexcept
        {
            switch (format)
            {
            case Format::Rgba8Unorm:
            case Format::Rgba8UnormSrgb:
            case Format::Bgra8Unorm:
                // 原生 A8R8G8B8 在内存里是 B,G,R,A：重排成 R,G,B,A。
                for (UInt32 x = 0; x < width; ++x)
                {
                    destination[x * 4u + 0] = source[x * 4u + 2];
                    destination[x * 4u + 1] = source[x * 4u + 1];
                    destination[x * 4u + 2] = source[x * 4u + 0];
                    destination[x * 4u + 3] = source[x * 4u + 3];
                }
                return;
            case Format::R8Unorm:
                // D3DFMT_L8：亮度复制到 RGB，alpha 视为不透明。
                for (UInt32 x = 0; x < width; ++x)
                {
                    destination[x * 4u + 0] = source[x];
                    destination[x * 4u + 1] = source[x];
                    destination[x * 4u + 2] = source[x];
                    destination[x * 4u + 3] = 255;
                }
                return;
            case Format::Rgba32Float:
            {
                // A32B32G32R32F 的内存顺序就是 R,G,B,A，只需量化到 8 位。
                const auto* values = reinterpret_cast<const float*>(source);
                for (UInt32 x = 0; x < width; ++x)
                {
                    for (UInt32 channel = 0; channel < 4u; ++channel)
                    {
                        float value = values[x * 4u + channel];
                        value = value <= 0.0f ? 0.0f : (value >= 1.0f ? 1.0f : value);
                        destination[x * 4u + channel] =
                            static_cast<UInt8>(value * 255.0f + 0.5f);
                    }
                }
                return;
            }
            case Format::R32Float:
            {
                const auto* values = reinterpret_cast<const float*>(source);
                for (UInt32 x = 0; x < width; ++x)
                {
                    float value = values[x];
                    value = value <= 0.0f ? 0.0f : (value >= 1.0f ? 1.0f : value);
                    const auto quantized = static_cast<UInt8>(value * 255.0f + 0.5f);
                    destination[x * 4u + 0] = quantized;
                    destination[x * 4u + 1] = quantized;
                    destination[x * 4u + 2] = quantized;
                    destination[x * 4u + 3] = 255;
                }
                return;
            }
            default:
            {
                // 其它格式：拷贝能拷的部分并补 alpha，避免留下未初始化内存。
                const UInt32 bpp = BytesPerPixel(format);
                for (UInt32 x = 0; x < width; ++x)
                {
                    for (UInt32 channel = 0; channel < 4u; ++channel)
                    {
                        destination[x * 4u + channel] =
                            channel < bpp ? source[x * bpp + channel] : 255u;
                    }
                }
                return;
            }
            }
        }

        /// <summary>把失败原因写入输出并把内部状态清空。</summary>
        /// <param name="errorText">输出。</param>
        /// <param name="message">原因。</param>
        void Fail(String* errorText, const char* message)
        {
            if (errorText != nullptr) { *errorText = String(message); }
            ReleaseResources();
        }

        /// <summary>释放原生资源。</summary>
        void ReleaseResources() noexcept
        {
            idleQuery.Reset();
            device.Reset();
            direct3D.Reset();
            if (hwnd != nullptr)
            {
                ::DestroyWindow(hwnd);
                hwnd = nullptr;
            }
        }

        Detail::ComPtr<IDirect3D9> direct3D;
        Detail::ComPtr<IDirect3DDevice9> device;
        Detail::ComPtr<IDirect3DQuery9> idleQuery;
        AdapterInfo info;
        HWND hwnd = nullptr;
        UINT adapterIndex = 0;
        bool software = false;
    };

    // ========================================================================
    //  工厂与注册
    // ========================================================================

    /// <summary>创建 D3D9 设备。</summary>
    /// <param name="options">选项。</param>
    /// <param name="errorText">失败文本。</param>
    /// <returns>设备；失败返回空。</returns>
    inline Ref<IGraphicsDevice> CreateD3D9Device(const DeviceCreateOptions& options,
                                                 String* errorText)
    {
        try
        {
            auto device = MakeRef<D3D9Device>(options, errorText);
            if (device->Raw() == nullptr) { return Ref<IGraphicsDevice>(); }
            return device;
        }
        catch (const GraphicsException& exception)
        {
            if (errorText != nullptr) { *errorText = exception.Message(); }
            return Ref<IGraphicsDevice>();
        }
    }

    namespace Detail
    {
        /// <summary>静态注册 D3D9 后端。</summary>
        inline const bool Registered = []() -> bool
        {
            ASL::Graphics::Internal::RegisterBackend(GraphicsApi::Direct3D9, "Direct3D 9",
                                                     &CreateD3D9Device);
            return true;
        }();
    }  // namespace Detail

}  // namespace ASL::Graphics::Direct3D9

#endif  // _WIN32
