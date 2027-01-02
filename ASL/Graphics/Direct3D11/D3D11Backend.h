#pragma once

#include "../../Runtime/ThrowHelper.h"

// ============================================================================
//  ASL/Graphics/Direct3D11/D3D11Backend.h
//  Direct3D 11 后端：设备、资源、管线、命令列表、交换链、像素回读
//
//  为什么选 D3D11 作为第一后端
//  --------------------------------------------------------------------------
//  * Windows 10/11 一定有 d3d11.dll，不需要用户安装任何 SDK；
//  * 支持 WARP 软件光栅器 —— 无 GPU 的 CI 也能跑真实渲染测试；
//  * 离屏渲染（渲染到纹理再读回）是原生能力，让图形代码可以像普通函数
//    一样被单元测试覆盖，而不是"只能靠肉眼看窗口"。
//
//  资源管理模型
//  --------------------------------------------------------------------------
//  每个 IBuffer / ITexture / IShader / IPipeline 都持有一个 ComPtr，
//  生命周期由 Ref<T> 的侵入式计数决定（见 GraphicsDevice.h 的说明）。
//  设备内部另外缓存采样器与光栅化状态（固定组合，避免每次绘制重建）。
//
//  线程模型
//  --------------------------------------------------------------------------
//  D3D11 的立即上下文不是线程安全的，本封装与之一致：一个设备对应一个
//  渲染线程。Cross-adapter / 多线程命令列表不在本层范围内。
// ============================================================================

#include "../../Core/Features.h"
#include "../../Core/Types.h"
#include "../Com/ComPtr.h"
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

    // `interface` 是 Windows SDK 为 C 兼容而定义的关键字宏（展开成 struct）。
    // 本库的宏卫生层（StripWindowsMacros.h）会把它当作"通用名宏"清掉——这对
    // 用户代码是好事，但如果本头不是 TU 里第一个接触 SDK 的头（例如用户先
    // 包含了 ASL/ASL.h），清理动作已经跑过，这里就必须补回来，否则
    // d3d11.h 里的 `typedef interface ID3D11Buffer ...` 会直接语法错误。
    #if !defined(interface)
        #define interface struct
    #endif

    // 同理，SDK 的 DEFINE_GUID 在 windows.h 解析时就已展开成
    // `EXTERN_C const GUID FAR name`，而这两个宏随后被宏卫生层清掉了。
    // 之后 d3dcommon.h 再展开 DEFINE_GUID 就会得到残缺的声明。
    // 这里把它们补回来（本头末尾的 StripWindowsMacros 会再清一次）。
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

    #include <d3d11.h>
    #include <dxgi1_6.h>
    #include <d3dcompiler.h>

    #include "../../OSLibrary/Windows/Internal/StripWindowsMacros.h"

    #include <algorithm>
    #include <cstring>
    #include <string>
    #include <vector>

namespace ASL::Graphics::Direct3D11
{
    // ========================================================================
    //  COM 基础设施
    // ========================================================================

    /// <summary>
    /// COM 智能指针（共用实现见 <c>Graphics/Com/ComPtr.h</c>）。
    /// </summary>
    /// <remarks>
    /// 本文件里的取地址一律写 <c>ReleaseAndGetAddressOf()</c>：D3D11 后端最初的
    /// 私有实现就是"先释放再写"，保持它可以让这次去重成为纯重构（行为零变化）。
    /// 共享版默认的 <c>GetAddressOf()</c> 采用 WRL 语义（不释放），供新代码使用。
    /// </remarks>
    /// <remarks>
    /// 三个 Direct3D 后端曾经各抄一份 ComPtr，语义还互不一致（GetAddressOf 是否
    /// 释放旧值、有没有 Detach/Attach/As）。现在统一到 ComPtr.h：一处定义、
    /// 一处修改，调用点写法不变。
    /// </remarks>
    /// <typeparam name="T">COM 接口类型。</typeparam>
    template <typename T>
    using ComPtr = ASL::Graphics::Com::ComPtr<T>;

    namespace Detail
    {
        /// <summary>HRESULT 检查（实现在 Graphics/Com/ComPtr.h）。</summary>
        using ASL::Graphics::Com::ThrowIfFailed;

        /// <summary>DXGI 格式映射。</summary>
        /// <param name="format">中立格式。</param>
        /// <returns>DXGI_FORMAT。</returns>
        inline DXGI_FORMAT ToDxgi(Format format) noexcept
        {
            switch (format)
            {
            case Format::R8Unorm:          return DXGI_FORMAT_R8_UNORM;
            case Format::Rg8Unorm:         return DXGI_FORMAT_R8G8_UNORM;
            case Format::Rgba8Unorm:       return DXGI_FORMAT_R8G8B8A8_UNORM;
            case Format::Rgba8UnormSrgb:   return DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
            case Format::Bgra8Unorm:       return DXGI_FORMAT_B8G8R8A8_UNORM;
            case Format::R16Float:         return DXGI_FORMAT_R16_FLOAT;
            case Format::Rgba16Float:      return DXGI_FORMAT_R16G16B16A16_FLOAT;
            case Format::R32Float:         return DXGI_FORMAT_R32_FLOAT;
            case Format::Rg32Float:        return DXGI_FORMAT_R32G32_FLOAT;
            case Format::Rgb32Float:       return DXGI_FORMAT_R32G32B32_FLOAT;
            case Format::Rgba32Float:      return DXGI_FORMAT_R32G32B32A32_FLOAT;
            case Format::R32Uint:          return DXGI_FORMAT_R32_UINT;
            case Format::Depth24Stencil8:  return DXGI_FORMAT_D24_UNORM_S8_UINT;
            case Format::Depth32Float:     return DXGI_FORMAT_D32_FLOAT;
            case Format::Unknown:
            default:                       return DXGI_FORMAT_UNKNOWN;
            }
        }

        /// <summary>混合模式映射。</summary>
        /// <param name="mode">中立模式。</param>
        /// <returns>D3D11 混合模式。</returns>
        inline D3D11_BLEND ToBlend(BlendMode mode) noexcept
        {
            switch (mode)
            {
            case BlendMode::Opaque:        return D3D11_BLEND_ONE;
            case BlendMode::Additive:      return D3D11_BLEND_ONE;
            case BlendMode::Premultiplied: return D3D11_BLEND_ONE;
            case BlendMode::AlphaBlend:
            default:                       return D3D11_BLEND_SRC_ALPHA;
            }
        }

        /// <summary>比较函数映射。</summary>
        /// <param name="function">中立函数。</param>
        /// <returns>D3D11 比较函数。</returns>
        inline D3D11_COMPARISON_FUNC ToComparison(CompareFunction function) noexcept
        {
            switch (function)
            {
            case CompareFunction::Never:          return D3D11_COMPARISON_NEVER;
            case CompareFunction::Less:           return D3D11_COMPARISON_LESS;
            case CompareFunction::Equal:          return D3D11_COMPARISON_EQUAL;
            case CompareFunction::LessOrEqual:    return D3D11_COMPARISON_LESS_EQUAL;
            case CompareFunction::Greater:        return D3D11_COMPARISON_GREATER;
            case CompareFunction::NotEqual:       return D3D11_COMPARISON_NOT_EQUAL;
            case CompareFunction::GreaterOrEqual: return D3D11_COMPARISON_GREATER_EQUAL;
            case CompareFunction::Always:
            default:                              return D3D11_COMPARISON_ALWAYS;
            }
        }

        /// <summary>拓扑映射。</summary>
        /// <param name="topology">中立拓扑。</param>
        /// <returns>D3D11 拓扑。</returns>
        inline D3D11_PRIMITIVE_TOPOLOGY ToTopology(Topology topology) noexcept
        {
            switch (topology)
            {
            case Topology::TriangleList:  return D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
            case Topology::TriangleStrip: return D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP;
            case Topology::LineList:      return D3D11_PRIMITIVE_TOPOLOGY_LINELIST;
            case Topology::LineStrip:     return D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP;
            case Topology::PointList:     return D3D11_PRIMITIVE_TOPOLOGY_POINTLIST;
            default:                      return D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
            }
        }
    }  // namespace Detail

    // ========================================================================
    //  资源实现
    // ========================================================================

    /// <summary>D3D11 缓冲区。</summary>
    class D3D11Buffer final : public IBuffer
    {
    public:
        /// <summary>构造 <c>D3D11Buffer</c>：按参数初始化实例。</summary>
        /// <param name="buffer">输入参数 <c>buffer</c>。</param>
        /// <param name="desc">输入参数 <c>desc</c>。</param>
        D3D11Buffer(ComPtr<ID3D11Buffer> buffer, BufferDesc desc) noexcept
            : buffer(std::move(buffer))
            , desc(desc)
        {}

        /// <summary>函数 <c>Desc</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const BufferDesc& Desc() const noexcept override { return desc; }

        /// <summary>函数 <c>NativeHandle</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] void* NativeHandle() const noexcept override
        {
            return const_cast<ID3D11Buffer*>(buffer.Get());
        }

        /// <summary>函数 <c>Update</c>：按参数完成对应操作。</summary>
        /// <param name="data">输入参数 <c>data</c>。</param>
        /// <param name="size">输入参数 <c>size</c>。</param>
        /// <param name="offset">输入参数 <c>offset</c>。</param>
        /// <returns>操作结果。</returns>
        bool Update(const void* data, SizeType size, SizeType offset = 0) override
        {
            if (data == nullptr || size == 0 || buffer.Get() == nullptr) { return false; }
            if (offset + size > desc.Size) { return false; }
            ID3D11DeviceContext* context = contextRef.Get();
            if (context == nullptr) { return false; }
            D3D11_MAPPED_SUBRESOURCE mapped{};
            if (FAILED(context->Map(buffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
            {
                return false;
            }
            std::memcpy(static_cast<UInt8*>(mapped.pData) + offset, data, size);
            context->Unmap(buffer.Get(), 0);
            return true;
        }

        /// <summary>绑定立即上下文（由设备在创建时注入，用于 Update）。</summary>
        /// <param name="context">上下文。</param>
        void BindContext(ID3D11DeviceContext* context) noexcept { contextRef = context; }

        /// <summary>原生缓冲区。</summary>
        /// <returns>指针。</returns>
        /// <summary>从缓冲读数据（STAGING 缓冲的 CPU 映射读取）。</summary>
        /// <param name="destination">输出缓冲。</param>
        /// <param name="size">读取字节数。</param>
        /// <param name="offset">读取偏移。</param>
        /// <returns>成功返回 true。</returns>
        bool Read(void* destination, SizeType size, SizeType offset = 0) override
        {
            if (buffer == nullptr || size == 0 || contextRef == nullptr)
            {
                return false;
            }
            D3D11_MAPPED_SUBRESOURCE mapped{};
            if (contextRef->Map(buffer.Get(), 0, D3D11_MAP_READ, 0, &mapped) != S_OK)
            {
                return false;
            }
            std::memcpy(destination, static_cast<const Byte*>(mapped.pData) + offset, size);
            contextRef->Unmap(buffer.Get(), 0);
            return true;
        }

        /// <summary>函数 <c>Raw</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] ID3D11Buffer* Raw() const noexcept { return buffer.Get(); }

    private:
        ComPtr<ID3D11Buffer> buffer;
        BufferDesc desc;
        ComPtr<ID3D11DeviceContext> contextRef;
    };

    /// <summary>D3D11 纹理（带按用途创建的视图）。</summary>
    class D3D11Texture final : public ITexture
    {
    public:
        /// <summary>构造 <c>D3D11Texture</c>：按参数初始化实例。</summary>
        /// <param name="texture">输入参数 <c>texture</c>。</param>
        /// <param name="desc">输入参数 <c>desc</c>。</param>
        D3D11Texture(ComPtr<ID3D11Texture2D> texture, TextureDesc desc) noexcept
            : texture(std::move(texture))
            , desc(desc)
        {}

        /// <summary>函数 <c>Desc</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const TextureDesc& Desc() const noexcept override { return desc; }

        /// <summary>函数 <c>NativeHandle</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] void* NativeHandle() const noexcept override
        {
            return const_cast<ID3D11Texture2D*>(texture.Get());
        }

        /// <summary>原生纹理。</summary>
        /// <returns>指针。</returns>
        [[nodiscard]] ID3D11Texture2D* Raw() const noexcept { return texture.Get(); }

        /// <summary>着色器资源视图（可能为空）。</summary>
        /// <returns>指针。</returns>
        [[nodiscard]] ID3D11ShaderResourceView* ShaderView() const noexcept { return shaderView.Get(); }

        /// <summary>渲染目标视图（可能为空）。</summary>
        /// <returns>指针。</returns>
        [[nodiscard]] ID3D11RenderTargetView* RenderTargetView() const noexcept { return renderTargetView.Get(); }

        /// <summary>深度模板视图（可能为空）。</summary>
        /// <returns>指针。</returns>
        [[nodiscard]] ID3D11DepthStencilView* DepthStencilView() const noexcept { return depthStencilView.Get(); }

        /// <summary>注入视图与上下文（设备创建时调用）。</summary>
        void BindViews(ComPtr<ID3D11ShaderResourceView> srv, ComPtr<ID3D11RenderTargetView> rtv,
                       ComPtr<ID3D11DepthStencilView> dsv) noexcept
        {
            shaderView = std::move(srv);
            renderTargetView = std::move(rtv);
            depthStencilView = std::move(dsv);
        }

    private:
        ComPtr<ID3D11Texture2D> texture;
        ComPtr<ID3D11ShaderResourceView> shaderView;
        ComPtr<ID3D11RenderTargetView> renderTargetView;
        ComPtr<ID3D11DepthStencilView> depthStencilView;
        TextureDesc desc;
    };

    /// <summary>D3D11 着色器（保留字节码 blob 以便建输入布局）。</summary>
    class D3D11Shader final : public IShader
    {
    public:
        /// <summary>构造 <c>D3D11Shader</c>：按参数初始化实例。</summary>
        /// <param name="stage">输入参数 <c>stage</c>。</param>
        /// <param name="shader">输入参数 <c>shader</c>。</param>
        /// <param name="blob">输入参数 <c>blob</c>。</param>
        D3D11Shader(ShaderStage stage, ComPtr<ID3D11DeviceChild> shader, ComPtr<ID3DBlob> blob) noexcept
            : stage(stage)
            , shader(std::move(shader))
            , blob(std::move(blob))
        {}

        /// <summary>函数 <c>Stage</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] ShaderStage Stage() const noexcept override { return stage; }

        /// <summary>函数 <c>NativeHandle</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] void* NativeHandle() const noexcept override
        {
            return const_cast<ID3D11DeviceChild*>(shader.Get());
        }

        /// <summary>字节码（用于输入布局签名）。</summary>
        /// <returns>blob 指针，可能为空。</returns>
        [[nodiscard]] ID3DBlob* Bytecode() const noexcept { return blob.Get(); }

        /// <summary>顶点着色器接口。</summary>
        /// <returns>指针，可能为空。</returns>
        [[nodiscard]] ID3D11VertexShader* AsVertex() const noexcept
        {
            return stage == ShaderStage::Vertex
                       ? static_cast<ID3D11VertexShader*>(shader.Get())
                       : nullptr;
        }

        /// <summary>像素着色器接口。</summary>
        /// <returns>指针，可能为空。</returns>
        [[nodiscard]] ID3D11PixelShader* AsPixel() const noexcept
        {
            return stage == ShaderStage::Pixel
                       ? static_cast<ID3D11PixelShader*>(shader.Get())
                       : nullptr;
        }

    private:
        ShaderStage stage;
        ComPtr<ID3D11DeviceChild> shader;
        ComPtr<ID3DBlob> blob;
    };

    /// <summary>D3D11 管线状态。</summary>
    class D3D11Pipeline final : public IPipeline
    {
    public:
        /// <summary>构造 <c>D3D11Pipeline</c>：按参数初始化实例。</summary>
        /// <param name="desc">输入参数 <c>desc</c>。</param>
        /// <param name="vertexShader">输入参数 <c>vertexShader</c>。</param>
        /// <param name="pixelShader">输入参数 <c>pixelShader</c>。</param>
        /// <param name="inputLayout">输入参数 <c>inputLayout</c>。</param>
        /// <param name="rasterizer">输入参数 <c>rasterizer</c>。</param>
        /// <param name="blend">输入参数 <c>blend</c>。</param>
        /// <param name="depth">输入参数 <c>depth</c>。</param>
        D3D11Pipeline(PipelineDesc desc,
                      ComPtr<ID3D11VertexShader> vertexShader,
                      ComPtr<ID3D11PixelShader> pixelShader,
                      ComPtr<ID3D11InputLayout> inputLayout,
                      ComPtr<ID3D11RasterizerState> rasterizer,
                      ComPtr<ID3D11BlendState> blend,
                      ComPtr<ID3D11DepthStencilState> depth) noexcept
            : desc(std::move(desc))
            , vertexShader(std::move(vertexShader))
            , pixelShader(std::move(pixelShader))
            , inputLayout(std::move(inputLayout))
            , rasterizer(std::move(rasterizer))
            , blend(std::move(blend))
            , depth(std::move(depth))
        {}

        /// <summary>函数 <c>Desc</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const PipelineDesc& Desc() const noexcept override { return desc; }

        /// <summary>函数 <c>VertexShader</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] ID3D11VertexShader* VertexShader() const noexcept { return vertexShader.Get(); }
        /// <summary>函数 <c>PixelShader</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] ID3D11PixelShader* PixelShader() const noexcept { return pixelShader.Get(); }
        /// <summary>函数 <c>InputLayout</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] ID3D11InputLayout* InputLayout() const noexcept { return inputLayout.Get(); }
        /// <summary>函数 <c>Rasterizer</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] ID3D11RasterizerState* Rasterizer() const noexcept { return rasterizer.Get(); }
        /// <summary>函数 <c>Blend</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] ID3D11BlendState* Blend() const noexcept { return blend.Get(); }
        /// <summary>函数 <c>Depth</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] ID3D11DepthStencilState* Depth() const noexcept { return depth.Get(); }

    private:
        PipelineDesc desc;
        ComPtr<ID3D11VertexShader> vertexShader;
        ComPtr<ID3D11PixelShader> pixelShader;
        ComPtr<ID3D11InputLayout> inputLayout;
        ComPtr<ID3D11RasterizerState> rasterizer;
        ComPtr<ID3D11BlendState> blend;
        ComPtr<ID3D11DepthStencilState> depth;
    };

    // 前置声明
    class D3D11Device;

    /// <summary>
    /// D3D11 GPU 计时器（timestamp + disjoint 查询）。
    /// </summary>
    /// <remarks>
    /// D3D11 的时间戳查询返回的是 GPU 时钟计数，必须配一个
    /// <c>D3D11_QUERY_DATA_TIMESTAMP_DISJOINT</c> 才知道频率、以及这一段是否
    /// 发生了降频/时钟漂移（Disjoint 为真时结果无意义，这里直接判定为"未就绪"）。
    /// </remarks>
    class D3D11GpuTimer final : public IGpuTimer
    {
    public:
        /// <summary>构造并创建三个查询对象。</summary>
        /// <param name="device">原生设备（持有引用）。</param>
        /// <param name="context">立即上下文（持有引用）。</param>
        D3D11GpuTimer(ComPtr<ID3D11Device> device, ComPtr<ID3D11DeviceContext> context)
            : context(std::move(context))
        {
            if (!device || !this->context) { return; }

            D3D11_QUERY_DESC disjointDesc{};
            disjointDesc.Query = D3D11_QUERY_TIMESTAMP_DISJOINT;
            device->CreateQuery(&disjointDesc, disjoint.ReleaseAndGetAddressOf());

            D3D11_QUERY_DESC timestampDesc{};
            timestampDesc.Query = D3D11_QUERY_TIMESTAMP;
            device->CreateQuery(&timestampDesc, beginQuery.ReleaseAndGetAddressOf());
            device->CreateQuery(&timestampDesc, endQuery.ReleaseAndGetAddressOf());
        }

        /// <summary>是否创建成功。</summary>
        /// <returns>三个查询都在返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return disjoint && beginQuery && endQuery;
        }

        /// <summary>记录起点。</summary>
        void Begin() override
        {
            if (!IsValid()) { return; }
            context->Begin(disjoint.Get());
            context->End(beginQuery.Get());
        }

        /// <summary>记录终点。</summary>
        void End() override
        {
            if (!IsValid()) { return; }
            context->End(endQuery.Get());
            context->End(disjoint.Get());
        }

        /// <summary>取区间耗时。</summary>
        /// <param name="nanoseconds">输出：纳秒。</param>
        /// <returns>就绪且有效返回 true。</returns>
        bool TryGetElapsedNanoseconds(UInt64& nanoseconds) override
        {
            if (!IsValid()) { return false; }

            // flags = 0 表示阻塞直到结果可用；这是"上一帧取结果"的典型用法。
            D3D11_QUERY_DATA_TIMESTAMP_DISJOINT disjointData{};
            if (context->GetData(disjoint.Get(), &disjointData, sizeof(disjointData), 0) != S_OK)
            {
                return false;
            }
            if (disjointData.Disjoint != 0 || disjointData.Frequency == 0) { return false; }

            UINT64 start = 0;
            UINT64 stop = 0;
            if (context->GetData(beginQuery.Get(), &start, sizeof(start), 0) != S_OK) { return false; }
            if (context->GetData(endQuery.Get(), &stop, sizeof(stop), 0) != S_OK) { return false; }
            if (stop < start) { return false; }

            const double seconds = static_cast<double>(stop - start) /
                                   static_cast<double>(disjointData.Frequency);
            nanoseconds = static_cast<UInt64>(seconds * 1.0e9);
            return true;
        }

    private:
        /// <summary>字段 <c>context</c>：保存所属类型的状态。</summary>
        ComPtr<ID3D11DeviceContext> context;
        /// <summary>字段 <c>disjoint</c>：保存所属类型的状态。</summary>
        ComPtr<ID3D11Query> disjoint;
        /// <summary>字段 <c>beginQuery</c>：保存所属类型的状态。</summary>
        ComPtr<ID3D11Query> beginQuery;
        /// <summary>字段 <c>endQuery</c>：保存所属类型的状态。</summary>
        ComPtr<ID3D11Query> endQuery;
    };

    /// <summary>D3D11 命令列表（包装立即上下文）。</summary>
    class D3D11CommandList final : public ICommandList
    {
    public:
        /// <summary>构造 <c>D3D11CommandList</c>：按参数初始化实例。</summary>
        /// <param name="device">输入参数 <c>device</c>。</param>
        /// <param name="context">输入参数 <c>context</c>。</param>
        D3D11CommandList(ComPtr<ID3D11Device> device, ComPtr<ID3D11DeviceContext> context) noexcept
            : nativeDevice(std::move(device))
            , context(std::move(context))
        {}

        /// <summary>函数 <c>NativeHandle</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] void* NativeHandle() const noexcept override
        {
            return const_cast<ID3D11DeviceContext*>(context.Get());
        }

        /// <summary>函数 <c>BeginRenderPass</c>：按参数完成对应操作。</summary>
        /// <param name="desc">输入参数 <c>desc</c>。</param>
        /// <returns>操作结果。</returns>
        void BeginRenderPass(const RenderPassDesc& desc) override
        {
            ID3D11RenderTargetView* rtv = nullptr;
            ID3D11DepthStencilView* dsv = nullptr;
            UInt32 width = 0;
            UInt32 height = 0;

            if (desc.ColorTarget != nullptr)
            {
                auto* texture = static_cast<D3D11Texture*>(
                    const_cast<ITexture*>(static_cast<const ITexture*>(desc.ColorTarget)));
                rtv = texture->RenderTargetView();
                width = texture->Desc().Width;
                height = texture->Desc().Height;
            }
            if (desc.DepthTarget != nullptr)
            {
                auto* texture = static_cast<D3D11Texture*>(
                    const_cast<ITexture*>(static_cast<const ITexture*>(desc.DepthTarget)));
                dsv = texture->DepthStencilView();
                if (width == 0) { width = texture->Desc().Width; }
                if (height == 0) { height = texture->Desc().Height; }
            }

            context->OMSetRenderTargets(1, rtv != nullptr ? &rtv : nullptr, dsv);
            if (desc.ClearColorTarget && rtv != nullptr)
            {
                const FLOAT color[4] = {desc.ClearColor.R, desc.ClearColor.G,
                                        desc.ClearColor.B, desc.ClearColor.A};
                context->ClearRenderTargetView(rtv, color);
            }
            if (desc.ClearDepth && dsv != nullptr)
            {
                context->ClearDepthStencilView(dsv, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL,
                                               desc.DepthValue, 0);
            }

            currentWidth = width;
            currentHeight = height;
            if (width > 0 && height > 0)
            {
                const D3D11_VIEWPORT viewport{0.0f, 0.0f,
                                              static_cast<FLOAT>(width), static_cast<FLOAT>(height),
                                              0.0f, 1.0f};
                context->RSSetViewports(1, &viewport);
                const D3D11_RECT scissor{0, 0, static_cast<LONG>(width), static_cast<LONG>(height)};
                context->RSSetScissorRects(1, &scissor);
            }
            inPass = true;
        }

        /// <summary>函数 <c>EndRenderPass</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void EndRenderPass() override
        {
            if (!inPass) { return; }
            context->OMSetRenderTargets(0, nullptr, nullptr);
            inPass = false;
        }

        /// <summary>函数 <c>SetPipeline</c>：按参数完成对应操作。</summary>
        /// <param name="pipeline">输入参数 <c>pipeline</c>。</param>
        /// <returns>操作结果。</returns>
        void SetPipeline(IPipeline* pipeline) override
        {
            if (pipeline == nullptr) { return; }
            auto* d3d = static_cast<D3D11Pipeline*>(pipeline);
            context->IASetInputLayout(d3d->InputLayout());
            context->IASetPrimitiveTopology(Detail::ToTopology(d3d->Desc().PrimitiveTopology));
            context->VSSetShader(d3d->VertexShader(), nullptr, 0);
            context->PSSetShader(d3d->PixelShader(), nullptr, 0);
            context->RSSetState(d3d->Rasterizer());
            const FLOAT blendFactor[4] = {0.0f, 0.0f, 0.0f, 0.0f};
            context->OMSetBlendState(d3d->Blend(), blendFactor, 0xFFFFFFFFu);
            context->OMSetDepthStencilState(d3d->Depth(), 0);
            currentPipeline = d3d;
        }

        /// <summary>函数 <c>SetViewport</c>：按参数完成对应操作。</summary>
        /// <param name="viewport">输入参数 <c>viewport</c>。</param>
        /// <returns>操作结果。</returns>
        void SetViewport(const Viewport& viewport) override
        {
            const D3D11_VIEWPORT native{viewport.X, viewport.Y, viewport.Width, viewport.Height,
                                        viewport.MinDepth, viewport.MaxDepth};
            context->RSSetViewports(1, &native);
        }

        /// <summary>函数 <c>SetScissor</c>：按参数完成对应操作。</summary>
        /// <param name="rect">输入参数 <c>rect</c>。</param>
        /// <returns>操作结果。</returns>
        void SetScissor(const RectI& rect) override
        {
            const D3D11_RECT native{rect.X, rect.Y, rect.Right(), rect.Bottom()};
            context->RSSetScissorRects(1, &native);
        }

        /// <summary>函数 <c>SetVertexBuffer</c>：按参数完成对应操作。</summary>
        /// <param name="buffer">输入参数 <c>buffer</c>。</param>
        /// <param name="offset">输入参数 <c>offset</c>。</param>
        /// <returns>操作结果。</returns>
        void SetVertexBuffer(IBuffer* buffer, UInt32 offset = 0) override
        {
            if (buffer == nullptr) { return; }
            auto* d3d = static_cast<D3D11Buffer*>(buffer);
            ID3D11Buffer* raw = d3d->Raw();
            const UINT stride = d3d->Desc().Stride;
            context->IASetVertexBuffers(0, 1, &raw, &stride, &offset);
        }

        /// <summary>函数 <c>SetIndexBuffer</c>：按参数完成对应操作。</summary>
        /// <param name="buffer">输入参数 <c>buffer</c>。</param>
        /// <param name="format">输入参数 <c>format</c>。</param>
        /// <returns>操作结果。</returns>
        void SetIndexBuffer(IBuffer* buffer, IndexFormat format) override
        {
            if (buffer == nullptr) { return; }
            auto* d3d = static_cast<D3D11Buffer*>(buffer);
            context->IASetIndexBuffer(d3d->Raw(),
                                      format == IndexFormat::UInt32 ? DXGI_FORMAT_R32_UINT
                                                                    : DXGI_FORMAT_R16_UINT,
                                      0);
        }

        /// <summary>函数 <c>SetConstantBuffer</c>：按参数完成对应操作。</summary>
        /// <param name="stage">输入参数 <c>stage</c>。</param>
        /// <param name="slot">输入参数 <c>slot</c>。</param>
        /// <param name="buffer">输入参数 <c>buffer</c>。</param>
        /// <returns>操作结果。</returns>
        void SetConstantBuffer(ShaderStage stage, UInt32 slot, IBuffer* buffer) override
        {
            auto* d3d = buffer != nullptr ? static_cast<D3D11Buffer*>(buffer) : nullptr;
            ID3D11Buffer* raw = d3d != nullptr ? d3d->Raw() : nullptr;
            if (stage == ShaderStage::Vertex)
            {
                context->VSSetConstantBuffers(slot, 1, &raw);
            }
            else if (stage == ShaderStage::Pixel)
            {
                context->PSSetConstantBuffers(slot, 1, &raw);
            }
        }

        /// <summary>函数 <c>SetTexture</c>：按参数完成对应操作。</summary>
        /// <param name="stage">输入参数 <c>stage</c>。</param>
        /// <param name="slot">输入参数 <c>slot</c>。</param>
        /// <param name="texture">输入参数 <c>texture</c>。</param>
        /// <returns>操作结果。</returns>
        void SetTexture(ShaderStage stage, UInt32 slot, ITexture* texture) override
        {
            auto* d3d = texture != nullptr ? static_cast<D3D11Texture*>(texture) : nullptr;
            ID3D11ShaderResourceView* view = d3d != nullptr ? d3d->ShaderView() : nullptr;
            if (stage == ShaderStage::Vertex)
            {
                context->VSSetShaderResources(slot, 1, &view);
            }
            else
            {
                context->PSSetShaderResources(slot, 1, &view);
            }
        }

        /// <summary>函数 <c>SetSampler</c>：按参数完成对应操作。</summary>
        /// <param name="stage">输入参数 <c>stage</c>。</param>
        /// <param name="slot">输入参数 <c>slot</c>。</param>
        /// <param name="sampler">输入参数 <c>sampler</c>。</param>
        /// <returns>操作结果。</returns>
        void SetSampler(ShaderStage stage, UInt32 slot, const SamplerDesc& sampler) override
        {
            ID3D11SamplerState* state = ResolveSampler(sampler);
            if (state == nullptr) { return; }
            if (stage == ShaderStage::Vertex)
            {
                context->VSSetSamplers(slot, 1, &state);
            }
            else
            {
                context->PSSetSamplers(slot, 1, &state);
            }
        }

        /// <summary>把结构化缓冲绑定为 SRV（计算管线读）。</summary>
        /// <param name="stage">阶段。</param>
        /// <param name="slot">槽位。</param>
        /// <param name="buffer">缓冲。</param>
        void SetShaderResourceBuffer(ShaderStage stage, UInt32 slot, IBuffer* buffer) override
        {
            auto* impl = static_cast<D3D11Buffer*>(buffer);
            if (impl == nullptr || impl->Raw() == nullptr)
            {
                return;
            }
            if (srvViews[slot] == nullptr)
            {
                D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};
                srvDesc.Format = DXGI_FORMAT_UNKNOWN;
                srvDesc.ViewDimension = D3D11_SRV_DIMENSION_BUFFEREX;
                srvDesc.BufferEx.FirstElement = 0;
                srvDesc.BufferEx.NumElements =
                    static_cast<UINT>(impl->Desc().Stride != 0
                                          ? impl->Desc().Size / impl->Desc().Stride
                                          : impl->Desc().Size);
                nativeDevice->CreateShaderResourceView(impl->Raw(), &srvDesc,
                                                       srvViews[slot].ReleaseAndGetAddressOf());
            }
            ID3D11ShaderResourceView* view = srvViews[slot].Get();
            if (stage == ShaderStage::Vertex)
            {
                context->VSSetShaderResources(slot, 1, &view);
            }
            else
            {
                context->CSSetShaderResources(slot, 1, &view);
            }
        }

        /// <summary>把缓冲绑定为 UAV（计算管线写）。</summary>
        /// <param name="slot">槽位。</param>
        /// <param name="buffer">缓冲。</param>
        void SetUnorderedAccessBuffer(UInt32 slot, IBuffer* buffer) override
        {
            auto* impl = static_cast<D3D11Buffer*>(buffer);
            if (impl == nullptr || impl->Raw() == nullptr)
            {
                return;
            }
            if (uavViews[slot] == nullptr)
            {
                D3D11_UNORDERED_ACCESS_VIEW_DESC uavDesc{};
                uavDesc.Format = DXGI_FORMAT_UNKNOWN;
                uavDesc.ViewDimension = D3D11_UAV_DIMENSION_BUFFER;
                uavDesc.Buffer.FirstElement = 0;
                uavDesc.Buffer.NumElements =
                    static_cast<UINT>(impl->Desc().Stride != 0
                                          ? impl->Desc().Size / impl->Desc().Stride
                                          : impl->Desc().Size);
                nativeDevice->CreateUnorderedAccessView(
                    impl->Raw(), &uavDesc, uavViews[slot].ReleaseAndGetAddressOf());
            }
            ID3D11UnorderedAccessView* view = uavViews[slot].Get();
            context->CSSetUnorderedAccessViews(slot, 1, &view, nullptr);
        }

        /// <summary>计算 Dispatch（context->Dispatch）。</summary>
        /// <param name="x">X 组数。</param>
        /// <param name="y">Y 组数。</param>
        /// <param name="z">Z 组数。</param>
        void Dispatch(UInt32 x, UInt32 y, UInt32 z) override
        {
            context->Dispatch(x, y, z);
        }

        /// <summary>整块缓冲拷贝（ID3D11DeviceContext::CopyResource）。</summary>
        /// <param name="destination">目标缓冲。</param>
        /// <param name="source">源缓冲。</param>
        void CopyBuffer(IBuffer* destination, IBuffer* source) override
        {
            auto* destinationImpl = static_cast<D3D11Buffer*>(destination);
            auto* sourceImpl = static_cast<D3D11Buffer*>(source);
            context->CopyResource(destinationImpl->Raw(), sourceImpl->Raw());
        }

        /// <summary>函数 <c>Draw</c>：按参数完成对应操作。</summary>
        /// <param name="vertexCount">输入参数 <c>vertexCount</c>。</param>
        /// <param name="firstVertex">输入参数 <c>firstVertex</c>。</param>
        /// <returns>操作结果。</returns>
        void Draw(UInt32 vertexCount, UInt32 firstVertex = 0) override
        {
            if (!inPass || vertexCount == 0) { return; }
            context->Draw(vertexCount, firstVertex);
        }

        /// <summary>函数 <c>DrawIndexed</c>：按参数完成对应操作。</summary>
        /// <param name="indexCount">输入参数 <c>indexCount</c>。</param>
        /// <param name="firstIndex">输入参数 <c>firstIndex</c>。</param>
        /// <param name="baseVertex">输入参数 <c>baseVertex</c>。</param>
        /// <returns>操作结果。</returns>
        void DrawIndexed(UInt32 indexCount, UInt32 firstIndex = 0, Int32 baseVertex = 0) override
        {
            if (!inPass || indexCount == 0) { return; }
            context->DrawIndexed(indexCount, firstIndex, baseVertex);
        }

        /// <summary>函数 <c>CopyTexture</c>：按参数完成对应操作。</summary>
        /// <param name="destination">输入参数 <c>destination</c>。</param>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <returns>操作结果。</returns>
        void CopyTexture(ITexture* destination, ITexture* source) override
        {
            if (destination == nullptr || source == nullptr) { return; }
            auto* dst = static_cast<D3D11Texture*>(destination);
            auto* src = static_cast<D3D11Texture*>(source);
            context->CopyResource(dst->Raw(), src->Raw());
        }

        /// <summary>函数 <c>Flush</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void Flush() override { context->Flush(); }

        /// <summary>原生上下文（供交换链 Present 使用）。</summary>
        /// <returns>指针。</returns>
        [[nodiscard]] ID3D11DeviceContext* Context() const noexcept { return context.Get(); }

    private:
        /// <summary>按需创建并缓存采样器状态（同一命令列表内复用）。</summary>
        /// <param name="sampler">描述。</param>
        /// <returns>原生状态；失败返回 nullptr。</returns>
        ID3D11SamplerState* ResolveSampler(const SamplerDesc& sampler)
        {
            const UInt32 key = (sampler.Linear ? 1u : 0u) | (sampler.RepeatU ? 2u : 0u) |
                               (sampler.RepeatV ? 4u : 0u);
            for (auto& entry : samplerCache)
            {
                if (entry.first == key) { return entry.second.Get(); }
            }

            D3D11_SAMPLER_DESC native{};
            native.Filter = sampler.Linear ? D3D11_FILTER_MIN_MAG_MIP_LINEAR
                                            : D3D11_FILTER_MIN_MAG_MIP_POINT;
            native.AddressU = sampler.RepeatU ? D3D11_TEXTURE_ADDRESS_WRAP : D3D11_TEXTURE_ADDRESS_CLAMP;
            native.AddressV = sampler.RepeatV ? D3D11_TEXTURE_ADDRESS_WRAP : D3D11_TEXTURE_ADDRESS_CLAMP;
            native.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
            native.ComparisonFunc = D3D11_COMPARISON_NEVER;
            native.MinLOD = 0.0f;
            native.MaxLOD = D3D11_FLOAT32_MAX;
            native.MaxAnisotropy = sampler.MaxAnisotropy == 0 ? 1u : sampler.MaxAnisotropy;
            ComPtr<ID3D11SamplerState> state;
            if (FAILED(nativeDevice->CreateSamplerState(&native, state.ReleaseAndGetAddressOf())))
            {
                return nullptr;
            }
            samplerCache.push_back({key, state});
            return state.Get();
        }

        ComPtr<ID3D11Device> nativeDevice;
        /// <summary>SRV 视图缓存（每槽一个，惰性创建）。</summary>
        ComPtr<ID3D11ShaderResourceView> srvViews[8];
        /// <summary>UAV 视图缓存（每槽一个，惰性创建）。</summary>
        ComPtr<ID3D11UnorderedAccessView> uavViews[8];
        ComPtr<ID3D11DeviceContext> context;
        std::vector<std::pair<UInt32, ComPtr<ID3D11SamplerState>>> samplerCache;
        D3D11Pipeline* currentPipeline = nullptr;
        UInt32 currentWidth = 0;
        UInt32 currentHeight = 0;
        bool inPass = false;
    };

    /// <summary>D3D11 交换链。</summary>
    /// <remarks>
    /// flip-model 交换链的 Resize 必须先释放全部后台缓冲引用再 ResizeBuffers，
    /// 否则 DXGI 返回 DXGI_ERROR_INVALID_CALL。这里把"释放 + 重建包装"封在内部，
    /// 对外只暴露 Resize(w,h)，调用方无需关心视图生命周期。
    /// </remarks>
    class D3D11SwapChain final : public ISwapChain
    {
    public:
        /// <summary>构造 <c>D3D11SwapChain</c>：按参数初始化实例。</summary>
        /// <param name="device">输入参数 <c>device</c>。</param>
        /// <param name="swapChain">输入参数 <c>swapChain</c>。</param>
        /// <param name="backBuffer">输入参数 <c>backBuffer</c>。</param>
        /// <param name="width">输入参数 <c>width</c>。</param>
        /// <param name="height">输入参数 <c>height</c>。</param>
        D3D11SwapChain(ComPtr<ID3D11Device> device, ComPtr<IDXGISwapChain1> swapChain,
                       ComPtr<ID3D11Texture2D> backBuffer, UInt32 width, UInt32 height) noexcept
            : device(std::move(device))
            , swapChain(std::move(swapChain))
            , backBuffer(std::move(backBuffer))
            , width(width)
            , height(height)
        {
            WrapBackBuffer();
        }

        /// <summary>函数 <c>Present</c>：按参数完成对应操作。</summary>
        /// <param name="vsync">输入参数 <c>vsync</c>。</param>
        /// <returns>操作结果。</returns>
        void Present(bool vsync = true) override
        {
            if (swapChain.Get() != nullptr) { swapChain->Present(vsync ? 1u : 0u, 0); }
        }

        /// <summary>函数 <c>Resize</c>：按参数完成对应操作。</summary>
        /// <param name="newWidth">输入参数 <c>newWidth</c>。</param>
        /// <param name="newHeight">输入参数 <c>newHeight</c>。</param>
        /// <returns>操作结果。</returns>
        void Resize(UInt32 newWidth, UInt32 newHeight) override
        {
            if (swapChain.Get() == nullptr || newWidth == 0 || newHeight == 0) { return; }
            if (newWidth == width && newHeight == height) { return; }

            // 1) 释放所有指向后台缓冲的引用（RTV 包装 + 纹理本身）。
            backBufferView.Reset();
            backBuffer.Reset();

            // 2) 调整缓冲。格式 / 缓冲数必须与创建时一致。
            const HRESULT hr = swapChain->ResizeBuffers(0, newWidth, newHeight,
                                                        DXGI_FORMAT_UNKNOWN, 0);
            if (FAILED(hr))
            {
                Runtime::ThrowHelper::Throw<GraphicsException>(String("IDXGISwapChain::ResizeBuffers failed (") +
                                            FormatErrorCode(static_cast<Int32>(hr)) + String(")"),
                                        static_cast<Int32>(hr));
            }

            // 3) 重新取后台缓冲并建视图。
            width = newWidth;
            height = newHeight;
            Detail::ThrowIfFailed(swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D),
                                                       reinterpret_cast<void**>(backBuffer.ReleaseAndGetAddressOf())),
                                  "IDXGISwapChain::GetBuffer");
            WrapBackBuffer();
        }

        /// <summary>函数 <c>BackBuffer</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] ITexture* BackBuffer() override { return backBufferView.Get(); }
        /// <summary>函数 <c>Width</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UInt32 Width() const noexcept override { return width; }
        /// <summary>函数 <c>Height</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UInt32 Height() const noexcept override { return height; }

        /// <summary>原生交换链。</summary>
        /// <returns>指针。</returns>
        [[nodiscard]] IDXGISwapChain1* Raw() const noexcept { return swapChain.Get(); }

    private:
        /// <summary>为当前后台缓冲建立渲染目标视图。</summary>
        void WrapBackBuffer()
        {
            TextureDesc desc = TextureDesc::Texture2D(width, height, Format::Bgra8Unorm,
                                                      TextureKind::RenderTarget);
            auto texture = MakeRef<D3D11Texture>(backBuffer, desc);
            ComPtr<ID3D11RenderTargetView> rtv;
            Detail::ThrowIfFailed(device->CreateRenderTargetView(texture->Raw(), nullptr, rtv.ReleaseAndGetAddressOf()),
                                  "ID3D11Device::CreateRenderTargetView(swapchain)");
            texture->BindViews(ComPtr<ID3D11ShaderResourceView>(), std::move(rtv),
                               ComPtr<ID3D11DepthStencilView>());
            backBufferView = std::move(texture);
        }

        ComPtr<ID3D11Device> device;
        ComPtr<IDXGISwapChain1> swapChain;
        ComPtr<ID3D11Texture2D> backBuffer;
        Ref<D3D11Texture> backBufferView;
        UInt32 width = 0;
        UInt32 height = 0;
    };

    // ========================================================================
    //  设备
    // ========================================================================

    /// <summary>Direct3D 11 设备。</summary>
    class D3D11Device final : public IGraphicsDevice
    {
    public:
        /// <summary>构造 <c>D3D11Device</c>：按参数初始化实例。</summary>
        /// <param name="device">输入参数 <c>device</c>。</param>
        /// <param name="context">输入参数 <c>context</c>。</param>
        /// <param name="info">输入参数 <c>info</c>。</param>
        D3D11Device(ComPtr<ID3D11Device> device, ComPtr<ID3D11DeviceContext> context,
                    AdapterInfo info) noexcept
            : device(std::move(device))
            , context(std::move(context))
            , info(std::move(info))
        {}

        /// <summary>析构：先解除上下文绑定再释放设备。</summary>
        /// <remarks>
        /// 直接 Release 一个"状态仍然绑着资源"的立即上下文，会让某些驱动在
        /// 销毁路径上访问已经释放的视图（表现为进程退出/切换设备时的偶发崩溃，
        /// 且与堆布局相关、极难复现）。ClearState + Flush 是 D3D11 的标准清理顺序。
        /// </remarks>
        ~D3D11Device() override
        {
            if (context)
            {
                context->ClearState();
                context->Flush();
            }
        }

        /// <summary>函数 <c>Info</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const AdapterInfo& Info() const noexcept override { return info; }
        /// <summary>函数 <c>BackendName</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const char* BackendName() const noexcept override { return "Direct3D 11"; }

        /// <summary>函数 <c>CreateBuffer</c>：按参数完成对应操作。</summary>
        /// <param name="desc">输入参数 <c>desc</c>。</param>
        /// <param name="initialData">输入参数 <c>initialData</c>。</param>
        /// <returns>操作结果。</returns>
        Ref<IBuffer> CreateBuffer(const BufferDesc& desc, const void* initialData = nullptr) override
        {
            D3D11_BUFFER_DESC native{};
            native.ByteWidth = static_cast<UINT>(desc.Size);
            native.Usage = desc.Dynamic ? D3D11_USAGE_DYNAMIC : D3D11_USAGE_DEFAULT;
            native.CPUAccessFlags = desc.Dynamic ? D3D11_CPU_ACCESS_WRITE : 0;
            native.MiscFlags = desc.Kind == BufferKind::Structured ||
                                       desc.Kind == BufferKind::UnorderedAccess
                                   ? D3D11_RESOURCE_MISC_BUFFER_STRUCTURED
                                   : 0;
            switch (desc.Kind)
            {
            case BufferKind::Vertex:     native.BindFlags = D3D11_BIND_VERTEX_BUFFER; break;
            case BufferKind::Index:      native.BindFlags = D3D11_BIND_INDEX_BUFFER; break;
            case BufferKind::Constant:   native.BindFlags = D3D11_BIND_CONSTANT_BUFFER; break;
            case BufferKind::Structured: native.BindFlags = D3D11_BIND_SHADER_RESOURCE; break;
            case BufferKind::UnorderedAccess:
                native.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS;
                break;
            case BufferKind::Readback:
                native.BindFlags = 0;
                native.Usage = D3D11_USAGE_STAGING;
                native.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
                break;
            default: native.BindFlags = 0; break;
            }
            if (desc.Kind == BufferKind::Structured ||
                desc.Kind == BufferKind::UnorderedAccess)
            {
                native.StructureByteStride = desc.Stride;
            }

            D3D11_SUBRESOURCE_DATA data{};
            data.pSysMem = initialData;
            ComPtr<ID3D11Buffer> buffer;
            const HRESULT hr = device->CreateBuffer(&native, initialData != nullptr ? &data : nullptr,
                                                    buffer.ReleaseAndGetAddressOf());
            Detail::ThrowIfFailed(hr, "ID3D11Device::CreateBuffer");

            auto result = MakeRef<D3D11Buffer>(std::move(buffer), desc);
            result->BindContext(context.Get());
            return result;
        }

        /// <summary>函数 <c>CreateTexture</c>：按参数完成对应操作。</summary>
        /// <param name="desc">输入参数 <c>desc</c>。</param>
        /// <param name="initialData">输入参数 <c>initialData</c>。</param>
        /// <returns>操作结果。</returns>
        Ref<ITexture> CreateTexture(const TextureDesc& desc, const void* initialData = nullptr) override
        {
            D3D11_TEXTURE2D_DESC native{};
            native.Width = desc.Width;
            native.Height = desc.Height;
            native.MipLevels = desc.MipLevels;
            native.ArraySize = 1;
            native.Format = Detail::ToDxgi(desc.PixelFormat);
            native.SampleDesc.Count = desc.SampleCount == 0 ? 1u : desc.SampleCount;
            native.SampleDesc.Quality = 0;
            native.Usage = D3D11_USAGE_DEFAULT;
            native.CPUAccessFlags = 0;

            switch (desc.Kind)
            {
            case TextureKind::ShaderResource:
                native.BindFlags = D3D11_BIND_SHADER_RESOURCE;
                break;
            case TextureKind::RenderTarget:
                native.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
                break;
            case TextureKind::DepthStencil:
                native.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
                break;
            case TextureKind::Readback:
                native.BindFlags = 0;
                native.Usage = D3D11_USAGE_STAGING;
                native.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
                break;
            default:
                native.BindFlags = D3D11_BIND_SHADER_RESOURCE;
                break;
            }

            D3D11_SUBRESOURCE_DATA data{};
            data.pSysMem = initialData;
            data.SysMemPitch = desc.RowPitch();

            ComPtr<ID3D11Texture2D> texture;
            Detail::ThrowIfFailed(device->CreateTexture2D(&native,
                                                          initialData != nullptr ? &data : nullptr,
                                                          texture.ReleaseAndGetAddressOf()),
                                  "ID3D11Device::CreateTexture2D");

            auto result = MakeRef<D3D11Texture>(std::move(texture), desc);

            ComPtr<ID3D11ShaderResourceView> srv;
            if ((native.BindFlags & D3D11_BIND_SHADER_RESOURCE) != 0)
            {
                D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};
                srvDesc.Format = native.Format;
                if (native.SampleDesc.Count > 1)
                {
                    // 多重采样纹理的 SRV 维度是 TEXTURE2DMS，用 TEXTURE2D 会失败
                    // （也读不到 .Texture2D 的 mip 字段）。
                    srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DMS;
                }
                else
                {
                    srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
                    srvDesc.Texture2D.MipLevels = desc.MipLevels;
                }
                if (FAILED(device->CreateShaderResourceView(result->Raw(), &srvDesc, srv.ReleaseAndGetAddressOf())))
                {
                    srv.Reset();
                }
            }

            ComPtr<ID3D11RenderTargetView> rtv;
            if ((native.BindFlags & D3D11_BIND_RENDER_TARGET) != 0)
            {
                Detail::ThrowIfFailed(device->CreateRenderTargetView(result->Raw(), nullptr, rtv.ReleaseAndGetAddressOf()),
                                      "ID3D11Device::CreateRenderTargetView");
            }

            ComPtr<ID3D11DepthStencilView> dsv;
            if ((native.BindFlags & D3D11_BIND_DEPTH_STENCIL) != 0)
            {
                Detail::ThrowIfFailed(device->CreateDepthStencilView(result->Raw(), nullptr, dsv.ReleaseAndGetAddressOf()),
                                      "ID3D11Device::CreateDepthStencilView");
            }

            result->BindViews(std::move(srv), std::move(rtv), std::move(dsv));
            return result;
        }

        /// <summary>函数 <c>CreateShader</c>：按参数完成对应操作。</summary>
        /// <param name="stage">输入参数 <c>stage</c>。</param>
        /// <param name="bytecode">输入参数 <c>bytecode</c>。</param>
        /// <param name="size">输入参数 <c>size</c>。</param>
        /// <returns>操作结果。</returns>
        Ref<IShader> CreateShader(ShaderStage stage, const void* bytecode, SizeType size) override
        {
            auto blob = MakeBlob(bytecode, size);
            return CreateShaderFromBlob(stage, std::move(blob));
        }

        /// <summary>函数 <c>CompileShader</c>：按参数完成对应操作。</summary>
        /// <param name="stage">输入参数 <c>stage</c>。</param>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="entryPoint">输入参数 <c>entryPoint</c>。</param>
        /// <param name="profile">输入参数 <c>profile</c>。</param>
        /// <param name="errorText">输入参数 <c>errorText</c>。</param>
        /// <returns>操作结果。</returns>
        Ref<IShader> CompileShader(ShaderStage stage, const char* source,
                                   const char* entryPoint, const char* profile,
                                   String* errorText = nullptr) override
        {
            UINT flags = D3DCOMPILE_ENABLE_STRICTNESS;
        #if defined(_DEBUG)
            flags |= D3DCOMPILE_DEBUG;
        #else
            flags |= D3DCOMPILE_OPTIMIZATION_LEVEL3;
        #endif
            ComPtr<ID3DBlob> blob;
            ComPtr<ID3DBlob> errors;
            const HRESULT hr = D3DCompile(source, std::strlen(source), nullptr, nullptr, nullptr,
                                          entryPoint, profile, flags, 0,
                                          blob.ReleaseAndGetAddressOf(), errors.ReleaseAndGetAddressOf());
            if (FAILED(hr))
            {
                if (errorText != nullptr && errors)
                {
                    *errorText = String(static_cast<const char*>(errors->GetBufferPointer()));
                }
                return Ref<IShader>();
            }
            if (errorText != nullptr) { errorText->Clear(); }
            return CreateShaderFromBlob(stage, std::move(blob));
        }

        /// <summary>函数 <c>CreatePipeline</c>：按参数完成对应操作。</summary>
        /// <param name="desc">输入参数 <c>desc</c>。</param>
        /// <returns>操作结果。</returns>
        Ref<IPipeline> CreatePipeline(const PipelineDesc& desc) override
        {
            auto* vertex = static_cast<D3D11Shader*>(const_cast<void*>(desc.VertexShader));
            auto* pixel = static_cast<D3D11Shader*>(const_cast<void*>(desc.PixelShader));
            if (vertex == nullptr || pixel == nullptr)
            {
                Runtime::ThrowHelper::Throw<GraphicsException>(String("CreatePipeline requires both vertex and pixel shaders"));
            }

            ComPtr<ID3D11InputLayout> layout;
            if (!desc.Layout.empty())
            {
                std::vector<D3D11_INPUT_ELEMENT_DESC> elements;
                elements.reserve(desc.Layout.size());
                for (const auto& item : desc.Layout)
                {
                    D3D11_INPUT_ELEMENT_DESC native{};
                    native.SemanticName = item.Semantic;
                    native.SemanticIndex = item.SemanticIndex;
                    native.Format = Detail::ToDxgi(item.ElementFormat);
                    native.InputSlot = item.Slot;
                    native.AlignedByteOffset = item.Offset;
                    native.InputSlotClass = item.Slot == 0 ? D3D11_INPUT_PER_VERTEX_DATA
                                                          : D3D11_INPUT_PER_INSTANCE_DATA;
                    native.InstanceDataStepRate = item.Slot == 0 ? 0u : 1u;
                    elements.push_back(native);
                }
                Detail::ThrowIfFailed(
                    device->CreateInputLayout(elements.data(), static_cast<UINT>(elements.size()),
                                              vertex->Bytecode()->GetBufferPointer(),
                                              vertex->Bytecode()->GetBufferSize(),
                                              layout.ReleaseAndGetAddressOf()),
                    "ID3D11Device::CreateInputLayout");
            }

            D3D11_RASTERIZER_DESC rasterizer{};
            rasterizer.FillMode = D3D11_FILL_SOLID;
            rasterizer.CullMode = desc.Cull == CullMode::Back   ? D3D11_CULL_BACK
                                  : desc.Cull == CullMode::Front ? D3D11_CULL_FRONT
                                                                 : D3D11_CULL_NONE;
            rasterizer.FrontCounterClockwise = 0;
            rasterizer.DepthBias = 0;
            rasterizer.DepthBiasClamp = 0.0f;
            rasterizer.SlopeScaledDepthBias = 0.0f;
            rasterizer.DepthClipEnable = 1;
            rasterizer.ScissorEnable = 1;
            rasterizer.MultisampleEnable = 0;
            rasterizer.AntialiasedLineEnable = 0;
            ComPtr<ID3D11RasterizerState> rasterizerState;
            Detail::ThrowIfFailed(device->CreateRasterizerState(&rasterizer, rasterizerState.ReleaseAndGetAddressOf()),
                                  "ID3D11Device::CreateRasterizerState");

            D3D11_BLEND_DESC blend{};
            blend.AlphaToCoverageEnable = desc.AlphaToCoverage ? 1 : 0;
            blend.IndependentBlendEnable = 0;
            auto& target = blend.RenderTarget[0];
            target.BlendEnable = desc.Blend != BlendMode::Opaque ? 1 : 0;
            target.SrcBlend = Detail::ToBlend(desc.Blend);
            target.DestBlend = desc.Blend == BlendMode::Additive ? D3D11_BLEND_ONE
                                                                 : D3D11_BLEND_INV_SRC_ALPHA;
            target.BlendOp = D3D11_BLEND_OP_ADD;
            target.SrcBlendAlpha = D3D11_BLEND_ONE;
            target.DestBlendAlpha = desc.Blend == BlendMode::Additive ? D3D11_BLEND_ONE
                                                                      : D3D11_BLEND_INV_SRC_ALPHA;
            target.BlendOpAlpha = D3D11_BLEND_OP_ADD;
            target.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
            ComPtr<ID3D11BlendState> blendState;
            Detail::ThrowIfFailed(device->CreateBlendState(&blend, blendState.ReleaseAndGetAddressOf()),
                                  "ID3D11Device::CreateBlendState");

            D3D11_DEPTH_STENCIL_DESC depth{};
            depth.DepthEnable = desc.DepthTest ? 1 : 0;
            depth.DepthWriteMask = desc.DepthWrite ? D3D11_DEPTH_WRITE_MASK_ALL
                                                   : D3D11_DEPTH_WRITE_MASK_ZERO;
            depth.DepthFunc = Detail::ToComparison(desc.DepthFunction);
            depth.StencilEnable = 0;
            ComPtr<ID3D11DepthStencilState> depthState;
            Detail::ThrowIfFailed(device->CreateDepthStencilState(&depth, depthState.ReleaseAndGetAddressOf()),
                                  "ID3D11Device::CreateDepthStencilState");

            // NativeHandle() 返回的是**借用**引用，构造管线时必须自己 AddRef，
            // 否则管线存活期可能超过原 IShader，留下悬垂指针。
            auto* rawVertex = static_cast<ID3D11VertexShader*>(vertex->NativeHandle());
            auto* rawPixel = static_cast<ID3D11PixelShader*>(pixel->NativeHandle());
            rawVertex->AddRef();
            rawPixel->AddRef();
            ComPtr<ID3D11VertexShader> vertexShader(rawVertex);
            ComPtr<ID3D11PixelShader> pixelShader(rawPixel);

            return MakeRef<D3D11Pipeline>(desc, std::move(vertexShader), std::move(pixelShader),
                                          std::move(layout), std::move(rasterizerState),
                                          std::move(blendState), std::move(depthState));
        }

        /// <summary>函数 <c>CreateCommandList</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        Ref<ICommandList> CreateCommandList() override
        {
            return MakeRef<D3D11CommandList>(device, context);
        }

        /// <summary>函数 <c>CreateSwapChain</c>：按参数完成对应操作。</summary>
        /// <param name="nativeWindow">输入参数 <c>nativeWindow</c>。</param>
        /// <param name="width">输入参数 <c>width</c>。</param>
        /// <param name="height">输入参数 <c>height</c>。</param>
        /// <returns>操作结果。</returns>
        Ref<ISwapChain> CreateSwapChain(void* nativeWindow, UInt32 width, UInt32 height) override
        {
            if (nativeWindow == nullptr)
            {
                Runtime::ThrowHelper::Throw<GraphicsException>(String("CreateSwapChain requires a valid window handle"));
            }
            ComPtr<IDXGIDevice> dxgiDevice;
            ComPtr<IDXGIAdapter> adapter;
            ComPtr<IDXGIFactory2> factory;
            Detail::ThrowIfFailed(device->QueryInterface(__uuidof(IDXGIDevice),
                                                         reinterpret_cast<void**>(dxgiDevice.ReleaseAndGetAddressOf())),
                                  "ID3D11Device -> IDXGIDevice");
            Detail::ThrowIfFailed(dxgiDevice->GetAdapter(adapter.ReleaseAndGetAddressOf()), "IDXGIDevice::GetAdapter");
            Detail::ThrowIfFailed(adapter->GetParent(__uuidof(IDXGIFactory2),
                                                     reinterpret_cast<void**>(factory.ReleaseAndGetAddressOf())),
                                  "IDXGIAdapter -> IDXGIFactory2");

            DXGI_SWAP_CHAIN_DESC1 desc{};
            desc.Width = width;
            desc.Height = height;
            desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
            desc.SampleDesc.Count = 1;
            desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
            desc.BufferCount = 2;
            desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
            desc.AlphaMode = DXGI_ALPHA_MODE_IGNORE;

            ComPtr<IDXGISwapChain1> swapChain;
            Detail::ThrowIfFailed(
                factory->CreateSwapChainForHwnd(device.Get(), static_cast<HWND>(nativeWindow),
                                                &desc, nullptr, nullptr, swapChain.ReleaseAndGetAddressOf()),
                "IDXGIFactory::CreateSwapChainForHwnd");

            ComPtr<ID3D11Texture2D> backBuffer;
            Detail::ThrowIfFailed(swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D),
                                                       reinterpret_cast<void**>(backBuffer.ReleaseAndGetAddressOf())),
                                  "IDXGISwapChain::GetBuffer");

            return MakeRef<D3D11SwapChain>(device, std::move(swapChain), std::move(backBuffer),
                                           width, height);
        }

        /// <summary>函数 <c>ReadTexture</c>：按参数完成对应操作。</summary>
        /// <param name="texture">输入参数 <c>texture</c>。</param>
        /// <param name="pixels">输入参数 <c>pixels</c>。</param>
        /// <returns>操作结果。</returns>
        bool ReadTexture(ITexture* texture, std::vector<UInt8>& pixels) override
        {
            if (texture == nullptr) { return false; }
            auto* source = static_cast<D3D11Texture*>(texture);
            const TextureDesc& desc = source->Desc();
            const UInt32 bytesPerPixel = BytesPerPixel(desc.PixelFormat);
            if (desc.Width == 0 || desc.Height == 0 || bytesPerPixel == 0) { return false; }

            // 回读纹理按需重建（同一设备上复用，避免每次读回都分配 GPU 内存）。
            if (!readbackTexture || readbackWidth != desc.Width || readbackHeight != desc.Height ||
                readbackFormat != desc.PixelFormat)
            {
                const TextureDesc stagingDesc =
                    TextureDesc::Texture2D(desc.Width, desc.Height, desc.PixelFormat, TextureKind::Readback);
                readbackTexture = CreateTexture(stagingDesc);
                readbackWidth = desc.Width;
                readbackHeight = desc.Height;
                readbackFormat = desc.PixelFormat;
            }

            D3D11Texture* staging = static_cast<D3D11Texture*>(readbackTexture.Get());
            if (source->Desc().SampleCount > 1)
            {
                // CopyResource 不支持多重采样源（维度必须一致），必须先解析。
                // 这里就地解析到 1 采样的 staging 纹理，调用方看到的仍是普通 RGBA。
                context->ResolveSubresource(staging->Raw(), 0, source->Raw(), 0,
                                            Detail::ToDxgi(desc.PixelFormat));
            }
            else
            {
                context->CopyResource(staging->Raw(), source->Raw());
            }

            D3D11_MAPPED_SUBRESOURCE mapped{};
            if (FAILED(context->Map(staging->Raw(), 0, D3D11_MAP_READ, 0, &mapped)))
            {
                return false;
            }

            pixels.resize(static_cast<SizeType>(desc.Width) * desc.Height * 4u);
            const auto* row = static_cast<const UInt8*>(mapped.pData);
            for (UInt32 y = 0; y < desc.Height; ++y)
            {
                const UInt8* sourceRow = row + static_cast<SizeType>(y) * mapped.RowPitch;
                UInt8* destination = pixels.data() + static_cast<SizeType>(y) * desc.Width * 4u;
                ConvertRow(sourceRow, destination, desc.Width, desc.PixelFormat);
            }

            context->Unmap(staging->Raw(), 0);
            return true;
        }

        /// <summary>查询后端能力。</summary>
        /// <param name="feature">能力项。</param>
        /// <returns>D3D11 支持的能力。</returns>
        [[nodiscard]] bool SupportsFeature(Feature feature) const noexcept override
        {
            switch (feature)
            {
            case Feature::TextureCopy:
            case Feature::GpuTiming:
            case Feature::MultisampleTargets:
            case Feature::SwapChain:
                return true;
            case Feature::ComputeShaders:
            default:
                // 本层没有暴露 UAV / 计算管线，如实回答 false。
                return false;
            }
        }

        /// <summary>解析多重采样目标到单采样目标。</summary>
        /// <param name="destination">目标（单采样）。</param>
        /// <param name="source">源（多重采样）。</param>
        /// <returns>成功返回 true。</returns>
        bool ResolveTexture(ITexture* destination, ITexture* source) override
        {
            if (destination == nullptr || source == nullptr) { return false; }
            auto* target = static_cast<D3D11Texture*>(destination);
            auto* origin = static_cast<D3D11Texture*>(source);
            if (origin->Desc().SampleCount <= 1) { return false; }
            if (target->Desc().Width != origin->Desc().Width ||
                target->Desc().Height != origin->Desc().Height)
            {
                return false;   // ResolveSubresource 要求同尺寸
            }
            context->ResolveSubresource(target->Raw(), 0, origin->Raw(), 0,
                                        Detail::ToDxgi(origin->Desc().PixelFormat));
            return true;
        }

        /// <summary>创建 GPU 计时器。</summary>
        /// <returns>计时器；查询创建失败时为空。</returns>
        Ref<IGpuTimer> CreateGpuTimer() override
        {
            auto timer = MakeRef<D3D11GpuTimer>(device, context);
            if (!timer->IsValid()) { return Ref<IGpuTimer>(); }
            return timer;
        }

        /// <summary>函数 <c>WaitForIdle</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void WaitForIdle() override
        {
            D3D11_QUERY_DESC desc{};
            desc.Query = D3D11_QUERY_EVENT;
            ComPtr<ID3D11Query> query;
            if (FAILED(device->CreateQuery(&desc, query.ReleaseAndGetAddressOf()))) { return; }
            context->End(query.Get());
            while (context->GetData(query.Get(), nullptr, 0, 0) == S_FALSE)
            {
                // 等待 GPU 完成；D3D11 的事件查询在 CPU 上空转等待。
                ::Sleep(0);
            }
        }

        /// <summary>原生设备。</summary>
        /// <returns>指针。</returns>
        [[nodiscard]] ID3D11Device* Raw() const noexcept { return device.Get(); }

        /// <summary>原生上下文。</summary>
        /// <returns>指针。</returns>
        [[nodiscard]] ID3D11DeviceContext* RawContext() const noexcept { return context.Get(); }

    private:
        /// <summary>创建字节码 blob。</summary>
        ComPtr<ID3DBlob> MakeBlob(const void* data, SizeType size)
        {
            ComPtr<ID3DBlob> blob;
            Detail::ThrowIfFailed(D3DCreateBlob(size, blob.ReleaseAndGetAddressOf()), "D3DCreateBlob");
            std::memcpy(blob->GetBufferPointer(), data, size);
            return blob;
        }

        /// <summary>从 blob 创建着色器对象。</summary>
        Ref<IShader> CreateShaderFromBlob(ShaderStage stage, ComPtr<ID3DBlob> blob)
        {
            ComPtr<ID3D11DeviceChild> shader;
            if (stage == ShaderStage::Vertex)
            {
                ComPtr<ID3D11VertexShader> vertex;
                Detail::ThrowIfFailed(
                    device->CreateVertexShader(blob->GetBufferPointer(), blob->GetBufferSize(),
                                               nullptr, vertex.ReleaseAndGetAddressOf()),
                    "ID3D11Device::CreateVertexShader");
                shader = ComPtr<ID3D11DeviceChild>(vertex.Detach());
            }
            else if (stage == ShaderStage::Pixel)
            {
                ComPtr<ID3D11PixelShader> pixel;
                Detail::ThrowIfFailed(
                    device->CreatePixelShader(blob->GetBufferPointer(), blob->GetBufferSize(),
                                              nullptr, pixel.ReleaseAndGetAddressOf()),
                    "ID3D11Device::CreatePixelShader");
                shader = ComPtr<ID3D11DeviceChild>(pixel.Detach());
            }
            else
            {
                Runtime::ThrowHelper::Throw<GraphicsException>(String("D3D11 backend does not support compute shaders in this layer"));
            }
            return MakeRef<D3D11Shader>(stage, std::move(shader), std::move(blob));
        }

        /// <summary>把一行像素转换成 RGBA8。</summary>
        static void ConvertRow(const UInt8* source, UInt8* destination, UInt32 width, Format format)
        {
            switch (format)
            {
            case Format::Bgra8Unorm:
                for (UInt32 x = 0; x < width; ++x)
                {
                    destination[x * 4 + 0] = source[x * 4 + 2];
                    destination[x * 4 + 1] = source[x * 4 + 1];
                    destination[x * 4 + 2] = source[x * 4 + 0];
                    destination[x * 4 + 3] = source[x * 4 + 3];
                }
                break;
            case Format::R8Unorm:
                for (UInt32 x = 0; x < width; ++x)
                {
                    const UInt8 value = source[x];
                    destination[x * 4 + 0] = value;
                    destination[x * 4 + 1] = value;
                    destination[x * 4 + 2] = value;
                    destination[x * 4 + 3] = 255;
                }
                break;
            case Format::R16Float:
            case Format::R32Float:
            case Format::Rgba16Float:
            case Format::Rgba32Float:
                // 浮点目标按"钳制到 0..1 再量化"处理：这是回读的常见需求
                // （HDR 内容的精确范围需要专门的色调映射，不属本层职责）。
                for (UInt32 x = 0; x < width; ++x)
                {
                    Float32 rgba[4] = {0.0f, 0.0f, 0.0f, 1.0f};
                    if (format == Format::R16Float || format == Format::R32Float)
                    {
                        const Float32 value = format == Format::R16Float
                                                  ? HalfToFloat(*reinterpret_cast<const UInt16*>(
                                                        source + x * 2))
                                                  : *reinterpret_cast<const Float32*>(
                                                        source + x * 4);
                        rgba[0] = rgba[1] = rgba[2] = value;
                    }
                    else if (format == Format::Rgba16Float)
                    {
                        for (int c = 0; c < 4; ++c)
                        {
                            rgba[c] = HalfToFloat(*reinterpret_cast<const UInt16*>(
                                source + x * 8 + c * 2));
                        }
                    }
                    else
                    {
                        for (int c = 0; c < 4; ++c)
                        {
                            rgba[c] = *reinterpret_cast<const Float32*>(source + x * 16 + c * 4);
                        }
                    }
                    for (int c = 0; c < 4; ++c)
                    {
                        Float32 value = rgba[c];
                        value = value < 0.0f ? 0.0f : (value > 1.0f ? 1.0f : value);
                        destination[x * 4 + static_cast<UInt32>(c)] =
                            static_cast<UInt8>(value * 255.0f + 0.5f);
                    }
                }
                break;
            case Format::Rgba8Unorm:
            case Format::Rgba8UnormSrgb:
            default:
                std::memcpy(destination, source, static_cast<SizeType>(width) * 4u);
                break;
            }
        }

        /// <summary>半精度转单精度。</summary>
        static Float32 HalfToFloat(UInt16 half) noexcept
        {
            const UInt32 sign = (half >> 15) & 0x1u;
            const UInt32 exponent = (half >> 10) & 0x1Fu;
            const UInt32 mantissa = half & 0x3FFu;
            UInt32 bits = 0;
            if (exponent == 0)
            {
                bits = (sign << 31) | ((127u - 15u + 1u) << 23) | (mantissa << 13);
                if (mantissa == 0) { bits = sign << 31; }
            }
            else if (exponent == 0x1Fu)
            {
                bits = (sign << 31) | 0x7F800000u | (mantissa << 13);
            }
            else
            {
                bits = (sign << 31) | ((exponent - 15u + 127u) << 23) | (mantissa << 13);
            }
            Float32 value = 0.0f;
            std::memcpy(&value, &bits, sizeof(value));
            return value;
        }

        ComPtr<ID3D11Device> device;
        ComPtr<ID3D11DeviceContext> context;
        AdapterInfo info;
        Ref<ITexture> readbackTexture;
        UInt32 readbackWidth = 0;
        UInt32 readbackHeight = 0;
        Format readbackFormat = Format::Unknown;
    };

    // ========================================================================
    //  工厂
    // ========================================================================

    namespace Detail
    {
        /// <summary>读取适配器描述。</summary>
        /// <param name="adapter">DXGI 适配器。</param>
        /// <returns>适配器信息。</returns>
        inline AdapterInfo DescribeAdapter(IDXGIAdapter1* adapter)
        {
            DXGI_ADAPTER_DESC1 desc{};
            adapter->GetDesc1(&desc);
            AdapterInfo info;
            info.Api = GraphicsApi::Direct3D11;
            // DXGI 的 Description 是 WCHAR；这里只保留 ASCII 部分（厂商名都是 ASCII），
            // 避免为了一个显示名把 UTF-8 转换层拖进图形模块。
            char narrow[256] = {};
            for (int i = 0; i < 255 && desc.Description[i] != L'\0'; ++i)
            {
                const wchar_t wide = desc.Description[i];
                narrow[i] = wide < 128 ? static_cast<char>(wide) : '?';
            }
            info.Name = String(narrow);
            info.VendorId = desc.VendorId;
            info.DeviceId = desc.DeviceId;
            info.DedicatedMemory = desc.DedicatedVideoMemory;
            info.Software = (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) != 0;
            return info;
        }
    }  // namespace Detail

    /// <summary>创建 Direct3D 11 设备（硬件失败时按配置回退 WARP）。</summary>
    /// <param name="options">创建参数。</param>
    /// <param name="errorText">失败原因。</param>
    /// <returns>设备；失败返回空。</returns>
    inline Ref<IGraphicsDevice> CreateD3D11Device(const DeviceCreateOptions& options,
                                                 String* errorText = nullptr)
    {
        // 1) 按序号挑适配器（多 GPU 机器上可选独显/核显）。
        ComPtr<IDXGIFactory1> factory;
        ComPtr<IDXGIAdapter1> adapter;
        if (SUCCEEDED(CreateDXGIFactory1(__uuidof(IDXGIFactory1),
                                         reinterpret_cast<void**>(factory.ReleaseAndGetAddressOf()))))
        {
            // EnumAdapters1 每次返回一个**新引用**：命中就交给 ComPtr 接管，
            // 没命中必须自己 Release，否则每枚举一个适配器泄漏一次。
            for (UInt32 index = 0;; ++index)
            {
                IDXGIAdapter1* candidate = nullptr;
                if (factory->EnumAdapters1(index, &candidate) == DXGI_ERROR_NOT_FOUND) { break; }
                if (index == options.AdapterIndex)
                {
                    adapter = ComPtr<IDXGIAdapter1>(candidate);
                    break;
                }
                candidate->Release();
            }
        }

        const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0,
                                            D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0};
        UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
        if (options.EnableDebugLayer) { flags |= D3D11_CREATE_DEVICE_DEBUG; }

        const auto attempt = [&](D3D_DRIVER_TYPE driver, IDXGIAdapter1* target,
                                 String* reason) -> Ref<IGraphicsDevice>
        {
            ComPtr<ID3D11Device> device;
            ComPtr<ID3D11DeviceContext> context;
            D3D_FEATURE_LEVEL achieved = D3D_FEATURE_LEVEL_11_0;
            const HRESULT hr = D3D11CreateDevice(target, driver, nullptr, flags, levels,
                                                 static_cast<UINT>(sizeof(levels) / sizeof(levels[0])),
                                                 D3D11_SDK_VERSION, device.ReleaseAndGetAddressOf(),
                                                 &achieved, context.ReleaseAndGetAddressOf());
            if (FAILED(hr))
            {
                if (reason != nullptr)
                {
                    *reason = String("D3D11CreateDevice failed (") +
                              FormatErrorCode(static_cast<Int32>(hr)) + String(")");
                }
                return Ref<IGraphicsDevice>();
            }

            AdapterInfo info;
            if (target != nullptr)
            {
                info = Detail::DescribeAdapter(target);
            }
            else
            {
                // 没有指定适配器时从设备反查，保证 Info 反映真实设备。
                ComPtr<IDXGIDevice> dxgiDevice;
                ComPtr<IDXGIAdapter> queried;
                if (SUCCEEDED(device->QueryInterface(__uuidof(IDXGIDevice),
                                                     reinterpret_cast<void**>(dxgiDevice.ReleaseAndGetAddressOf()))) &&
                    SUCCEEDED(dxgiDevice->GetAdapter(queried.ReleaseAndGetAddressOf())))
                {
                    ComPtr<IDXGIAdapter1> asOne;
                    if (queried.As(asOne)) { info = Detail::DescribeAdapter(asOne.Get()); }
                }
                if (info.Name.IsEmpty())
                {
                    info.Api = GraphicsApi::Direct3D11;
                    info.Name = driver == D3D_DRIVER_TYPE_WARP ? String("WARP") : String("Default adapter");
                    info.Software = driver == D3D_DRIVER_TYPE_WARP;
                }
            }
            info.Api = GraphicsApi::Direct3D11;
            return MakeRef<D3D11Device>(std::move(device), std::move(context), std::move(info));
        };

        String reason;
        // 2) 优先硬件；指定了适配器就用它。
        if (adapter)
        {
            Ref<IGraphicsDevice> device = attempt(D3D_DRIVER_TYPE_UNKNOWN, adapter.Get(), &reason);
            if (device) { return device; }
        }
        else
        {
            Ref<IGraphicsDevice> device = attempt(D3D_DRIVER_TYPE_HARDWARE, nullptr, &reason);
            if (device) { return device; }
        }

        // 3) 回退 WARP（软件光栅器），只在允许软件设备时。
        if (!options.PreferHardware)
        {
            Ref<IGraphicsDevice> device = attempt(D3D_DRIVER_TYPE_WARP, nullptr, &reason);
            if (device) { return device; }
        }

        if (errorText != nullptr) { *errorText = reason; }
        return Ref<IGraphicsDevice>();
    }

    namespace Detail
    {
        /// <summary>静态注册（头文件被包含即注册后端）。</summary>
        inline const bool Registered = []() -> bool
        {
            ASL::Graphics::Internal::RegisterBackend(GraphicsApi::Direct3D11, "Direct3D 11",
                                                     &CreateD3D11Device);
            return true;
        }();
    }  // namespace Detail

}  // namespace ASL::Graphics::Direct3D11

#endif  // ASL_PLATFORM_WINDOWS
