#pragma once

// ============================================================================
//  ASL/Graphics/Direct3D12/D3D12Backend.h
//  Direct3D 12 后端：实现 GraphicsDevice.h 的 IGraphicsDevice 抽象
//
//  与 D3D11 后端的语义对齐
//  --------------------------------------------------------------------------
//    * 简化同步模型：ICommandList::Flush() 关闭命令列表 → 执行 →
//      CPU 等待 fence → 重置分配器，调用方总是拿到已完成的结果；
//    * ReadTexture：内部自建复制命令 + 等待，再 Map 回读（行序与 D3D11
//      一致，都是自顶向下）；
//    * Headless：无窗口也能用（WARP 适配器兜底）；
//    * PSO 以 (PipelineDesc + RTV/DSV 格式) 为键惰性缓存——D3D12 的 PSO
//      与渲染目标格式绑定，缓存键必须包含格式。
//
//  根签名（兼容 UI 风格着色器）
//  --------------------------------------------------------------------------
//    param 0: 描述符表 { CBV b0..b7 space0 }
//    param 1: 描述符表 { SRV t0..t7 space0 }
//    param 2: 描述符表 { 采样器 s0..s7 space0 }
//  描述符堆在命令列表上增量分配，Flush 时随分配器一起复位。
// ============================================================================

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
    // 若本头不是 TU 里第一个接触 SDK 的头，宏卫生层已把它清掉，这里补回来，
    // 否则 d3d12.h 里的 `typedef interface ID3D12Buffer ...` 会直接语法错误。
    #if !defined(interface)
        #define interface struct
    #endif

    // 同理，SDK 的 DEFINE_GUID 在 windows.h 解析时已展开成
    // `EXTERN_C const GUID FAR name`，而这两个宏随后被宏卫生层清掉了。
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

    #include <d3d12.h>
    #include <dxgi1_4.h>
    #include <d3dcompiler.h>

    #include "../../OSLibrary/Windows/Internal/StripWindowsMacros.h"

    #include <algorithm>
    #include <cstring>
    #include <string>
    #include <vector>

namespace ASL::Graphics::Direct3D12
{
    // ========================================================================
    //  工具
    // ========================================================================

    /// <summary>
    /// COM 智能指针（共用实现见 <c>Graphics/Com/ComPtr.h</c>）。
    /// </summary>
    /// <typeparam name="T">COM 接口类型。</typeparam>
    template <typename T>
    using ComPtr = ASL::Graphics::Com::ComPtr<T>;

    /// <summary>把中性比较函数映射为 D3D12 枚举。</summary>
    /// <param name="function">中性比较函数，取值见 <c>CompareFunction</c>。</param>
    /// <returns>对应的 D3D12_COMPARISON_FUNC；未知取值退化为 LESS_EQUAL。</returns>
    /// <remarks>
    /// D3D12_COMPARISON_FUNC 没有 0 值（NEVER 是 1），零初始化的描述结构会留下非法枚举，
    /// 因此这里必须给出确定映射，而不是依赖结构体默认值。
    /// </remarks>
    [[nodiscard]] inline D3D12_COMPARISON_FUNC ToD3D12Comparison(CompareFunction function) noexcept
    {
        switch (function)
        {
        case CompareFunction::Never:          return D3D12_COMPARISON_FUNC_NEVER;
        case CompareFunction::Less:           return D3D12_COMPARISON_FUNC_LESS;
        case CompareFunction::Equal:          return D3D12_COMPARISON_FUNC_EQUAL;
        case CompareFunction::LessOrEqual:    return D3D12_COMPARISON_FUNC_LESS_EQUAL;
        case CompareFunction::Greater:        return D3D12_COMPARISON_FUNC_GREATER;
        case CompareFunction::NotEqual:       return D3D12_COMPARISON_FUNC_NOT_EQUAL;
        case CompareFunction::GreaterOrEqual: return D3D12_COMPARISON_FUNC_GREATER_EQUAL;
        case CompareFunction::Always:         return D3D12_COMPARISON_FUNC_ALWAYS;
        }
        return D3D12_COMPARISON_FUNC_LESS_EQUAL;
    }

    /// <summary>把中性拓扑映射为 PSO 需要的拓扑类型。</summary>
    /// <param name="topology">中性拓扑。</param>
    /// <returns>D3D12_PRIMITIVE_TOPOLOGY_TYPE；未知取值退化为 TRIANGLE。</returns>
    /// <remarks>
    /// PSO 只描述"图元类型"，是否带 strip 由命令列表的 IASetPrimitiveTopology 决定，
    /// 所以 strip 与对应的 list 归到同一类型。
    /// </remarks>
    [[nodiscard]] inline D3D12_PRIMITIVE_TOPOLOGY_TYPE ToD3D12TopologyType(Topology topology) noexcept
    {
        switch (topology)
        {
        case Topology::TriangleList:
        case Topology::TriangleStrip: return D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        case Topology::LineList:
        case Topology::LineStrip:     return D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE;
        case Topology::PointList:     return D3D12_PRIMITIVE_TOPOLOGY_TYPE_POINT;
        }
        return D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    }

    /// <summary>像素格式 → DXGI（与 D3D11 后端同表）。</summary>
    /// <param name="format">中性格式。</param>
    /// <returns>DXGI_FORMAT。</returns>
    [[nodiscard]] inline DXGI_FORMAT ToDxgi(Format format) noexcept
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
        default:                       return DXGI_FORMAT_UNKNOWN;
        }
    }

    /// <summary>构造 D3D12 缓冲资源描述（无 d3dx12.h，手写）。</summary>
    /// <param name="sizeInBytes">缓冲字节数。</param>
    /// <returns>资源描述。</returns>
    [[nodiscard]] inline D3D12_RESOURCE_DESC MakeBufferDesc(UINT64 sizeInBytes) noexcept
    {
        D3D12_RESOURCE_DESC desc{};
        desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        desc.Width = sizeInBytes;
        desc.Height = 1;
        desc.DepthOrArraySize = 1;
        desc.MipLevels = 1;
        desc.Format = DXGI_FORMAT_UNKNOWN;
        desc.SampleDesc.Count = 1;
        desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        return desc;
    }

    /// <summary>拓扑 → D3D_PRIMITIVE_TOPOLOGY。</summary>
    /// <param name="topology">中性拓扑。</param>
    /// <returns>原生拓扑。</returns>
    [[nodiscard]] inline D3D_PRIMITIVE_TOPOLOGY ToNativeTopology(Topology topology) noexcept
    {
        switch (topology)
        {
        case Topology::TriangleList:  return D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
        case Topology::TriangleStrip: return D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP;
        case Topology::LineList:      return D3D_PRIMITIVE_TOPOLOGY_LINELIST;
        case Topology::LineStrip:     return D3D_PRIMITIVE_TOPOLOGY_LINESTRIP;
        case Topology::PointList:     return D3D_PRIMITIVE_TOPOLOGY_POINTLIST;
        default:                      return D3D_PRIMITIVE_TOPOLOGY_UNDEFINED;
        }
    }

    /// <summary>比较函数 → D3D12_COMPARISON_FUNC。</summary>
    /// <param name="function">中性比较。</param>
    /// <returns>原生比较。</returns>
    [[nodiscard]] inline D3D12_COMPARISON_FUNC ToNativeCompare(CompareFunction function) noexcept
    {
        switch (function)
        {
        case CompareFunction::Never:         return D3D12_COMPARISON_FUNC_NEVER;
        case CompareFunction::Less:          return D3D12_COMPARISON_FUNC_LESS;
        case CompareFunction::Equal:         return D3D12_COMPARISON_FUNC_EQUAL;
        case CompareFunction::LessOrEqual:   return D3D12_COMPARISON_FUNC_LESS_EQUAL;
        case CompareFunction::Greater:       return D3D12_COMPARISON_FUNC_GREATER;
        case CompareFunction::NotEqual:      return D3D12_COMPARISON_FUNC_NOT_EQUAL;
        case CompareFunction::GreaterOrEqual: return D3D12_COMPARISON_FUNC_GREATER_EQUAL;
        case CompareFunction::Always:        return D3D12_COMPARISON_FUNC_ALWAYS;
        default:                             return D3D12_COMPARISON_FUNC_LESS_EQUAL;
        }
    }

    /// <summary>HRESULT 检查（实现在 Graphics/Com/ComPtr.h）。</summary>
    using ASL::Graphics::Com::ThrowIfFailed;

    /// <summary>根签名描述（静态布局：CBV 表 / SRV 表 / 采样器表）。</summary>
    /// <returns>序列化后的根签名 blob（调用方释放）。</returns>
    [[nodiscard]] inline ComPtr<ID3DBlob> CreateRootSignatureBlob(ID3D12Device* device)
    {
        D3D12_DESCRIPTOR_RANGE cbvRange{};
        cbvRange.RangeType                         = D3D12_DESCRIPTOR_RANGE_TYPE_CBV;
        cbvRange.NumDescriptors                    = 8;
        cbvRange.BaseShaderRegister                = 0;
        cbvRange.RegisterSpace                     = 0;
        cbvRange.OffsetInDescriptorsFromTableStart = 0;

        D3D12_DESCRIPTOR_RANGE srvRange{};
        srvRange.RangeType                         = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
        srvRange.NumDescriptors                    = 8;
        srvRange.BaseShaderRegister                = 0;
        srvRange.RegisterSpace                     = 0;
        // OffsetInDescriptorsFromTableStart 是"相对表基址"的偏移。
        // 表基址在 BindTables 里已经指向 SRV 段起点（堆槽 8），这里再写 8
        // 会变成堆槽 16——越过了 16 个描述符的堆尾，t0 读到的是未初始化内存：
        // 文本采样全错，并且驱动会移除设备。必须保持 0。
        srvRange.OffsetInDescriptorsFromTableStart = 0;

        // 采样器走描述符表（SetSampler 写入着色器可见采样器堆），
        // 与静态采样器不能重叠占用同一寄存器段
        D3D12_DESCRIPTOR_RANGE samplerRange{};
        samplerRange.RangeType                     = D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER;
        samplerRange.NumDescriptors                = 8;
        samplerRange.BaseShaderRegister            = 0;
        samplerRange.RegisterSpace                 = 0;
        samplerRange.OffsetInDescriptorsFromTableStart = 0;

        D3D12_ROOT_PARAMETER parameters[3]{};
        parameters[0].ParameterType             = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
        parameters[0].DescriptorTable.NumDescriptorRanges = 1;
        parameters[0].DescriptorTable.pDescriptorRanges = &cbvRange;
        parameters[0].ShaderVisibility          = D3D12_SHADER_VISIBILITY_ALL;
        parameters[1].ParameterType             = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
        parameters[1].DescriptorTable.NumDescriptorRanges = 1;
        parameters[1].DescriptorTable.pDescriptorRanges = &srvRange;
        parameters[1].ShaderVisibility          = D3D12_SHADER_VISIBILITY_ALL;
        parameters[2].ParameterType             = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
        parameters[2].DescriptorTable.NumDescriptorRanges = 1;
        parameters[2].DescriptorTable.pDescriptorRanges = &samplerRange;
        parameters[2].ShaderVisibility          = D3D12_SHADER_VISIBILITY_ALL;

        D3D12_ROOT_SIGNATURE_DESC rootDesc{};
        rootDesc.NumParameters     = 3;
        rootDesc.pParameters       = parameters;
        rootDesc.NumStaticSamplers = 0;
        rootDesc.pStaticSamplers   = nullptr;
        rootDesc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT |
                         D3D12_ROOT_SIGNATURE_FLAG_DENY_HULL_SHADER_ROOT_ACCESS |
                         D3D12_ROOT_SIGNATURE_FLAG_DENY_DOMAIN_SHADER_ROOT_ACCESS |
                         D3D12_ROOT_SIGNATURE_FLAG_DENY_GEOMETRY_SHADER_ROOT_ACCESS;

        ComPtr<ID3DBlob> blob;
        ComPtr<ID3DBlob> error;
        if (FAILED(D3D12SerializeRootSignature(&rootDesc, D3D_ROOT_SIGNATURE_VERSION_1,
                                               blob.GetAddressOf(), error.GetAddressOf())))
        {
            return ComPtr<ID3DBlob>();
        }
        return blob;
    }

    /// <summary>构造计算根签名 blob：SRV（t0）+ UAV（u0）两个根描述符参数。</summary>
    /// <param name="device">设备。</param>
    /// <returns>序列化后的根签名。</returns>
    [[nodiscard]] inline ComPtr<ID3DBlob> CreateComputeRootSignatureBlob(ID3D12Device* device)
    {
        // 根描述符方案：SRV/UAV 直接绑 GPU 虚拟地址（不需要描述符堆）
        D3D12_ROOT_PARAMETER parameters[2]{};
        parameters[0].ParameterType            = D3D12_ROOT_PARAMETER_TYPE_SRV;
        parameters[0].ShaderVisibility         = D3D12_SHADER_VISIBILITY_ALL;
        parameters[1].ParameterType            = D3D12_ROOT_PARAMETER_TYPE_UAV;
        parameters[1].ShaderVisibility         = D3D12_SHADER_VISIBILITY_ALL;

        D3D12_ROOT_SIGNATURE_DESC rootDesc{};
        rootDesc.NumParameters     = 2;
        rootDesc.pParameters       = parameters;
        rootDesc.NumStaticSamplers = 0;
        rootDesc.pStaticSamplers   = nullptr;
        rootDesc.Flags             = D3D12_ROOT_SIGNATURE_FLAG_NONE;

        ComPtr<ID3DBlob> blob;
        ComPtr<ID3DBlob> error;
        if (FAILED(D3D12SerializeRootSignature(&rootDesc, D3D_ROOT_SIGNATURE_VERSION_1,
                                               blob.GetAddressOf(), error.GetAddressOf())))
        {
            return ComPtr<ID3DBlob>();
        }
        return blob;
    }

    // ========================================================================
    //  D3D12Device —— 设备实现
    // ========================================================================

    class D3D12Device;

    /// <summary>
    /// Direct3D 12 GPU 计时器（timestamp 查询堆 + resolve 到回读缓冲）。
    /// </summary>
    /// <remarks>
    /// D3D12 没有 D3D11 的 <c>TIMESTAMP_DISJOINT</c>：频率由
    /// <c>ID3D12CommandQueue::GetTimestampFrequency</c> 提供（创建时取一次），
    /// 结果通过 <c>ResolveQueryData</c> 落到 READBACK 堆再 Map。
    ///
    /// 时间戳必须录在命令列表里，因此本对象自带一条列表 + 分配器：
    /// Begin 只把"起点时间戳"排进队列，End 把"终点 + resolve"排进去并等待完成。
    /// 这意味着 Begin/End 之间的 GPU 工作若在**别的**命令列表上，只要走同一个
    /// 队列，时间戳仍然正确包住它（队列内的执行顺序即是时间顺序）。
    ///
    /// 约束：复用分配器前必须等上一批命令执行完，所以 Begin 会先 WaitForIdle(
    /// 一次。对 profiling 场景（每帧一两次）可以接受，不要在热循环里来回开关。
    /// </remarks>
    class D3D12GpuTimer final : public IGpuTimer
    {
    public:
        /// <summary>构造并创建查询堆、命令列表与回读缓冲。</summary>
        /// <param name="owner">所属设备。</param>
        explicit D3D12GpuTimer(D3D12Device& owner);

        /// <summary>是否创建成功。</summary>
        /// <returns>全部资源就绪返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept;

        /// <summary>记录起点。</summary>
        void Begin() override;

        /// <summary>记录终点并解析结果。</summary>
        void End() override;

        /// <summary>取区间耗时（纳秒）。</summary>
        /// <param name="nanoseconds">输出。</param>
        /// <returns>结果已解析返回 true。</returns>
        bool TryGetElapsedNanoseconds(UInt64& nanoseconds) override;

    private:
        /// <summary>把一条时间戳（可选地把两条一起 resolve）录进队列。</summary>
        /// <param name="index">查询槽（0 = 起点，1 = 终点）。</param>
        /// <param name="resolve">是否顺带 resolve 到回读缓冲。</param>
        /// <returns>成功返回 true。</returns>
        bool Record(UInt32 index, bool resolve);

        /// <summary>字段 <c>owner</c>：保存所属类型的状态。</summary>
        D3D12Device* owner = nullptr;
        /// <summary>字段 <c>heap</c>：保存所属类型的状态。</summary>
        ComPtr<ID3D12QueryHeap> heap;
        /// <summary>字段 <c>allocator</c>：保存所属类型的状态。</summary>
        ComPtr<ID3D12CommandAllocator> allocator;
        /// <summary>字段 <c>list</c>：保存所属类型的状态。</summary>
        ComPtr<ID3D12GraphicsCommandList> list;
        /// <summary>字段 <c>readback</c>：保存所属类型的状态。</summary>
        ComPtr<ID3D12Resource> readback;
        /// <summary>字段 <c>frequency</c>：保存所属类型的状态。</summary>
        UInt64 frequency = 0;
        /// <summary>字段 <c>elapsedNanoseconds</c>：保存所属类型的状态。</summary>
        UInt64 elapsedNanoseconds = 0;
        /// <summary>字段 <c>resolved</c>：保存所属类型的状态。</summary>
        bool resolved = false;
    };

    /// <summary>D3D12 设备实现。</summary>
    class D3D12Device final : public IGraphicsDevice
    {
    public:
        /// <summary>提供 <c>D3D12Device</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="device">原生设备。</param>
        /// <param name="adapterName">适配器名。</param>
        /// <param name="software">是否软件光栅器。</param>
        D3D12Device(ComPtr<ID3D12Device> device, const String& adapterName, bool software)
            : device(device)
        {
            info.Api = GraphicsApi::Direct3D12;
            info.Name = adapterName;
            info.Software = software;
            ThrowIfFailed(device->QueryInterface(IID_PPV_ARGS(device4.GetAddressOf())),
                          "ID3D12Device4");
            // 创建各描述符堆
            D3D12_DESCRIPTOR_HEAP_DESC heapDesc{};
            heapDesc.NumDescriptors = 256;
            heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
            heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
            ThrowIfFailed(this->device->CreateDescriptorHeap(&heapDesc,
                           IID_PPV_ARGS(resourceHeap.GetAddressOf())), "CBV/SRV/UAV heap");
            heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
            ThrowIfFailed(this->device->CreateDescriptorHeap(&heapDesc,
                           IID_PPV_ARGS(rtvHeap.GetAddressOf())), "RTV heap");
            heapDesc.NumDescriptors = 64;
            heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
            ThrowIfFailed(this->device->CreateDescriptorHeap(&heapDesc,
                           IID_PPV_ARGS(dsvHeap.GetAddressOf())), "DSV heap");
            heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
            heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
            ThrowIfFailed(this->device->CreateDescriptorHeap(&heapDesc,
                           IID_PPV_ARGS(shaderVisibleHeap.GetAddressOf())),
                           "Shader-visible CBV/SRV/UAV heap");
            heapDesc.NumDescriptors = 16;
            heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER;
            ThrowIfFailed(this->device->CreateDescriptorHeap(&heapDesc,
                           IID_PPV_ARGS(shaderVisibleSamplerHeap.GetAddressOf())),
                           "Shader-visible sampler heap");

            D3D12_COMMAND_QUEUE_DESC queueDesc{};
            queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
            ThrowIfFailed(this->device->CreateCommandQueue(&queueDesc,
                           IID_PPV_ARGS(queue.GetAddressOf())), "Command queue");

            // 根签名
            ComPtr<ID3DBlob> blob = CreateRootSignatureBlob(this->device.Get());
            ThrowIfFailed(this->device->CreateRootSignature(
                0, blob->GetBufferPointer(), blob->GetBufferSize(),
                IID_PPV_ARGS(rootSignature.GetAddressOf())), "Root signature");

            // 计算根签名：CBV b0..b7 表 + SRV t0..7 表 + UAV u0..7 表（无静态采样器）
            ComPtr<ID3DBlob> computeBlob = CreateComputeRootSignatureBlob(this->device.Get());
            ThrowIfFailed(this->device->CreateRootSignature(
                0, computeBlob->GetBufferPointer(), computeBlob->GetBufferSize(),
                IID_PPV_ARGS(computeRootSignature.GetAddressOf())), "Compute root signature");

            // 帧栅栏
            ThrowIfFailed(this->device->CreateFence(0, D3D12_FENCE_FLAG_NONE,
                          IID_PPV_ARGS(fence.GetAddressOf())), "Fence");
            fenceEvent = CreateEventW(nullptr, false, false, nullptr);
            ThrowIfFailed(queue->Signal(fence.Get(), ++fenceValue), "Signal after init");

            // RTV/DSV 描述符步长
            rtvSize = this->device->GetDescriptorHandleIncrementSize(
                D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
            dsvSize = this->device->GetDescriptorHandleIncrementSize(
                D3D12_DESCRIPTOR_HEAP_TYPE_DSV);
            srvSize = this->device->GetDescriptorHandleIncrementSize(
                D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
            samplerSize = this->device->GetDescriptorHandleIncrementSize(
                D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);
        }

        /// <summary>析构。</summary>
        ~D3D12Device() override
        {
            if (fenceEvent != nullptr)
            {
                CloseHandle(fenceEvent);
            }
        }

        /// <summary>适配器信息。</summary>
        /// <returns>信息引用。</returns>
        [[nodiscard]] const AdapterInfo& Info() const noexcept override { return info; }

        /// <summary>后端名。</summary>
        /// <returns>静态字符串。</returns>
        [[nodiscard]] const char* BackendName() const noexcept override { return "Direct3D 12"; }

        /// <summary>原生设备。</summary>
        /// <returns>ID3D12Device 指针。</returns>
        [[nodiscard]] ID3D12Device* Raw() const noexcept { return device.Get(); }

        /// <summary>根签名。</summary>
        /// <returns>根签名。</returns>
        [[nodiscard]] ID3D12RootSignature* RootSignature() const noexcept
        {
            return rootSignature.Get();
        }

        /// <summary>命令队列。</summary>
        /// <returns>命令队列。</returns>
        [[nodiscard]] ID3D12CommandQueue* Queue() const noexcept { return queue.Get(); }

        /// <summary>SRV/CBV/UAV 描述符堆。</summary>
        /// <returns>堆。</returns>
        [[nodiscard]] ID3D12DescriptorHeap* ResourceHeap() const noexcept
        {
            return shaderVisibleHeap.Get();
        }

        /// <summary>RTV 描述符堆。</summary>
        /// <returns>堆。</returns>
        [[nodiscard]] ID3D12DescriptorHeap* RtvHeap() const noexcept { return rtvHeap.Get(); }

        /// <summary>DSV 描述符堆。</summary>
        /// <returns>堆。</returns>
        [[nodiscard]] ID3D12DescriptorHeap* DsvHeap() const noexcept { return dsvHeap.Get(); }

        /// <summary>RTV 描述符步长。</summary>
        /// <returns>步长。</returns>
        [[nodiscard]] UINT RtvSize() const noexcept { return rtvSize; }

        /// <summary>DSV 描述符步长。</summary>
        /// <returns>步长。</returns>
        [[nodiscard]] UINT DsvSize() const noexcept { return dsvSize; }

        /// <summary>分配一个 RTV 描述符下标。</summary>
        /// <returns>下标。</returns>
        UINT AllocateRtv() noexcept
        {
            const UINT index = rtvAllocated;
            ++rtvAllocated;
            return index;
        }

        /// <summary>分配一个 DSV 描述符下标。</summary>
        /// <returns>下标。</returns>
        UINT AllocateDsv() noexcept
        {
            const UINT index = dsvAllocated;
            ++dsvAllocated;
            return index;
        }

        /// <summary>着色器可见堆 CPU 句柄（CBV 段，b[slot]）。</summary>
        /// <param name="slot">槽位 0..7。</param>
        /// <returns>CPU 句柄。</returns>
        D3D12_CPU_DESCRIPTOR_HANDLE ShaderVisibleCpu(UInt32 slot)
        {
            D3D12_CPU_DESCRIPTOR_HANDLE handle =
                shaderVisibleHeap->GetCPUDescriptorHandleForHeapStart();
            handle.ptr += static_cast<SIZE_T>(slot * srvSize);
            return handle;
        }

        /// <summary>着色器可见堆 SRV 段 CPU 句柄（t[slot]，偏移 8 起）。</summary>
        /// <param name="slot">槽位 0..7。</param>
        /// <returns>CPU 句柄。</returns>
        D3D12_CPU_DESCRIPTOR_HANDLE ShaderVisibleSrvCpu(UInt32 slot)
        {
            D3D12_CPU_DESCRIPTOR_HANDLE handle =
                shaderVisibleHeap->GetCPUDescriptorHandleForHeapStart();
            handle.ptr += static_cast<SIZE_T>((8u + slot) * srvSize);
            return handle;
        }

        /// <summary>着色器可见堆 GPU 句柄。</summary>
        /// <param name="slot">绝对槽位。</param>
        /// <returns>GPU 句柄。</returns>
        D3D12_GPU_DESCRIPTOR_HANDLE ShaderVisibleGpu(UInt32 slot)
        {
            D3D12_GPU_DESCRIPTOR_HANDLE handle =
                shaderVisibleHeap->GetGPUDescriptorHandleForHeapStart();
            handle.ptr += static_cast<UINT64>(slot * srvSize);
            return handle;
        }

        /// <summary>着色器可见采样器堆 CPU 句柄（s[slot]）。</summary>
        /// <param name="slot">槽位 0..15。</param>
        /// <returns>CPU 句柄。</returns>
        D3D12_CPU_DESCRIPTOR_HANDLE SamplerCpu(UInt32 slot)
        {
            D3D12_CPU_DESCRIPTOR_HANDLE handle =
                shaderVisibleSamplerHeap->GetCPUDescriptorHandleForHeapStart();
            handle.ptr += static_cast<SIZE_T>(slot * samplerSize);
            return handle;
        }

        /// <summary>着色器可见采样器堆 GPU 句柄（表基址）。</summary>
        /// <returns>GPU 句柄。</returns>
        D3D12_GPU_DESCRIPTOR_HANDLE SamplerGpuBase()
        {
            return shaderVisibleSamplerHeap->GetGPUDescriptorHandleForHeapStart();
        }

        /// <summary>着色器可见采样器堆（命令列表 SetDescriptorHeaps 用）。</summary>
        /// <returns>ID3D12DescriptorHeap。</returns>
        [[nodiscard]] ID3D12DescriptorHeap* ShaderVisibleSamplerHeap() const noexcept
        {
            return shaderVisibleSamplerHeap.Get();
        }

        /// <summary>分配一个着色器可见 SRV 槽。</summary>
        /// <returns>绝对槽位。</returns>
        UINT AllocateShaderVisibleSrv() noexcept
        {
            const UINT index = srvAllocated;
            ++srvAllocated;
            return index;
        }

        /// <summary>着色器可见堆（命令列表 SetDescriptorHeaps 用）。</summary>
        /// <returns>ID3D12DescriptorHeap。</returns>
        [[nodiscard]] ID3D12DescriptorHeap* ShaderVisibleHeap() const noexcept
        {
            return shaderVisibleHeap.Get();
        }

        /// <summary>计算根签名（计算管线 SetComputeRootSignature 用）。</summary>
        /// <returns>ID3D12RootSignature。</returns>
        [[nodiscard]] ID3D12RootSignature* ComputeRootSignature() const noexcept
        {
            return computeRootSignature.Get();
        }

        /// <summary>计算可见 UAV 堆（Dispatch SetDescriptorHeaps 用）。</summary>
        /// <returns>ID3D12DescriptorHeap。</returns>
        [[nodiscard]] ID3D12DescriptorHeap* ComputeVisibleUavHeap() const noexcept
        {
            return shaderVisibleHeap.Get();
        }

        /// <summary>计算可见 UAV 表的 GPU 句柄（资源堆槽 16 起）。</summary>
        /// <returns>GPU 句柄。</returns>
        D3D12_GPU_DESCRIPTOR_HANDLE ComputeVisibleUavGpu()
        {
            D3D12_GPU_DESCRIPTOR_HANDLE handle =
                shaderVisibleHeap->GetGPUDescriptorHandleForHeapStart();
            handle.ptr += static_cast<UINT64>(16u * srvSize);
            return handle;
        }

        /// <summary>查询后端能力。</summary>
        /// <param name="feature">能力项。</param>
        /// <returns>D3D12 已实现的能力。</returns>
        [[nodiscard]] bool SupportsFeature(Feature feature) const noexcept override
        {
            switch (feature)
            {
            case Feature::TextureCopy:
            case Feature::SwapChain:
            case Feature::GpuTiming:
            case Feature::MultisampleTargets:
            case Feature::ComputeShaders:   // 第 37/39 轮已实现计算管线（Dispatch/UAV）
                return true;
            default:
                return false;
            }
        }

        /// <summary>解析多重采样目标到单采样目标（类外实现，需要 D3D12Texture 完整定义）。</summary>
        /// <param name="destination">目标（单采样）。</param>
        /// <param name="source">源（多重采样）。</param>
        /// <returns>成功返回 true。</returns>
        bool ResolveTexture(ITexture* destination, ITexture* source) override;

        /// <summary>创建 GPU 计时器。</summary>
        /// <returns>计时器；资源创建失败时为空。</returns>
        Ref<IGpuTimer> CreateGpuTimer() override
        {
            auto timer = MakeRef<D3D12GpuTimer>(*this);
            if (!timer->IsValid()) { return Ref<IGpuTimer>(); }
            return timer;
        }

        /// <summary>函数 <c>WaitForIdle</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void WaitForIdle() override
        {
            const UINT64 target = ++fenceValue;
            ThrowIfFailed(queue->Signal(fence.Get(), target), "Fence signal");
            if (fence->GetCompletedValue() < target)
            {
                ThrowIfFailed(fence->SetEventOnCompletion(target, fenceEvent), "Fence event");
                WaitForSingleObject(fenceEvent, INFINITE);
            }
        }

        // ---- 资源上传 -------------------------------------------------------

        /// <summary>把数据经 upload 堆复制进默认堆纹理，并落到目标状态。</summary>
        /// <param name="texture">目标纹理。</param>
        /// <param name="desc">纹理描述。</param>
        /// <param name="initialData">像素。</param>
        /// <param name="stateBefore">上传前状态。</param>
        /// <param name="stateAfter">上传后状态。</param>
        void UploadTexture(ID3D12Resource* texture, const TextureDesc& desc,
                           const void* initialData, D3D12_RESOURCE_STATES stateBefore,
                           D3D12_RESOURCE_STATES stateAfter)
        {
            if (initialData == nullptr)
            {
                return;
            }
            const UINT64 bytesPerPixel = BytesPerPixel(desc.PixelFormat);
            const D3D12_RESOURCE_DESC textureDesc = texture->GetDesc();
            D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint{};
            UINT64 totalBytes = 0;
            device->GetCopyableFootprints(&textureDesc, 0, 1, 0, &footprint, nullptr,
                                          nullptr, &totalBytes);

            ComPtr<ID3D12Resource> upload;
            D3D12_HEAP_PROPERTIES uploadProps{D3D12_HEAP_TYPE_UPLOAD};
            const D3D12_RESOURCE_DESC uploadDesc = MakeBufferDesc(totalBytes);
            ThrowIfFailed(device->CreateCommittedResource(
                &uploadProps, D3D12_HEAP_FLAG_NONE, &uploadDesc,
                D3D12_RESOURCE_STATE_GENERIC_READ, nullptr,
                IID_PPV_ARGS(upload.GetAddressOf())), "Upload buffer");

            // 按行填充（行跨度对齐到 256）
            void* mapped = nullptr;
            ThrowIfFailed(upload->Map(0, nullptr, &mapped), "Upload map");
            const Byte* source = static_cast<const Byte*>(initialData);
            const UInt32 rowPitch = static_cast<UInt32>(footprint.Footprint.RowPitch);
            for (UINT row = 0; row < desc.Height; ++row)
            {
                std::memcpy(static_cast<Byte*>(mapped) + static_cast<SizeType>(row) * rowPitch,
                            source + static_cast<SizeType>(row) * desc.Width * bytesPerPixel,
                            static_cast<SizeType>(desc.Width) * bytesPerPixel);
            }
            upload->Unmap(0, nullptr);

            // 复制命令
            ComPtr<ID3D12CommandAllocator> allocator;
            ThrowIfFailed(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,
                          IID_PPV_ARGS(allocator.GetAddressOf())), "Copy allocator");
            ComPtr<ID3D12GraphicsCommandList> list;
            ThrowIfFailed(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT,
                          allocator.Get(), nullptr,
                          IID_PPV_ARGS(list.GetAddressOf())), "Copy list");

            D3D12_RESOURCE_BARRIER barrier{};
            barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
            barrier.Transition.pResource   = texture;
            barrier.Transition.StateBefore = stateBefore;
            barrier.Transition.StateAfter  = D3D12_RESOURCE_STATE_COPY_DEST;
            barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
            list->ResourceBarrier(1, &barrier);

            D3D12_SUBRESOURCE_FOOTPRINT sourceFootprint{};
            sourceFootprint.Format = ToDxgi(desc.PixelFormat);
            sourceFootprint.Width = desc.Width;
            sourceFootprint.Height = desc.Height;
            sourceFootprint.Depth = 1;
            sourceFootprint.RowPitch = static_cast<UINT>(footprint.Footprint.RowPitch);
            D3D12_PLACED_SUBRESOURCE_FOOTPRINT sourcePlaced{};
            sourcePlaced.Offset = 0;
            sourcePlaced.Footprint = sourceFootprint;
            D3D12_TEXTURE_COPY_LOCATION copyDest{};
            copyDest.pResource = texture;
            copyDest.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
            copyDest.SubresourceIndex = 0;
            D3D12_TEXTURE_COPY_LOCATION copySource{};
            copySource.pResource = upload.Get();
            copySource.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
            copySource.PlacedFootprint = sourcePlaced;
            list->CopyTextureRegion(&copyDest, 0, 0, 0, &copySource, nullptr);

            D3D12_RESOURCE_BARRIER back = barrier;
            back.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
            back.Transition.StateAfter  = stateAfter;
            list->ResourceBarrier(1, &back);
            ThrowIfFailed(list->Close(), "Copy list close");

            ID3D12CommandList* lists[] = {list.Get()};
            queue->ExecuteCommandLists(1, lists);
            WaitForIdle();
        }

        /// <summary>静态缓冲初始化上传。</summary>
        /// <param name="buffer">目标缓冲。</param>
        /// <param name="data">数据。</param>
        /// <param name="size">字节数。</param>
        void UploadBuffer(ID3D12Resource* buffer, const void* data, SizeType size)
        {
            ComPtr<ID3D12Resource> upload;
            D3D12_HEAP_PROPERTIES uploadProps{D3D12_HEAP_TYPE_UPLOAD};
            const D3D12_RESOURCE_DESC uploadDesc =
                MakeBufferDesc(static_cast<UINT64>(size));
            ThrowIfFailed(device->CreateCommittedResource(
                &uploadProps, D3D12_HEAP_FLAG_NONE, &uploadDesc,
                D3D12_RESOURCE_STATE_GENERIC_READ, nullptr,
                IID_PPV_ARGS(upload.GetAddressOf())), "Upload buffer");
            void* mapped = nullptr;
            ThrowIfFailed(upload->Map(0, nullptr, &mapped), "Upload map");
            std::memcpy(mapped, data, size);
            upload->Unmap(0, nullptr);

            ComPtr<ID3D12CommandAllocator> allocator;
            ThrowIfFailed(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,
                          IID_PPV_ARGS(allocator.GetAddressOf())), "Copy allocator");
            ComPtr<ID3D12GraphicsCommandList> list;
            ThrowIfFailed(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT,
                          allocator.Get(), nullptr,
                          IID_PPV_ARGS(list.GetAddressOf())), "Copy list");
            // 默认堆缓冲：COMMON → COPY_DEST → COMMON（GPU 完成后衰减回 COMMON）
            D3D12_RESOURCE_BARRIER toDest{};
            toDest.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
            toDest.Transition.pResource   = buffer;
            toDest.Transition.StateBefore = D3D12_RESOURCE_STATE_COMMON;
            toDest.Transition.StateAfter  = D3D12_RESOURCE_STATE_COPY_DEST;
            toDest.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
            list->ResourceBarrier(1, &toDest);
            list->CopyBufferRegion(buffer, 0, upload.Get(), 0, size);
            D3D12_RESOURCE_BARRIER toCommon = toDest;
            toCommon.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
            toCommon.Transition.StateAfter  = D3D12_RESOURCE_STATE_COMMON;
            list->ResourceBarrier(1, &toCommon);
            ThrowIfFailed(list->Close(), "Copy close");
            ID3D12CommandList* lists[] = {list.Get()};
            queue->ExecuteCommandLists(1, lists);
            WaitForIdle();
        }

        /// <summary>惰性创建/复用 RTV。</summary>
        /// <param name="texture">纹理。</param>
        /// <returns>CPU 描述符句柄。</returns>
        D3D12_CPU_DESCRIPTOR_HANDLE GetRtvFor(ID3D12Resource* texture)
        {
            const UINT index = AllocateRtv();
            D3D12_CPU_DESCRIPTOR_HANDLE handle = rtvHeap->GetCPUDescriptorHandleForHeapStart();
            handle.ptr += static_cast<SIZE_T>(index * rtvSize);
            device->CreateRenderTargetView(texture, nullptr, handle);
            return handle;
        }

        /// <summary>惰性创建/复用 DSV。</summary>
        /// <param name="texture">纹理。</param>
        /// <returns>CPU 描述符句柄。</returns>
        D3D12_CPU_DESCRIPTOR_HANDLE GetDsvFor(ID3D12Resource* texture)
        {
            const UINT index = AllocateDsv();
            D3D12_CPU_DESCRIPTOR_HANDLE handle = dsvHeap->GetCPUDescriptorHandleForHeapStart();
            handle.ptr += static_cast<SIZE_T>(index * dsvSize);
            device->CreateDepthStencilView(texture, nullptr, handle);
            return handle;
        }

        /// <summary>创建 PSO（带 RTV/DSV 格式键）。</summary>
        /// <param name="keyDesc">管线描述。</param>
        /// <param name="rtvFormat">RTV 格式。</param>
        /// <param name="dsvFormat">DSV 格式（Unknown = 无深度）。</param>
        /// <returns>PSO。</returns>


        // ---- 资源创建 -------------------------------------------------------

        /// <summary>函数 <c>CreateBuffer</c>：按参数完成对应操作。</summary>
        /// <param name="desc">输入参数 <c>desc</c>。</param>
        /// <param name="initialData">输入参数 <c>initialData</c>。</param>
        /// <returns>操作结果。</returns>
        Ref<IBuffer> CreateBuffer(const BufferDesc& desc, const void* initialData) override;
        /// <summary>函数 <c>CreateTexture</c>：按参数完成对应操作。</summary>
        /// <param name="desc">输入参数 <c>desc</c>。</param>
        /// <param name="initialData">输入参数 <c>initialData</c>。</param>
        /// <returns>操作结果。</returns>
        Ref<ITexture> CreateTexture(const TextureDesc& desc, const void* initialData) override;
        /// <summary>函数 <c>CreateShader</c>：按参数完成对应操作。</summary>
        /// <param name="stage">输入参数 <c>stage</c>。</param>
        /// <param name="bytecode">输入参数 <c>bytecode</c>。</param>
        /// <param name="size">输入参数 <c>size</c>。</param>
        /// <returns>操作结果。</returns>
        Ref<IShader> CreateShader(ShaderStage stage, const void* bytecode, SizeType size) override;
        /// <summary>函数 <c>CompileShader</c>：按参数完成对应操作。</summary>
        /// <param name="stage">输入参数 <c>stage</c>。</param>
        /// <param name="source">输入参数 <c>source</c>。</param>
        /// <param name="entryPoint">输入参数 <c>entryPoint</c>。</param>
        /// <param name="profile">输入参数 <c>profile</c>。</param>
        /// <param name="errorText">输入参数 <c>errorText</c>。</param>
        /// <returns>操作结果。</returns>
        Ref<IShader> CompileShader(ShaderStage stage, const char* source, const char* entryPoint,
                                   const char* profile, String* errorText) override;
        /// <summary>函数 <c>CreatePipeline</c>：按参数完成对应操作。</summary>
        /// <param name="desc">输入参数 <c>desc</c>。</param>
        /// <returns>操作结果。</returns>
        Ref<IPipeline> CreatePipeline(const PipelineDesc& desc) override;
        /// <summary>函数 <c>CreateCommandList</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        Ref<ICommandList> CreateCommandList() override;
        /// <summary>函数 <c>CreateSwapChain</c>：按参数完成对应操作。</summary>
        /// <param name="nativeWindow">输入参数 <c>nativeWindow</c>。</param>
        /// <param name="width">输入参数 <c>width</c>。</param>
        /// <param name="height">输入参数 <c>height</c>。</param>
        /// <returns>操作结果。</returns>
        Ref<ISwapChain> CreateSwapChain(void* nativeWindow, UInt32 width, UInt32 height) override;
        /// <summary>函数 <c>ReadTexture</c>：按参数完成对应操作。</summary>
        /// <param name="texture">输入参数 <c>texture</c>。</param>
        /// <param name="pixels">输入参数 <c>pixels</c>。</param>
        /// <returns>操作结果。</returns>
        bool ReadTexture(ITexture* texture, std::vector<UInt8>& pixels) override;
        /// <summary>创建 PSO（带 RTV/DSV 格式键）。</summary>
        /// <param name="keyDesc">管线描述。</param>
        /// <param name="vertexBytecode">顶点字节码。</param>
        /// <param name="pixelBytecode">像素字节码。</param>
        /// <param name="rtvFormat">RTV 格式。</param>
        /// <param name="dsvFormat">DSV 格式。</param>
        /// <returns>PSO。</returns>
        ComPtr<ID3D12PipelineState> CreatePipelineState(
            const PipelineDesc& keyDesc, const Collections::List<Byte>& vertexBytecode,
            const Collections::List<Byte>& pixelBytecode, DXGI_FORMAT rtvFormat,
            DXGI_FORMAT dsvFormat, UINT sampleCount);

        /// <summary>GPU 计时器需要直接往队列排时间戳。</summary>
        friend class D3D12GpuTimer;

        // ---- 字段 -----------------------------------------------------------

        /// <summary>保存 <c>device</c> 的状态；类型与取值范围见声明。</summary>
        ComPtr<ID3D12Device> device;
        /// <summary>保存 <c>device4</c> 的状态；类型与取值范围见声明。</summary>
        ComPtr<ID3D12Device4> device4;
        /// <summary>保存 <c>queue</c> 的状态；类型与取值范围见声明。</summary>
        ComPtr<ID3D12CommandQueue> queue;
        /// <summary>保存 <c>rootSignature</c> 的状态；类型与取值范围见声明。</summary>
        ComPtr<ID3D12RootSignature> rootSignature;
        /// <summary>字段 <c>computeRootSignature</c>（计算管线用：CBV/SRV/UAV 表）。</summary>
        ComPtr<ID3D12RootSignature> computeRootSignature;

        /// <summary>保存 <c>fence</c> 的状态；类型与取值范围见声明。</summary>
        ComPtr<ID3D12Fence> fence;
        /// <summary>保存 <c>fenceValue</c> 的状态；类型与取值范围见声明。</summary>
        UINT64 fenceValue = 0;
        /// <summary>保存 <c>fenceEvent</c> 的状态；类型与取值范围见声明。</summary>
        HANDLE fenceEvent = nullptr;
        /// <summary>字段 <c>resourceHeap</c>（非着色器可见的持久 SRV/RTV/DSV 源）。</summary>
        ComPtr<ID3D12DescriptorHeap> resourceHeap;
        /// <summary>保存 <c>rtvHeap</c> 的状态；类型与取值范围见声明。</summary>
        ComPtr<ID3D12DescriptorHeap> rtvHeap;
        /// <summary>保存 <c>dsvHeap</c> 的状态；类型与取值范围见声明。</summary>
        ComPtr<ID3D12DescriptorHeap> dsvHeap;
        /// <summary>保存 <c>samplerHeap</c> 的状态；类型与取值范围见声明。</summary>
        ComPtr<ID3D12DescriptorHeap> samplerHeap;
        /// <summary>保存 <c>shaderVisibleHeap</c> 的状态；类型与取值范围见声明。</summary>
        ComPtr<ID3D12DescriptorHeap> shaderVisibleHeap;
        /// <summary>保存 <c>shaderVisibleSamplerHeap</c> 的状态；类型与取值范围见声明。</summary>
        ComPtr<ID3D12DescriptorHeap> shaderVisibleSamplerHeap;
        /// <summary>保存 <c>info</c> 的状态；类型与取值范围见声明。</summary>
        AdapterInfo info;
        /// <summary>保存 <c>rtvSize</c> 的状态；类型与取值范围见声明。</summary>
        UINT rtvSize = 0;
        /// <summary>保存 <c>dsvSize</c> 的状态；类型与取值范围见声明。</summary>
        UINT dsvSize = 0;
        /// <summary>保存 <c>rtvAllocated</c> 的状态；类型与取值范围见声明。</summary>
        UINT rtvAllocated = 0;
        /// <summary>保存 <c>dsvAllocated</c> 的状态；类型与取值范围见声明。</summary>
        UINT dsvAllocated = 0;
        /// <summary>保存 <c>srvSize</c> 的状态；类型与取值范围见声明。</summary>
        UINT srvSize = 0;
        /// <summary>保存 <c>samplerSize</c> 的状态；类型与取值范围见声明。</summary>
        UINT samplerSize = 0;
        /// <summary>保存 <c>srvAllocated</c> 的状态；类型与取值范围见声明。</summary>
        UINT srvAllocated = 0;
        /// <summary>保存 <c>cbvAllocated</c> 的状态；类型与取值范围见声明。</summary>
        UINT cbvAllocated = 0;
    };

    // ========================================================================
    //  资源实现
    // ========================================================================

    /// <summary>D3D12 缓冲。</summary>
    class D3D12Buffer final : public IBuffer
    {
    public:
        /// <summary>提供 <c>D3D12Buffer</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="desc">描述。</param>
        /// <param name="resource">原生资源。</param>
        /// <param name="mapped">upload 堆的持久映射（Dynamic 时非空）。</param>
        D3D12Buffer(const BufferDesc& desc, ComPtr<ID3D12Resource> resource, void* mapped) noexcept
            : desc(desc)
            , resource(std::move(resource))
            , mappedPointer(mapped)
        {}

        /// <summary>当前资源状态。</summary>
        /// <returns>D3D12 资源状态。</returns>
        [[nodiscard]] D3D12_RESOURCE_STATES CurrentState() const noexcept { return currentState; }

        /// <summary>更新状态跟踪。</summary>
        /// <param name="state">新状态。</param>
        void SetCurrentState(D3D12_RESOURCE_STATES state) noexcept { currentState = state; }

        /// <summary>析构。</summary>
        ~D3D12Buffer() override = default;

        /// <summary>描述。</summary>
        /// <returns>描述。</returns>
        [[nodiscard]] const BufferDesc& Desc() const noexcept override { return desc; }

        /// <summary>更新内容。</summary>
        /// <param name="data">源数据。</param>
        /// <param name="size">字节数。</param>
        /// <param name="offset">偏移。</param>
        /// <returns>成功返回 true。</returns>
        bool Update(const void* data, SizeType size, SizeType offset = 0) override
        {
            if (mappedPointer != nullptr)
            {
                std::memcpy(static_cast<Byte*>(mappedPointer) + offset, data, size);
                return true;
            }
            return false;
        }

        /// <summary>原生资源。</summary>
        /// <returns>ID3D12Resource。</returns>

        /// <summary>从缓冲读数据（Readback 缓冲的 CPU 映射读取）。</summary>
        /// <param name="destination">输出缓冲。</param>
        /// <param name="size">读取字节数。</param>
        /// <param name="offset">读取偏移。</param>
        /// <returns>成功返回 true。</returns>
        bool Read(void* destination, SizeType size, SizeType offset = 0) override
        {
            if (resource == nullptr || size == 0)
            {
                return false;
            }
            D3D12_RANGE readRange{static_cast<SIZE_T>(offset),
                                  static_cast<SIZE_T>(offset + size)};
            void* mapped = nullptr;
            if (FAILED(resource->Map(0, &readRange, &mapped)))
            {
                return false;
            }
            std::memcpy(destination, static_cast<const Byte*>(mapped) + offset, size);
            D3D12_RANGE written{0, 0};
            resource->Unmap(0, &written);
            return true;
        }
        /// <summary>函数 <c>Raw</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] ID3D12Resource* Raw() const noexcept { return resource.Get(); }

    private:
        /// <summary>保存 <c>desc</c> 的状态；类型与取值范围见声明。</summary>
        BufferDesc desc;
        /// <summary>保存 <c>resource</c> 的状态；类型与取值范围见声明。</summary>
        ComPtr<ID3D12Resource> resource;
        /// <summary>字段 <c>currentState</c>（屏障跟踪）。</summary>
        D3D12_RESOURCE_STATES currentState = D3D12_RESOURCE_STATE_COMMON;
        /// <summary>保存 <c>mappedPointer</c> 的状态；类型与取值范围见声明。</summary>
        void* mappedPointer = nullptr;
    };

    /// <summary>D3D12 纹理。</summary>
    class D3D12Texture final : public ITexture
    {
    public:
        /// <summary>提供 <c>D3D12Texture</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="desc">描述。</param>
        /// <param name="resource">原生资源。</param>
        D3D12Texture(const TextureDesc& desc, ComPtr<ID3D12Resource> resource) noexcept
            : desc(desc)
            , resource(std::move(resource))
        {}

        /// <summary>当前资源状态（屏障跟踪用）。</summary>
        /// <returns>D3D12 资源状态。</returns>
        [[nodiscard]] D3D12_RESOURCE_STATES CurrentState() const noexcept { return currentState; }

        /// <summary>更新状态跟踪。</summary>
        /// <param name="state">新状态。</param>
        void SetCurrentState(D3D12_RESOURCE_STATES state) noexcept { currentState = state; }

        /// <summary>析构。</summary>
        ~D3D12Texture() override = default;

        /// <summary>描述。</summary>
        /// <returns>描述。</returns>
        [[nodiscard]] const TextureDesc& Desc() const noexcept override { return desc; }

        /// <summary>原生资源。</summary>
        /// <returns>ID3D12Resource。</returns>
        [[nodiscard]] ID3D12Resource* Raw() const noexcept { return resource.Get(); }

        /// <summary>SRV 描述符（GPU 可见堆内）。</summary>
        /// <returns>GPU 句柄。</returns>
        [[nodiscard]] D3D12_GPU_DESCRIPTOR_HANDLE GpuSrv() const noexcept { return gpuSrv; }

        /// <summary>设置 SRV 描述符。</summary>
        /// <param name="handle">GPU 句柄。</param>
        void SetGpuSrv(D3D12_GPU_DESCRIPTOR_HANDLE handle) noexcept { gpuSrv = handle; }

    private:
        /// <summary>保存 <c>desc</c> 的状态；类型与取值范围见声明。</summary>
        TextureDesc desc;
        /// <summary>保存 <c>resource</c> 的状态；类型与取值范围见声明。</summary>
        ComPtr<ID3D12Resource> resource;
        /// <summary>保存 <c>gpuSrv</c> 的状态；类型与取值范围见声明。</summary>
        D3D12_GPU_DESCRIPTOR_HANDLE gpuSrv{};
        /// <summary>字段 <c>currentState</c>（屏障跟踪）。</summary>
        D3D12_RESOURCE_STATES currentState = D3D12_RESOURCE_STATE_COMMON;
    };

    /// <summary>D3D12 着色器（字节码）。</summary>
    class D3D12Shader final : public IShader
    {
    public:
        /// <summary>提供 <c>D3D12Shader</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="stage">阶段。</param>
        /// <param name="bytecode">字节码。</param>
        /// <param name="size">字节数。</param>
        D3D12Shader(ShaderStage stage, const void* bytecode, SizeType size)
            : stage(stage)
        {
            bytecodeData.Resize(size);
            if (size != 0)
            {
                std::memcpy(bytecodeData.Data(), bytecode, size);
            }
        }

        /// <summary>阶段。</summary>
        /// <returns>阶段。</returns>
        [[nodiscard]] ShaderStage Stage() const noexcept override { return stage; }

        /// <summary>字节码。</summary>
        /// <returns>字节列表。</returns>
        [[nodiscard]] const Collections::List<Byte>& Bytecode() const noexcept
        {
            return bytecodeData;
        }

    private:
        /// <summary>保存 <c>stage</c> 的状态；类型与取值范围见声明。</summary>
        ShaderStage stage;
        /// <summary>保存 <c>bytecodeData</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> bytecodeData;
    };

    /// <summary>D3D12 管线（惰性 PSO）。</summary>
    class D3D12Pipeline final : public IPipeline
    {
    public:
        /// <summary>提供 <c>D3D12Pipeline</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="desc">描述。</param>
        D3D12Pipeline(const PipelineDesc& desc) noexcept
            : desc(desc)
        {}

        /// <summary>析构。</summary>
        ~D3D12Pipeline() override = default;

        /// <summary>描述。</summary>
        /// <returns>描述。</returns>
        [[nodiscard]] const PipelineDesc& Desc() const noexcept override { return desc; }

        /// <summary>已缓存的 PSO（惰性创建产物）。</summary>
        /// <returns>PSO 指针。</returns>
        [[nodiscard]] ID3D12PipelineState* Raw() const noexcept { return state.Get(); }

        /// <summary>缓存 PSO。</summary>
        /// <param name="state">PSO。</param>
        void CacheState(ComPtr<ID3D12PipelineState> state) noexcept { this->state = std::move(state); }

        /// <summary>缓存的 RTV 格式（PSO 键的一部分）。</summary>
        /// <returns>格式。</returns>
        [[nodiscard]] DXGI_FORMAT CachedRtvFormat() const noexcept { return cachedRtvFormat; }

        /// <summary>缓存的采样数（PSO 与 RTV 采样数必须一致）。</summary>
        /// <returns>采样数。</returns>
        [[nodiscard]] UINT CachedSampleCount() const noexcept { return cachedSampleCount; }

        /// <summary>缓存的 DSV 格式。</summary>
        /// <returns>格式。</returns>
        [[nodiscard]] DXGI_FORMAT CachedDsvFormat() const noexcept { return cachedDsvFormat; }

        /// <summary>记录缓存键的格式。</summary>
        /// <param name="rtv">RTV 格式。</param>
        /// <param name="dsv">DSV 格式。</param>
        void CacheFormats(DXGI_FORMAT rtv, DXGI_FORMAT dsv, UINT samples) noexcept
        {
            cachedRtvFormat = rtv;
            cachedDsvFormat = dsv;
            cachedSampleCount = samples;
        }

        /// <summary>缓存的顶点着色器字节码（PSO 创建需要）。</summary>
        /// <returns>字节码。</returns>
        [[nodiscard]] Collections::List<Byte> TakeVertexBytecode() const
        {
            return vertexBytecode;
        }

        /// <summary>缓存的像素着色器字节码。</summary>
        /// <returns>字节码。</returns>
        [[nodiscard]] Collections::List<Byte> TakePixelBytecode() const
        {
            return pixelBytecode;
        }

        /// <summary>缓存的计算着色器字节码。</summary>
        /// <returns>字节码。</returns>
        [[nodiscard]] Collections::List<Byte> TakeComputeBytecode() const
        {
            return computeBytecode;
        }

        /// <summary>是否为计算管线（desc.ComputeShader 非空）。</summary>
        /// <returns>计算管线返回 true。</returns>
        [[nodiscard]] bool IsCompute() const noexcept
        {
            return desc.ComputeShader != nullptr;
        }

        /// <summary>缓存着色器字节码（CreatePipeline 时读取）。</summary>
        /// <param name="vertex">顶点字节码。</param>
        /// <param name="pixel">像素字节码。</param>
        void CacheBytecode(Collections::List<Byte> vertex, Collections::List<Byte> pixel)
        {
            vertexBytecode = std::move(vertex);
            pixelBytecode = std::move(pixel);
        }

    private:
        /// <summary>保存 <c>desc</c> 的状态；类型与取值范围见声明。</summary>
        PipelineDesc desc;
        /// <summary>保存 <c>state</c> 的状态；类型与取值范围见声明。</summary>
        ComPtr<ID3D12PipelineState> state;
        /// <summary>字段 <c>computeBytecode</c>（计算管线用）。</summary>
        Collections::List<Byte> computeBytecode;
        /// <summary>保存 <c>cachedRtvFormat</c> 的状态；类型与取值范围见声明。</summary>
        DXGI_FORMAT cachedRtvFormat = DXGI_FORMAT_UNKNOWN;
        /// <summary>缓存的采样数（PSO 键的一部分）。</summary>
        UINT cachedSampleCount = 1;
        /// <summary>保存 <c>cachedDsvFormat</c> 的状态；类型与取值范围见声明。</summary>
        DXGI_FORMAT cachedDsvFormat = DXGI_FORMAT_UNKNOWN;
        /// <summary>保存 <c>vertexBytecode</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> vertexBytecode;
        /// <summary>保存 <c>pixelBytecode</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Byte> pixelBytecode;
    };

    // ========================================================================
    //  命令列表实现（在同文件后部：需要 D3D12Device 完整定义）
    // ========================================================================
    // ========================================================================
    //  D3D12CommandList —— 命令录制
    // ========================================================================

    /// <summary>D3D12 命令列表（录制 + Flush 提交）。</summary>
    class D3D12CommandList final : public ICommandList
    {
    public:
        /// <summary>提供 <c>D3D12CommandList</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="device">设备。</param>
        D3D12CommandList(D3D12Device* device)
            : device(device)
        {
            ThrowIfFailed(device->Raw()->CreateCommandAllocator(
                D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(allocator.GetAddressOf())),
                "Command allocator");
            ThrowIfFailed(device->Raw()->CreateCommandList(
                0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocator.Get(), nullptr,
                IID_PPV_ARGS(list.GetAddressOf())), "Command list");
            isRecording = true;
        }

        /// <summary>析构。</summary>
        ~D3D12CommandList() override = default;

        /// <summary>开始渲染通道（OMSetRenderTargets + 清除 + 状态转换）。</summary>
        /// <param name="desc">通道描述。</param>
        void BeginRenderPass(const RenderPassDesc& desc) override
        {
            EnsureRecording();
            // 每个通道自己声明目标，必须先把上一个通道的绑定清干净：
            // 否则"颜色通道之后的纯深度通道"会复用上一通道的 RTV 句柄，
            // WARP/驱动会把它当成悬垂描述符并移除设备（0x887A0005）。
            hasRtv = false;
            hasDsv = false;
            rtvFormat = DXGI_FORMAT_UNKNOWN;
            dsvFormat = DXGI_FORMAT_UNKNOWN;
            rtvSampleCount = 1;
            if (desc.ColorTarget != nullptr)
            {
                auto* target = static_cast<D3D12Texture*>(const_cast<void*>(desc.ColorTarget));
                TransitionTo(target, D3D12_RESOURCE_STATE_RENDER_TARGET);
                rtvFormat = ToDxgi(target->Desc().PixelFormat);
                // PSO 的 SampleDesc.Count 必须与 RTV 一致，否则绘制时校验失败。
                rtvSampleCount = target->Desc().SampleCount == 0 ? 1u : target->Desc().SampleCount;
                rtvHandle = device->GetRtvFor(target->Raw());
                hasRtv = true;
            }
            if (desc.DepthTarget != nullptr)
            {
                auto* target = static_cast<D3D12Texture*>(const_cast<void*>(desc.DepthTarget));
                TransitionTo(target, D3D12_RESOURCE_STATE_DEPTH_WRITE);
                dsvFormat = ToDxgi(target->Desc().PixelFormat);
                dsvHandle = device->GetDsvFor(target->Raw());
                hasDsv = true;
            }
            if (hasRtv)
            {
                list->OMSetRenderTargets(1, &rtvHandle, false,
                                         hasDsv ? &dsvHandle : nullptr);
            }
            else if (hasDsv)
            {
                list->OMSetRenderTargets(0, nullptr, false, &dsvHandle);
            }
            if (desc.ClearColorTarget && hasRtv)
            {
                const FLOAT clear[4] = {desc.ClearColor.R, desc.ClearColor.G,
                                         desc.ClearColor.B, desc.ClearColor.A};
                list->ClearRenderTargetView(rtvHandle, clear, 0, nullptr);
            }
            if (desc.ClearDepth && hasDsv)
            {
                list->ClearDepthStencilView(dsvHandle, D3D12_CLEAR_FLAG_DEPTH,
                                            desc.DepthValue, 0, 0, nullptr);
            }
        }

        /// <summary>结束渲染通道（提交并等待）。</summary>
        void EndRenderPass() override
        {
            if (hasCommands == false) { return; }
            SubmitAndWait();
        }

        /// <summary>绑定管线（惰性 PSO 创建；计算/图形分支）。</summary>
        /// <param name="pipeline">管线对象。</param>
        void SetPipeline(IPipeline* pipeline) override
        {
            EnsureRecording();
            auto* pipelineImpl = static_cast<D3D12Pipeline*>(pipeline);
            currentPipeline = pipelineImpl;
            const bool isCompute = pipelineImpl->IsCompute();
            if (pipelineImpl->Raw() == nullptr ||
                (isCompute == false &&
                 (pipelineImpl->CachedRtvFormat() != rtvFormat ||
                  pipelineImpl->CachedDsvFormat() != dsvFormat ||
                  pipelineImpl->CachedSampleCount() != rtvSampleCount)))
            {
                ComPtr<ID3D12PipelineState> state = device->CreatePipelineState(
                    pipelineImpl->Desc(), pipelineImpl->TakeVertexBytecode(),
                    pipelineImpl->TakePixelBytecode(), rtvFormat, dsvFormat, rtvSampleCount);
                pipelineImpl->CacheState(std::move(state));
                if (isCompute == false)
                {
                    pipelineImpl->CacheFormats(rtvFormat, dsvFormat, rtvSampleCount);
                }
            }
            list->SetPipelineState(pipelineImpl->Raw());
            if (isCompute)
            {
                list->SetComputeRootSignature(device->ComputeRootSignature());
                computePipelineBound = true;
            }
            else
            {
                list->SetGraphicsRootSignature(device->RootSignature());
                computePipelineBound = false;
            }
        }

        /// <summary>设置视口。</summary>
        void SetViewport(const Viewport& viewport) override
        {
            EnsureRecording();
            D3D12_VIEWPORT native{viewport.X, viewport.Y, viewport.Width, viewport.Height,
                                  viewport.MinDepth, viewport.MaxDepth};
            list->RSSetViewports(1, &native);
        }

        /// <summary>设置裁剪矩形。</summary>
        void SetScissor(const RectI& rect) override
        {
            EnsureRecording();
            D3D12_RECT native{rect.X, rect.Y, rect.X + rect.Width, rect.Y + rect.Height};
            list->RSSetScissorRects(1, &native);
        }

        /// <summary>绑定顶点缓冲。</summary>
        void SetVertexBuffer(IBuffer* buffer, UInt32 offset = 0) override
        {
            EnsureRecording();
            auto* impl = static_cast<D3D12Buffer*>(buffer);
            D3D12_VERTEX_BUFFER_VIEW view{};
            view.BufferLocation = impl->Raw()->GetGPUVirtualAddress() + offset;
            view.SizeInBytes = static_cast<UINT>(impl->Desc().Size - offset);
            view.StrideInBytes = impl->Desc().Stride;
            list->IASetVertexBuffers(0, 1, &view);
        }

        /// <summary>绑定索引缓冲。</summary>
        void SetIndexBuffer(IBuffer* buffer, IndexFormat format) override
        {
            EnsureRecording();
            auto* impl = static_cast<D3D12Buffer*>(buffer);
            D3D12_INDEX_BUFFER_VIEW view{};
            view.BufferLocation = impl->Raw()->GetGPUVirtualAddress();
            view.SizeInBytes = static_cast<UINT>(impl->Desc().Size);
            view.Format = (format == IndexFormat::UInt32) ? DXGI_FORMAT_R32_UINT
                                                        : DXGI_FORMAT_R16_UINT;
            list->IASetIndexBuffer(&view);
        }

        /// <summary>绑定常量缓冲（写进着色器可见堆 b[slot]）。</summary>
        void SetConstantBuffer(ShaderStage stage, UInt32 slot, IBuffer* buffer) override
        {
            EnsureRecording();
            auto* impl = static_cast<D3D12Buffer*>(buffer);
            if (impl == nullptr || impl->Raw() == nullptr) { return; }
            D3D12_CPU_DESCRIPTOR_HANDLE cpu = device->ShaderVisibleCpu(slot);
            D3D12_CONSTANT_BUFFER_VIEW_DESC cbv{};
            cbv.BufferLocation = impl->Raw()->GetGPUVirtualAddress();
            cbv.SizeInBytes = static_cast<UINT>((impl->Desc().Size + 255u) / 256u * 256u);
            device->Raw()->CreateConstantBufferView(&cbv, cpu);
            constantTableDirty = true;
        }

        /// <summary>绑定纹理（SRV 描述符于 t[slot]）。</summary>
        void SetTexture(ShaderStage stage, UInt32 slot, ITexture* texture) override
        {
            EnsureRecording();
            if (texture == nullptr) { return; }
            auto* impl = static_cast<D3D12Texture*>(texture);
            D3D12_CPU_DESCRIPTOR_HANDLE cpu = device->ShaderVisibleSrvCpu(slot);
            device->Raw()->CreateShaderResourceView(impl->Raw(), nullptr, cpu);
            textureTableDirty = true;
        }

        /// <summary>绑定采样器（写入着色器可见采样器堆的 s[slot]）。</summary>
        /// <param name="stage">着色阶段（D3D12 的采样器表对所有阶段可见，此参数被忽略）。</param>
        /// <param name="slot">采样器槽位 0..7。</param>
        /// <param name="sampler">采样器描述。</param>
        /// <remarks>
        /// 根签名把 s0..s7 声明成描述符表（不是静态采样器），所以这里必须真的写进堆里。
        /// 早先该函数是空实现且 BindTables 也没绑定采样器表，采样时等于没有采样器——
        /// 属于 D3D12 未定义行为：像素边缘随机差异，严重时直接移除设备（0x887A0005）。
        /// </remarks>
        void SetSampler(ShaderStage stage, UInt32 slot, const SamplerDesc& sampler) override
        {
            (void)stage;
            EnsureRecording();
            if (slot >= 8u) { return; }

            D3D12_SAMPLER_DESC native{};
            native.Filter = sampler.Linear ? D3D12_FILTER_MIN_MAG_MIP_LINEAR
                                           : D3D12_FILTER_MIN_MAG_MIP_POINT;
            native.AddressU = sampler.RepeatU ? D3D12_TEXTURE_ADDRESS_MODE_WRAP
                                              : D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
            native.AddressV = sampler.RepeatV ? D3D12_TEXTURE_ADDRESS_MODE_WRAP
                                              : D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
            native.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
            native.MipLODBias = 0.0f;
            native.MaxAnisotropy = sampler.MaxAnisotropy == 0 ? 1u : sampler.MaxAnisotropy;
            native.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
            native.MinLOD = 0.0f;
            native.MaxLOD = D3D12_FLOAT32_MAX;
            device->Raw()->CreateSampler(&native, device->SamplerCpu(slot));
            samplerTableDirty = true;
        }

        /// <summary>把结构化缓冲绑定为 SRV（根描述符方式）。</summary>
        void SetShaderResourceBuffer(ShaderStage stage, UInt32 slot, IBuffer* buffer) override
        {
            (void)stage; (void)slot;
            EnsureRecording();
            computeSrvBuffer = static_cast<D3D12Buffer*>(buffer);
        }

        /// <summary>把缓冲绑定为 UAV（根描述符方式）。</summary>
        void SetUnorderedAccessBuffer(UInt32 slot, IBuffer* buffer) override
        {
            (void)slot;
            EnsureRecording();
            computeUavBuffer = static_cast<D3D12Buffer*>(buffer);
        }

        /// <summary>绘制（graphics 根签名描述符表）。</summary>
        void Draw(UInt32 vertexCount, UInt32 firstVertex = 0) override
        {
            EnsureRecording();
            BindTables();
            list->IASetPrimitiveTopology(ToNativeTopology(currentTopology));
            list->DrawInstanced(vertexCount, 1, firstVertex, 0);
        }

        /// <summary>索引绘制。</summary>
        void DrawIndexed(UInt32 indexCount, UInt32 firstIndex = 0, Int32 baseVertex = 0) override
        {
            EnsureRecording();
            BindTables();
            list->IASetPrimitiveTopology(ToNativeTopology(currentTopology));
            list->DrawIndexedInstanced(indexCount, 1, firstIndex, baseVertex, 0);
        }

        /// <summary>计算 Dispatch（根描述符方案：SRV/UAV 用 GPU VA）。</summary>
        /// <remarks>
        /// 根签名参数 0 = SRV、参数 1 = UAV（见 CreateComputeRootSignatureBlob），
        /// 两者必须各绑各的槽位；把 UAV 绑到参数 0 会覆盖 SRV 绑定（历史 bug）。
        /// SRV/UAV 缓冲须显式转换到 NON_PIXEL_SHADER_RESOURCE / UNORDERED_ACCESS
        /// 状态——缓冲虽可从 COMMON 隐式提升，但显式转换不依赖驱动行为且状态
        /// 跟踪可保持一致；Dispatch 后 UAV 转回 COMMON 以便后续 COPY_SOURCE。
        /// </remarks>
        void Dispatch(UInt32 x, UInt32 y, UInt32 z) override
        {
            EnsureRecording();
            list->SetComputeRootSignature(device->ComputeRootSignature());
            D3D12_RESOURCE_BARRIER transition{};
            transition.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
            transition.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
            if (computeSrvBuffer != nullptr && computeSrvBuffer->Raw() != nullptr)
            {
                if (computeSrvBuffer->CurrentState() != D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE)
                {
                    transition.Transition.pResource = computeSrvBuffer->Raw();
                    transition.Transition.StateBefore = computeSrvBuffer->CurrentState();
                    transition.Transition.StateAfter = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
                    list->ResourceBarrier(1, &transition);
                    computeSrvBuffer->SetCurrentState(D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
                }
                list->SetComputeRootShaderResourceView(
                    0, computeSrvBuffer->Raw()->GetGPUVirtualAddress());
            }
            if (computeUavBuffer != nullptr && computeUavBuffer->Raw() != nullptr)
            {
                if (computeUavBuffer->CurrentState() != D3D12_RESOURCE_STATE_UNORDERED_ACCESS)
                {
                    transition.Transition.pResource = computeUavBuffer->Raw();
                    transition.Transition.StateBefore = computeUavBuffer->CurrentState();
                    transition.Transition.StateAfter = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
                    list->ResourceBarrier(1, &transition);
                    computeUavBuffer->SetCurrentState(D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
                }
                list->SetComputeRootUnorderedAccessView(
                    1, computeUavBuffer->Raw()->GetGPUVirtualAddress());
            }
            list->Dispatch(x, y, z);
            D3D12_RESOURCE_BARRIER uavBarrier{};
            uavBarrier.Type = D3D12_RESOURCE_BARRIER_TYPE_UAV;
            uavBarrier.UAV.pResource = nullptr;
            list->ResourceBarrier(1, &uavBarrier);
            // UAV 转回 COMMON，供后续 CopyBuffer 的 COPY_SOURCE 转换使用
            if (computeUavBuffer != nullptr && computeUavBuffer->Raw() != nullptr)
            {
                transition.Transition.pResource = computeUavBuffer->Raw();
                transition.Transition.StateBefore = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
                transition.Transition.StateAfter = D3D12_RESOURCE_STATE_COMMON;
                list->ResourceBarrier(1, &transition);
                computeUavBuffer->SetCurrentState(D3D12_RESOURCE_STATE_COMMON);
            }
        }

        /// <summary>整块缓冲拷贝（状态转换 + CopyBufferRegion）。</summary>
        /// <remarks>源/目标状态都取自资源状态跟踪，不假设 COMMON——
        /// 例如刚 Dispatch 过的 SRV 缓冲仍在 NON_PIXEL_SHADER_RESOURCE 状态。</remarks>
        void CopyBuffer(IBuffer* destination, IBuffer* source) override
        {
            EnsureRecording();
            auto* destinationImpl = static_cast<D3D12Buffer*>(destination);
            auto* sourceImpl = static_cast<D3D12Buffer*>(source);
            D3D12_RESOURCE_BARRIER toSource{};
            toSource.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
            toSource.Transition.pResource = sourceImpl->Raw();
            toSource.Transition.StateBefore = sourceImpl->CurrentState();
            toSource.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE;
            toSource.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
            if (toSource.Transition.StateBefore != toSource.Transition.StateAfter)
            {
                list->ResourceBarrier(1, &toSource);
            }
            const bool destNeedsTransition =
                destinationImpl->Desc().Kind != BufferKind::Readback;
            if (destNeedsTransition)
            {
                D3D12_RESOURCE_BARRIER toDest{};
                toDest.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
                toDest.Transition.pResource = destinationImpl->Raw();
                toDest.Transition.StateBefore = destinationImpl->CurrentState();
                toDest.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_DEST;
                toDest.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
                if (toDest.Transition.StateBefore != toDest.Transition.StateAfter)
                {
                    list->ResourceBarrier(1, &toDest);
                }
            }
            const UINT64 bytes = destinationImpl->Desc().Size < sourceImpl->Desc().Size
                                     ? destinationImpl->Desc().Size
                                     : sourceImpl->Desc().Size;
            list->CopyBufferRegion(destinationImpl->Raw(), 0, sourceImpl->Raw(), 0, bytes);
            if (destNeedsTransition)
            {
                D3D12_RESOURCE_BARRIER backDest{};
                backDest.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
                backDest.Transition.pResource = destinationImpl->Raw();
                backDest.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
                backDest.Transition.StateAfter = D3D12_RESOURCE_STATE_COMMON;
                backDest.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
                list->ResourceBarrier(1, &backDest);
                destinationImpl->SetCurrentState(D3D12_RESOURCE_STATE_COMMON);
            }
            D3D12_RESOURCE_BARRIER backSource = toSource;
            backSource.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_SOURCE;
            backSource.Transition.StateAfter = D3D12_RESOURCE_STATE_COMMON;
            if (toSource.Transition.StateBefore != toSource.Transition.StateAfter)
            {
                list->ResourceBarrier(1, &backSource);
            }
            sourceImpl->SetCurrentState(D3D12_RESOURCE_STATE_COMMON);
        }

        /// <summary>复制纹理。</summary>
        void CopyTexture(ITexture* destination, ITexture* source) override
        {
            EnsureRecording();
            auto* destinationImpl = static_cast<D3D12Texture*>(destination);
            auto* sourceImpl = static_cast<D3D12Texture*>(source);
            D3D12_RESOURCE_BARRIER barrier{};
            barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
            barrier.Transition.pResource = sourceImpl->Raw();
            barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COMMON;
            barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE;
            barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
            list->ResourceBarrier(1, &barrier);
            list->CopyResource(destinationImpl->Raw(), sourceImpl->Raw());
            D3D12_RESOURCE_BARRIER back = barrier;
            back.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_SOURCE;
            back.Transition.StateAfter = D3D12_RESOURCE_STATE_COMMON;
            list->ResourceBarrier(1, &back);
        }

        /// <summary>提交并等待完成。</summary>
        void Flush() override
        {
            if (hasCommands == false) { return; }
            SubmitAndWait();
        }

        /// <summary>当前拓扑。</summary>
        void SetTopology(Topology topology) noexcept { currentTopology = topology; }

    private:
        /// <summary>保存 <c>device</c> 的状态；类型与取值范围见声明。</summary>
        D3D12Device* device;
        /// <summary>保存 <c>allocator</c> 的状态；类型与取值范围见声明。</summary>
        ComPtr<ID3D12CommandAllocator> allocator;
        /// <summary>保存 <c>list</c> 的状态；类型与取值范围见声明。</summary>
        ComPtr<ID3D12GraphicsCommandList> list;
        /// <summary>保存 <c>isRecording</c> 的状态；类型与取值范围见声明。</summary>
        bool isRecording = false;
        /// <summary>保存 <c>hasCommands</c> 的状态；类型与取值范围见声明。</summary>
        bool hasCommands = false;
        /// <summary>字段 <c>rtvHandle</c> / <c>dsvHandle</c>。</summary>
        D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle{};
        D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle{};
        /// <summary>当前颜色目标的采样数，用于 PSO 的 SampleDesc 匹配。</summary>
        UInt32 rtvSampleCount = 1;
        /// <summary>字段 <c>hasRtv</c> / <c>hasDsv</c>。</summary>
        bool hasRtv = false;
        bool hasDsv = false;
        /// <summary>字段 <c>rtvFormat</c> / <c>dsvFormat</c>。</summary>
        DXGI_FORMAT rtvFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
        DXGI_FORMAT dsvFormat = DXGI_FORMAT_UNKNOWN;
        /// <summary>保存 <c>currentPipeline</c> 的状态；类型与取值范围见声明。</summary>
        D3D12Pipeline* currentPipeline = nullptr;
        /// <summary>保存 <c>currentTopology</c> 的状态；类型与取值范围见声明。</summary>
        Topology currentTopology = Topology::TriangleList;
        /// <summary>字段 <c>constantTableDirty</c> / <c>textureTableDirty</c>。</summary>
        bool constantTableDirty = false;
        bool textureTableDirty = false;
        /// <summary>采样器表是否需要重新绑定根参数 2。</summary>
        bool samplerTableDirty = false;
        /// <summary>保存 <c>descriptorHeapsSet</c> 的状态；类型与取值范围见声明。</summary>
        bool descriptorHeapsSet = false;
        /// <summary>保存 <c>computePipelineBound</c> 的状态；类型与取值范围见声明。</summary>
        bool computePipelineBound = false;
        /// <summary>字段 <c>computeSrvBuffer</c> / <c>computeUavBuffer</c>。</summary>
        D3D12Buffer* computeSrvBuffer = nullptr;
        D3D12Buffer* computeUavBuffer = nullptr;

        /// <summary>把纹理转换到目标状态（带跟踪；同态则跳过）。</summary>
        void TransitionTo(D3D12Texture* texture, D3D12_RESOURCE_STATES newState)
        {
            if (texture->CurrentState() == newState) { return; }
            D3D12_RESOURCE_BARRIER barrier{};
            barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
            barrier.Transition.pResource = texture->Raw();
            barrier.Transition.StateBefore = texture->CurrentState();
            barrier.Transition.StateAfter = newState;
            barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
            list->ResourceBarrier(1, &barrier);
            texture->SetCurrentState(newState);
        }

        /// <summary>确保命令列表处于录制状态。</summary>
        void EnsureRecording()
        {
            if (!isRecording)
            {
                ThrowIfFailed(allocator->Reset(), "Allocator reset");
                ThrowIfFailed(list->Reset(allocator.Get(), nullptr), "List reset");
                isRecording = true;
                descriptorHeapsSet = false;
                samplerTableDirty = false;
            }
            hasCommands = true;
        }

        /// <summary>关闭命令列表 → 执行 → 等待 → 重置以复用。</summary>
        void SubmitAndWait()
        {
            ThrowIfFailed(list->Close(), "Command list close");
            ID3D12CommandList* lists[] = {list.Get()};
            device->Queue()->ExecuteCommandLists(1, lists);
            device->WaitForIdle();
            ThrowIfFailed(allocator->Reset(), "Allocator reset");
            ThrowIfFailed(list->Reset(allocator.Get(), nullptr), "List reset");
            isRecording = true;
            hasCommands = false;
            constantTableDirty = false;
            textureTableDirty = false;
            samplerTableDirty = false;
            descriptorHeapsSet = false;
        }

        /// <summary>把 CBV/SRV 描述符表绑定到根参数（graphics 路径用）。</summary>
        void BindTables()
        {
            if (descriptorHeapsSet == false)
            {
                // 根签名同时用 CBV/SRV 表与采样器表，两个堆必须在一次调用里给全。
                ID3D12DescriptorHeap* heaps[2] = {device->ShaderVisibleHeap(),
                                                 device->ShaderVisibleSamplerHeap()};
                list->SetDescriptorHeaps(2, heaps);
                descriptorHeapsSet = true;
            }
            if (constantTableDirty)
            {
                list->SetGraphicsRootDescriptorTable(0, device->ShaderVisibleGpu(0));
                constantTableDirty = false;
            }
            if (textureTableDirty)
            {
                list->SetGraphicsRootDescriptorTable(1, device->ShaderVisibleGpu(8));
                textureTableDirty = false;
            }
            if (samplerTableDirty)
            {
                list->SetGraphicsRootDescriptorTable(2, device->SamplerGpuBase());
                samplerTableDirty = false;
            }
        }
    };
;

    // ========================================================================
    //  D3D12SwapChain —— 交换链
    // ========================================================================

    /// <summary>D3D12 交换链（FLIP_DISCARD）。</summary>
    class D3D12SwapChain final : public ISwapChain
    {
    public:
        /// <summary>提供 <c>D3D12SwapChain</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="device">所属设备。</param>
        /// <param name="nativeWindow">HWND。</param>
        /// <param name="width">宽。</param>
        /// <param name="height">高。</param>
        D3D12SwapChain(D3D12Device* device, void* nativeWindow, UInt32 width, UInt32 height)
        {
            ComPtr<IDXGIFactory4> factory;
            ThrowIfFailed(CreateDXGIFactory1(IID_PPV_ARGS(factory.GetAddressOf())),
                          "DXGIFactory4");
            DXGI_SWAP_CHAIN_DESC1 swapDesc{};
            swapDesc.BufferCount = 2;
            swapDesc.Width = width;
            swapDesc.Height = height;
            swapDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
            swapDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
            swapDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
            swapDesc.SampleDesc.Count = 1;
            ThrowIfFailed(factory->CreateSwapChainForHwnd(
                device->Queue(), static_cast<HWND>(nativeWindow), &swapDesc,
                nullptr, nullptr, reinterpret_cast<IDXGISwapChain1**>(swapChain.GetAddressOf())),
                "CreateSwapChainForHwnd");
            CreateBackBuffers(width, height);
        }

        /// <summary>析构。</summary>
        ~D3D12SwapChain() override = default;

        /// <summary>当前后台缓冲。</summary>
        /// <returns>纹理。</returns>
        [[nodiscard]] ITexture* BackBuffer() override
        {
            return backBuffers.empty() ? nullptr : backBuffers.back().Get();
        }

        /// <summary>呈现。</summary>
        /// <param name="vsync">垂直同步。</param>
        void Present(bool vsync = true) override
        {
            swapChain->Present(vsync ? 1u : 0u, 0);
        }

        /// <summary>交换链宽度。</summary>
        [[nodiscard]] UInt32 Width() const noexcept override { return backWidth; }

        /// <summary>交换链高度。</summary>
        [[nodiscard]] UInt32 Height() const noexcept override { return backHeight; }

        /// <summary>调整交换链大小。</summary>
        /// <param name="width">宽。</param>
        /// <param name="height">高。</param>
        void Resize(UInt32 width, UInt32 height) override
        {
            for (auto& texture : backBuffers)
            {
                texture = nullptr;
            }
            ThrowIfFailed(swapChain->ResizeBuffers(2, width, height,
                          DXGI_FORMAT_R8G8B8A8_UNORM, 0), "ResizeBuffers");
            CreateBackBuffers(width, height);
        }

        /// <summary>底层交换链。</summary>
        /// <returns>IDXGISwapChain3。</returns>
        [[nodiscard]] IDXGISwapChain3* Raw() const noexcept { return swapChain.Get(); }

    private:
        /// <summary>创建后台缓冲纹理（RTV 描述符由设备管理）。</summary>
        /// <param name="width">宽。</param>
        /// <param name="height">高。</param>
        void CreateBackBuffers(UInt32 width, UInt32 height)
        {
            backWidth = width;
            backHeight = height;
            backBuffers.clear();
            for (UInt32 i = 0; i < 2; ++i)
            {
                ComPtr<ID3D12Resource> resource;
                ThrowIfFailed(swapChain->GetBuffer(i, IID_PPV_ARGS(resource.GetAddressOf())),
                              "Swap chain GetBuffer");
                TextureDesc desc = TextureDesc::Texture2D(width, height, Format::Rgba8Unorm,
                                                          TextureKind::RenderTarget);
                Ref<D3D12Texture> texture = MakeRef<D3D12Texture>(desc, std::move(resource));
                backBuffers.push_back(std::move(texture));
            }
        }

        /// <summary>保存 <c>swapChain</c> 的状态；类型与取值范围见声明。</summary>
        ComPtr<IDXGISwapChain3> swapChain;
        /// <summary>保存 <c>backBuffers</c> 的状态；类型与取值范围见声明。</summary>
        std::vector<Ref<D3D12Texture>> backBuffers;
        /// <summary>字段 <c>backWidth</c> / <c>backHeight</c>。</summary>
        UInt32 backWidth = 0;
        UInt32 backHeight = 0;
    };

    // ========================================================================
    //  工厂 + 注册
    // ========================================================================

    // ========================================================================
    //  D3D12Device 工厂方法定义
    // ========================================================================

    /// <summary>创建缓冲区。</summary>
    inline Ref<IBuffer> D3D12Device::CreateBuffer(const BufferDesc& desc,
                                                  const void* initialData)
    {
        D3D12_HEAP_PROPERTIES heapProps{D3D12_HEAP_TYPE_DEFAULT};
        D3D12_RESOURCE_STATES initialState = D3D12_RESOURCE_STATE_COMMON;
        void* mappedPointer = nullptr;
        ComPtr<ID3D12Resource> resource;

        if (desc.Dynamic)
        {
            heapProps.Type = D3D12_HEAP_TYPE_UPLOAD;
            initialState = D3D12_RESOURCE_STATE_GENERIC_READ;
        }
        if (desc.Kind == BufferKind::Readback)
        {
            heapProps.Type = D3D12_HEAP_TYPE_READBACK;
            initialState = D3D12_RESOURCE_STATE_COPY_DEST;
        }
        const bool wantsUav = desc.UnorderedAccess &&
                              desc.Kind == BufferKind::UnorderedAccess;
        const UINT64 bufferSize = desc.Kind == BufferKind::Constant
                                      ? (static_cast<UINT64>(desc.Size) + 255u) / 256u * 256u
                                      : static_cast<UINT64>(desc.Size);
        D3D12_RESOURCE_DESC resourceDesc = MakeBufferDesc(bufferSize);
        D3D12_RESOURCE_DESC* resourceDescPointer = &resourceDesc;
        D3D12_RESOURCE_DESC uavDesc{};
        if (wantsUav)
        {
            uavDesc = resourceDesc;
            uavDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
            resourceDescPointer = &uavDesc;
        }
        ThrowIfFailed(device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE,
                      resourceDescPointer, initialState, nullptr,
                      IID_PPV_ARGS(resource.GetAddressOf())), "Buffer committed resource");

        if (desc.Dynamic)
        {
            D3D12_RANGE readRange{0, 0};
            ThrowIfFailed(resource->Map(0, &readRange, &mappedPointer), "Buffer map");
            if (initialData != nullptr && desc.Size != 0)
            {
                std::memcpy(mappedPointer, initialData, desc.Size);
            }
        }
        else if (initialData != nullptr && desc.Size != 0)
        {
            UploadBuffer(resource.Get(), initialData, desc.Size);
        }

        auto result = MakeRef<D3D12Buffer>(desc, std::move(resource), mappedPointer);
        result->SetCurrentState(initialState);
        return result;
    }

    /// <summary>创建纹理。</summary>
    inline Ref<ITexture> D3D12Device::CreateTexture(const TextureDesc& desc,
                                                    const void* initialData)
    {
        DXGI_FORMAT format = ToDxgi(desc.PixelFormat);
        if (desc.Kind == TextureKind::DepthStencil && format == DXGI_FORMAT_UNKNOWN)
        {
            format = DXGI_FORMAT_D24_UNORM_S8_UINT;
        }
        D3D12_RESOURCE_DESC resourceDesc{};
        resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        resourceDesc.Width = desc.Width;
        resourceDesc.Height = desc.Height;
        resourceDesc.DepthOrArraySize = 1;
        resourceDesc.MipLevels = static_cast<UINT16>(desc.MipLevels);
        resourceDesc.Format = format;
        resourceDesc.SampleDesc.Count = desc.SampleCount;

        D3D12_HEAP_PROPERTIES heapProps{D3D12_HEAP_TYPE_DEFAULT};
        D3D12_RESOURCE_STATES initialState;
        switch (desc.Kind)
        {
        case TextureKind::RenderTarget:
            initialState = D3D12_RESOURCE_STATE_RENDER_TARGET;
            resourceDesc.Flags |= D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
            break;
        case TextureKind::DepthStencil:
            initialState = D3D12_RESOURCE_STATE_DEPTH_WRITE;
            resourceDesc.Flags |= D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
            break;
        case TextureKind::Readback:
            heapProps.Type = D3D12_HEAP_TYPE_READBACK;
            initialState = D3D12_RESOURCE_STATE_COPY_DEST;
            break;
        case TextureKind::ShaderResource:
        default:
            initialState = D3D12_RESOURCE_STATE_COMMON;
            break;
        }

        ComPtr<ID3D12Resource> resource;
        ThrowIfFailed(device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE,
                      &resourceDesc, initialState, nullptr,
                      IID_PPV_ARGS(resource.GetAddressOf())), "Texture committed resource");

        Ref<D3D12Texture> texture = MakeRef<D3D12Texture>(desc, std::move(resource));
        texture->SetCurrentState(initialState);
        // RTV 分配
        if (desc.Kind == TextureKind::RenderTarget)
        {
            D3D12_RENDER_TARGET_VIEW_DESC rtvDesc{};
            rtvDesc.Format = format;
            rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
            device->CreateRenderTargetView(texture->Raw(), &rtvDesc, GetRtvFor(texture->Raw()));
        }
        if (initialData != nullptr && desc.Kind != TextureKind::Readback)
        {
            UploadTexture(texture->Raw(), desc, initialData, initialState, initialState);
        }
        return texture;
    }

    /// <summary>用原始字节码创建着色器。</summary>
    inline Ref<IShader> D3D12Device::CreateShader(ShaderStage stage, const void* bytecode,
                                                  SizeType size)
    {
        return MakeRef<D3D12Shader>(stage, bytecode, size);
    }

    /// <summary>从源码编译着色器（HLSL，d3dcompiler）。</summary>
    inline Ref<IShader> D3D12Device::CompileShader(ShaderStage stage, const char* source,
                                                   const char* entryPoint, const char* profile,
                                                   String* errorText)
    {
        ComPtr<ID3DBlob> bytecode;
        ComPtr<ID3DBlob> errors;
        const HRESULT hr = D3DCompile(source, std::strlen(source), nullptr, nullptr, nullptr,
                                      entryPoint, profile, 0, 0,
                                      bytecode.GetAddressOf(), errors.GetAddressOf());
        if (FAILED(hr))
        {
            if (errorText != nullptr && errors.Get() != nullptr)
            {
                *errorText = String(static_cast<const char*>(errors->GetBufferPointer()),
                                    errors->GetBufferSize());
            }
            return Ref<IShader>();
        }
        return CreateShader(stage, bytecode->GetBufferPointer(), bytecode->GetBufferSize());
    }

    /// <summary>创建管线（字节码缓存，PSO 惰性）。</summary>
    inline Ref<IPipeline> D3D12Device::CreatePipeline(const PipelineDesc& desc)
    {
        Ref<D3D12Pipeline> pipeline = MakeRef<D3D12Pipeline>(desc);
        if (desc.ComputeShader != nullptr)
        {
            auto* compute = static_cast<const D3D12Shader*>(desc.ComputeShader);
            pipeline->CacheBytecode(compute->Bytecode(), Collections::List<Byte>());
            return pipeline;
        }
        auto* vertex = static_cast<const D3D12Shader*>(desc.VertexShader);
        auto* pixel = static_cast<const D3D12Shader*>(desc.PixelShader);
        if (vertex != nullptr)
        {
            pipeline->CacheBytecode(vertex->Bytecode(), pixel != nullptr
                                                        ? pixel->Bytecode()
                                                        : Collections::List<Byte>());
        }
        return pipeline;
    }

    /// <summary>创建命令列表。</summary>
    inline Ref<ICommandList> D3D12Device::CreateCommandList()
    {
        return MakeRef<D3D12CommandList>(this);
    }

    /// <summary>创建交换链。</summary>
    inline Ref<ISwapChain> D3D12Device::CreateSwapChain(void* nativeWindow, UInt32 width,
                                                        UInt32 height)
    {
        return MakeRef<D3D12SwapChain>(this, nativeWindow, width, height);
    }

    /// <summary>把纹理读回 CPU。</summary>
    inline bool D3D12Device::ReadTexture(ITexture* texture, std::vector<UInt8>& pixels)
    {
        if (texture == nullptr)
        {
            return false;
        }
        auto* source = static_cast<D3D12Texture*>(texture);
        const TextureDesc& desc = source->Desc();
        const UInt32 bytesPerPixel = BytesPerPixel(desc.PixelFormat);
        if (desc.Width == 0 || desc.Height == 0 || bytesPerPixel == 0)
        {
            return false;
        }

        D3D12_RESOURCE_DESC sourceDesc = source->Raw()->GetDesc();
        D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint{};
        UINT64 totalBytes = 0;
        device->GetCopyableFootprints(&sourceDesc, 0, 1, 0, &footprint, nullptr,
                                      nullptr, &totalBytes);
        D3D12_RESOURCE_DESC readbackDesc = MakeBufferDesc(totalBytes);
        D3D12_HEAP_PROPERTIES readbackProps{D3D12_HEAP_TYPE_READBACK};
        ComPtr<ID3D12Resource> readback;
        ThrowIfFailed(device->CreateCommittedResource(&readbackProps, D3D12_HEAP_FLAG_NONE,
                      &readbackDesc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
                      IID_PPV_ARGS(readback.GetAddressOf())), "Readback buffer");

        ComPtr<ID3D12CommandAllocator> allocator;
        ThrowIfFailed(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,
                      IID_PPV_ARGS(allocator.GetAddressOf())), "Readback allocator");
        ComPtr<ID3D12GraphicsCommandList> list;
        ThrowIfFailed(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT,
                      allocator.Get(), nullptr,
                      IID_PPV_ARGS(list.GetAddressOf())), "Readback list");
        const D3D12_RESOURCE_STATES stateBefore = source->CurrentState();
        D3D12_RESOURCE_BARRIER barrier{};
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Transition.pResource = source->Raw();
        barrier.Transition.StateBefore = stateBefore;
        barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE;
        barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        list->ResourceBarrier(1, &barrier);
        D3D12_TEXTURE_COPY_LOCATION readbackLocation{};
        readbackLocation.pResource = readback.Get();
        readbackLocation.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
        readbackLocation.PlacedFootprint = footprint;
        D3D12_TEXTURE_COPY_LOCATION sourceLocation{};
        sourceLocation.pResource = source->Raw();
        sourceLocation.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        sourceLocation.SubresourceIndex = 0;
        list->CopyTextureRegion(&readbackLocation, 0, 0, 0, &sourceLocation, nullptr);
        D3D12_RESOURCE_BARRIER back = barrier;
        back.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_SOURCE;
        back.Transition.StateAfter = stateBefore;
        list->ResourceBarrier(1, &back);
        list->Close();
        ID3D12CommandList* lists[] = {list.Get()};
        queue->ExecuteCommandLists(1, lists);
        WaitForIdle();

        const D3D12_PLACED_SUBRESOURCE_FOOTPRINT& foot = footprint;
        UINT64 totalRead = totalBytes;
        D3D12_RANGE readRange{0, static_cast<SIZE_T>(totalRead)};
        void* mapped = nullptr;
        if (FAILED(readback->Map(0, &readRange, &mapped)))
        {
            return false;
        }
        pixels.resize(static_cast<SizeType>(desc.Width) * desc.Height * 4u);
        const auto* rowBase = static_cast<const UInt8*>(mapped);
        for (UInt32 y = 0; y < desc.Height; ++y)
        {
            const UInt8* sourceRow = rowBase + static_cast<SizeType>(y) * footprint.Footprint.RowPitch;
            UInt8* destination = pixels.data() + static_cast<SizeType>(y) * desc.Width * 4u;
            for (UInt32 x = 0; x < desc.Width; ++x)
            {
                switch (desc.PixelFormat)
                {
                case Format::Rgba8Unorm:
                case Format::Bgra8Unorm:
                    destination[x * 4u] = sourceRow[x * 4u];
                    destination[x * 4u + 1u] = sourceRow[x * 4u + 1u];
                    destination[x * 4u + 2u] = sourceRow[x * 4u + 2u];
                    destination[x * 4u + 3u] = sourceRow[x * 4u + 3u];
                    break;
                default:
                    break;
                }
            }
        }
        D3D12_RANGE writeRange{0, 0};
        readback->Unmap(0, &writeRange);
        return true;
    }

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
            info.Api = GraphicsApi::Direct3D12;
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

        /// <summary>HRESULT → 错误文本。</summary>
        /// <param name="hr">HRESULT。</param>
        /// <returns>"0x80070057" 形式文本。</returns>
        inline String HrText(HRESULT hr)
        {
            char buffer[16] = {};
            std::snprintf(buffer, sizeof(buffer), "0x%08lX",
                          static_cast<unsigned long>(static_cast<UInt32>(hr)));
            return String(buffer);
        }
    }  // namespace Detail

    /// <summary>创建 Direct3D 12 设备（硬件失败时按配置回退 WARP）。</summary>
    /// <param name="options">创建参数。</param>
    /// <param name="errorText">失败原因。</param>
    /// <returns>设备；失败返回空。</returns>
    inline Ref<IGraphicsDevice> CreateD3D12Device(const DeviceCreateOptions& options,
                                                  String* errorText = nullptr)
    {
        ComPtr<IDXGIFactory4> factory;
        if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(factory.GetAddressOf()))))
        {
            if (errorText != nullptr) { *errorText = String("CreateDXGIFactory1 failed"); }
            return Ref<IGraphicsDevice>();
        }

        const auto attempt = [&](IDXGIAdapter1* target, const char* label) -> Ref<IGraphicsDevice>
        {
            if (options.EnableDebugLayer)
            {
                ComPtr<ID3D12Debug> debug;
                if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(debug.GetAddressOf()))))
                {
                    debug->EnableDebugLayer();
                }
            }
            ComPtr<ID3D12Device> device;
            const HRESULT hr = D3D12CreateDevice(target, D3D_FEATURE_LEVEL_11_0,
                                                 IID_PPV_ARGS(device.GetAddressOf()));
            if (FAILED(hr))
            {
                if (errorText != nullptr)
                {
                    *errorText = String("D3D12CreateDevice(") + String(label) + String(") failed (") +
                                 Detail::HrText(hr) + String(")");
                }
                return Ref<IGraphicsDevice>();
            }
            AdapterInfo info;
            bool software = false;
            if (target != nullptr)
            {
                info = Detail::DescribeAdapter(target);
                software = info.Software;
            }
            else
            {
                info.Api = GraphicsApi::Direct3D12;
                info.Name = String(label);
            }
            try
            {
                return MakeRef<D3D12Device>(std::move(device), info.Name, software);
            }
            catch (const GraphicsException& e)
            {
                if (errorText != nullptr) { *errorText = e.Message(); }
                return Ref<IGraphicsDevice>();
            }
        };

        ComPtr<IDXGIAdapter1> adapter;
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

        if (options.PreferHardware)
        {
            Ref<IGraphicsDevice> device =
                adapter ? attempt(adapter.Get(), "Selected adapter")
                        : attempt(nullptr, "Default adapter");
            if (device) { return device; }
        }

        if (!options.PreferHardware)
        {
            ComPtr<IDXGIAdapter1> warp;
            if (SUCCEEDED(factory->EnumWarpAdapter(IID_PPV_ARGS(warp.GetAddressOf()))))
            {
                Ref<IGraphicsDevice> device = attempt(warp.Get(), "WARP");
                if (device) { return device; }
            }
        }

        return Ref<IGraphicsDevice>();
    }

    // ========================================================================
    //  D3D12Device 工厂方法定义
    // ========================================================================

    /// <summary>创建 PSO（计算/图形分支；包含 MSAA 采样数）。</summary>
    inline Com::ComPtr<ID3D12PipelineState> D3D12Device::CreatePipelineState(
        const PipelineDesc& keyDesc, const Collections::List<Byte>& vertexBytecode,
        const Collections::List<Byte>& pixelBytecode, DXGI_FORMAT rtvFormat,
        DXGI_FORMAT dsvFormat, UINT sampleCount)
    {
        if (keyDesc.ComputeShader != nullptr)
        {
            auto* computeShader = static_cast<const D3D12Shader*>(keyDesc.ComputeShader);
            const Collections::List<Byte>& computeBytecode = computeShader->Bytecode();
            D3D12_COMPUTE_PIPELINE_STATE_DESC computeDesc{};
            computeDesc.pRootSignature = computeRootSignature.Get();
            computeDesc.CS = {computeBytecode.Data(),
                              static_cast<SIZE_T>(computeBytecode.Count())};
            Com::ComPtr<ID3D12PipelineState> computeState;
            ThrowIfFailed(device->CreateComputePipelineState(&computeDesc,
                          IID_PPV_ARGS(computeState.GetAddressOf())), "Compute PSO");
            return computeState;
        }

        D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc{};
        // 根签名
        psoDesc.pRootSignature = rootSignature.Get();
        // 着色器
        ComPtr<ID3DBlob> vertexBlob;
        if (vertexBytecode.Count() != 0)
        {
            ThrowIfFailed(D3DCreateBlob(vertexBytecode.Count(),
                          vertexBlob.GetAddressOf()), "VS blob");
            std::memcpy(vertexBlob->GetBufferPointer(), vertexBytecode.Data(),
                        vertexBytecode.Count());
        }
        ComPtr<ID3DBlob> pixelBlob;
        if (pixelBytecode.Count() != 0)
        {
            ThrowIfFailed(D3DCreateBlob(pixelBytecode.Count(),
                          pixelBlob.GetAddressOf()), "PS blob");
            std::memcpy(pixelBlob->GetBufferPointer(), pixelBytecode.Data(),
                        pixelBytecode.Count());
        }
        // 顶点输入布局：D3D12 不认 D3D11 的输入布局对象，必须在 PSO 里静态给出。
        // 若 VS 声明了 POSITION/COLOR 等应用提供的输入而这里留空，
        // CreateGraphicsPipelineState 直接返回 E_INVALIDARG（调试层会说
        // "an Input Assembler object is expected, but none is bound"）。
        // 只用 SV_VertexID/SV_InstanceID 的全屏三角形可以留空。
        std::vector<D3D12_INPUT_ELEMENT_DESC> inputElements;
        inputElements.reserve(keyDesc.Layout.size());
        for (const InputElement& element : keyDesc.Layout)
        {
            D3D12_INPUT_ELEMENT_DESC native{};
            native.SemanticName = element.Semantic != nullptr ? element.Semantic : "TEXCOORD";
            native.SemanticIndex = element.SemanticIndex;
            native.Format = ToDxgi(element.ElementFormat);
            native.InputSlot = element.Slot;
            native.AlignedByteOffset = element.Offset;
            // 槽 0 按顶点步进，其余槽按实例步进，与 D3D11 后端的约定保持一致。
            native.InputSlotClass = element.Slot == 0 ? D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA
                                                      : D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA;
            native.InstanceDataStepRate = element.Slot == 0 ? 0u : 1u;
            inputElements.push_back(native);
        }

        psoDesc.VS = {vertexBlob->GetBufferPointer(), vertexBlob->GetBufferSize()};
        psoDesc.PS = {pixelBlob->GetBufferPointer(), pixelBlob->GetBufferSize()};
        if (false == inputElements.empty())
        {
            psoDesc.InputLayout = {inputElements.data(),
                                   static_cast<UINT>(inputElements.size())};
        }
        // 光栅化。剔除模式跟随描述；D3D12 的正面为顺时针（对应本库的顶点绕序约定）。
        D3D12_RASTERIZER_DESC raster{};
        raster.FillMode = D3D12_FILL_MODE_SOLID;
        raster.CullMode = (keyDesc.Cull == CullMode::Front)  ? D3D12_CULL_MODE_FRONT
                          : (keyDesc.Cull == CullMode::Back) ? D3D12_CULL_MODE_BACK
                                                             : D3D12_CULL_MODE_NONE;
        raster.FrontCounterClockwise = false;
        raster.DepthBias = 0;
        raster.DepthBiasClamp = 0.0f;
        raster.SlopeScaledDepthBias = 0.0f;
        raster.DepthClipEnable = true;
        raster.MultisampleEnable = sampleCount > 1;
        raster.AntialiasedLineEnable = false;
        raster.ForcedSampleCount = 0;
        raster.ConservativeRaster = D3D12_CONSERVATIVE_RASTERIZATION_MODE_OFF;
        psoDesc.RasterizerState = raster;

        // 混合。所有枚举显式写成合法值：D3D12 的 D3D12_BLEND / D3D12_BLEND_OP 没有 0 值，
        // 零初始化会留下非法枚举，调试层会直接判 E_INVALIDARG。
        D3D12_RENDER_TARGET_BLEND_DESC blend{};
        blend.BlendEnable = keyDesc.Blend != BlendMode::Opaque;
        blend.LogicOpEnable = false;
        blend.SrcBlend = (keyDesc.Blend == BlendMode::AlphaBlend) ? D3D12_BLEND_SRC_ALPHA
                                                                  : D3D12_BLEND_ONE;
        blend.DestBlend = (keyDesc.Blend == BlendMode::Additive) ? D3D12_BLEND_ONE
                                                                 : D3D12_BLEND_INV_SRC_ALPHA;
        blend.BlendOp = D3D12_BLEND_OP_ADD;
        blend.SrcBlendAlpha = D3D12_BLEND_ONE;
        blend.DestBlendAlpha = (keyDesc.Blend == BlendMode::Additive) ? D3D12_BLEND_ONE
                                                                      : D3D12_BLEND_INV_SRC_ALPHA;
        blend.BlendOpAlpha = D3D12_BLEND_OP_ADD;
        blend.LogicOp = D3D12_LOGIC_OP_NOOP;
        blend.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
        psoDesc.BlendState.AlphaToCoverageEnable = keyDesc.AlphaToCoverage;
        psoDesc.BlendState.IndependentBlendEnable = false;
        psoDesc.BlendState.RenderTarget[0] = blend;

        // 深度。模板状态保持全 KEEP + ALWAYS，避免零初始化留下的非法枚举。
        D3D12_DEPTH_STENCIL_DESC depth{};
        depth.DepthEnable = keyDesc.DepthTest;
        depth.DepthWriteMask = keyDesc.DepthWrite ? D3D12_DEPTH_WRITE_MASK_ALL
                                                  : D3D12_DEPTH_WRITE_MASK_ZERO;
        depth.DepthFunc = ToD3D12Comparison(keyDesc.DepthFunction);
        depth.StencilEnable = false;
        depth.StencilReadMask = 0xFF;
        depth.StencilWriteMask = 0xFF;
        depth.FrontFace.StencilFailOp = D3D12_STENCIL_OP_KEEP;
        depth.FrontFace.StencilDepthFailOp = D3D12_STENCIL_OP_KEEP;
        depth.FrontFace.StencilPassOp = D3D12_STENCIL_OP_KEEP;
        depth.FrontFace.StencilFunc = D3D12_COMPARISON_FUNC_ALWAYS;
        depth.BackFace.StencilFailOp = D3D12_STENCIL_OP_KEEP;
        depth.BackFace.StencilDepthFailOp = D3D12_STENCIL_OP_KEEP;
        depth.BackFace.StencilPassOp = D3D12_STENCIL_OP_KEEP;
        depth.BackFace.StencilFunc = D3D12_COMPARISON_FUNC_ALWAYS;
        psoDesc.DepthStencilState = depth;
        psoDesc.SampleMask = 0xFFFFFFFFu;
        psoDesc.PrimitiveTopologyType = ToD3D12TopologyType(keyDesc.PrimitiveTopology);
        // 没有颜色目标时不能声明 1 个 RTV：DXGI_FORMAT_UNKNOWN 作为 RTV 格式会被判非法。
        // 纯深度通道用 NumRenderTargets = 0。
        const bool hasColorTarget = rtvFormat != DXGI_FORMAT_UNKNOWN;
        psoDesc.NumRenderTargets = hasColorTarget ? 1u : 0u;
        psoDesc.RTVFormats[0] = hasColorTarget ? rtvFormat : DXGI_FORMAT_UNKNOWN;
        psoDesc.DSVFormat = dsvFormat;
        psoDesc.SampleDesc.Count = sampleCount == 0 ? 1u : sampleCount;

        Com::ComPtr<ID3D12PipelineState> state;
        ThrowIfFailed(device->CreateGraphicsPipelineState(&psoDesc,
                      IID_PPV_ARGS(state.GetAddressOf())), "Graphics PSO");
        return state;
    }

    /// <summary>多重采样纹理解析（ResolveMSAA）。</summary>
    inline bool D3D12Device::ResolveTexture(ITexture* destination, ITexture* source)
    {
        if (destination == nullptr || source == nullptr)
        {
            return false;
        }
        auto* dst = static_cast<D3D12Texture*>(destination);
        auto* src = static_cast<D3D12Texture*>(source);
        ComPtr<ID3D12CommandAllocator> allocator;
        ThrowIfFailed(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,
                      IID_PPV_ARGS(allocator.GetAddressOf())), "Resolve allocator");
        ComPtr<ID3D12GraphicsCommandList> list;
        ThrowIfFailed(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT,
                      allocator.Get(), nullptr,
                      IID_PPV_ARGS(list.GetAddressOf())), "Resolve list");
        list->ResolveSubresource(dst->Raw(), 0, src->Raw(), 0, ToDxgi(src->Desc().PixelFormat));
        list->Close();
        ID3D12CommandList* lists[] = {list.Get()};
        queue->ExecuteCommandLists(1, lists);
        WaitForIdle();
        return true;
    }

    /// <summary>创建 GPU 计时器。</summary>


    namespace Detail
    {
        /// <summary>静态注册（头文件被包含即注册后端）。</summary>
        inline const bool Registered = []() -> bool
        {
            ASL::Graphics::Internal::RegisterBackend(GraphicsApi::Direct3D12, "Direct3D 12",
                                                     &CreateD3D12Device);
            return true;
        }();
    }  // namespace Detail


    // ---- D3D12GpuTimer 方法定义 ----

    // ---- D3D12GpuTimer 方法定义 ----

    /// <summary>函数 <c>D3D12GpuTimer</c>：按参数完成对应操作。</summary>
    /// <param name="ownerDevice">输入参数 <c>ownerDevice</c>。</param>
    /// <returns>操作结果。</returns>
    inline D3D12GpuTimer::D3D12GpuTimer(D3D12Device& ownerDevice)
        : owner(&ownerDevice)
    {
        ID3D12Device* native = ownerDevice.Raw();
        if (native == nullptr) { return; }

        D3D12_QUERY_HEAP_DESC heapDesc{};
        heapDesc.Type = D3D12_QUERY_HEAP_TYPE_TIMESTAMP;
        heapDesc.Count = 2;
        if (FAILED(native->CreateQueryHeap(&heapDesc, IID_PPV_ARGS(heap.GetAddressOf()))))
        {
            return;
        }

        // 时间戳查询必须在 COPY 或 DIRECT 队列上 resolve；这里用 DIRECT，
        // 保证与渲染命令的顺序关系不变。
        if (FAILED(native->CreateCommandAllocator(
                D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(allocator.GetAddressOf()))))
        {
            return;
        }
        if (FAILED(native->CreateCommandList(
                0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocator.Get(), nullptr,
                IID_PPV_ARGS(list.GetAddressOf()))))
        {
            return;
        }
        // 建完就关掉：每次计时前会 Reset，避免一直处于打开状态。
        (void)list->Close();

        D3D12_HEAP_PROPERTIES heapProps{};
        heapProps.Type = D3D12_HEAP_TYPE_READBACK;
        D3D12_RESOURCE_DESC bufferDesc{};
        bufferDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        bufferDesc.Width = 2 * sizeof(UInt64);
        bufferDesc.Height = 1;
        bufferDesc.DepthOrArraySize = 1;
        bufferDesc.MipLevels = 1;
        bufferDesc.SampleDesc.Count = 1;
        bufferDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        if (FAILED(native->CreateCommittedResource(
                &heapProps, D3D12_HEAP_FLAG_NONE, &bufferDesc,
                D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
                IID_PPV_ARGS(readback.GetAddressOf()))))
        {
            return;
        }

        if (ownerDevice.Queue() == nullptr ||
            FAILED(ownerDevice.Queue()->GetTimestampFrequency(&frequency)) ||
            frequency == 0)
        {
            heap.Reset();
            readback.Reset();
            return;
        }
    }

    /// <summary>函数 <c>IsValid</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline bool D3D12GpuTimer::IsValid() const noexcept
    {
        return heap.Get() != nullptr && allocator.Get() != nullptr &&
               list.Get() != nullptr && readback.Get() != nullptr && frequency != 0;
    }

    /// <summary>函数 <c>Begin</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void D3D12GpuTimer::Begin()
    {
        resolved = false;
        (void)Record(0, false);
    }

    /// <summary>函数 <c>End</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void D3D12GpuTimer::End()
    {
        (void)Record(1, true);
    }


    /// <summary>函数 <c>Record</c>：按参数完成对应操作。</summary>
    /// <param name="index">输入参数 <c>index</c>。</param>
    /// <param name="resolve">输入参数 <c>resolve</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool D3D12GpuTimer::Record(UInt32 index, bool resolve)
    {
        if (!IsValid() || owner == nullptr) { return false; }
        // 复用分配器/命令列表前必须等上一批命令完成，否则 Reset 会失败。
        owner->WaitForIdle();
        if (FAILED(allocator->Reset())) { return false; }
        if (FAILED(list->Reset(allocator.Get(), nullptr))) { return false; }

        list->EndQuery(heap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, index);
        if (resolve)
        {
            list->ResolveQueryData(heap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, 0, 2,
                                   readback.Get(), 0);
        }
        if (FAILED(list->Close())) { return false; }

        ID3D12CommandList* lists[] = {list.Get()};
        owner->Queue()->ExecuteCommandLists(1, lists);
        owner->WaitForIdle();

        if (resolve == false) { return true; }

        void* mapped = nullptr;
        const D3D12_RANGE readRange{0, 2 * sizeof(UInt64)};
        if (FAILED(readback->Map(0, &readRange, &mapped)) || mapped == nullptr)
        {
            return false;
        }
        const UInt64* stamps = static_cast<const UInt64*>(mapped);
        const UInt64 startTick = stamps[0];
        const UInt64 endTick = stamps[1];
        readback->Unmap(0, nullptr);

        if (endTick <= startTick)
        {
            elapsedNanoseconds = 0;
        }
        else
        {
            // 频率是"每秒 tick 数"，换纳秒要乘 1e9。
            elapsedNanoseconds = (endTick - startTick) * 1000000000ull / frequency;
        }
        resolved = true;
        return true;
    }

    /// <summary>函数 <c>TryGetElapsedNanoseconds</c>：按参数完成对应操作。</summary>
    /// <param name="elapsed">输入参数 <c>elapsed</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool D3D12GpuTimer::TryGetElapsedNanoseconds(UInt64& elapsed)
    {
        if (!resolved)
        {
            elapsed = 0;
            return false;
        }
        elapsed = elapsedNanoseconds;
        return true;
    }

}  // namespace ASL::Graphics::Direct3D12

#endif  // ASL_PLATFORM_WINDOWS
